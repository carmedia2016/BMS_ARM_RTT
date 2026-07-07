/*****************************************************************************
 * Copyright (c) 2019, Nations Technologies Inc.
 *
 * All rights reserved.
 * ****************************************************************************
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * - Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the disclaimer below.
 *
 * Nations' name may not be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * DISCLAIMER: THIS SOFTWARE IS PROVIDED BY NATIONS "AS IS" AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT ARE
 * DISCLAIMED. IN NO EVENT SHALL NATIONS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * ****************************************************************************/

/**
 * @file led.c
 * @author Nations
 * @version v1.0.0
 *
 * @copyright Copyright (c) 2019, Nations Technologies Inc. All rights reserved.
 */
#include <rtthread.h>
#include <n32g45x.h>
#include "led.h"

/*
 * USER_LED -> PA10
 * LED1_LED -> PC6
 * LED2_LED -> PC7
 * LED3_LED -> PC8
 * LED4_LED -> PC9
 */
 
/**
 * @brief  Configures LED GPIO.
 * @param GPIOx x can be A to G to select the GPIO port.
 * @param Pin This parameter can be GPIO_PIN_0~GPIO_PIN_15.
 */
void LedInit(GPIO_Module* GPIOx, uint16_t Pin)
{
    GPIO_InitType GPIO_InitStructure;

    /* Check the parameters */
    assert_param(IS_GPIO_ALL_PERIPH(GPIOx));

    /* Enable the GPIO Clock */
    if (GPIOx == GPIOA)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
    }
    else if (GPIOx == GPIOB)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    }
    else if (GPIOx == GPIOC)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOC, ENABLE);
    }
    else if (GPIOx == GPIOD)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOD, ENABLE);
    }
    else if (GPIOx == GPIOE)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOE, ENABLE);
    }
    else if (GPIOx == GPIOF)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOF, ENABLE);
    }
    else
    {
        if (GPIOx == GPIOG)
        {
            RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOG, ENABLE);
        }
    }

    /* Configure the GPIO pin */
    if (Pin <= GPIO_PIN_ALL)
    {
        GPIO_InitStructure.Pin        = Pin;
        GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
        GPIO_InitPeripheral(GPIOx, &GPIO_InitStructure);
    }
}
/**
 * @brief  led0 init
 */
void rt_hw_leds_init(void)
{
    LedInit(LED_Test_GPIO_Port, LED_Test_Pin);
    LedInit(LED1_GPIO_Port, LED1_Pin);
    LedInit(LED2_GPIO_Port, LED2_Pin);
    LedInit(LED3_GPIO_Port, LED3_Pin);
    LedInit(LED4_GPIO_Port, LED4_Pin);
    led_all_off_on(0);
}

/* USER CODE BEGIN 2 */
void rt_hw_led_on(int n)
{
    switch (n)
    {
    case 1:
		GPIO_SetBits(GPIOC, LED1_Pin);
        break;
    case 2:
        GPIO_SetBits(GPIOC, LED2_Pin);
        break;
	case 3:
		GPIO_SetBits(GPIOC, LED3_Pin);
        break;
    case 4:
        GPIO_SetBits(GPIOC, LED4_Pin);
        break;
	case 5:
		GPIO_SetBits(LED_Test_GPIO_Port, LED_Test_Pin);
        break;
    default:
        break;
    }
}

void rt_hw_led_off(int n)
{
    switch (n)
    {
    case 1:
        GPIO_ResetBits(GPIOC, LED1_Pin);
        break;
    case 2:
        GPIO_ResetBits(GPIOC, LED2_Pin);
        break;
	case 3:
        GPIO_ResetBits(GPIOC, LED3_Pin);
        break;
    case 4:
        GPIO_ResetBits(GPIOC, LED4_Pin);
        break;
	case 5:
        GPIO_ResetBits(LED_Test_GPIO_Port, LED_Test_Pin);
        break;
    default:
        break;
    }
}
void led_all_off_on(int n)
{
    if(n)
    {
        rt_hw_led_on(5);
        rt_hw_led_off(1);
        rt_hw_led_off(2);
        rt_hw_led_off(3);
        rt_hw_led_off(4); 
    }else
    {
        rt_hw_led_off(5);
        rt_hw_led_on(1);
        rt_hw_led_on(2);
        rt_hw_led_on(3);
        rt_hw_led_on(4);  
    }

}

