/**
  ******************************************************************************
  * @file    main.c
  * @brief   STM32F103RBT6 直流电机 PID 闭环调速（900rpm 档）
  *          按立创EDA"电机驱动V1.0"原理图改好的版本
  *
  *          电机 PWM : PA0 = PWMA(TIM2_CH1)  PA1 = PWMB(TIM2_CH2)
  *          编码器   : PA6 = TIM3_CH1        PA7 = TIM3_CH2
  *          串口     : PA2 = USART2_TX       PA3 = USART2_RX（板载 CH340 -> USB）
  *          母线电压 : PC3 = ADC1_IN13（100k/27k 分压）
  *          蜂鸣器   : PB6（本程序未使用）
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "bsp_motor.h"
#include "bsp_encoder.h"
#include "bsp_pid.h"
#include "bsp_usart.h"
#include "bsp_ctrl_timer.h"
#include "bsp_adc.h"

/* ===== 900rpm 档整定初值 ===== */
#define TARGET_RPM           900.0f
#define PID_KP_INIT          6.0f
#define PID_KI_INIT          1.0f
#define PID_KD_INIT          0.08f

/* ===== 低速死区补偿（占空比千分比）===== */
#define DEAD_ZONE            150.0f

/* ---------------- 全局变量 ---------------- */
PID_t g_pid;

float g_target_rpm = TARGET_RPM;
float g_actual_rpm = 0.0f;
float g_rpm_raw    = 0.0f;
float g_out        = 0.0f;

u8    g_openloop   = 0;      /* 1 = 开环调试模式 */
int16_t g_open_duty = 0;

/* 测速窗口：每 5 个 10ms 节拍 = 50ms 算一次转速 */
#define SPEED_SAMPLE_TICKS   5
#define SPEED_SAMPLE_S       0.050f

static u8      sample_cnt = 0;
static int32_t cnt_sum    = 0;

/* 上报周期：每 10 个节拍 = 100ms 一帧 */
static u8      send_cnt   = 0;

/* ---------------- 字符串转浮点（不依赖 atof） ---------------- */
static float StrToFloat(const char *s)
{
    float v = 0.0f, frac = 0.1f;
    u8 neg = 0, dot = 0;

    while(*s == ' ') s++;

    if(*s == '-') { neg = 1; s++; }
    if(*s == '+') { s++; }

    while(*s)
    {
        if(*s == '.') { dot = 1; s++; continue; }
        if(*s < '0' || *s > '9') break;

        if(dot == 0) v = v * 10.0f + (float)(*s - '0');
        else
        {
            v += (float)(*s - '0') * frac;
            frac *= 0.1f;
        }
        s++;
    }

    return neg ? -v : v;
}

static void Report_Params(void)
{
    USART_SendString("OK P="); USART_SendFloat(g_pid.Kp);
    USART_SendString(" I=");   USART_SendFloat(g_pid.Ki);
    USART_SendString(" D=");   USART_SendFloat(g_pid.Kd);
    USART_SendString(" T=");   USART_SendFloat(g_target_rpm);
    USART_SendString("\r\n");
}

