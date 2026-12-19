# BÁO CÁO BÀI TẬP LỚN MÔN HỌC
## HỆ THỐNG KHÓA CỬA THÔNG MINH XÁC THỰC KHUÔN MẶT VÀ THẺ RFID XỬ LÝ TẠI BIÊN

**Nhóm thực hiện:** `team-nay-bi-ngoo`  
**Thành viên & Mảng phụ trách chính:**
- **Nhân (TV1):** AI & Thị giác máy tính trên Jetson Nano (Nhận diện khuôn mặt, Chống giả mạo)
- **Khánh (TV2):** Giao tiếp USB Serial Jetson Nano ↔ Arduino Uno & Đo độ trễ hệ thống
- **Đức Anh (TV3):** Module đọc thẻ RFID (MFRC522), Quản lý thẻ & Nhật ký ra vào SQLite
- **Tuyết (TV4):** Module chấp hành khóa (Servo MG90S, nút Exit), Kết nối phần cứng & Cấp nguồn hệ thống

**Kho mã nguồn GitHub:**
- Lõi AI & Điều khiển thông minh (Jetson): `https://github.com/team-nay-bi-ngoo/Smart-Lock-Brain`
- Lõi AI dùng chung & Khảo sát phần cứng: `https://github.com/team-nay-bi-ngoo/AI`
- Firmware Arduino Uno & Phần cứng: `https://github.com/team-nay-bi-ngoo/HARDWARE-FIRMWARE`

---

## CHƯƠNG 1. GIỚI THIỆU ĐỀ TÀI, MỤC TIÊU VÀ PHÂN CÔNG NHÓM

### 1.1. Đặt vấn đề và Mục tiêu tổng thể
Các hệ thống kiểm soát ra vào thương mại dùng nhận diện khuôn mặt hiện nay (như Suprema, Dahua, Hikvision) thường có firmware đóng, khó tùy biến thuật toán, hoặc có giá thành cao (7–17 triệu đồng). Ngược lại, các giải pháp dựa trên đám mây (Cloud) phụ thuộc Internet và có độ trễ lớn (lên tới ~20,3 s theo khảo sát của Tkauc et al., 2020 [P06]).

**Mục tiêu tổng thể của bài tập lớn** là thiết kế và chế tạo nguyên mẫu thiết bị khóa cửa thông minh cho phép mở khóa bằng **Khuôn mặt (có chống giả mạo) HOẶC Thẻ RFID**, **xử lý hoàn toàn tại chỗ (Edge AI)** trên NVIDIA Jetson Nano (không cần Internet), tách bạch tầng điều khiển chấp hành thời gian thực xuống Arduino Uno, và lưu **nhật ký ra vào bằng SQLite**.

### 1.2. Các thông số mục tiêu cụ thể và Điều kiện đo chuẩn
Mọi phép đo thực nghiệm đều phải thực hiện **cùng một điều kiện tiêu chuẩn** để đảm bảo tính khách quan:
- **Môi trường:** Trong nhà, độ rọi ánh sáng ổn định `300 ± 50 lux`.
- **Khoảng cách & tư thế:** Khoảng cách từ khuôn mặt đến camera `0,5 m`, nhìn thẳng camera.
- **Cỡ mẫu thống kê:** Mỗi phép thử xác thực thực hiện `≥ 100 lần` (100 lần hợp lệ, 100 lần không hợp lệ); thử chống giả mạo `50 lần` (25 ảnh in + 25 màn hình điện thoại); thử giao tiếp `1.000 khung`.

### 1.3. Phân công công việc chi tiết và Trạng thái thực hiện

