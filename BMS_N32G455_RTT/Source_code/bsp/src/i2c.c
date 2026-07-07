/*
  ******************************************************************************
  * @file    i2c.c
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2021
  * @brief   i2c demo source code.
  ******************************************************************************
*/

#include "n32g45x_i2c.h" 
#include "i2c.h"
#include <rtthread.h>

/*
 * I2C1_INA_SCL -> PB6
 * I2C1_INA_SDA -> PB7
 * 
 * I2C2_RTC_SCL -> PB10
 * I2C2_RTC_SDA -> PB11
 */

#define SLAVE_ADDRESS1    (0x80)/* ina237 */
#define SLAVE_ADDRESS2    (0xA2)/* pcf8563 */

#define I2C_MASTER_ADDR   0x30
//#define I2C_SLAVE_ADDR    0x10

#define I2CT_FLAG_TIMEOUT ((uint32_t)0x1000)
#define I2CT_LONG_TIMEOUT ((uint32_t)(10 * I2CT_FLAG_TIMEOUT))
static uint8_t RCC_RESET_Flag = 0;
static __IO uint32_t I2CTimeout;
static __IO uint32_t I2C2Timeout;
static CommCtrl_t Comm_Flag = C_READY;
static CommCtrl_t Comm2_Flag = C_READY;

/**
 * @brief  system delay function
 * @param 
 */
void Delay(uint32_t nCount)
{
    uint32_t tcnt;
    while (nCount--)
    {
        tcnt = 144000 / 5;
        while (tcnt--){;}
    }
}

void Delay_us(uint32_t nCount)
{
    uint32_t tcnt;
    while (nCount--)
    {
        tcnt = 144 / 5;
        while (tcnt--){;}
    }
}

int i2c1_master_init(void)
{
    I2C_InitType i2c1_master;
    GPIO_InitType i2c1_gpio;
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C1, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    /*PB6/PB8 -- SCL; PB7/PB9 -- SDA*/
    i2c1_gpio.Pin        = GPIO_PIN_6 | GPIO_PIN_7;
    i2c1_gpio.GPIO_Speed = GPIO_Speed_2MHz;
    i2c1_gpio.GPIO_Mode  = GPIO_Mode_AF_OD;
    GPIO_InitPeripheral(GPIOB, &i2c1_gpio);

    I2C_DeInit(I2C1);
    i2c1_master.BusMode     = I2C_BUSMODE_I2C;
    i2c1_master.FmDutyCycle = I2C_FMDUTYCYCLE_2;
    i2c1_master.OwnAddr1    = I2C_MASTER_ADDR;
    i2c1_master.AckEnable   = I2C_ACKEN;
    i2c1_master.AddrMode    = I2C_ADDR_MODE_7BIT;
    i2c1_master.ClkSpeed    = 400000; // 100K

    I2C_Init(I2C1, &i2c1_master);
    I2C_Enable(I2C1, ENABLE);
    return 0;
}

int i2c2_master_init(void)
{
    I2C_InitType i2c2_master;
    GPIO_InitType i2c2_gpio;
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C2, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    /*PB10 -- SCL; PB11 -- SDA*/
    i2c2_gpio.Pin        = GPIO_PIN_10 | GPIO_PIN_11;
    i2c2_gpio.GPIO_Speed = GPIO_Speed_2MHz;
    i2c2_gpio.GPIO_Mode  = GPIO_Mode_AF_OD;
    GPIO_InitPeripheral(GPIOB, &i2c2_gpio);

    I2C_DeInit(I2C2);
    i2c2_master.BusMode     = I2C_BUSMODE_I2C;
    i2c2_master.FmDutyCycle = I2C_FMDUTYCYCLE_2;
    i2c2_master.OwnAddr1    = I2C_MASTER_ADDR;
    i2c2_master.AckEnable   = I2C_ACKEN;
    i2c2_master.AddrMode    = I2C_ADDR_MODE_7BIT;
    i2c2_master.ClkSpeed    = 400000; // 100K

    I2C_Init(I2C2, &i2c2_master);
    I2C_Enable(I2C2, ENABLE);
    return 0;
}

