
#ifndef BMSSOXLIB_H_
#define BMSSOXLIB_H_

#include "arm_math.h"


#define TEMPNUMBER 5         /* 温度传感器个数 */
#define CELLVOLTNUM  12      /* 单体电芯的个数 */

typedef struct{
  char cTempList[TEMPNUMBER];/* 温度传感器数据保存的数组 */
  char cCellTNum;            /* 温度传感器个数 */
  char cMaxCellT;            /* 一个电池组中N个温度传感器的最高值 */
  char cMinCellT;            /* 一个电池组中N个温度传感器的最低值 */
  char cEvgCellT;            /* 一个电池组中N个温度传感器的平均值 */
}Packet_Temp_t;              /* 电池包温度传感器数据结构 */


typedef struct
{
  float MyBat[CELLVOLTNUM];  /* 电池包中有N个电芯的电压数据 */
  int   iCellNum;            /* 电池保重电芯个数 */
  float fMaxCellV;           /* 一个电池组中单体电压最高值 */
  float fMinCellV;           /* 一个电池组中单体电压最低值 */
  float fEvgCellV;           /* 一个电池组中单体电压平均值 */
  float fWeiCellV;           /* 权重单体电压 */
  char  cMaxVLocal;          /* 最高电压电芯所在位置 */
  char  cMinVLocal;          /* 最低电压电芯所在位置 */
}Packet_Volt_t;              /* 电池包电芯电压数据结构 */

typedef arm_matrix_instance_f32 matrix32_t;

