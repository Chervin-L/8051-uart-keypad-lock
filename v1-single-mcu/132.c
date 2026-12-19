#include <reg52.h>
#include <intrins.h>

#define LCD_Port P2    //数据口P2
sbit k1=P3^2;//中断0
sbit k2=P3^3;
#define uint unsigned int
#define uchar unsigned char
uchar temp,num,flag,r,WT,DK;
/***********************1602位定义********************************************/
sbit RW=P0^1;//P11 P2^1
sbit RS=P0^0;//P10 P2^0
sbit EN=P0^2;//P12 P2^2
sbit DQ=P0^3;//P31 学习板P37 03
uchar code str1[]={0x28,0x74,0xF6,0x96,0xF0,0x01,0x3C,0xDC};
uchar code str2[]={0x28,0xFD,0xDE,0x96,0xF0,0x01,0x3C,0x66};
uchar code str3[]={0x28,0x55,0xCD,0x95,0xF0,0x01,0x3C,0x21};
uchar code str4[]={0x28,0xB5,0xA0,0x95,0xF0,0x01,0x3C,0xF5};

uchar code str5[]={0x28,0x96,0x36,0x02,0x00,0x00,0x00,0x02};
uchar code str6[]={0x28,0x67,0x30,0x03,0x00,0x00,0x00,0x54};

uchar code table[8]={0x0c,0x12,0x12,0x0c,0x00,0x00,0x00,0x00};        
uchar data disdata[6];
uchar fCode[8];
uint tvalue;//放温度值
//uchar tflag;//温度±//在室温下，且路多，故省略符号位
/***********************语音模块控制IO口的定义************************/
sbit KEY=P0^5; /*P1_1为P1口的第2位*/ 
sbit RST=P2^4; /*P1_4为P3口的第3位*/ 
sbit SCL=P2^3; /*P3_2为P3口的第5位*/ 
sbit CS=P2^2;  /*P3_1为P3口的第4位*/ 
sbit SDA=P2^1; /*P3_0为P3口的第6位*/ 
sbit BUSY=P2^0;/*忙信号，判断是否在播音*/
sbit VSDA=P0^4;//JQ8900,一线 04
/***********************超声波测距************************/
sbit Trig = P0^6;
sbit Echo = P0^7;
uint  time=0;
unsigned long S=0;
bit  flagn =0;
uchar disbuff[4] ={ 0,0,0,0,};
/***********************74HC595三译八************************/
sbit SRCLK=P3^6;
sbit RCLK1=P3^5;
sbit SER=P3^4;
/*************************显示字符串定义*****************************/
uchar code table1[]={0xFF,0x7F,0x3F,0x1F,0x0F,0x07,0x03,0x01,0x00};
uchar code table3[]="******";
uchar code table4[]="Code is wrong!";
uchar code table5[]="You are right!";
uchar code table6[]="The second time!";
uchar code table7[]="The last time!";
uchar code table8[]="Input new password:";
uchar code table9[]="Modify right!!!";
uchar code table10[]="Password:";
uchar code table12[]="    Calling....";
uchar code table13[]="      ";
uchar code table14[]="Input again:";
uchar code table15[]="Modify error!!!";
/********************************************************************/
uchar  init_password[6]={1,2,3,4,5,6};//定义原始密码存放的数组
uchar  password[6]={0};//定义输入密码存放的数组
/******************************/
void lcd_init1();
void wr_com(uchar com);
void wr_dat(uchar dat1);
void keyscan();
void mima();
void mima1();
/***********************中断源***********************/
void Int0Init()
{
	//设置INT0
	IT0=1;//跳变沿出发方式（下降沿）
	EX0=1;//打开INT0的中断允许。	
	EA=1;//打开总中断	
}
void Int1Init()//设置INT1
{
	IT1=1;//跳变沿出发方式（低电平）
	EX1=1;//打开INT1的中断允许。	
	EA=1;//打开总中断	
}
void Timer0Init()
{
	TMOD|=0X01;//选择为定时器0模式，工作方式1，仅用TR0打开启动。
  TH0=0;
  TL0=0; 		//给定时器赋初值	
	ET0=1;//打开定时器0中断允许
	EA=1;//打开总中断
}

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

