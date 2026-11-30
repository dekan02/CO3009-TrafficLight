#include "dht20.h"

extern I2C_HandleTypeDef hi2c1;

/**
 * @brief Tính CRC-8 kiểm tra tính toàn vẹn gói dữ liệu DHT20
 *        Đa thức: x^8 + x^5 + x^4 + 1 (0x31), giá trị khởi tạo: 0xFF
 */
static uint8_t DHT20_CheckCRC(uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

uint8_t DHT20_Init(void)
{
    // Chờ sensor ổn định sau khi cấp nguồn
    HAL_Delay(100);

    // Kiểm tra sensor có sẵn sàng trên bus I2C không
    if (HAL_I2C_IsDeviceReady(&hi2c1, DHT20_I2C_ADDR, 3, 100) != HAL_OK) {
        return 1;
    }

    // Đọc byte trạng thái
    uint8_t status = 0;
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, &status, 1, 100) != HAL_OK) {
        return 1;
    }

    // Nếu bit hiệu chuẩn (bit 3) chưa bật, gửi lệnh khởi tạo thanh ghi theo datasheet
    if ((status & 0x18) != 0x18) {
        uint8_t init_cmd1[3] = {0x1B, 0x65, 0x00};
        uint8_t init_cmd2[3] = {0x1C, 0x65, 0x00};
        uint8_t init_cmd3[3] = {0x1E, 0x65, 0x00};

        HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, init_cmd1, 3, 50);
        HAL_Delay(10);
        HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, init_cmd2, 3, 50);
        HAL_Delay(10);
        HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, init_cmd3, 3, 50);
        HAL_Delay(10);
    }

    return 0;
}

uint8_t DHT20_TriggerMeasure(void)
{
    uint8_t cmd[3] = {0xAC, 0x33, 0x00};
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3, 50) != HAL_OK) {
        return 1;
    }
    return 0;
}

uint8_t DHT20_GetResult(float *temp, float *humi)
{
    uint8_t data[7];

    // Đọc 7 byte từ DHT20
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, data, 7, 50) != HAL_OK) {
        return 1;
    }

    // Byte 0: Bit 7 là cờ bận (1 = đang đo, 0 = đo xong)
    if ((data[0] & 0x80) != 0) {
        return 1;
    }

    // Kiểm tra CRC-8 (nếu CRC sai -> loại bỏ gói tin)
    if (DHT20_CheckCRC(data, 6) != data[6]) {
        return 1;
    }

    // Độ ẩm: 20 bit (data[1], data[2], 4 bit cao của data[3])
    uint32_t raw_humi = ((uint32_t)data[1] << 12) |
                        ((uint32_t)data[2] << 4)  |
                        ((uint32_t)data[3] >> 4);
    float h = ((float)raw_humi / 1048576.0f) * 100.0f;

    // Nhiệt độ: 20 bit (4 bit thấp của data[3], data[4], data[5])
    uint32_t raw_temp = (((uint32_t)data[3] & 0x0F) << 16) |
                        ((uint32_t)data[4] << 8)           |
                        (uint32_t)data[5];
    float t = ((float)raw_temp / 1048576.0f) * 200.0f - 50.0f;

    // Giới hạn giá trị hợp lệ
    if (h < 0.0f) h = 0.0f;
    if (h > 100.0f) h = 100.0f;
    if (t < -40.0f || t > 85.0f) {
        return 1;
    }

    if (temp != 0) {
        *temp = t;
    }
    if (humi != 0) {
        *humi = h;
    }

    // Cập nhật vào biến toàn cục
    g_temp = t;
    g_humi = h;

    return 0;
}

uint8_t DHT20_Read(float *temp, float *humi)
{
    // 1. Gửi lệnh đo
    if (DHT20_TriggerMeasure() != 0) {
        return 1;
    }

    // 2. Chờ cảm biến hoàn tất chuyển đổi (~75-80ms)
    HAL_Delay(80);

    // 3. Đọc dữ liệu và tính toán
    return DHT20_GetResult(temp, humi);
}

void DHT20_Task(void)
{
    // Task non-blocking gọi mỗi 100ms (10 tick):
    // Chu kỳ 2 giây gồm 20 bước:
    // - Bước 0: Gửi lệnh đo (trigger)
    // - Bước 1: Sau 100ms, đọc 7 byte kết quả, cập nhật g_temp & g_humi
    // - Bước 2..19: Chờ tới chu kỳ tiếp theo (không làm gì, không chiếm CPU)
    static uint8_t step = 0;

    if (step == 0) {
        DHT20_TriggerMeasure();
        step++;
    } else if (step == 1) {
        float t, h;
        DHT20_GetResult(&t, &h);
        step++;
    } else {
        step++;
        if (step >= 20) {
            step = 0;
        }
    }
}
