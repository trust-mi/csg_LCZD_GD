#ifndef _APP_JC_H_
#define _APP_JC_H_
#include "__def.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "config.h"
#include "Para.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "usros.h"
#include "mcj698.h"
#include "userdb.h"
#include "Flat_MZH.h"
#include "Demand.h"
#include "jcMeterRate.h"
#include "jcDbase.h"
#include "meter_timefun.h"
#include "PowerOff.h"
#include "event.h"
#include "Harm.h"
#include "JcVolStat.h"
#include "JcCurStat.h"
#include "JcPowStat.h"
#include "JcPowFacStat.h"
#include "JcFreeze.h"
#include "MyMeter.h"
#include "JcDiffStat.h"
#include "JcImbStat.h"
#include "JcPfSecStat.h"
#include "JcVolFluctuat.h"
#include "JcHarmStat.h"
#include "JcFreqStat.h"
#include "JcFlickStat.h"
#include "JcVolAberStat.h"
#include "JcVolFlick.h"
#include "JcQualityStat.h"
#include "WaveRecord.h"

#ifdef SOFTWARE_PLAT_EULER
#define JC_FUNC_PD				//配电功能
#endif

#define TERMINAL_BASE_NAME		"termConfig"

//配置文件路径
#if(MOS_MSVC)
 #define FOLDER_DATA_PATH		"./"NAME_APP"/"
 #define FOLDER_DAY_FRZ_PATH	"./"NAME_APP"/Day/"
 #define FOLDER_MON_FRZ_PATH	"./"NAME_APP"/Mon/"
 #define FOLDER_INSTALL_PATH	"./"NAME_APP"/"
 #define FOLDER_LOG_PATH		"./"NAME_APP"/"
 #define FOLDER_CFG_PATH_MAIN	"./"NAME_APP"/"
 #define FOLDER_CFG_PATH_BAK	"./"NAME_APP"/BAK/"
 #define FOLDER_WAVE_PATH		"./"NAME_APP"/WaveRecord/"
#else
 #define FOLDER_DATA_PATH		"/data0/"NAME_APP"/"
 #define FOLDER_DAY_FRZ_PATH	"/data0/"NAME_APP"/Day/"
 #define FOLDER_MON_FRZ_PATH	"/data0/"NAME_APP"/Mon/"
 #define FOLDER_LOG_PATH		"/data0/log/"NAME_APP"/"
 #define FOLDER_INSTALL_PATH	"/home/"NAME_APP"/conf/"
 #define FOLDER_CFG_PATH_MAIN	"/home/wisdom/"
 #define FOLDER_CFG_PATH_BAK	"/data/wisdom/"
 #define FOLDER_WAVE_PATH		"/data0/WaveRecord/"
#endif

extern TMeterPara *pGetPara(void);

#ifndef DOT0
#define DOT0					(1)
#define DOT1					(10)
#define DOT2					(100)
#define DOT3					(1000)
#define DOT4					(10000)
#define DOT5					(100000)
#define DOT6					(1000000)
#define DOT7					(10000000)
#endif

//百分号小数位
#ifndef percent100
#define percent100				(100)
#endif


#define U_Point					(DOT1)				//电压x位小数(V)
#define I_Point					(DOT3)				//电流x位小数(A)
#define PQS_Point				(DOT1)				//功率x位小数(W)
#define Ang_Point				(DOT1)				//相角x位小数(°)
#define Base_Ang_Point			(DOT1)				//基波相位x位小数(°)
#define PF_Point				(DOT3)				//功率因数x位小数
#define Hz_Point				(DOT2)				//频率x位小数(HZ)
#define Eng_Normal_Point		(DOT2)				//电能x位小数(kwh)
#define Eng_HFloat_Point		(DOT4)				//高精度电能x位小数(kwh)
#define Harm_F_Point			(DOT2*percent100)	//谐波幅值含有率x位位数(%)
#define Unbalance_Point			(DOT2*percent100)	//百分号前带x位小数,不平衡(%)
#define LoadRatio_Point			(DOT2*percent100)	//百分号前带x位小数,负载率(%)

#define	IMAGIC_B				0x5555AAAA
#define	IMAGIC_E				0xAAAA5555

/* 相位remap */
extern const uint8 ph_remap[PH_NUM+1];

typedef struct _TDBWrite{
	uint32	OadList[32];		//数据库最大定义了32个
	uint8   byOadNum;			
	uint8	DataBuf[4096];
	uint16	wDataWPtr;
	uint32	dwDataSaveTime;
}TDBWrite;

typedef struct 
{
	uint16 U[PH_NUM];
	int I[PH_NUM];
	int P;
}TFaultData;

typedef struct _TQualityEve{
	uint32	dwOAD;									//事件OAD
	uint8	byPh;									//事件发生相位
	uint16	wDuration;								//事件持续时间											
	uint16	wValue;									//事件发生时电压值	
	uint16	wBack;									//预留
	uint64	nTimeMs;								//事件发生时时间	
	TFaultData OccData;								//发生时刻后5秒有效值
	TFaultData RecData;								//结束时刻后5秒有效值
	TFaultData OccWave[20];							//发生时刻前、后各5个周波有效值（一个周波记录2个有效值数据块）
	TFaultData RecWave[20];							//结束时刻前、后各5个周波有效值（一个周波记录2个有效值数据块）
}TQualityEve;

typedef struct _TQuality{
	uint8 byRptr;
	uint8 byWptr;
	TQualityEve QualityEve[128];
}TQuality;

//需要清0的全局变量定义
typedef struct _TVars{	
	uint8	CurrSegTable;							//当前时段表
	uint8	jcInitOK;								//交采是否初始化结束	
	uint8	mcuParaInitOK;							//计量芯片的参数是否回读到T3上
	uint8	clrEnergyFlag;							//清电能标识
	uint16 wPortNum;
	uint8 PowerStatus;
	uint8 PowerStatusBak;	
	uint8 jcCOMMErrStatus;							//1-交采通信错误(连续10次无应答则认为错误)
	uint32 jcFailCount;
	uint32 dwLastCommOKTime;						//上次通信错误时间	
	uint16 batv;									//电池电压
	uint8	byUser;
	uint8	bySetTopoFlag;							//设置特征电流参数
	uint8	byClearTopoFlag;						//清空特征电流参数
	TQuality Quality;								//电能质量相关数据
}TVars;

typedef struct  
{
	char szPath[128];
	time_t nTime;
}TFILEINFO;
extern TVars gVars;
extern TUsrCfg_6203 gUsrCfg;
#endif