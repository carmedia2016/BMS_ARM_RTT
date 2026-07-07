/*
  ******************************************************************************
  * @file    packetvc.c
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2021
  * @brief   get packet voltage and current.
  ******************************************************************************
*/
#include "packetvc.h"

//#define USINGINA237

#ifdef USINGINA237
#include "ina237.h"
extern const INA237_Handle INA237_0;
int Pack_Init(int n)
{
    INA237_Init(n);
    return 0;
}
float GetPacketVoltage(void){

    float ret;
    ret = INA237_getVBUS_V(INA237_0);
    return ret;
}
float GetPacketCurrent(void){

    float ret;
    ret = INA237_getVSHUNT_mV(INA237_0)/SHUNTVALMV;  //I=U/R  
    return ret;
}
float GetPacketTemp(void){
    float ret;
    ret = INA237_getDIETEMP_C(INA237_0);
    return ret;
}
unsigned short GetICMID(void)
{
    unsigned short ret;
    ret = INA237_readReg(INA237_0,INA237_manufacturer_id_register);
    return ret;
}
#else
#include "ina226.h"
extern const INA226_Handle INA226_0;
int Pack_Init(int n)
{
    INA226_Init(n);
    return 0;
}
float GetPacketVoltage(void){

    float ret;
    /* 这里的系数与电压采集的分压电阻比例有关，
       如果没有分压，不用乘以系数，检测范围0~36V
       如果是1:1这里乘以2.0，检测范围0~72V
       如果是1:4.75，这里乘以5.75，检测范围0~207V 
    */
    ret = INA226_getVBUS_V(INA226_0)*5.75f;
    return ret;
}
float GetPacketCurrent(void){

    float ret;
    ret = INA226_getVSHUNT_mV(INA226_0)/5.0f;  //I=U/R
    if((ret<0.001f)&&(ret>-0.001f))
    {
        ret=0.0f;
    }
    return ret;
}

unsigned short GetICMID(void)
{
    unsigned short ret;
    ret = INA226_GetManuID(INA226_0);
    return ret;
}
unsigned short GetICDID(void)
{
    unsigned short ret;
    ret = INA226_GetDieID(INA226_0);
    return ret;
}
#endif




