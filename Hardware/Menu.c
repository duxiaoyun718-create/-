#include "Menu.h"
#include "OLED.h"
#include "Key.h"
#include "Motor.h"
#include "GraySensor.h"
#include "Serial.h"
#include "Delay.h"

//ÒıÈëmain.cÍâ²¿±äÁ¿
extern float Kp,Kd;
extern int Threshold,BaseSpeed;
extern uint8_t Mode;
extern int Turn_Right_Counter,Ring_Real,Ring_Pass_Count;
extern int Final_PWM_L,Final_PWM_R;
extern uint8_t Serial_RxPacket;

//²Ëµ¥±äÁ¿
static uint8_t Layer=0;//²Ëµ¥Ò³Ãæ   
static uint8_t MainCursor=0;//Ö÷²Ëµ¥¼ıÍ·
static uint8_t SubCursor=0;//×Ó²Ëµ¥¼ıÍ·


void Menu_Show_Main(void) {
	//²Ëµ¥Ñ¡Ïî
    OLED_ShowString(1,2,"1.Dashboard"); 
    OLED_ShowString(2,2,"2.PID Setup"); 
    OLED_ShowString(3,2,"3.Hardware");  
  //ÏÔÊ¾¹â±ê  
		OLED_ShowString(1,1," "); 
    OLED_ShowString(2,1," "); 
    OLED_ShowString(3,1," ");
	//ÔÚ maincursor+1 ĞĞ »­¼ıÍ·
    OLED_ShowString(MainCursor+1,1,">");
}


//1.Dashboard
void Menu_Show_Dashboard(void) {
	//Ñ¡ÏîÒ»µÄµÚÒ»ĞĞ Ä£Ê½ ËÙ¶È 
    OLED_ShowString(1,1,Mode?"Auto  ":"Manl  ");
    OLED_ShowString(1,7,"BaS:"); 
    OLED_ShowNum(1,11,BaseSpeed,3);
	
   //Ñ¡ÏîÒ»µÚ¶şĞĞ »Ò¶ÈµÄ×´Ì¬
    uint8_t s = Gray_Read();
    OLED_ShowString(2,1,"S:");
	//Ñ­»·°Ë´Î°Ñ°Ë¸öbit Öğ¸öÏÔÊ¾³öÀ´
    for(int i=0;i<8;i++) 
		OLED_ShowNum(2,3+i,(s>>(7-i))&1,1);//ÓÒÒÆÒ»Î»Ö¸Ïò×îºóÃæµÄµÄÊı×Ö
	
   //Ñ¡Ïî1µÚÈıĞĞ pidÆ«²îÖµ    
		OLED_ShowString(3,1,"Err:");
    OLED_ShowSignedNum(3,5,Get_Line_Error(), 3);
	
	//Ñ¡Ïî1µÚËÄĞĞ pwmÏÔÊ¾
    OLED_ShowString(4,1,"PWML");            
    OLED_ShowSignedNum(4,6,Final_PWM_L, 4);  
    OLED_ShowString(4,11,"R");               
    OLED_ShowSignedNum(4,12,Final_PWM_R, 4);
}

//pid setup
void Menu_Show_PID(void) {
	//Ñ¡Ïî¶şÒ³Ãæ±êÌâ
    OLED_ShowString(1,1,"== PID Set ==");
	
  //µÚ¶şĞĞkp
    OLED_ShowString(2,1,"Kp: "); 
    OLED_ShowNum(2,5,(int)Kp, 2); 
    OLED_ShowChar(2,7,'.'); 
    OLED_ShowNum(2,8,(int)(Kp*10)%10,1);//±£Áô¸öÎ»Ê,Ê¹ÆäÄÜ¹»ÏÔÊ¾³öÀ´    
	//µÚÈıĞĞkd
    OLED_ShowString(3,1,"Kd: "); 
    OLED_ShowNum(3,5,(int)Kd,2); 
    OLED_ShowChar(3,7,'.'); 
    OLED_ShowNum(3,8,(int)(Kd*10)%10,1);
    
   //ÏÔÊ¾¹â±ê
    OLED_ShowString(2,13,SubCursor==0 ? "<" : " ");
    OLED_ShowString(3,13,SubCursor==1 ? "<" : " ");//ÈıÄ¿ÔËËã·û 
}