| Mã YC | Yêu cầu chức năng / phi chức năng | Chỉ tiêu định lượng cụ thể | Người phụ trách chính | Mảng làm chính | Trạng thái hiện tại (19/12/2026) |
|---|---|---|---|---|---|
| **FR-01** | Đăng ký / xóa người dùng (mặt, thẻ Master) | `≥ 20` người; hỗ trợ CLI & thẻ Master (30 s) | **Nhân (TV1)** | AI & Thị giác máy tính | **Đạt trên laptop** (mock Uno); chờ đo trên Jetson |
| **FR-02** | Mở cửa bằng khuôn mặt | Nhận đúng `≥ 95%`; nhận nhầm người lạ `FAR ≤ 1%` | **Nhân (TV1)** | AI & Thị giác máy tính | **Đã hoàn thiện code** (250+ unit test); chưa đo thực nghiệm |
| **FR-03** | Chống giả mạo ảnh in / điện thoại | Chặn `≥ 90%` (`APCER ≤ 10%`) trên 50 lần thử | **Nhân (TV1)** | AI & Thị giác máy tính | **Đã tích hợp** MiniFASNetV2+V1SE; chưa đo thực nghiệm |
| **FR-04** | Mở cửa bằng thẻ RFID (MFRC522) | Đọc đúng `≥ 98%`; từ chối thẻ lạ & thẻ Master `100%` | **Đức Anh (TV3)** | RFID & Nhật ký SQLite | **Đã đọc được UID lên terminal Jetson**; chờ đo 100 lần |
| **FR-05** | Giao tiếp Jetson ↔ Arduino có kiểm lỗi | `115200 baud`, CRC-8 + ACK; kết nối lại `≤ 3 s`; `0` lỗi / `1.000` khung | **Khánh (TV2)** | Giao tiếp USB Serial | **Đã test Serial Jetson ↔ Arduino**; đã hoàn thiện code binary CRC-8 & `UsbLink`, chờ đo |
| **FR-06** | Nhật ký ra vào (SQLite) | Ghi `100%` sự kiện (thời gian, tên, phương thức, UID, kết quả); `≥ 10.000` bản ghi | **Đức Anh (TV3)** | RFID & Nhật ký SQLite | **Đã hoàn thiện module SQLite** (`access_history.db`) & pass unit test |
| **FR-07** | Đóng/mở chốt MG90S, tự khóa, nút Exit | Mở `≤ 0,5 s`; tự khóa sau `5 s` (`millis()`); nút Exit độc lập | **Tuyết (TV4)** | Phần cứng & Servo | **Đã test servo MG90S & tự khóa 5 s**; đã thêm nút Exit vào firmware |
| **NFR-01** | Độ trễ toàn trình (thấy mặt / quẹt thẻ → chốt quay) | Khuôn mặt `≤ 1,5 s`; Thẻ `≤ 0,8 s` (trung bình & p95) | **Khánh (TV2)** | Giao tiếp & Tối ưu độ trễ | **Chưa đo thực nghiệm** (chờ ghép toàn hệ thống) |
| **NFR-02** | Hoạt động liên tục ổn định | `8 giờ` liên tục không treo, không rò RAM | **Cả nhóm** | Tích hợp & Kiểm thử | **Chưa đo thực nghiệm** |
| **NFR-03** | An toàn khi mất liên lạc (Fail-secure) | Mất tín hiệu Jetson `> 2 s` → Arduino tự khóa ngay | **Tuyết (TV4)** | Phần cứng & Firmware an toàn | **Đã cài đặt watchdog 2 s** trong firmware; chờ test rút USB |
| **NFR-04** | Lắp ráp phần cứng & nối dây hệ thống | Nối dây trực tiếp gọn gàng, chắc chắn: Jetson cấp nguồn chính qua USB → Arduino cấp 3,3 V cho RC522 và 5 V cho MG90S | **Tuyết (TV4)** | Phần cứng & Đấu nối | **Đã đấu nối và test chạy thực tế ổn định** trên mô hình |

---

## CHƯƠNG 2. KHẢO SÁT SẢN PHẨM THƯƠNG MẠI VÀ CHỌN MẪU THAM CHIẾU

### 2.1. Tổng quan 13 sản phẩm thương mại theo 3 phân khúc
Nhóm đã khảo sát **13 sản phẩm** kiểm soát ra vào và khóa cửa thông minh trên thị trường (giá niêm yết tra cứu ngày 16/12/2026; sản phẩm ngoại được quy đổi tham khảo sang VNĐ với tỷ giá `1 NZD ≈ 15.000 đ`, `1 AUD ≈ 16.400 đ`):

| Phân khúc | Sản phẩm | Giá niêm yết (Quy đổi VNĐ) | Tính năng & Thông số chính | Ưu / Nhược điểm nổi bật |
|---|---|---|---|---|
| **Cao cấp** | Suprema FaceStation F2 | Không nêu (>20 tr đ) | 50.000 mặt, <0,5 s, chống giả mạo, thẻ 125 kHz & 13,56 MHz, IP65 | Dung lượng cực lớn / Rất đắt, hệ đóng |
| **Cao cấp** | UniFi Access G3 Reader Pro | 928,25 NZD (≈ 13,92 tr đ) | Mặt, NFC 13,56 MHz, PIN, App, PoE ≤ 6 W, IP55 | Cấp nguồn PoE gọn / Cần mua thêm Hub |
| **Cao cấp** | Akuvox A05S | 605 AUD (≈ 9,92 tr đ) | 20.000 mặt & thẻ, <200 ms, >99,7%, QR, IP65 | Nhanh, chuẩn công nghiệp / Giá cao, hệ đóng |
| **Cao cấp** | Kaadas K20F | 17.299.000 đ | Mặt 3D, vân tay, mã, RFID, chìa cơ, pin AA | Nhiều phương thức mở / Đắt, khoét cửa dày |
| **Cao cấp** | Philips DDL702 | 14.210.000 đ | Mặt 3D, chuông cửa camera, vân tay, PIN, 8 pin AA | Tích hợp chuông hình / Không liệt kê thẻ, đắt |
| **Cao cấp** | Aqara D200 | 11.990.000 đ | Face ID, NFC, HomeKey, Zigbee/Wi-Fi, <1 s | Tích hợp smarthome tốt / Phải sạc pin định kỳ |
| **Cao cấp** | Dahua ASI6214J-MFW-V1 | 10.670.000 đ | 20.000 mặt, 50.000 thẻ, 0,2 s, camera kép + IR, IP65 | Đủ tín hiệu cửa, chống giả tốt / Cần khóa & nguồn rời |
| **Trung bình** | ZKTeco SpeedFace V5L | 8.390.000 đ | 6.000 mặt, vân tay, thẻ 13,56 MHz (tùy chọn), chống ảnh/video/mặt nạ 3D | Công bố rõ chuẩn chống giả mạo / Thẻ là tùy chọn |
| **Trung bình** | EZVIZ DL50FVS | 7.150.000 đ | Mặt 3D ánh sáng cấu trúc, <1,5 s, gọi video, IP54 | Có nhận diện 3D giá mềm hơn / Không nêu thẻ |
| **Giá thấp** | Ronald Jack AI06 | 3.650.000 đ | 5.000 mặt & thẻ, <0,2 s, Wi-Fi, Wiegand, 12 V/1 A | Rẻ, dung lượng lớn / Không nêu chống giả mạo |
| **Giá thấp** | **Hikvision DS-K1T343MX** | **2.990.000 đ** | **1.500 mặt, 3.000 thẻ, <0,2 s, camera kép 2MP chống ảnh/video, khóa, Exit, cảm biến cửa** | **Đúng mô hình Mặt HOẶC Thẻ, giá thấp, đủ tín hiệu cửa / Chỉ dùng trong nhà, firmware đóng** |
| **Giá thấp** | Ronald Jack FA110 | 2.299.000 đ | 500 mặt, 500 vân tay, <1 s, 30–50 cm | Giá rẻ nhất nhóm / Không có thẻ RFID |
| **Tham khảo** | Dahua ASI6214S-D-E1 | Không công bố | 3.000 mặt, 10.000 thẻ 125 kHz, 0,2 s, phát hiện sống, Wiegand/RS-485 | Datasheet giao tiếp đầy đủ / Không có giá |

