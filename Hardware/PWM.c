#include "PWM.h"

/**
  * @brief  初始化两个直流电机所需的PWM (1kHz @ PA2, PA3)
  */
	//pwm初始化
void PWM_Init_Motor(void)
{
    //定义结构体变量
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;

    //开启时钟(GPIOA,TIM2)
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    //配置PWM引脚PA2(TIM2_CH3)和PA3(TIM2_CH4)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    //配置TIM2时基单元(1kHz频率,0-100分辨率)
    TIM_TimeBaseInitStructure.TIM_Period = 100 - 1;       //计数周期ARR=99
    TIM_TimeBaseInitStructure.TIM_Prescaler = 720 - 1;    //预分频器PSC=719
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);//将m 结构体变量交给TIM_TimeBaseInit，配置TIM2的时基单元

    //配置OC通用参数
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    
    // 配置通道3(用于电机A)
    TIM_OCInitStructure.TIM_Pulse = 0; // 初始速度为0
    TIM_OC3Init(TIM2, &TIM_OCInitStructure);
    TIM_OC3PreloadConfig(TIM2, TIM_OCPreload_Enable);
    
    //配置通道4(用于电机B)
    TIM_OCInitStructure.TIM_Pulse = 0; // 初始速度为0
    TIM_OC4Init(TIM2, &TIM_OCInitStructure);
    TIM_OC4PreloadConfig(TIM2, TIM_OCPreload_Enable);
    
    // --- 启动定时器
    TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief  初始化舵机所需的PWM (50Hz @ PA1)
  * @note   此函数用于驱动连接在PA1(TIM2_CH2)上的舵机
  */
void PWM_Init_Servo(void)
{
    // --- 准备工作 ---
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;

    // --- 开启时钟 (GPIOA, TIM2) ---
    // (如果PWM_Init_Motor也被调用，这里的时钟可能已经开了，重复开启是安全的)
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    // --- 配置PWM引脚 PA1 (TIM2_CH2) ---
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // --- 配置TIM2时基单元 (50Hz频率, 20ms周期) ---
    // Freq = 72MHz / (PSC+1) / (ARR+1) = 50Hz
    // 我们选择 PSC = 71, 得到 1MHz 计数频率
    // 则 ARR = 1,440,000 / 72 - 1 = 19999
    TIM_TimeBaseInitStructure.TIM_Period = 20000 - 1;   // ARR = 19999
    TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;   // PSC = 71
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

    // --- 配置OC通用参数 ---
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    
    // --- 配置通道2 (用于舵机) ---
    TIM_OCInitStructure.TIM_Pulse = 0; // 初始CCR值为0
    TIM_OC2Init(TIM2, &TIM_OCInitStructure); // 调用通道2的初始化
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable); // 使能通道2的预装载
    
    // --- 启动定时器 ---
    // (如果PWM_Init_Motor也被调用，定时器可能已经启动了)
    TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief  设置电机A的速度 (设置TIM2_CH3的CCR值)
  */
void PWM_SetCompare2(uint16_t Compare) { 
TIM_SetCompare2(TIM2, Compare); 
}//设置ccr2的值
void PWM_SetCompare3(uint16_t Compare) { TIM_SetCompare3(TIM2, Compare); }
void PWM_SetCompare4(uint16_t Compare) { TIM_SetCompare4(TIM2, Compare); }

