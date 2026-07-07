
#ifndef __ADC_H__
#define __ADC_H__

#include <rtthread.h>
#include "main.h"

void rt_hw_adc_init(void);
uint16_t ADC_GetData(ADC_Module* ADCx, uint8_t ADC_Channel);
#endif