#include "reg52.h"
#include <intrins.h>
#define uchar unsigned char
#define uint unsigned int
#define LCD_Port P2    //数据口

sbit k1=P3^2;//中断0
sbit k2=P3^3;
/***********************Lcd1602IO口的定义************************/
sbit RW=P1^1;//P11 P25
sbit RS=P1^0;//P10 P26
sbit EN=P1^2;//P12 P27
sbit DQ=P1^3;//P31 学习板P37

uchar code str1[]={0x28,0x74,0xF6,0x96,0xF0,0x01,0x3C,0xDC};
uchar code str2[]={0x28,0xFD,0xDE,0x96,0xF0,0x01,0x3C,0x66};
uchar code str3[]={0x28,0x96,0x36,0x02,0x00,0x00,0x00,0x02};
uchar code table[8]={0x0c,0x12,0x12,0x0c,0x00,0x00,0x00,0x00};        
uchar data disdata[6];

uchar fCode[8];
uint tvalue;//放温度值
uchar tflag;//温度±
/***********************语音模块控制IO口的定义************************/
sbit KEY=P1^5; /*P1_1为P1口的第2位*/ 
sbit RST=P2^4; /*P1_4为P3口的第3位*/ 
sbit SCL=P2^3; /*P3_2为P3口的第5位*/ 
sbit CS=P2^2;  /*P3_1为P3口的第4位*/ 
sbit SDA=P2^1; /*P3_0为P3口的第6位*/ 
sbit BUSY=P2^0;/*忙信号，判断是否在播音*/
sbit VSDA=P1^4;//JQ8900,一线
/***********************超声波测距************************/
sbit Trig = P1^6;
sbit Echo = P1^7;
uint  time=0;
unsigned long S=0;
bit  flag =0;
uchar disbuff[4] ={ 0,0,0,0,};
/***********************74HC595三转八************************/
sbit SRCLK=P3^6;
sbit RCLK1=P3^5;
sbit SER=P3^4;
/***********************两个中断***********************/
void Int0Init()
{
	//设置INT0
	IT0=1;//跳变沿出发方式（下降沿）
	EX0=1;//打开INT0的中断允许。	
	EA=1;//打开总中断	
}

void Int1Init()//设置INT1
{
	IT1=1;//跳变沿出发方式（下降沿）
	EX1=1;//打开INT1的中断允许。	
	EA=1;//打开总中断	
}

/***********************延时函数*******************/
void delay1ms(unsigned char count) //1ms时子程序 
{
 unsigned char i,j,k; 
 for(k=count;k>0;k--) 
   for(i=2;i>0;i--) 
     for(j=248;j>0;j--); 
 } 

 void delay150us(void) //150US延时子程序 
{ 
 unsigned char j; 
 for(j=75;j>0;j--); 
} 

void delay_us(uint x)
{
    while(x--); 
}

/**************向74H595发送一个字节的数据**************************************/
void Hc595SendByte(uchar dat)
{
	uchar a;
	SRCLK = 1;
	RCLK1 = 1;

	for(a=0;a<8;a++)		 //发送8位数
	{
		SER = dat >> 7;		 //从最高位开始发送
		dat <<= 1;

		SRCLK = 0;			 //发送时序
		_nop_();_nop_();
		SRCLK = 1;	
	}
	RCLK1 = 0;
	_nop_();	_nop_();
	RCLK1 = 1;
}

