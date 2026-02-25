//////////////////////////////////////////////////////////////////////////
//	文 件 名 :Comtrade.h
//	文件功能 :故障录波数据处理
//	作    者 :张顺
//	创建时间 :2026年01月08日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 :
//////////////////////////////////////////////////////////////////////////
#ifndef Comtrade_H
#define Comtrade_H
#include "__def.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "app_jc.h"
#include "app_log.h"
#if(MOS_LINUX)
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#endif

#define TIMER_1000MS		1000												//定时器时间(Ms)
#define CFG_FILE_SIEZ		2048												//配置文件大小(Byte)
#define STATION_NAME		"DWSD"												//站位置名称
#define REC_DEV_ID			"MT11-DF03"											//记录装置名称
#define	REV_YEAR			"1999"												//文件版本
#define FILE_PATH			"/data0/WaveRecord"									//录波文件存储路径
#define MAX_FILE_NUM		256													//录波文件最大存储数量
#define BACK_FILE_NUM		128													//录波文件循环存储数量
#define MAX_CMTD_NUM		2													//故障波形缓存记录数
#define MAX_CH_NUM			6													//故障波形记录通道数
#define MAX_SAMPALE_NUM		6400												//采样频率(Hz)
#define MAX_SAMPALE_TIME	32													//最大采样时间(s)
#define MAX_DAT_NUM			(MAX_SAMPALE_NUM*MAX_SAMPALE_TIME)					//最大采样点数
#define MAX_RATE_NUM		2													//采样速率数
#define MAX_WAVE_NUM		5													//故障前记录周波数
#define SAMPALE_CYCLE		(1000000/MAX_SAMPALE_NUM)							//采样周期(us)

typedef struct 
{
	uint32	dwI;								//模拟通道索引(必要)
	char	szID[16];							//通道标识(可选)
	char	szPh[8];							//相位(可选)
	char	szCcbm[16];							//被监视的电路元件(可选)
	char	szUU[16];							//通道单位(必要)
	float	a;									//通道增益系数(必要)
	float	b;									//通道偏移因子(必要)
	float	skew;								//从采样起始的通道时间时滞(可选)
	short	Min;								//数值范围最小值(必要)
	short	Max;								//数值范围最大值(必要)
	float	Primary;							//互感器变比一次因子(必要)
	float	Secodary;							//互感器变比二次因子(必要)
	char	szPS[8];							//PS(必要)
}TCHANINFO_A;

typedef struct 
{
	uint32	dwSampRate;							//采样速率
	uint32	dwSampNum;							//采样数
}TSIMPINFO;

typedef struct 
{
	uint8		byCfg;							//通道配置
												//0:Ua、Ub、Uc、Ia、Ib、Ic
												//1:Ua、Ia、Ub、Ib、Uc、Ic
	uint32		dwANum;							//模拟通道数					
	TCHANINFO_A tCHANINFO_A[MAX_CH_NUM];		//模拟通道信息
	uint32		dwDNum;							//数字通道数
	float		Freq;							//电网频率
	uint16		wRates;							//采样信息数
	TSIMPINFO	tSimpInfo[MAX_RATE_NUM];		//采样信息
	uint64		nDataStartTime;					//数据起始时间
	uint64		nTriggerTime;					//触发时间
	uint8		ft;								//数据文件格式:0表示ascii码，1表示二进制
	float		TimeMult;						//时标倍率因子
}TCFGDATA;

typedef struct
{
	uint32	dwSimpleNo;							//采样编号
	uint32	dwTimeStamp;						//采样时间
	uint8	Data[MAX_CH_NUM][sizeof(uint16)];	//采样数据
}PACK TDATAUNIT;

typedef struct  
{
	uint32 dwNum;
	TDATAUNIT tDataUnit[MAX_DAT_NUM];			//采样点数据
}TDATDATA;

typedef struct  
{
	uint8 byType;
	uint16 wMPNo;
	uint32 dwDI;
	uint64 nOccTime;
	uint64 nRecTime;
	TCFGDATA tCfgData;
	TDATDATA tDatData;
}TCMTDUNIT;

typedef struct  
{
	uint32 dwWptr;
	uint32 dwRptr;
	TCMTDUNIT tCMTDUint[MAX_CMTD_NUM];
}TCMTDDATA;

typedef struct  
{
	uint64 nOccTime;
	uint64 nRecTime;
	uint8 byType;
	uint16 wMPNo;
	char szName[128];
}TLINKUNIT;

typedef struct  
{
	uint32	dwImagicB;
	TLINKUNIT LinkUint[BACK_FILE_NUM];
	uint32	dwImagicE;
}TFILELINK;

void init_CMTD(void);
void UpDateWave(uint64 nOccTime,uint32 dwLen,uint8 *pData);
void StartMakeFile(uint64 nOccTime,uint64 nRecTime,uint8 byType);
void ResetWaveData(void);
void ResetWaveFile(void);
#endif