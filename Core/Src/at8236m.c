// at8236m.c
#include "at8236m.h"

/* 双电机控制句柄数组 */
Motor_HandleTypeDef hmotor[MOTOR_NUM] = {0};

/**
  * @brief  电机底层外设初始化
  * @note   启动 PWM 输出和两路编码器定时器
  */
void Motor_Init(void)
{
    /* 启动 PWM 输出 */
    HAL_TIM_PWM_Start(&MOTOR_PWM_TIM, MOTOR_L_PWM_CH);
    HAL_TIM_PWM_Start(&MOTOR_PWM_TIM, MOTOR_R_PWM_CH);

    /* 初始化为停止状态：PWM=0，方向GPIO=低 */
    __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_L_PWM_CH, 0);
    __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, MOTOR_R_PWM_CH, 0);
    HAL_GPIO_WritePin(MOTOR_L_DIR_PORT, MOTOR_L_DIR_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_R_DIR_PORT, MOTOR_R_DIR_PIN, GPIO_PIN_RESET);

    /* 启动两路编码器接口 */
    HAL_TIM_Encoder_Start(&MOTOR_L_ENC_TIM, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&MOTOR_R_ENC_TIM, TIM_CHANNEL_ALL);

    /* 清零编码器计数 */
    __HAL_TIM_SET_COUNTER(&MOTOR_L_ENC_TIM, 0);
    __HAL_TIM_SET_COUNTER(&MOTOR_R_ENC_TIM, 0);
}

/**
  * @brief  设置指定电机的PWM和方向
  * @param  id: MOTOR_LEFT 或 MOTOR_RIGHT
  * @param  pwm_val: [-PWM_PERIOD_ARR, PWM_PERIOD_ARR]
  *                  > 0 正转, < 0 反转, = 0 停止
  */
void Motor_SetPWM(Motor_ID id, int16_t pwm_val)
{
    uint32_t pwm_ch;
    GPIO_TypeDef *dir_port;
    uint16_t dir_pin;

    /* 选择对应电机的硬件资源 */
    if (id == MOTOR_LEFT) {
        pwm_ch   = MOTOR_L_PWM_CH;
        dir_port = MOTOR_L_DIR_PORT;
        dir_pin  = MOTOR_L_DIR_PIN;
    } else {
        pwm_ch   = MOTOR_R_PWM_CH;
        dir_port = MOTOR_R_DIR_PORT;
        dir_pin  = MOTOR_R_DIR_PIN;
    }

    /* 保存当前PWM值 */
    hmotor[id].pwm_input = pwm_val;

    /* 限幅保护 */
    if (pwm_val >  PWM_PERIOD_ARR) pwm_val =  PWM_PERIOD_ARR;
    if (pwm_val < -PWM_PERIOD_ARR) pwm_val = -PWM_PERIOD_ARR;


    /* 根据正负设置方向并输出PWM */
    if (pwm_val > 0) {
        /* 正转：方向引脚拉高，PWM输出占空比 */
        HAL_GPIO_WritePin(dir_port, dir_pin, GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, pwm_ch, pwm_val);
    }
    else if (pwm_val < 0) {
        /* 反转：方向引脚拉低，PWM输出绝对值 */
        HAL_GPIO_WritePin(dir_port, dir_pin, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, pwm_ch, -pwm_val);

    }
    else {
        /* 停止：PWM输出0 */
        __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIM, pwm_ch, 0);
    }
}

/**
  * @brief  读取指定编码器的计数值并清零
  * @param  id: MOTOR_LEFT 或 MOTOR_RIGHT
  * @retval 相对上次读取的脉冲变化量 (带方向)
  */
int16_t Motor_ReadEncoder(Motor_ID id)
{

    TIM_HandleTypeDef *htim = (id == MOTOR_LEFT) ?
                              &MOTOR_L_ENC_TIM : &MOTOR_R_ENC_TIM;

    /* 读取16位计数值，强转int16_t自动处理溢出和反向 */
    int16_t count = (int16_t)__HAL_TIM_GET_COUNTER(htim);

    /* 读取后立即清零，方便下次计算增量 */
    __HAL_TIM_SET_COUNTER(htim, 0);

    /* 如果某个轮子装反了，可以在这里加负号修正方向 */
    // if (id == MOTOR_RIGHT) count = -count;

    return count;
}

/**
  * @brief  计算双电机实际转速 (RPM)
  * @note   需在 10ms 周期定时器中断中调用
  */
void Motor_CalcRPM(void)
{
    for (int i = 0; i < MOTOR_NUM; i++) {
        /* 1. 读取增量脉冲 */
        hmotor[i].encoder_count = Motor_ReadEncoder((Motor_ID)i);

        /* 2. 累加总脉冲（位置闭环用） */
        hmotor[i].total_pulses += hmotor[i].encoder_count;

        /* 3. 计算 RPM
         *    公式: (增量脉冲 / 一圈总脉冲) * (60000ms / 采样周期ms)
         */
        hmotor[i].rpm = ((float)hmotor[i].encoder_count / PULSES_PER_REVOLUTION)
                        * (60000.0f / CALC_PERIOD_MS);
    }
}

/* ==================== 高层封装：小车运动控制 ==================== */

/**
  * @brief  设置小车左右轮PWM (差速控制核心)
  * @param  left_pwm  左轮PWM值 [-10000, 10000]
  * @param  right_pwm 右轮PWM值 [-10000, 10000]
  */
void Car_SetSpeed(int16_t left_pwm, int16_t right_pwm)
{
    Motor_SetPWM(MOTOR_LEFT,  left_pwm);
    Motor_SetPWM(MOTOR_RIGHT, right_pwm);
}

/**
  * @brief  小车停止
  */
void Car_Stop(void)
{
    Car_SetSpeed(0, 0);
}

/**
  * @brief  小车直行
  * @param  speed 速度 [0, 10000]
  */
void Car_Forward(int16_t speed)
{
    Car_SetSpeed(speed, speed);
}

/**
  * @brief  小车后退
  * @param  speed 速度 [0, 10000]
  */
void Car_Backward(int16_t speed)
{
    Car_SetSpeed(-speed, -speed);
}

/**
  * @brief  小车原地左转 (左轮反转，右轮正转)
  * @param  speed 速度 [0, 10000]
  */
void Car_TurnLeft(int16_t speed)
{
    Car_SetSpeed(-speed, speed);
}

/**
  * @brief  小车原地右转 (左轮正转，右轮反转)
  * @param  speed 速度 [0, 10000]
  */
void Car_TurnRight(int16_t speed)
{
    Car_SetSpeed(speed, -speed);
}
