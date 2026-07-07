/*
  ******************************************************************************
  * @file    i2c.h
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2021
  * @brief   i2c demo Header file.
  ******************************************************************************
*/

#ifndef __I2C_H__
#define __I2C_H__

#include "stdint.h"
typedef enum
{
    FAILED = 0,
    PASSED = !FAILED
} Status;

typedef enum
{
    C_READY = 0,
    C_START_BIT,
    C_STOP_BIT
}CommCtrl_t;

typedef enum
{
    MASTER_OK = 0,
    MASTER_BUSY,
    MASTER_MODE,
    MASTER_TXMODE,
    MASTER_RXMODE,
    MASTER_SENDING,
    MASTER_SENDED,
    MASTER_RECVD,
    MASTER_BYTEF,
    MASTER_BUSERR,
    MASTER_UNKNOW,
    SLAVE_OK = 20,
    SLAVE_BUSY,
    SLAVE_MODE,
    SLAVE_BUSERR,
    SLAVE_UNKNOW,

}ErrCode_t;

void RTC_8563_Init(void);
int RTC_8563_SendData(uint32_t instance,uint8_t * txBuff,uint32_t txSize,int sendStop);
int RTC_8563_ReceiveData(uint32_t  instance,uint8_t * rxBuff,uint32_t rxSize,int sendStop);

/*
 *  ======== mcu_i2cInit ========
 *  Initialize the specified I2C bus for first use
 */
extern void INA_2xx_Init(void);
void mcu_i2cInit(uint8_t busId);
/*
 *  ======== mcu_i2cTransfer ========
 *  Transfer data to and from an I2C slave
 *
 *  If writeLength is non-zero, mcu_i2cTransfer always performs the write
 *  transfer first.
 *
 *  @param busId         id of an I2C bus to access for the transfer
 *  @param sensorAddress I2C address of peripheral to access
 *  @param dataToWrite   non-NULL pointer to a buffer of at least writeLength
 *                       bytes; may be NULL if writeLength = 0.
 *  @param writeLength   number of bytes to write from the dataToWrite array
 *  @param dataToRead    non-NULL pointer to a buffer of at least readLength
 *                       bytes; may be NULL if readLength = 0.
 *  @param readLength    number of bytes to read into dataToRead array
 *
 *  @return              0 if successful, otherwise non-zero
 */
extern int8_t mcu_i2cTransfer(uint8_t busId, uint8_t sensorAddress,
                              uint8_t *dataToWrite, uint8_t writeLength,
                              uint8_t *dataToRead,  uint8_t readLength);





#endif