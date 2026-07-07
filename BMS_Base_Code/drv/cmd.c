/*
  ******************************************************************************
  * @file    my_cmd.c
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2021
  * @brief   command of debug.
  ******************************************************************************
*/
#include <rtthread.h>
#include <string.h>
#include "cmd.h"
#include "bms.h"
#include "fram.h"
#include "spi.h"
#include "pcf8563_iic.h"

#define CPU_USAGE_CALC_TICK    10
#define CPU_USAGE_LOOP        100

static rt_uint8_t  cpu_usage_major = 0, cpu_usage_minor= 0;
static rt_uint32_t total_count = 0;


extern void cpu_usage_get(rt_uint8_t *major, rt_uint8_t *minor);
static int object_name_maxlen(const char *type_name, struct rt_list_node *list)
{
    struct rt_list_node *node;
    struct rt_object *object = NULL;
    int max_length = rt_strlen(type_name), length;

    rt_enter_critical();
    for (node = list->next; node != list; node = node->next)
    {
        object = rt_list_entry(node, struct rt_object, list);

        length = rt_strlen(object->name);
        if (length > max_length) max_length = length;
    }
    rt_exit_critical();

    if (max_length > RT_NAME_MAX || max_length == 0) max_length = RT_NAME_MAX;

    return max_length;
}

rt_inline void object_split(int len)
{
    while (len--) rt_kprintf("-");
}

static long _list_thread(struct rt_list_node *list)
{
    int maxlen;
    rt_uint8_t *ptr;
    struct rt_thread *thread;
    struct rt_list_node *node;
    const char *item_title = "thread";

    maxlen = object_name_maxlen(item_title, list);

    rt_kprintf("%-*.s pri  status      sp     stack size max used left tick  error\n", maxlen, item_title); object_split(maxlen);
    rt_kprintf(     " ---  ------- ---------- ----------  ------  ---------- ---\n");
    for (node = list->next; node != list; node = node->next)
    {
        rt_uint8_t stat;
        thread = rt_list_entry(node, struct rt_thread, list);
        rt_kprintf("%-*.*s %3d ", maxlen, RT_NAME_MAX, thread->name, thread->current_priority);

        stat = (thread->stat & RT_THREAD_STAT_MASK);
        if (stat == RT_THREAD_READY)        rt_kprintf(" ready  ");
        else if (stat == RT_THREAD_SUSPEND) rt_kprintf(" suspend");
        else if (stat == RT_THREAD_INIT)    rt_kprintf(" init   ");
        else if (stat == RT_THREAD_CLOSE)   rt_kprintf(" close  ");

#if defined(ARCH_CPU_STACK_GROWS_UPWARD)
        ptr = (rt_uint8_t *)thread->stack_addr + thread->stack_size;
        while (*ptr == '#')ptr --;

        rt_kprintf(" 0x%08x 0x%08x    %02d%%   0x%08x %03d\n",
                   ((rt_uint32_t)thread->sp - (rt_uint32_t)thread->stack_addr),
                   thread->stack_size,
                   ((rt_uint32_t)ptr - (rt_uint32_t)thread->stack_addr) * 100 / thread->stack_size,
                   thread->remaining_tick,
                   thread->error);
#else
        ptr = (rt_uint8_t *)thread->stack_addr;
        while (*ptr == '#')ptr ++;

        rt_kprintf(" 0x%08x 0x%08x    %02d%%   0x%08x %03d\n",
                   (thread->stack_size + (rt_uint32_t)thread->stack_addr - (rt_uint32_t)thread->sp),
                   thread->stack_size,
                   (thread->stack_size + (rt_uint32_t)thread->stack_addr - (rt_uint32_t) ptr) * 100
                        / thread->stack_size,
                   thread->remaining_tick,
                   thread->error);
#endif
    }

    return 0;
}

long list_thread(void)
{
    struct rt_object_information *info;

    info = rt_object_get_information(RT_Object_Class_Thread);
    return _list_thread(&info->object_list);
}

static void show_wait_queue(struct rt_list_node *list)
{
    struct rt_thread *thread;
    struct rt_list_node *node;

    for (node = list->next; node != list; node = node->next)
    {
        thread = rt_list_entry(node, struct rt_thread, tlist);
        rt_kprintf("%s", thread->name);

        if (node->next != list)
            rt_kprintf("/");
    }
}