/* 卡尔曼滤波测量更新函数调用所需参数结构体 */
struct ocvUpdata{
  float * s_fsocval;                        /* 浮点指针，指向全局变量soc当前值 */
  int   * s_iCurrStat;                      /* 整形指针，指向全局变量电流状态*/
  int   * s_iK0Stat;                        /* k0状态，不同状态限定不同范围 */
  char  * s_g_PackState;                    /* 电池包状态 */
  float * s_g_WeighCellV;                   /* 带权重的单体电压采集值 */
  float * s_K0_CH_P_lmt;                    /* K0充电时卡尔曼滤波正向限制值 */
  float * s_K0_CH_N_lmt;                    /* K0充电时卡尔曼滤波负向限制值 */
  float * s_K0_DCH_P_lmt;                   /* K0放电时卡尔曼滤波正向限制值 */
  float * s_K0_DCH_N_lmt;                   /* K0放电时卡尔曼滤波负向限制值 */
  float (*getCellV)(float);                 /* 函数指针，通过SOC获取单体电压 */
};
/* 卡尔曼滤波时间更新函数调用所需参数结构体 */
struct timeUpdata{
  int   * iCurrStat;                        /* 电流状态 */
  char  * g_PackState;                      /* 电池包状态 */
  float   UN_CHARGE_RITE;                   /* 放电效率系数 */
  float   CHARGE_RITE;                      /* 充电效率系数 */
  float * BattQAs;                          /* 电池总容量，安秒数 */
  float * fLambda;                          /* SOC修正系数,包含温度修正，充放电倍率修正，充放电次数修正 */
  float * g_PackAhCnt_AS;                   /* 电池包能量统计，单位安秒 */
  float * g_PacketDisChargeCnt;             /* 电池包放电电量统计 */
  float * g_PackCharge_AS;                  /* 电池包充电统计 */
  float * g_PacketChargeCnt;                /* 电池包充电统计 */
  float * e_dtr1c1val;                      /* e^(-dt/(R1C1)) 两阶模型系数 */
  float * e_dtr2c2val;                      /* e^(-dt/(R2C2)) 两阶模型系数*/
  float * fSOC_R1_VALUE;                    /* 二阶RC模型的极化内阻 */
  float * fSOC_R2_VALUE;                    /* 二阶RC模型的浓差内阻 */
  float * fSOC_R0_VALUE;                    /* 二阶RC模型的欧姆内阻 */
};
/* soh更新函数调用所需参数结构体 */
struct sohUpdata{
  float * g_PacketDisChargeCnt;             /* 电池包放电统计 */
  float * fSOC_Q;                           /* 新电池的电池容量，单位安时 */
  float * g_fR0AvgVal;                      /* R0的平均值 */
  float * g_fR0CntVal;                      /* R0的统计次数 */
  float * fCurrU0;                          /* 当前的欧姆电压值 */
  float * fCurrU1;                          /* 当前的极化电压 */
  float * fCurrU2;                          /* 当前的浓差电压 */
  float * g_fRxFilter;                      /* 所有内阻的过滤值 */
  float * fWeiAndUxSOC;                     /* Wei值和当前的电压值之和，用于计算SOC  */
  float * g_WeighCellV;                     /* 带权重的单体电压采集值 */
  float * g_fR0CurrVal;                     /* 欧姆内阻当前值 */
  int   * g_iR0CntNum;                      /* R0统计次数 */
  int   * g_iR0AvgUpdataFlag;               /* R0是否需要更新的标记 */
  int     iCURRTIMES;                       /* 电流统计次数 */
  unsigned short int * u16R0_Avg_Cnt;       /* R0平均值的统计值 */
};
/* sop初始化所需参数的结构体 */
struct sopinit{
  float * g_fL;
  float * fSopDt;
  float * SOC_TIMESTEP;
  float * g_fE1PowerL;
  float * g_fE2PowerL;
  float * e_dtr1c1val;
  float * e_dtr2c2val;
  float * g_fOneSubE1;
  float * g_fOneSubE2;
  float * g_fSumE1PowerJ;
  float * g_fSumE2PowerJ;
  float * g_fNiLdTCmax;
  float * BattQAs;
};
/* SOP计算函数所需的参数结构体 */
struct sopprocess{
  float * fSocDisMaxI;
  float * fCurrSOC;
  float * fSopSoCmin;
  float * BattQAs;
  float * fLambda;
  float * fEtaDis;
  float * g_fL;
  float * SOC_TIMESTEP;
  float * fSocChgMaxI;
  float * fSopSoCmax;
  float * fVoltDisMaxI;
  float * fCurrU1;
  float * g_fE1PowerL;
  float * fCurrU2;
  float * g_fE2PowerL;
  float * fSopUmin;
  float * g_fNiLdTCmax;
  float * fSOC_R1_VALUE;
  float * g_fOneSubE1;
  float * g_fSumE1PowerJ;
  float * fSOC_R2_VALUE;
  float * g_fOneSubE2;
  float * g_fSumE2PowerJ;
  float * fSOC_R0_VALUE;
  float * fVoltChgMaxI;
  float * fSopUmax;
  float * fEtaChg;
  float * fLastDisMaxI;
  float * fSopImaxDch;
  float * fLastChgMaxI;
  float * fSopImaxChg;
  float * fSOPDis;
  float * g_WeighCellV;
  float * fSopPdch;
  float * fSOPChg;
  float * fSopPchg;
  float (*getCellV)(float);  /* 函数指针，通过SOC获取单体电压 */
};
/* 对于计算得到的Rx值进行滤波所使用的结构体 */
#define MAXDATALEN 80
typedef struct{
    float fCurrVal;
    float fSumVal;
    float fMax;
    float fMin;
    float fRetVal;
    int iDataNum;
    int iFlag;
    float fRx;
    float fR0;
    float fR1;
    float fR2;
    float fUx;
    float fU0;
    float fU1;
    float fU2;
}RxFilter;