/*************************lcd1602 部分*******************************/
void wr_com(uchar cmd)//写命令
{
 uchar high, low, temp;
 high = cmd & 0xF0;
 low = (cmd << 4) & 0xF0;

 RW = 0;RS = 0;EN = 0;
 temp = LCD_Port & 0x0F; //保持P0口低四位不变
 LCD_Port = temp | high; //写入命令高四位
 delay1ms(1);
 EN = 1;delay1ms(1);
 EN = 0;
	
 temp = LCD_Port & 0x0F; //保持P0口低四位不变
 LCD_Port = temp | low; //写入命令低四位
 delay1ms(1);
 EN = 1;delay1ms(1);
 EN = 0;
}
void wr_dat(uchar dat)//写数据
{
 uchar high, low, temp;
 high = dat & 0xF0;
 low = (dat << 4) & 0xF0;

 RS = 1;RW = 0;EN = 0;
 temp = LCD_Port & 0x0F; //保持P0口低四位不变
 LCD_Port = temp | high; //写入数据高四位
 delay1ms(1);
 EN = 1;delay1ms(1);
 EN = 0;

 temp = LCD_Port & 0x0F; //保持P0口低四位不变
 LCD_Port = temp | low; //写入数据低四位
 delay1ms(1);
 EN = 1;delay1ms(1);
 EN = 0;
}
void display(unsigned char ad,unsigned char *p)//显示
{
	while(*p!='\0')
	{
		delay1ms(1);
		wr_com(ad);
		delay1ms(1);
		wr_dat(*p++);
		ad++;
		delay1ms(1);
	}
}
void lcd_init1()//初始化
{
 delay1ms(200);//等待供电稳定
 wr_com(0x30);delay1ms(5);
 wr_com(0x30);delay1ms(5);
 wr_com(0x30);delay1ms(1);
 wr_com(0x20);delay1ms(1);
 wr_com(0x28);//设置4位格式，2行，5x7
 EN = 1;delay1ms(1);
 EN = 0;delay1ms(1);
 wr_com(0x28);//设置4位格式，2行，5x7
 wr_com(0x0C);//整体显示，关光标，不闪烁
 wr_com(0x06);//设定输入方式，增量不移位
 wr_com(0x01);delay1ms(10);//清除屏幕显示
}


void show1()
{ lcd_init1();
	display(0x81,"-- Welcome! --");//delay1ms(3000);	
	display(0xc1,"Chervin Liu 07");
	delay1ms(2000); 
}

void wr_new()                   //设置显示位置
{
   uchar i;
   wr_com(0x40);
   for(i=0;i<8;i++)
   {
     wr_dat(table[ i]);
   }
}

void lcd_init2()//显示字符串函数
{
	lcd_init1();
  wr_new();
	display(0x80,"A");
	display(0x81,":");
		wr_com(0x87);
		wr_dat(0xDF);//（2,7），°
	display(0x88,"C");
	display(0xc0,"B");
	display(0xc1,":");
		wr_com(0xc7);
		wr_dat(0xDF);//（2,7），°
	display(0xc8,"C");
}

/***************************DS18B20 部分*****************************/
void delay(uint t)
{
  for(;t>0;t--);   //1=10us
}

/***********DS18B20 复位*************/
ow_reset(void)
{
char presence=1;
while(presence)
	{
	  DQ = 1;_nop_();_nop_();
	  DQ = 0;
	  delay(50);		//550us,500us
	  DQ = 1;
	  delay(6);			//66us,60us
	  presence = DQ;		//presence=0,下一步
	}
  delay(45);			//500us,450us
  DQ = 1;
}

/*******DS18B20 写*********/
void write_byte(uchar val)//向总线写1字节
{
	uchar i;
  for(i=8;i>0;i--)
		{
		DQ = 1;_nop_();_nop_();
		DQ = 0 ;_nop_();_nop_();_nop_();_nop_();//写开始，5us
		DQ = val&0x01;								//按位,&|
		delay(6);										  //60us，保证读时间隙>60us
		val = val/2;									//右移 1
		}
	DQ=1;		//释放总线
	delay(1);
}

/***********DS18B20 读*************/
uchar read_byte(void)//从总线上读1字节
{
	uchar i;
	uchar value = 0;
	for(i=8;i>0;i--)
  {
		DQ = 1;_nop_();_nop_();
		value>>=1;
		DQ = 0;_nop_();_nop_();_nop_();_nop_();			//读开始，4us
		DQ = 1; _nop_();_nop_();_nop_();_nop_();		//5us
		if(DQ)value|=0x80;					//&&
		delay(6);										//60us，保证写时间隙>60us
  }
	DQ=1;		//释放总线
	return(value);//the num=value
}