/**************************1602********************************/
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
	display(0x80,"T");
	display(0x81,"1");
	display(0x82,":");
	
	display(0x88,"T");
	display(0x89,"2");
	display(0x8a,":");

	display(0xc0,"T");
	display(0xc1,"3");
	display(0xc2,":");

	display(0xc8,"T");
	display(0xc9,"4");
	display(0xca,":");
}

void show2()
{ lcd_init1();
	display(0x80,"AVU:");
	display(0xc0,"Distance:");
	  display(0xcf,"M");
		wr_dat(0xDF);//（2,7），°
  	wr_com(0x8b);
    wr_dat('C');//（2,8），C	
	  display(0xcf,"M");
}

/***************************DS18B20 部分*****************************/
void delay(uint t)
{for(;t>0;t--);   //1=10us
}

/***********DS18B20 复位*************/
void ow_reset()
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
  if(a==4)
  {
  for(j=0;j<8;j++)
     write_byte(str4[j]);                //发送18B20序列号，先发送低字节
  }
  if(a==5)
  {
  for(j=0;j<8;j++)
     write_byte(str5[j]);                //发送18B20序列号，先发送低字节
  }
  if(a==6)
  {
  for(j=0;j<8;j++)
     write_byte(str6[j]);                //发送18B20序列号，先发送低字节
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
    if(z==4)
    {
            b20_Matchrom(4);                 //匹配ROM 4
    }
    if(z==5)
    {
            b20_Matchrom(5);                 //匹配ROM 5
    }
    if(z==6)
    {
            b20_Matchrom(6);                 //匹配ROM 6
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
    if(z==4)
    {
            b20_Matchrom(4);                 //匹配ROM 4
    }
    if(z==5)
    {
            b20_Matchrom(5);                 //匹配ROM 5
    }
    if(z==6)
    {
            b20_Matchrom(6);                 //匹配ROM 6
    }
    write_byte(0xbe);//读取温度
    a=read_byte();
    b=read_byte();
    tvalue=b;
    tvalue<<=8;
    tvalue=tvalue|a;
//    if(tvalue<0x0fff) 
//		{tflag=0;}
//    else
//    {tvalue=~tvalue+1;
//     tflag=1;
//    }
		tvalue=tvalue*0.0625*10+0.5;		//12位精度，步进1/16，可有小数点后4位，四舍五入
    return(tvalue);
}
/***********************Jq8900单线发码子程序***********************/
void SendData( uchar addr )//发送函数。
{
    uchar i;
    EA = 0;//发送时关掉中断，防止中断影响时序 
    VSDA = 1;//开始拉高 
    delay ( 1000 );
    VSDA = 0;//开始引导码
    delay ( 2000 );//此处延时最少要大于 2ms，此参数延时为 310ms 
    for ( i = 0; i < 8; i++ ) //总共 8 位数据 
    {
        VSDA = 1;
        if ( addr & 0x01 ) //3:1 表示数据位 1,每个位用两个脉冲表示 
        {
            delay ( 1200 );
            VSDA = 0;
            delay ( 400 );
            }
            else //1：3 表示数据位 0 ,每个位用两个脉冲表示 
            {
            delay ( 400 );
            VSDA = 0;
            delay ( 1200 );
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
void Send_threelines(unsigned char addr) //三线发码子程序 //,unsigned char dat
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
{	disdata[0]=tvalue/100+0x30;//显示十位
  disdata[1]=tvalue%100/10+0x30;//显示个位
  disdata[2]=tvalue%10%10+0x30;//显示小数位
//	uchar flagdat;
//  if(tflag==0)
//		flagdat=0x20;//为正，20H空格,ASKII
//  else
//    flagdat=0x2d;//为负，﹣
//  if(disdata[0]==0x30)
//    {disdata[0]=0x20;//没值，空格
//			if(disdata[1]==0x30)
//				disdata[1]=0x20;//没值，空格
//		}

  if(z==1)
  {
//   wr_com(0x82);
//   wr_dat(flagdat);//符号字位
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
  { wr_com(0x8b);
		wr_dat(disdata[0]);//百位数
		wr_com(0x8c);
		wr_dat(disdata[1]);//十位数
		wr_com(0x8d);
		wr_dat(0x2e);//小数点
		wr_com(0x8e);
		wr_dat(disdata[2]);//个位数
   }
  if(z==3)
  { wr_com(0xc3);
    wr_dat(disdata[0]);//百位数
    wr_com(0xc4);
    wr_dat(disdata[1]);//十位数
    wr_com(0xc5);
    wr_dat(0x2e);//小数点
    wr_com(0xc6);
    wr_dat(disdata[2]);//个位数
  }
  if(z==4)
  { wr_com(0xcb);
    wr_dat(disdata[0]);//百位数
    wr_com(0xcc);
    wr_dat(disdata[1]);//十位数
    wr_com(0xcd);
    wr_dat(0x2e);//小数点
    wr_com(0xce);
    wr_dat(disdata[2]);//个位数
  }  
}

/******************************/
//延时子程序
void delaykey(uint z)
{
	uint x,y;
	for(x=z;x>0;x--)
		for(y=110;y>0;y--);
}

void keyscan()		 
{
			P1=0x7f;
			temp=P1;
			temp=temp&0x0f;
			while(temp!=0x0f)
				{
					delaykey(5);
					temp=P1;
					temp=temp&0x0f;
					while(temp!=0x0f)
					{
						temp=P1;//按键消抖
					switch(temp)
						{
							case 0x7e:num=0;flag=1;//按键0被按下，且0为有效的按键
								break;
							case 0x7d:num=1;flag=1;//按键1被按下，且1为有效的按键
								break;
							case 0x7b:num=2;flag=1;//按键2被按下，且2为有效的按键
								break;
							case 0x77:num=3;flag=1;//按键3被按下，且3为有效的按键
								break;
						}
					while(temp!=0x0f)
						{
							temp=P1;
							temp=temp&0x0f;
						}
					}
				}

			P1=0xbf;
			temp=P1;
			temp=temp&0x0f;
			while(temp!=0x0f)
				{
					delaykey(5);
					temp=P1;
					temp=temp&0x0f;
					while(temp!=0x0f)
					{
						temp=P1;//消抖
					switch(temp)
						{
							case 0xbe:num=4;flag=1;//按键4被按下，且4为有效的按键
								break;
							case 0xbd:num=5;flag=1;//按键5被按下，且5为有效的按键
								break;
							case 0xbb:num=6;flag=1;//按键6被按下，且6为有效的按键
								break;
							case 0xb7:num=7;flag=1;//按键7被按下，且7为有效的按键
								break;
						}
					while(temp!=0x0f)
						{
							temp=P1;
							temp=temp&0x0f;
						}
					}
				}

			P1=0xdf;
			temp=P1;
			temp=temp&0x0f;
			while(temp!=0x0f)
				{
					delaykey(5);
					temp=P1;
					temp=temp&0x0f;
					while(temp!=0x0f)
					{
						temp=P1;
					switch(temp)
						{
							case 0xde:num=8;flag=1;//按键8被按下，且8为有效的按键
								delay1ms(20);
								ONE_LINE_PLAY_SONG(3);//JQ8009
								delay1ms(500);
								break;
							case 0xdd:num=9;flag=1;//按键9被按下，且9为有效的按键
									 delay1ms(20);
									 ONE_LINE_PLAY_SONG(3);//JQ8009
									 delay1ms(500);
								break;
							case 0xdb:num=10;//按键10被按下，且该键无效

								break;
							case 0xd7:num=11;	//按键11被按下，且该键无效

								break;
						}
					while(temp!=0x0f)
						{
							temp=P1;
							temp=temp&0x0f;
						}
					}
				}
				
			P1=0xef;
			temp=P1;
			temp=temp&0x0f;
			while(temp!=0x0f)
				{
					delaykey(5);
					temp=P1;
					temp=temp&0x0f;
					while(temp!=0x0f)
					{
						temp=P1;
					switch(temp)
						{
							case 0xee:num=12;//按键12被按下，且该键无效

								break;
							case 0xed:num=13;flag=1;//按键13，即修改密码键被按下，且13为有效的按键
								break;
							case 0xeb:num=14;flag=1;//按键14，即退格键被按下，且14为有效的按键
								break;
							case 0xe7:num=15;flag=1;//按键15，即输入密码键被按下，且15为有效的按键
								break;
						}
					while(temp!=0x0f)
						{
							temp=P1;
							temp=temp&0x0f;
						}
					}
				}
}
/*******************超声波测距*************************/
void Conut(void)
{
	 time=TH0*256+TL0;
	 TH0=0;
	 TL0=0;
	
	 S=(time*1.7)/100;     //算出来是CM
	 if((S>=700)||flagn==1) //超出测量范围显示“-”
	 {	 
	  flagn=0;
	  display(0xca, "-");
	  display(0xcb, ".");	//显示点
	  display(0xcc, "-");
	  display(0xcd, "-");
	 }
	 else
	 {
	  disbuff[0]=S%1000/100+0x30;
	  disbuff[1]=S%1000%100/10+0x30;
	  disbuff[2]=S%1000%10%10+0x30;
	  wr_com(0xca);
		wr_dat(disbuff[0]);
	  display(0xcb, ".");	//显示点
    wr_com(0xcc);
		wr_dat(disbuff[1]);
    wr_com(0xcd);
		wr_dat(disbuff[2]);
	 }
}
void  StartModule() 		 //一次启动模块
{		Trig=1;			                     
	  _nop_(); _nop_(); _nop_(); _nop_(); _nop_(); _nop_(); 
	  _nop_(); _nop_();_nop_(); _nop_(); _nop_(); _nop_();
		_nop_(); _nop_(); _nop_(); _nop_(); _nop_(); _nop_();
		_nop_();_nop_(); _nop_();
	  Trig=0;
}
	
/****************主函数**************/
void main()
{ uchar m=0,w=0;

	delay1ms(2000);      //上电延时2秒，等待外设初始化
  ONE_LINE_VOL(10);
	lcd_init1();
	show1();	//欢迎
	delay1ms(20);
	ONE_LINE_PLAY_SONG(2);//JQ8009
	delay1ms(3000);
  Hc595SendByte(0x00);
	delay1ms(500);
	Hc595SendByte(0xFF);
	
  wr_com(0x0c);//显示，关光标
	do
	{			
		keyscan();
	}
	while(num!=15);//在输入密码键按下之前一直进行键盘扫描
  
	mima();//子程序调用
  while((password[m]==init_password[m])&m<6)
		{ m++;
	  }//六位范围内，每次输入与设置密码一致就go on
	if(m>=6)
		{ mima1();//输入超出六位，调用子程序
	  }
	else
		{ m=0;
	  	wr_com(0x80+0x40);//显示从第二行开始
		  for(r=0;r<14;r++)
			{ delaykey(20);
		  	wr_dat(table4[r]);//显示密码错误
		  }
		delay1ms(20);
	  ONE_LINE_PLAY_SONG(3);//JQ8009
	  delaykey(2000);//延时
		  lcd_init1();//1602初始化	
		  for(r=0;r<16;r++)
			{ delaykey(20);
			  wr_dat(table6[r]);//显示第二次输入
			}
			Hc595SendByte(0x00);
    	delay1ms(500);
	    Hc595SendByte(0xFF);
			
		delaykey(2000);
    mima();//第二次输入过程
		while((password[m]==init_password[m]) & m<6 )
			{m++;
			}//password=init_password，且m<6,m就一直自加
		if(m>=6)//m>6才有动作
			{ mima1();
			}
		else
			{m=0;
			 wr_com(0x80+0x40);
			 for(r=0;r<14;r++)
				 {delaykey(20);
			 	  wr_dat(table4[r]);//显示密码错误	
				 }
		delay1ms(20);
	  ONE_LINE_PLAY_SONG(3);//JQ8009
				 
	     delaykey(2000);
		   lcd_init1();//1602初始化	
	     for(r=0;r<14;r++)
				 {delaykey(20);
				  wr_dat(table7[r]);//最后一次机会	
				 }
		    Hc595SendByte(0x00);
				delay1ms(500);
				Hc595SendByte(0xFF);
				 
			 delaykey(2000);
			 mima();//第三次输入过程
			 while((password[m]==init_password[m]) & m<6)
				 {m++;
				 }
			 if(m>=6)
				 {mima1();
			   }
			 else
				 {lcd_init1();//1602初始化
					wr_com(0x80+0x40);
					for(r=0;r<14;r++)
						{delaykey(20);
						 wr_dat(table12[r]);
						}//显示报警
				  wr_com(0x0c);
					Hc595SendByte(0xFF);
					delay1ms(500);
					Hc595SendByte(0x00);
					 while(1)
					{delay1ms(20);
					 ONE_LINE_PLAY_SONG(1);//JQ8009
					 delay1ms(1000);
					} 
				  }
			}
		}
}

void mima()//输入和退格
{	uchar w=0;
	lcd_init1();
	for(r=0;r<9;r++)
		{ delaykey(20);
		  wr_dat(table10[r]);	//显示请输入密码
		}
		delay1ms(20);
	  ONE_LINE_PLAY_SONG(4);//JQ8009
		delay1ms(1000);
	do
  	{	flag=0;//释放flag
    	keyscan();
		  wr_com(0x80+9+w);//接着password：后第w位处显示
		  if(flag==1&&num<=9)//输入的是0—9的情况下
	    	{ password[w]=num;//将输入的数存入数组的相应位
	    	  wr_dat(table3[w]);//1602显示*
					Hc595SendByte(table1[w+1]);
	    	  w++;//位数加一
	    	  if(w==6)
	    	  wr_com(0x0c);//六位都输入后，显示从屏幕左方开始	
	    	}
	  	if(flag==1&&num==14)//如果退格键被按下	
	    	{ w--;//位数减一
	    	  if(w==255)
	    	  w=w+1;//如果位数变成-1，即255，则加一，变成0
					
	    	  wr_com(0x80+9+w);//从字符串后第w位处开始显示
	    	  wr_dat(table13[w+1]);//显示"   "
					Hc595SendByte(table1[w]);
	    	  if(flag==1&&num<=9)
	  	    	{ password[w]=num;
	 	        	wr_dat(table3[w]);
						}	
				}
     } while(w<=5);//输入六个数
}

void mima1()
{	
	uchar f=0,n=0,d=0;
	Int0Init();
	Timer0Init();
	Int1Init();	
	wr_com(0x80+0x40); //从第二行开始显示
	for(r=0;r<14;r++)
		{delaykey(20);
		 wr_dat(table5[r]);//正确匹配六个，显示密码正确	
		}

	  lcd_init2();
		delay1ms(20);
	  ONE_LINE_PLAY_SONG(7);//JQ8009
	  delaykey(2000);delay1ms(500); 
		Hc595SendByte(0x00);
	  Hc595SendByte(0xFF);
 	do
  	{	num=16;
			keyscan();
		read_temp(1);//读温度
    ds1820disp(1);//Lcd1602 显示温度
    read_temp(2);//读取数据
    ds1820disp(2);//显示数据
		read_temp(3);//读温度
		ds1820disp(3);//Lcd1602 显示温度	
		read_temp(4);//读取数据
		ds1820disp(4);//显示数据			
		}
	while(num!=13);//在改密码键按下前一直扫描键盘			
	if(flag==1&&num==13)
		{ lcd_init1();//显示初始化
			for(r=0;r<15;r++)
			{
			delaykey(20);
			wr_dat(table8[r]);//显示输入新密码
			}
			wr_com(0x0c);//显示，关光标
			wr_com(0x80+0x40+n);//从第二行开始显示
			wr_com(0x0e);//显示开关初始化
		}
			Hc595SendByte(0x00);
    	delay1ms(500);
	    Hc595SendByte(0xFF);
	do
		{	num=16;
			keyscan();	
			wr_com(0x80+0x40+n);									
			if(flag==1&&num<=9)
	 			{ init_password[n]=num;//将输入值存入新的密码数组的相应位
	  			wr_dat(table3[n]);//显示*
					Hc595SendByte(table1[n+1]);
	  			n++;
					if(n==6)
		  		wr_com(0x0c);//显示开及光标设置。
	 			}
			if(flag==1&&num==14)	
				{ n--;//如果退格键按下，左移一位
					if(n==255)
					n=n+1;//如果n减为负值则从0开始
					
					wr_com(0x80+0x40+n);//从相应位置开始显示
					wr_dat(table13[n]);//显示空字符	
					Hc595SendByte(table1[n]);
					if(flag==1&&num<=9)//输入设置的数字
	 					{
	  					password[n]=num;
	  					wr_dat(table3[n]);
						}	
	 				}						
			} while(n<=5);

		lcd_init1();
		for(r=0;r<12;r++)
		{ delaykey(20);
	  	wr_dat(table14[r]);	//显示重新输入
		}
			Hc595SendByte(0x00);
    	delay1ms(500);
	    Hc595SendByte(0xFF);
		
		do
  		{	flag=0;
    		keyscan();
			  wr_com(0x80+0x40+d);
		   	if(flag==1&&num<=9)
					{ password[d]=num;//将输入值存入数组password中
	  				wr_dat(table3[d]);
						Hc595SendByte(table1[d+1]);
	  				d++;
					  if(d==6)
					  wr_com(0x0c);//显示开及光标设置
	 			  }
					if(flag==1&&num==14)	
						{ d--;
							if(d==255)
							d=d+1;
							
							wr_com(0x80+0x40+d);
							wr_dat(table13[d+1]);	
							Hc595SendByte(table1[d]);
							if(flag==1&&num<=9)
	 							{
	  							password[d]=num;
	  							wr_dat(table3[d]);				
								}	
	 					}
   		 }	while(d<=5);
			
		 while((password[f]==init_password[f])&f<6)
				{f++;
				}//如果数组password和数组init_password的相应位相同，f值加一
				if(f>=6)
					{
						lcd_init1();
						for(r=0;r<15;r++)//两数组完全相同，显示重置成功
							{ delaykey(20);
							  wr_dat(table9[r]);
							}
				delay1ms(20);
				ONE_LINE_PLAY_SONG(5);//JQ8009
				delaykey(5000);
						main();//转到主程序		
					}
				else
					{ lcd_init1();
						for(r=0;r<15;r++)//两数组不同，显示重置失败
							{ delaykey(20);
						  	wr_dat(table15[r]);
							}
				    delaykey(5000);
				    main();//转到主程序							
					}						
}

void Int0() interrupt 0
{ uint a,b,p;
	delay1ms(10);
	if(k1==0)
	{
		show2();
		do 
		{
		a=read_temp(5);
		b=read_temp(6);//读取数据
		p=(a+b)*0.5;
	  wr_com(0x86);
		wr_dat(p/100+0x30);
	  wr_com(0x87);
    wr_dat(p%100/10+0x30);
		display(0x88, ".");	//显示点
    wr_com(0x89);
		wr_dat(p%100%10+0x30);
			StartModule();
		   while(!Echo);		//当RX为零时等待
		   TR0=1;			    //开启计数
		   while(Echo);			//当RX为1计数并等待
		   TR0=0;				//关闭计数
		   Conut();			//计算
			delay1ms(80);
			keyscan();
	 	}while(num!=10);
		lcd_init1();//降低Lcd1602乱码概率
	  lcd_init2();
   }
}

void Int1()	interrupt 2		//外部中断1的中断函数
{ uint a,b,c,d,p;
	a=read_temp(1);
	b=read_temp(2);
	c=read_temp(3);
	d=read_temp(4);
	delay1ms(10);	 //延时消抖
	if(k2==0)								//算平均温度并播报
	{ p=(a+b+c+d)*0.25;
	  		 Send_threelines(0x0a) ;
		TEST_Busy();
				 Send_threelines(p/100+0x00) ;      //播十位
		TEST_Busy();	
				 Send_threelines(p%100/10+0x00) ;      //播十位
		TEST_Busy();			
		     Send_threelines(0x1d) ;          //点
	  TEST_Busy();	
		     Send_threelines(p%100%10+0x00) ;          //点
		TEST_Busy();	
		delay1ms(20);
	  ONE_LINE_PLAY_SONG(0);//JQ8009
	  delay1ms(500);
	}
}

void Timer0() interrupt 1
{
    flagn=1;							 //中断溢出标志
}