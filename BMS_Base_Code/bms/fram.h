/*
 * fram.h
 *
 *  Created on: 2020Äê7ÔÂ17ÈÕ
 *      Author: Jamie
 */

#ifndef FRAM_H_
#define FRAM_H_
#include "stdint.h"

int SaveSoeToFram(float fSoe, unsigned char * ucTime);
float ReadSoeFromFram(unsigned char * ucTime);

int SaveU8ToFram(uint16_t usAddr,uint8_t data);
uint8_t ReadU8FromFram(uint16_t usAddr);

int SaveU16ToFram(uint16_t usAddr,uint16_t usR0);
uint16_t ReadU16FromFram(uint16_t usAddr);

int SaveU32ToFram(uint16_t usAddr,uint32_t data);
uint32_t ReadU32FromFram(uint16_t usAddr);

int SaveF32ToFram(uint16_t usAddr,float data);
float ReadF32FromFram(uint16_t usAddr);

uint16_t ReadSohFromFram(uint16_t usAddr);
int SaveSohToFram(uint16_t usAddr,uint16_t usSoh);


//int SaveR0_NewToFram(unsigned short usAddr,unsigned short usR0);
//unsigned short ReadR0_NewFromFram(unsigned short usAddr);

int FramToRam(void);

#endif /* FRAM_H_ */
