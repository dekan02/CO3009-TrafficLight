#include "dht20.h"

extern I2C_HandleTypeDef hi2c1;

static uint8_t check_crc(const uint8_t *data, uint8_t len)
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

static void reset_reg(uint8_t reg)
{
    uint8_t cmd[3] = {reg, 0x00, 0x00};
    uint8_t buf[3] = {0};

    HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3, 50);
    HAL_Delay(5);
    HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, buf, 3, 50);
    HAL_Delay(10);

    cmd[0] = (uint8_t)(0xB0 | reg);
    cmd[1] = buf[1];
    cmd[2] = buf[2];
    HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3, 50);
}

uint8_t DHT20_Init(void)
{
    uint8_t status = 0;

    HAL_Delay(100);

    if (HAL_I2C_IsDeviceReady(&hi2c1, DHT20_I2C_ADDR, 3, 100) != HAL_OK) {
        return 1;
    }

    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, &status, 1, 100) != HAL_OK) {
        return 1;
    }

    if ((status & 0x18) != 0x18) {
        reset_reg(0x1B);
        reset_reg(0x1C);
        reset_reg(0x1E);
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

    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, data, 7, 50) != HAL_OK) {
        return 1;
    }

    if ((data[0] & 0x80) != 0) {
        return 1;
    }

    if (check_crc(data, 6) != data[6]) {
        return 1;
    }

    uint32_t raw_humi = ((uint32_t)data[1] << 12) |
                        ((uint32_t)data[2] << 4)  |
                        ((uint32_t)data[3] >> 4);
    float h = ((float)raw_humi / 1048576.0f) * 100.0f;

    uint32_t raw_temp = (((uint32_t)data[3] & 0x0F) << 16) |
                        ((uint32_t)data[4] << 8)           |
                        (uint32_t)data[5];
    float t = ((float)raw_temp / 1048576.0f) * 200.0f - 50.0f;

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

    return 0;
}

uint8_t DHT20_Read(float *temp, float *humi)
{
    if (DHT20_TriggerMeasure() != 0) {
        return 1;
    }

    HAL_Delay(80);

    for (uint8_t retry = 0; retry < 3; retry++) {
        if (DHT20_GetResult(temp, humi) == 0) {
            return 0;
        }
        HAL_Delay(10);
    }

    return 1;
}

void DHT20_Task(void)
{
    static uint8_t step = 0;

    if (step == 0) {
        DHT20_TriggerMeasure();
        step = 1;
    } else if (step == 1) {
        DHT20_GetResult(&g_temp, &g_humi);
        step = 2;
    } else {
        step++;
        if (step >= 20) {
            step = 0;
        }
    }
}
