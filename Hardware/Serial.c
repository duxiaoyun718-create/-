#include "stm32f10x.h"

uint8_t Serial_RxPacket;//接收数据
uint8_t Serial_RxFlag;//接收的标志位变量
extern uint8_t Mode; 

void Serial_Init(void)
{
	//开启时钟USART1 GPIOA
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);
    
	//GPIO初始化
  //TXPA9
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
  //RXPA10
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
	//USART初始化
    USART_InitTypeDef USART_InitStructure;//定义结构体变量
    USART_InitStructure.USART_BaudRate = 9600;//波特率
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//硬件流控制不需要
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;//发送模式和接收模式
    USART_InitStructure.USART_Parity = USART_Parity_No;//奇偶校验不需要
    USART_InitStructure.USART_StopBits = USART_StopBits_1;//停止位 选择一位
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长 选择八位
    USART_Init(USART1, &USART_InitStructure);//将结构体变量 交给usart_init 配置USART1
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//usart使能//开启串口接收数据中断
    
    NVIC_InitTypeDef NVIC_InitStructure;//tim3中断定义结构体变量
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;//选择配置nvic的usart1线
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;//irq通道被使能指定nvic线路使能
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级0级
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;//从优先级1级
    NVIC_Init(&NVIC_InitStructure);//初始化nvic寄存器结构体变量交给nvic_init 配置nvic外设
    USART_Cmd(USART1, ENABLE);
}

uint8_t Serial_GetRxFlag(void) {//查询接口函数
    if(Serial_RxFlag==1) { //如果标志位为1
        Serial_RxFlag=0;//如果存在新数据 返回0 再次调用即可数据新旧
        return 1;//则返回1 并且自动清0标志位
    }
    return 0;//如果标志位为0 则返回0
}

//中断服务函数 强行跳转这个函数执行
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE)==SET)//收到数据rxne判断是否是usart1的接收时间出发的中断
    {
        Serial_RxPacket=USART_ReceiveData(USART1);//读取数据存储到serial_rx这个变量里面
        Serial_RxFlag=1;//标志新数据的传输
        if(Serial_RxPacket=='A') Mode=1;//自动模式
        if(Serial_RxPacket=='M') Mode=0;//手动模式
        USART_ClearITPendingBit(USART1,USART_IT_RXNE);//清楚中断标志位
    }
}
