/*
 * fram.c
 *
 *  Created on: 2020年7月17日
 *      Author: Jamie
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <rtthread.h>
#include "fram.h"
#include "pcf8563_iic.h"
#include "spi.h"
#include "bms.h"

unsigned short ReadSohFromFram(unsigned short usAddr)
{
    return ReadU16FromFram(usAddr);
}

int SaveSohToFram(unsigned short usAddr,unsigned short usSoh)
{
    return SaveU16ToFram(usAddr,usSoh);
}

int SaveU8ToFram(uint16_t usAddr,uint8_t data)
{
    uint8_t ucTmpBuf[2];

    ucTmpBuf[0] = data;

    /* 把R0值写入到FRAM中 */
    Fram_WriteData(usAddr,ucTmpBuf,1);
    return 1;
}
uint8_t ReadU8FromFram(uint16_t usAddr)
{
    uint8_t ucTmpBuf[2];
    uint8_t usTmp;

    ucTmpBuf[0] = 0;
    ucTmpBuf[1] = 0;

    Fram_ReadData(usAddr,ucTmpBuf,1);
    usTmp = ucTmpBuf[0];

    return usTmp;
}

// FRAM中存入R0(充电，放电)，读取R0(充电，放电)，根据传入的FRAM地址不同，保存不同的R0值
int SaveU16ToFram(unsigned short usAddr,unsigned short usR0)
{
    unsigned char ucTmpBuf[2];

    ucTmpBuf[0] = (unsigned char)((usR0)>>8);
    ucTmpBuf[1] = (unsigned char)(usR0);
    /* 把R0值写入到FRAM中 */
    Fram_WriteData(usAddr,ucTmpBuf,2);
    return 1;
}

unsigned short ReadU16FromFram(unsigned short usAddr)
{
    unsigned char ucTmpBuf[2];
    unsigned short usTmp;

    ucTmpBuf[0] = 0;
    ucTmpBuf[1] = 0;
    /* 读取FRAM中的R0值到内存缓冲区 */
    Fram_ReadData(usAddr,ucTmpBuf,2);
    usTmp = ucTmpBuf[0];
    usTmp = usTmp<<8;
    usTmp = usTmp+ucTmpBuf[1];

    return usTmp;
}
int SaveF32ToFram(uint16_t usAddr,float data)
{
    unsigned char ucTmpBuf[4];
    ucTmpBuf[0] = ((unsigned char *)&data)[0];
    ucTmpBuf[1] = ((unsigned char *)&data)[1];
    ucTmpBuf[2] = ((unsigned char *)&data)[2];
    ucTmpBuf[3] = ((unsigned char *)&data)[3];
    Fram_WriteData(usAddr,ucTmpBuf,4);
    return 1;
}
float ReadF32FromFram(uint16_t usAddr)
{
    unsigned char ucTmpBuf[4];
    float fTmpBuf;
    ucTmpBuf[0] = 0;
    ucTmpBuf[1] = 0;
    ucTmpBuf[2] = 0;
    ucTmpBuf[3] = 0;
    Fram_ReadData(usAddr,ucTmpBuf,4);  //读取EEPROM中的数据

    ((unsigned char *)&fTmpBuf)[0] = ucTmpBuf[0];//合并
    ((unsigned char *)&fTmpBuf)[1] = ucTmpBuf[1];
    ((unsigned char *)&fTmpBuf)[2] = ucTmpBuf[2];
    ((unsigned char *)&fTmpBuf)[3] = ucTmpBuf[3];
    return fTmpBuf;
}

