#ifndef UART_APP_H
#define UART_APP_H

#include "stm32f1xx_hal.h"
#include "shared_data.h"

extern UART_HandleTypeDef huart3;

void UartRxTask_Main(void);
void UartTxTask_Main(void);

#endif /* UART_APP_H */