/* 更新R0,R1,R2函数所需参数的指针的结构体 */
struct uprx{
  char * g_PackState;        /* 电池包状态，2代表充电中，0代表静置中，1代表放电中 */
  char * g_PacketEvgTem;
  int * iCurrTimeCnt;
  int * iCurrStat;
  int * iUpdateSocTimeCnt;
  int * iCurrZeroDelay;
  int * iRtcSecond;          /* RTC计时的秒数//RTC时间每一秒更新一次 */
  int * iR0Update;           /* R0更新一次这个时间更新一次 */
  int * updateR0;
  int * iUpdateRFlag;
  int * s_iK0Stat;           /* k0状态，不同状态限定不同范围 */
  float * g_WeighCellV;
  float * g_Soc;
  float * g_PacketVoltV; 
  float * fR0New;            /* 新电池的内阻值(fSOC_R1_VALUE + fSOC_R2_VALUE) */
  float * fSOC_R0_VALUE;     /* 二阶RC模型的欧姆内阻 */
  float * fR0Eol;            /* 电池寿命终结时的内阻(fR0New * fR0EolBit) */
  float * fR0EolBit;         /* 电池寿命终结时的内阻与新电池内阻的比值(2.0f) */
  float * g_Soh; 
  float * fSOC_R1_VALUE;
  float * fSOC_R2_VALUE;
  float * g_originalCurr;    /* 原始的电流值，未经滤波的电流值 */ 
  float * g_fMaxWeiVal;
  float * g_FirstWei;        /* BMS启动后再不放电的情形下的稳定单体电压值 */
  float * lastCurrVal;
  float * g_SecondPackV;     /* 从电流不为0开始的第一时间节点(比如放电9秒)的总电压 */
  float * g_SecondWei;       /* 从电流不为0开始的第一时间节点(比如放电9秒)的单体电压值 */
  float * g_SecondWeiMax;    /* 从电流不为0开始的第一时间节点(比如放电9秒)的单体电压值 */
  float * g_ThirPackV;       /* 从电流不为0开始的第二时间节点(比如9+5秒)的总电压 */
  float * g_ThirWei;         /* 从电流不为0开始的第二时间节点(比如9+5秒)的单体电压值 */
  float * g_ThirWeiMax;      /* 从电流不为0开始的第二时间节点(比如9+5秒)的单体电压值 */
  float * fChargeR0;         /* 充电R0值 */
  struct socupdate * Socu;
  void (*SocUkfUpdateU0U1U2)(float fu0,float fu1,float fu2);
  int (*UpdateRx)(float fR0,float fR1,float fR2);
  int (*WriteToEEPROM)(unsigned short addr,unsigned char * pData,int len);
  float (*Get_SOC_FromCellV_f32)(float);
  float (*Get_CellV_FromSoc_f32)(float fsoc);
  float (*SOEInit)(const float soc,const float u1,const float u2,const float fVoltOfR0,const float fUoc);
  float * g_SOEVal;          /* 当前SOE的值*/

  int *iNewR0;
  int *iNewU;
  int *iCurrOfR0;
  int *iChR0;
  int *iChR1;
  int *iChR2;
  int *iDChR0;
  int *iDChR1;
  int *iDChR2;
  RxFilter *prfMFL;
 // int *iFlagOfSave;
};

/* 滑动滤波算法所需数据的结构体 */
typedef struct
{
  float iThisValue;                         /* 当前值 */
  int iDataNum;                             /* 当前有多少个数据 */
  int iAllDataNum;                          /* 数据总长度，*/
  int iDataIsFull;                          /* 数据是否满员 */
  float *pAllvalue;                         /* 保存历史数据，数据长度值为 */
  int iDropDataP;                           /* 可以认为是一个指针，指向最早的那个数据，为删除这个数据做准备 */
  float iRetVal;                            /* 返回值，也就是滤波结果。*/
}SmoothingFilterData;

