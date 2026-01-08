#include "GraySensor.h"
#include "Delay.h"
#define GRAY_THRESHOLD 2000 

void Gray_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1 | RCC_APB2Periph_GPIOB| RCC_APB2Periph_GPIOA, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div6); //12MHz ADC时钟
    //配置PB0(ADC 输入)
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; //模拟输入模式
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    //配置PB12,PB13,PB14(地址输出)
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;//推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_14;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
	  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
   //ADC 基础配置
    ADC_InitTypeDef ADC_InitStructure;
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);
    ADC_Cmd(ADC1, ENABLE);
   //ADC校准
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));
}

/**
  * @brief  内部读取函数：带均值滤波 + 长采样时间
  * @retval 平均后的 ADC 值
  */
uint16_t Internal_ADC_Read(void) //让adc去干活
{
    uint32_t sum=0;   
    //均值滤波连10次求和
    for(int k=0;k<10;k++)
    {//使用最长采样周期
        ADC_RegularChannelConfig(ADC1,ADC_Channel_8,1,ADC_SampleTime_239Cycles5);      
        ADC_SoftwareStartConvCmd(ADC1,ENABLE);
        while(!ADC_GetFlagStatus(ADC1,ADC_FLAG_EOC));
        sum += ADC_GetConversionValue(ADC1);
    }  
    return (uint16_t)(sum/10); // 返回平均值
}

//供外部调试用 读取当前选通通道的值
uint16_t ADC_Get_PB0_Raw(void)
{
    return Internal_ADC_Read();
}

/**
  * @brief  读取 8 路传感器状态
  */
uint8_t Gray_Read(void)
{
    uint8_t data=0;//八位字节读取传感器八个探头的状态
    for(int i=0;i<8;i++)
    {
			//切换地址(选第i个探头)模拟多路复用传感器
        GPIO_WriteBit(GPIOB,GPIO_Pin_12,(i & 0x01) ? Bit_SET : Bit_RESET); //AD0
        GPIO_WriteBit(GPIOA,GPIO_Pin_8,(i & 0x02) ? Bit_SET : Bit_RESET); //AD1
        GPIO_WriteBit(GPIOB,GPIO_Pin_14,(i & 0x04) ? Bit_SET : Bit_RESET); //AD2
        //延时稳定电压
        Delay_us(50);      
        //读取滤波后的值用adc读取电压
        uint16_t val=Internal_ADC_Read(); //读取光强对应的数值      
        //判断黑白 黑白二值化
        if(val<GRAY_THRESHOLD) {
					data|=(1<<(7-i));//把对应的位置变成1
        }
    }
    return data;//返回传感器结果
}

int Get_Line_Error(void)//串口的输出数值
{
	  static int last_valid_error=0;
    uint8_t s=Gray_Read();
	if(s == 0) return last_valid_error; //丢线保护沿用上一次的误差
    long sum=0;
    int cnt=0;
    //权重计算
    if(s&0x01) {sum-=120;cnt++;}//1
    if(s&0x02) {sum-=50;cnt++;}//2
    if(s&0x04) {sum-=30;cnt++;}//3
    if(s&0x08) {sum-=10;cnt++;}//4
    if(s&0x10) {sum+=10;cnt++;}//5
    if(s&0x20) {sum+=30;cnt++;}//6
    if(s&0x40) {sum+=50;cnt++;}//7
    if(s&0x80) {sum+=120;cnt++;}//8  越往外侧权重越大 误差越大 好拐弯  
    if(cnt==0) return last_valid_error;
		int current_error=sum/cnt;//这就是error 可以判断车的位置
    last_valid_error=current_error; //更新误差   
    return current_error;
}