void IIC_RestoreSlaveByClock(int n)
{
    uint8_t i;
    uint16_t uSCL_Pin=0;
    GPIO_InitType i2cx_gpio;
    if(n==2)
    {
        uSCL_Pin = GPIO_PIN_10;
    }else
    {
        uSCL_Pin = GPIO_PIN_6;
    }
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    GPIO_AFIOInitDefault();
    GPIO_DeInit(GPIOB);
    
    i2cx_gpio.Pin        = uSCL_Pin;
    i2cx_gpio.GPIO_Speed = GPIO_Speed_50MHz;
    i2cx_gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitPeripheral(GPIOB, &i2cx_gpio);
    
    for (i = 0; i < 9; i++)
    {
        GPIO_SetBits(GPIOB, uSCL_Pin);
        Delay_us(5);
        GPIO_ResetBits(GPIOB, uSCL_Pin);
        Delay_us(5);
    }
}
    
void SystemNVICReset(void)
{
    __set_FAULTMASK((uint32_t)1);
    rt_kprintf("***** NVIC system reset! *****\r\n");
    __NVIC_SystemReset();
}

void IIC_RCCReset(int n)
{
    if (RCC_RESET_Flag >= 3)
    {
        SystemNVICReset();
    }
    else
    {
        if(n==2)
        {
            RCC_RESET_Flag++;
            
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C2, ENABLE);
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C2, DISABLE);
            
            RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C2, DISABLE );
            GPIO_ConfigPinRemap(GPIO_RMP_I2C1, DISABLE);
            GPIOB->PH_CFG &= 0xFFFFFF00;
            RCC_EnableAPB2PeriphClk( RCC_APB2_PERIPH_AFIO, DISABLE);
            RCC_EnableAPB2PeriphClk (RCC_APB2_PERIPH_GPIOB, DISABLE );
            
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C2, ENABLE);
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C2, DISABLE);
            
            IIC_RestoreSlaveByClock(2);
            
            rt_kprintf("***** IIC2 module by RCC reset! *****\r\n");
            i2c2_master_init();
        }else if(n==1){
            RCC_RESET_Flag++;
            
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C1, ENABLE);
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C1, DISABLE);
            
            RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C1, DISABLE );
            GPIO_ConfigPinRemap(GPIO_RMP_I2C1, DISABLE);
            GPIOB->PH_CFG &= 0xFFFFFF00;
            RCC_EnableAPB2PeriphClk( RCC_APB2_PERIPH_AFIO, DISABLE);
            RCC_EnableAPB2PeriphClk (RCC_APB2_PERIPH_GPIOB, DISABLE );
            
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C1, ENABLE);
            RCC_EnableAPB1PeriphReset(RCC_APB1_PERIPH_I2C1, DISABLE);
            
            IIC_RestoreSlaveByClock(1);
            
            rt_kprintf("***** IIC1 module by RCC reset! *****\r\n");
            i2c1_master_init(); 
        }

    }
}

void IIC_SWReset(int n)
{
    GPIO_InitType i2cx_gpio;
    if(n==2)
    {
        i2cx_gpio.Pin        = GPIO_PIN_10 | GPIO_PIN_11;
    }else if(n==1)
    {
        i2cx_gpio.Pin        = GPIO_PIN_6 | GPIO_PIN_7;
    }
    i2cx_gpio.GPIO_Speed = GPIO_Speed_50MHz;
    i2cx_gpio.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitPeripheral(GPIOB, &i2cx_gpio);
    
    I2CTimeout = I2CT_LONG_TIMEOUT;
    for (;;)
    {
        if ((GPIO_PIN_6 | GPIO_PIN_7) == (GPIOB->PID & (GPIO_PIN_7 | GPIO_PIN_7)))
        {
            I2C1->CTRL1 |= 0x8000;
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            I2C1->CTRL1 &= ~0x8000;
            
            rt_kprintf("***** IIC module self reset! *****\r\n");
            break;
        }
        else
        {
            if ((I2CTimeout--) == 0)
            {
                IIC_RCCReset(n);
            }
        }
    }
}

