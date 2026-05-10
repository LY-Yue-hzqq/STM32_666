// at8236m.h
#ifndef __AT8236M_H__
#define __AT8236M_H__

#include "main.h"
#include "tim.h"
#include "gpio.h"

/* ================== 1. 硬件资源宏定义 ================== */
/* PWM 定时器 (双电机共用 TIM2) */
#define MOTOR_PWM_TIM           htim2
#define MOTOR_L_PWM_CH          TIM_CHANNEL_1   // PA0 -> 左AT8236 IN2
#define MOTOR_R_PWM_CH          TIM_CHANNEL_2   // PA1 -> 右AT8236 IN2

/* 方向控制 GPIO */
#define MOTOR_L_DIR_PORT        GPIOB
#define MOTOR_L_DIR_PIN         GPIO_PIN_12     // PB12 -> 左AT8236 IN1
#define MOTOR_R_DIR_PORT        GPIOB
#define MOTOR_R_DIR_PIN         GPIO_PIN_13     // PB13 -> 右AT8236 IN1

/* 编码器定时器 */
#define MOTOR_L_ENC_TIM         htim3           // PA6, PA7
#define MOTOR_R_ENC_TIM         htim4           // PB6, PB7

/* ================== 2. 电机物理参数 ================== */
#define MOTOR_REDUCTION_RATIO   56.0f           // 减速比 1:56
#define MOTOR_ENCODER_LINES     11.0f           // 编码器线数
/* 四倍频模式下，电机输出轴转一圈的总脉冲 = 减速比 * 线数 * 4 */

#define PULSES_PER_REVOLUTION   (MOTOR_REDUCTION_RATIO * MOTOR_ENCODER_LINES * 4.0f)
// 计算结果: 28 * 13 * 4 = 1456 脉冲/转

/* ================== 3. 控制参数 ================== */
#define PWM_PERIOD_ARR          10000           // 与 CubeMX TIM2 的 ARR+1 一致
#define CALC_PERIOD_MS          10.0f           // 速度计算周期 (ms)

/* ================== 4. 电机ID枚举 ================== */
typedef enum {
    MOTOR_LEFT  = 0,
    MOTOR_RIGHT = 1,
    MOTOR_NUM   = 2
} Motor_ID;

/* ================== 5. 电机句柄结构体 ================== */
typedef struct {
    int16_t  pwm_input;       // 当前PWM设定值
    int16_t  encoder_count;   // 当前周期编码器增量
    int32_t  total_pulses;    // 累计脉冲数（位置闭环用）
    float    rpm;             // 实际转速 (RPM)
} Motor_HandleTypeDef;

extern Motor_HandleTypeDef hmotor[MOTOR_NUM];

/* ================== 6. 函数声明 ================== */
/* 底层电机控制 */
void    Motor_Init(void);
void    Motor_SetPWM(Motor_ID id, int16_t pwm_val);
int16_t Motor_ReadEncoder(Motor_ID id);
void    Motor_CalcRPM(void);

/* 高层小车运动封装 */
void    Car_SetSpeed(int16_t left_pwm, int16_t right_pwm);
void    Car_Stop(void);
void    Car_Forward(int16_t speed);
void    Car_Backward(int16_t speed);
void    Car_TurnLeft(int16_t speed);
void    Car_TurnRight(int16_t speed);

#endif /* __AT8236M_H__ */