/* 中位值滤波算法所需参数的结构体 */
typedef struct
{
  float iThisValue;                         /* 当前值 */
  int iDataNum;                             /* 当前有多少个数据 */
  int iAllDataNum;                          /* 数据总长度，*/
  int iDataIsFull;                          /* 数据是否满员 */
  float *pAllvalue;                         /* 保存历史数据，数据长度值为SFDATALEN */
  int iDropDataP;                           /* 可以认为是一个指针，指向最早的那个数据，为删除这个数据做准备 */
  float iRetVal;                            /* 返回值，也就是滤波结果。*/
  int iFilterOK;                            /* 滤波是否完成标记 */
}MedianFilterData;



/* 指数加权移动平均滤波算法所需参数的结构体 */
typedef struct {
  float output;                             /* 输出结果 */
  float alphi;                              /* alphi系数 */
  int hasInit;                              /* 是否被初始化过标记 */
}EWMADATA;

typedef void BMS_UKF_TimeUpdate_t(float32_t *x_I, float32_t *noise_I, float32_t *x_O, float32_t *u, float32_t dt, int n,struct timeUpdata * timeUp);
typedef void BMS_UKF_MeasurementUpdate_t(float32_t *u, float32_t *x, float32_t *noise_I, float32_t *y,struct ocvUpdata * stOcvUp);

typedef struct {
  int iS;                                   /* 算法内部变量 */
  int iV;                                   /* 算法内部变量 */
  int iM;                                   /* 算法内部变量 */
  int iN;                                   /* 算法内部变量 */
  int iL;                                   /* 算法内部变量 */

  float32_t f32h;                           /* 算法内部变量 */
  float32_t f32hh;                          /* 算法内部变量 */
  float32_t f32w0m;                         /* 算法内部变量 */
  float32_t f32wim;                         /* 算法内部变量 */
  float32_t f32wic1;                        /* 算法内部变量 */
  float32_t f32wic2;                        /* 算法内部变量 */
  float32_t f32rm;                          /* 算法内部变量 */
  float32_t *f32xIn;                        /* 算法内部变量 */
  float32_t *f32xNoise;                     /* 算法内部变量 */
  float32_t *f32xOut;                       /* 算法内部变量 */

  matrix32_t m32inovPara;                   /* 算法内部变量 */
  matrix32_t m32inovTPara;                  /* 算法内部变量 */
  matrix32_t m32xUpdatePara;                /* 算法内部变量 */
  matrix32_t m32qrFinalPara;                /* 算法内部变量 */
  matrix32_t m32rDiagPara;                  /* 算法内部变量 */
  matrix32_t m32QPara;                      /* 算法内部变量 */
  matrix32_t m32RPara;                      /* 算法内部变量 */
  matrix32_t m32AQPara;                     /* 算法内部变量 */
  matrix32_t m32SxPara;                     /* 算法内部变量 */
  matrix32_t m32SxTPara;                    /* 算法内部变量 */
  matrix32_t m32SvPara;                     /* 算法内部变量 */
  matrix32_t m32SnPara;                     /* 算法内部变量 */
  matrix32_t m32xPara;                      /* 算法内部变量 */
  matrix32_t m32XaPara;                     /* 算法内部变量 */
  matrix32_t m32qrTempSPara;                /* 算法内部变量 */
  matrix32_t m32YPara;                      /* 算法内部变量 */
  matrix32_t m32yPara;                      /* 算法内部变量 */
  matrix32_t m32qrTempMPara;                /* 算法内部变量 */
  matrix32_t m32SyPara;                     /* 算法内部变量 */
  matrix32_t m32SyTPara;                    /* 算法内部变量 */
  matrix32_t m32SyCPara;                    /* 算法内部变量 */
  matrix32_t m32PxyPara;                    /* 算法内部变量 */
  matrix32_t m32C1Para;                     /* 算法内部变量 */
  matrix32_t m32C1TPara;                    /* 算法内部变量 */
  matrix32_t m32C2Para;                     /* 算法内部变量 */
  matrix32_t m32DPara;                      /* 算法内部变量 */
  matrix32_t m32KPara;                      /* 算法内部变量 */
  matrix32_t m32KTPara;                     /* 算法内部变量 */

  BMS_UKF_TimeUpdate_t *ukf_timeUpdate;     /* 算法内部变量 */
  BMS_UKF_MeasurementUpdate_t *ukf_map;     /* 算法内部变量 */
} UKF_t;