### 2.2. Chấm điểm có trọng số và Chốt mẫu tham chiếu
Nhóm chọn phân khúc **Giá thấp (2,3–3,7 triệu đồng)** vì phù hợp với quy mô nguyên mẫu bài tập lớn và khả năng đối chiếu. Dựa trên bảng chấm điểm có trọng số (thang 0–10):

| Sản phẩm | Mặt + Thẻ (25%) | Chống giả mạo (20%) | Công bố thông số (20%) | Tín hiệu cửa (20%) | Giá phù hợp (15%) | **Tổng điểm** | **Kết luận** |
|---|---|---|---|---|---|---|---|
| **Hikvision DS-K1T343MX** | 10 | 8 | 9 | 10 | 9 | **9,25** | **CHỌN LÀM MẪU** |
| ZKTeco SpeedFace V5L | 8 | 10 | 7 | 8 | 4 | 7,60 | Tham khảo |
| Ronald Jack AI06 | 10 | 2 | 6 | 6 | 8 | 6,50 | Tham khảo |
| Ronald Jack FA110 | 2 | 3 | 6 | 5 | 10 | 4,80 | Tham khảo |

**Kết luận:** **Hikvision DS-K1T343MX** đạt điểm cao nhất (**9,25/10**) và được chọn làm mẫu tham chiếu kiến trúc 7 tầng cho bài tập lớn.

---

## CHƯƠNG 3. CƠ SỞ XÁC ĐỊNH KIẾN TRÚC, CHỌN LINH KIỆN VÀ TÍNH TOÁN MCU

### 3.1. Cơ sở xác định kiến trúc hệ thống (Master–Slave)
Thay vì chạy toàn bộ trên một vi điều khiển yếu (không đủ sức chạy AI) hoặc để Jetson Nano điều khiển trực tiếp chân PWM/SPI (dễ bị trễ do hệ điều hành Linux không thời gian thực và mất an toàn khi phần mềm treo), nhóm chọn **kiến trúc phân tầng Master–Slave**:

```text
[Camera USB 640x480] ──► [JETSON NANO (Master - Nguồn chính)] ◄══ USB Serial (115200, CRC-8) ══► [ARDUINO UNO (Slave - Real-time I/O)]
                               │                                                                      ├── SPI (3.3V Arduino) ◄── [MFRC522 RFID]
                               ├── AI Pipeline (YOLOv4-tiny-3l + MiniFASNet + SFace)                  ├── PWM (D6, 5V Uno)   ──► [Servo MG90S]
                               ├── Quyết định mở khóa & Đăng ký Thẻ Master                            └── GPIO (D4)          ◄── [Nút nhấn Exit]
                               └── Nhật ký SQLite (access_history.db)
```

Lý do chọn kiến trúc này:
1. **Đảm bảo xử lý AI tại biên:** Tránh độ trễ mạng (~20,3 s của giải pháp Cloud [P06]) và bảo mật dữ liệu sinh trắc học cục bộ.
2. **Đảm bảo tính thời gian thực & an toàn (Fail-secure):** Arduino Uno tự quản lý bộ đếm 5 s (`millis()`), nút Exit độc lập và **watchdog 2 s** (nếu Jetson treo hoặc đứt cáp USB, Arduino tự động đóng chốt ngay lập tức).

