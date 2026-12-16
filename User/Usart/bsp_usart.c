#include "bsp_usart.h"

volatile char usart_rx_buf[USART_RX_BUF_SIZE];
volatile u8   usart_rx_len = 0;
volatile u8   usart_rx_flag = 0;

void USART_Config(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(USART_GPIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(USARTx_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART_GPIO_PORT, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USARTx, &USART_InitStructure);

    USART_ITConfig(USARTx, USART_IT_RXNE, ENABLE);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitStructure.NVIC_IRQChannel                   = USARTx_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USARTx, ENABLE);
}

void USART_SendChar(char c)
{
    while(USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET);
    USART_SendData(USARTx, (uint8_t)c);
}

void USART_SendString(char *str)
{
    while(*str)
    {
        USART_SendChar(*str++);
    }
}

/* 浮点转字符串发送，保留两位小数，不依赖 printf 和浮点库 */
void USART_SendFloat(float f)
{
    int32_t v;
    char buf[16];
    u8 i = 0, neg = 0;

    if(f < 0) { neg = 1; f = -f; }

    v = (int32_t)(f * 100.0f + 0.5f);

    if(neg) USART_SendChar('-');

    /* 整数部分 */
    {
        int32_t ip = v / 100;
        char tmp[10];
        u8 n = 0;

        if(ip == 0) tmp[n++] = '0';
        while(ip > 0) { tmp[n++] = '0' + ip % 10; ip /= 10; }
        for(i = n; i > 0; i--) USART_SendChar(tmp[i-1]);
    }

    USART_SendChar('.');
    USART_SendChar('0' + (v / 10) % 10);
    USART_SendChar('0' + v % 10);
    (void)buf;
}

/* FireWater：ch0,ch1,...\n */
void USART_SendFrame(float ch0, float ch1, float ch2, float ch3, float ch4)
{
    USART_SendFloat(ch0); USART_SendChar(',');
    USART_SendFloat(ch1); USART_SendChar(',');
    USART_SendFloat(ch2); USART_SendChar(',');
    USART_SendFloat(ch3); USART_SendChar(',');
    USART_SendFloat(ch4);
    USART_SendChar('\r');
    USART_SendChar('\n');
}

/* 主循环调用：把中断收到的一行拷出来解析 */
u8 USART_PollCommand(char *cmd_buf, u8 buf_size)
{
    u8 i, len;

    if(usart_rx_flag == 0) return 0;

    len = usart_rx_len;
    if(len > buf_size - 1) len = buf_size - 1;

    for(i = 0; i < len; i++)
    {
        cmd_buf[i] = usart_rx_buf[i];
    }
    cmd_buf[len] = '\0';

    usart_rx_flag = 0;
    usart_rx_len  = 0;

    return 1;
}