/* UKF算法所需结构体 */
typedef struct
{
  UKF_t *kf;
  float *x;                                 /* 状态变量 */
} SocUkfStruct_t;
/* SOC算法初始化函数所需结构体 */
struct socinit{
  SocUkfStruct_t * SocUkfData;
  int * SOC_S;
  int * SOC_M;
  int * SOC_V;
  int * SOC_N;
  int * SOC_STATE_UR1;
  int * SOC_STATE_UR2;
  int * SOC_STATE_UR0;
  float * fSocQCurrVal_2;
  float * fSocQCurrVal_3;
  float * fSocQCurrVal_4;
  float * BattQAs;
  float * fSOC_Q;
  float * fDeltTime;
  float * SOC_TIMESTEP;
};
/* SOC计算函数所需参数的结构体 */
struct socprocess{
  float * SOC_TIMESTEP;
  float * g_WeighCellV;
  SocUkfStruct_t * SocUkfData;
  struct timeUpdata * TimeData;
  float * fSOC_Step2_NOISE;
  float * fCurrSOC;
  float * fCurrU1;
  float * fCurrU2;
  float * fCurrU0;
  float * g_PacketInmR;
  struct ocvUpdata * MeasData;
};
/* SOC更新函数所需参数的结构体 */
struct socupdate{
  int * SOC_S;
  int * SOC_V;
  int * SOC_STATE_SOC;
  int * SOC_STATE_UR1;
  int * SOC_STATE_UR2;
  float * fSocQDefVal_1;
  float * fSocQDefVal_2;
  float * fSocQDefVal_3;
  float * fSocQDefVal_4;
  int * SOC_STATE_UR0;
  int * SOC_NOISE_UR2;
  float * fSOC_Step1_NOISE;
  SocUkfStruct_t * SocUkfData;
};

/* 以下是float类型
 * SOC、SOE、SOH，范围0.0 ~ 1.0，系统荷电状态，系统能量状态，系统健康状态
 * SOP 系统功率状态
 * PACKV 总电压，范围0.0 ~ 55.0V
 * PACKI 总电流，范围-50.0 ~ 50.0A
 * E_I_SOC_CHG, E_I_SOC_DCHG,           SOC限制充电电流值，SOC限制放电电流值，
 * E_I_VOLT_CHG, E_I_VOLT_DCHG,         电压限制充电电流值，电压限制放电电流值
 * E_P_CHG, E_P_DCHG,                   充电功率限制值，放电限制功率值。
 * MAXCELLV, MINCELLV, AVGCELLV, WEICELLV 单体最高电压，单体最低电压，单体平均电压，权重权重电压，浮点数，0.0 ~ 4.5V
 * 以下是char类型
 * PACKSTATE 单字节字符型，-1 ~ 1 ，-1代表充电中，0代表静置中，1代表放电中
 * MAXCELLVL, MINCELLVL 最高电压和最低电压电芯坐在位置。前4bit表示电池组在电池包中的序号，范围1-12，后4bit表示电池单体在电池组中的位置，范围1-12
 * MAXCELLT, MINCELLT, AVGCELLT 最高温度，最低温度，平均温度，单字节字符型，范围-40 ~ 125，单位摄氏度。
 * E_MVER, E_SVER //主版本号和子版本号
 * */
