#ifndef __PARA__
#define __PARA__
#include "__def.h"
#include "oopType.h"
/* 每个事件或告警最多可关联16个数据标识 */
#define LINK_DI_NUM_MAX						(16)
/*	失压告警参数  */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint16	U_active_limit;												//启动电压
	uint16	U_recover_limit;											//返回电压
	int32	I_active_limit;												//启动电流
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaLoseVolPara;

/*	过压告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint16	U_active_limit;												//发生电压
	uint16	U_recover_limit;											//恢复电压
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaOverVolPara;

/*	断相告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint16	U_active_limit;												//启动电压
	uint16	U_recover_limit;											//返回电压
	int32	I_active_limit;												//启动电流
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaBreakPhPara;

/*	失流告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	int32	I_active_limit;												//启动电流(临界电流)
	int32	I_recover_limit;											//返回电流
	uint16	U_active_limit;												//启动电压(临界电压)
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaLoseCurPara;

/*	过流告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	int32	I_active_limit;												//发生电流
	int32	I_recover_limit;											//恢复电流
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaOverCurPara;

/*	过载告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	int32	S_active_limit;												//发生视在功率
	int32	S_recover_limit;											//恢复视在功率
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaOverLoadPara;

/*	超合同容量用电告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaOverCapPara;

/*	电压逆相序告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaReversalVolPara;

/*	电压不平衡告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
	uint16	Rate_active_limit;											//发生不平衡率
	uint16	Rate_recover_limit;											//恢复不平衡率
}tAlaUnbalanceVolPara;

/*	电流不平衡告警参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
	uint16	Rate_active_limit;											//发生不平衡率
	uint16	Rate_recover_limit;											//恢复不平衡率
}tAlaUnbalanceCurPara;

/*电流反极性告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaRePolarityCurPara;

/*无功过补偿告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
	uint16	COS_active_limit;											//发生总功率因数
	uint16	COS_recover_limit;											//恢复总功率因数
}tAlaOverCompensateNegPara;

/*无功欠补偿告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
	uint16	COS_active_limit;											//发生总功率因数
	uint16	COS_recover_limit;											//恢复总功率因数
}tAlaWeakCompensateNegPara;

/*电压畸变告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
	uint16	Rate_active_limit;											//发生压畸变率
	uint16	Rate_recover_limit;											//恢复压畸变率
}tAlaAberrationVolPara;

/*电流畸变告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
	uint16	Rate_active_limit;											//发生压畸变率
	uint16	Rate_recover_limit;											//恢复压畸变率
}tAlaAberrationCurPara;

/*零序电流偏大告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
	uint16	I_active_limit;												//当零序电流发生上限值
	uint16	I_recover_limit;											//当零序电流恢复上限值
}tAlaOverZeroCurPara;

/*TA 二次侧开路告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaLoopTAPara;

/*TV 二次侧短路告警参数*/
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaLoopTVPara;

/*	功率超定值参数 */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
	uint32	Shake_active_time;											//判断时间
	uint32	Shake_recover_time;											//恢复时间
}tAlaOverPowPara;

/*	失压事件参数  */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
}tEvtLoseVolPara;

/*	失流事件参数  */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
}tEvtLoseCurPara;

/*	断相事件参数  */
typedef struct{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
}tEvtBreakPhPara;

typedef struct  
{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
}tAlaDemandPara;

typedef struct  
{
	uint8 	link_DI_num;												//关联数据项数量 
	uint32	link_DI[LINK_DI_NUM_MAX];									//关联数据项
}tAlaFlickOverPara;

typedef struct{
	uint8	line_cfg;				/* enum 交采类型 3p4 or 3p3 */
	uint8	Pstart_D3;				/* 启动功率比重, 3位小数 */
	uint8	Istart_D3;				/* 启动电流占额定电流的比重, 3位小数 */
	uint16	Freq;					/* 额定频率 */
	uint16	Un;						/* 额定电压 */
	uint32	Ib;						/* 额定电流 */
	uint32	Imax;					/* 最大电流 */
	uint32	RatedCap;				/* 额定容量 */
	uint32	DeclareCap;				/* 申报容量 */
	uint16	CT;						/* TA 变比 */
	uint16	PT;						/* TV 变比 */
}tAcsPara;

typedef struct{
	uint8 Unit;						//期间需量周期单位	分钟
	uint8 rsv;
	uint16 FreezePeriod;			//期间需量周期
}TIntervalDemandFreezePeriod;

typedef struct  
{
	uint8 Day;
	uint8 Hour;
}TMonFrzTime;

