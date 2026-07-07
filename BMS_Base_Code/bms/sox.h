/*
  ******************************************************************************
  * @file    sox.h
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2021
  * @brief   .
  ******************************************************************************
*/


#ifndef __SOX_H__
#define __SOX_H__
#include "bms.h"

void Sox_Init(void);
void SyncData(Packet_t * pMyPacket);
void SyncPackData(float fPackCurr,float fPackVolt);
void UKFTask(void);
void Loop_1S_Task(void);/* one second loop£¬save message to eeprom or RAM */
void COM1Task(void);/* print debug message */

void ProcessData(Packet_t * pMyPacket,Packet_Alarm_Val_t * pstAlarm,uint32_t *puDataOverFlag);
int CheckWarning(void);
void PrintCellMsg(void);
void PrintPackMsg(void);
float GetFixValForQ(char Temp);
float GetFixValForH(float soh);
#endif