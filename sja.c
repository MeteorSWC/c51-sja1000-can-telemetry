//===================================================================================
//	工程名称：	CAN总线收发一体程序
//	功能描述：	利用CAN总线实现双向can传输

//        
//	组成文件：	main.c, FUNCTION.h,CAN.H
//				
//	硬件连接：  STC89C5X+SJA1000+CTM8251+AMBE1000	
//
//===================================================================================

#include  "stdio.h"
#include  "string.h"
#include  "intrins.h"
#include  "Function.h"
#include  "SJA1000.h"
#include  "RSCOM.h"
#include  "regx52.h"
#include  "DS18B20.h"
void CAN_Send_anylength(unsigned char *CAN_TX_Buf,unsigned char length1);
unsigned char scan_digit=0; int display_num[2]={0,0};
int receivestatus=0;
float NumRecieved=0;
unsigned char num=0;
unsigned char data Tmod_data;
unsigned char run_lamp_flush_count = 0;
unsigned char run_lamp_flush_time = 10;
sbit  run_lamp = P1^0;
unsigned char data send_data[10],RevceData[10];
unsigned char data Com_RecBuff[8]={0x01,0x02,0x03,0x4,0x05,0x06,0x07,0x08};

unsigned char bdata flag_init;
//*************************

#define INBUF_LEN 8   //数据长度

unsigned char inbuf1[INBUF_LEN];
unsigned char checksum,count3=0;
bit  read_flag=0;
sbit P10=P1^0;
sbit P11=P1^1;
sbit P12=P1^2;
sbit P13=P1^3;
sbit P16=P1^6;
sbit P37=P3^7;
sbit P34=P3^4;

sbit key=P3^3; //Button按键
// sbit P2_0=P2^0;//数码管位选
// sbit P2_1=P2^1;
// sbit P2_2=P2^2;//数码管位选
// sbit P2_3=P2^3;

//***************************
sbit rcv_flag=flag_init^0;
sbit err_flag=flag_init^0;
sbit CS=P2^0;
unsigned char RECOK;
unsigned int msg;
//***************************
/****************************************************
**函数原型：  void display(unsigned char func_num) 
**功    能：  数码管显示
**入口参数:   要显示字符 
**出口参数:   无
**说    明:   当SJA1000收到正确的报文时,然后显示出来           
*****************************************************/
unsigned char code table[]={0xC0,0xF9,0xA4,0xB0,0x99,0x92,0x82,0xF8,0x80,0x90,0x88,0x83,0xc6,0xa1,0x86,0x8e};
void display(float func_num)  // 显示子函数
{
  T2CON = 0x00;    
  RCAP2H = 0xF0;   // 重装值高字节（49.152ms）
  RCAP2L = 0x00;   // 重装值低字节
  TH2    = 0xF0;   // 初值与重装值相同
  TL2    = 0x00;
  TF2 = 0;         // 清溢出标志
  EXF2 = 0;        // 清外部标志
  ET2 = 1;         // 允许定时器2中断
  TR2 = 1;         // 启动定时器2
    display_num[0]=(func_num)/10;
    display_num[1]=((int)func_num)%10;
    display_num[2]=0;
    display_num[3]=((int)(func_num * 10)) % 10;
}

// 定时器2中断服务函数模板（中断号5）
void displayservice(void) interrupt 5
{
    TF2 = 0;         // 必须手动清除TF2
    // TODO: 在这里执行每50ms的任务（例如数码管扫描/心跳灯等）
    scan_digit++;
    if(scan_digit>4)
        scan_digit=0;
    
    switch (scan_digit)
    {
    case 0:P2_0=1;P2_1=1;P2_2=1;P2_3=0; P1=table[display_num[scan_digit]];
      break;
    
    case 1:P2_0=1;P2_1=1;P2_2=0;P2_3=1; P1=table[display_num[scan_digit]];
      break;

    case 2:P2_0=1;P2_1=1;P2_2=0;P2_3=1; P1=0x7F; //显示小数点
      break;

    case 3:P2_0=1;P2_1=0;P2_2=1;P2_3=1; P1=table[display_num[scan_digit]];
      break;

    case 4:P2_0=0;P2_1=1;P2_2=1;P2_3=1; P1=table[0x0c]; //显示C
      break;
    }
    
}