static long _list_sem(struct rt_list_node *list)
{
    int maxlen;
    struct rt_semaphore *sem;
    struct rt_list_node *node;
    const char *item_title = "semaphore";

    maxlen = object_name_maxlen(item_title, list);

    rt_kprintf("%-*.s v   suspend thread\n", maxlen, item_title); object_split(maxlen);
    rt_kprintf(     " --- --------------\n");
    for (node = list->next; node != list; node = node->next)
    {
        sem = (struct rt_semaphore *)(rt_list_entry(node, struct rt_object, list));
        if (!rt_list_isempty(&sem->parent.suspend_thread))
        {
            rt_kprintf("%-*.*s %03d %d:",
                       maxlen, RT_NAME_MAX,
                       sem->parent.parent.name,
                       sem->value,
                       rt_list_len(&sem->parent.suspend_thread));
            show_wait_queue(&(sem->parent.suspend_thread));
            rt_kprintf("\n");
        }
        else
        {
            rt_kprintf("%-*.*s %03d %d\n",
                       maxlen, RT_NAME_MAX,
                       sem->parent.parent.name,
                       sem->value,
                       rt_list_len(&sem->parent.suspend_thread));
        }
    }

    return 0;
}
int clear_rom32B(int addr)
{
    uint32_t ret;
    int i;
    for(i=0;i<8;i++)
    {
        ret=0;
        ret = SaveU32ToFram(addr*32+i*4,0);
    }
    rt_kprintf("clear rom ok\r\n");
    return 0;
}

int list_rom32B(int addr){
    uint32_t ret;
    int i;
    for(i=0;i<8;i++)
    {
        ret=0;
        ret = ReadU32FromFram(addr*32+i*4);
        if(i==4)
        {
            rt_kprintf("\r\n");
        }else if(i==2 ||i==6)
        {
            rt_kprintf("- ");
        }
        rt_kprintf("%02X %02X %02X %02X ",(uint8_t)(ret>>24),(uint8_t)(ret>>16),(uint8_t)(ret>>8),(uint8_t)(ret));
    }
    rt_kprintf("\r\n");
    return 0;
}

extern int InitOfRom(void);
void init_rom(void){
    InitOfRom();
    rt_kprintf("init rom ok\r\n");
}
long list_sem(void)
{
    struct rt_object_information *info;

    info = rt_object_get_information(RT_Object_Class_Semaphore);

    return _list_sem(&info->object_list);
}

int list_cpu(void)
{
    cpu_usage_get(&cpu_usage_major,&cpu_usage_minor);
    rt_kprintf("\r\ncpuusage:%d.%d%%",cpu_usage_major,cpu_usage_minor);
    return 0;
}
_PCF8563_Time_Typedef MYPCF_Time;
_PCF8563_Date_Typedef MYPCF_Date;
unsigned char MYPCF_Century;