void CommTimeOut_CallBack(ErrCode_t errcode)
{
    rt_kprintf("...ErrCode:%d\r\n", errcode);
    
#if (COMM_RECOVER_MODE == MODULE_SELF_RESET)
    //IIC_SWReset(1);
#elif (COMM_RECOVER_MODE == MODULE_RCC_RESET)
    IIC_RCCReset();
#elif (COMM_RECOVER_MODE == SYSTEM_NVIC_RESET)
    SystemNVICReset();
#endif
}

int i2c1_master_send(uint8_t* data, int len)
{
    uint8_t* sendBufferPtr = data;
    
#ifdef NON_REENTRANT
    if (Mutex_Flag)
        return -1;
    else
        Mutex_Flag = 1;
#endif
    
    I2CTimeout             = I2CT_LONG_TIMEOUT;
    while (I2C_GetFlag(I2C1, I2C_FLAG_BUSY))
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    
    if (Comm_Flag == C_READY)
    {
        Comm_Flag = C_START_BIT;
        I2C_GenerateStart(I2C1, ENABLE);
    }
    
    I2CTimeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C1, I2C_EVT_MASTER_MODE_FLAG)) // EV5
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_MODE);
        }
    }
    
    I2C_SendAddr7bit(I2C1, SLAVE_ADDRESS1, I2C_DIRECTION_SEND);   
    I2CTimeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C1, I2C_EVT_MASTER_TXMODE_FLAG)) // EV6
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_TXMODE);
        }
    }
    Comm_Flag = C_READY;
    
    // send data
    while (len-- > 0)
    {
        I2C_SendData(I2C1, *sendBufferPtr++);
        I2CTimeout = I2CT_LONG_TIMEOUT;
        while (!I2C_CheckEvent(I2C1, I2C_EVT_MASTER_DATA_SENDING)) // EV8
        {
            if ((I2CTimeout--) == 0)
            {
                CommTimeOut_CallBack(MASTER_SENDING);
            }
        }
    }

    I2CTimeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C1, I2C_EVT_MASTER_DATA_SENDED)) // EV8-2
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_SENDED);
        }
    }
    
    if (Comm_Flag == C_READY)
    {
        Comm_Flag = C_STOP_BIT;
        I2C_GenerateStop(I2C1, ENABLE);
    }
    
    while (I2C_GetFlag(I2C1, I2C_FLAG_BUSY))
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    Comm_Flag = C_READY;

#ifdef NON_REENTRANT
    if (Mutex_Flag)
        Mutex_Flag = 0;
    else
        return -2;
#endif
    
    return 0;
}

