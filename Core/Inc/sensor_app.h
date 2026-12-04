#ifndef SENSOR_APP_H
#define SENSOR_APP_H

#include "stm32f1xx_hal.h"
#include "shared_data.h"
#include "main.h"

extern TIM_HandleTypeDef htim3;
extern ADC_HandleTypeDef hadc1;

void SensorTask_Main(void);

#endif /* SENSOR_APP_H */
