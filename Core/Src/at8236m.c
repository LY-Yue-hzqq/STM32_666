// at8236m.c
#include "at8236m.h"

// 实例化电机控制结构体
Motor_HandleTypeDef hmotor = {0};

/**
  * @brief  电机底层外设初始化
  * @note   启动 PWM 输出和编码器定时器
  */
void Motor_Init(void)
{
    // 启动 PWM 输出
    HAL_TIM_PWM_Start(&MOTOR_PWM_TIM, MOTOR_PWM_CH1);
    HAL_TIM_PWM_Start(&MOTOR_PWM_TIM, MOTOR_PWM_CH2);

    // 初始化时让电机停止 (双高电平刹车)
    __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH1, PWM_PERIOD_ARR);
    __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH2, PWM_PERIOD_ARR);

    // 启动编码器接口
    HAL_TIM_Encoder_Start(&MOTOR_ENC_TIM, TIM_CHANNEL_ALL);

    // 清零编码器计数器
    __HAL_TIM_SET_COUNTER(&MOTOR_ENC_TIM, 0);
}

/**
  * @brief  设置电机转速和方向 (基于 AT8236 慢衰竭模式)
  * @param  pwm_val: 目标 PWM 值，范围 [-PWM_PERIOD_ARR, PWM_PERIOD_ARR]
  * 正数为正转，负数为反转，0为刹车
  */
void Motor_SetPWM(int16_t pwm_val)
{
    hmotor.pwm_input = pwm_val;

    // 限幅保护
    if (pwm_val > PWM_PERIOD_ARR)  pwm_val = PWM_PERIOD_ARR;
    if (pwm_val < -PWM_PERIOD_ARR) pwm_val = -PWM_PERIOD_ARR;

    /* AT8236 慢衰竭模式控制逻辑：
     * 正转: IN1 持续高电平(100%), IN2 输出倒置 PWM
     * 反转: IN2 持续高电平(100%), IN1 输出倒置 PWM
     * 停止: IN1 和 IN2 均为高电平 (刹车)
     */
    if (pwm_val > 0)
    {
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH1, PWM_PERIOD_ARR);
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH2, PWM_PERIOD_ARR - pwm_val);
    }
    else if (pwm_val < 0)
    {
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH1, PWM_PERIOD_ARR + pwm_val);
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH2, PWM_PERIOD_ARR);
    }
    else
    {
        // 速度为 0，执行急刹车
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH1, PWM_PERIOD_ARR);
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_PWM_CH2, PWM_PERIOD_ARR);
    }
}

/**
  * @brief  读取编码器计数值并清零计数器
  * @retval 相对上次读取的脉冲变化量 (带方向)
  */
int16_t Motor_ReadEncoder(void)
{
    // 获取 16 位定时器的计数值，强制转换为有符号的 int16_t 以自动处理溢出和反转
    int16_t count = (int16_t)__HAL_TIM_GET_COUNTER(&MOTOR_ENC_TIM);
}