int i2c1_master_recv(uint8_t* data, int len)
{
    uint8_t* recvBufferPtr = data;

#ifdef NON_REENTRANT
    if (Mutex_Flag)
        return -1;
    else
        Mutex_Flag = 1;
#endif
    
    I2CTimeout             = I2CT_LONG_TIMEOUT;
    while (I2C_GetFlag(I2C1, I2C_FLAG_BUSY))
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    I2C_ConfigAck(I2C1, ENABLE);

    // send start
    if (Comm_Flag == C_READY)
    {
        Comm_Flag = C_START_BIT;
        I2C_GenerateStart(I2C1, ENABLE);
    }
    
    I2CTimeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C1, I2C_EVT_MASTER_MODE_FLAG)) // EV5
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_MODE);
        }
    }
    // send addr
    I2C_SendAddr7bit(I2C1, SLAVE_ADDRESS1, I2C_DIRECTION_RECV);
    I2CTimeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C1, I2C_EVT_MASTER_RXMODE_FLAG)) // EV6
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_RXMODE);
        }
    }
    Comm_Flag = C_READY;
    
    if (len == 1)
    {
        I2C_ConfigAck(I2C1, DISABLE);
        (void)(I2C1->STS1); /// clear ADDR
        (void)(I2C1->STS2);
        if (Comm_Flag == C_READY)
        {
            Comm_Flag = C_STOP_BIT;
            I2C_GenerateStop(I2C1, ENABLE);
        }
        
        I2CTimeout = I2CT_LONG_TIMEOUT;
        while (!I2C_GetFlag(I2C1, I2C_FLAG_RXDATNE))
        {
            if ((I2CTimeout--) == 0)
            {
                CommTimeOut_CallBack(MASTER_RECVD);
            }
        }
        *recvBufferPtr++ = I2C_RecvData(I2C1);
        len--;
    }
    else if (len == 2)
    {
        I2C1->CTRL1 |= 0x0800; /// set ACKPOS
        (void)(I2C1->STS1);
        (void)(I2C1->STS2);
        I2C_ConfigAck(I2C1, DISABLE);
        
        I2CTimeout = I2CT_LONG_TIMEOUT;
        while (!I2C_GetFlag(I2C1, I2C_FLAG_BYTEF))
        {
            if ((I2CTimeout--) == 0)
            {
                CommTimeOut_CallBack(MASTER_BYTEF);
            }
        }
        
        if (Comm_Flag == C_READY)
        {
            Comm_Flag = C_STOP_BIT;
            I2C_GenerateStop(I2C1, ENABLE);
        }
        
        *recvBufferPtr++ = I2C_RecvData(I2C1);
        len--;
        *recvBufferPtr++ = I2C_RecvData(I2C1);
        len--;
    }
    else
    {
        I2C_ConfigAck(I2C1, ENABLE);
        (void)(I2C1->STS1);
        (void)(I2C1->STS2);
        
        while (len)
        {
            if (len == 3)
            {
                I2CTimeout = I2CT_LONG_TIMEOUT;
                while (!I2C_GetFlag(I2C1, I2C_FLAG_BYTEF))
                {
                    if ((I2CTimeout--) == 0)
                    {
                        CommTimeOut_CallBack(MASTER_BYTEF);
                    }
                }
                I2C_ConfigAck(I2C1, DISABLE);
                *recvBufferPtr++ = I2C_RecvData(I2C1);
                len--;
                
                I2CTimeout = I2CT_LONG_TIMEOUT;
                while (!I2C_GetFlag(I2C1, I2C_FLAG_BYTEF))
                {
                    if ((I2CTimeout--) == 0)
                    {
                        CommTimeOut_CallBack(MASTER_BYTEF);
                    }
                }
                
                if (Comm_Flag == C_READY)
                {
                    Comm_Flag = C_STOP_BIT;
                    I2C_GenerateStop(I2C1, ENABLE);
                }
        
                *recvBufferPtr++ = I2C_RecvData(I2C1);
                len--;
                *recvBufferPtr++ = I2C_RecvData(I2C1);
                len--;
                
                break;
            }
            
            I2CTimeout = I2CT_LONG_TIMEOUT;
            while (!I2C_CheckEvent(I2C1, I2C_EVT_MASTER_DATA_RECVD_FLAG)) // EV7
            {
                if ((I2CTimeout--) == 0)
                {
                    CommTimeOut_CallBack(MASTER_RECVD);
                }
            }
            *recvBufferPtr++ = I2C_RecvData(I2C1);
            len--;
        }
    }
    
    I2CTimeout = I2CT_LONG_TIMEOUT;
    while (I2C_GetFlag(I2C1, I2C_FLAG_BUSY))
    {
        if ((I2CTimeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    Comm_Flag = C_READY;
    
#ifdef NON_REENTRANT
    if (Mutex_Flag)
        Mutex_Flag = 0;
    else
        return -2;
#endif
    
    return 0;
}


int i2c2_master_send(uint8_t* data, int len)
{
    uint8_t* sendBufferPtr = data;
    
#ifdef NON_REENTRANT
    if (Mutex_Flag)
        return -1;
    else
        Mutex_Flag = 1;
#endif
    
    I2C2Timeout             = I2CT_LONG_TIMEOUT;
    while (I2C_GetFlag(I2C2, I2C_FLAG_BUSY))
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    
    if (Comm2_Flag == C_READY)
    {
        Comm2_Flag = C_START_BIT;
        I2C_GenerateStart(I2C2, ENABLE);
    }
    
    I2C2Timeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C2, I2C_EVT_MASTER_MODE_FLAG)) // EV5
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_MODE);
        }
    }
    
    I2C_SendAddr7bit(I2C2, SLAVE_ADDRESS2, I2C_DIRECTION_SEND);   
    I2C2Timeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C2, I2C_EVT_MASTER_TXMODE_FLAG)) // EV6
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_TXMODE);
        }
    }
    Comm2_Flag = C_READY;
    
    // send data
    while (len-- > 0)
    {
        I2C_SendData(I2C2, *sendBufferPtr++);
        I2C2Timeout = I2CT_LONG_TIMEOUT;
        while (!I2C_CheckEvent(I2C2, I2C_EVT_MASTER_DATA_SENDING)) // EV8
        {
            if ((I2C2Timeout--) == 0)
            {
                CommTimeOut_CallBack(MASTER_SENDING);
            }
        }
    }

    I2C2Timeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C2, I2C_EVT_MASTER_DATA_SENDED)) // EV8-2
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_SENDED);
        }
    }
    
    if (Comm2_Flag == C_READY)
    {
        Comm2_Flag = C_STOP_BIT;
        I2C_GenerateStop(I2C2, ENABLE);
    }
    
    while (I2C_GetFlag(I2C2, I2C_FLAG_BUSY))
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    Comm2_Flag = C_READY;

