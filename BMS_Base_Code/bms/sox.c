/**********************************************************************************************************
                                电池管理系统BMS
 * @文件     sox.c
 * @说明     系统入口，相当于操作系统层
 * @版本     V1.0
 * @作者     Angel_YY
 * @网站     www.boliantongxun.com
 * @日期     2018.08
**********************************************************************************************************/
/*
 * 卡尔曼滤波算法占用20KB； RTOS占用20K
 * */

/* STDlib includes. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <rtthread.h>

#include "arm_math.h"
#include "sox.h"
#include "bms.h"
#include "BMSSOXLib.h"
#include "fram.h"
#include "pcf8563_iic.h"
#include "spi.h"

////////////////////////- 宏定义 -/////////////////////////
#define M_VER  2               /* 主版本号 */
#define S_VER  96              /* 子版本号 */

#define DEBUGLEVEL 1           /* 调试信息输出级别，定义为0，标准模式，定义为1，调试模式 */
////////////////////////- 宏定义结束 -/////////////////////////


////////////////////////- 全局变量定义 -/////////////////////////
float SOC_TIMESTEP   = 20;                         /* 定义电流积分的周期，单位为ms，这里是20ms */
/* 定义一个数字，每一秒的计时次数 */
int iTimeCntOfSecond = 100;
/* 定义一个数字，电流为0后静置多少秒后更新SOC值 */
int iStaticCnt  = 60;//* 60 * 24;/* 相当于24小时 */   //240;             /* 4分钟×60秒/分钟 = 240秒 */

/* 对于需要输出显示的各种变量，可以考虑如下方法 */
/* 定义一个要输出数据的结构体 */
/* 在一个任务中定期更新这个结构体中的数据 */
/* 在需要输出的时候(串口，CAN等等)，直接从这个全局结构体获取数据即可 */

float fMyWei1,fMyWei2,fMyWei3;
int iK0Stat = 0;
float fR0_Ratio = 0.6f;            /* 定义一个系数，用来控制R0的计算值大小 */
int iUpdateRFlag = 0;
/* 硬件驱动变量 */
unsigned char UartRecvBuf[10];               /* 串口接收缓冲区 */
int lpit0_ch0_flag_counter = 0;              /* 定时中断的中断次数计数，用于不同次数做不同的工作 */
unsigned char ucWriteBuf[16];

int iCurrZeroDelay                 = 0;      /* 电流变0后计时变量 */

const unsigned long ulValueToSend = 100UL;   /* 定义一个数值 */
unsigned long ulValueToSendADC;              /* 定义一个数值 */
float g_fRxVal=0.0f;
/* 总电流滤波参数和变量 */
#define PACKETCURRDATALEN  16                /* 32//4    //电池包电流滤波数据长度 */
extern float iPacketCurrData[PACKETCURRDATALEN];
extern SmoothingFilterData sfPackCurr;
/* 总电压滤波的参数和变量 */
#define PACKETVOLTDATALEN  16                /* 32    //电池包电压滤波数据长度 */
extern float iPacketVoltData[PACKETVOLTDATALEN];
extern SmoothingFilterData sfPackVolt;
/* 单体电压采集的带权重的基准电压值(wei)滤波参数和变量，一步采用三个值选取中值，二步采用32个值平均滤波 */
#define CELLMFDATALEN  3
#define CELLSFDATALEN  8                     /* 32  //128 */
extern float iCellMFData[CELLMFDATALEN];
extern float iCellSFData[CELLSFDATALEN];
extern SmoothingFilterData sfCell;
extern MedianFilterData mfCell;
/* 定义Rx滤波所使用的结构体变量 */
RxFilter rfMFL;

unsigned char CommRecvBuff[10];
unsigned int  CommRecvCnt = 0;


int SOC_S            = 4;                          /* 状态变量的维度 */
int SOC_M            = 1;                          /* 测量变量的维度 */
int SOC_V            = 1;                          /* 过程噪声的维度 */
int SOC_N            = 1;                          /* 测量噪声的维度 */
int SOC_STATE_SOC    = 0;                          /* 状态变量序号(SOC值)序号 */
int SOC_STATE_UR1    = 1;                          /* UR1，极化内阻1的端电压值序号 */
int SOC_STATE_UR2    = 2;                          /* UR2，极化内阻2的端电压值序号 */
int SOC_STATE_UR0    = 3;                          /* UR0，欧姆内阻的端电压值序号 */
int SOC_NOISE_UR2    = 0;                          /* 极化内阻R2端电压的噪声序号 */

int iR0Update  = 0; /* R0更新一次这个时间更新一次。读取EEPROM中保存的上一次更新R0的时间并转换为秒数 */
int iRtcSecond = 0; /* RTC计时的秒数//RTC时间每一秒更新一次。这个需要在每一秒读取RTC时钟并更新 */

int iNewR0    = 0;
int iNewU     = 0;
int iCurrOfR0 = 0;
int iChR0     = 0;
int iChR1     = 0;
int iChR2     = 0;
int iDChR0    = 0;
int iDChR1    = 0;
int iDChR2    = 0;
int iFlagOfSave=0;
char cR0_Avg_List = 0;
char cR0_Avg_Clear = 0;
int testi=5;

float s_K0_CH_P_lmt  = 0.002f;                 /* K0充电时卡尔曼滤波正向限制值 */
float s_K0_CH_N_lmt  =-0.002f;                 /* K0充电时卡尔曼滤波负向限制值 */
float s_K0_DCH_P_lmt = 0.000002f;              /* K0放电时卡尔曼滤波正向限制值 */
float s_K0_DCH_N_lmt =-0.000002f;              /* K0放电时卡尔曼滤波负向限制值 */

/* 定义调用库函数时需要传递参数的结构体变量 */

struct sopinit Sopi;
struct sopprocess Sopp;
struct socinit Soci;
struct socprocess Socp;
struct socupdate Socu;
struct uprx Uprx;

SocUkfStruct_t  SocUkfData;
////////////////////////- 全局变量定义结束 -/////////////////////////


////////////////////////- 中断函数实现 -/////////////////////////
/*  定时中断：电流，电压的采集，因为要绝对的实时，所以放在定时中断中操作 */
/* 这里设置的位10ms一个中断周期 */
/**********************************************************************************************************
*函 数 名: LPIT0_Ch0_IRQHandler
*功能说明: 时间周期中断处理函数，定时器每10ms中断一次，此函数就会被调用一次
*形    参: 无
*返 回 值: 无
**********************************************************************************************************/
void LPIT0_Ch0_IRQHandler() {
    
    lpit0_ch0_flag_counter++;    /* 对于中断调用次数计数 */

    /* 在这里根据中断计数来计时，每一个中断计数间隔为10ms */
    if((iCurrTimeCnt>0)&&(iCurrTimeCnt<2000000000))/* 如果计时变量值大于0说明已经开启计时开关，在这里开始计时即可，考虑数据溢出*/
    {
        iCurrTimeCnt++;/* 计时变量自增 */
    }

    if(iCurrZeroDelay>0)
    {
        iCurrZeroDelay++;
        if(iCurrZeroDelay/iTimeCntOfSecond>MAXDELAYTIME)
        {
            iCurrZeroDelay = 0;
        }
    }

    /* 在这里对SOC更新计时变量自增，需要对计时变量考虑变量范围溢出问题 */
    /* iUpdateSocTimeCnt本身是否大于0作为自增的一个开关，如果该变量设置为0(在其他地方)，这里就会关闭自增，如果设置为1，这里开启自增 */
    if((iUpdateSocTimeCnt>0)&&(iUpdateSocTimeCnt<2000000000))
    {
        iUpdateSocTimeCnt++;
    }
    if(lpit0_ch0_flag_counter == 2000000000) /* 对计数变量越界做处理 */
    {
        g_CurrOffsetFlag=1;   /* 如果计数溢出一次，这里变量赋值 */
        lpit0_ch0_flag_counter = 4;
    }
    ulValueToSendADC = lpit0_ch0_flag_counter;
}

