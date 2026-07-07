/*
  ******************************************************************************
  * @file    spi.h
  * @author  Angel_YY
  * @version V1.0.0
  * @date    2021
  * @brief   spi demo Header file.
  ******************************************************************************
*/

#ifndef __SPI_H__
#define __SPI_H__

#include "stdint.h"

#define SPIy          SPI1
#define SPIy_CLK      RCC_APB2_PERIPH_SPI1
#define SPIy_GPIO     GPIOA
#define SPIy_GPIO_CLK RCC_APB2_PERIPH_GPIOA
#define SPIy_PIN_SCK  GPIO_PIN_5
#define SPIy_PIN_MISO GPIO_PIN_6
#define SPIy_PIN_MOSI GPIO_PIN_7

#define SPIz          SPI2
#define SPIz_CLK      RCC_APB1_PERIPH_SPI2
#define SPIz_GPIO     GPIOB
#define SPIz_GPIO_CLK RCC_APB2_PERIPH_GPIOB
#define SPIz_PIN_SCK  GPIO_PIN_13
#define SPIz_PIN_MISO GPIO_PIN_14
#define SPIz_PIN_MOSI GPIO_PIN_15

/* Uncomment the line corresponding to the desired System clock (SYSCLK)
   frequency (after reset the HSI is used as SYSCLK source) */
//#define SYSCLK_HSI
//#define SYSCLK_HSE
#define SYSCLK_PLLHSI_FREQ_24MHz
//#define SYSCLK_PLLHSI_FREQ_36MHz
//#define SYSCLK_PLLHSI_FREQ_48MHz
//#define SYSCLK_PLLHSI_FREQ_56MHz
//#define SYSCLK_PLLHSI_FREQ_72MHz
//#define SYSCLK_PLLHSI_FREQ_96MHz
//#define SYSCLK_PLLHSE_FREQ_24MHz
//#define SYSCLK_PLLHSE_FREQ_36MHz
//#define SYSCLK_PLLHSE_FREQ_48MHz
//#define SYSCLK_PLLHSE_FREQ_56MHz
//#define SYSCLK_PLLHSE_FREQ_72MHz
//#define SYSCLK_PLLHSE_FREQ_96MHz
//#define SYSCLK_PLLHSE_FREQ_144MHz

int spi_all_master_init(void);

int InitFRAM(void);
int Fram_ReadData(unsigned short addr,unsigned char *pData,int len);
int Fram_WriteData(unsigned short addr,unsigned char * pData,int len);

int InitLTC68xx(void);
void cs_high(int n);
void cs_low(int n);
void delay_u(uint16_t micro);
void delay_m(uint16_t milli);
uint8_t spi_read_byte(uint8_t tx_dat);
void spi_write_array(uint8_t len, // Option: Number of bytes to be written on the SPI port
                     uint8_t data[] //Array of bytes to be written on the SPI port
                    );
void spi_write_read(uint8_t tx_Data[],//array of data to be written on SPI port
                    uint8_t tx_len, //length of the tx data arry
                    uint8_t *rx_data,//Input: array that will store the data read by the SPI port
                    uint8_t rx_len //Option: number of bytes to be read from the SPI port
                   );
#endif