#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f10x.h"

/* ================= 本板引脚（立创EDA 电机驱动V1.0 网络） =================
 *  PA0 -> 网络 PWMA -> 74LS08 1A -> PWM1 -> HIP4082 的 AHI + BLI
 *  PA1 -> 网络 PWMB -> 74LS08 2A -> PWM2 -> HIP4082 的 BHI + ALI
 *
 *  两路 PWM 全桥驱动：
 *    PWMA 出波、PWMB 为低  -> 正转
 *    PWMB 出波、PWMA 为低  -> 反转
 *    两路都低              -> 滑行（自由停车）
 *    两路都高              -> 能耗制动
 *  注意：板上必须已把 AHI(2脚/BHI)、BLI、ALI 按上述接到 PWM1/PWM2，
 *        原图 AHI/BHI 直接挂在 +12V 上是错的，会把上下管同时打开。
 * ====================================================================== */

#define MOTOR_PWM_TIM        TIM2
#define MOTOR_PWM_TIM_CLK    RCC_APB1Periph_TIM2

#define MOTOR_PWM_PORT       GPIOA
#define MOTOR_PWM_CLK        RCC_APB2Periph_GPIOA
#define MOTOR_PWM_A_PIN      GPIO_Pin_0        /* PA0 = TIM2_CH1 = PWMA */
#define MOTOR_PWM_B_PIN      GPIO_Pin_1        /* PA1 = TIM2_CH2 = PWMB */
#define MOTOR_PWM_PIN        MOTOR_PWM_A_PIN   /* 兼容旧名字 */

/* PWM 20kHz：72MHz/(71+1)=1MHz，1MHz/(49+1)=20kHz */
#define MOTOR_PWM_PSC        71
#define MOTOR_PWM_ARR        49

void Motor_Init(void);

/* speed: -1000 ~ +1000，正负表方向，绝对值表占空比千分比 */
void Motor_SetSpeed(int16_t speed);

/* 能耗制动：两路都拉满，电机两端短接 */
void Motor_Brake(void);

#endif
