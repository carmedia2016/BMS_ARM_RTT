#include "tim.h"


TIM_TimeBaseInitType TIM_TimeBaseStructure;
uint16_t PrescalerValue = 0;

void rt_hw_tim_init(void)
{
    NVIC_InitType NVIC_InitStructure;

    /* TIM6 clock enable */
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM6, ENABLE);
    
    /* Enable the TIM2 global Interrupt */
    NVIC_InitStructure.NVIC_IRQChannel                   = TIM6_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;

    NVIC_Init(&NVIC_InitStructure);
    
    /* Compute the prescaler value */
    PrescalerValue = 7200-1; //HCLK=144M£¬APB1=4£¬PCLK1=36M£¬TIM234567*2=72MHz£¬TIM6=10000HZ

    /* Time base configuration */
    TIM_TimeBaseStructure.Period    = 500-1;  // 0.0001*(x-1+1)=x/10 ms
    TIM_TimeBaseStructure.Prescaler = 0;  
    TIM_TimeBaseStructure.ClkDiv    = 0;
    TIM_TimeBaseStructure.CntMode   = TIM_CNT_MODE_UP;

    TIM_InitTimeBase(TIM6, &TIM_TimeBaseStructure);

    /* Prescaler configuration */
    TIM_ConfigPrescaler(TIM6, PrescalerValue, TIM_PSC_RELOAD_MODE_IMMEDIATE);

    /* TIM6 enable update irq */
    TIM_ConfigInt(TIM6, TIM_INT_UPDATE, ENABLE);

    /* TIM6 enable counter */
    TIM_Enable(TIM6, ENABLE);
    
    
}