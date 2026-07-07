/**
  *****************************************************************************
  *                            时钟芯片PCF8563驱动
  *
  *                       (C) Copyright 2000-2020, ***
  *                            All Rights Reserved
  *****************************************************************************
  *
  * @File    : pcf8563.c
  * @By      : Sam Chan
  * @Version : V1.0
  * @Date    : 2012 / 08 / 28
  *
  *****************************************************************************
  *                                   Update
  * @Version : V1.0.1
  * @By      : Sam Chan
  * @Date    : 2013 / 10 / 20
  * @Brief   : A、增加显示时间日期格式数组
  *            B、增加读取时间处理函数，读取到的时间日期信息直接转换成ASCII保存到时间格式数组中
  *            C、调用时间日期处理函数，显示或者打印到串口的话直接显示或者打印时间格式数组即可
  *
  * @Version : V1.0.2
  * @By      : Sam Chan
  * @Date    : 2014 / 02 / 26
  * @Brief   : 修正年结构为16位数值，数值位，比如20xx、19xx
  *
  * @Version : V1.0.3
  * @By      : Sam Chan
  * @Date    : 2014 / 03 / 09
  * @Brief   : 增加PCF8563是否存在检测函数
  *
  * @Version : V1.0.4
  * @By      : Sam Chan
  * @Date    : 2014 / 05 / 10
  * @Brief   : A、增加导入默认参数函数，方便移植
  *            B、增加对C++环境的支持
  *
  * @Version : V1.0.5
  * @By      : Sam Chan
  * @Date    : 2014 / 07 / 19
  * @Brief   : A、修正显示时间时bug，显示字符后有乱码现象或者显示了不该显示的字符
  *            B、增加直接设置时间函数，方便用类似于USMART这样的工具直接调整
  *
  * @Version : V2.0
  * @By      : Sam
  * @Date    : 2015 / 05 / 15
  * @Brief   : 全面修改代码，增加带BIN和BCD转换功能
  *
  * @Version : V3.0
  * @By      : Angel_YY
  * @Date    : 2021 / 10 / 15
  * @Brief   : 增加了判断日期合法性，初始化时钟等函数
  *
  *****************************************************************************
**/

#include "i2c.h"
#include "pcf8563_iic.h"
#define INST_RTC 0
/******************************************************************************
                            定义相关的变量函数
******************************************************************************/

unsigned char buffer[4];

/**
  *****************************************************************************
  * @Name   : 将BIN转换为BCD
  *
  * @Brief  : none
  *
  * @Input  : BINValue: 输入BIN
  *
  * @Output : none
  *
  * @Return : BCD格式数值
  *****************************************************************************
**/
static unsigned char RTC_BinToBcd2(unsigned char BINValue)
{
    unsigned char bcdhigh = 0;

    while (BINValue >= 10)
    {
        bcdhigh++;
        BINValue -= 10;
    }

    return ((unsigned char)(bcdhigh << 4) | BINValue);
}

/**
  *****************************************************************************
  * @Name   : 将BCD转换为BIN
  *
  * @Brief  : none
  *
  * @Input  : BCDValue: 输入BCD
  *
  * @Output : none
  *
  * @Return : BIN格式数值
  *****************************************************************************
**/
static unsigned char RTC_Bcd2ToBin(unsigned char BCDValue)
{
    unsigned char tmp = 0;

    tmp = ((unsigned char)(BCDValue & (unsigned char)0xF0) >> (unsigned char)0x04) * 10;
    return (tmp + (BCDValue & (unsigned char)0x0F));
}

/**
  *****************************************************************************
  * @Name   : PCF8563某寄存器写入一个字节数据
  *
  * @Brief  : none
  *
  * @Input  : REG_ADD：要操作寄存器地址
  *           dat：    要写入的数据
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_Write_Byte(unsigned char REG_ADD, unsigned char dat)
{
    unsigned char sendBuff[8];
    sendBuff[0] = REG_ADD;
    sendBuff[1] = dat;
    RTC_8563_SendData(INST_RTC,sendBuff,2,1);
    //mydelay(5000);
} 

/**
  *****************************************************************************
  * @Name   : PCF8563某寄存器读取一个字节数据
  *
  * @Brief  : none
  *
  * @Input  : REG_ADD：要操作寄存器地址
  *
  * @Output : none
  *
  * @Return : 读取得到的寄存器的值
  *****************************************************************************
**/
unsigned char PCF8563_Read_Byte(unsigned char REG_ADD)
{
    unsigned char sendBuff[2];
    unsigned char recvBuff[2];
    sendBuff[0] = REG_ADD;
    RTC_8563_SendData(INST_RTC,sendBuff,1,1);   //写入要读取的寄存器地址

    RTC_8563_ReceiveData(INST_RTC,recvBuff,1,1);
    return recvBuff[0];
}

