/*
 * SmartLock_Uno_Firmware.ino
 * Unified Arduino Uno Firmware for Face + RFID Smart Lock
 *
 * Implements the Binary USB Serial Protocol Contract (Smart-Lock-Brain PLAN.md §10.4):
 *   - 115200 baud, 8N1, CRC-8 (poly 0x07, init 0x00, no reflection, no final XOR)
 *   - Request  (Jetson -> Uno,  5 bytes): [0xA6, seq, cmd, arg, crc8]
 *   - Reply    (Uno -> Jetson,  6 bytes): [0x6A, seq, result, state, remaining, crc8]
 *   - Card     (Uno -> Jetson, 15 bytes): [0x6B, seq, purpose, uid_len, uid[0..9], crc8]
 *
 * Hardware Pinout (Arduino Uno):
 *   - MFRC522 SPI : SS=D10, RST=D9, MOSI=D11, MISO=D12, SCK=D13, VCC=3.3V (use level shifter!)
 *   - MG90S Servo : Signal=D6 (power from external 5V supply, common GND with Arduino)
 *   - Exit Button : D4 to GND (INPUT_PULLUP, active LOW, 50 ms debounce)
 *
 * Safety & Timing:
 *   - Non-blocking millis() timers (no delay() in loop)
 *   - Locks on boot (0 deg)
 *   - Independent auto-relock timer when unlocked
 *   - 2-second watchdog: if Jetson goes silent while unlocked by Jetson, relocks automatically
 */

#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <stdint.h>

/* ==================== Hardware Pins ==================== */
static const uint8_t PIN_RC522_SS    = 10U;
static const uint8_t PIN_RC522_RST   = 9U;
static const uint8_t PIN_SERVO       = 6U;
static const uint8_t PIN_EXIT_BUTTON = 4U;

/* ==================== Servo & Timing Constants ==================== */
static const uint8_t  SERVO_LOCKED_DEG     = 0U;
static const uint8_t  SERVO_UNLOCKED_DEG   = 90U;
static const uint32_t SERIAL_BAUD_RATE     = 115200UL;
static const uint32_t WATCHDOG_TIMEOUT_MS  = 2000UL;
static const uint32_t EXIT_UNLOCK_S        = 5UL;
static const uint32_t EXIT_DEBOUNCE_MS     = 50UL;
static const uint32_t CARD_DEDUP_MS        = 1500UL;

/* ==================== Protocol Constants (PLAN.md §10.4) ==================== */
static const uint8_t REQUEST_START   = 0xA6U;
static const uint8_t REPLY_START     = 0x6AU;
static const uint8_t CARD_START      = 0x6BU;
static const uint8_t REQUEST_LEN     = 5U;
static const uint8_t REPLY_LEN       = 6U;
static const uint8_t CARD_LEN        = 15U;

static const uint8_t CMD_LOCK        = 0x01U;
static const uint8_t CMD_UNLOCK      = 0x02U;
static const uint8_t CMD_STATUS      = 0x03U;
static const uint8_t CMD_REGISTER    = 0x04U;

static const uint8_t RES_OK          = 0x00U;
static const uint8_t RES_REJECTED    = 0x01U;
static const uint8_t RES_EVENT       = 0x02U;
static const uint8_t RES_FAULT       = 0x03U;

static const uint8_t STATE_LOCKED    = 0x00U;
static const uint8_t STATE_UNLOCKED  = 0x01U;

static const uint8_t PURPOSE_NORMAL       = 0x00U;
static const uint8_t PURPOSE_REGISTRATION = 0x01U;

static const uint8_t MAX_UNLOCK_S    = 30U;
static const uint8_t MAX_REGISTER_S  = 60U;

/* ==================== Global State ==================== */
static MFRC522 rfid(PIN_RC522_SS, PIN_RC522_RST);
static Servo lockServo;

static uint8_t  lockState          = STATE_LOCKED;
static bool     unlockedByExit     = false;
static uint32_t unlockedAtMs       = 0UL;
static uint32_t unlockDurationMs   = 0UL;

static uint8_t  lastSeq            = 0U;
static uint32_t lastValidFrameMs   = 0UL;
static bool     hasReceivedFrame   = false;

static bool     registerActive     = false;
static uint8_t  registerSeq        = 0U;
static uint32_t registerStartMs    = 0UL;
static uint32_t registerDurationMs = 0UL;