/**********************************************************************************************************
*函 数 名: InitTimeE
*功能说明: 初始化时间参数
*形    参: float fR1,float fR2 ，两个R的值
*返 回 值: 无
**********************************************************************************************************/
int InitTimeE(float fR1,float fR2) {

    float tempval,tempa;
    float dtemp;

    /* 在初始化函数中计算一次e^(-dt/(r1c1)) */
    tempval = SOC_TIMESTEP;          /* 采样周期为20ms */
    tempval = tempval/1000.0f;       /* 转换为秒为单位的值 */
    tempa   = fR1 * fSOC_C1_VALUE;   /* 计算R1乘以C1的值 */

    dtemp = tempval/tempa;           /* 计算dt/(r1c1) */
    dtemp = -dtemp;                  /* 修正负号 */
    e_dtr1c1val = exp(dtemp);        /* 这里得到一个接近1的数值，约为0.999829352  0.999984384 */
    /* 在初始化函数中计算一次e^(- dt/(r2c2)) */ 
    tempa   = fR2 * fSOC_C2_VALUE;   /* 计算R1乘以C1的值 */
    dtemp = tempval/tempa;           /* 计算dt/(r1c1) */
    dtemp = -dtemp;                  /* 修正负号 */
    e_dtr2c2val = exp(dtemp);        /* 这里得到一个接近1的数值，约为0.999937475  0.999984384 */

    return 0;
}

int UpdateRx(float fR0,float fR1,float fR2) {

    fSOC_R0_VALUE = fR0;
    fSOC_R1_VALUE = fR1;
    fSOC_R2_VALUE = fR2;

    InitTimeE(fSOC_R1_VALUE,fSOC_R2_VALUE);  /* 初始化时间常数，把新的R1和R2更新到时间常数中 */
    return 0;
}

/**********************************************************************************************************
*函 数 名: SocUkfUpdateU1U2
*功能说明: 根据给定的U1,U2值更新UKF算法
*形    参: 给定的U1，u2值
*返 回 值: 无
**********************************************************************************************************/
void SocUkfUpdateU0U1U2(float fu0,float fu1,float fu2) {

    SocUkfData.x[SOC_STATE_UR1] = fu1;
    SocUkfData.x[SOC_STATE_UR2] = fu2;
    SocUkfData.x[SOC_STATE_UR0] = fu0;
}

////////////////////////- 中断函数实现结束 -/////////////////////////