### 3.2. Cấu tạo bên trong của các linh kiện chính
1. **NVIDIA Jetson Nano 4 GB (`t210ref`):** Gồm SoC Tegra X1 tích hợp CPU 4 nhân ARM Cortex-A57 (1,43 GHz), GPU NVIDIA Maxwell 128 nhân CUDA, bộ nhớ 4 GB LPDDR4 (băng thông 25,6 GB/s), chạy Ubuntu 18.04 (JetPack 4.6.1, CUDA 10.2, TensorRT 8.2.1).
2. **Arduino Uno R3 (MCU ATmega328P):** Vi điều khiển kiến trúc RISC 8-bit AVR xung nhịp 16 MHz; bên trong gồm 32 KB Flash, 2 KB SRAM, 1 KB EEPROM và các khối ngoại vi phần cứng độc lập (SPI, USART, Timer0/1/2 tạo xung PWM) cùng bộ chuyển đổi USB-UART trên bo.
3. **Module RFID RC522 (IC NXP MFRC522):** Gồm IC thu phát sóng không tiếp xúc tần số `13,56 MHz` (chứa khối điều chế/giải điều chế RF chuẩn ISO/IEC 14443A, bộ đệm FIFO 64 byte, mạch giao tiếp SPI), kết hợp thạch anh `27,12 MHz` và anten mạch vòng in trực tiếp trên bo module.
4. **Động cơ Servo MG90S:** Gồm 4 khối chính: động cơ DC mini, hộp giảm tốc bánh răng kim loại (tăng mô-men xoắn lên `1,8–2,2 kgf·cm`), chiết áp hồi tiếp vị trí góc quay, và mạch điều khiển cầu H so sánh độ rộng xung PWM (chu kỳ 20 ms / 50 Hz, xung 1–2 ms tương ứng góc quay).
5. **Camera USB Genius FaceCam 1000X:** Cảm biến ảnh CMOS 720p, ống kính tiêu cự cố định và mạch mã hóa chuẩn UVC hỗ trợ định dạng `MJPG` qua USB 2.0 (tránh nghẽn băng thông như YUYV).

### 3.3. Cơ sở khối lượng tính toán để chọn Jetson Nano (AI) và Arduino Uno (MCU)

#### a) Ước lượng khối lượng tính toán AI trên Jetson Nano
Công thức tính tải tính toán [P14]:
$$\text{Load (GFLOPs/s)} = \left(\sum_{i} \text{FLOPs}_i \times f_i\right) \times \text{FPS}$$

| Mô hình AI (thực dùng trong `Smart-Lock-Brain`) | GFLOPs / lần chạy | Tần suất chạy / khung ($f_i$) | GFLOPs trung bình / khung | Cơ sở |
|---|---:|---:|---:|---|
| `YOLOv4-tiny-3l-face` (320×320) | 4,100 | 1/3 (mỗi 3 khung) | 1,367 | Các khung giữa bám vết bằng IoU Tracker |
| `SFace / MobileFaceNet` (112×112) | 0,224 | 1 (tối đa 1 mặt/khung) | 0,224 | Kiến trúc MobileFaceNet [P03, P09] |
| `MiniFASNet V2 + V1SE` (80×80) | 0,081 | 2 (ensemble 2 scale) | 0,162 | Silent-Face-Anti-Spoofing [G05] |
| **Tổng tải trung bình / khung** | — | — | **1,753** | — |

Với mục tiêu `FPS = 10`, tải tính toán cần thiết là:
$$\text{Load} = 1,753 \times 10 = 17,53\ \text{GFLOPs/s}$$
So với năng lực tính toán lý thuyết đỉnh của **Jetson Nano là `472 GFLOPS (FP16)`** (hoặc `236 GFLOPS` ở FP32), tải mô hình chỉ chiếm **~3,7% đỉnh FP16**. Điều này chứng minh phần cứng Jetson Nano dư biên độ để chạy đồng thời cả 3 mô hình khi tối ưu qua TensorRT FP16.

#### b) Cơ sở định lượng chọn MCU Arduino Uno (ATmega328P)

| Tiêu chí | Nhu cầu thực tế của hệ thống | Khả năng của ATmega328P [P15] | Đánh giá |
|---|---|---|---|
| **Chân GPIO / Ngoại vi** | 4 SPI + 1 RST (RC522) + 1 PWM (MG90S) + 1 GPIO (Exit) + 2 UART = **9 chân** | 14 GPIO (6 PWM), 1 SPI, 1 USART | **Đạt** (dùng 64%, còn dư chân mở rộng) |
| **Băng thông UART** | Khung 5–15 byte, poll 500 ms (~40 B/s ≈ 400 bps) | USART phần cứng tới `115.200 bps` | **Đạt** (<0,5% tải; truyền 15B mất ~1,3 ms) |
| **Tốc độ SPI** | Đọc UID thẻ 4–10 byte | SPI phần cứng 4–8 MHz | **Đạt** (đọc xong < 5 ms, không chặn timer) |
| **Bộ nhớ Flash / SRAM** | Firmware `SmartLock_Uno_Firmware` (~11 KB Flash, ~0,8 KB SRAM) | 32 KB Flash / 2 KB SRAM | **Đạt** (<40%, dùng mảng tĩnh, không `malloc`) |