/**
  *****************************************************************************
  * @Name   : PCF8563写入多组数据
  *
  * @Brief  : none
  *
  * @Input  : REG_ADD：要操作寄存器起始地址
  *           num：    写入数据数量
  *           *WBuff： 写入数据缓存
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_Write_nByte(unsigned char REG_ADD, unsigned char num, unsigned char *pBuff)
{
    unsigned char i = 0;
    unsigned char sendBuff[17];
    if(num>16)    //不支持一次写入超过16字节
    {
        return;
    }
    sendBuff[0] = REG_ADD;
    for(i=0;i<num;i++)
    {
        sendBuff[i+1] = *pBuff;
        pBuff++;
    }
    RTC_8563_SendData(INST_RTC,sendBuff,num+1,1);
    //mydelay(5000);
}

/**
  *****************************************************************************
  * @Name   : PCF8563读取多组数据
  *
  * @Brief  : none
  *
  * @Input  : REG_ADD：要操作寄存器起始地址
  *           num：    读取数据数量
  *
  * @Output : *WBuff： 读取数据缓存
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_Read_nByte(unsigned char REG_ADD, unsigned char num, unsigned char *pBuff)
{
    unsigned char sendBuff[2];
    //status_t retCode;
    //unsigned short usFlag=6000;
    sendBuff[0] = REG_ADD;
    RTC_8563_SendData(INST_RTC,sendBuff,1,1);   //写入要读取的寄存器地址
    //while((retCode = LPI2C_DRV_MasterGetTransferStatus(INST_RTC,NULL)) == STATUS_BUSY){};
    //mydelay(5000);
    RTC_8563_ReceiveData(INST_RTC,pBuff,num,1);
    //while((retCode = LPI2C_DRV_MasterGetTransferStatus(INST_RTC,NULL)) == STATUS_BUSY){};
    //mydelay(5000);
    return ;
}

/**
  *****************************************************************************
  * @Name   : PCF8563检测是否存在
  *
  * @Brief  : 向定时器倒计时寄存器写入一个数值再读取出来做对比，相同正确，不同则错误
  *
  * @Input  : none
  *
  * @Output : none
  *
  * @Return : 0: 正常
  *           1: PCF8563错误或者损坏
  *****************************************************************************
**/
unsigned char PCF8563_Check(void)
{
    unsigned char test_value = 0;
    unsigned char Time_Count = 0;  //定时器倒计时数据缓存

    if(PCF8563_Read_Byte(PCF8563_Address_Timer) & 0x80)  //如果打开了定时器，则先关闭
    {
        PCF8563_Write_Byte(PCF8563_Address_Timer, PCF_Timer_Close);  //先关闭定时器
        Time_Count = PCF8563_Read_Byte(PCF8563_Address_Timer_VAL);  //先保存计数值
    }

    PCF8563_Write_Byte(PCF8563_Address_Timer_VAL, PCF8563_Check_Data);  //写入检测值
    for(test_value = 0;test_value < 50;test_value++)  {}  //延时一定时间再读取
    test_value = PCF8563_Read_Byte(PCF8563_Address_Timer_VAL);  //再读取回来

    if(Time_Count != 0)  //启动了定时器功能，则恢复
    {
        PCF8563_Write_Byte(PCF8563_Address_Timer_VAL, Time_Count);  //恢复现场
        PCF8563_Write_Byte(PCF8563_Address_Timer, PCF_Timer_Open);  //启动定时器
    }

    if(test_value != PCF8563_Check_Data)  return 1;  //器件错误或者损坏

    return 0;  //正常
}

