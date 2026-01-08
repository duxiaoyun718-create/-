#include "stm32f10x.h"                  // Device header
#include "PWM.h"
#include "Servo.h"
#include "PWM.h" // 确保包含了改造后的PWM.h

void Servo_Init(void)
{
    PWM_Init_Servo();
}

void Servo_SetAngle(float Angle)
{
    // 确保调用的是通道2的设置函数
    PWM_SetCompare2(500 + (Angle / 180.0f) * 2000);
}