void Menu_Show_Hardware(void) {
    OLED_ShowString(1,1,"== Hardware ==");
    OLED_ShowString(2,1,"ADC: ");
    OLED_ShowNum(2,6,ADC_Get_PB0_Raw(),4); 
    OLED_ShowString(3,1,"Thr: ");
    OLED_ShowNum(3,6,Threshold,4);
}


void Menu_Process(void) {
    uint8_t key=Key_GetNum();//¼àÌı °´¼ü×´Ì¬ »ñÈ¡°´¼ü¼üÂëÖµ uint8_t keyÊÇÓÃÀ´½ÓÊÕ°´¼ü½¨ÂëµÄ±äÁ¿

    if (Layer==0)//Ò»¼¶²Ëµ¥
    {
        if (key==1) { //½øÈë¶ş¼¶²Ëµ¥
            Layer=1;
            SubCursor=0; //¼ıÍ·Ö¸ÏòµÚÒ»ĞĞ
            OLED_Clear(); 
        }
        if (key==2) { //ÏÂ·­Ò³
            MainCursor++; 
            if(MainCursor>2)
							 MainCursor=0; //Ñ­»·¹ö¶¯µ½µÚÒ»Ò³
        } 
        if (key==3) { //ÉÏ·­Ò³,Èç¹ûÊÇÔÚµÚÒ»ĞĞÊÇ0 ½øĞĞ¼õ·¨Õâ¸öÊ±ºò²»»á±ä³É¸ºÊı »áÒé´¦±ä³É×î´óÖµ ËùÒÔ´óÓÚ250½øĞĞÑ­»·²Ëµ¥ ¹â±ê±ä³É×îºóÒ»ĞĞ
            MainCursor--; 
            if(MainCursor>250)// MainCursorÊÇÎŞ·ûºÅÊı,0-1»á±ä³É255
							 MainCursor=2; //»Øµ½×îºóÒ»ĞĞ
        } 
        
				//ÏÔÊ¾Ö÷²Ëµ¥
        Menu_Show_Main();//»°¹â±êÈÃoledÏÔÊ¾ÄÚ´æ¸Ä±ä ÈÃoledÒ²¸Ä±ä
    }
    else //ÏÔÊ¾¶ş¼¶²Ëµ¥
    {
        switch (MainCursor)
        {
            //Ñ¡ÏîÒ»Ò³Ãædashboard
            case 0:
                if(key==1) { Layer=0;OLED_Clear();break; }//ÍË³ö
                if(key==2) { 
                    Mode = !Mode;//ÇĞ»»Ä£Ê½
                    Final_PWM_L=0; Final_PWM_R=0;
                    Motor_Set(0,0); //ÈÃĞ¡³µÍ£ÏÂ
                    Serial_RxPacket=0; //Çå³şÀ¶ÑÀÄ£Ê½µÄ×´Ì¬
                }
                Menu_Show_Dashboard();//Ë¢ĞÂÏÔÊ¾
                break;

            //Ñ¡Ïî¶şÒ³Ãæsetup
            case 1:
                if(key==1) { //È·ÈÏ
                    SubCursor++; //ÏÂ·­
                    if(SubCursor>1) { Layer=0;OLED_Clear(); break;} //ÒÆµ½×îºóÒ»ĞĞÍË³ö»Øµ½Ö÷²Ëµ¥Ò³Ãæ
                }
                if(key==2) { if(SubCursor==0) Kp+=0.1; else Kd+=0.1;}//¼Ó
                if(key==3) { if(SubCursor==0) Kp-=0.1; else Kd-=0.1;}//¼õ
                Menu_Show_PID();
                break;

            //Ñ¡ÏîÈıÒ³Ãæhardware
            case 2:
                if(key==1) {Layer=0;OLED_Clear();break;}//ÍË³ö
                if(key==2) Threshold+=50;
                if(key==3) Threshold-=50;
                Menu_Show_Hardware();
                break;
        }
    }
}