enum allDateIndex  /* 所有数据在数据组中的索引值 */
{
  E_SOC=0, E_SOE, E_SOH, E_SOP, E_PACKV, E_PACKI,                            /* 浮点类型的数据 * 6 */
  E_I_SOC_CHG, E_I_SOC_DCHG, E_I_VOLT_CHG, E_I_VOLT_DCHG, E_P_CHG, E_P_DCHG, /* 浮点类型的数据 * 6 */
  E_MAXCELLV, E_MINCELLV, E_AVGCELLV, E_WEICELLV,  // 浮点类型的数据 * 4
  E_PACKSTATE, E_MAXCELLVL, E_MINCELLVL, E_MAXCELLT, E_MINCELLT, E_AVGCELLT, /* 单字节类型的数据 * 6 */
  E_MVER, E_SVER /* 主版本号和子版本号 */
};
/* 第一部分 基础滤波相关函数 */
/**********************************************************************************************************
*函 数 名: InitFilterData
*功能说明: 初始化滤波数据
*形    参:
*返 回 值: 无
**********************************************************************************************************/
void InitFilterData(void);

/**********************************************************************************************************
*函 数 名: Smoothing_Filter_f32
*功能说明: 平滑滤波函数，根据历史数据与当前数据进行平滑滤波
*原    理: 在一个数据结构中保存数据数组，数据当前个数，数据目标个数，滤波结果等，最早的数据剔除，增加最新的数据，然后取算数平均值
*形    参: fd 数据结构体
*返 回 值: 无
**********************************************************************************************************/
void Smoothing_Filter_f32(SmoothingFilterData * fd);

/**********************************************************************************************************
*函 数 名: MedianSmoothing_Filter_f32
*功能说明: 中位值滑动滤波函数，结合了滑动滤波和中位值滤波
*形    参: fd 数据结构体
*返 回 值: 无
**********************************************************************************************************/
void Median_Smoothing_Filter_f32(SmoothingFilterData * sfd,MedianFilterData * mfd);

/**********************************************************************************************************
*函 数 名: Ewma_filter
*功能说明: 指数加权移动平均算法滤波函数
*形    参: 算法所需参数结构体
*返 回 值: 滤波结果
**********************************************************************************************************/
float Ewma_filter(EWMADATA stEWMAVal,const float input);

/**********************************************************************************************************
*函 数 名: CellVFilter
*功能说明: 单体电压滤波函数
*形    参:
*返 回 值: 正常返回0，如果Cell数量超过限定值，返回-1
**********************************************************************************************************/
int CellVFilter(Packet_Volt_t * myPacketVolt,float fCurr);

/**********************************************************************************************************
*函 数 名: TempFilter
*功能说明: 温度滤波函数
*形    参:
*返 回 值: 正常返回0
**********************************************************************************************************/
int TempFilter(Packet_Temp_t * myPacketTemp);

/**********************************************************************************************************
*函 数 名: VoltFilter
*功能说明: 总电压滤波函数
*形    参:
*返 回 值: 滤波后的电压值
**********************************************************************************************************/
float VoltFilter(float fVolt);

/**********************************************************************************************************
*函 数 名: CurrFilter
*功能说明: 电流滤波函数
*形    参:
*返 回 值: 滤波后的电流值
**********************************************************************************************************/
float CurrFilter(float fCurr);

/* 第二部分 数据存取相关函数 */
/**********************************************************************************************************
*函 数 名: GetDataFloat
*功能说明: 根据索引值查询相应的浮点数据。
*形    参: 索引值
*返 回 值: 查询到的浮点数据
**********************************************************************************************************/
float GetDataFloat(int iDataIdx);

/**********************************************************************************************************
*函 数 名: SetDataFloat
*功能说明: 根据索引值设置相应的浮点数据。
*形    参: 索引值，数据
*返 回 值:
**********************************************************************************************************/
int SetDataFloat(int iDataIdx, const float val);

/**********************************************************************************************************
*函 数 名: GetDataChar
*功能说明: 根据索引值查询相应的字符型数据。
*形    参: 索引值
*返 回 值: 查询到的字符型数据
**********************************************************************************************************/
char GetDataChar(int iDataIdx);