/**
  *****************************************************************************
  * @Name   : PCF8563启动
  *
  * @Brief  : none
  *
  * @Input  : none
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_Start(void)
{
    unsigned char temp = 0;

    temp = PCF8563_Read_Byte(PCF8563_Address_Control_Status_1);  //读取控制/状态寄存器1
    if (temp & PCF_Control_ChipStop)
    {
        temp &= PCF_Control_ChipRuns;  //运行芯片
    }
    if ((temp & (1<<7)) == 0)  //普通模式
    {
        temp &= PCF_Control_TestcClose;  //电源复位模式失效
    }
    PCF8563_Write_Byte(PCF8563_Address_Control_Status_1, temp);  //再写入数值
}

/**
  *****************************************************************************
  * @Name   : PCF8563停止
  *
  * @Brief  : 时钟频率输出CLKOUT 在 32.768kHz 时可用
  *
  * @Input  : none
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_Stop(void)
{
    unsigned char temp = 0;

    temp = PCF8563_Read_Byte(PCF8563_Address_Control_Status_1);  //读取控制/状态寄存器1
    temp |= PCF_Control_ChipStop;  //停止运行
    PCF8563_Write_Byte(PCF8563_Address_Control_Status_1, temp);  //再写入数值
}

/**
  *****************************************************************************
  * @Name   : PCF8563设置运行模式
  *
  * @Brief  : none
  *
  * @Input  : Mode: 运行模式
  *                 = PCF_Mode_Normal
  *                 = PCF_Mode_EXT_CLK
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetMode(unsigned char Mode)
{
    unsigned char temp = 0;

    temp = PCF8563_Read_Byte(PCF8563_Address_Control_Status_1);  //读取寄存器值
    if (Mode == PCF_Mode_EXT_CLK)  //EXT_CLK测试模式
    {
        temp |= PCF_Control_Status_EXT_CLKMode;
    }
    else if (Mode == PCF_Mode_Normal)
    {
        temp &= PCF_Control_Status_NormalMode;
        temp &= ~(1<<3);  //电源复位功能失效
    }
    PCF8563_Write_Byte(PCF8563_Address_Control_Status_1, temp);
}

/**
  *****************************************************************************
  * @Name   : PCF8563设置电源复位功能开启与关闭
  *
  * @Brief  : none
  *
  * @Input  : NewState: 状态，PCF8563_PowerResetEnablePCF8563_PowerResetDisable
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetPowerReset(unsigned char NewState)
{
    unsigned char TestC = 0;

    TestC = PCF8563_Read_Byte(PCF8563_Address_Control_Status_1);  //获取寄存器值
    TestC &= ~(1<<3);  //清除之前设置
    if (NewState == PCF8563_PowerResetEnable)  //复位功能有效
    {
        TestC |= PCF8563_PowerResetEnable;
    }
    else if (NewState == PCF8563_PowerResetDisable)
    {
        TestC &= ~PCF8563_PowerResetEnable;  //失效，普通模式是值逻辑0，即失效
    }
    PCF8563_Write_Byte(PCF8563_Address_Control_Status_1, TestC);  //写入数值
}

/**
  *****************************************************************************
  * @Name   : PCF8563设置输出频率
  *
  * @Brief  : none
  *
  * @Input  :*PCF_CLKOUTStruct: 频率结构指针
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetCLKOUT(_PCF8563_CLKOUT_Typedef* PCF_CLKOUTStruct)
{
    unsigned char tmp = 0;

    tmp = PCF8563_Read_Byte(PCF8563_Address_CLKOUT);  //读取寄存器值
    tmp &= 0x7c;  //清除之前设置
    if (PCF_CLKOUTStruct->CLKOUT_NewState == PCF_CLKOUT_Open)
    {
        tmp |= PCF_CLKOUT_Open;
    }
    else
    {
        tmp &= PCF_CLKOUT_Close;
    }
    tmp |= PCF_CLKOUTStruct->CLKOUT_Frequency;

    PCF8563_Write_Byte(PCF8563_Address_CLKOUT, tmp);
}

/**
  *****************************************************************************
  * @Name   : PCF8563设置定时器
  *
  * @Brief  : none
  *
  * @Input  :*PCF_TimerStruct: 定时器结构指针
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetTimer(_PCF8563_Timer_Typedef* PCF_TimerStruct)
{
    unsigned char Timer_Ctrl = 0;
    unsigned char Timer_Value = 0;

    Timer_Ctrl = PCF8563_Read_Byte(PCF8563_Address_Timer);  //获的控制寄存器值
    Timer_Value = PCF8563_Read_Byte(PCF8563_Address_Timer_VAL);  //获取倒计时数值
    //
    //先停止定时器
    //
    Timer_Ctrl &= PCF_Timer_Close;
    PCF8563_Write_Byte(PCF8563_Address_Timer, Timer_Ctrl);

    Timer_Ctrl &= 0x7c;  //清除定时器之前设置

    if (PCF_TimerStruct->RTC_Timer_NewState == PCF_Timer_Open)  //开启
    {
        Timer_Ctrl |= PCF_Timer_Open;
        Timer_Ctrl |= PCF_TimerStruct->RTC_Timer_Frequency;  //填上新的工作频率
        if (PCF_TimerStruct->RTC_Timer_Value)  //需要填上新的计数值
        {
            Timer_Value = PCF_TimerStruct->RTC_Timer_Value;  //填上新的计数值
        }
    }
    else
    {
        Timer_Ctrl &= PCF_Timer_Close;
    }
    PCF8563_Write_Byte(PCF8563_Address_Timer_VAL, Timer_Value);  //写入倒计时数值

    if (PCF_TimerStruct->RTC_Timer_Interrupt == PCF_Time_INT_Open)  //开启了中断输出
    {
        Timer_Value = PCF8563_Read_Byte(PCF8563_Address_Control_Status_2);  //获取控制/状态寄存器2数值
        Timer_Value &= PCF_Time_INT_Close;  //清除定时器中断使能
        Timer_Value &= ~(1<<2);  //清除定时器中断标志
        Timer_Value &= ~(1<<4);  //当 TF 有效时 INT 有效 (取决于 TIE 的状态)
        Timer_Value |= PCF_Time_INT_Open;  //开启定时器中断输出
        PCF8563_Write_Byte(PCF8563_Address_Control_Status_2, Timer_Value);
    }
    else
    {
        Timer_Value = PCF8563_Read_Byte(PCF8563_Address_Control_Status_2);  //获取控制/状态寄存器2数值
        Timer_Value &= PCF_Time_INT_Close;  //清除定时器中断使能
        Timer_Value |= PCF_Time_INT_Open;  //开启定时器中断输出
        PCF8563_Write_Byte(PCF8563_Address_Control_Status_2, Timer_Value);
    }

    PCF8563_Write_Byte(PCF8563_Address_Timer, Timer_Ctrl);  //设置定时器控制寄存器
}

/**
  *****************************************************************************
  * @Name   : 设置时间，主要用于后台调用，或者初始化时间用
  *
  * @Brief  : 秒默认就设置成0x00了，形参里面不体现，星期值范围：0 ~ 6
  *
  * @Input  : PCF_Format:  数据格式
  *                        = PCF_Format_BIN
  *                        = PCF_Format_BCD
  *           PCF_Century: 世纪位设定
  *                        = PCF_Century_19xx
  *                        = PCF_Century_20xx
  *           Year:        年
  *           Month:       月
  *           Date:        日
  *           Week:        星期
  *           Hour:        时
  *           Minute:      分
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_Set_Times(unsigned char PCF_Format,\
                       unsigned char PCF_Century,\
                       unsigned char Year, unsigned char Month, unsigned char Date, unsigned char Week,\
                       unsigned char Hour, unsigned char Minute)
{
    _PCF8563_Time_Typedef Time_InitStructure;
    _PCF8563_Date_Typedef Date_InitStructure;

    if (PCF_Format == PCF_Format_BIN)
    {
        //
        //判断数据是否符合范围
        //
        if (Year > 99)   Year  = 0;  //恢复00年
        if (Month > 12)  Month = 1;  //恢复1月
        if (Date > 31)   Date  = 1;  //恢复1日
        if (Week > 6)    Week  = 1;  //恢复星期一

        if (Hour > 23)    Hour   = 0;  //恢复0小时
        if (Minute > 59)  Minute = 0;  //恢复0分钟

        //
        //转换一下
        //
        Date_InitStructure.RTC_Years    = RTC_BinToBcd2(Year);
        Date_InitStructure.RTC_Months   = RTC_BinToBcd2(Month);
        Date_InitStructure.RTC_Days     = RTC_BinToBcd2(Date);
        Date_InitStructure.RTC_WeekDays = RTC_BinToBcd2(Week);

        Time_InitStructure.RTC_Hours    = RTC_BinToBcd2(Hour);
        Time_InitStructure.RTC_Minutes  = RTC_BinToBcd2(Minute);
    }
    Time_InitStructure.RTC_Seconds = 0x00;  //恢复0秒
    Time_InitStructure.RTC_Seconds &= PCF_Accuracy_ClockYes;  //保证准确的时间
    //
    //判断世纪位
    //
    if (PCF_Century == PCF_Century_19xx)
    {
        Date_InitStructure.RTC_Months |= PCF_Century_SetBitC;
    }
    else
    {
        Date_InitStructure.RTC_Months &= ~PCF_Century_SetBitC;
    }
    //
    //写入信息到寄存器
    //
    buffer[0] = Time_InitStructure.RTC_Seconds;
    buffer[1] = Time_InitStructure.RTC_Minutes;
    buffer[2] = Time_InitStructure.RTC_Hours;
    PCF8563_Write_nByte(PCF8563_Address_Seconds, 3, buffer);  //写入时间信息
    //mydelay(5000);
    buffer[0] = Date_InitStructure.RTC_Days;
    buffer[1] = Date_InitStructure.RTC_WeekDays;
    buffer[2] = Date_InitStructure.RTC_Months;
    buffer[3] = Date_InitStructure.RTC_Years;
    PCF8563_Write_nByte(PCF8563_Address_Days,    4, buffer);  //写入日期信息
    //mydelay(5000);
}

/**
   ============================================================================
                     #### 所有寄存器全部操作功能函数 ####
   ============================================================================
**/

