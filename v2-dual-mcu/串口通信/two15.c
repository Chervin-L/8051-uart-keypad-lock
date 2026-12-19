#include <stc15.h>
#include <intrins.h>

#define LCD_Port P0    //数据口
#define uint unsigned int
#define uchar unsigned char
uchar temp,num,flag,r;
/*********************串口通信相关********************/
uchar i=0;
uchar dat=0XFF;     //串行发送临时传递参数
uchar temp1=0XFF;    //串行接收临时传递参数 
uchar busy;     //正忙标志(数据正在传输)
void GPIO(void);    //IO口初始化函数
void UartInit(void);  //9600bps@11.0592MHz 串行口1初始化函数
void SendData(void);  //发送串口数据 (串行发送采用查询方式)
/*************************显示字符串定义*****************************/
uchar code table1[]="You are welcome";
uchar code table3[]="******";
uchar code table4[]="code is wrong!";
uchar code table5[]="you are right!";
uchar code table6[]="the second time!";
uchar code table7[]="the last time!";
uchar code table8[]="Input new password:";
uchar code table9[]="Modify right!!!";
uchar code table10[]="password:";
uchar code table12[]="    calling....";
uchar code table13[]="      ";
uchar code table14[]="Input again:";
uchar code table15[]="Modify error!!!";
/********************************************************************/
uchar  init_password[6]={1,2,3,4,5,6};//定义原始密码存放的数组
uchar  password[6]={0};//定义输入密码存放的数组
/*******************************************************************/
//1602位定义
sbit RS=P2^7;// 数据/指令
sbit RW=P2^6;// 读/写
sbit EN=P2^5;// 使能端
/******************************/
sbit beep=P3^7;

void mima();
void mima1();

void delay1ms(unsigned char count) //1ms时子程序 
{
 unsigned char i,j,k; 
 for(k=count;k>0;k--) 
   for(i=2;i>0;i--) 
     for(j=248;j>0;j--); 
 } 

/**************************1602********************************/
void wr_com(unsigned char com)//写命令
{ 
	 delay1ms(1);
   RS=0;				//1是数据，0是命令
   RW=0;				//0是写，1是读
   EN=0;
   P0=com;			//信息来自P0
   delay1ms(1);
   EN=1;				//允许写
   delay1ms(1);
   EN=0;				//写完
}
void wr_dat(unsigned char dat)//写数据
{ 
	 delay1ms(1);
   RS=1;RW=0;EN=0;P0=dat;
   delay1ms(1);
   EN=1;				
   delay1ms(1);
   EN=0;	
}
void display(unsigned char ad,unsigned char *p)//显示
{
	while(*p!='\0')
	{
		wr_com(ad);
		wr_dat(*p++);
		ad++;
		delay1ms(1);
	}
}
void lcd_init1()		//初始化
{
	delay1ms(15);
  wr_com(0x38);delay1ms(5);//显示模式设置，8字节，两行
  wr_com(0x08);delay1ms(5);//显示关闭
  wr_com(0x01);delay1ms(5);//显示清屏
  wr_com(0x06);delay1ms(5);//光标移动设置
  wr_com(0x0c);delay1ms(5);//显示开。光标设置为无光标
}