void InitGlobalVariable(void){              /*初始化全局变量 */

    float tempval,tempa;
    float dtemp;

    fR0New    = 0.024f;                     /* 新电池的内阻值(fSOC_R1_VALUE + fSOC_R2_VALUE) */
    fR0EolBit = 2.0f;                       /* 电池寿命终结时的内阻与新电池内阻的比值(2.0f) */
    fR0Eol    = fR0New * fR0EolBit;         /* 电池寿命终结时的内阻(fR0New * fR0EolBit) */
    fQBit     = 0.8f;                       /* 电池寿命终结时的可用容量与新电池可用容量的比值(0.8f) */
    fQEol     = fSOC_Q * fQBit;             /* 电池寿命终结时的可用容量(fSOC_Q * fQBit) */

    /* 在初始化函数中计算一次e^(-dt/(r1c1)) */
    tempval = SOC_TIMESTEP;                 /* 采样周期为20ms */
    tempval = tempval/1000.0f;              /* 转换为秒为单位的值 */
    tempa   = fSOC_R1_VALUE * fSOC_C1_VALUE;          /* 计算R1乘以C1的值 */
    dtemp   = tempval/tempa;                /* 计算dt/(r1c1) */
    dtemp   = -dtemp;                       /* 修正负号 */
    e_dtr1c1val = exp(dtemp);               /* 这里得到一个接近1的数值，约为0.999829352  0.999984384 */
    /* 在初始化函数中计算一次e^(- dt/(r2c2)) */
    tempa   = fSOC_R2_VALUE * fSOC_C2_VALUE;/* 计算R1乘以C1的值 */
    dtemp   = tempval/tempa;                /* 计算dt/(r1c1) */
    dtemp   = -dtemp;                       /* 修正负号 */
    e_dtr2c2val = exp(dtemp);               /* 这里得到一个接近1的数值，约为0.999937475  0.999984384 */

    /* 初始化测量更新函数所需数据 */
    MeasData.getCellV       = Get_CellV_FromSoc_f32;
    MeasData.s_fsocval      = &fsocval;
    MeasData.s_iK0Stat      = &iK0Stat;
    MeasData.s_g_PackState  = &g_PackState;
    MeasData.s_g_WeighCellV = &g_WeighCellV;
    MeasData.s_iCurrStat    = &iCurrStat;
    MeasData.s_K0_CH_P_lmt  = &s_K0_CH_P_lmt;
    MeasData.s_K0_CH_N_lmt  = &s_K0_CH_N_lmt;
    MeasData.s_K0_DCH_P_lmt = &s_K0_DCH_P_lmt;
    MeasData.s_K0_DCH_N_lmt = &s_K0_DCH_N_lmt;

    /* 初始化时间更新函数所需数据 */
    TimeData.iCurrStat            = &iCurrStat;
    TimeData.g_PackState          = &g_PackState;
    TimeData.UN_CHARGE_RITE       = UNCHARGERITE;
    TimeData.CHARGE_RITE          = CHARGERITE;
    TimeData.BattQAs              = &BattQAs;
    TimeData.fLambda              = &fLambda;
    TimeData.g_PackAhCnt_AS       = &g_PackAhCnt_AS;
    TimeData.g_PacketDisChargeCnt = &g_PacketDisChargeCnt;
    TimeData.g_PackCharge_AS      = &g_PackCharge_AS;
    TimeData.g_PacketChargeCnt    = &g_PacketChargeCnt;
    TimeData.e_dtr1c1val          = &e_dtr1c1val;
    TimeData.e_dtr2c2val          = &e_dtr2c2val;
    TimeData.fSOC_R1_VALUE        = &fSOC_R1_VALUE;
    TimeData.fSOC_R2_VALUE        = &fSOC_R2_VALUE;
    TimeData.fSOC_R0_VALUE        = &fSOC_R0_VALUE;

    /* 初始化SOH更新函数所需数据 */
    SohData.iCURRTIMES            = CURRTIMES;
    SohData.fCurrU0               = &fCurrU0;
    SohData.fCurrU1               = &fCurrU1;
    SohData.fCurrU2               = &fCurrU2;
    SohData.fSOC_Q                = &fSOC_Q;
    SohData.fWeiAndUxSOC          = &fWeiAndUxSOC;
    SohData.g_PacketDisChargeCnt  = &g_PacketDisChargeCnt;
    SohData.g_WeighCellV          = &g_WeighCellV;
    SohData.g_fR0AvgVal           = &g_fR0AvgVal;
    SohData.g_fR0CntVal           = &g_fR0CntVal;
    SohData.g_fR0CurrVal          = &g_fR0CurrVal;
    SohData.g_fRxFilter           = &g_fRxFilter;
    SohData.g_iR0AvgUpdataFlag    = &g_iR0AvgUpdataFlag;
    SohData.g_iR0CntNum           = &g_iR0CntNum;
    SohData.u16R0_Avg_Cnt         = &u16R0_Avg_Cnt;

    Sopi.BattQAs                  = &BattQAs;
    Sopi.e_dtr1c1val              = &e_dtr1c1val;
    Sopi.e_dtr2c2val              = &e_dtr2c2val;
    Sopi.fSopDt                   = &fSopDt;
    Sopi.g_fE1PowerL              = &g_fE1PowerL;
    Sopi.g_fE2PowerL              = &g_fE2PowerL;
    Sopi.g_fL                     = &g_fL;
    Sopi.g_fNiLdTCmax             = &g_fNiLdTCmax;
    Sopi.g_fOneSubE1              = &g_fOneSubE1;
    Sopi.g_fOneSubE2              = &g_fOneSubE2;
    Sopi.g_fSumE1PowerJ           = &g_fSumE1PowerJ;
    Sopi.g_fSumE2PowerJ           = &g_fSumE2PowerJ;
    Sopi.SOC_TIMESTEP             = &SOC_TIMESTEP;

    Sopp.BattQAs                  = &BattQAs;
    Sopp.fCurrSOC                 = &fCurrSOC;
    Sopp.fCurrU1                  = &fCurrU1;
    Sopp.fCurrU2                  = &fCurrU2;
    Sopp.fEtaChg                  = &fEtaChg;
    Sopp.fEtaDis                  = &fEtaDis;
    Sopp.fLambda                  = &fLambda;
    Sopp.fLastChgMaxI             = &fLastChgMaxI;
    Sopp.fLastDisMaxI             = &fLastDisMaxI;
    Sopp.fSocChgMaxI              = &fSocChgMaxI;
    Sopp.fSocDisMaxI              = &fSocDisMaxI;
    Sopp.fSOC_R0_VALUE            = &fSOC_R0_VALUE;
    Sopp.fSOC_R1_VALUE            = &fSOC_R1_VALUE;
    Sopp.fSOC_R2_VALUE            = &fSOC_R2_VALUE;
    Sopp.fSOPChg                  = &fSOPChg;
    Sopp.fSOPDis                  = &fSOPDis;
    Sopp.fSopImaxChg              = &fSopImaxChg;
    Sopp.fSopImaxDch              = &fSopImaxDch;
    Sopp.fSopPchg                 = &fSopPchg;
    Sopp.fSopPdch                 = &fSopPdch;
    Sopp.fSopSoCmax               = &fSopSoCmax;
    Sopp.fSopSoCmin               = &fSopSoCmin;
    Sopp.fSopUmax                 = &fSopUmax;
    Sopp.fSopUmin                 = &fSopUmin;
    Sopp.fVoltChgMaxI             = &fVoltChgMaxI;
    Sopp.fVoltDisMaxI             = &fVoltDisMaxI;
    Sopp.getCellV                 = Get_CellV_FromSoc_f32;
    Sopp.g_fE1PowerL              = &g_fE1PowerL;
    Sopp.g_fE2PowerL              = &g_fE2PowerL;
    Sopp.g_fL                     = &g_fL;
    Sopp.g_fNiLdTCmax             = &g_fNiLdTCmax;
    Sopp.g_fOneSubE1              = &g_fOneSubE1;
    Sopp.g_fOneSubE2              = &g_fOneSubE2;
    Sopp.g_fSumE1PowerJ           = &g_fSumE1PowerJ;
    Sopp.g_fSumE2PowerJ           = &g_fSumE2PowerJ;
    Sopp.g_WeighCellV             = &g_WeighCellV;
    Sopp.SOC_TIMESTEP             = &SOC_TIMESTEP;

    Soci.BattQAs                  = &BattQAs;
    Soci.fDeltTime                = &fDeltTime;
    Soci.fSocQCurrVal_2           = &fSocQCurrVal_2;
    Soci.fSocQCurrVal_3           = &fSocQCurrVal_3;
    Soci.fSocQCurrVal_4           = &fSocQCurrVal_4;
    Soci.fSOC_Q                   = &fSOC_Q;
    Soci.SocUkfData               = &SocUkfData;
    Soci.SOC_M                    = &SOC_M;
    Soci.SOC_N                    = &SOC_N;
    Soci.SOC_S                    = &SOC_S;
    Soci.SOC_STATE_UR0            = &SOC_STATE_UR0;
    Soci.SOC_STATE_UR1            = &SOC_STATE_UR1;
    Soci.SOC_STATE_UR2            = &SOC_STATE_UR2;
    Soci.SOC_TIMESTEP             = &SOC_TIMESTEP;
    Soci.SOC_V                    = &SOC_V;

    Socp.fCurrSOC                 = &fCurrSOC;
    Socp.fCurrU0                  = &fCurrU0;
    Socp.fCurrU1                  = &fCurrU1;
    Socp.fCurrU2                  = &fCurrU2;
    Socp.fSOC_Step2_NOISE         = &fSOC_Step2_NOISE;
    Socp.g_PacketInmR             = &g_PacketInmR;
    Socp.g_WeighCellV             = &g_WeighCellV;
    Socp.MeasData                 = &MeasData;
    Socp.SocUkfData               = &SocUkfData;
    Socp.SOC_TIMESTEP             = &SOC_TIMESTEP;
    Socp.TimeData                 = &TimeData;

    Socu.fSocQDefVal_1            = &fSocQDefVal_1;
    Socu.fSocQDefVal_2            = &fSocQDefVal_2;
    Socu.fSocQDefVal_3            = &fSocQDefVal_3;
    Socu.fSocQDefVal_4            = &fSocQDefVal_4;
    Socu.fSOC_Step1_NOISE         = &fSOC_Step1_NOISE;
    Socu.SocUkfData               = &SocUkfData;
    Socu.SOC_NOISE_UR2            = &SOC_NOISE_UR2;
    Socu.SOC_S                    = &SOC_S;
    Socu.SOC_STATE_SOC            = &SOC_STATE_SOC;
    Socu.SOC_STATE_UR0            = &SOC_STATE_UR0;
    Socu.SOC_STATE_UR1            = &SOC_STATE_UR1;
    Socu.SOC_STATE_UR2            = &SOC_STATE_UR2;
    Socu.SOC_V                    = &SOC_V;

    Uprx.fR0Eol                   = &fR0Eol;
    Uprx.fR0EolBit                = &fR0EolBit;
    Uprx.fR0New                   = &fR0New;
    Uprx.fSOC_R0_VALUE            = &fSOC_R0_VALUE;
    Uprx.fSOC_R1_VALUE            = &fSOC_R1_VALUE;
    Uprx.fSOC_R2_VALUE            = &fSOC_R2_VALUE;
    Uprx.Get_SOC_FromCellV_f32    = &Get_SOC_FromCellV_f32;
    Uprx.g_fMaxWeiVal             = &g_fMaxWeiVal;
    Uprx.g_originalCurr           = &g_smoothCurr;/* &g_originalCurr; */
    Uprx.g_PacketEvgTem           = &g_PacketEvgTem;
    Uprx.g_PacketVoltV            = &g_PacketVoltV;
    Uprx.g_PackState              = &g_PackState;
    Uprx.g_Soc                    = &g_Soc;
    Uprx.g_Soh                    = &g_Soh;
    Uprx.g_WeighCellV             = &g_WeighCellV;
    Uprx.iCurrStat                = &iCurrStat;
    Uprx.iCurrTimeCnt             = &iCurrTimeCnt;
    Uprx.iCurrZeroDelay           = &iCurrZeroDelay;
    Uprx.iR0Update                = &iR0Update;
    Uprx.iRtcSecond               = &iRtcSecond;
    Uprx.iUpdateSocTimeCnt        = &iUpdateSocTimeCnt;
    Uprx.Socu                     = &Socu;
    Uprx.SocUkfUpdateU0U1U2       = &SocUkfUpdateU0U1U2;
    Uprx.UpdateRx                 = &UpdateRx;
    Uprx.iUpdateRFlag             = &iUpdateRFlag;
    Uprx.g_FirstWei               = &g_FirstWei;
    Uprx.lastCurrVal              = &lastCurrVal;
    Uprx.g_SecondPackV            = &g_SecondPackV;
    Uprx.g_SecondWei              = &g_SecondWei;
    Uprx.g_SecondWeiMax           = &g_SecondWeiMax;
    Uprx.g_ThirPackV              = &g_ThirPackV;
    Uprx.g_ThirWei                = &g_ThirWei;
    Uprx.g_ThirWeiMax             = &g_ThirWeiMax;
    Uprx.fChargeR0                = &fChargeR0;
    Uprx.updateR0                 = &updateR0;
    Uprx.s_iK0Stat                = &iK0Stat;
    /*Uprx.ucWriteBuf               = &ucWriteBuf; */
    Uprx.SOEInit                  = &SOEInit;
    Uprx.Get_CellV_FromSoc_f32    = &Get_CellV_FromSoc_f32;
    Uprx.g_SOEVal                 = &g_SOEVal;
    Uprx.iNewR0                   = &iNewR0;
    Uprx.iNewU                    = &iNewU;
    Uprx.iCurrOfR0                = &iCurrOfR0;
    Uprx.iChR0                    = &iChR0;
    Uprx.iChR1                    = &iChR1;
    Uprx.iChR2                    = &iChR2;
    Uprx.iDChR0                   = &iDChR0;
    Uprx.iDChR1                   = &iDChR1;
    Uprx.iDChR2                   = &iDChR2;
    Uprx.prfMFL                   = &rfMFL;
    /* Uprx.iUpdateRFlag             = &iFlagOfSave; */
}
////////////////////////- 初始化函数实现 -/////////////////////////
/* 计算结构体中的数据，获取最高温度，最低温度，最高电压，最低电压 */
/**********************************************************************************************************
*函 数 名: SyncData
*功能说明: 处理从6811读取回来的单体电压和单体温度数据。
*形    参: 无
*返 回 值: 无
**********************************************************************************************************/