### 3.4. Sơ đồ cấp nguồn và Quy tắc nối dây phần cứng
Nguyên mẫu của nhóm được lắp ráp bằng phương pháp **nối dây trực tiếp giữa các module phần cứng** (không chế tạo mạch in PCB / phíp đồng), tối ưu sự gọn nhẹ và dễ kiểm tra sửa lỗi:
- **Jetson Nano cấp nguồn chính cho toàn hệ thống:** Jetson Nano sử dụng nguồn chính `5 V – 4 A` qua jack tròn DC (cắm jumper J48) để đảm bảo đủ công suất khi chạy AI và đồng thời cấp nguồn cho Arduino Uno thông qua cáp USB Serial.
- **Cấp nguồn cho module RFID MFRC522:** Module MFRC522 được cấp nguồn trực tiếp từ chân **3,3 V** trên bo Arduino Uno (đúng dải điện áp `2,5–3,3 V` theo datasheet [P12]) và nối dây SPI tới các chân `D10 (SS), D9 (RST), D11 (MOSI), D12 (MISO), D13 (SCK)`.
- **Cấp nguồn cho động cơ Servo MG90S:** Chân nguồn của Servo MG90S được cấp trực tiếp từ chân **5 V** trên bo Arduino Uno (chân tín hiệu PWM nối `D6`). Với tải chốt nhẹ trên mô hình thử nghiệm, nhóm **đã test thực tế và hệ thống vận hành ổn định, không bị reset bo**. *(Hướng phát triển: khi mở rộng sang chốt khóa cơ nặng hoặc khóa điện từ công suất lớn hơn, sẽ tách nguồn 5 V/12 V riêng để đảm bảo an toàn dòng).*
- **Quy tắc đi dây:** Các dây tín hiệu và dây nguồn được bó gọn, đánh dấu rõ màu dây (VCC/GND/tín hiệu) và kiểm tra độ chắc chắn của các đầu cắm jumper trước khi chạy thử để tránh lỏng tiếp xúc hoặc chạm chập.

---

## CHƯƠNG 4. CHI TIẾT THIẾT KẾ CÁC MODULE VÀ CÔNG THỨC TRÍCH NGUỒN

### 4.1. Module 1: AI Nhận diện khuôn mặt & Chống giả mạo (Phụ trách: Nhân — TV1)
Pipeline AI trong `Smart-Lock-Brain` được thiết kế chạy thưa (sparse execution) và bỏ phiếu theo cửa sổ thời gian (temporal voting) để tối ưu tốc độ và chống nhiễu từng khung hình:
1. **Phát hiện & Bám vết:** `YOLOv4-tiny-3l-face` (320×320, Darknet → ONNX opset 11) chạy mỗi 3 khung hình, kết hợp `IouTracker` (`iou_threshold = 0,3`, `start_score = 0,7`).
2. **Chống giả mạo (LivenessGate):** Chỉ những mặt đạt kích thước `≥ 30 px` mới được đưa qua ensemble 2 mạng `MiniFASNetV2` (crop scale `2,7`, 80×80) và `MiniFASNetV1SE` (crop scale `4,0`, 80×80). Kết quả lấy trung bình xác suất lớp người thật (`real_class = 1`) và bỏ phiếu trên cửa sổ `window = 5`, `min_votes = 2`. Mặt giả mạo bị loại ngay, không đi qua bước nhận diện.
3. **Nhận diện (IdentityResolver):** Mặt thật được cắt về `112×112` đưa qua `SFace` (`face_recognition_sface_2021dec.onnx`, backbone MobileFaceNet) thu vector đặc trưng 128 chiều chuẩn hóa $L_2$. Điểm khớp của mỗi thành viên là trung bình `top_k = 3` mẫu gần nhất trong `data/gallery/<name>.npy`.

**Các công thức toán học áp dụng (kèm nguồn trích dẫn):**
- **Độ tương đồng Cosine** (*Nguồn: Deng et al., ArcFace, CVPR 2019 [P01]; Zhong et al., SFace, IEEE TIP 2021 [P09]*):
  $$s(\mathbf{a}, \mathbf{b}) = \frac{\mathbf{a} \cdot \mathbf{b}}{\|\mathbf{a}\| \|\mathbf{b}\|}, \quad \text{Chấp nhận khi } s \ge T$$
- **Đánh giá hiệu năng nhận diện sinh trắc học** (*Nguồn: Tiêu chuẩn quốc tế ISO/IEC 19795-1 [P11]*):
  $$\text{FAR} = \frac{\text{FP}}{\text{FP} + \text{TN}}, \quad \text{FRR} = \frac{\text{FN}}{\text{FN} + \text{TP}}, \quad \text{TAR} = 1 - \text{FRR}$$
- **Đánh giá chống giả mạo khuôn mặt** (*Nguồn: Tiêu chuẩn quốc tế ISO/IEC 30107-3 [P11]*):
  $$\text{APCER} = \frac{N_{\text{spoof accepted}}}{N_{\text{spoof total}}}, \quad \text{BPCER} = \frac{N_{\text{live rejected}}}{N_{\text{live total}}}, \quad \text{ACER} = \frac{\text{APCER} + \text{BPCER}}{2}$$