/***********DS18B20 序号*************/
void b20_Matchrom(uchar a)         //分别匹配3个ROM
{
  char j;
  write_byte(0x55);           //发送匹配ROM序列
  if(a==1)
  {
  for(j=0;j<8;j++)
     write_byte(str1[j]);                //发送18B20序列号，先发送低字节
  }
  if(a==2)
  {
  for(j=0;j<8;j++)
     write_byte(str2[j]);                //发送18B20序列号，先发送低字节
  }
  if(a==3)
  {
  for(j=0;j<8;j++)
     write_byte(str3[j]);                //发送18B20序列号，先发送低字节
  }
}

/************************读取温度********************************/
read_temp(uchar z)/*温度读取并转换*/
{   uchar a,b;
    ow_reset(); 
    write_byte(0xcc);                        //跳过序列号读取
    ow_reset(); 
    if(z==1)
    {
            b20_Matchrom(1);                 //匹配ROM 1
    }
    if(z==2)
    {
            b20_Matchrom(2);                 //匹配ROM 2
    }
        if(z==3)
    {
            b20_Matchrom(3);                 //匹配ROM 3
    }
    write_byte(0x44);//启动温度转换
    delay1ms(5);
    ow_reset();  
    write_byte(0xcc);                                //跳过温度读取
    ow_reset();
    if(z==1)
    {
            b20_Matchrom(1);                            //匹配ROM 1
    }
    if(z==2)
    {
            b20_Matchrom(2);                              //匹配ROM 2
    }
       if(z==3)
    {
            b20_Matchrom(3);                             //匹配ROM 3
    } 
    write_byte(0xbe);//读取温度
    a=read_byte();
    b=read_byte();
    tvalue=b;
    tvalue<<=8;
    tvalue=tvalue|a;
    if(tvalue<0x0fff) 
		{tflag=0;}
    else
    {tvalue=~tvalue+1;
     tflag=1;
    }
		tvalue=tvalue*0.0625*10+0.5;		//12位精度，步进1/16，可有小数点后4位，四舍五入
    return(tvalue);
}

/*************************双机通信*******************************/
void uart_init(uint bps)
{
	uchar t;
	SCON=0x50;//方式1，异步收发
	PCON=0x00;//不加倍
	TI=0;//软件清零，表示未发送完成
	EA=1;//开总中断
	ES=1;//开串口中断
	TMOD=0x20;//8位自动重装载
	switch(bps)
	{
		case 1200:t=0xe8;break;
		case 2400:t=0xf4;break;
		case 4800:t=0xfa;break;
		case 9600:t=0xfd;break;
	}
	TH1=t;
	TL1=t;
	TR1=1;//开启T1
}

/***********************Jq8900单线发码子程序***********************/
void SendData( uchar addr )//发送函数。
{
    uchar i;
    EA = 0;//发送时关掉中断，防止中断影响时序 
    VSDA = 1;//开始拉高 
    delay_us ( 1000 );
    VSDA = 0;//开始引导码
    delay_us ( 2000 );//此处延时最少要大于 2ms，此参数延时为 310ms 
    for ( i = 0; i < 8; i++ ) //总共 8 位数据 
    {
        VSDA = 1;
        if ( addr & 0x01 ) //3:1 表示数据位 1,每个位用两个脉冲表示 
        {
            delay_us ( 1200 );
            VSDA = 0;
            delay_us ( 400 );
            }
            else //1：3 表示数据位 0 ,每个位用两个脉冲表示 
            {
            delay_us ( 400 );
            VSDA = 0;
            delay_us ( 1200 );
        }
        addr >>= 1;
    }
    VSDA = 1;
    EA = 1;//恢复中断
}

void ONE_LINE_VOL(uchar vol)//设置音量：vol（0-30）
{
    if(vol>30)vol=30;
    SendData(vol/10);
    SendData(vol%10);
    SendData(0x0C);
}