void SyncData(Packet_t * pMyPacket) {

    float  l_WeighCellV;

    fMyWei1 = pMyPacket->usEvgCellV;
    fMyWei2 = (pMyPacket->usEvgCellV*BATTNUMONPACK*CELLNUMONEBAT - pMyPacket->usMaxCellV - pMyPacket->usMinCellV)/(BATTNUMONPACK*CELLNUMONEBAT-2);

    /* 把计算得到的结果同步到主控算法当中 */
    g_PacketMaxTem = pMyPacket->ucMaxCellT;    /* 电池包的最高温度，单位摄氏度 */
    g_PacketMinTem = pMyPacket->ucMinCellT;    /* 电池包的最低温度，单位摄氏度 */
    g_PacketEvgTem = pMyPacket->ucEvgCellT;    /* 电池包的平均温度，单位摄氏度 */
    g_MinCellV     = pMyPacket->usMinCellV;    /* 电池包最低单体电压 */
    g_MaxCellV     = pMyPacket->usMaxCellV;    /* 电池包的最高单体电压 */
    g_AvgCellV     = pMyPacket->usEvgCellV;    /* 电池包的平均单体电压 */


    
    l_WeighCellV = fMyWei2;//g_AvgCellV;  
    g_fMaxWeiVal = fMyWei2;//g_AvgCellV; 


    /* 对于单体权重电压进行范围限制 */
    l_WeighCellV = value_limiter_f32(l_WeighCellV,0.0f,4.5f);

    /* 获取单体最高电压和最低电压的位置信息 */
    g_MaxCellLocal = pMyPacket->ucMaxVLocal;    /* 最高电压电芯所在位置 */
    g_MinCellLocal = pMyPacket->ucMinVLocal;    /* 最低电压电芯所在位置 */

    /* 在这里进行滤波  先三选一滤波，后32个值平均滤波 */
    mfCell.iThisValue = l_WeighCellV;
    Median_Smoothing_Filter_f32(&sfCell,&mfCell);

    /* 滤波完成后会得到滤波结果，此时判断一下滤波结果是否准备好了 */
    if((unsigned short)sfCell.iDataIsFull == 0)  /* 注意，这里必须判断，否则在电压查询SOC时会造成永远SOC为0的问题 */
    {
        g_WeighCellV = l_WeighCellV;            /* 如果滤波值还没有准备好，那么使用当前本次的wei值 */
    }else
    {
        g_WeighCellV = sfCell.iRetVal;
    }

    /* 对于单体权重电压进行范围限制 */
    g_WeighCellV = value_limiter_f32(g_WeighCellV,g_MinCellV,g_MaxCellV);
    g_WeighCellV = l_WeighCellV;

}

/**********************************************************************************************************
*函 数 名: rtos_init
*功能说明: 操作系统调用之前的系统初始化函数，主要用来初始化系统的一些硬件和算法
*形    参: 无
*返 回 值: 无
**********************************************************************************************************/
void Sox_Init(void)
{
    unsigned char sendbuf[80];

    /*  ============ 测试  ============ */

    SetDataChar(E_MVER,(char)(M_VER));
    SetDataChar(E_SVER,(char)(S_VER));

   /*  ============ 测试 结束 ============ */

    sprintf((char *)sendbuf, "\r\n********SYS_Start********\r\nSoftware Version:%.d.%02d\r\n",M_VER,S_VER);//
    rt_kprintf((char*)sendbuf);

    char Mmm[4] = "Jan";
    int i_year = 0,i_day = 0,i_month = 0;
    sscanf(__DATE__, "%3s %d %d", Mmm, &i_day, &i_year);
    if(!strcmp(Mmm,"Jan")){ i_month = 1;}
    else if(!strcmp(Mmm,"Feb")){ i_month = 2;}
    else if(!strcmp(Mmm,"Mar")){ i_month = 3;}
    else if(!strcmp(Mmm,"Apr")){ i_month = 4;}
    else if(!strcmp(Mmm,"May")){ i_month = 5;}
    else if(!strcmp(Mmm,"Jun")){ i_month = 6;}
    else if(!strcmp(Mmm,"Jul")){ i_month = 7;}
    else if(!strcmp(Mmm,"Aug")){ i_month = 8;}
    else if(!strcmp(Mmm,"Sep")){ i_month = 9;}
    else if(!strcmp(Mmm,"Oct")){ i_month = 10;}
    else if(!strcmp(Mmm,"Nov")){ i_month = 11;}
    else if(!strcmp(Mmm,"Dec")){ i_month = 12;}
    else{i_month = 0;}
    sprintf((char *)sendbuf, "Compile Time:[%02d-%02d-%02d %s]\r\n",i_year,i_month,i_day,__TIME__);/* 显示编译日期和时间信息 */
    rt_kprintf((char*)sendbuf);

    invalid_Q = fSOC_Q * invalid_ratio ;

    InitFilterData();       /* 初始化滤波结构体 */

    InitGlobalVariable();   /* 初始化全局变量 */
    FramToRam();

    SocUkfInit(g_Soc, &Soci,&Socu);        /* 初始化SOC算法 */
    //SohUkfInit();                        /* 初始化SOH算法 */
    SopInit(&Sopi);                        /* 初始化SOP算法 */
}

////////////////////////- 初始化函数实现结束 -/////////////////////////



/**********************************************************************************************************
*函 数 名: ADCTask
*功能说明: RTOS的ADC转换任务实现函数
*形    参: pvParameters 传递给任务的参数，通常没有用到
*返 回 值: 无
**********************************************************************************************************/
//long lastCurr=0,CmAmS=0,CmAS=0;
int iNewR0Flag=0;
void SyncPackData(float fPackCurr,float fPackVolt) 
{

    g_fPackCurrA = fPackCurr;
    g_fPackVoltV = fPackVolt;

    if(g_fPackCurrA>0){
        g_PackState=1;
    }else{
        g_PackState=0;
    }
    /* 在这里做总电压滤波算法 517 */
    sfPackVolt.iThisValue = fPackVolt;/* 把总电压从毫伏单位转换到v为单位,送入滤波器 */
    Smoothing_Filter_f32(&sfPackVolt);             /* 使用滑动滤波对总电压进行滤波 */


    g_PacketVoltV = sfPackVolt.iRetVal;          /* 把滤波结果赋值给全局总电压变量 */
    fMyWei3 = g_PacketVoltV/(BATTNUMONPACK*CELLNUMONEBAT);
    /* 把总电压值更新到数据交换区中 */
    SetDataFloat(E_PACKV,g_PacketVoltV);

    
    
    if((fPackCurr > stAlarm.fPackDisCurrH)||(fPackCurr < stAlarm.fPackCharCurrH))/* 如果采集到的电流过大或者过小 */
    {
        uDataOverFlag|=(int)1<<20;
    }


    /* 保留原始电流数据 */
    g_originalCurr = fPackCurr;    /* ①完成原始电流保存，浮点，单位A----这个电流原始值是后面其他所有有关电流滤波或者应用的基础数据 */
    g_originalCurr = value_limiter_f32(g_originalCurr,-50,50);   /* 对电流进行限制 */

    /* 电流滤波517 */
    sfPackCurr.iThisValue = g_originalCurr;      /* 电流使用原始数据 */
    Smoothing_Filter_f32(&sfPackCurr);
    g_smoothCurr =  sfPackCurr.iRetVal;          /*  ②完成滑动滤波电流保存----这个滤波结果目前没有被使用 */

    if(fabsf(g_smoothCurr)<0.085f)               /* 滤波后的电流如果小于一定值(这里为85mA),认定为电流为0 */
    {
        g_smoothCurr = 0.0f;
    }


    iRtcSecond = PCF8563_GetSecondFromDateTime(ucRTC);   /* RTC时间每一秒更新一次 */
    iR0Update  = PCF8563_GetSecondFromDateTime(ucR0Time);/* R0更新一次这个时间更新一次 */


    if(UpdateR0R1R2(g_smoothCurr,&Uprx,iTimeCntOfSecond,iStaticCnt,&iFlagOfSave))    // ⑤这里使用滑动平均电流滤波，如果使用原始值，可能造成突然一次采集电流为0，导致重新计算R0 */
    {
        iNewR0Flag=1;
        /* 写入FRAM */
        ucWriteBuf[0] = ((int)(g_Soc*1000))>>8;
        ucWriteBuf[1] = (int)(g_Soc*1000);
        ucWriteBuf[2] = iNewR0>>8;
        ucWriteBuf[3] = iNewR0;
        ucWriteBuf[4] = iNewU>>8;
        ucWriteBuf[5] = iNewU;
        ucWriteBuf[6] = iCurrOfR0>>16;
        ucWriteBuf[7] = iCurrOfR0>>8;
        ucWriteBuf[8] = iCurrOfR0;

        ucWriteBuf[9] = g_PacketEvgTem ;
        Fram_WriteData(SAVEDATAP,ucWriteBuf,8);
        ucWriteBuf[10] = ucRTC[0];  /* 秒 */
        ucWriteBuf[11] = ucRTC[1];  /* 分 */
        ucWriteBuf[12] = ucRTC[2];  /* 时 */
        ucWriteBuf[13] = ucRTC[3];  /* 日 */
        ucWriteBuf[14] = ucRTC[4];  /* 月 */
        ucWriteBuf[15] = ucRTC[5];  /* 两位年 */
        Fram_WriteData(SAVEDATAP+8,&ucWriteBuf[8],8);
        ucWriteBuf[0] = ((int)(g_Soc*1000))>>8;

        if(iFlagOfSave==1)
        {
            SaveU16ToFram(R0_DCHG_VAL_ADDR,iDChR0);
            SaveU16ToFram(R1_DCHG_VAL_ADDR,iDChR1);
            SaveU16ToFram(R2_DCHG_VAL_ADDR,iDChR2);
            iFlagOfSave=0;
            SaveSoeToFram(g_SOEVal,ucRTC);
        }
        else if(iFlagOfSave==2)
        {
            SaveU16ToFram(R0_CHG_VAL_ADDR,iChR0);
            SaveU16ToFram(R1_CHG_VAL_ADDR,iChR1);
            SaveU16ToFram(R2_CHG_VAL_ADDR,iChR2);
            iFlagOfSave=0;
            SaveSoeToFram(g_SOEVal,ucRTC);
        }else{}
    }
    g_PacketCurrA = g_smoothCurr; /* 这里把滑动平均电流向后传递，给srcdkf使用 */

    /* 把总电流值更新到数据交换区中 */
    SetDataFloat(E_PACKI,g_PacketCurrA);


    /* 总电压总电流异常检测 */
    if(g_PacketVoltV > stAlarm.fPackVoltH)    /* 总电压高于阈值 */
    {
    uDataOverFlag |= (1 << 23);           /* 标志位置1 */
    }
    else{
    uDataOverFlag &= ~(1 << 23);          /* 标志位清零 */
    }

    if(g_PacketVoltV < stAlarm.fPackVoltL)    /* 总电压低于阈值 */
    {
    uDataOverFlag |= (1 << 22);           /* 标志位置1 */
    }
    else{
    uDataOverFlag &= ~(1 << 22);          /* 标志位清零 */
    }

    if(g_PacketCurrA > stAlarm.fPackDisCurrH)  /* 放电总电流大于阈值 */
    {
    uDataOverFlag |= (1 << 20);
    }else{
    uDataOverFlag &= ~(1 << 20);          /* 标志位清零 */
    }

    if(g_PacketCurrA < stAlarm.fPackCharCurrH) /* 充电电流过大，这里充电电流为负值，所以用小于判断 */
    {
    uDataOverFlag |= (1 << 21);
    }else{
    uDataOverFlag &= ~(1 << 21);          /* 标志位清零 */
    }
}

