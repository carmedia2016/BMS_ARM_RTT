#ifndef INA226_CFG_H_
#define INA226_CFG_H_
//////////////////////////////////////////////////////////////////////////////////////
#ifdef __cplusplus
extern "C" {
#endif
    #include "rtdef.h"
    #include "stdint.h"
    //===配置寄存区--[0x4127]
    #define CONFIGURATION_REG                            0x00
    //===采样电阻上的压降---[0x00000],满量程是81.92mV,最小单位是2.5uV
    #define SHUNT_VOLTAGE_REG                            0x01
    //===总线电压---[0x00000],满量程是40.96V,最小单位是1.25mV
    #define BUS_VOLTAGE_REG                              0x02
    //===功率寄存器---[0x00000]
    #define POWER_REG                                    0x03
    //===电流寄存器---[0x00000]
    #define CURRENT_REG                                  0x04
    //===校准寄存器---[0x00000]
    #define CALIBRATION_REG                              0x05
    //===功能控制寄存器---[0x00000]
    #define MASK_ENABLE_REG                              0x06
    //===设置的报警阈值---[0x00000]
    #define ALERT_LIMIT_REG                              0x07
    //===制造商ID---[0x5449]
    #define MANUFACTURER_ID_REG                          0xFE
    //===设备ID---[0x2260]
    #define DIE_ID_REG                                   0xFF

 #define CFGBIT14VAL  (1<<14)
 
    //===配置平均转换的次数
    #define AVERAGING_MODE_MASK                           ~(7<<9)
    #define AVERAGING_MODE_1                               (0<<9)
    #define AVERAGING_MODE_4                               (1<<9)
    #define AVERAGING_MODE_16                              (2<<9)
    #define AVERAGING_MODE_64                              (3<<9)
    #define AVERAGING_MODE_128                             (4<<9)
    #define AVERAGING_MODE_256                             (5<<9)
    #define AVERAGING_MODE_512                             (6<<9)
    #define AVERAGING_MODE_1024                            (7<<9)

    //===配置总线电压转换的时间
    #define BUS_VOLTAGE_CONVERSIOM_TIME_MASK              ~(7<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_140_US             (0<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_204_US             (1<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_332_US             (2<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_588_US             (3<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_1100_US            (4<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_2116_US            (5<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_4156_US            (6<<6)
    #define BUS_VOLTAGE_CONVERSIOM_TIME_8244_US            (7<<6)

    //===配置采样电压转换的时间
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_MASK            ~(7<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_140_US           (0<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_204_US           (1<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_332_US           (2<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_588_US           (3<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_1100_US          (4<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_2116_US          (5<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_4156_US          (6<<3)
    #define SHUNT_VOLTAGE_CONVERSIOM_TIME_8244_US          (7<<3)

    //===配置操作模式
    #define OPERATING_MODE_MASK                           ~(7<<0)
    #define OPERATING_MODE_POWER_DOWN_1                    (0<<0)
    #define OPERATING_MODE_SHUNT_VOLTAGE_TRIG              (1<<0)
    #define OPERATING_MODE_BUS_VOLTAGE_TRIG                (2<<0)
    #define OPERATING_MODE_SHUNT_BUS_VOLTAGE_TRIG          (3<<0)
    #define OPERATING_MODE_POWER_DOWN_2                    (4<<0)
    #define OPERATING_MODE_SHUNT_VOLTAGE_CONT              (5<<0)
    #define OPERATING_MODE_BUS_VOLTAGE_CONT                (6<<0)
    #define OPERATING_MODE_SHUNT_BUS_VOLTAGE_CONT          (7<<0)

    //===总线电压量程每BIT对应的电压值，单位是毫伏
    #define INA226_RANG_BUS_VOLTAGE_MV_BIT                1.25f  //手册上是1.25
    //===采样电阻上电压量程每BIT对应的电压值，单位是微伏
    #define INA226_RANG_SHUNT_VOLTAGE_UV_BIT              2.8f  //手册上是2.5但实际测试不准确
    //===采样电阻的大小,单位是毫欧
    #define INA226_SAMPLE_RES_MR                          1
    //===INA226的电流最大采集量程，这个和校准寄存器有关
    #define INA226_RANG_CURRENT_MA_MAX                    15000
    //===INA226的电流量程每BIT对应电流值，单位是微安安
    #define INA226_RANG_CURRENT_UA_BIT_X1                (UINT16_T)( INA226_RANG_CURRENT_MA_MAX*1000/(1<<15))
    //===校准寄存器的值
    #define INA226_CALIB_REG_DEFAULT_X1                  (UINT16_T)( 5120*1000/(INA226_RANG_CURRENT_UA_BIT_X1*INA226_SAMPLE_RES_MR) )
    //===
    #define INA226_RANG_CURRENT_UA_BIT_X2                (UINT16_T)( INA226_RANG_CURRENT_UA_BIT_X1*2 )
    //===
    #define INA226_CALIB_REG_DEFAULT_X2                  (UINT16_T)( INA226_CALIB_REG_DEFAULT_X1*2 )

/*
 *  ======== INA226_State ========
 *  Initial configuration state for a INA226 sensor
 */
 
 
typedef struct INA226_State {
    uint16_t config;     //config_register
    uint16_t shuntvol ;  //shunt_voltage_register
    uint16_t busvolt;    //bus_voltage_register
    uint16_t power ;     //power_register
    uint16_t curr;       //current_register
    uint16_t calibration;//calibration_registerx
    uint16_t mask;       //mask_register
    uint16_t alert;      //alert_register
    uint16_t manufacturer;//Manufacturer ID_register
    uint16_t pwrlimit;    //Die ID Register_register

    uint8_t busId;   /* I2C bus id */
    uint8_t devAddr; /* Sensor's I2C address on the bus */

    uint16_t osWait; /* One shot conversion time (in ms)  */
} INA226_State;

/*
 *  ======== INA226_Handle ========
 *  First argument to all INA226 methods
 */
typedef INA226_State *INA226_Handle;


extern void INA226_Init(int n);
/*
 *  ======== INA226_writeReg ========
  * Write register
  */
extern void INA226_writeReg(INA226_Handle sensor, uint8_t regAddr, uint16_t value);
/*
 *  ======== INA226_readReg ========
 *  Read register
 */
extern uint64_t INA226_readReg(INA226_Handle sensor, uint8_t regAddr);

/*
 *  ======== INA226_getVSHUNT_mV ========
 *  Get VSHUNT value (mV)
 */
extern float INA226_getVSHUNT_mV(INA226_Handle sensor);

/*
 *  ======== INA226_getVBUS_V ========
 *  Get VBUS value (V)
 */
extern float INA226_getVBUS_V(INA226_Handle sensor);

extern uint32_t INA226_GetDieID(INA226_Handle sensor);
extern uint32_t INA226_GetManuID(INA226_Handle sensor);
    //////////////////////////////////////////////////////////////////////////////////////
#ifdef __cplusplus
}
#endif
//////////////////////////////////////////////////////////////////////////////////////
#endif /*INA226_CFG_H_ */