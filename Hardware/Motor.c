#include "stm32f10x.h"

//直流电池初始化
void Motor_Init(void)
{
	//开启时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
  //PA0PA1复用推挽(PWM)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    //PA2-PA5推挽输出(方向)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    //TIM2初始化10kHz
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period = 100 - 1; 
    TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1; 
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    TIM_OCInitTypeDef TIM_OCInitStructure;
    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM2, &TIM_OCInitStructure); // PA0
    TIM_OC2Init(TIM2, &TIM_OCInitStructure); // PA1
    
    TIM_Cmd(TIM2, ENABLE);
}

void Motor_Set(int speedL, int speedR)
{
    // 左电机(PA2,PA3, TIM2_CH1/PA0)
    if (speedL >= 0) {
        GPIO_SetBits(GPIOA, GPIO_Pin_2);//PA2这是为高电平
				GPIO_ResetBits(GPIOA, GPIO_Pin_3);//PA3设置为低电平,设置方向为正转
        TIM_SetCompare1(TIM2, speedL);
    } else {
        GPIO_ResetBits(GPIOA, GPIO_Pin_2);//否则反向
        GPIO_SetBits(GPIOA, GPIO_Pin_3);
        TIM_SetCompare1(TIM2, -speedL);
    }

    // 右电机(PA4,PA5,TIM2_CH2/PA1)
    if (speedR >= 0) {
        GPIO_SetBits(GPIOA, GPIO_Pin_4);//高
        GPIO_ResetBits(GPIOA, GPIO_Pin_5);//低电平
        TIM_SetCompare2(TIM2, speedR);
    } else {
        GPIO_ResetBits(GPIOA, GPIO_Pin_4);//反向
        GPIO_SetBits(GPIOA, GPIO_Pin_5);
        TIM_SetCompare2(TIM2, -speedR);
    }
}

void Motor_Stop(void) {
    Motor_Set(0, 0);
}