/**
  *****************************************************************************
  * @Name   : 判断时间信息是否符合范围，超出将恢复初值
  *
  * @Brief  : 星期值范围：0 ~ 6
  *
  * @Input  : PCF_DataStruct: 寄存器结构指针
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
static void IS_PCF8563_Data(_PCF8563_Register_Typedef* PCF_DataStruct)
{
    if (PCF_DataStruct->Years > 99)           PCF_DataStruct->Years          = 0;  //恢复00年
    if (PCF_DataStruct->Months_Century > 12)  PCF_DataStruct->Months_Century = 1;  //恢复1月
    if (PCF_DataStruct->Days > 31)            PCF_DataStruct->Days           = 1;  //恢复1日
    if (PCF_DataStruct->WeekDays > 6)         PCF_DataStruct->WeekDays       = 1;  //恢复星期一

    if (PCF_DataStruct->Hours > 23)           PCF_DataStruct->Hours          = 0;  //恢复0小时
    if (PCF_DataStruct->Minutes > 59)         PCF_DataStruct->Minutes        = 0;  //恢复0分钟
    if (PCF_DataStruct->Seconds > 59)         PCF_DataStruct->Seconds        = 0;  //恢复0秒
}

/**
  *****************************************************************************
  * @Name   : PCF8563写入寄存器
  *
  * @Brief  : 星期数值范围是: 0 ~ 6，十进制格式
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *           PCF_Century:    世纪位设定
  *                           = PCF_Century_19xx
  *                           = PCF_Century_20xx
  *           PCF_DataStruct: 寄存器结构指针
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetRegister(unsigned char PCF_Format, unsigned char PCF_Century, _PCF8563_Register_Typedef* PCF_DataStruct)
{
    if (PCF_Format == PCF_Format_BIN)  //十进制格式，需要转换一下
    {
        //
        //判断数值是否在范围之内
        //
        IS_PCF8563_Data(PCF_DataStruct);
        //
        //需要转换一下
        //
        PCF_DataStruct->Years          = RTC_BinToBcd2(PCF_DataStruct->Years);
        PCF_DataStruct->Months_Century = RTC_BinToBcd2(PCF_DataStruct->Months_Century);
        PCF_DataStruct->Days           = RTC_BinToBcd2(PCF_DataStruct->Days);
        PCF_DataStruct->WeekDays       = RTC_BinToBcd2(PCF_DataStruct->WeekDays);

        PCF_DataStruct->Hours          = RTC_BinToBcd2(PCF_DataStruct->Hours);
        PCF_DataStruct->Minutes        = RTC_BinToBcd2(PCF_DataStruct->Minutes);
        PCF_DataStruct->Seconds        = RTC_BinToBcd2(PCF_DataStruct->Seconds);

        PCF_DataStruct->Day_Alarm      = RTC_BinToBcd2(PCF_DataStruct->Day_Alarm);
        PCF_DataStruct->WeekDays_Alarm = RTC_BinToBcd2(PCF_DataStruct->WeekDays_Alarm);

        PCF_DataStruct->Hour_Alarm     = RTC_BinToBcd2(PCF_DataStruct->Hour_Alarm);
        PCF_DataStruct->Minute_Alarm   = RTC_BinToBcd2(PCF_DataStruct->Minute_Alarm);
    }
    //
    //判断世纪位
    //
    if (PCF_Century == PCF_Century_19xx)
    {
        PCF_DataStruct->Months_Century |= PCF_Century_SetBitC;
    }
    else
    {
        PCF_DataStruct->Months_Century &= ~PCF_Century_SetBitC;
    }
    //
    //关闭所有闹铃，中断输出
    //
    PCF_DataStruct->Timer_Control    &= ~(1<<7);
    PCF_DataStruct->CLKOUT_Frequency &= ~(1<<7);
    PCF_DataStruct->WeekDays_Alarm   &= ~(1<<7);
    PCF_DataStruct->Day_Alarm        &= ~(1<<7);
    PCF_DataStruct->Hour_Alarm       &= ~(1<<7);
    PCF_DataStruct->Minute_Alarm     &= ~(1<<7);
    PCF_DataStruct->Control_Status_2 &= ~(3<<0);
    //
    //写入数据到寄存器
    //
    PCF8563_Write_nByte(PCF8563_Address_Control_Status_1, 16, (unsigned char*)PCF_DataStruct);
}

/**
  *****************************************************************************
  * @Name   : PCF8563读取寄存器
  *
  * @Brief  : 星期数值范围是: 0 ~ 6，十进制格式
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *
  * @Output : *PCF_Century:   世纪位，0：21世纪；1:20世纪
  *           PCF_DataStruct: 寄存器结构指针
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_GetRegister(unsigned char PCF_Format, unsigned char *PCF_Century, _PCF8563_Register_Typedef* PCF_DataStruct)
{
    //
    //读取全部寄存器数值
    //
    PCF8563_Read_nByte(PCF8563_Address_Control_Status_1, 16, (unsigned char*)PCF_DataStruct);
    //
    //判断世纪位数值
    //
    if (PCF_DataStruct->Months_Century & PCF_Century_SetBitC)
    {
        *PCF_Century = 1;
    }
    else
    {
        *PCF_Century = 0;
    }
    //
    //屏蔽无效位
    //
    PCF_DataStruct->Years          &= PCF8563_Shield_Years;
    PCF_DataStruct->Months_Century &= PCF8563_Shield_Months_Century;
    PCF_DataStruct->Days           &= PCF8563_Shield_Days;
    PCF_DataStruct->WeekDays       &= PCF8563_Shield_WeekDays;

    PCF_DataStruct->Hours          &= PCF8563_Shield_Hours;
    PCF_DataStruct->Minutes        &= PCF8563_Shield_Minutes;
    PCF_DataStruct->Seconds        &= PCF8563_Shield_Seconds;

    PCF_DataStruct->Minute_Alarm   &= PCF8563_Shield_Minute_Alarm;
    PCF_DataStruct->Hour_Alarm     &= PCF8563_Shield_Hour_Alarm;
    PCF_DataStruct->Day_Alarm      &= PCF8563_Shield_Day_Alarm;
    PCF_DataStruct->WeekDays_Alarm &= PCF8563_Shield_WeekDays_Alarm;

    //
    //判断需要的数据格式
    //
    if (PCF_Format == PCF_Format_BIN)
    {
        PCF_DataStruct->Years           = RTC_Bcd2ToBin(PCF_DataStruct->Years);
        PCF_DataStruct->Months_Century  = RTC_Bcd2ToBin(PCF_DataStruct->Months_Century);
        PCF_DataStruct->Days            = RTC_Bcd2ToBin(PCF_DataStruct->Days);
        PCF_DataStruct->WeekDays        = RTC_Bcd2ToBin(PCF_DataStruct->WeekDays);

        PCF_DataStruct->Hours           = RTC_Bcd2ToBin(PCF_DataStruct->Hours);
        PCF_DataStruct->Minutes         = RTC_Bcd2ToBin(PCF_DataStruct->Minutes);
        PCF_DataStruct->Seconds         = RTC_Bcd2ToBin(PCF_DataStruct->Seconds);

        PCF_DataStruct->Day_Alarm       = RTC_Bcd2ToBin(PCF_DataStruct->Day_Alarm);
        PCF_DataStruct->WeekDays_Alarm  = RTC_Bcd2ToBin(PCF_DataStruct->WeekDays_Alarm);

        PCF_DataStruct->Hour_Alarm      = RTC_Bcd2ToBin(PCF_DataStruct->Hour_Alarm);
        PCF_DataStruct->Minute_Alarm    = RTC_Bcd2ToBin(PCF_DataStruct->Minute_Alarm);
    }
}

/**
   ============================================================================
                      #### 时间信息操作功能函数 ####
   ============================================================================
**/

