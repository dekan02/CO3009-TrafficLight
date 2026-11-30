#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>
#include "main.h"
#include "global.h"

#define DHT20_I2C_ADDR (0x38 << 1) // 0x70

/**
 * @brief  Khởi tạo cảm biến DHT20
 * @retval 0: Thành công, 1: Lỗi kết nối hoặc không phản hồi
 */
uint8_t DHT20_Init(void);

/**
 * @brief  Đọc nhiệt độ và độ ẩm trực tiếp từ DHT20 (hàm chuẩn theo đề bài)
 * @param  temp: Con trỏ lưu giá trị nhiệt độ (°C)
 * @param  humi: Con trỏ lưu giá trị độ ẩm (%)
 * @retval 0: Đọc thành công, 1: Lỗi đọc dữ liệu hoặc I2C
 */
uint8_t DHT20_Read(float *temp, float *humi);

/**
 * @brief  Gửi lệnh trigger đo 0xAC 0x33 0x00 (Non-blocking)
 * @retval 0: Thành công, 1: Lỗi
 */
uint8_t DHT20_TriggerMeasure(void);

/**
 * @brief  Đọc 7 byte kết quả sau khi đã đo xong (Non-blocking)
 * @param  temp: Con trỏ lưu giá trị nhiệt độ (°C)
 * @param  humi: Con trỏ lưu giá trị độ ẩm (%)
 * @retval 0: Thành công, 1: Cảm biến đang bận hoặc lỗi CRC/I2C
 */
uint8_t DHT20_GetResult(float *temp, float *humi);

/**
 * @brief  Task chạy định kỳ trong scheduler (chu kỳ 100ms = 10 ticks)
 *         Tự động trigger và đọc dữ liệu theo FSM non-blocking mỗi 2 giây,
 *         cập nhật trực tiếp vào 2 biến g_temp và g_humi trong global.c
 */
void DHT20_Task(void);

#endif /* INC_DHT20_H_ */