/******************************/
//延时子程序
void delay(uint z)
{
	uint x,y;
	for(x=z;x>0;x--)
		for(y=110;y>0;y--);
}
/*************按键扫描*****************/
void keyscan()		 
{
			P1=0x7f;
			temp=P1;
			temp=temp&0x0f;
			while(temp!=0x0f)
				{
					delay(5);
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
					delay(5);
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
					delay(5);
					temp=P1;
					temp=temp&0x0f;
					while(temp!=0x0f)
					{
						temp=P1;
					switch(temp)
						{
							case 0xde:num=8;flag=1;//按键8被按下，且8为有效的按键
								break;
							case 0xdd:num=9;flag=1;//按键9被按下，且9为有效的按键
								break;
							case 0xdb:num=10;//按键10被按下，且该键无效
								break;
							case 0xd7:num=11;//按键11被按下，且该键无效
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
					delay(5);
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
/****************主函数**************/
void main()
{ uchar m=0,w=0;
	GPIO();     //IO口初始化函数
  UartInit(); //串行口1初始化函数
	ES=1;       //允许串行口1中断
  EA=1;       //总中断允许控制位
	lcd_init1();//1602初始化
	for(r=0;r<15;r++)
	{
	  delay(5);
	  wr_dat(table1[r]);	//显示欢迎界面
	}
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
			{ delay(20);
		  	wr_dat(table4[r]);//显示密码错误
		  }
	    delay(2000);//延时
		  lcd_init1();//1602初始化

		  for(r=0;r<16;r++)
			{ delay(20);
			  wr_dat(table6[r]);//显示第二次输入
			}
			
		delay(2000);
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
				 {delay(20);
			 	  wr_dat(table4[r]);//显示密码错误	
				 }
	     delay(2000);
		   lcd_init1();//1602初始化	
	     for(r=0;r<14;r++)
				 {delay(20);
				  wr_dat(table7[r]);//最后一次机会	
				 }
				 
			 delay(2000);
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
						{delay(20);
						 wr_dat(table12[r]);
						}//显示报警
				  wr_com(0x0c);				     
			 	  while(1)
		   		  {delay(1);
						 beep=~beep;					
		 				}//喇叭发出警报音
				  }
			}
		}
}

void mima()//输入和退格
{	uchar w=0;
	lcd_init1();
	for(r=0;r<9;r++)
		{ delay(20);
		  wr_dat(table10[r]);	//显示请输入密码
		}
	do
  	{	flag=0;//释放flag
    	keyscan();
		  wr_com(0x80+9+w);//接着password：后第w位处显示
		  if(flag==1&&num<=9)//输入的是0—9的情况下
	    	{ password[w]=num;//将输入的数存入数组的相应位
	    	  wr_dat(table3[w]);//1602显示*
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
	    	  if(flag==1&&num<=9)
	  	    	{ password[w]=num;
	 	        	wr_dat(table3[w]);				
						}	
				}
     } while(w<=5);//输入六个数
}

void mima1()
{	uchar f=0,n=0,d=0;
	wr_com(0x80+0x40); //从第二行开始显示
	for(r=0;r<14;r++)
		{delay(20);
		 wr_dat(table5[r]);//正确匹配六个，显示密码正确	
		}
	ES=0;	
	dat=0x07;//播报正确
	SendData();  //发送串口数据
	ES=1;
	EA=0;

	delay(2000);
 	do
  	{	num=16;
			keyscan();
		}
	while(num!=13);//在改密码键按下前一直扫描键盘			
	if(flag==1&&num==13)
		{ lcd_init1();//显示初始化
			for(r=0;r<15;r++)
			{
			delay(20);
			wr_dat(table8[r]);//显示输入新密码
			}

			wr_com(0x0c);//显示，关光标
			wr_com(0x80+0x40+n);//从第二行开始显示
			wr_com(0x0e);//显示开关初始化
		}
	do
		{	num=16;
			keyscan();	
			wr_com(0x80+0x40+n);									
			if(flag==1&&num<=9)
	 			{ init_password[n]=num;//将输入值存入新的密码数组的相应位
	  			wr_dat(table3[n]);//显示*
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
					if(flag==1&&num<=9)//输入设置的数字
	 					{
	  					password[n]=num;
	  					wr_dat(table3[n]);				
						}	
	 				}						
			} while(n<=5);

		lcd_init1();
		for(r=0;r<12;r++)
		{ delay(20);
	  	wr_dat(table14[r]);	//显示重新输入
		}
		do
  		{	flag=0;
    		keyscan();
			  wr_com(0x80+0x40+d);
		   	if(flag==1&&num<=9)
					{ password[d]=num;//将输入值存入数组password中
	  				wr_dat(table3[d]);
	  				d++;
					  if(d==6)
					  wr_com(0x0c);//显示开及光标设置。
	 			  }
					if(flag==1&&num==14)	
						{ d--;
							if(d==255)
							d=d+1;
							wr_com(0x80+0x40+d);
							wr_dat(table13[d+1]);	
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
							{ delay(20);
							  wr_dat(table9[r]);
							}				
					  delay(5000);
						main();//转到主程序		
					}
				else
					{ lcd_init1();
						for(r=0;r<15;r++)//两数组不同，显示重置失败
							{ delay(20);
						  	wr_dat(table15[r]);
							}
				    delay(5000);
				    main();//转到主程序							
					}						
}
//-----------------------------------IO口初始化函数-----------------------------//
void GPIO(void)
{
 P0M1=0;P0M0=0;
 P1M1=0;P1M0=0;
 P2M1=0;P2M0=0;
 P3M1=0;P3M0=0;
 P4M1=0;P4M0=0;
 P5M1=0;P5M0=0;
}
//-------------------------------------串行口1初始化函数-----------------------------//
void UartInit(void)		//9600bps@12.000MHz
{
	SCON = 0x50;		//8位数据,可变波特率
	AUXR |= 0x40;		//定时器1时钟为Fosc,即1T
	AUXR &= 0xFE;		//串口1选择定时器1为波特率发生器
	TMOD &= 0x0F;		//设定定时器1为16位自动重装方式
	TL1 = 0xC7;		//设定定时初值
	TH1 = 0xFE;		//设定定时初值
	ET1 = 0;		//禁止定时器1中断
	TR1 = 1;		//启动定时器1
}

//-----------------------发送串口数据(串行发送采用查询方式)-------------------------------//
void SendData(void)
{
    while(busy);          //等待前面的数据发送完成
    busy = 1;             //将正忙标志置1，
    SBUF = dat;          //串行发送
}