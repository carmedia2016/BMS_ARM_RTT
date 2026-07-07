/*
  ******************************************************************************
  * @file    cmd.h
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2022
  * @brief   command of debug.
  ******************************************************************************
*/
#ifndef __CMD_H__
#define __CMD_H__

long list_thread(void);
long list_sem(void);
void uart_cmd(unsigned char gu8_RxBuffer_Uart[],int * uartstrlen,signed int * uarttimeflag);
void cmd_get_rtc_timedate(void);
#endif