static uint8_t  rxBuf[REQUEST_LEN];
static uint8_t  rxLen              = 0U;

static uint8_t  lastUid[10];
static uint8_t  lastUidLen         = 0U;
static uint32_t lastCardReadMs     = 0UL;

static bool     lastBtnReading     = HIGH;
static bool     stableBtnState     = HIGH;
static uint32_t lastBtnDebounceMs  = 0UL;

/* ==================== CRC-8 (poly 0x07, init 0x00) ==================== */
static uint8_t crc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0x00U;
    for (uint8_t i = 0U; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1U) ^ 0x07U);
            } else {
                crc = (uint8_t)(crc << 1U);
            }
        }
    }
    return crc;
}

/* ==================== Remaining Unlock Seconds ==================== */
static uint8_t computeRemainingSec(uint32_t now)
{
    if (lockState != STATE_UNLOCKED) {
        return 0U;
    }
    uint32_t elapsed = now - unlockedAtMs;
    if (elapsed >= unlockDurationMs) {
        return 0U;
    }
    uint32_t remMs = unlockDurationMs - elapsed;
    uint32_t remSec = (remMs + 999UL) / 1000UL;
    return (remSec > 255UL) ? 255U : (uint8_t)remSec;
}

/* ==================== Frame Transmission ==================== */
static void sendReply(uint8_t seq, uint8_t result, uint32_t now)
{
    uint8_t frame[REPLY_LEN];
    frame[0] = REPLY_START;
    frame[1] = seq;
    frame[2] = result;
    frame[3] = lockState;
    frame[4] = computeRemainingSec(now);
    frame[5] = crc8(frame, REPLY_LEN - 1U);
    Serial.write(frame, REPLY_LEN);
}

static void sendCardFrame(uint8_t seq, uint8_t purpose, const uint8_t *uid, uint8_t uidLen)
{
    uint8_t frame[CARD_LEN];
    frame[0] = CARD_START;
    frame[1] = seq;
    frame[2] = purpose;
    frame[3] = uidLen;
    for (uint8_t i = 0U; i < 10U; i++) {
        frame[4U + i] = (i < uidLen) ? uid[i] : 0x00U;
    }
    frame[14] = crc8(frame, CARD_LEN - 1U);
    Serial.write(frame, CARD_LEN);
}

/* ==================== Lock Actuator Control ==================== */
static void setLocked(void)
{
    lockServo.write(SERVO_LOCKED_DEG);
    lockState = STATE_LOCKED;
    unlockedByExit = false;
    unlockDurationMs = 0UL;
}

static void setUnlocked(uint8_t seconds, bool fromExitButton, uint32_t now)
{
    lockServo.write(SERVO_UNLOCKED_DEG);
    lockState = STATE_UNLOCKED;
    unlockedByExit = fromExitButton;
    unlockedAtMs = now;
    unlockDurationMs = (uint32_t)seconds * 1000UL;
}

/* ==================== Request Handling ==================== */
static void handleRequest(uint8_t seq, uint8_t cmd, uint8_t arg, uint32_t now)
{
    lastSeq = seq;
    lastValidFrameMs = now;
    hasReceivedFrame = true;

    uint8_t result = RES_OK;

    if (cmd == CMD_UNLOCK) {
        if ((arg >= 1U) && (arg <= MAX_UNLOCK_S)) {
            setUnlocked(arg, false, now);
        } else {
            result = RES_REJECTED;
        }
    } else if (cmd == CMD_LOCK) {
        if (arg == 0U) {
            setLocked();
        } else {
            result = RES_REJECTED;
        }
    } else if (cmd == CMD_STATUS) {
        if (arg != 0U) {
            result = RES_REJECTED;
        }
    } else if (cmd == CMD_REGISTER) {
        if (arg == 0U) {
            registerActive = false;
        } else if (arg <= MAX_REGISTER_S) {
            registerActive = true;
            registerSeq = seq;
            registerStartMs = now;
            registerDurationMs = (uint32_t)arg * 1000UL;
        } else {
            result = RES_REJECTED;
        }
    } else {
        result = RES_REJECTED;
    }

    sendReply(seq, result, now);
}

