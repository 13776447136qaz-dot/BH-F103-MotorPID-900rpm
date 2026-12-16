/**
  ******************************************************************************
  * @file    stm32f10x_it.c
  * @brief   中断服务函数：TIM4 控制节拍 + USART2 接收
  ******************************************************************************
  */

#include "stm32f10x_it.h"
#include "bsp_ctrl_timer.h"
#include "bsp_usart.h"

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
    while(1)
    {}
}

void MemManage_Handler(void)
{
    while(1)
    {}
}

void BusFault_Handler(void)
{
    while(1)
    {}
}

void UsageFault_Handler(void)
{
    while(1)
    {}
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
}

/* ---------------- TIM4：10ms 控制节拍 ---------------- */
void TIM4_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET)
    {
        ctrl_tick = 1;
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
    }
}

/* ---------------- USART2：接收命令（板载 CH340） ---------------- */
extern volatile char usart_rx_buf[USART_RX_BUF_SIZE];
extern volatile u8   usart_rx_len;
extern volatile u8   usart_rx_flag;

void USART2_IRQHandler(void)
{
    char ch;

    if(USART_GetITStatus(USARTx, USART_IT_RXNE) != RESET)
    {
        ch = (char)USART_ReceiveData(USARTx);

        if(ch == '\r' || ch == '\n')
        {
            if(usart_rx_len > 0)
            {
                usart_rx_flag = 1;    /* 一帧结束，交给主循环解析 */
            }
        }
        else
        {
            if(usart_rx_flag == 0 && usart_rx_len < USART_RX_BUF_SIZE - 1)
            {
                usart_rx_buf[usart_rx_len++] = ch;
            }
        }

        USART_ClearITPendingBit(USARTx, USART_IT_RXNE);
    }
}
