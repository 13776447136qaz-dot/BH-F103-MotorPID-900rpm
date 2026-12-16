#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

/* 本板串口走 CH340，接的是 USART2：PA2=TX，PA3=RX（PA3 串了 R18 10Ω） */
#define USARTx              USART2
#define USARTx_CLK          RCC_APB1Periph_USART2
#define USARTx_IRQn         USART2_IRQn
#define USART_GPIO_CLK      RCC_APB2Periph_GPIOA
#define USART_GPIO_PORT     GPIOA
#define USART_TX_PIN        GPIO_Pin_2
#define USART_RX_PIN        GPIO_Pin_3

#define USART_BAUDRATE      115200

#define USART_RX_BUF_SIZE   64

void USART_Config(void);

void USART_SendChar(char c);
void USART_SendString(char *str);
void USART_SendFloat(float f);

/* VOFA+ FireWater：逗号分隔，回车换行结尾 */
void USART_SendFrame(float ch0, float ch1, float ch2, float ch3, float ch4);

/* 主循环调用，返回 1 表示收到一整条命令 */
u8   USART_PollCommand(char *cmd_buf, u8 buf_size);

#endif