/**
  *****************************************************************************
  * @Name   : PCF8563写入时间信息
  *
  * @Brief  : none
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *           PCF_DataStruct: 时间结构指针
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetTime(unsigned char PCF_Format, _PCF8563_Time_Typedef* PCF_DataStruct)
{
    if (PCF_Format == PCF_Format_BIN)  //十进制格式，需要转换一下
    {
        //
        //判断数值是否在范围之内
        //
        if (PCF_DataStruct->RTC_Hours > 23)    PCF_DataStruct->RTC_Hours   = 0;  //恢复0小时
        if (PCF_DataStruct->RTC_Minutes > 59)  PCF_DataStruct->RTC_Minutes = 0;  //恢复0分钟
        if (PCF_DataStruct->RTC_Seconds > 59)  PCF_DataStruct->RTC_Seconds = 0;  //恢复0秒
        //
        //需要转换一下
        //
        PCF_DataStruct->RTC_Hours   = RTC_BinToBcd2(PCF_DataStruct->RTC_Hours);
        PCF_DataStruct->RTC_Minutes = RTC_BinToBcd2(PCF_DataStruct->RTC_Minutes);
        PCF_DataStruct->RTC_Seconds = RTC_BinToBcd2(PCF_DataStruct->RTC_Seconds);
    }
    //
    //拷贝数据
    //
    buffer[0] = PCF_DataStruct->RTC_Seconds;
    buffer[1] = PCF_DataStruct->RTC_Minutes;
    buffer[2] = PCF_DataStruct->RTC_Hours;
    //
    //写入数据到寄存器
    //
    PCF8563_Write_nByte(PCF8563_Address_Seconds, 3, buffer);
}

/**
  *****************************************************************************
  * @Name   : PCF8563读取时间信息
  *
  * @Brief  : none
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *
  * @Output : PCF_DataStruct: 时间结构指针
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_GetTime(unsigned char PCF_Format, _PCF8563_Time_Typedef* PCF_DataStruct)
{
    //
    //读取寄存器数值
    //
    PCF8563_Read_nByte(PCF8563_Address_Seconds, 3, buffer);
    //
    //屏蔽无效位
    //
    buffer[0] &= PCF8563_Shield_Seconds;
    buffer[1] &= PCF8563_Shield_Minutes;
    buffer[2] &= PCF8563_Shield_Hours;

    //
    //判断需要的数据格式
    //
    if (PCF_Format == PCF_Format_BIN)
    {
        PCF_DataStruct->RTC_Hours   = RTC_Bcd2ToBin(buffer[2]);
        PCF_DataStruct->RTC_Minutes = RTC_Bcd2ToBin(buffer[1]);
        PCF_DataStruct->RTC_Seconds = RTC_Bcd2ToBin(buffer[0]);
    }
    else if (PCF_Format == PCF_Format_BCD)
    {
        //
        //拷贝数据
        //
        PCF_DataStruct->RTC_Hours   = buffer[2];
        PCF_DataStruct->RTC_Minutes = buffer[1];
        PCF_DataStruct->RTC_Seconds = buffer[0];
    }
}

/**
   ============================================================================
                         #### 日期信息操作功能函数 ####
   ============================================================================
**/

