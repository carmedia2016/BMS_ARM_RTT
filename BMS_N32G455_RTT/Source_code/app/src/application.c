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
 * @file application.c
 * @author Nations
 * @version v1.0.0
 *
 * @copyright Copyright (c) 2019, Nations Technologies Inc. All rights reserved.
 */

#include <rtthread.h>
#include "led.h"
#include "arm_math.h"
#include "stdio.h"
#include "arm_math.h"
#include "main.h"
#include "adc.h"
#include "tim.h"
#include "cmd.h"

#include "i2c.h"
#include "spi.h"
#include "pcf8563_iic.h"
#include "packetvc.h"
#include "sox.h"
#include "temperature.h"
#include "cellvt.h"
ALIGN(RT_ALIGN_SIZE)

rt_int32_t uarttimeflag = 5;

#ifdef RT_USING_DFS
/* dfs filesystem:ELM filesystem init */
#include <dfs_elm.h>
/* dfs Filesystem APIs */
#include <dfs_fs.h>
#endif

#ifdef RT_USING_RTGUI
#include <rtgui/rtgui.h>
#include <rtgui/rtgui_server.h>
#include <rtgui/rtgui_system.h>
#include <rtgui/driver.h>
#include <rtgui/calibration.h>
#endif

ALIGN(RT_ALIGN_SIZE)

static struct rt_semaphore rx_sem;
struct rt_semaphore sem_sox;
extern void cpu_usage_init();
uint16_t u16Mid,u16Did;
/* VVVVVVVVVVVVVVVVVVVVVVVVVV INA2xx  VVVVVVVVVVVVVVVVVVVVVVVVVV */
static rt_uint8_t ina2xx_stack[ 512 ]; /* INA237 or INA226 */
static struct rt_thread ina2xx_thread;
static void ina2xx_thread_entry(void* parameter)
{
    float fPackCurr,fPackVolt;

    Pack_Init(0);        /* init i2c port */
    while (1)
    {
        fPackVolt = GetPacketVoltage();  /* get pack voltage */
        rt_thread_mdelay(50);
        fPackCurr = GetPacketCurrent();  /* get pack current */
        SyncPackData(fPackCurr,fPackVolt);
        rt_thread_mdelay(50);
        u16Mid=0;
        u16Mid = GetICMID();
        u16Did = GetICDID();
    }
}

/* VVVVVVVVVVVVVVVVVVVVVVVVVV LTC68xx  VVVVVVVVVVVVVVVVVVVVVVVVVV */
static rt_uint8_t ltc68xx_stack[ 1024 ];
static struct rt_thread ltc68xx_thread;
static void ltc68xx_thread_entry(void* parameter)
{
    LTC6811_init();    /* init spi port */
    while (1)
    {
        GetCellV(&MyPacket);  /* get cell voltage */
        rt_thread_mdelay(50);
        GetCellT(&MyPacket);  /* get cell tempature */
        ProcessData(&MyPacket,&stAlarm,&uDataOverFlag);
        SyncData(&MyPacket);  /* sync cell data to MyPacket */
        rt_thread_mdelay(50);
    }
}

/* VVVVVVVVVVVVVVVVVVVVVVVVVV SOX Thread  VVVVVVVVVVVVVVVVVVVVVVVVVV */
/* about sync thread */
static rt_mutex_t uart_mutex = RT_NULL;
static rt_uint8_t sox_stack[ 1024 ];
static struct rt_thread sox_thread;
static void get_sox(void* parameter)
{
    while(1)
    {
        rt_sem_take(&sem_sox, RT_WAITING_FOREVER);/* wait semaphore from hardware timer */
        UKFTask();  /* Call UKF function to calculate SOC, SOH, etc */
    }
}
/* VVVVVVVVVVVVVVVVVVVVVVVVVV UART  VVVVVVVVVVVVVVVVVVVVVVVVVV */
/* uart1 recv thread */
uint8_t gu8_RxBuffer_Uart[128];
static rt_uint8_t uart_stack[ 512 ];
static struct rt_thread uart_thread;
int uartstrlen=0;