int SaveU32ToFram(uint16_t usAddr,uint32_t data)
{
    unsigned char ucTmpBuf[4];
    ucTmpBuf[0] = ((unsigned char *)&data)[0];
    ucTmpBuf[1] = ((unsigned char *)&data)[1];
    ucTmpBuf[2] = ((unsigned char *)&data)[2];
    ucTmpBuf[3] = ((unsigned char *)&data)[3];
    Fram_WriteData(usAddr,ucTmpBuf,4);
    return 1;
}
uint32_t ReadU32FromFram(uint16_t usAddr)
{
    unsigned char ucTmpBuf[4];
    uint32_t fTmpBuf;
    ucTmpBuf[0] = 0;
    ucTmpBuf[1] = 0;
    ucTmpBuf[2] = 0;
    ucTmpBuf[3] = 0;
    Fram_ReadData(usAddr,ucTmpBuf,4);  //读取EEPROM中的数据

    ((unsigned char *)&fTmpBuf)[0] = ucTmpBuf[0];//合并
    ((unsigned char *)&fTmpBuf)[1] = ucTmpBuf[1];
    ((unsigned char *)&fTmpBuf)[2] = ucTmpBuf[2];
    ((unsigned char *)&fTmpBuf)[3] = ucTmpBuf[3];
    return fTmpBuf;
}

/* 把SOE转换为0~1000的整数，与时间一起写入FRAM */
int SaveSoeToFram(float fSoe,unsigned char * ucTime)
{
    unsigned char ucBuffer[2];
    unsigned short usTmp;
    float tmp;
    tmp = fSoe * 1000.0f;   // SOE转换为uint16_t，范围0~1000
    usTmp = (unsigned short)tmp;
    ucBuffer[0] = usTmp>>8;
    ucBuffer[1] = usTmp;
    Fram_WriteData(SOEADDR,ucBuffer,2);  //SOE存入FRAM
    Fram_WriteData(SOESAVETIMEADDDR,ucTime,6);  //同时把时间存入FRAM

    return 0;
}
/* 从FRAM中读取SOE，转换为0~1的浮点值返回，同时读取存储SOE时的时间信息 */
float ReadSoeFromFram(unsigned char * ucTime)
{
    unsigned char ucTmpBuf[2];
    unsigned short usTmp;
    float ret;
    ucTmpBuf[0] = 0;
    ucTmpBuf[1] = 0;
    /* 读取FRAM中的SOE值到内存缓冲区 */
    Fram_ReadData(SOEADDR,ucTmpBuf,2);
    usTmp = ucTmpBuf[0];
    usTmp = usTmp<<8;
    usTmp = usTmp+ucTmpBuf[1];

    /* 获取到SOE的值，单位为千分比，范围0~1000 */
    ret = usTmp;
    /* 把千分比值转换为浮点小数，范围0~1之间，相当于归一化。*/
    ret = ret / 1000.0;
    /* 读取FRAM中的SOE保存时间到内存缓冲区 */
    Fram_ReadData(SOESAVETIMEADDDR,ucTime,6);

    return ret;
}
void mydelay (int length)
{
    while (length >0)
        length--;
}

void InitSOCofROM(void)
{
    int iTemp=999;
    unsigned char tmp[6];
    tmp[0] = iTemp >> 8;
    tmp[1] = iTemp;
    Fram_WriteData(SOC_INEEPROMADDR,tmp,2);   /* EEPROM中写入SOC值 */
    tmp[0]=0x10;tmp[1]=0x10;tmp[2]=0x10;tmp[3]=0x10;tmp[4]=0x10;tmp[5]=0x10;
    Fram_WriteData(TIME_INEEPROMADDR,tmp,6);/* EEPROM中写入SOC值对应的时间，秒分时日月年 */
}
extern void clear_rom(void);