/**********************************************************************************************************
*函 数 名: SetDataChar
*功能说明: 根据索引值设置相应的字符型数据。
*形    参: 索引值，数据
*返 回 值:
**********************************************************************************************************/
char SetDataChar(int iDataIdx, const char val);

/* 第三部分 UKF相关函数 */
/**********************************************************************************************************
*函 数 名: SocUkfOcvUpdate
*功能说明: 卡尔曼滤波的测量更新函数
*形    参: u为传输的当前电流值，x为当前SOC值，noise为噪声，y为计算得到的返回值估算的当前单体电压值
*返 回 值: 无
**********************************************************************************************************/
void Soc_Ukf_OcvUpdate(float *u, float *x, float *noise, float *y,struct ocvUpdata * stOcvUp);

/**********************************************************************************************************
*函 数 名: SocUkfTimeUpdate
*功能说明: 卡尔曼滤波的时间更新函数
*形    参:in-观测变量_SOC,noise-观测噪声，out-观测变量的返回值，u-积分对象_相当于电流，dt-积分时间，n-西格玛采样点数
*返 回 值: 无
**********************************************************************************************************/
void Soc_Ukf_TimeUpdate(float *in, float *noise, float *out, float *u, float dt, int n,struct timeUpdata * timeUp);

/**********************************************************************************************************
*函 数 名: BMS_UKF_Init
*功能说明: UKF初始化
*形    参: 初始化所需参数
*返 回 值: 初始化完成后的结构体指针
**********************************************************************************************************/
UKF_t *BMS_UKF_Init(const int s, const int m, const int v, const int n, BMS_UKF_TimeUpdate_t *timeUpdate);

/**********************************************************************************************************
*函 数 名: BMS_UKF_GetState
*功能说明: 获取状态
*形    参: 状态所在结构体
*返 回 值: 状态信息指针
**********************************************************************************************************/
float *BMS_UKF_GetState(const UKF_t *f);

/**********************************************************************************************************
*函 数 名: BMS_UKF_SetVariance
*功能说明: 设置新的变量到算法中
*形    参: 参数
*返 回 值: 无
**********************************************************************************************************/
void BMS_UKF_SetVariance(UKF_t *f, float32_t *q, float32_t *v, float32_t *n, const int nn);

/**********************************************************************************************************
*函 数 名: BMS_UKF_TimeUpdate
*功能说明: 时间更新函数
*形    参: 时间更新所需参数
*返 回 值: 无
**********************************************************************************************************/
void BMS_UKF_TimeUpdate(UKF_t *f, float32_t *u, float32_t dt,struct timeUpdata * stTimeUp);

/**********************************************************************************************************
*函 数 名: BMS_UKF_MeasurementUpdate
*功能说明: 测量更新函数
*形    参: 测量更新算法所需参数
*返 回 值: 无
**********************************************************************************************************/
void BMS_UKF_MeasurementUpdate(UKF_t *f, float32_t *u, const float32_t *ym, int M, int N, const float32_t *noise,
      BMS_UKF_MeasurementUpdate_t *measurementUpdate, struct ocvUpdata * stOcvUp);

/* 第四部分 SOC相关函数 */
/**********************************************************************************************************
*函 数 名: SocUkfInit
*功能说明: SOC计算初始化函数
*形    参: SOC初始化所需参数
*返 回 值: 无
**********************************************************************************************************/
void SocUkfInit(float fSoc,struct socinit * soci,struct socupdate * socu);

/**********************************************************************************************************
*函 数 名: SocUkfUpdateSOC
*功能说明: SOC更新函数
*形    参: 更新SOC所需参数
*返 回 值: 无
**********************************************************************************************************/
void SocUkfUpdateSOC(float fSoc,struct socupdate *socu);

/**********************************************************************************************************
*函 数 名: SocUkfProcess
*功能说明: SOC计算函数
*形    参: SOC计算所需参数
*返 回 值: 计算得到的SOC值
**********************************************************************************************************/
float SocUkfProcess(float CurrValA, float VoltValV,struct socprocess * socp);