typedef struct  
{
	uint8 Hour;
}TDayFrzTime;

typedef struct  
{
	TMonFrzTime MonEngFrzTime;			//月冻结电量
	TDayFrzTime DayEngFrzTime;			//日冻结电量
	TMonFrzTime MonHGVFrzTime;			//月电压合格率
	TDayFrzTime DayHGVFrzTime;			//日电压合格率
}TFrzTimePara;

typedef struct  
{
	uint16	UpImb;
}TVolImbPara;

typedef struct  
{
	uint16	UpImb;
}TCurImbPara;

typedef struct  
{
	uint16	Pf[9];
}TPfSecPara;

typedef struct  
{
	uint32	dwTime;											//起始时间
	uint8	byType;											//投入状态
	uint32	dwPow;											//功率定值
}TSegPara;

typedef struct  
{
	uint8		bySeg;										//时段数
	uint8		byRate;										//浮动系数		
	TSegPara	tSegPara[8];								//时段参数
}TPowCtrlPara;

typedef struct  
{
	uint16	UpFreq;											//频率上限
	uint16	LoFreq;											//频率下限
}TFreqPara;

typedef struct  
{
	uint32	UpLong;											//电压长闪限值
	uint32	UpShort;										//电压短闪限值
}TFlickOverPara;

typedef struct  
{
	uint16	UpAber;											//电压畸变率阈值
}TVolAberPara;

typedef struct  
{
	uint16	Value;											//电压暂升阈值
	uint16	Dealy;											//延时判定时间
}TVolUpPara;

typedef struct  
{
	uint16	Value;											//电压跌落故障录波启动条件阈值
	uint16	Dealy;											//延时判定时间
}TVolDownPara;

typedef struct  
{
	uint16	Value;											//电压中断阈值
	uint16	Dealy;											//延时判定时间
}TVolBreakPara;

typedef struct  
{
	uint16	Value;											//迟滞电压阈值
	uint16	Dealy;											//延时判定时间
}TVolLagPara;

typedef struct  
{
	uint8 DealyTime;										//故障录波持续时间阈值
	uint8 OccWaveTime;										//故障发生后录波持续时间
	uint8 RecWaveTime;										//故障恢复后录波持续时间
	uint8 OccValidTime;										//终端电压暂态异常持续期间有效值记录时刻
	uint8 RecValidTime;										//终端电压暂态异常恢复后有效值记录时刻
}TFaultRecPara;