#ifdef NON_REENTRANT
    if (Mutex_Flag)
        Mutex_Flag = 0;
    else
        return -2;
#endif
    
    return 0;
}

int i2c2_master_recv(uint8_t* data, int len)
{
    uint8_t* recvBufferPtr = data;

#ifdef NON_REENTRANT
    if (Mutex_Flag)
        return -1;
    else
        Mutex_Flag = 1;
#endif
    
    I2C2Timeout             = I2CT_LONG_TIMEOUT;
    while (I2C_GetFlag(I2C2, I2C_FLAG_BUSY))
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    I2C_ConfigAck(I2C2, ENABLE);

    // send start
    if (Comm2_Flag == C_READY)
    {
        Comm2_Flag = C_START_BIT;
        I2C_GenerateStart(I2C2, ENABLE);
    }
    
    I2C2Timeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C2, I2C_EVT_MASTER_MODE_FLAG)) // EV5
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_MODE);
        }
    }
    // send addr
    I2C_SendAddr7bit(I2C2, SLAVE_ADDRESS2, I2C_DIRECTION_RECV);
    I2C2Timeout = I2CT_LONG_TIMEOUT;
    while (!I2C_CheckEvent(I2C2, I2C_EVT_MASTER_RXMODE_FLAG)) // EV6
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_RXMODE);
        }
    }
    Comm2_Flag = C_READY;
    
    if (len == 1)
    {
        I2C_ConfigAck(I2C2, DISABLE);
        (void)(I2C2->STS1); /// clear ADDR
        (void)(I2C2->STS2);
        if (Comm2_Flag == C_READY)
        {
            Comm2_Flag = C_STOP_BIT;
            I2C_GenerateStop(I2C2, ENABLE);
        }
        
        I2C2Timeout = I2CT_LONG_TIMEOUT;
        while (!I2C_GetFlag(I2C2, I2C_FLAG_RXDATNE))
        {
            if ((I2C2Timeout--) == 0)
            {
                CommTimeOut_CallBack(MASTER_RECVD);
            }
        }
        *recvBufferPtr++ = I2C_RecvData(I2C2);
        len--;
    }
    else if (len == 2)
    {
        I2C2->CTRL1 |= 0x0800; /// set ACKPOS
        (void)(I2C2->STS1);
        (void)(I2C2->STS2);
        I2C_ConfigAck(I2C2, DISABLE);
        
        I2C2Timeout = I2CT_LONG_TIMEOUT;
        while (!I2C_GetFlag(I2C2, I2C_FLAG_BYTEF))
        {
            if ((I2C2Timeout--) == 0)
            {
                CommTimeOut_CallBack(MASTER_BYTEF);
            }
        }
        
        if (Comm2_Flag == C_READY)
        {
            Comm2_Flag = C_STOP_BIT;
            I2C_GenerateStop(I2C2, ENABLE);
        }
        
        *recvBufferPtr++ = I2C_RecvData(I2C2);
        len--;
        *recvBufferPtr++ = I2C_RecvData(I2C2);
        len--;
    }
    else
    {
        I2C_ConfigAck(I2C2, ENABLE);
        (void)(I2C2->STS1);
        (void)(I2C2->STS2);
        
        while (len)
        {
            if (len == 3)
            {
                I2C2Timeout = I2CT_LONG_TIMEOUT;
                while (!I2C_GetFlag(I2C2, I2C_FLAG_BYTEF))
                {
                    if ((I2C2Timeout--) == 0)
                    {
                        CommTimeOut_CallBack(MASTER_BYTEF);
                    }
                }
                I2C_ConfigAck(I2C2, DISABLE);
                *recvBufferPtr++ = I2C_RecvData(I2C2);
                len--;
                
                I2C2Timeout = I2CT_LONG_TIMEOUT;
                while (!I2C_GetFlag(I2C2, I2C_FLAG_BYTEF))
                {
                    if ((I2C2Timeout--) == 0)
                    {
                        CommTimeOut_CallBack(MASTER_BYTEF);
                    }
                }
                
                if (Comm2_Flag == C_READY)
                {
                    Comm2_Flag = C_STOP_BIT;
                    I2C_GenerateStop(I2C2, ENABLE);
                }
        
                *recvBufferPtr++ = I2C_RecvData(I2C2);
                len--;
                *recvBufferPtr++ = I2C_RecvData(I2C2);
                len--;
                
                break;
            }
            
            I2C2Timeout = I2CT_LONG_TIMEOUT;
            while (!I2C_CheckEvent(I2C2, I2C_EVT_MASTER_DATA_RECVD_FLAG)) // EV7
            {
                if ((I2C2Timeout--) == 0)
                {
                    CommTimeOut_CallBack(MASTER_RECVD);
                }
            }
            *recvBufferPtr++ = I2C_RecvData(I2C2);
            len--;
        }
    }
    
    I2C2Timeout = I2CT_LONG_TIMEOUT;
    while (I2C_GetFlag(I2C2, I2C_FLAG_BUSY))
    {
        if ((I2C2Timeout--) == 0)
        {
            CommTimeOut_CallBack(MASTER_BUSY);
        }
    }
    Comm2_Flag = C_READY;
    
