#ifndef __BAT_H__
#define __BAT_H__

#include "BMSSOXLib.h"


/* BMS超限预警标记变量,每个bit标记一种超限，最多标记32类
 * 变量bit位示意图
 * [31][30][29][28][27][26][25][24] // 预留
 * [23][22][21][20][19][18][17][16] // 总体预警
 * [15][14][13][12][11][10][09][08] // 单体预警
 * [07][06][05][04][03][02][01][00] // 预留
 *
 * 23：1为总电压过压，0为不过压
 * 22：1为总电压欠压，0为不欠压
 * 21：1为总电流充电过流，0为不过流
 * 20：1为总电流放电过流，0为不过流
 *
 * 15：1为单体过压，0为不过压
 * 14：1为单体欠压，0为不欠压
 * 13：1为压差过大，
 * 12：1为单体温度过高，
 * 11：1为单体温度过低，
 * 10：1为温差过大，
*/


/* 电池包各个物理参数的预警参数 */
typedef struct Packet_Alarm_Val_t{
    float fCellVoltH;              /* 单体电压过高预警值 */
    float fCellVoltL;              /* 单体电压过低预警值 */
    float fCellVoltDiff;           /* 单体压差过高预警值 */
    float fPackVoltH;              /* 总体电压过高预警值 */
    float fPackVoltL;              /* 总体电压过低预警值 */
    float fPackDisCurrH;           /* 总体放电电流过高预警值 */
    float fPackCharCurrH;          /* 总体充电电流过高预警值 */
    int iCellTempH;                /* 单体温度过高预警值 */
    int iCellTempL;                /* 单体温度过低预警值 */
    int iCellTempDiff;             /* 单体温差过高预警值 */
}Packet_Alarm_Val_t;

#define SOCSTURCTLONG       11        /* 结构体的长度，也就是OCV结构体中的数据量 */
#define TIMCYCLE            20        /* 定时器中断周期，单位毫秒 */
#define UARTTIMEOUTCNT      5         /* 定义串口中断超时计数，也就是连续20*5=100ms没有接收到串口数据，视为一帧数据完成 */
#define TOTAL_IC  1                   /* !<number of ICs in the daisy chain */
#define DEFAULT_VOLT_LOW_LIMIT_WARNING   3000  /* 欠压值，用户根据所使用的电芯参数进行更改 */
#define DEFAULT_VOLT_HIGH_LIMIT_WARNING  4200  /* 过压值，用户根据所使用的电芯参数进行更改  */

/* 电池组的定义 */
#define CELLNUMONEBAT        12        /* 一个电池组中单体电芯的数量，默认设置，不可更改 */
#define TEMPNUMONEBAT        5         /* 一个电池组中温度传感器数量，默认设置，不可更改 */
#define BATTNUMONPACK        TOTAL_IC  /* 一个电池包中电池组的数量，默认设置，不可更改 */
#define CELLAVGVOLT          3.6f      /* 定义电芯的平均电压值 ，用户根据所使用的电芯参数进行更改*/

extern Packet_Alarm_Val_t stAlarm;
extern float T_StopState_OCV_TableF32[SOCSTURCTLONG];


#endif  //__BAT_H__