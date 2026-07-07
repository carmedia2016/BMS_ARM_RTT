/*
  ******************************************************************************
  * @file    cellvt.c
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2021
  * @brief   get cell voltage and temperature.
  ******************************************************************************
*/
#include <rtthread.h>
#include "cellvt.h"
#include "temperature.h"
#include "spi.h"
#include "BMSSOXLib.h"

/* 定义LTC6811的个数 */
cell_asic bms_ic[TOTAL_IC];

int LTC6811_init()
{
    int i;
    InitLTC68xx();
    /* 这里初始化一些配置，只是把配置写入到了结构体中 */
    LTC681x_init_cfg(TOTAL_IC, bms_ic);         /* 把配置信息写入数组 */
    LTC6811_reset_crc_count(TOTAL_IC,bms_ic);   /* 初始化PEC */
    LTC6811_init_reg_limits(TOTAL_IC,bms_ic);   /* 配置6811的一些参数 */
    for(i=0;i<TOTAL_IC;i++)
    {
        bms_ic[i].config.tx_data[0] = 0xFD;  /* 0B 0000 0101   0xfc|ADCOPT_INIT,//#define ADCOPT_INIT  0 */
        bms_ic[i].config.tx_data[1] = (unsigned char)((((unsigned long)DEFAULT_VOLT_LOW_LIMIT_WARNING*5/8)-1))&0xff; //0xE1;  //欠压(x+1)*16=20000,单位都是0.1mV。1249 */
        bms_ic[i].config.tx_data[2] = ((unsigned char)(((unsigned long)DEFAULT_VOLT_HIGH_LIMIT_WARNING*5/8)<<4)&0xf0)|\
                ((unsigned char)((((unsigned long)DEFAULT_VOLT_LOW_LIMIT_WARNING*5/8)-1)>>8)&0x0f); //0x84; */
        bms_ic[i].config.tx_data[3] = (unsigned char)(((unsigned long)DEFAULT_VOLT_HIGH_LIMIT_WARNING*5/8)>>4)&0xff;  //0x90;  //过压x*16=37000，但是是0.1mV， 2312 */
        bms_ic[i].config.tx_data[4] = 0x00;  /* 这里是控制是否放电的，bit值为1即开启放电 */
        bms_ic[i].config.tx_data[5] = 0x00;
    }
    wakeup_sleep(TOTAL_IC);          /* 唤醒6811 */
    LTC6811_wrcfg(TOTAL_IC,bms_ic);  /* 把数组中的配置信息写入6811 */
    return 0;
}
int GetCellV(Packet_t * pMyPacket){
    int i,m,j;
    long ltemp;
    int iTemp;
    int8_t error = 0;
    
    /* 开始ADC转换 */
    wakeup_sleep(TOTAL_IC);
    LTC6811_adcv(MD_7KHZ_3KHZ,DCP_DISABLED,CELL_CH_ALL);/* 速率3K(2)，禁止放电(0)，通道数0(0)（发送2字节命令，2字节PEC[03 60 f4 6c]） */

    /* 清空接收缓冲区 */
    for(i = 0;i < BATTNUMONPACK;i++)       /* 多个电池组赋值 */
    {
        for(m = 0;m < CELLNUMONEBAT;m++)   /* 单体电压赋值 */
        {
            bms_ic[i].cells.c_codes[m] = 0;/* 3001+m; */
        }
        bms_ic[i].stat.stat_codes[0] = 0;
        bms_ic[i].stat.stat_codes[1] = 0;
        bms_ic[i].stat.stat_codes[2] = 0;
        bms_ic[i].stat.stat_codes[3] = 0;
    }

    /* 48字节每一个IC，48分为四组，每一组12字节，读取三个电芯电压（发送四字节读取命令，接收三个电压共计6字节——2字节PEC） */
    error = LTC6811_rdcv(0, TOTAL_IC,bms_ic); /* Cell序号(0为所有)，IC个数，读取回来的数据存放结构体（四组发4命令，收8数据含2PEC）*/
    
    for(i = 0;i < BATTNUMONPACK;i++)      /* 多个电池组赋值 */
    {
        for(m = 0;m < CELLNUMONEBAT;m++)  /* 单体电压赋值 */
        {
            if(bms_ic[i].cells.c_codes[m] > 45000)
            {
                pMyPacket->MyBat[i].usCellV[m] = 0;
            }else
            {
                pMyPacket->MyBat[i].usCellV[m] = (float)(bms_ic[i].cells.c_codes[m])/10000.0f; //这里采集过来的是以0.1mV为单位的数据，需要转换为1V为单位的数值
            }
        }
    }
    return 0;
}
int GetCellT(Packet_t * pMyPacket){  
    int i,m,j;
    long ltemp;
    int iTemp;
    int8_t error = 0;
    
    /*开始GPIO的ADC测量 */
    LTC6811_adax(MD_7KHZ_3KHZ , AUX_CH_ALL);/* 发送2字节命令[05 60]，2字节PEC [D3 A0] */
    //LTC6811_pollAdc();/* 等待转换结束 */
    /* 读取AUX的电压测量 2*12字节[发送四字节命令，读回8字节[6字节数据（三个通道）+2字节PEC]]*/;
    /* 清空接收缓冲区 */
    for(i = 0;i < BATTNUMONPACK;i++)       /* 多个电池组赋值 */
    {
        for(j = 0;j < TEMPNUMONEBAT;j++)   /* 单体温度赋值 */
        {
            bms_ic[i].aux.a_codes[j] = 0;  /* 51+j;*/
        }
    }
    error = LTC6811_rdaux(0,TOTAL_IC,bms_ic); /* 第一个参数为0，读取所有GPIO通道的电压值*/
    
    for(i = 0;i < BATTNUMONPACK;i++)      /* 多个电池组赋值 */
    {
        for(j = 0;j < TEMPNUMONEBAT;j++)  /*单体温度赋值 */
        {
            ltemp = bms_ic[i].aux.a_codes[j];
            ltemp = ltemp *13651;
            ltemp = ltemp/100000;        /* 12位AD值 */
            //Temperature((unsigned short)ltemp);
            iTemp = Temperature((unsigned short)ltemp);
            pMyPacket->MyBat[i].ucCellT[j] = iTemp;//Temperature((unsigned short)ltemp);/* 温度范围-40 ~ 125 */
        }
    }

    return 0;
}
    
int GetCellTest(Packet_t * pMyPacket){
    int i,m,j;
    /*----------------------填充一下结构体，假设SPI通讯获取到了信息--------- */
    for(i = 0;i < BATTNUMONPACK;i++)      /* 多个电池组赋值 */
    {
        for(m = 0;m < CELLNUMONEBAT;m++)  /* 单体电压赋值 */
        {
            pMyPacket->MyBat[i].usCellV[m] =  3001+m;  
        }
        for(j = 0;j < TEMPNUMONEBAT;j++)  /*单体温度赋值 */
        {
            pMyPacket->MyBat[i].ucCellT[j] = 20+j;/* 温度范围-40 ~ 125 */
        }
    }
    
    return 0;
}