/* 第五部分 SOE相关函数 */
/**********************************************************************************************************
*函 数 名: SOEInit
*功能说明: SOE初始化函数
*形    参: 初始化SOE所需要的参数结构体变量
*返 回 值: SOE值
**********************************************************************************************************/
float SOEInit(const float soc,const float u1,const float u2,const float fVoltOfR0,const float fUoc);

/**********************************************************************************************************
*函 数 名: SOEProcess
*功能说明: SOE处理函数，计算并获得当前的SOE值
*形    参:
*返 回 值: SOE值
**********************************************************************************************************/
float SOEProcess(const float soe,const float PacketCurrA,const float soc,const float fEngi,const int idt,const float fUoc);

/* 第六部分 SOH相关函数 */
/**********************************************************************************************************
*函 数 名: SOHProcess
*功能说明: SOH计算 函数
*形    参: SOH计算所需参数
*返 回 值: 
**********************************************************************************************************/
int SOHProcess(const float curr,struct sohUpdata * stSohUp);

/**********************************************************************************************************
*函 数 名: UpdataSoh
*功能说明: SOH更新函数
*形    参: 更新SOH所需要的参数结构体变量
*返 回 值: SOH值
**********************************************************************************************************/
float UpdataSoh(float fR0NewVal,float fCurrR0Val);

/* 第七部分 SOP相关函数 */
/**********************************************************************************************************
*函 数 名: SopInit
*功能说明: SOP初始化函数
*形    参: SOP初始化所需参数结构体变量
*返 回 值: 无
**********************************************************************************************************/
void SopInit(struct sopinit * sopi);

/**********************************************************************************************************
*函 数 名: SopProcess
*功能说明: SOP计算函数
*形    参: 计算SOP所需要的参数结构体变量
*返 回 值: 0表示正常范围，非0表示异常
**********************************************************************************************************/
int SopProcess(struct sopprocess * sopp);

/**********************************************************************************************************
*函 数 名: value_limiter_f32
*功能说明: 根据给定的最大值和最小值限定给定的变量范围
*形    参: state要限定的变量，min给定的最小值，max给定的最大值
*返 回 值: 限定完成以后的值
**********************************************************************************************************/
float value_limiter_f32(const float state,const float min,const float max);
/**********************************************************************************************************
*函 数 名: Median_Filter_Lite_f32
*功能说明: 中位值滤波函数，去掉数据中的最大值和最小值，然后计算算数平均值，相比较不带Lite的版本优化了存储空间，不需要存储所有历史数据
*形    参: pRf 数据结构体
*返 回 值: 无
**********************************************************************************************************/
void Median_Filter_Lite_f32(RxFilter * pRf,float fRx);

/**********************************************************************************************************
*函 数 名: UpdateR0
*功能说明: 根据给定的电流，时间，电压等信息计算R0，R1，R2的值并更新到UKF算法中
*形    参: curr当前的电流值，放电为正，充电为负；pup结构体指针，包含要传入的参数信息
*返 回 值: 是否对R0,R1,R2进行了更新，返回0表示没有更新，返回1表示更新了
**********************************************************************************************************/
int UpdateR0R1R2(float curr,struct uprx *pup,int iTimeCntOfSecond,int iStaticCnt,int * iflagOfSave);
/**********************************************************************************************************
*函 数 名: GetRxVal
*功能说明: 根据给定的电流，单体电压，当前soc等信息，计算Rx值并滤波
*形    参: SOC值，单体电压值，电流值，滤波所使用的结构体指针
*返 回 值: 当次计算得到的Rx值
**********************************************************************************************************/
float GetRxVal(float fSocOcv,float WeiVal,float CurrI,RxFilter *rfMFL);
#endif /* BMSSOXLIB_H_ */
