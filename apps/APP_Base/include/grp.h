#ifndef _GRP_H_
#define _GRP_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#if(MOS_MSVC)
#pragma pack(1)
#endif
//功率统计数据
typedef struct{
	int64	Power[2];			//功率0-有功，1-无功
	int64	PowerBuf[2][256];	//用于计算n分钟平均功率
	uint8	byPaWPtr;
	uint8	byPqWPtr;	
	
	uint16	FlagValid[8];		//最大8个测量点累加
}PACK TPData;

//电能统计数据
typedef struct{
	uint16	LeftDD[10];
	uint16	FlagValid[8];		//最大8个测量点累加
	int32	OldVal[8][10];
}PACK TDData;

//开关状态
typedef struct _TSwStatus{
	uint8	byStatus;			//状态0-合/1-开
	uint8	ykStep;				//中间过程
	
	uint8	ykAttr;				//遥控对应属性
	uint32	mekFlag;			//月电控对应属性(是否已跳闸)
	uint32	bekFlag;			//购电控对应属性(是否已跳闸)
	uint32	pkFlag[4];			//功控对应属性(是否已跳闸)
	uint8	TMNo;				//跳闸时段号

	uint8	disConJump;			//禁止连续跳闸
	DLONG	nJumpPower;			//跳闸时功率
	DLONG	nPKFix;				//功率定值	
	uint32	jumpTime;			//上次跳闸
	uint32	ykAckTime;			//遥控跳闸时间
}PACK TSwStatus;

//功控数据
typedef struct _TPKSta{
	int64	avgBuf[2][256];		//用于计算n分钟平均功率
	uint8	status;				//功控状态
	uint8	almStatus;			//功控告警
	uint8	type;				//攻控类型
	uint32	almTime;			//告警时间
	uint32	jumpTime;			//跳闸时间

	int64	nPower_XDPKFix;		//临时限电控时功率值
	uint32	dwPDOnTime;			//临时限电的起始时间
}PACK TPKSta;

//电控数据
typedef struct _TEKSta
{
	DLONG	nLeftDD;			//剩余电量
	DLONG	oldLeftDD;			//上次剩余电量
	DLONG	monDD[10];			//月电能
	uint8	nLeftValid;			//剩余电量有效性
	uint32	remainderDD;		//剩余电能余数
	uint32	swStatus;			//控制状态
	uint8	buyStatus;			//购电控状态
	uint8	monStatus;			//月电控状态

	uint8	mEkAlm;				//月电控告警
	uint32	mEkAlmTime;			//月电控超定制*80%告警时间
	uint32	mEkOverTime;		//月电控超定制告警时间

	uint8	bEkAlm;				//购电控告警
	uint32	bEkAlmTime;			//购电控超定制*20%告警时间
	uint32	bEkOverTime;		//购电控超定制告警时间
	uint8	mEKSwNo;			//月电控正在执行轮次
	uint16	byBEKVSwStatus;
	long	nDD_BEKAlarm;		//购电告警电量
}PACK TEKSta;

typedef struct{
	uint32	dwImagicB;
	uint32	dwLastRunMins;		//最后一次进入存贮的时间
	uint32  dwLastSTM;			//最后一次存盘的时间(相对于20001/1/的秒数)
	uint32  dwLastMSTM;			//最后一次存盘的时间(相对于20001/1/的秒数)
	TSwStatus SwStatus[MAX_YK_NUM];
	TPKSta	pkSta;
	TEKSta	ekSta;

	TPData	PData;//功率数据
	TDData	DData;//电能数据
	uint32 dwImagicE;
}PACK TCtrlData;

#if(MOS_MSVC)
#pragma pack()
#endif

TCtrlData *pGetCtrlData(void);

void InitCtrlParas(void);

BOOL ctrlReadMEKData(uint8 id,HPARA hDATA);

BOOL ctrl_ekFixVal(uint8 byType,uint8 lc,DLONG *pnFixVal);
BOOL get_timePowerFix(TTime *pTime,int64 *pnFixVal,uint32 *pdwRc);
BOOL ctrl_ekAlmVal(uint8 byType,uint8 lc,DLONG *pnAlmVal);
BOOL ctrl_pkFixVal(uint8 *pbyType,int64 *pnFixVal,uint32 *pdwRc);

BOOL ctrlReadPQ(uint8 id,int64 *pAI);

BOOL check_bdSta(void);
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
#endif