void time_intt0(void) interrupt 1 using 2 
{
  ET0=0;TR0=0;TH0=0xb8;TL0=0x00;
  CAN_Send_anylength(inbuf1,count3);
  count3=0;
  memset(inbuf1,0,8);
}
//串口接收中断函数 
void serial () interrupt 4 using 1 
{  
 
    if(RI)
    {
        
        unsigned char ch;
        RI = 0;
        ET0=1;TR0=1;
        ch=SBUF;
        {
             inbuf1[count3]=ch;
             count3=count3+1;
             if( count3==INBUF_LEN)
             {
                 ET0=0;TR0=0;TH0=0xb8;TL0=0x00;//关闭定时中断，停止定时中断
                 count3=0;
                 CAN_Send_anylength(inbuf1,8);
                 memset(inbuf1,0,8);
                 
             }
          }
       }
}
/****************************************************
**函数原型：  void ex0_int(void) interrupt 0 //using 1
**功    能：  中断接收函数
**入口参数:   无 
**出口参数:   RevceData[]数组   
**说    明:   当sja1000 收到正确的报文时,会产生int中断           
*****************************************************/
void ex0_int(void) interrupt 0 using 1
{  
 unsigned char tt,tt1,length,i;
 SJA_BCANAdr=REG_INTERRUPT;
 if((*SJA_BCANAdr)&0x01)                   //产生了接收中断
 {  
    SJA_BCANAdr=REG_RXBuffer1;
    tt=*SJA_BCANAdr;
    tt1=*SJA_BCANAdr;
    length=tt1&0x0F;
     if ((tt&0x40)!=0x40)                   //数据帧   = 为远程帧
     {  
     SJA_BCANAdr =REG_RXBuffer4 ;           //宏定义的变量不能memcpy(RevceData,REG_RXBuffer4,8); 
     
     memcpy(RevceData,SJA_BCANAdr,length);  //功能：由src所指内存区域复制count个字节到dest所指内存区域
 
    num=(unsigned char) RevceData[0];


                                            //以下代码是发送到串
    for(i=0;i<length;i++)
    {
      send_char_com(RevceData[i]);
    }
     }
     BCAN_CMD_PRG(RRB_CMD);                  //释放SJA1000接收缓冲区，****已经修改
	   switch (num)
     {
       case 0xff:
         receivestatus=1;
         break;
       case 0xfe:
         receivestatus=-1;
         break;
       default:
         receivestatus++;
         break;
      }

      switch (receivestatus)
      {
        case 2:
          NumRecieved=(float)num;
          break;
        case 3:
          NumRecieved=(int)NumRecieved+0.1*(num);
          break;
        case -1:
          display(NumRecieved);
          receivestatus=0;
          break;
        default:
          break;
      }
  } 
}
//***************************************************

//初始化cpu

//**************************************************
void Init_Cpu(void)                                  //单片机初始化,开放外部中断0
{
  // 使外部中断0为高优先级，定时器等为低优先级
  PX0 = 1;   // EX0 高优先级
  PT0 = 0;   // T0 低优先级
  PT1 = 1;   // T1 低优先级（以防未来使用）
  PT2 = 0;   // T2 低优先级
  PS  = 1;   // 串口低优先级

  EX0 = 1;   // 允许外部中断0
  IT0 = 0;   // 外部中断0为低电平触发（SJA1000 INT 通常为低有效）
    // EA=1;

}

/****************************************************
**函数原型：   void main(void)
**功    能：   主程序部分:
**入口参数:    无 
**返 回 值:     
*****************************************************/
//#define RECEIVER_MODE
#ifndef RECEIVER_MODE

//For sender:
void main(void)
{  
    unsigned char temptt,ss;
    unsigned char num2send[2];
    float temprature;
    EA=0;
    Init_Cpu();  
    init_serialcomm();     //初始化串口 
    timer0initial();       //定时器0初始化
	  display(10);		  //显示该板号A
    DS18B20_ConvertT();   //启动DS18B20温度转换 
    //初始化SJA1000     
    ss=Sja_1000_Init();
    if (ss!=0)             //初始化失败
      //send_string_com("init fail!");**********************
      send_char_com(0xBB);              //测试专用发送到串口看状态   
    else
      EA=1; //初始化成功，开总中断
   
     //次标识位可以作为，串口接收完，置标志然后发送出去或者当作按键发送******
   while(1) 
   { 
      temprature=DS18B20_ReadT();  //读取温度值
      num2send[0]=(unsigned char)temprature;
      num2send[1]=((unsigned char)(((temprature >= 0 ? temprature : -temprature) * 10.0f))) % 10;
      temprature=num2send[0]+num2send[1]*0.1f;
      display(temprature);          //显示温度值
      CAN_Send_onebyte(0xff,1);  
      CAN_Send_onebyte(num2send[0],1);  //通过CAN发送温度值
      CAN_Send_onebyte(num2send[1],1);  //通过CAN发送温度值
      CAN_Send_onebyte(0xfe,1);  //通过CAN发送温度值结束标志
      send_char_com(num2send[0]);  //通过串口发送温度值
      send_char_com(num2send[1]);  //通过串口发送温度值
      SJA_BCANAdr = REG_STATUS;    // 指向 SJA1000 状态寄存器（SR）
      temptt=*SJA_BCANAdr;         // 读取 SR 当前值到 temptt，用于后续错误/总线状态判断
      
      DS18B20_ConvertT();   //启动DS18B20温度转换
      delay_ms(1000);
  if ((temptt&0x40)==0x40)        // SR.bit6=ES：错误状态（达到错误告警阈值）

    {  
    Sja_1000_Init();
    send_char_com(0xee);                    //测试专用发送到串口看状态                     
    }
    delay_ms(200);
   }   

}
#else

//For receiver:
void main(void)
{  
    unsigned char temptt,ss;
    EA=0;
    Init_Cpu();  
    init_serialcomm();     //初始化串口 
    timer0initial();       //定时器0初始化
	  display(11);		  //显示该板号b
    //初始化SJA1000     
    ss=Sja_1000_Init();
    if (ss!=0)             //初始化失败
      //send_string_com("init fail!");**********************
      send_char_com(0xBB);              //测试专用发送到串口看状态   
    else
      EA=1; //初始化成功，开总中断
   
     //次标识位可以作为，串口接收完，置标志然后发送出去或者当作按键发送******
   while(1) 
   { 
      SJA_BCANAdr = REG_STATUS;    // 指向 SJA1000 状态寄存器（SR）
      temptt=*SJA_BCANAdr;         // 读取 SR 当前值到 temptt，用于后续错误/总线状态判断
      delay_ms(100);
    if ((temptt&0x40)==0x40)        // SR.bit6=ES：错误状态（达到错误告警阈值）

      {  
      Sja_1000_Init();
      send_char_com(0xee);                    //测试专用发送到串口看状态                     
      }
    delay_ms(10);
  }   
}
#endif


