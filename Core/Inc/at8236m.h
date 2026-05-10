// at8236m.h
#ifndef __AT8236M_H__
#define __AT8236M_H__

#include "main.h"
#include "tim.h" // 包含CubeMX生成的定时器句柄

/* ================== 1. 硬件资源宏定义 ================== */
// PWM 定时器配置 (控制 AT8236 的 IN1 和 IN2)
#define MOTOR_PWM_TIM           htim2
#define MOTOR_PWM_CH1           TIM_CHANNEL_1 // 对应 IN1
#define MOTOR_PWM_CH2           TIM_CHANNEL_2 // 对应 IN2

// 编码器定时器配置
#define MOTOR_ENC_TIM           htim4

/* ================== 2. 电机物理参数宏定义 ================== */
// MG513X 电机参数
#define MOTOR_REDUCTION_RATIO   28.0f     // 齿轮组减速比 (1:28)
#define MOTOR_ENCODER_LINES     13.0f     // 编码器磁环线数 (13线霍尔编码器)
// 四倍频模式下，电机输出轴转动一圈的总脉冲数 = 减速比 * 线数 * 4
#define PULSES_PER_REVOLUTION   (MOTOR_REDUCTION_RATIO * MOTOR_ENCODER_LINES * 4.0f)
// 计算结果: 28 * 13 * 4 = 1456 脉冲/转

/* ================== 3. 控制参数宏定义 ================== */
// PWM 的最大值，需与 CubeMX 中定时器的 ARR 设置值保持一致
#define PWM_PERIOD_ARR          10000

// 速度计算周期 (毫秒)，即你调用 RPM 计算函数的频率
#define CALC_PERIOD_MS          10.0f

/* ================== 4. 结构体定义 ================== */
typedef struct {
    int16_t  pwm_input;      // 当前设定的PWM占空比值 (-PWM_PERIOD_ARR 到 PWM_PERIOD_ARR)
    int16_t  encoder_count;  // 当前周期内的编码器计数值 (带符号)
    int32_t  total_pulses;   // 累计运行脉冲数 (用于位置闭环)
    float    rpm;            // 当前实际转速 (转/分钟)
} Motor_HandleTypeDef;

extern Motor_HandleTypeDef hmotor;

/* ================== 5. 函数声明 ================== */
void Motor_Init(void);
void Motor_SetPWM(int16_t pwm_val);
int16_t Motor_ReadEncoder(void);
void Motor_CalcRPM(void);

#endif /* __AT8236M_H__ */