/* Process the instructions received by the serial port */
void uart_cmd(uint8_t gu8_RxBuffer_Uart[],int * uartstrlen,signed int * uarttimeflag)
{ 
    if(*uarttimeflag==UARTTIMEOUTCNT)/* If the idle time of the serial port reaches the specified value */
    {
        //rt_kprintf("ok\r\n");  
        *uarttimeflag=UARTTIMEOUTCNT*2;  /* The serial port timing mark is doubled to prevent re-entry */
        // Serial port instruction verification
        if((*uartstrlen==8)&&(gu8_RxBuffer_Uart[0]=='C')&&(gu8_RxBuffer_Uart[1]=='M')&&(gu8_RxBuffer_Uart[2]=='D')&&(gu8_RxBuffer_Uart[6]=='\r')&&(gu8_RxBuffer_Uart[7]=='\n'))
        {
            if((gu8_RxBuffer_Uart[3]=='l')&&(gu8_RxBuffer_Uart[4]=='t'))  /* if list thread command */
            {
                list_thread();
            }
            if((gu8_RxBuffer_Uart[3]=='l')&&(gu8_RxBuffer_Uart[4]=='s')){  /* if list sem command */
                list_sem();
            }
            if((gu8_RxBuffer_Uart[3]=='l')&&(gu8_RxBuffer_Uart[4]=='c')){  /* if list cpuusage command */
                list_cpu();
            }
            if((gu8_RxBuffer_Uart[3]=='c')&&(gu8_RxBuffer_Uart[4]=='r')){  /* if clear rom command */
                 if(gu8_RxBuffer_Uart[5]>=0x30&&gu8_RxBuffer_Uart[5]<=0x39)
                {
                    clear_rom32B(gu8_RxBuffer_Uart[5]-0x30);
                }else
                {
                    clear_rom32B(0);
                }
            }
            if((gu8_RxBuffer_Uart[3]=='s')&&(gu8_RxBuffer_Uart[4]=='r')){  /* if set rom command */
                init_rom();
            }
            if((gu8_RxBuffer_Uart[3]=='u')&&(gu8_RxBuffer_Uart[4]=='s')){  /* if set rom command */
                g_OCVFlag = 2;
            }
            if((gu8_RxBuffer_Uart[3]=='l')&&(gu8_RxBuffer_Uart[4]=='r')){  /* if list rom command */
                if(gu8_RxBuffer_Uart[5]>=0x30&&gu8_RxBuffer_Uart[5]<=0x39)
                {
                    list_rom32B(gu8_RxBuffer_Uart[5]-0x30);
                }else
                {
                    list_rom32B(0);
                }   
            }
        }
        /* upgrade rtc time command */
        if((*uartstrlen==8)&&(gu8_RxBuffer_Uart[0] == 'T') && (gu8_RxBuffer_Uart[7] == 0x10))  
        {
            _PCF8563_Date_Typedef  pcfData;
            _PCF8563_Time_Typedef  pcfTime;
            pcfTime.RTC_Hours   = gu8_RxBuffer_Uart[4];
            pcfTime.RTC_Minutes = gu8_RxBuffer_Uart[5];
            pcfTime.RTC_Seconds = gu8_RxBuffer_Uart[6];
            PCF8563_SetTime(PCF_Format_BCD,&pcfTime);

            pcfData.RTC_Years    = gu8_RxBuffer_Uart[1];
            pcfData.RTC_Months   = gu8_RxBuffer_Uart[2];
            pcfData.RTC_Days     = gu8_RxBuffer_Uart[3];
            pcfData.RTC_WeekDays = PCF8563_GetWeek(2000+Bcd2Dec(pcfData.RTC_Years),Bcd2Dec(pcfData.RTC_Months),Bcd2Dec(pcfData.RTC_Days));
            PCF8563_SetDate(PCF_Format_BCD,PCF_Century_20xx,&pcfData);
        }
      *uartstrlen=0;
    }
}
void cmd_get_rtc_timedate(void)
{
    memset((void *)&MYPCF_Time,0,sizeof(MYPCF_Time));
    memset((void *)&MYPCF_Date,0,sizeof(MYPCF_Time));
    // get time data
    PCF8563_GetTime(PCF_Format_BCD, &MYPCF_Time);
    PCF8563_GetDate(PCF_Format_BCD, &MYPCF_Century, &MYPCF_Date);
    // output 
    #ifndef SCOPE
    rt_kprintf("\r\n20%02X-%02X-%02X %02X:%02X:%02X|",MYPCF_Date.RTC_Years,MYPCF_Date.RTC_Months,MYPCF_Date.RTC_Days,MYPCF_Time.RTC_Hours,MYPCF_Time.RTC_Minutes,MYPCF_Time.RTC_Seconds);
    #endif

}



static void cpu_usage_idle_hook()
{
    rt_tick_t tick;
    rt_uint32_t count;
    volatile rt_uint32_t loop;

    if (total_count == 0)
    {
        /* get total count */
        rt_enter_critical();
        tick = rt_tick_get();
        while(rt_tick_get() - tick < CPU_USAGE_CALC_TICK)
        {
            total_count ++;
            loop = 0;
            while (loop < CPU_USAGE_LOOP) loop ++;
        }
        rt_exit_critical();
    }

    count = 0;
    /* get CPU usage */
    tick = rt_tick_get();
    while (rt_tick_get() - tick < CPU_USAGE_CALC_TICK)
    {
        count ++;
        loop  = 0;
        while (loop < CPU_USAGE_LOOP) loop ++;
    }

    /* calculate major and minor */
    if (count < total_count)
    {
        count = total_count - count;
        cpu_usage_major = (count * 100) / total_count;
        cpu_usage_minor = ((count * 100) % total_count) * 100 / total_count;
    }
    else
    {
        total_count = count;

        /* no CPU usage */
        cpu_usage_major = 0;
        cpu_usage_minor = 0;
    }
}

void cpu_usage_get(rt_uint8_t *major, rt_uint8_t *minor)
{
    RT_ASSERT(major != RT_NULL);
    RT_ASSERT(minor != RT_NULL);

    *major = cpu_usage_major;
    *minor = cpu_usage_minor;
}

void cpu_usage_init()
{
    /* set idle thread hook */
    rt_thread_idle_sethook(cpu_usage_idle_hook);
}