- **Hiệu chuẩn ước lượng khoảng cách Pinhole** (*Nguồn: Hartley & Zisserman, Multiple View Geometry; cài đặt trong `src/tools/calibrate_distance.py`*):
  $$f_{\text{px}} = \frac{W_{\text{px\_cal}} \cdot D_{\text{cal}}}{W_{\text{real}}}, \quad D = \frac{f_{\text{px}} \cdot W_{\text{real}}}{W_{\text{px}}}$$

### 4.2. Module 2: Giao tiếp USB Serial Jetson ↔ Arduino (Phụ trách: Khánh — TV2)
Hợp nhất giao thức nhị phân theo đặc tả `Smart-Lock-Brain/docs/smartlock/PLAN.md §10.4` ở tốc độ **`115200 baud, 8N1`**:
- **Khung Request (Jetson → Uno, 5 byte):** `[0xA6 | seq | cmd | arg | crc8]` với `cmd` ∈ `{0x01 LOCK, 0x02 UNLOCK, 0x03 STATUS, 0x04 REGISTER}`.
- **Khung Reply / Event (Uno → Jetson, 6 byte):** `[0x6A | seq | result | state | remaining | crc8]` với `result` ∈ `{0x00 OK, 0x01 REJECTED, 0x02 EVENT, 0x03 FAULT}`.
- **Khung Card (Uno → Jetson, 15 byte):** `[0x6B | seq | purpose | uid_len | uid[0..9] | crc8]`.
- **Mã kiểm lỗi CRC-8** (*Nguồn: Chuẩn CRC-8-CCITT / SMBus, ITU-T I.432.1*): Sử dụng đa thức sinh $G(x) = x^8 + x^2 + x + 1$ (`0x07`), giá trị khởi tạo `0x00`, không đảo bit, không XOR cuối. Mọi khung sai byte đầu hoặc sai CRC đều bị hủy bỏ và đồng bộ lại theo từng byte.
- **Heartbeat & Tự kết nối lại:** Jetson gửi `STATUS` mỗi `500 ms`; nếu quá `1.000 ms` không có phản hồi thì chuyển trạng thái sang `UNKNOWN`. Lớp `UsbLink` (`src/arduino/lock_control/usb_link.py`) tự động kết nối lại sau `1,5 s` nếu cáp USB bị rút/cắm lại (đáp ứng `FR-05 ≤ 3 s`).

### 4.3. Module 3: Đọc thẻ RFID & Nhật ký SQLite (Phụ trách: Đức Anh — TV3)
- **Đọc thẻ & Chống lặp:** Arduino đọc thẻ qua SPI (module `rfid_reader.cpp`), hỗ trợ UID độ dài `4, 7, 10 byte`, chống gửi lặp trong `1,5 s` khi người dùng giữ thẻ lâu trên đầu đọc.
- **Cơ chế Thẻ Master:** Thẻ Master không bao giờ mở khóa; khi quẹt Thẻ Master, Jetson gửi `LOCK` rồi `REGISTER (30 s)` để đăng ký trực tiếp thẻ mới hoặc khuôn mặt mới tại cửa.
- **Phân tích bảo mật RFID:** Theo nghiên cứu của de Koning Gans et al. (CARDIS 2008 [P08]), thẻ MIFARE Classic có thể bị đọc/nhân bản UID. Do đó trong bài tập lớn, danh sách trắng luôn đặt tập trung tại Jetson (không để Arduino tự quyết định), Thẻ Master được tách riêng, và hệ thống sẵn sàng mở rộng chế độ xác thực 2 yếu tố (Thẻ + Mặt).
- **Nhật ký SQLite (`FR-06`):** Cài đặt tại `src/access/history.py` lưu vào `access_history.db` với bảng:
  `access_history(id, timestamp, user_name, method ['FACE'|'RFID'|'EXIT_BTN'], uid, decision ['AUTHORIZED'|'DENIED'])`.

### 4.4. Module 4: Chấp hành Khóa MG90S, Nút Exit & An toàn (Phụ trách: Tuyết — TV4)
- Firmware Arduino được module hóa gồm `SmartLock_Uno_Firmware.ino`, `config.h`, `protocol.h/.cpp`, `lock_control.h/.cpp`, `rfid_reader.h/.cpp`, điều khiển Servo MG90S qua chân `D6` (`0°` = khóa, `90°` = mở).
- **Không dùng `delay()`:** Toàn bộ bộ định thời mở khóa `5 s`, chống dội nút nhấn Exit `D4` (`50 ms`), và bộ đếm watchdog `2 s` đều dùng `millis()` không chặn, đảm bảo không bỏ lỡ gói tin UART hay lần quẹt thẻ RFID nào.
- **An toàn Fail-secure (`NFR-03`):** Khởi động ở trạng thái khóa (`0°`). Khi đang mở theo lệnh Jetson mà quá `2 s` không nhận được khung hợp lệ từ Jetson, Arduino tự động đóng chốt và gửi gói `EVENT`.