void InitTimeOfRTC(void)
{
    PCF8563_SetRTCVal(21,12,21,12,21,12);
}
#define ROMINITFLAGADDR      2
#define ROMINITFLAGVAL       0x42
unsigned char tmp;
int RomIsInit(void)
{   
    SaveU8ToFram(ROMINITFLAGADDR,ROMINITFLAGVAL);
    
    tmp = ReadU8FromFram(ROMINITFLAGADDR);
    if(tmp == ROMINITFLAGVAL)
    {
        return RT_EOK;
    }else{
        return RT_ERROR;
    }
}
int InitOfRom(void)
{
    InitSOCofROM();
    //InitTimeOfRTC();
    
    SaveU8ToFram(ROMINITFLAGADDR,ROMINITFLAGVAL); /* 初始化完成后把标记写入FRAM */
    return 0;
}
int FramToRam(void){
    unsigned char PCF_Century;
    _PCF8563_Time_Typedef PCF_Time;
    _PCF8563_Date_Typedef PCF_Date;
    uint32_t bytesRemaining;
    unsigned char ucBuffer[8];
    unsigned char sendbuf[80];
    unsigned short usTmp;
    int ret;
    int iEPretval = 0,iRTCRetVal = 0,iR0RetVal = 0;
    int iE2PRomTime = 0;
    int iRtcTime = 0;
    uint32_t u32TmpVal = 0;
    
    //clear_rom();
    
    ret = RomIsInit();
    
    if(ret != RT_EOK){    /* 判断FRAM是否初始化过，如果没有，进行初始化 */
        InitOfRom();
        rt_kprintf("ROM init\r\n");
    }
    
    while(iEPretval < 5 )  //最多5次读取时间值，直到读取成功或者次数大于5次
    {
        //在这里读取EEPROM中保存的SOC值，计入内存变量
        mydelay(500);
        Fram_ReadData(SOC_INEEPROMADDR,ucBuffer,2);  //读取EEPROM中的SOC值到内存缓冲区
        mydelay(500);
        g_ROMSoc = ucBuffer[0];
        g_ROMSoc = g_ROMSoc << 8;
        g_ROMSoc = g_ROMSoc + ucBuffer[1];
        mydelay(50);
        Fram_ReadData(TIME_INEEPROMADDR,ucBuffer,6);  //读取EEPROM中的SOC值对应的时间
        if(PCF8563_IsDateTime(ucBuffer))//如果获取到的EERPOM时间格式是合法的
        {
            iE2PRomTime = PCF8563_GetSecondFromDateTime(ucBuffer);   //获得Eeprom中时间的秒数
            break;  //如果读取成功，直接跳出循环
        }else
        {
            iEPretval++;
        }
    }
    if(iEPretval < 5)   //此时iEPretval的值就是读取失败的次数，如果0，则证明一次读取成功
    {
        sprintf((char *)sendbuf, "ROM_Time[20%02X-%02X-%02X %02X:%02X:%02X]\r\nROM_SOC [%d][%d]\r\n",
                ucBuffer[5],ucBuffer[4],ucBuffer[3],ucBuffer[2],ucBuffer[1],ucBuffer[0],g_ROMSoc,iEPretval);
    }else
    {
        sprintf((char *)sendbuf, "ROM_Time[error]\r\nROM_SOC [%d]\r\n",g_ROMSoc);//如果5次都没有读取成功，提示出错。
    }
    rt_kprintf((char *)sendbuf);

    while(iRTCRetVal < 5)  //最多5次读取RTC时间
    {
        //获取RTC的时间
        PCF8563_GetTime(PCF_Format_BCD, &PCF_Time);
        PCF8563_GetDate(PCF_Format_BCD, &PCF_Century, &PCF_Date);

        /*
        ucBuffer[0] = 0x02;  //秒地址
        LPI2C_DRV_MasterSendData(INST_RTC,(uint8_t *)&ucBuffer,1,true);   //写入要读取的寄存器地址
        memset(ucBuffer,0,5);
        LPI2C_DRV_MasterReceiveData(INST_RTC,(uint8_t *)&ucBuffer,7,false);
        //读取寄存器数据，最后的参数如果取true，会自动停止，一次只能传输5个字节，取false则不会自动停止，可以传输更多字节
        while((retCode = LPI2C_DRV_MasterGetTransferStatus(INST_RTC,NULL)) == STATUS_BUSY){};//这里等待接收完成，然后在读取数据，否则可能造成读取数据不完整。
        //mydelay(500);
        */
        ucRTC[0] = PCF_Time.RTC_Seconds;//ucBuffer[0]&0x7F;//秒
        ucRTC[1] = PCF_Time.RTC_Minutes;//ucBuffer[1]&0x7F;//分
        ucRTC[2] = PCF_Time.RTC_Hours;  //ucBuffer[2]&0x3F;//时
        ucRTC[3] = PCF_Date.RTC_Days;   //ucBuffer[3]&0x3F;//日
        ucRTC[4] = PCF_Date.RTC_Months; //ucBuffer[5]&0x1F;//月
        ucRTC[5] = PCF_Date.RTC_Years;  //ucBuffer[6]&0xFF;//年


        //这里判断两个时间的差值并赋值给g_ParkTimeMin
        if(PCF8563_IsDateTime(ucRTC))  //如果RTC时间格式都是合法的
        {
            iRtcTime = PCF8563_GetSecondFromDateTime(ucRTC);   //获取RTC时间的秒数
            break;  //如果读取到一次正确的时间，直接跳出
        }else
        {
            iRTCRetVal++;
        }
    }
    if(iRTCRetVal < 5)  //此时的iRTCRetVal值就是读取失败的次数，目前从测试来看通常第一次都读取失败，第二次成功。
    {
        sprintf((char *)sendbuf, "RTC_Time[20%02X-%02X-%02X %02X:%02X:%02X][%d]\r\n",ucRTC[5],ucRTC[4],ucRTC[3],ucRTC[2],ucRTC[1],ucRTC[0],iRTCRetVal);
    }else
    {
        sprintf((char *)sendbuf, "RTC_Time[error]\r\n");
    }
    rt_kprintf((char *)sendbuf);

    //读取FRAM中的R0值**************************
    while(iR0RetVal < 5)//最多连续读取5次
    {
        mydelay(500);
        //ReadData(R0_INEEPROMADDR,ucBuffer,2);  //读取EEPROM中的R0值到内存缓冲区
        Fram_ReadData(SAVEDATAP + 2,ucBuffer,2);  //读取EEPROM中的R0值到内存缓冲区

        Fram_ReadData(SAVEDATAP + 10,ucR0Time,4);
        Fram_ReadData(SAVEDATAP + 14,&ucR0Time[4],2);

        mydelay(500);
        usTmp = ucBuffer[0];
        usTmp = usTmp << 8;
        usTmp = usTmp + ucBuffer[1];
        mydelay(50);
        if((usTmp > 0)&&(usTmp < 10000))//判断R0值是否合法，如果合法跳出循环
        {
            break;
        }else{
            iR0RetVal++;
        }
    }
    if(iR0RetVal < 5)//获取到合法的R0值
    {
        fSOC_R0_VALUE = usTmp;
        fSOC_R0_VALUE = fSOC_R0_VALUE /1000.0f;//转换为浮点类型
    }else//如果没有获取到合法的R0值
    {
        fSOC_R0_VALUE = 0.1f;//使用程序内部定义的默认值
    }
    //**********************************
    //读取FRAM中的R0~R2值**************************
    mydelay(500);
    u16_R0_Chg_Val = ReadU16FromFram(R0_CHG_VAL_ADDR);
    mydelay(50);
    u16_R1_Chg_Val = ReadU16FromFram(R1_CHG_VAL_ADDR);
    mydelay(50);
    u16_R2_Chg_Val = ReadU16FromFram(R2_CHG_VAL_ADDR);
    mydelay(50);
    u16_R0_DChg_Val = ReadU16FromFram(R0_DCHG_VAL_ADDR);
    mydelay(50);
    u16_R1_DChg_Val = ReadU16FromFram(R1_DCHG_VAL_ADDR);
    mydelay(50);
    u16_R2_DChg_Val = ReadU16FromFram(R2_DCHG_VAL_ADDR);
    mydelay(50);

    if(u16_R0_Chg_Val == 0)  // 如果读取的值为0，说明之前没有测到过该系列参数并保存，所以使用默认值
    {
        u16_R0_Chg_Val = MINR0VALUE*1000;
        u16_R1_Chg_Val = MINR1VALUE*1000*1000;
        u16_R2_Chg_Val = MINR2VALUE*1000;
    }
    if(u16_R0_DChg_Val == 0)
    {
        u16_R0_DChg_Val = MINR0VALUE*1000;
        u16_R1_DChg_Val = MINR1VALUE*1000;
        u16_R2_DChg_Val = MINR2VALUE*1000;
    }

    // 当前使用的R0~R2值需要有一个默认的，这里使用放电值。
    fSOC_R0_VALUE = u16_R0_DChg_Val;
    fSOC_R0_VALUE = fSOC_R0_VALUE /1000.0f;//转换为浮点类型
    fSOC_R1_VALUE = u16_R1_DChg_Val;
    fSOC_R1_VALUE = fSOC_R1_VALUE /1000.0f;//转换为浮点类型
    fSOC_R2_VALUE = u16_R2_DChg_Val;
    fSOC_R2_VALUE = fSOC_R2_VALUE /1000.0f;//转换为浮点类型

    //**********************************

    //启动时从FRAM中读取R统计次数和累计值。

 

    //从FRAM中去读R0_new
    //启动时从FRAM中读取两个R0值

    iEPretval = 0;
    while(iEPretval < 5 ){
        usTmp = ReadU16FromFram(R0_NEW);  //

        if(usTmp>0){  // 判断S读取到的R0值的合法性，这里认为如果R0为0，则非法
            break;
        }else{
            iEPretval++;
        }
    }
    if(iEPretval<5){  //
        fR0New = usTmp; //更新R0
        fR0Eol = fR0New * fR0EolBit;
    }

    //启动时从FRAM中读取两个R0值
    iEPretval = 0;
    while(iEPretval < 5 ){
        usTmp = ReadU16FromFram(CHARGE_R0);  // 读取充电R0值
        if(usTmp>0){  // 判断S读取到的R0值的合法性，这里认为如果R0为0，则非法
            break;
        }else{
            iEPretval++;
        }
    }
    if(iEPretval<5){  //
        fChargeR0 = usTmp; //更新R0
    }

    iEPretval = 0;
    while(iEPretval < 5 ){
        usTmp = ReadU16FromFram(DISCHARGE_R0); // 读取放电R0值
        if(usTmp>0){  // 判断S读取到的R0值的合法性，这里认为如果R0为0，则非法
            break;
        }else{
            iEPretval++;
        }
    }
    if(iEPretval<5){  //
        fDisChR0 = usTmp; //更新R0
        fDisChR0 = fDisChR0 / 1000.0f; //更新R0
    }

    iEPretval = 0;
    while(iEPretval < 5 ){
        usTmp = ReadU16FromFram(R0_AVG_CHAR_ADDR); // 读取放电R0_CHAR_AVG值
        if(usTmp>0){  // 判断S读取到的R0值的合法性，这里认为如果R0为0，则非法
            break;
        }else{
            iEPretval++;
        }
    }
    if(iEPretval<5){  //
        g_fR0AvgVal = usTmp; //更新R0
        g_fR0AvgVal = g_fR0AvgVal / 1000.0f;
    }

    iEPretval = 0;
    while(iEPretval < 5 ){
         usTmp = ReadU16FromFram(R0_AVG_CNT_ADDR); // 读取放电u16R0_Avg_Cnt值
         if(usTmp>0){  // 判断S读取到的R0值的合法性，这里认为如果R0为0，则非法
             break;
         }else{
             iEPretval++;
         }
     }
     if(iEPretval<5){  //
         u16R0_Avg_Cnt = usTmp; //更新
     }


    //启动时从FRAM中读取SOH值
    iEPretval = 0;
    while(iEPretval < 5 ){
        usTmp = ReadSohFromFram(SOH_INEEPROMADDR);
        if(usTmp>700){  // 判断S读取到的SOH值的合法性，这里认为如果SOH小于50%，则非法
            break;
        }else{
            iEPretval++;
        }
    }
    if(iEPretval<5){  //
        g_Soh = usTmp; //更新soh
    }else
    {
        g_Soh = 0.999; //如果读取不到一个合法的SOH值，那么这里采用默认值
    }

    memset(ucBuffer,0,sizeof(ucBuffer));//清空时间缓冲区
    //读取SOE值
    g_SOEVal = ReadSoeFromFram((unsigned char*)ucBuffer);   //把值赋值给全局变量。

    sprintf((char *)sendbuf, "ROM_SOE [%.3f]\r\n",g_SOEVal);//
    rt_kprintf((char *)sendbuf);

#ifdef SETROMSOC
    g_ROMSoc = 100;//92;
#endif
    //默认情况下当前SOC使用上一次的记录值
    g_Soc = g_ROMSoc;  //  这里使用的是EEPROM中的SOC值，范围0~1000
    g_Soc = g_Soc /1000.0;  //这里把范围0~1000转换为浮点数的0~1.0
    //g_Soc = 923;
    //sprintf((char *)sendbuf, "SOC_Used[EEPROM]\r\n");
    if((iRtcTime > 0)&&(iE2PRomTime > 0))
    {
        if((iRtcTime - iE2PRomTime) > 60)  //如果两个时间差值大于7200秒(120分钟) TODO TEST 测试环境下 等待6分钟可以更新
        {
            cNoCurr1Hour = 1;  //一小时之内没有充放电，也就是静置了足够长的时间，用于检测电阻时的判断
            g_OCVFlag = 1;
            //sprintf((char *)sendbuf, "SOC[Using OCV SOC]\r\n");
        }else
        {
            g_OCVFlag = 0;
        }
    }else
    {
        g_OCVFlag = 1;
    }

    if(g_OCVFlag == 1)
    {
        sprintf((char *)sendbuf,"OCV_Flag[g_OCVFlag = 1]\r\n");
        rt_kprintf((char *)sendbuf);
    }

    //  系统启动时读取FRAM中的充电次数，充电积分，充放电积分值
    Fram_ReadData(CHARGETIMES,ucBuffer,4);  //读取EEPROM中的充电次数
//    usTmp = ucBuffer[0];
//    usTmp = usTmp<<8;
//    usTmp = usTmp+ucBuffer[1];
//    g_PackChargeTimes = usTmp;
    ((unsigned char *)&g_PackChargeTimes)[0] = ucBuffer[0];//合并
    ((unsigned char *)&g_PackChargeTimes)[1] = ucBuffer[1];
    ((unsigned char *)&g_PackChargeTimes)[2] = ucBuffer[2];
    ((unsigned char *)&g_PackChargeTimes)[3] = ucBuffer[3];


    g_PackCharge_AS = ReadF32FromFram(CHARGEINTEGRAL);//读取EEPROM中的充电积分值
    g_PackAhCnt_AS  = ReadF32FromFram(CHARGEUNCHINTE);//读取EEPROM中的充放电积分值
    g_PacketChargeCnt = ReadF32FromFram(CHARGEINTADDR);//读取EEPROM中的充电积分值
    g_PacketDisChargeCnt = ReadF32FromFram(DISCHARGEINTADDR);//读取EEPROM中的放电积分值

    memset(eepromBuffer,0x00,20);
    Fram_ReadData(SAVEDATAP,eepromBuffer,16);

    return 0;
}