void ONE_LINE_PLAY_SONG(uchar song)//指定曲目播放   song: (1-255)
{
    uchar i;
    uchar tmp[3];
    tmp[0]=song/100;song%=100;
    tmp[1]=song/10;
    tmp[2]=song%10;   
	  SendData(0x0a);	//清除发送的数字
    for(i=0;i<3;i++)
    {
       if(tmp[i]!=0) SendData(tmp[i]);
    }
    SendData(0x0b); 
}
/***********************三线发码子程序************************/
Send_threelines(unsigned char addr) //三线发码子程序 //,unsigned char dat
{
 unsigned char i; 
 RST=0; 
 delay1ms(5); //上届全部delay，上届全部delay，延时影响结果。delay（455）
 RST=1; 
 delay1ms(20); /* 复位拉高20ms 1818*/
 CS=0; 
 delay1ms(5);/* 片选拉低5ms  455*/ 
 for(i=0;i<8;i++) 
   {SCL=0; 
    if(addr & 1)SDA=1; 
    else SDA=0; 
    addr>>=1; 
    delay150us(); /* 150us delay(14) */ 
    SCL=1; 
    delay150us(); 
   } 
 CS=1;  
}

/************************************************************
等待 BUSY 信号变高； 预先设定：播音期间BUSY为低电平
************************************************************/
void TEST_Busy(void)
{	uint times;
	BUSY=1;	   //对BUSY赋值1，准备读BUSY的状态
	for(times=0;times<50;times++) // 等待超过 5 秒最长语音段自动退出；
	{ delay(9091); // 调节组合语音间隔为100ms
    if(BUSY==1) break;	// 语音播完，退出
	}
}
/****************DS18B2 输出***************/
void ds1820disp(uchar z)//显示温度
{	uchar flagdat;
  disdata[0]=tvalue/100+0x30;//显示十位
  disdata[1]=tvalue%100/10+0x30;//显示个位
  disdata[2]=tvalue%10%10+0x30;//显示小数位
	   
  if(tflag==0)
		flagdat=0x20;//为正，20H空格,ASKII
  else
    flagdat=0x2d;//为负，﹣
  if(disdata[0]==0x30)
    {disdata[0]=0x20;//没值，空格
			if(disdata[1]==0x30)
				disdata[1]=0x20;//没值，空格
		}

  if(z==1)
    {
    wr_com(0x82);
    wr_dat(flagdat);//符号字位
    wr_com(0x83);
    wr_dat(disdata[0]);//百位数
    wr_com(0x84);
    wr_dat(disdata[1]);//十位数
    wr_com(0x85);
    wr_dat(0x2e);//小数点
    wr_com(0x86);
    wr_dat(disdata[2]);//个位数
   }
  if(z==2)
    {
    wr_com(0xc2);
    wr_dat(flagdat);//·符号字位
    wr_com(0xc3);
    wr_dat(disdata[0]);//百位数
    wr_com(0xc4);
    wr_dat(disdata[1]);//十位数
    wr_com(0xc5);
    wr_dat(0x2e);//小数点
    wr_com(0xc6);
    wr_dat(disdata[2]);//个位数
   }
}
/*******************超声波测距*************************/
void Conut(void)
	{
	 time=TH0*256+TL0;
	 TH0=0;
	 TL0=0;
	
	 S=(time*1.7)/100;     //算出来是CM
	 if((S>=700)||flag==1) //超出测量范围显示“-”
	 {	 
	  flag=0;
	 
	  display(0xc0, "-");
	  display(0xc1, ".");	//显示点
	  display(0xc2, "-");
	  display(0xc3, "-");
	  display(0xc4, "M");	//显示M
	 }
	 else
	 {
	  disbuff[0]=S%1000/100+0x30;
	  disbuff[1]=S%1000%100/10+0x30;
	  disbuff[2]=S%1000%10%10+0x30;
		display(0x81,"Distance:");
	  wr_com(0xc1);
		wr_dat(disbuff[0]);
	  display(0xc2, ".");	//显示点
    wr_com(0xc3);
		wr_dat(disbuff[1]);
    wr_com(0xc4);
		wr_dat(disbuff[2]);
	  wr_com(0xc5);
		wr_dat(0x4d);
	 }
	}