/**
  *****************************************************************************
  * @Name   : PCF8563写入日期信息
  *
  * @Brief  : 星期数值范围是: 0 ~ 6，十进制格式
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *           PCF_Century:    世纪位设定
  *                           = PCF_Century_19xx
  *                           = PCF_Century_20xx
  *           PCF_DataStruct: 日期结构指针
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetDate(unsigned char PCF_Format, unsigned char PCF_Century, _PCF8563_Date_Typedef* PCF_DataStruct)
{
    if (PCF_Format == PCF_Format_BIN)  //十进制格式，需要转换一下
    {
        //
        //判断数值是否在范围之内
        //
        if (PCF_DataStruct->RTC_Years > 99)    PCF_DataStruct->RTC_Years    = 0;  //恢复00年
        if (PCF_DataStruct->RTC_Months > 12)   PCF_DataStruct->RTC_Months   = 1;  //恢复1月
        if (PCF_DataStruct->RTC_Days > 31)     PCF_DataStruct->RTC_Days     = 1;  //恢复1日
        if (PCF_DataStruct->RTC_WeekDays > 6)  PCF_DataStruct->RTC_WeekDays = 1;  //恢复星期一
        //
        //需要转换一下
        //
        PCF_DataStruct->RTC_Years    = RTC_BinToBcd2(PCF_DataStruct->RTC_Years);
        PCF_DataStruct->RTC_Months   = RTC_BinToBcd2(PCF_DataStruct->RTC_Months);
        PCF_DataStruct->RTC_Days     = RTC_BinToBcd2(PCF_DataStruct->RTC_Days);
        PCF_DataStruct->RTC_WeekDays = RTC_BinToBcd2(PCF_DataStruct->RTC_WeekDays);
    }
    //
    //判断世纪位
    //
    if (PCF_Century == PCF_Century_19xx)
    {
        PCF_DataStruct->RTC_Months |= PCF_Century_SetBitC;
    }
    else
    {
        PCF_DataStruct->RTC_Months &= ~PCF_Century_SetBitC;
    }
    //
    //数据拷贝
    //
    buffer[0] = PCF_DataStruct->RTC_Days;
    buffer[1] = PCF_DataStruct->RTC_WeekDays;
    buffer[2] = PCF_DataStruct->RTC_Months;
    buffer[3] = PCF_DataStruct->RTC_Years;
    //
    //写入数据到寄存器
    //
    PCF8563_Write_nByte(PCF8563_Address_Days, 4, buffer);
}

/**
  *****************************************************************************
  * @Name   : PCF8563读取日期信息
  *
  * @Brief  : 星期数值范围是: 0 ~ 6，十进制格式
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *
  * @Output : *PCF_Century:   世纪位，0：21世纪；1:20世纪
  *           PCF_DataStruct: 日期结构指针
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_GetDate(unsigned char PCF_Format, unsigned char *PCF_Century, _PCF8563_Date_Typedef* PCF_DataStruct)
{
    //
    //读取全部寄存器数值
    //
    PCF8563_Read_nByte(PCF8563_Address_Days, 4, buffer);
    //
    //判断世纪位数值
    //
    if (buffer[2] & PCF_Century_SetBitC)
    {
        *PCF_Century = 1;
    }
    else
    {
        *PCF_Century = 0;
    }
    //
    //屏蔽无效位
    //
    buffer[0] &= PCF8563_Shield_Days;
    buffer[1] &= PCF8563_Shield_WeekDays;
    buffer[2] &= PCF8563_Shield_Months_Century;
    buffer[3] &= PCF8563_Shield_Years;

    //
    //判断需要的数据格式
    //
    if (PCF_Format == PCF_Format_BIN)
    {
        PCF_DataStruct->RTC_Years    = RTC_Bcd2ToBin(buffer[3]);
        PCF_DataStruct->RTC_Months   = RTC_Bcd2ToBin(buffer[2]);
        PCF_DataStruct->RTC_Days     = RTC_Bcd2ToBin(buffer[0]);
        PCF_DataStruct->RTC_WeekDays = RTC_Bcd2ToBin(buffer[1]);
    }
    else if (PCF_Format == PCF_Format_BCD)
    {
        //
        //拷贝数据
        //
        PCF_DataStruct->RTC_Years    = buffer[3];
        PCF_DataStruct->RTC_Months   = buffer[2];
        PCF_DataStruct->RTC_Days     = buffer[0];
        PCF_DataStruct->RTC_WeekDays = buffer[1];
    }
}

/**
   ============================================================================
                         #### 闹铃信息操作功能函数 ####
   ============================================================================
**/

