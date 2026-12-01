#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>
#include "main.h"
#include "global.h"

#define DHT20_I2C_ADDR (0x38 << 1)

uint8_t DHT20_Init(void);
uint8_t DHT20_Read(float *temp, float *humi);
uint8_t DHT20_TriggerMeasure(void);
uint8_t DHT20_GetResult(float *temp, float *humi);
void DHT20_Task(void);

#endif