static void pollSerial(uint32_t now)
{
    while (Serial.available() > 0) {
        uint8_t b = (uint8_t)Serial.read();

        if (rxLen == 0U) {
            if (b != REQUEST_START) {
                continue;
            }
            rxBuf[0] = b;
            rxLen = 1U;
            continue;
        }

        rxBuf[rxLen++] = b;
        if (rxLen == REQUEST_LEN) {
            uint8_t expectedCrc = crc8(rxBuf, REQUEST_LEN - 1U);
            if (expectedCrc == rxBuf[REQUEST_LEN - 1U]) {
                handleRequest(rxBuf[1], rxBuf[2], rxBuf[3], now);
                rxLen = 0U;
            } else {
                /* Bad CRC: slide buffer to next possible REQUEST_START byte */
                uint8_t shift = 1U;
                while ((shift < REQUEST_LEN) && (rxBuf[shift] != REQUEST_START)) {
                    shift++;
                }
                if (shift < REQUEST_LEN) {
                    uint8_t remaining = REQUEST_LEN - shift;
                    for (uint8_t i = 0U; i < remaining; i++) {
                        rxBuf[i] = rxBuf[shift + i];
                    }
                    rxLen = remaining;
                } else {
                    rxLen = 0U;
                }
            }
        }
    }
}

/* ==================== Timers & Watchdog ==================== */
static void updateTimers(uint32_t now)
{
    /* Registration timeout */
    if (registerActive && ((now - registerStartMs) >= registerDurationMs)) {
        registerActive = false;
    }

    /* Unlock timer & Jetson watchdog */
    if (lockState == STATE_UNLOCKED) {
        bool timerExpired = (now - unlockedAtMs) >= unlockDurationMs;
        bool watchdogExpired = (!unlockedByExit) && hasReceivedFrame &&
                               ((now - lastValidFrameMs) >= WATCHDOG_TIMEOUT_MS);

        if (timerExpired || watchdogExpired) {
            setLocked();
            sendReply(lastSeq, RES_EVENT, now);
        }
    }
}

/* ==================== Exit Button (FR-07) ==================== */
static void pollExitButton(uint32_t now)
{
    bool reading = (digitalRead(PIN_EXIT_BUTTON) == HIGH);
    if (reading != lastBtnReading) {
        lastBtnDebounceMs = now;
        lastBtnReading = reading;
    }

    if ((now - lastBtnDebounceMs) >= EXIT_DEBOUNCE_MS) {
        if (reading != stableBtnState) {
            stableBtnState = reading;
            if (stableBtnState == LOW) {
                /* Active LOW press -> local unlock for 5 s */
                setUnlocked((uint8_t)EXIT_UNLOCK_S, true, now);
                sendReply(lastSeq, RES_EVENT, now);
            }
        }
    }
}

/* ==================== RFID Scanner ==================== */
static bool isValidUidLength(uint8_t len)
{
    return (len == 4U) || (len == 7U) || (len == 10U);
}

static bool isSameRecentCard(const uint8_t *uid, uint8_t len, uint32_t now)
{
    if ((len != lastUidLen) || ((now - lastCardReadMs) >= CARD_DEDUP_MS)) {
        return false;
    }
    for (uint8_t i = 0U; i < len; i++) {
        if (uid[i] != lastUid[i]) {
            return false;
        }
    }
    return true;
}

static void pollRfid(uint32_t now)
{
    if (!rfid.PICC_IsNewCardPresent()) {
        return;
    }
    if (!rfid.PICC_ReadCardSerial()) {
        return;
    }

    uint8_t uidLen = rfid.uid.size;
    if (isValidUidLength(uidLen) && !isSameRecentCard(rfid.uid.uidByte, uidLen, now)) {
        for (uint8_t i = 0U; i < uidLen; i++) {
            lastUid[i] = rfid.uid.uidByte[i];
        }
        lastUidLen = uidLen;
        lastCardReadMs = now;

        if (registerActive) {
            sendCardFrame(registerSeq, PURPOSE_REGISTRATION, rfid.uid.uidByte, uidLen);
            registerActive = false; /* Only next 1 read is registration */
        } else {
            sendCardFrame(lastSeq, PURPOSE_NORMAL, rfid.uid.uidByte, uidLen);
        }
    }

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
}

/* ==================== Arduino Lifecycle ==================== */
void setup(void)
{
    pinMode(PIN_EXIT_BUTTON, INPUT_PULLUP);

    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    rfid.PCD_Init();

    lockServo.attach(PIN_SERVO);
    setLocked();
}

void loop(void)
{
    uint32_t now = millis();
    pollSerial(now);
    updateTimers(now);
    pollExitButton(now);
    pollRfid(now);
}