/**
  *****************************************************************************
  * @Name   : PCF8563写入闹铃信息
  *
  * @Brief  : 星期数值范围是: 0 ~ 6，十进制格式
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *           PCF_DataStruct: 闹铃结构指针
  *
  * @Output : none
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_SetAlarm(unsigned char PCF_Format, _PCF8563_Alarm_Typedef* PCF_DataStruct)
{
    unsigned char Alarm_State = 0;
    unsigned char Alarm_Interrupt = 0;  //控制/状态寄存器闹铃中断缓存

    if (PCF_Format == PCF_Format_BIN)  //十进制格式，需要转换一下
    {
        //
        //判断数值是否在范围之内
        //
        if (PCF_DataStruct->RTC_AlarmMinutes > 59)  PCF_DataStruct->RTC_AlarmMinutes  = 0;  //恢复0分钟
        if (PCF_DataStruct->RTC_AlarmHours > 23)    PCF_DataStruct->RTC_AlarmHours    = 0;  //恢复0小时
        if (PCF_DataStruct->RTC_AlarmDays > 31)     PCF_DataStruct->RTC_AlarmDays     = 1;  //恢复1日
        if (PCF_DataStruct->RTC_AlarmWeekDays > 6)  PCF_DataStruct->RTC_AlarmWeekDays = 1;  //恢复星期一
        //
        //需要转换一下
        //
        PCF_DataStruct->RTC_AlarmMinutes  = RTC_BinToBcd2(PCF_DataStruct->RTC_AlarmMinutes);
        PCF_DataStruct->RTC_AlarmHours    = RTC_BinToBcd2(PCF_DataStruct->RTC_AlarmHours);
        PCF_DataStruct->RTC_AlarmDays     = RTC_BinToBcd2(PCF_DataStruct->RTC_AlarmDays);
        PCF_DataStruct->RTC_AlarmWeekDays = RTC_BinToBcd2(PCF_DataStruct->RTC_AlarmWeekDays);
    }
    //
    //判断是否开启闹铃选择
    //
    if (PCF_DataStruct->RTC_AlarmNewState == RTC_AlarmNewState_Open)  //只打开闹铃
    {
        Alarm_State = 1;
    }
    else if (PCF_DataStruct->RTC_AlarmNewState == RTC_AlarmNewState_Open_INT_Enable)  //打开闹铃并打开中断输出
    {
        Alarm_State = 2;
    }
    else if (PCF_DataStruct->RTC_AlarmNewState == RTC_AlarmNewState_Close)  //关闭闹铃，并且关闭中断输出
    {
        Alarm_State = 3;
    }
    //
    //读取控制/状态寄存器2值
    //
    Alarm_Interrupt = PCF8563_Read_Byte(PCF8563_Address_Control_Status_2);
    Alarm_Interrupt &= PCF_Alarm_INT_Close;  //先关闭中断输出
    Alarm_Interrupt &= PCF_Control_ClearAF;;  //清除标志
    PCF8563_Write_Byte(PCF8563_Address_Control_Status_2, Alarm_Interrupt);

    //
    //根据开启类型进行相应操作
    //
    if (Alarm_State == 1 || Alarm_State == 2)  //打开闹铃
    {
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_Days)      PCF_DataStruct->RTC_AlarmDays     &= PCF_Alarm_DaysOpen;  //日期闹铃
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_Hours)     PCF_DataStruct->RTC_AlarmHours    &= PCF_Alarm_HoursOpen;  //小时闹铃
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_Minutes)   PCF_DataStruct->RTC_AlarmMinutes  &= PCF_Alarm_MinutesOpen;  //分钟闹铃
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_WeekDays)  PCF_DataStruct->RTC_AlarmWeekDays &= PCF_Alarm_WeekDaysOpen;  //分钟闹铃
    }
    if (Alarm_State == 3)  //关闭
    {
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_Days)      PCF_DataStruct->RTC_AlarmDays     |= PCF_Alarm_DaysClose;  //日期闹铃
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_Hours)     PCF_DataStruct->RTC_AlarmHours    |= PCF_Alarm_HoursClose;  //小时闹铃
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_Minutes)   PCF_DataStruct->RTC_AlarmMinutes  |= PCF_Alarm_MinutesClose;  //分钟闹铃
        if (PCF_DataStruct->RTC_AlarmType & RTC_AlarmType_WeekDays)  PCF_DataStruct->RTC_AlarmWeekDays |= PCF_Alarm_WeekDaysClose;  //分钟闹铃
    }
    //
    //判断是否开启中断输出
    //
    if (Alarm_State == 2)
    {
        Alarm_Interrupt |= PCF_Alarm_INT_Open;
        Alarm_Interrupt &= PCF_Control_ClearAF;;  //清除标志
    }
    //
    //拷贝数据
    //
    buffer[0] = PCF_DataStruct->RTC_AlarmMinutes;
    buffer[1] = PCF_DataStruct->RTC_AlarmHours;
    buffer[2] = PCF_DataStruct->RTC_AlarmDays;
    buffer[3] = PCF_DataStruct->RTC_AlarmWeekDays;
    //
    //写入数据到寄存器
    //
    PCF8563_Write_nByte(PCF8563_Alarm_Minutes, 4, buffer);
    //
    //写入控制/状态寄存器2数值
    //
    PCF8563_Write_Byte(PCF8563_Address_Control_Status_2, Alarm_Interrupt);
}

/**
  *****************************************************************************
  * @Name   : PCF8563读取闹铃信息
  *
  * @Brief  : 星期数值范围是: 0 ~ 6，十进制格式；只是返回了闹铃寄存器数值，开关位、中断输出什么的不返回
  *
  * @Input  : PCF_Format:     数据格式
  *                           = PCF_Format_BIN
  *                           = PCF_Format_BCD
  *
  * @Output : PCF_DataStruct: 闹铃结构指针
  *
  * @Return : none
  *****************************************************************************
**/
void PCF8563_GetAlarm(unsigned char PCF_Format, _PCF8563_Alarm_Typedef* PCF_DataStruct)
{
    //
    //读取全部寄存器数值
    //
    PCF8563_Read_nByte(PCF8563_Alarm_Minutes, 4, buffer);
    //
    //屏蔽无效位，分钟报警值全部返回
    //
    buffer[0] &= PCF8563_Shield_Minute_Alarm;  //分钟报警值
    buffer[1] &= PCF8563_Shield_Hour_Alarm;  //小时报警值
    buffer[2] &= PCF8563_Shield_Day_Alarm;  //日期报警值
    buffer[3] &= PCF8563_Shield_WeekDays_Alarm;  //星期报警值

    //
    //判断需要的数据格式
    //
    if (PCF_Format == PCF_Format_BIN)
    {
        PCF_DataStruct->RTC_AlarmDays     = RTC_Bcd2ToBin(buffer[2]);
        PCF_DataStruct->RTC_AlarmHours    = RTC_Bcd2ToBin(buffer[1]);
        PCF_DataStruct->RTC_AlarmMinutes  = RTC_Bcd2ToBin(buffer[0]);
        PCF_DataStruct->RTC_AlarmWeekDays = RTC_Bcd2ToBin(buffer[3]);
    }
    else if (PCF_Format == PCF_Format_BCD)
    {
        //
        //拷贝数据
        //
        PCF_DataStruct->RTC_AlarmDays     = buffer[2];
        PCF_DataStruct->RTC_AlarmHours    = buffer[1];
        PCF_DataStruct->RTC_AlarmMinutes  = buffer[0];
        PCF_DataStruct->RTC_AlarmWeekDays = buffer[3];
    }
}