/**********************************************************************************************************
*函 数 名: UKFTask
*功能说明: RTOS的UKF算法实现函数，目前主要功能是保存SOC值到EEPROM中。
*形    参: pvParameters 传递给任务的参数，通常没有用到
*返 回 值: 无
**********************************************************************************************************/
void UKFTask( void ) /* UKF任务函数实现，主要用来记录SOC值到EEPROM */
{
    float retsoc = 0.0f;
    unsigned char tmp[5];
    unsigned char sendbuf[100];
    uint32_t bytesRemaining;
    float retSoe;
    uint8_t data;
    int iSohRet;
    int itmp;

    /* 在这里首先判断单体最低电压是否合法，只有合法了才去计算SOC */
    if(g_MinCellV < 4.300f && g_MinCellV > 2.500f)//单体电压合法的情况下 */
    {
        /* 如果确定使用OCV，进行一次OCV运行，并重新初始化UKF中的SOC值 */
         if(g_OCVFlag == 1)
         {
             g_Soc = Get_SOC_FromCellV_f32(g_AvgCellV);
             //g_Soc = GetSOCFromCellV((unsigned short)g_AvgCellV,BATTTYPESAN,OCVTYPESTATIC);

             /* 格式化输出字符串，注意这里最长不要超过200字节 */
             sprintf((char *)sendbuf, "Get SOC from CellV value is %.8f\r\n",g_Soc);//
             rt_kprintf((char *)sendbuf);

             /* 根据SOC值和总电量，计算电流积分初值 */
             g_PackAhCnt_AS = BattQAs * (1.0 - g_Soc);

             if(g_Soc>=0)         /* 如果OCV返回的SOC值大于0，这里如果判断大于0的话，可能造成电池放电过低后充电进入OCV多次 */
             {
                 g_OCVFlag = 0;  /* 关闭OCV测量方法的开关 */

                 /* 这里需要重新初始化一次UKF中的SOC值 */
                 SocUkfUpdateSOC(g_Soc,&Socu);
                 g_OcvUpdateFlag = 1;
             }
         }

        /* 这里进行真正的SOC计算 */

        retsoc = SocUkfProcess(g_PacketCurrA, g_WeighCellV,&Socp);

        g_Soc = retsoc;              /* 把SOC值赋值给全部变量，便于输出和其他模块试用 */
        /*  把SOC值更新到数据交换区中 */
        SetDataFloat(E_SOC,g_Soc);
        if(g_Soc < 0)                /* 对于SOC值进行合法性判断 */
        {
            g_Soc = 0;               /* 最小SOC值为0，不能出现负数 */
        }
         /* SOH计算 */
         iSohRet = SOHProcess(g_PacketCurrA,&SohData);

         itmp = g_PacketEvgTem;
         data = (uint8_t)(itmp+40);   /* 把温度的范围从-40~125 平移到0~165，形成无符号类型并取最后一个字节 */
         if(iSohRet == 2)
         {
             SaveU16ToFram(R0_AVG_CHAR_ADDR,(unsigned short) (g_fR0AvgVal*1000));  /* 保存第一次充电时计算的R0_AVG,同时作为R0_NEW */
             /* 保存存储R0_AVG_NEW时的平均温度 */
             SaveU8ToFram(R0_AVG_T_ADDR, data);
             SaveU16ToFram(R0_AVG_CNT_ADDR,u16R0_Avg_Cnt);                        /* 保存充电时计算的R0_AVG_CNT */
         }else if(iSohRet == 3)
         {
             SaveU16ToFram(R0_AVG_M_ADDR+(u16R0_Avg_Cnt-2)*2,(unsigned short) (g_fR0AvgVal*1000));  /* 保存充电时计算的R0_AVG */
             /* 保存温度 */
             SaveU8ToFram(R0_AVG_M_T_ADDR-2+u16R0_Avg_Cnt, data);
             SaveU16ToFram(R0_AVG_CNT_ADDR,u16R0_Avg_Cnt);                       /* 保存充电时计算的R0_AVG_CNT */
         }else
         {

         }

        /* SOP计算 */
        SopProcess(&Sopp);

        /* 通过积分计算SOE */
        retSoe = SOEProcess(g_SOEVal,g_PacketCurrA,g_Soc,CELLAVGVOLT*BattQAs,SOC_TIMESTEP,Get_CellV_FromSoc_f32(g_Soc));

        /*  SOE 变化后需要及时存储到FRAM */
        if(((int)(retSoe * 1000)) != ((int)(g_SOEVal * 1000)))
        {
             SaveSoeToFram(retSoe,ucRTC);
             sprintf((char *)sendbuf, "new SOE save to FRAM[%.8f]\r\n",retSoe);//
             rt_kprintf((char *)sendbuf);   
        }
        g_SOEVal = retSoe;

        /*  把SOE值更新到数据交换区中 */
        SetDataFloat(E_SOE,g_SOEVal);
        /*  填充SOH和SOP，只为测试数据交换的正确性 */
        SetDataFloat(E_SOH,g_SOEVal);
        SetDataFloat(E_SOP,g_SOEVal);

    }
    /* 对于EEPROM中的SOC以及对应的时间进行更新 */
    if(g_ROMSoc != (int)(g_Soc * 1000))          /* 如果当前计算得到的SOC不等于EPPROM中的SOC */
    {
        if((g_Soc >= 0) && (g_Soc <= 1.000))     /* 防止出现异常的SOC值，比如大于1000的值 */
        {
            g_ROMSoc = (int)(g_Soc * 1000);
            tmp[0] = g_ROMSoc >> 8;
            tmp[1] = g_ROMSoc;
            Fram_WriteData(SOC_INEEPROMADDR,tmp,2);   /* EEPROM中写入SOC值 */

            Fram_WriteData(TIME_INEEPROMADDR,ucRTC,6);/* EEPROM中写入SOC值对应的时间，秒分时日月年 */
            g_EEPUpdateFlag = 1;
        }
    }
}
/* 上位机输出信息样例

2022-03-17 16:42:47|Onboard temp:019|INA226_Mid=0x5449;INA226_Did=0x2260|
Cell_V  01[0.0001] 02[0.0001] 03[0.0001] 04[0.0001] 05[0.0001] 06[0.0001]
        07[0.0001] 08[0.0001] 09[0.0001] 10[0.0001] 11[0.0001] 12[0.0001]
Stats   Max:[3.5360] [09]   Wei:[3.5240]   Min:[3.5240][03]  Avg:[3.5299]
Cell_T  01[126] 02[126] 03[126] 04[126] 05[126]|average_temperature:[028]
Battery_pack_current:[ 0.0000]Ampere |Battery_pack_voltage:[ 2.7675]Volt|
SOC:[0.2391235232]|SOE:[0.2339276522]|SOH:[0.9990000000]|SOP:[27.230000]|
R0 :[0.1146165729]|R1 :[0.1146165729]|R2 :[0.0190000000]|
------------------------------Debug Message------------------------------
Wei :[3.5240]
   y:[3.5239546299]|K0: [-0.0044999998]|K1:[-0.1086302176]|K2:[-0.1086302176]|K3:[-0.0191398859]
fsoc:[3.5589091778]|SOC:[ 0.2391235232]|U1:[ 0.0117694139]|U2:[ 0.0117696617]|U0:[ 0.0113574089]
  ym:[3.5243000984]|SOE:[ 0.2339276522]|R1:[ 0.1146165729]|R2:[ 0.0190000000]|R0:[ 0.1146165729]
FRAM:SOC[268]|R0[114]|DV[046]|Curr[405]|T[2020-08-06 17:01:51]|uUKF:0|Delay:007|IS:0|SCnt:00007|

以上是调试信息
fRTotal:[0.0517] g_fR0CurrVal:[0.1327] g_fR0CntVal:[0.0000] g_iR0CntNum:[0] g_fR0AvgVal[0.1680] fWeiAndUxSOC:[3.5760]
*/