static void uart6_recv(void* parameter)
{
    char ch;
    uart_mutex = rt_mutex_create("uartmutex", RT_IPC_FLAG_PRIO);
    while (1)
    {
        rt_thread_mdelay(200);
        //rt_kprintf("recv uart data loop\r\n");
    }        
}

/* VVVVVVVVVVVVVVVVVVVVVVVVVV loop thread  VVVVVVVVVVVVVVVVVVVVVVVVVV */
#define MAXTEMPNUMBER 3
int g_iTemperature[MAXTEMPNUMBER];
static rt_mutex_t temp_mutex = RT_NULL;
static rt_uint8_t loop_stack[ 2048 ];
static struct rt_thread loop_st;
uint8_t gu8_TxBuffer_loop[120];
uint8_t gu8_RxBuffer_loop[20];
static void loop_thread(void* parameter)
{
    int iCnt=0; 
    int i,m,j;
    uint16_t ADC_Value=0;
    temp_mutex = rt_mutex_create("dmutex", RT_IPC_FLAG_PRIO);

    //PCF8563_SetRTCVal(21,11,26,16,38,22);
    
    while(1)
    {
        /* 100ms loop ,check command of uart */
        uart_cmd(gu8_RxBuffer_Uart,&uartstrlen,&uarttimeflag);
        /* 1s loop */
        if(iCnt%10==0)
        {
            /* test led */
            if(iCnt%20==0)
            {
                led_all_off_on(1);
                //rt_hw_led_off(5);
            }else
            {
                led_all_off_on(0);
                //rt_hw_led_on(5);
            }

            cmd_get_rtc_timedate();
            
            /* just test fram */
//            gu8_TxBuffer_loop[0]=0x55;
//            Fram_WriteData(10,gu8_TxBuffer_loop,1);
//            gu8_RxBuffer_loop[0]=0;
//            Fram_ReadData(10,gu8_RxBuffer_loop,1);
//            rt_kprintf("read FRAM ADD[0x%02X]:Val[0x%02X]|",10,gu8_RxBuffer_loop[0]);
  
            /* get temperature of board */
            ADC_Value = ADC_GetData(ADC1,ADC1_Channel_04_PA3);
#ifndef SCOPE
            rt_kprintf("Onboard_temp:%3d|",Temperature(ADC_Value));
            rt_kprintf("INA226_Mid=0x%x;INA226_Did=0x%x|\r\n",u16Mid,u16Did);
            
            PrintCellMsg();
            PrintPackMsg();
#endif

            /* Check for warnings */
            //CheckWarning();
            
            Loop_1S_Task();
            COM1Task();     
        }/* 1m loop end */
        #ifdef SCOPE
        DataScope_Get_Channel_Data(g_Soc,1);
        //DataScope_Get_Channel_Data(g_fPackCurrA,2);
        //DataScope_Get_Channel_Data(g_fPackVoltV,3);
        DataScope_Get_Channel_Data(g_MaxCellV,4);
        DataScope_Get_Channel_Data(g_WeighCellV,5);
        DataScope_Get_Channel_Data(g_MinCellV,6);
        DataScope_Get_Channel_Data(g_AvgCellV,7);
        DataScope_Get_Channel_Data(g_PacketEvgTem,8);
        /* 各个通道数据：SOC、总电流、总电压、最高单体电压、权重电压、最低单体电压、平均电压、平均温度 */
        i=DataScope_Data_Generate(8);
        HAL_UART_Transmit(&huart6,DataScope_OutPut_Buffer,i,1000);
        #endif
        
        iCnt++;
        rt_thread_mdelay(100);
    }
}