/* ---------------- 命令解析 ---------------- */
static void Cmd_Process(char *cmd)
{
    float val;

    switch(cmd[0])
    {
        case 'P': case 'p':
            g_pid.Kp = StrToFloat(cmd + 2);
            Report_Params();
            break;

        case 'I': case 'i':
            g_pid.Ki = StrToFloat(cmd + 2);
            Report_Params();
            break;

        case 'D': case 'd':
            g_pid.Kd = StrToFloat(cmd + 2);
            Report_Params();
            break;

        case 'T': case 't':
            val = StrToFloat(cmd + 2);
            if(val < 0.0f)    val = 0.0f;
            if(val > 3000.0f) val = 3000.0f;
            g_target_rpm = val;
            Report_Params();
            break;

        case 'S': case 's':
            PID_Reset(&g_pid);
            USART_SendString("PID reset\r\n");
            break;

        case 'V': case 'v':
            USART_SendString("VBUS=");
            USART_SendFloat(ADC_Bus_ReadVolt());
            USART_SendString(" V\r\n");
            break;

        case 'M': case 'm':      /* 开环调试：M=500 直接给占空比 */
            val = StrToFloat(cmd + 2);
            if(val >  1000.0f) val =  1000.0f;
            if(val < -1000.0f) val = -1000.0f;
            g_open_duty = (int16_t)val;
            g_openloop  = 1;
            Motor_SetSpeed(g_open_duty);
            USART_SendString("OPENLOOP duty=");
            USART_SendFloat((float)g_open_duty);
            USART_SendString("\r\n");
            break;

        case 'C': case 'c':      /* 回到闭环 */
            g_openloop = 0;
            PID_Reset(&g_pid);
            USART_SendString("CLOSED LOOP\r\n");
            break;

        default:
            break;
    }
}

/* ---------------- 控制任务（10ms） ---------------- */
static void Control_Task(void)
{
    int32_t delta;

    delta = Encoder_ReadDelta();
    cnt_sum += delta;
    sample_cnt++;

    if(sample_cnt >= SPEED_SAMPLE_TICKS)
    {
        g_rpm_raw    = Encoder_CalcRpm(cnt_sum, SPEED_SAMPLE_S);
        cnt_sum      = 0;
        sample_cnt   = 0;

        /* 一阶低通，压掉量化噪声 */
        g_actual_rpm = g_actual_rpm * 0.7f + g_rpm_raw * 0.3f;
    }

    if(g_openloop)
    {
        /* 开环模式只管输出，转速照常测 */
        Motor_SetSpeed(g_open_duty);
        return;
    }

    g_out = PID_Calc(&g_pid, g_target_rpm, g_actual_rpm);

    /* 死区补偿：输出不为零但太小，抬到最小启动占空比 */
    if(g_out > 0.0f && g_out < DEAD_ZONE)  g_out = DEAD_ZONE;
    if(g_out < 0.0f && g_out > -DEAD_ZONE) g_out = -DEAD_ZONE;

    Motor_SetSpeed((int16_t)g_out);
}

/* ---------------- 主函数 ---------------- */
int main(void)
{
    char cmd_buf[32];

    Motor_Init();          /* PA0/PA1 双路 PWM，初始两路全低 */
    Encoder_Init();        /* TIM3 编码器接口模式 */
    USART_Config();        /* USART2 115200 */
    ADC_Bus_Init();        /* PC3 母线电压采样 */
    CtrlTimer_Init();      /* TIM4 10ms 节拍 */

    PID_Init(&g_pid, PID_KP_INIT, PID_KI_INIT, PID_KD_INIT, 1000.0f, -1000.0f);

    Motor_SetSpeed(0);

    USART_SendString("\r\nSTM32F103 PID Motor (HIP4082 bridge) Ready\r\n");
    USART_SendString("PWM PA0/PA1, ENC PA6/PA7, USART2 PA2/PA3\r\n");
    USART_SendString("Cmd: P= I= D= T= S  V(bus)  M=duty(openloop)  C(closedloop)\r\n");
    USART_SendString("VBUS=");
    USART_SendFloat(ADC_Bus_ReadVolt());
    USART_SendString(" V\r\n");

    while(1)
    {
        if(USART_PollCommand(cmd_buf, sizeof(cmd_buf)))
        {
            Cmd_Process(cmd_buf);
        }

        if(ctrl_tick)
        {
            ctrl_tick = 0;

            Control_Task();

            send_cnt++;
            if(send_cnt >= 10)
            {
                send_cnt = 0;
                /* VOFA+ FireWater：目标, 实际, 输出, Kp, Ki */
                USART_SendFrame(g_target_rpm, g_actual_rpm, g_out, g_pid.Kp, g_pid.Ki);
            }
        }
    }
}
