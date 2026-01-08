#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Motor.h"
#include "Key.h"
#include "GraySensor.h"
#include "Serial.h"//串口通信 蓝牙
#include <stdio.h>//标准库用来格式化字符串的
#include "Menu.h"//菜单


//PID参数(车速改变 kpkd的数值也要相对应改变 要重新调参)
float Kp=1.5; 
float Kd=0.1;
//高速版本75
int BaseSpeed=80; 
int Threshold=2000; //黑白阈值根据ADC调试 很重要 先调阈值

//菜单的变量
uint8_t Layer=0;//0是一级菜单 1是二级菜单
uint8_t MainCursor=0;//一级菜单的光标012
uint8_t SubCursor=0;//二级菜单的光标

//圆环部分的变量
int Turn_Right_Counter=0;//记录右转积分的变量 当达到75 就识别为进环
int Ring_Real=0;//用来标记是否进圆环 进入变成1
int Ring_CD=0;//冷却时间
int Ring_Pass_Count=0;//记录经过第几个路口 当经过第二个出环 数到二出环
int Right_Lock=0;//这是我的锁 当经过第一个路口返回1 锁住

//其他变量
uint8_t Mode=0;//0是蓝牙模式 1是自动巡线模式
int last_error=0;//上一次的误差 用来计算d
int Final_PWM_L=0;//PWM数值
int Final_PWM_R=0;

//主函数部分
int main(void)
{
	//优先级 两位抢占和两位响应 蓝牙的优先级会高
   NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	//初始化硬件
   Delay_Init();
   OLED_Init();
   Motor_Init();
   Key_Init();
   Gray_Init();//灰度和adc
   Serial_Init();//初始化串口1 蓝牙 开启接收中断

   OLED_ShowString(1, 1, "ACTION");
   Delay_ms(500);

//主循环部分
	while (1){
	 //菜单
	 //直接调佣封装好的函数 在Menu.c里面
		Menu_Process();

 
   //串口回传(串口返回检测数值在串口调试助手显示)RX A9  TX A10 
    static uint32_t timer=0;//静态变量
    if(++timer>10){//循环十次发一次信息 
       timer=0;
       char buf[64];//缓冲数组
     //发送传感器状态S 偏差E
			sprintf(buf, "S:%02X E:%d \r\n",Gray_Read(),Get_Line_Error());//16进制 显示至少两位数不够补0
       for(int i=0;buf[i];i++) {                                   //十进制整数表示
           USART_SendData(USART1,buf[i]);//把这个数组塞到寄存器里面 发送寄存器  数据丢给串口1
           while(!USART_GetFlagStatus(USART1,USART_FLAG_TXE));//等待发送完成的标志位 防止踩踏
          }
       }


    //运动控制部分
		//模式选择 蓝牙
    if (Mode==0){
       if(Serial_RxPacket=='w') {Final_PWM_L=80;Final_PWM_R=80;}
       else if(Serial_RxPacket=='s') {Final_PWM_L=-80;Final_PWM_R=-80;}
       else if(Serial_RxPacket=='a') {Final_PWM_L=-60;Final_PWM_R=60;}
       else if(Serial_RxPacket=='d') {Final_PWM_L=60;Final_PWM_R=-60;}
       else if(Serial_RxPacket=='q') {Final_PWM_L=0;Final_PWM_R=0;}
       else if(Serial_RxPacket=='A') Mode=1;//环模式
            
       Motor_Set(Final_PWM_L, Final_PWM_R);
   }
    //自动循迹
	 else{
       uint8_t sensor=Gray_Read();//调用函数
       int error=Get_Line_Error();
			 //现在是0还没进圆环
			 if (Ring_Real==0){
					if (error<-7) Turn_Right_Counter+=2;//开始右转积分＋2
					else if (Turn_Right_Counter>0) Turn_Right_Counter-=1;//否则的话就减1,不能一直积分有锯齿

					if (Turn_Right_Counter>75&&Ring_Real==0){
							Ring_Real=1;//标记进环了
							Ring_Pass_Count=0;//积分的计数器清0
							Right_Lock=0;
							Ring_CD=0; 
							Turn_Right_Counter=0; 
				}
		}
						
					if (Ring_Real==1){
						if (Ring_CD>0) 
					{
						Ring_CD--;//跑pid,有cd
					}
        
          int total_cnt=0;
					for(int i=0;i<8;i++){
             if((sensor>>i)&0x01)total_cnt++;
            }

  //触发条件q全部传感器黑线 >= 3
            if (total_cnt>=3&&Right_Lock==0){
                Ring_Pass_Count++;
							  Right_Lock = 1; 
							
						if (Ring_Pass_Count==1){
                Ring_CD=10;//冷却时间10ms
            }
          }
						else if (total_cnt<2&&Ring_CD==0){
                       Right_Lock = 0; 
                    }
						if (Ring_Pass_Count>=2){
						//出环动做给差速
							Motor_Set(BaseSpeed+16.5,BaseSpeed);//差速出环
              Delay_ms(125); 
              Ring_Real=0;
              Turn_Right_Counter=0;
              Ring_Pass_Count=0;
              continue; 
             }
         	}
					
					
            //特殊路况全白断路保持惯性全黑十字直行)
            if (sensor==0x00){ 
						Motor_Set(BaseSpeed,
						BaseSpeed);
						} 
						
            if (sensor==0xFF){
						Motor_Set(BaseSpeed, 
						BaseSpeed); 
						continue; 
						}
           //pid计算
            int P=error;
            int D=error-last_error;
            int pid_val=(int)(Kp*P+Kd*D);
            last_error=error;
            
            Final_PWM_L=BaseSpeed+pid_val;
            Final_PWM_R=BaseSpeed-pid_val;
           //限制pwm
            if(Final_PWM_L>100)Final_PWM_L=100;
						if(Final_PWM_L<-100)Final_PWM_L=-100;
            if(Final_PWM_R>100)Final_PWM_R=100;
						if(Final_PWM_R<-100)Final_PWM_R=-100;

            Motor_Set(Final_PWM_L,Final_PWM_R);
        }
    }
}