/* VVVVVVVVVVVVVVVVVVVVVVVVVV init  VVVVVVVVVVVVVVVVVVVVVVVVVV */
void rt_init_thread_entry(void* parameter)
{
#ifdef RT_USING_COMPONENTS_INIT
    /* initialization RT-Thread Components */
    rt_components_init();
#endif
}

/************************************************************************
 * function   : rt_application_init
 * Description: 这里是自定义线程的入口，定义了五个线程.分别用来
                ①获取单体电压、温度
                ②获取总电压和电流
                ③计算SOX
                ④串口接收指令
                ⑤循环输出调试信息
 ************************************************************************/ 
int rt_application_init(void)
{
    rt_thread_t init_thread;
    rt_err_t result;
    
    /* Define semaphores for thread synchronization */
    rt_sem_init(&rx_sem, "rx_sem", 0, RT_IPC_FLAG_FIFO);
    rt_sem_init(&sem_sox, "sem_sox", 0, RT_IPC_FLAG_FIFO);

    /* Initialize hardware */
    rt_hw_leds_init();
    rt_hw_adc_init();
    rt_hw_tim_init();
    spi_all_master_init(); 
    
    RTC_8563_Init();
    PCF8563_Start();

    /* Initialize sox lib.It may take a long time, so put it here */
    Sox_Init();
    cpu_usage_init();
    /* vvvvvvvvvvvvvvvv loop thread vvvvvvvvvvvvvvvv */        
    result = rt_thread_init(&loop_st,
                            "loop",
                            loop_thread,
                            RT_NULL,
                            (rt_uint8_t*)&loop_stack[0],
                            sizeof(loop_stack),
                            25,
                            5);
    if (result == RT_EOK)
    {
        rt_thread_startup(&loop_st);
    }
            
    /* vvvvvvvvvvvvvvvv communication(uart) vvvvvvvvvvvvvvvv */
    /* uart recv thread */
    result = rt_thread_init(&uart_thread,
                            "uart",
                            uart6_recv,
                            RT_NULL,
                            (rt_uint8_t*)&uart_stack[0],
                            sizeof(uart_stack),
                            20,
                            5);
    if (result == RT_EOK)
    {
        rt_thread_startup(&uart_thread);
    }
        
    /* vvvvvvvvvvvvvvvv SOX thread  vvvvvvvvvvvvvvvv */
    result = rt_thread_init(&sox_thread,
                            "sox",
                            get_sox,
                            RT_NULL,
                            (rt_uint8_t*)&sox_stack[0],
                            sizeof(sox_stack),
                            15,
                            5);
    if (result == RT_EOK)
    {
        rt_thread_startup(&sox_thread);
    }    
        
    /* vvvvvvvvvvvvvvvv INA2xx(I2C) vvvvvvvvvvvvvvvv */
    result = rt_thread_init(&ina2xx_thread,
                            "ina2xx",
                            ina2xx_thread_entry,
                            RT_NULL,
                            (rt_uint8_t*)&ina2xx_stack[0],
                            sizeof(ina2xx_stack),
                            10,
                            5);
    if (result == RT_EOK)
    {
        rt_thread_startup(&ina2xx_thread);
    }
        
    /* vvvvvvvvvvvvvvvv ltc68xx(SPI) vvvvvvvvvvvvvvvv */
    result = rt_thread_init(&ltc68xx_thread,
                            "ltc68xx",
                            ltc68xx_thread_entry,
                            RT_NULL,
                            (rt_uint8_t*)&ltc68xx_stack[0],
                            sizeof(ltc68xx_stack),
                            5,
                            5);
    if (result == RT_EOK)
    {
        rt_thread_startup(&ltc68xx_thread);
    }
        
    /* vvvvvvvvvvvvvvvv init vvvvvvvvvvvvvvvv */
    init_thread = rt_thread_create("init",
                                   rt_init_thread_entry, RT_NULL,
                                   2048, 8, 20);

    if (init_thread != RT_NULL)
    {
         rt_thread_startup(init_thread);
    }

    return 0;
}