typedef struct _TMeterPara{
	uint8				addr[6];							//地址
	uint8			    MeterSwitchDay;						//自动抄表日
	uint8				MeterSwitchHour;
	uint8				DemandControl;						//需量滑差
	uint8				DemandPeriod;						//需量周期
	uint8				sunny;								//周休日特征字
	uint8				WeekHolidaySegNo;					//周休日采用的日时段表号
	OOP_PERIOD_T		periodPara;							//时区时段数
	OOP_PUBHOLIDAY_T	holiDayCfg;							//公共假日
	OOP_TIMEZONE_T		zoneCfg;							//时区表
	OOP_DAYPERIOD_T		dayPeriodCfg;						//时段表
	OOP_RATETARIFF_T	fareRate;							//费率电价
	uint8 				PControl;							//有功控制字
	uint8 				QControl[2];						//0:组合无功I统计标志 1:组合无功II统计标志
	TIntervalDemandFreezePeriod	IntervalDemandFreezePeriod;	/* 期间需量冻结周期 */
	tAcsPara			AcsPara;							/* 交流采样基本参数 */
	OOP_VOLTPARAM_T		VolStatPara;						/* 电压合格率参数 */
	OOP_DATETIME_S_T	TwoTimeAreaSwTime;					/* 两套时区表切换时间 */
	OOP_DATETIME_S_T	TwoTimeAreaSwTimeBak;				/* 同步计量芯用*/
	OOP_DATETIME_S_T	TwoDayTimSegSwTime;					/* 两套日时段切换时间 */
	OOP_DATETIME_S_T	TwoDayTimSegSwTimeBak;
	OOP_TIMEZONE_T		zoneCfg_back;        				/* 备用套时区表 */
	OOP_DAYPERIOD_T		dayPeriodCfg_back;   				/* 备用套日时段表 */
	TFrzTimePara		FrzTimePara;   						/* 数据冻结时间参数 */
	TVolImbPara			VolImbPara;							/* 电压不平衡越限统计参数 */
	TCurImbPara			CurImbPara;							/* 电流不平衡越限统计参数 */
	TPfSecPara			PfSecPara;							/* 功率因数区段定值 */
	TPowCtrlPara		PowCtrlPara;						/* 功率控制参数 */
	TFreqPara			FreqPara;							/* 频率统计参数 */
	TFlickOverPara		FlickOverPara;						/* 闪变越限参数 */
	TVolAberPara		VolAberPara;						/* 电压畸变统计参数 */

	/* 告警类参数 */
	tAlaLoseVolPara 			AlaLoseVolPara;				/* 失压告警参数 */	
	tAlaOverVolPara 			AlaOverVolPara;				/* 过压告警参数 */
	tAlaBreakPhPara 			AlaBreakPhPara;				/* 断相告警参数 */
	tAlaLoseCurPara 			AlaLoseCurPara;				/* 失流告警参数 */
	tAlaOverCurPara 			AlaOverCurPara;				/* 过流告警参数 */
	tAlaOverLoadPara			AlaOverLoadPara;			/* 过载告警参数 */
	tAlaOverCapPara				AlaOverCapPara;				/* 超合同容量告警参数 */
	tAlaReversalVolPara 		AlaReversalVolPara;			/* 电压逆相序告警参数 */
	tAlaUnbalanceVolPara		AlaUnbalanceVolPara;		/* 电压不平衡告警参数 */
	tAlaUnbalanceCurPara		AlaUnbalanceCurPara;		/* 电流不平衡告警参数 */
	tAlaRePolarityCurPara		AlaRePolarityCurPara;		/* 电流反极性告警参数 */
	tAlaOverCompensateNegPara	AlaOverCompensateNegPara;	/* 无功过补偿告警参数 */
	tAlaWeakCompensateNegPara	AlaWeakCompensateNegPara;	/* 无功欠补偿告警参数 */
	tAlaAberrationVolPara		AlaAberrationVolPara;		/* 电压畸变告警参数 */
	tAlaAberrationCurPara		AlaAberrationCurPara;		/* 电流畸变告警参数 */
	tAlaOverZeroCurPara			AlaOverZeroCurPara;			/* 零序电流偏大告警参数 */
	tAlaLoopTAPara				AlaLoopTAPara;				/* TA 二次开路告警参数 */
	tAlaLoopTVPara				AlaLoopTVPara;				/* TV 二次短路告警参数 */
	tAlaOverPowPara				AlaOverPowPara;				/* 功率超定值告警参数 */
	tAlaDemandPara				AlaDemandPara;				/* 最大需量手动清零告警参数 */
	tAlaFlickOverPara			AlaFlickOverPara;			/* 闪变越限告警参数 */
	uint8						AlarmMaskWord[32];			/* 告警判断屏蔽字 */
	/* 事件类参数 */
	tEvtLoseVolPara				EvtLoseVolPara;				/* 失压事件参数 */
	tEvtLoseCurPara				EvtLoseCurPara;				/* 失流事件参数 */
	tEvtBreakPhPara				EvtBreakPhPara;				/* 断相事件参数 */
	uint8						EventMaskWord[32];			/* 事件记录屏蔽字 */

	uint16    VRtgSnd_mMin;
    uint16    VRtgSnd_mMax;
	int stdVolt;											/* 额定电压 */											
	int stdCur;												/* 额定电流 */
	int maxCur;												/* 最大电流 */
	uint32	pulse;
	uint32 dwSyncFlag;										/* 同步计量芯片状态字 */
	uint32 dwSyncFlag2;										/* 同步计量芯片4017 */
	uint32 dwSyncFlag3;										/* 同步计量芯片4016 */
	float Rates[6];											/* 计量芯片ADC采样系数 */
	OOP_COGNATES_T				COGNATES_Day;				/* 日电压均值 */
	OOP_COGNATES_T				COGNATES_Mon;				/* 月电压均值 */

	OOP_COGNATES_T				COGNATES_MM_Day;			/* 日电压均值 */
	OOP_COGNATES_T				COGNATES_MM_Mon;			/* 月电压均值 */
	OOP_TOPO_FEATURE_T			TopoFeaturePara;			/* 特征电流发送参数 */
	TVolDownPara				VolDownPara;				/* 电压暂降参数 */
	TVolUpPara					VolUpPara;					/* 电压暂升参数 */
	TVolBreakPara				VolBreakPara;				/* 电压中断参数 */
	TVolLagPara					VolLagPara;					/* 迟滞电压参数 */
	TFaultRecPara				FaultRecPara;				/* 故障录波相关参数 */
}TMeterPara;

void defautParaInit(void);
void paraInit(void);
void paraFresh(uint32 dwOAD);
TMeterPara *pGetPara(void);
#endif