#define    RTC_BASE_YEAR                    2001  //RTC的基础年份为2001年

static uint32_t        DayOfCurrentMonthNormal[]    =    {0,0,31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
static uint32_t        DayOfCurrentMonthLeap[]      =    {0,0,31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335};
//static uint8_t        DayOfOneMonthValMAX[]        =    {0,31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};


// return Day of Week, 1 == Monday, 7 == Sunday
/**********************************************************************************************************
*函 数 名: PCF8563_GetWeek
*功能说明: 根据年月日计算该日期为星期几
*形    参: 年、月、日
*返 回 值: 返回星期几的代码，周一为1，周日为7
**********************************************************************************************************/
int PCF8563_GetWeek(int y, int m, int d) {
    static int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};

    y -= m < 3;
    return ((y + y/4 - y/100 + y/400 + t[m-1] + d - 1) % 7) + 1;
}

//十进制转换到BCD码
/**********************************************************************************************************
*函 数 名: Dec2Bcd
*功能说明: 十进制数据转换为BCD码的函数，用于RTC时钟芯片的数据转换
*形    参: Dec为十进制数据
*返 回 值: BCD码
**********************************************************************************************************/
uint8_t Dec2Bcd(uint8_t Dec)
{
    return (((Dec / 10) << 4) | (Dec % 10));
}
//BCD码转换到十进制
/**********************************************************************************************************
*函 数 名: Bcd2Dec
*功能说明: BCD码转换为十进制数据的函数，用于RTC时钟芯片的数据转换
*形    参: Bcd码
*返 回 值: 十进制数据
**********************************************************************************************************/
uint8_t Bcd2Dec(uint8_t Bcd)
{
    return (((Bcd & 0xf0)>>4)*10 + (Bcd & 0x0f));
}

//判断RTC结构的数据是否合法
/**********************************************************************************************************
*函 数 名: PCF8563_IsDateTime
*功能说明: 判断RTC读取到的时钟是否合法的函数，比如年费，月份，日期等超出正常值。
*形    参: RTC数据结构类型的数据
*返 回 值: 如果异常返回0，如果正常返回1
**********************************************************************************************************/
uint8_t PCF8563_IsDateTime(uint8_t *_tRtc)
{
    /* 检查年份 */
    if(Bcd2Dec(_tRtc[5])>99)  //年份不能大于99
    {
        return 0;
    }

    /* 检查月份 */
    if((Bcd2Dec(_tRtc[4]) < 1) || (Bcd2Dec(_tRtc[4]) > 12))
    {
        return 0;
    }

    /* 检查day */
    if((Bcd2Dec(_tRtc[3]) < 1) || (Bcd2Dec(_tRtc[3]) > 31))
    {
        return 0;
    }

    /* 检查时分秒 */
    if ((Bcd2Dec(_tRtc[2]) > 23) || (Bcd2Dec(_tRtc[1]) > 59) || (Bcd2Dec(_tRtc[0]) > 59) )
    {
        return 0;
    }

    return 1;
}
/* 基于2001/1/1/00:00:00的日期计算秒时 */
//直接用BCD的数据结构计算秒数
/**********************************************************************************************************
*函 数 名: PCF8563_GetSecondFromDateTime
*功能说明: 从一个RTC结构体的数据计算出一个相对于某一时间点(目前为2001年1月1日0时0分0秒)的秒数
*形    参: RTC数据结构类型的数据
*返 回 值: 相对于某一时间点的秒数
**********************************************************************************************************/
uint32_t PCF8563_GetSecondFromDateTime(uint8_t *_tRtc)
{
    uint32_t year,four_year,yushu,sec,*ptr;
    uint8_t month,day,hour,minute,second;
    year   = Bcd2Dec(_tRtc[5]);
    month  = Bcd2Dec(_tRtc[4]);
    day    = Bcd2Dec(_tRtc[3]);
    hour   = Bcd2Dec(_tRtc[2]);
    minute = Bcd2Dec(_tRtc[1]);
    second = Bcd2Dec(_tRtc[0]);

    year = year -(RTC_BASE_YEAR-2000);  //这里的年只取到了十位，也就是说已经减去了2000，基础年份也需要减去2000,针对2018年这里是17
    four_year = year / 4;       //计算从基础年份到现在有多少个完整的四年
    sec = four_year * (365*4+1);//获取四年总计的天数
    yushu = year% 4;
    sec += yushu * 365;         //这里的天数已经累积到了2017年12月31日
    ptr = DayOfCurrentMonthNormal;
    if((year+1)%4==0)//如果今年是闰年
    {
        if(month>2)  //如果已经过了2月
        {
            ptr = DayOfCurrentMonthLeap;
        }

    }
    sec += ptr[month];
    sec += day - 1;
    sec *= 24;
    sec += hour;
    sec *= 60;
    sec += minute;
    sec *= 60;
    sec += second;
    return sec;
}



/**********************************************************************************************************
*函 数 名: PCF8563_SetRTCVal
*功能说明: 设置RTC时钟的时间
*形    参: 年月日时分秒
*返 回 值: 无
**********************************************************************************************************/
int PCF8563_SetRTCVal(uint8_t year,uint8_t month,uint8_t day,uint8_t hour,uint8_t minute,uint8_t second)
{
    _PCF8563_Date_Typedef  pcfData;
    _PCF8563_Time_Typedef  pcfTime;
    pcfTime.RTC_Hours   = hour;
    pcfTime.RTC_Minutes = minute;
    pcfTime.RTC_Seconds = second;
    PCF8563_SetTime(PCF_Format_BIN,&pcfTime);

    pcfData.RTC_Years = year;
    pcfData.RTC_Months= month;
    pcfData.RTC_Days  = day;
    pcfData.RTC_WeekDays = PCF8563_GetWeek(2000+year,month,day);
    PCF8563_SetDate(PCF_Format_BIN,PCF_Century_20xx,&pcfData);

    return 0;
}