void PrintCellMsg(void)
{
    int i,m,j;
    char sendbuff[120];
    for(i = 0;i < BATTNUMONPACK;i++)      /* 多个电池组 */
    {
        rt_kprintf("Cell_V ");              /* 第二行开头 */
        for(m = 0;m < CELLNUMONEBAT/2;m++)  /* 第二行数据-单体电压1～6 */
        {
            sprintf(sendbuff," %02d[%.4f]",m+1,MyPacket.MyBat[i].usCellV[m]);
            rt_kprintf(sendbuff); 
        }
        rt_kprintf("\r\n       ");           /* 换行 */
         for(m = CELLNUMONEBAT/2;m < CELLNUMONEBAT;m++)  /* 第三行数据-单体电压7～12 */
        {
            sprintf(sendbuff," %02d[%.4f]",m+1,MyPacket.MyBat[i].usCellV[m]);
            rt_kprintf(sendbuff); 
        }
        /* 第四行单体电压统计数据 */
        sprintf(sendbuff,"\r\nStats   Max:[%.4f] [%02d]   Wei:[%.4f]   Min:[%.4f][%02d]  Avg:[%.4f]",g_MaxCellV,g_MaxCellLocal,g_WeighCellV,g_MinCellV,g_MinCellLocal,g_AvgCellV);
        rt_kprintf(sendbuff);
        rt_kprintf("\r\nCell_T");  /* 第五行开头 */
        for(j = 0;j < TEMPNUMONEBAT;j++)  /*第五行数据-单体温度1～5 */
        {
            rt_kprintf(" %2d[%3d ]",j+1,MyPacket.MyBat[i].ucCellT[j]);
        }
        sprintf(sendbuff," | average_temp:[%3d ]\r\n",g_PacketEvgTem);
        rt_kprintf(sendbuff); 
    }
}

/*  
问题1：ym在哪里？
问题2:soh变成小数。

*/
void PrintPackMsg(void)
{
    char sendbuff[120];
    /* 第六行 print pack voltage and current  */
    /* Battery_pack_current:[ 0.0000]Ampere |Battery_pack_voltage:[ 2.7675]Volt| */
    sprintf((char *)sendbuff,"Battery_pack_current:[%7.4f]Ampere |Battery_pack_voltage:[%7.4f]Volt|\r\n",g_fPackCurrA,g_fPackVoltV);
    rt_kprintf((char *)sendbuff);
    /* 第七行 */
    /* SOC:[0.2391235232]|SOE:[0.2339276522]|SOH:[0.9990000000]|SOP:[27.230000]| */
    sprintf((char *)sendbuff,"SOC:[%8.6f]|SOH:[%-8.6f]|SOE:[%-8.6f]|\r\n",g_Soc,g_Soh,g_SOEVal);
    rt_kprintf((char *)sendbuff);
    /* 第八行 */
    /* R0 :[0.1146165729]|R1 :[0.1146165729]|R2 :[0.0190000000]| */
    sprintf((char *)sendbuff,"R0 :[%8.6f]|R1 :[%8.6f]|R2 :[%8.6f]|\r\n",fSOC_R0_VALUE,fSOC_R1_VALUE,fSOC_R2_VALUE);
    rt_kprintf((char *)sendbuff);
    /* 调试信息 */
#ifdef DEBUGLEVEL
#if DEBUGLEVEL == 1
    /* 第九行 */
    /* Wei :[3.5240] */
    sprintf((char *)sendbuff,"Wei :[%6.4f]\r\n",g_WeighCellV);
    rt_kprintf((char *)sendbuff);
    /* 第十行 */
    /*    y:[3.5239546299]|K0: [-0.0044999998]|K1:[-0.1086302176]|K2:[-0.1086302176]|K3:[-0.0191398859] */
    sprintf(sendbuff,"   y:[%8.6f]|K0 :[%9.6f]|K1:[%9.6f]|K2:[%9.6f]|K3:[%9.6f]\r\n",
        SocUkfData.kf->m32yPara.pData[0],SocUkfData.kf->m32KPara.pData[0],SocUkfData.kf->m32KPara.pData[1],SocUkfData.kf->m32KPara.pData[2],SocUkfData.kf->m32KPara.pData[3]);//
    rt_kprintf((char *)sendbuff);           
    /* 第十一行 */
    /* fsoc:[3.5589091778]|SOC:[ 0.2391235232]|U1:[ 0.0117694139]|U2:[ 0.0117696617]|U0:[ 0.0113574089] */
    sprintf((char *)sendbuff,"fsoc:[%8.6f]|SOC:[%9.6f]|U1:[%9.6f]|U2:[%9.6f]|U0:[%9.6f]\r\n",
        fsocval,SocUkfData.kf->m32xPara.pData[0],SocUkfData.kf->m32xPara.pData[1],SocUkfData.kf->m32xPara.pData[2],SocUkfData.kf->m32xPara.pData[3]);
    rt_kprintf((char *)sendbuff);
    /* 第十二行 */
    /*   ym:[3.5243000984]|SOE:[ 0.2339276522]|R1:[ 0.1146165729]|R2:[ 0.0190000000]|R0:[ 0.1146165729] */
    sprintf((char *)sendbuff,"  ym:[%8.6f]|SOE:[%9.6f]|R1:[%9.6f]|R2:[%9.6f]|R0:[%9.6f]\r\n",g_WeighCellV,g_SOEVal,fSOC_R1_VALUE,fSOC_R2_VALUE,fSOC_R0_VALUE);
    rt_kprintf((char *)sendbuff);
    /* 第十三行 */
    /* FRAM:SOC[268]|R0[114]|DV[046]|Curr[405]|T[2020-08-06 17:01:51]|uUKF:0|Delay:007|IS:0|SCnt:00007| */
    /*
    sprintf((char *)sendbuff,"FRAM:SOC[%03d]|R0[%03d]|DV[%03d]|Curr[%03d]|T[20%02x-%02x-%02x %02x:%02x:%02x]|uUKF:%d|Delay:%03d|IS:%d|SCnt:%05d|\r\n",
        (((int)eepromBuffer[0])<<8)+eepromBuffer[1],(((int)eepromBuffer[2])<<8)+eepromBuffer[3],  //SOC,R0
        (((int)eepromBuffer[4])<<8)+eepromBuffer[5],(((int)eepromBuffer[6])<<16)+(((int)eepromBuffer[7])<<8)+eepromBuffer[8], //压差，电流， 
        eepromBuffer[15],eepromBuffer[14],eepromBuffer[13],eepromBuffer[12],eepromBuffer[11],eepromBuffer[10],iUsedUKF,iCurrZeroDelay,iCurrStat,iUpdateSocTimeCnt);
    rt_kprintf((char *)sendbuff);
        
    sprintf((char *)sendbuff, "AvgRxVal:[%.3f]",rfMFL.fRetVal);
    rt_kprintf((char *)sendbuff);

    sprintf((char *)sendbuff, "\r\nUx:[%.3f] U0:[%.3f] U1:[%.3f] U2:[%.3f] Rx:[%.3f] R0:[%.3f] R1:[%.3f] R2:[%.3f]\r\n",
            rfMFL.fUx,rfMFL.fU0,rfMFL.fU1,rfMFL.fU2,rfMFL.fRx,rfMFL.fR0,rfMFL.fR1,rfMFL.fR2);
    rt_kprintf((char *)sendbuff);
    */
#endif
#endif
}
    
