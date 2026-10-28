#ifndef Alarm_H
#define Alarm_H
#include "__def.h"
#include "app_jc.h"
#include "Demand.h"
typedef enum
{
	LOOP_NORMAL = 0,													//回路正常
	LOOP_TV,															//回路短路
	LOOP_TA,															//回路开路
	LOOP_IN,															//回路串接
}LOOPSTA;

typedef struct
{
	uint16	U[PH_NUM];													//A/B/C相电压
	int32	I[PH_NUM+1];												//A/B/C/零线电流
	int32	P[PH_NUM+1];												//A/B/C/总有功功率
	int32	Q[PH_NUM+1];												//A/B/C/总无功功率
	int32	S[PH_NUM+1];												//A/B/C/总视在功率
	int16   Cos[PH_NUM+1];												//A/B/C/总功率因数
	int32	I_Zero;														//零序电流
	uint16	Ang_U[PH_NUM];												//电压相位角
	uint16	Ang_I[PH_NUM];												//电流相位角
	uint16	Ang_UI[PH_NUM];												//电压电流相位夹角
	uint16	U_Unbalance;												//电压不平衡度
	uint16	I_Unbalance;												//电流不平衡度
	uint16	Vol_Line[PH_NUM];											//线电压
	uint16	U_Aberration[PH_NUM];										//电压畸变率
	uint16	I_Aberration[PH_NUM];										//电流畸变率
	uint8	Loop_Status[PH_NUM];										//电流回路状态
	int16	Diff_U_Max[PH_NUM];											//A/B/C相电压偏差最大值
	uint16	Diff_F_Max;													//频率偏差最大值
	uint16	U_Unbalance_Max;											//电压不平衡度最大值
	uint16	U_Aberration_Max[PH_NUM];									//电压畸变率最大值
	uint32	Flicker_Max[2];												//长、短时闪变最大值
	uint32 	U_Harm[PH_NUM];												//A/B/C相电压总谐波含有量
	int32 	I_Harm[PH_NUM];												//A/B/C相电流总谐波含有量
	uint32	LongFlick[PH_NUM];											//A/B/C相长时闪变
	uint32	ShortFlick[PH_NUM];											//A/B/C相短时闪变
	uint32	Eng_Active_Pos;												//正向有功总电能
	uint32	Eng_Active_Neg;												//反向有功总电能
	int32	Eng_ReActive_Comb_I;										//组合无功I总电能
	int32	Eng_ReActive_Comb_II;										//组合无功II总电能
	uint32	Eng_ReActive_I;												//I象限无功总电能
	uint32	Eng_ReActive_II;											//II象限无功总电能
	uint32	Eng_ReActive_III;											//III象限无功总电能
	uint32	Eng_ReActive_IV;											//IV象限无功总电能
	uint16	MetStat[7];													//运行状态字
	uint16	U_Seq[SEQUENCE_MAX];										//电压序量 正-逆-零
	int32	I_Seq[SEQUENCE_MAX];										//电流序量 正-逆-零
	tOneXLDB Active_Pos_XL;												//正向有功最大需量
	tOneXLDB Active_Neg_XL;												//反向有功最大需量
	tOneXLDB ReActive_Comb_I_XL;										//组合无功I最大需量
	tOneXLDB ReActive_Comb_II_XL;										//组合无功II最大需量
}tAlarmLinkData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tLoseVolData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tLoseCurData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tBreakPhData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tOverVolData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tOverLoadData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tOverCapData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tOverCurData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tReversalVolData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tRePolarityCurData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tOverCompensateNegData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tWeakCompensateNegData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tAberrationVolData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tAberrationCurData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tUnbalanceVolData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tUnbalanceCurData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tAlaOverZeroCurData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tLoopTAData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime[PH_NUM];
	uint32	dwRecoverTime[PH_NUM];
}tLoopTVData;

typedef struct  
{
	uint8	bySta;														//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
	uint32	dwActiveTime;
	uint32	dwRecoverTime;
}tOverPowData;

typedef struct  
{
	uint8	bySta[PH_NUM];												//0x5A:发生状态 0xA5:恢复状态 Other:默认状态
}tFlickOverData;