void zd0() interrupt 1 		 //T0中断用来计数器溢出,超过测距范围
  {
    flag=1;							 //中断溢出标志
  }

 void  StartModule() 		         //启动模块
  {//启动一次模块
	  Trig=1;			                     
	  _nop_(); _nop_(); _nop_(); _nop_(); _nop_(); _nop_(); 
	  _nop_(); _nop_();_nop_(); _nop_(); _nop_(); _nop_();
		_nop_(); _nop_(); _nop_(); _nop_(); _nop_(); _nop_();
		_nop_();_nop_(); _nop_();
	  Trig=0;
  }

void main()
{ uchar q,ledNum;
	uart_init(9600);
	Int0Init();
	Int1Init();
	delay1ms(2000);      //上电延时2秒，等待外设初始化
  ONE_LINE_VOL(20);
	lcd_init1();
	show1();
	delay1ms(20);
	ONE_LINE_PLAY_SONG(2);//JQ8009
	delay1ms(4000); 
	lcd_init2();
	while(1)
	{	read_temp(1);//读温度
    ds1820disp(1);//Lcd1602 显示温度
    read_temp(2);//读取数据
    ds1820disp(2);//显示数据
	  if(RI==1)
		 {
			RI=0;
			q=SBUF;
			ledNum=q;
			Hc595SendByte(ledNum);
		  delay1ms(20);        //一条指令发送完毕之后，需要间隔20ms在发送下一条指令
		  ONE_LINE_PLAY_SONG(q);//JQ8009
		 }
	}
}

//	ow_reset();
//	write_byte(0x33);
//	for (i=0;i<8;i++)//读取64位系列号
//  {
//   fCode[i] =  read_byte();
//  }
//  ow_reset();
//  DispCode();

void Int0() interrupt 0 //无法在Int0里放if？
{ uint WT;
	WT=read_temp(3);
	delay1ms(10);
	if(k1==0)
	{ lcd_init1();		
		display(0x80,"Water Tem:");
				Send_threelines(0x0a) ;
		TEST_Busy();

    wr_com(0xc0);
    wr_dat(WT/100+0x30);//十位数
				 Send_threelines(WT/100+0x00) ;      //播十位
		 TEST_Busy();	
		
    wr_com(0xc1);
    wr_dat(WT%100/10+0x30);//个位数
		 Send_threelines(WT%100/10+0x00) ;      //播十位
		 TEST_Busy();	
		
    wr_com(0xc2);
    wr_dat(0x2e);//小数点
		 Send_threelines(0x1d) ;          //点
		 TEST_Busy();	
		
    wr_com(0xc3);
    wr_dat(WT%100%10+0x30);//个位数
		  Send_threelines(WT%100%10+0x00) ;          //点
		 TEST_Busy();	
		 
		wr_com(0xc4);
		wr_dat(0xDF);//（2,7），°
  	wr_com(0xc5);
    wr_dat('C');//（2,8），C
		delay1ms(20);
	  ONE_LINE_PLAY_SONG(0);//JQ8009
	  delay1ms(500); 
		
		lcd_init2();
   }
}

void Int1()	interrupt 2		//外部中断1的中断函数
{
	delay1ms(10);	 //延时消抖
	if(k2==0)
	{ lcd_init1();
		TMOD=0x01;		   //设T0为方式1，GATE=1；
	  TH0=0;
	  TL0=0;          
	  ET0=1;             //允许T0中断
	  EA=1;			   //开启总中断	 
	  while(1)
	  { StartModule();
	    while(!Echo);		//当RX为零时等待
	    TR0=1;			    //开启计数
	    while(Echo);			//当RX为1计数并等待
	    TR0=0;				//关闭计数
      Conut();			//计算
	  	delay1ms(800);
	  }
	}
}