/**********************************************************************************************************
*函 数 名: COM1Task
*功能说明: RTOS的串口接收任务实现函数，主要处理接收到的串口数据，目前的功能是打印系统内部数据到串口显示
*形    参: pvParameters 传递给任务的参数，通常没有用到
*返 回 值: 无
**********************************************************************************************************/
unsigned long bytesRemain;
void COM1Task(void) /* COM1任务函数实现，主要是用来输出一些调试用的信息 */
{
   /* 因为参数没使用，这里操作一下，防止编译器产生警告 */
    uint32_t bytesRemaining;
    unsigned char sendbuf[160];
    unsigned char tempbuf[40];
    unsigned char tmplen;
    unsigned char ucBuffer[20];
    unsigned char PCF_Century;

    _PCF8563_Time_Typedef PCF_Time;
    _PCF8563_Date_Typedef PCF_Date;

    int i,m,n,s;

    if(iNewR0Flag==1){
        iNewR0Flag = 0;
        /* 更新后再上位机进行提示 */
        sprintf((char *)sendbuf, " *** NEW R0  First Wei[%.4f] ThirdWei[%.4f] *** \r\n\r\n",g_FirstWei,g_ThirWei);//
        rt_kprintf((char *)sendbuf);
    }

    if(g_OcvUpdateFlag == 1)
    {
        sprintf((char *)sendbuf, "Using OCV to init SOC!!!\r\n");
        rt_kprintf((char *)sendbuf);
        g_OcvUpdateFlag = 0;
    }
    if(g_EEPUpdateFlag == 1)
    {
        sprintf((char *)sendbuf, "Save SOC and time to EEPROM\r\n");
        rt_kprintf((char *)sendbuf);
        g_EEPUpdateFlag = 0;
    }

    /* 获取RTC的时间 */
    PCF8563_GetTime(PCF_Format_BCD, &PCF_Time);
    PCF8563_GetDate(PCF_Format_BCD, &PCF_Century, &PCF_Date);
    ucRTC[0] = PCF_Time.RTC_Seconds;/* ucBuffer[0]&0x7F;//秒 */
    ucRTC[1] = PCF_Time.RTC_Minutes;/* ucBuffer[1]&0x7F;//分 */
    ucRTC[2] = PCF_Time.RTC_Hours;  /* ucBuffer[2]&0x3F;//时 */
    ucRTC[3] = PCF_Date.RTC_Days;   /* ucBuffer[3]&0x3F;//日 */
    ucRTC[4] = PCF_Date.RTC_Months; /* ucBuffer[5]&0x1F;//月 */
    ucRTC[5] = PCF_Date.RTC_Years;  /* ucBuffer[6]&0xFF;//年 */

    /* 在这里读取EEPROM中保存的SOC值，计入内存变量 */
    Fram_ReadData(SOC_INEEPROMADDR,ucBuffer,2);  /* 读取EEPROM中的SOC值到内存缓冲区 */
    g_ROMSoc = ucBuffer[0];
    g_ROMSoc = g_ROMSoc<<8;
    g_ROMSoc = g_ROMSoc+ucBuffer[1];

    if(g_Soc > 1.000)
    {
        g_Soc = 1.000;
    }

    if(updateR0==1)
    {
        memset(eepromBuffer,0x00,20);
        Fram_ReadData(SAVEDATAP,eepromBuffer,16);
        updateR0=0;
        sprintf((char *)sendbuf, "New EEPROM Data Read!!!\r\n");
        rt_kprintf((char *)sendbuf);
    }


    if(g_iR0AvgUpdataFlag){
        sprintf((char *)sendbuf, "\r\n!!! g_fR0AvgVal is update !!!\r\n\r\n");
        rt_kprintf((char *)sendbuf);

        g_iR0AvgUpdataFlag = 0;
    }

    if(cR0_Avg_List ==1)
    {
        if(u16R0_Avg_Cnt==0)
        {
           /* 此时没有R0_AVG数据产生，所以之类应该串口输出提示信息，发送到上位机 */
            sprintf((char *)sendbuf, "\r\n!!! There is no R0_AVG data in fram !!!\r\n\r\n");
            rt_kprintf((char *)sendbuf);
        }else
        {
            /* 先读取第一次保存的信息并输出，信息包括R0和温度值 */
            m = ReadU16FromFram(R0_AVG_CHAR_ADDR);
            n = ReadU8FromFram(R0_AVG_T_ADDR);
            sprintf((char *)sendbuf, "\r\n!!! R0_Avg_[1]:[%d]mOhm,Temp[%d]degrees !!!\r\n",m,n-40);
            rt_kprintf((char *)sendbuf);
            /* 如果统计次数大于1，循环统计并输出所有信息 */
            if(u16R0_Avg_Cnt>1){
                for(i=2;i<=u16R0_Avg_Cnt;i++)
                {
                    m = ReadU16FromFram(R0_AVG_M_ADDR+((i-2)*2));
                    n = ReadU8FromFram(R0_AVG_M_T_ADDR+i-2);
                    sprintf((char *)sendbuf, "!!! R0_Avg_[%d]:[%d]mOhm,Temp[%d]degrees !!!\r\n",i,m,n-40);
                    rt_kprintf((char *)sendbuf);
                }
            }
        }
        cR0_Avg_List = 0;
    }

    if(cR0_Avg_Clear == 1){
        u16R0_Avg_Cnt = 0;
        SaveU16ToFram(R0_AVG_CHAR_ADDR,0);  /* 保存第一次充电时计算的R0_AVG,同时作为R0_NEW */
        /* 保存存储R0_AVG_NEW时的平均温度 */
        SaveU8ToFram(R0_AVG_T_ADDR, 0);
        SaveU16ToFram(R0_AVG_CNT_ADDR,u16R0_Avg_Cnt);

        cR0_Avg_Clear = 0;
    }

}

/**********************************************************************************************************
*函 数 名: Loop_1S_Task
*功能说明: 1秒为周期的循环任务
*形    参: pvParameters 传递给任务的参数，通常没有用到
*返 回 值: 无
**********************************************************************************************************/
void Loop_1S_Task( void ) 
{
    char ucBuffer[120];

    /* 在这里处理容量积分结果 */
    if(g_PackCharge_AS > BattQAs)    /* 如果充电累计结果大于电池包容量 */
    {
        g_PackCharge_AS -= BattQAs;  /* 累计结果减去电池包容量 */
        g_PackChargeTimes += 1;      /* 对于充电次数加1 */
    }else{
        if(g_PackChargeTimes == 1)
        {
            //g_PacketInmR;
        }
    }

    /* 保存变量的值到FRAM中 */
    ucBuffer[0] = ((unsigned char *)&g_PackChargeTimes)[0];
    ucBuffer[1] = ((unsigned char *)&g_PackChargeTimes)[1];
    ucBuffer[2] = ((unsigned char *)&g_PackChargeTimes)[2];
    ucBuffer[3] = ((unsigned char *)&g_PackChargeTimes)[3];
    Fram_WriteData(CHARGETIMES,(unsigned char*)ucBuffer,4);

    SaveF32ToFram(CHARGEINTEGRAL,g_PackCharge_AS);
    SaveF32ToFram(CHARGEUNCHINTE,g_PackAhCnt_AS);
    SaveF32ToFram(CHARGEINTADDR,g_PacketChargeCnt);
    SaveF32ToFram(DISCHARGEINTADDR,g_PacketDisChargeCnt);
}