typedef struct  
{
	uint32					dwImagicB;
	tLoseVolData			LoseVolData;								//失压
	tLoseCurData			LoseCurData;								//失流
	tBreakPhData			BreakPhData;								//断相
	tOverVolData			OverVolData;								//过压
	tOverLoadData			OverLoadData;								//负荷过载
	tOverCapData			OverCapData;								//超合同容量
	tOverCurData			OverCurData;								//电流过负荷
	tReversalVolData		ReversalVolData;							//电压逆向序
	tRePolarityCurData		RePolarityCurData;							//电流反极性
	tOverCompensateNegData	OverCompensateNegData;						//无功过补偿
	tWeakCompensateNegData	WeakCompensateNegData;						//无功欠补偿
	tAberrationVolData		AberrationVolData;							//电压畸变
	tAberrationCurData		AberrationCurData;							//电流畸变
	tUnbalanceVolData		UnbalanceVolData;							//电压不平衡
	tUnbalanceCurData		UnbalanceCurData;							//电流不平衡
	tAlaOverZeroCurData		OverZeroCurData;							//零序电流偏大
	tLoopTAData				LoopTAData;									//回路开路
	tLoopTVData				LoopTVData;									//回路短路
	tOverPowData			OverPowData;								//功率超定值
	tFlickOverData			FlickOverData;								//闪变越限

	uint8					Bak[64];									//预留
	uint32					dwImagicE;
}tWorkCondition;

typedef struct
{
	uint8 byInit;														//初始化状态
	tAlarmLinkData AlarmLinkData;										//事件关联数据
	tWorkCondition WorkCondition;										//工况数据
}tAlarmData;

typedef struct 
{
	uint32	DD[4];														//总电度
	int32	YC[18];														//遥测数据	
}tCsgArd_2;

typedef struct {
	uint32	tim_sec;													//需量发生时间
	int32	XL_max;														//需量发生值
}tCsgDemand;

typedef struct {
	uint32	DD[4];														//总电度
	tCsgDemand	XL[4];													//需量
}tCsgArd_7;

typedef struct 
{
	uint32	U[PH_NUM];													//A~C电压总谐波含有量
	uint32	I[PH_NUM];													//A~C电流总谐波含有量
	int16	U_Max[PH_NUM];												//A~C电压偏差最大值
	uint16	Freq_Max;													//频率偏差最大值
	uint16	Unbalance_Max;												//电压不平衡度最大值
	uint16	ShortFlicker;												//短时闪变最大值
	uint16	LongFlicker;												//长时闪变最大值
	uint16	Aberration_Max[PH_NUM];										//A~C电压总畸变最大值
}tCsgArd_14;

typedef struct 
{
	uint8	Type;														//事件类型
	uint16	Durationpe;													//持续时间
	uint16	Vol;														//电压极值
}tCsgArd_20;

typedef struct 
{
	uint8	Type;														//事件类型
	uint16	Durationpe;													//持续时间
	uint16	Vol;														//电压极值
	uint16	Back;														//预留
	TFaultData OccData;													//发生时刻后5秒有效值
	TFaultData RecData;													//结束时刻后5秒有效值
	TFaultData OccWave[20];												//发生时刻前、后各5个周波有效值
	TFaultData RecWave[20];												//结束时刻前、后各5个周波有效值
}tCsgArd_43;

typedef union
{
	tCsgArd_2	CsgArd_2;
	tCsgArd_7	CsgArd_7;
	tCsgArd_14	CsgArd_14;
	tCsgArd_20	CsgArd_20;
	tCsgArd_43	CsgArd_43;
}uAlarmArd;

typedef struct  
{
	uint8		byType;													//告警类型
	uint8		bySta;													//告警状态
	uint16		wMPNo;													//测量点序号
	union
	{
		uint32	dwTime;													//告警发生时间(s)
		uint64	nTimeMs;												//告警发生时间(ms)
	};	
	uint8		byAlmNo;												//告警号
}tAlarmHead;

typedef struct  
{
	tAlarmHead	Head;
	uAlarmArd	Ard;
}tCsgAlarm;

typedef enum
{
	ARD1 = 1,
	ARD2,
	ARD3,
	ARD4,
	ARD5,
	ARD6,
	ARD7,
	ARD8,
	ARD9,
	ARD10,
	ARD11,
	ARD12,
	ARD13,
	ARD14,
	ARD15,
	ARD16,
	ARD17,
	ARD18,
	ARD19,
	ARD20,
	ARD21,
	ARD22,
	ARD23,
	ARD24,
	ARD25,
	ARD26,
	ARD27,
	ARD28,
	ARD29,
	ARD30,
	ARD31,
	ARD32,
	ARD33,
	ARD34,
	ARD35,
	ARD36,
	ARD37,
	ARD38,
	ARD39,
	ARD40,
	ARD41,
	ARD42,
	ARD43
}ARD;

void Alarm_Pro(uint32 dwTimeSec);
void Load_Default_Alarm_Para(TMeterPara *pPara);
void Sync_dbCenter_Alarm_Para_To_RAM(uint32 dwOad);
void Hook_Save_Alarm_File(void);
void WriteEventRecord(uint32 dwTime,uint32 dwDI,uint8 bySta);
void InitEventRecord(void);
void ResetWorkCondition(void);
void Get_MetStat(uint16 *pStat);
void WriteAlarm(uint32 dwTime,uint32 dwDI,uint8 bySta);
void WriteQualityAlarm(uint64 dwTime,uint32 dwDI,uint8 bySta,void *pArd);
#endif