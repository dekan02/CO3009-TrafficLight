# CO3009 - Hệ thống đèn giao thông 2 tuyến đường

Bài tập lớn môn Vi xử lý - Vi điều khiển (CO3009), chạy trên mạch XNUCLEO-F103RB (STM32F103RB, Cortex-M3, 64 MHz).

Thành viên: Nguyễn Đình Khang, Trần Văn Thành.

## Chức năng

- Chế độ Auto: chạy tuần tự R1 xanh, R1 vàng, R2 xanh, R2 vàng. Mặc định đỏ 5 giây, xanh 3 giây, vàng 2 giây.
- Chế độ Manual: giữ trạng thái đèn đang có, nhấn BTN_2 để đổi quyền đi sang tuyến kia (luôn qua đèn vàng). Sau 30 giây không thao tác thì tự về Auto.
- Chế độ Tuning: chỉnh thời gian đỏ, xanh, vàng trong khoảng 1 đến 99 giây, ràng buộc đỏ = xanh + vàng. Giá trị sai bị từ chối và giữ nguyên giá trị cũ.
- Đo nhiệt độ, độ ẩm bằng DHT20 và hiển thị lên LCD 16x2 ở chế độ Auto và Manual.
- Bộ định thời biểu (scheduler) tự viết, nhịp 10 ms từ TIM2, các máy trạng thái không gọi trực tiếp HAL.

## Phần cứng

| Nhãn trên mạch | Chân MCU | Chức năng |
| --- | --- | --- |
| D3 | PB3 | Đèn tuyến 1, bit A |
| D4 | PB5 | Đèn tuyến 1, bit B |
| D5 | PB4 | Đèn tuyến 2, bit A |
| D6 | PB10 | Đèn tuyến 2, bit B |
| D7 | PA8 | Nút BTN_1 |
| D8 | PA9 | Nút BTN_2 |
| D9 | PC7 | Nút BTN_3 |
| D10 | PB6 | Nút BTN_4 |
| SCL | PB8 | I2C1 (DHT20, LCD) |
| SDA | PB9 | I2C1 (DHT20, LCD) |

Mã 2 bit của mỗi bộ đèn trong code: đỏ (A=0, B=1), xanh (A=1, B=0), vàng (A=1, B=1), tắt (A=0, B=0). Quy ước này và mức logic tích cực thấp của nút nhấn chưa được kiểm tra trên mạch thật. Địa chỉ I2C của DHT20 (0x38) và LCD (tự dò 0x27 rồi 0x3F) cũng cần xác nhận khi chạy thật.

Hai chân PB3 và PB4 là chân JTAG mặc định nên dự án dùng chế độ gỡ lỗi SWD.

## Cấu trúc thư mục

```
CO3009-TrafficLight/
    CO3009-TrafficLight.ioc    cấu hình chân và ngoại vi (STM32CubeMX)
    STM32F103RBTX_FLASH.ld
    Core/
        Inc/                   global.h, main.h, dht20.h, lcd.h, ...
        Src/
            main.c, global.c
            scheduler.c, software_timer.c
            button.c, traffic_light.c
            dht20.c, lcd.c
            fsm_auto.c, fsm_manual.c, fsm_tuning.c
    Drivers/                   HAL và CMSIS của ST
    Proteus/                   file mô phỏng
```

global.h chứa kiểu dữ liệu, hằng số, biến dùng chung (chế độ, trạng thái đèn, ba thời gian) và nguyên mẫu hàm của toàn dự án.

## Build và nạp chương trình

Cần STM32CubeIDE và cáp USB nối mạch (có sẵn ST-LINK).

1. Clone repo, chuyển sang nhánh develop hoặc checkout tag v1.0-final.
2. Trong STM32CubeIDE chọn File, Import, Existing Projects into Workspace rồi chọn thư mục repo.
3. Nhấn Build (Ctrl+B). Kết quả gồm file .elf và .hex trong thư mục Debug.
4. Nối mạch bằng USB rồi nhấn Run để nạp từ CubeIDE.
5. Cách khác: mở file .hex bằng STM32CubeProgrammer, chọn ST-LINK, nhấn Download.

Chưa nạp thử trên mạch thật, các bước trên theo quy trình chuẩn của công cụ.

## Vận hành

Sau khi cấp điện hệ thống vào chế độ Auto, R1 xanh, R2 đỏ.

- BTN_1 ở Auto: sang Manual.
- BTN_1 ở Manual: sang Tuning.
- Manual: BTN_2 đổi quyền đi sang tuyến còn lại.
- Tuning: BTN_2 chọn màu đỏ, xanh, vàng. BTN_3 tăng 1 giây, BTN_4 giảm 1 giây. BTN_1 xác nhận và về Auto nếu đỏ = xanh + vàng, ngược lại LCD báo INVALID VALUES trong 2 giây và ở lại Tuning.

## Tài liệu

Báo cáo LaTeX viết trên Prism, bản PDF nộp theo yêu cầu của đề bài.