---

## CHƯƠNG 5. KẾT QUẢ KIỂM THỬ VÀ KHUNG ĐO ĐẠC THỰC NGHIỆM (TRƯỚC & SAU HIỆU CHUẨN)

### 5.1. Kết quả kiểm thử phần mềm và tích hợp ban đầu đã đạt được
1. **Kiểm thử đơn vị (Unit Test):**
   - Bộ kiểm thử của `Smart-Lock-Brain`: **250+ unit test đạt** cho toàn bộ pipeline AI, tracker, liveness, gallery, card store, registration và binary protocol.
   - Kiểm thử module mới bổ sung (`test_usb_and_history.py`): **2/2 test đạt** cho `UsbLink` (kiểm tra thời gian chờ boot 2 s, truyền/nhận khung nhị phân, tự động kết nối lại sau ngắt USB trong 1,5 s) và `AccessHistory` (ghi/đọc SQLite cho sự kiện `FACE` và `RFID`).
2. **Kiểm chứng xuất mô hình ONNX (`verify_onnx`):** So sánh trực tiếp Darknet vs ONNX trên 333 khung video `vid-apec.mp4` (320×320): **4.417/4.417 phát hiện khớp tuyệt đối**, sai lệch tọa độ hộp lớn nhất chỉ `0,0002 px` và sai lệch điểm tin cậy `1,2×10⁻⁷`.
3. **Kiểm chứng phần cứng bước đầu:**
   - Jetson Nano (`JetPack 4.6.1`, `TensorRT 8.2.1`) chạy thử thành công `trtexec --fp16` (`0,28 ms` trên MNIST).
   - Jetson Nano đã giao tiếp thành công với Arduino Uno qua cổng USB Serial.
   - Module RFID RC522 (cấp 3,3 V trên Arduino) đã đọc và truyền được mã UID thẻ lên terminal của Jetson Nano.
   - Servo MG90S (cấp 5 V trên Arduino) đã test chạy thực tế ổn định với Jetson Nano cấp nguồn chính qua USB.

### 5.2. Khung đo đạc thực nghiệm: Xử lý dữ liệu TRƯỚC và SAU hiệu chuẩn
> **Lưu ý:** Nhóm chưa tiến hành đợt đo thực nghiệm tổng thể trên mạch thật; các bảng dưới đây đã chuẩn hóa sẵn điều kiện đo (`300 ± 50 lux`, khoảng cách `0,5 m`, nhìn thẳng) để nhóm điền số liệu đo thực tế.

#### Bảng 5.1. Hiệu chuẩn ngưỡng quyết định khuôn mặt $T$ (FR-02 — 100 lần chính chủ + 100 lần người lạ)