#ifdef NON_REENTRANT
    if (Mutex_Flag)
        Mutex_Flag = 0;
    else
        return -2;
#endif
    
    return 0;
}

void RTC_8563_Init(void)
{
	i2c2_master_init();
}
int RTC_8563_SendData(uint32_t instance,uint8_t * txBuff,uint32_t txSize,int sendStop)
{
    i2c2_master_send(txBuff,txSize);
    return 0;//HAL_I2C_Master_Transmit(&I2C_Handle2, SLAVE_ADDRESS2, txBuff, txSize,1000);
}
int RTC_8563_ReceiveData(uint32_t  instance,uint8_t * rxBuff,uint32_t rxSize,int sendStop)
{
    i2c2_master_recv(rxBuff,rxSize);
    return 0;//HAL_I2C_Master_Receive(&I2C_Handle2, SLAVE_ADDRESS2, rxBuff, rxSize,10000);
}

/*
 *  Include MCU Specific Header Files Here
 */

/********* MCU SPECIFIC I2C CODE STARTS HERE**********/

void INA_2xx_Init(void)
{
    /* Add MCU specific init necessary for I2C to be used */
    i2c1_master_init();
}
void mcu_i2cInit(uint8_t busId)
{
    /* Add MCU specific init necessary for I2C to be used */
     i2c1_master_init();
}
int8_t mcu_i2cTransfer( uint8_t busId, uint8_t i2cAddr,
                        uint8_t *dataToWrite, uint8_t writeLength,
                        uint8_t *dataToRead,  uint8_t readLength)
{
    /*
     *  Add MCU specific I2C read/write code here.
     */
    if(writeLength)
    {
        i2c1_master_send(dataToWrite,writeLength);
    }
    if(readLength)
    {
        i2c1_master_recv(dataToRead,readLength);
    }
    
    
    /*
     *  Add MCU specific return code for error handling
     */

    return (0);
}
/********* MCU SPECIFIC I2C CODE ENDS HERE**********/


