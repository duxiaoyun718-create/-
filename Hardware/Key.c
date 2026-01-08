#include "stm32f10x.h"
#include "Key.h"
#include "Delay.h" 

//按键的初始化c13 14 15
void Key_Init(void)
{
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; //上拉输入,拉到高电平保持1
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOC, &GPIO_InitStructure);//将赋值后的结构体变量传递给gpio_init
}

//读取按键的输入
uint8_t Key_GetNum(void)
{
	uint8_t KeyNum=0;//默认键码值为0
	//PC13,当按键按下,返回低电平函数返回0,进入分支
	if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13)==0)//读pc13输入寄存器的状态,如果为0,按键1按下
	{
		Delay_ms(20);//消抖
		while (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13)==0);//等待按键松手
		Delay_ms(20);//消抖
		KeyNum=1;//置键码为1
	}
	
    //PC14
	if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_14)==0)
	{
		Delay_ms(20);
		while (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_14)==0);
		Delay_ms(20);
		KeyNum=2;
	}
    
    //PC15
    if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_15)==0)
	{
		Delay_ms(20);
		while (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_15)==0);
		Delay_ms(20);
		KeyNum=3;
	}
	
	return KeyNum;//返回键码值,如果没有按键按下,所有if都不成立,则键码值为默认值0
}