| Cấu hình ngưỡng Cosine $T$ | TP (Đúng người) | FN (Từ chối nhầm) | FP (Nhận nhầm người lạ) | TN (Chặn người lạ) | **TAR (%)** | **FRR (%)** | **FAR (%)** | Nhận xét |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| **Trước hiệu chuẩn** ($T = 0,363$, mặc định SFace) | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | Ngưỡng gốc huấn luyện cho ảnh căn chỉnh 5 điểm, dễ tăng FAR khi dùng box crop |
| **Trung gian** ($T = 0,50$) | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | Giảm FAR so với 0,363 |
| **Sau hiệu chuẩn** ($T = 0,55$ hoặc $T_{\text{opt}}$) | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền ≥ 95%]` | `[Điền ≤ 5%]` | `[Điền ≤ 1%]` | Đạt mục tiêu FR-02 |

#### Bảng 5.2. Hiệu năng FPS & Độ trễ Trước và Sau tối ưu trên Jetson Nano (NFR-01)

| Cấu hình suy luận trên Jetson Nano | Độ phân giải | FPS trung bình | Độ trễ nhận diện mặt (ms) | Độ trễ toàn trình Mặt (s) | Độ trễ toàn trình Thẻ (s) | Ghi chú |
|---|---|---:|---:|---:|---:|---|
| **Trước tối ưu** (`cv2.dnn` CPU) | 640×480 | `[Điền]` | `[Điền]` | `[Điền]` | `[Điền]` | Chạy thuần CPU ARM |
| **Sau tối ưu** (`TensorRT FP16` GPU) | 640×480 | `[Điền ≥ 10]` | `[Điền]` | `[Điền ≤ 1,5]` | `[Điền ≤ 0,8]` | Dùng 128 nhân Maxwell GPU |

#### Bảng 5.3. Tổng hợp kết quả đo các chức năng còn lại (FR-03, FR-04, FR-05, FR-07, NFR-03, NFR-04)

| Hạng mục đo | Số lần thử | Điều kiện đo | Chỉ tiêu | Kết quả đo thực tế | Đánh giá |
|---|---:|---|---|---|---|
| Chống giả mạo ảnh in / điện thoại (`FR-03`) | 25 ảnh in + 25 điện thoại | 300 ± 50 lux, 0,5 m | Chặn ≥ 90% (APCER ≤ 10%) | `[Điền]` | `[Đạt / Chưa]` |
| Đọc thẻ RFID hợp lệ / thẻ lạ (`FR-04`) | 100 hợp lệ + 100 lạ | Khoảng cách 1–3 cm | Đúng ≥ 98%; lạ chặn 100% | `[Điền]` | `[Đạt / Chưa]` |
| Truyền khung UART CRC-8 & tự kết nối (`FR-05`) | 1.000 khung + 10 lần rút USB | 115200 baud | 0 lỗi; kết nối lại ≤ 3 s | `[Điền]` | `[Đạt / Chưa]` |
| Tự khóa sau 5 s & Nút Exit (`FR-07`) | 30 lần mỗi loại | Nguồn 5 V trên Arduino (Jetson cấp qua USB) | 5,0 ± 0,2 s; mở ≤ 0,5 s | `[Điền]` | `[Đạt / Chưa]` |
| Watchdog mất USB (`NFR-03`) & Ổn định nguồn (`NFR-04`) | 10 lần rút USB; kiểm tra chạy tải | Servo quay chốt mô hình | Tự khóa ≤ 2 s; không reset bo | `[Điền]` | `[Đạt / Chưa]` |

---

## CHƯƠNG 6. KẾT LUẬN VÀ HƯỚNG PHÁT TRIỂN

Bài tập lớn đã xây dựng hoàn chỉnh cơ sở khảo sát thị trường (13 sản phẩm, chọn Hikvision DS-K1T343MX làm mẫu chuẩn), xác lập kiến trúc phân tầng Jetson Nano – Arduino Uno với đầy đủ cơ sở tính toán phần cứng/MCU và hợp nhất giao thức nhị phân CRC-8 115200 baud.

**Các công việc ưu tiên tiếp theo để hoàn tất nghiệm thu:**
1. Hoàn thiện cố định mô hình cửa và bó gọn toàn bộ dây nối giữa Jetson Nano, Arduino Uno, MFRC522, MG90S và nút Exit (Tuyết).
2. Nạp firmware module hóa `SmartLock_Uno_Firmware` và chạy `Smart-Lock-Brain` với `backend: usb` trên Jetson Nano (Khánh, Đức Anh, Nhân).
3. Triển khai TensorRT FP16 cho 3 file ONNX trên Jetson Nano (Nhân).
4. Thực hiện đầy đủ bộ phép đo tại Chương 5 (trước và sau hiệu chuẩn ngưỡng $T$, đo FPS, đo 100 lần RFID, đo 8 giờ liên tục) để điền số liệu thật vào báo cáo và slide bảo vệ.

---

## TÀI LIỆU THAM KHẢO

- **[P01]** J. Deng, J. Guo, N. Xue, S. Zafeiriou, *"ArcFace: Additive Angular Margin Loss for Deep Face Recognition"*, CVPR 2019 (arXiv:1801.07698).
- **[P02]** J. Guo et al., *"Sample and Computation Redistribution for Efficient Face Detection (SCRFD)"*, ICLR 2022 (arXiv:2105.04714).
- **[P03]** S. Chen et al., *"MobileFaceNets: Efficient CNNs for Accurate Real-Time Face Verification on Mobile Devices"*, CCBR 2018 (arXiv:1804.07573).
- **[P04]** Z. Yu et al., *"Searching Central Difference Convolutional Networks for Face Anti-Spoofing"*, CVPR 2020 (arXiv:2003.04092).
- **[P05]** Z. Ayop et al., *"Two-Factor Authentication Smart Entryway Using Modified LBPH Algorithm"*, IJWMN, 2024 (arXiv:2508.13617).
- **[P06]** N. Tkauc et al., *"Cloud-Based Face and Speech Recognition for Access Control Applications"*, arXiv:2004.11168, 2020.
- **[P07]** K. Khabarlak, L. Koriashkina, *"Mobile Access Control System Based on RFID Tags and Facial Information"*, Bulletin of NTU KhPI, 2020.
- **[P08]** G. de Koning Gans et al., *"A Practical Attack on the MIFARE Classic"*, CARDIS 2008, LNCS 5189.
- **[P09]** Y. Zhong, W. Deng et al., *"SFace: Sigmoid-Constrained Hypersphere Loss for Robust Face Recognition"*, IEEE TIP 2021 (arXiv:2205.12010).
- **[P10]** A. Bochkovskiy, C.-Y. Wang, H.-Y. M. Liao, *"YOLOv4: Optimal Speed and Accuracy of Object Detection"*, arXiv:2004.10934, 2020.
- **[P11]** ISO/IEC 19795-1 (*Biometric performance testing and reporting*) & ISO/IEC 30107-3 (*Biometric presentation attack detection*).
- **[P12]** NXP Semiconductors, *MFRC522 Standard performance MIFARE and NTAG frontend Datasheet*.
- **[P13]** TowerPro, *MG90S Micro Servo Datasheet*.
- **[P14]** NVIDIA Corporation, *Jetson Nano Developer Kit & Module Technical Specifications*.
- **[P15]** Microchip Technology, *ATmega328P 8-bit AVR Microcontroller Datasheet*.
