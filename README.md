# Bài tập lớn Môn học: Hệ thống Khóa cửa Thông minh (Face + RFID)

Kho lưu trữ **Tài liệu, Khảo sát thị trường, Báo cáo & Slide** của nhóm `team-nay-bi-ngoo`.

## Danh sách tài liệu trong kho này
- `BaoCao_KhoaThongMinh_Face_RFID.docx` — Báo cáo bài tập lớn đầy đủ (bản Microsoft Word)
- `BaoCao_KhoaThongMinh_Face_RFID.md` — Báo cáo bài tập lớn (bản Markdown)
- `01_KhaoSat_KienTruc_YeuCau_LinhKien_Updated.xlsx` — Khảo sát 13 sản phẩm thương mại, chọn mẫu tham chiếu, kiến trúc, phân công FR/NFR & cơ sở tính toán linh kiện/MCU
- `02_TaiLieu_GitHub_AnhXa_Updated.xlsx` — Danh mục 15 bài báo/datasheet, kho GitHub tham khảo & ánh xạ 4 module

## Liên kết các kho mã nguồn chính thức của nhóm
- **Jetson Nano (AI Nhận diện khuôn mặt, Chống giả mạo & Điều khiển trung tâm):** https://github.com/team-nay-bi-ngoo/Smart-Lock-Brain
- **Arduino Uno (Firmware module hóa: Giao tiếp USB Serial CRC-8, RFID MFRC522, Servo MG90S):** https://github.com/team-nay-bi-ngoo/HARDWARE-FIRMWARE
- **Shared AI Core & Khảo sát phần cứng Jetson:** https://github.com/team-nay-bi-ngoo/AI

## Phân công thành viên
| Thành viên | Mảng phụ trách chính | Yêu cầu phụ trách |
|---|---|---|
| **Nhân (TV1)** | AI & Thị giác máy tính trên Jetson Nano | FR-01, FR-02, FR-03 |
| **Khánh (TV2)** | Giao tiếp USB Serial Jetson ↔ Arduino & Độ trễ | FR-05, NFR-01 |
| **Đức Anh (TV3)** | Module đọc thẻ RFID (MFRC522) & Nhật ký SQLite | FR-04, FR-06 |
| **Tuyết (TV4)** | Module khóa Servo MG90S, nút Exit & Đấu nối phần cứng | FR-07, NFR-03, NFR-04 |