void ProcessData(Packet_t * pMyPacket,Packet_Alarm_Val_t * pstAlarm,uint32_t *puDataOverFlag) {

    int i,j,m;
    char ucMaxT  = 0,ucMinT = 127;
    float usMaxV = 0.0f,usMinV = 5.0f;
    unsigned short usMaxCellLocal = 0,usMinCellLocal = 0;
    float ulTolV = 0.0f,ulTolT = 0.0f;
    float l_WeighCellV;
    //float  l_CellVTemp[3]; 
    /* 对于最大温度电压，最小温度电压进行初始化 */
    usMaxV = usMinV = pMyPacket->MyBat[0].usCellV[0];
    ucMaxT = ucMinT = pMyPacket->MyBat[0].ucCellT[0];
    usMaxCellLocal  = 0x0101;
    usMinCellLocal  = 0x0101;

    for(i = 0;i < BATTNUMONPACK;i++)    /* 多个6811进行循环 */
    {
        for(j = 0;j < CELLNUMONEBAT;j++)/* 多个单体进行循环 */
        {
            if(pMyPacket->MyBat[i].usCellV[j] > usMaxV)
            {
                usMaxV = pMyPacket->MyBat[i].usCellV[j];    /* 获得单体最大电压 */
                usMaxCellLocal = ((i + 1) << 8) + j + 1;    /* 获得最大电压所在位置 */
            }
            if(pMyPacket->MyBat[i].usCellV[j] < usMinV)
            {
                usMinV = pMyPacket->MyBat[i].usCellV[j];    /* 获得最小电压 */
                usMinCellLocal=((i + 1) << 8) + j + 1;      /* 获得最小电压所在位置 */
            }
            ulTolV+=pMyPacket->MyBat[i].usCellV[j];
        }
        for(m = 0;m < TEMPNUMONEBAT;m++)
        { 
            if(pMyPacket->MyBat[i].ucCellT[m] > ucMaxT)
            {
                ucMaxT = pMyPacket->MyBat[i].ucCellT[m];
            }
            if(pMyPacket->MyBat[i].ucCellT[m] < ucMinT)
            {
                ucMinT = pMyPacket->MyBat[i].ucCellT[m];
            }
            ulTolT += pMyPacket->MyBat[i].ucCellT[m];
        }
    }
    /* 把计算得到的最高电压等信息保存到结构体 */
    pMyPacket->usMaxCellV = usMaxV;
    pMyPacket->usMinCellV = usMinV;
    pMyPacket->ucMaxVLocal= usMaxCellLocal;
    pMyPacket->ucMinVLocal= usMinCellLocal;
    pMyPacket->ucMaxCellT = ucMaxT;
    pMyPacket->ucMinCellT = ucMinT;
    pMyPacket->usEvgCellV = ulTolV / (BATTNUMONPACK*CELLNUMONEBAT);  /* 计算平均电压 */
    pMyPacket->ucEvgCellT = ulTolT / (BATTNUMONPACK*TEMPNUMONEBAT);  /* 计算平均温度 */

    // *puDataOverFlag
    if(pMyPacket->usMaxCellV > pstAlarm->fCellVoltH){/* 单体电压过高 */
        *puDataOverFlag |= (1 << 15);     /* 标志位置1 */
    }else
    {
        *puDataOverFlag &= ~(1 << 15);    /* 标志位清零 */
    }
    if(pMyPacket->usMinCellV < pstAlarm->fCellVoltL) /* 单体电压过低 */
    {
        *puDataOverFlag |= (1 << 14);     /* 标志位置1 */
    }
    else{
        *puDataOverFlag &= ~(1 << 14);    /* 标志位清零 */
    }
    if(pMyPacket->usMaxCellV-pMyPacket->usMinCellV > pstAlarm->fCellVoltDiff)  /* 单体最高、最低电压之间的压差超过一定值进行报警此处是100mV */
    {
        *puDataOverFlag |= (1 << 13);     /* 标志位置1 */
    }
    else{
        *puDataOverFlag &= ~(1 << 13);    /* 标志位清零 */
    }

    if(pMyPacket->ucMaxCellT > pstAlarm->iCellTempH)  /* 单体温度过高 */
    {
        *puDataOverFlag |= (1 << 12);
    }else{
        *puDataOverFlag &= ~(1 << 12);         /* 标志位清零 */
    }

    if(pMyPacket->ucMinCellT < pstAlarm->iCellTempL)  /* 单体温度过低 */
    {
        *puDataOverFlag |= (1 << 11);
    }else{
        *puDataOverFlag &= ~(1 << 11);         /* 标志位清零 */
    }

    if(pMyPacket->ucMaxCellT - pMyPacket->ucMinCellT> pstAlarm->iCellTempDiff)  /* 单体最高、最低温度之间的温差超过一定值进行报警此处是10度 */
    {
        *puDataOverFlag |= (1 << 10);
    }else{
        *puDataOverFlag &= ~(1 << 10);         /* 标志位清零 */
    }
    
    /* 把单体最高，最低，平均，权重电压更新到数据交换区 */
    SetDataFloat(E_MAXCELLV, g_MaxCellV);
    SetDataFloat(E_MINCELLV, g_MinCellV);
    SetDataFloat(E_AVGCELLV, g_AvgCellV);
    SetDataFloat(E_WEICELLV, g_WeighCellV);
    /* 把最高电压，最低电压位置信息更新到数据交换区 */
    SetDataChar(E_MAXCELLVL, g_MaxCellLocal);
    SetDataChar(E_MINCELLVL, g_MinCellLocal);
    /* 把温度信息更新到数据交换区*/
    SetDataChar(E_MAXCELLT, g_PacketMaxTem);
    SetDataChar(E_MINCELLT, g_PacketMinTem);
    SetDataChar(E_AVGCELLT, g_PacketEvgTem);
    
}

int CheckWarning()
{
    unsigned char tempbuf[100];
    int s=0;
    unsigned char tmplen;
    /* 在这里检测是否有传感器检测异常值出现 */
    if(uDataOverFlag)//如果有异常产生 */
    {
        memset(tempbuf,0,100);  /* 注意：这里缓冲区只有100字节，如果有8种或以上异常同时产生，这里就会溢出 */
        if((uDataOverFlag >> 23) & 0x01){
            s++;
            if(s<3)
            strcat((char *)tempbuf,"PackV Over,");
        }
        if((uDataOverFlag >> 22) & 0x01){
            s++;
            if(s<3)
            strcat((char *)tempbuf,"PackV Low,");
        }
        if((uDataOverFlag >> 21) & 0x01){
            s++;
            if(s<3)
            strcat((char *)tempbuf,"Charge Over,");
        }
        if((uDataOverFlag >> 20) & 0x01){
            s++;
            if(s<3)
            strcat((char *)tempbuf,"DisCh Over,");
        }
        if((uDataOverFlag >> 15) & 0x01){
            s++;
            if(s<3)
            strcat((char *)tempbuf,"CellV Over,");
        }
         if((uDataOverFlag >> 14) & 0x01){
             s++;
             if(s<3)
            strcat((char *)tempbuf,"CellV Low,");
        }
        if((uDataOverFlag >> 13) & 0x01){
            s++;
            if(s<3)
            strcat((char *)tempbuf,"CellV Diff Over,");
        }
         if((uDataOverFlag >> 12) & 0x01){
             s++;
             if(s<3)
            strcat((char *)tempbuf,"CellT Over,");
        }
        if((uDataOverFlag >> 11) & 0x01){
            s++;
            if(s<3)
            strcat((char *)tempbuf,"CellT Low,");
        }
         if((uDataOverFlag >> 10) & 0x01){
             s++;
             if(s<3)
            strcat((char *)tempbuf,"CellT Diff Over,");
        }

        tmplen = strlen((char *)tempbuf);
        if(tmplen > 3)
        {
            tempbuf[tmplen-1] = 0x20;
        }

        /* 把异常信息打印出来 */
        rt_kprintf("\r\n!!! Warring:%s [%d]!!!\r\n\r\n",tempbuf,s);
    }
    return 0;
}



/**********************************************************************************************************
*函 数 名: GetFixValForQ
*功能说明: 根据当前温度值，充放电效率，老化程度等，计算电池包总容量的修正系数
*形    参: Temp 电池包温度，-40~125
*返 回 值: 修正系数，范围0~2(注意这个值与额定容量的乘积得到当前真实容量)
**********************************************************************************************************/
float GetFixValForQ(char Temp)
{
    float fTemFix;
    fTemFix =  (- 0.004488f * Temp) + 1.113f;
    fTemFix = 1/fTemFix;
    return fTemFix;
}
float GetFixValForH(float soh)
{
    return soh;
}