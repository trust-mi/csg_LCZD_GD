#ifndef _CSG2019AFN0D_H__
#define _CSG2019AFN0D_H__
#if (MOS_MSVC)
#pragma pack(1)
#endif
//历史数据
typedef struct  _05060900{
	T3Bytes	XL;
	TCSG_DateTimeYMDHm XLTime;
}PACK TCSG_05060900;

typedef TCSG_05060900 TCSG_01810000;

typedef struct _E1008010{
	T3Bytes vMtime;
	T3Bytes vQRate;
	T3Bytes vORate;
	T3Bytes vOTime;
	T3Bytes vDtime;
	uint16	vMax;
	TCSG_DateTimeMDHm vMaxTime;
	uint16	vMin;
	TCSG_DateTimeMDHm vMinTime;
}PACK TCSG_E1008010;

typedef TCSG_E1008010 TCSG_E100C010;

typedef struct _e1008014{
	uint16 FreqMtime;
	T3Bytes  FreqQRate;
	T3Bytes  FreqORate;
	uint16 FreqOTime;
	uint16 FreqDtime;
	uint16	FreqMax;
	TCSG_DateTimeMDHm FreqMaxTime;
	uint16	FreqMin;
	TCSG_DateTimeMDHm FreqMinTime;
}PACK TCSG_E1008014;

typedef TCSG_E1008014 TCSG_E100C014;

typedef struct _e1008015{
	T3Bytes	cMax;
	TCSG_DateTimeMDHm cMaxTime;
	T3Bytes	cMin;
	TCSG_DateTimeMDHm cMinTime;
}PACK TCSG_E1008015;
typedef TCSG_E1008015 TCSG_E100C015;
typedef struct _e1008018{
	T3Bytes	powMax;
	TCSG_DateTimeMDHm powTime;
	T3Bytes	powMin;
	TCSG_DateTimeMDHm powMinTime;
}PACK TCSG_E1008018;
typedef TCSG_E1008018 TCSG_E100C018;
typedef struct _e100801A{
	uint16	PFMax;
	TCSG_DateTimeMDHm PFMaxTime;
	uint16	PFMin;
	TCSG_DateTimeMDHm PFMinTime;
}PACK TCSG_E100801A;
typedef TCSG_E100801A TCSG_E100C01A;
typedef struct _e100801b{
	T3Bytes	CMax;
	TCSG_DateTimeMDHm CMaxTime;
	T3Bytes	CMin;
	TCSG_DateTimeMDHm CMinTime;
}PACK TCSG_E100801B;
typedef TCSG_E100801B TCSG_E100C01B;

typedef struct _e1008020{
	uint16 wMaxCUnb;
	TCSG_DateTimeMDHm	tMaxMDhm;
	uint16 wMinCUnb;
	TCSG_DateTimeMDHm	tMinMDhm;
	uint16 wAvgCUnb;
	uint16 wAvgCUnb95;
}PACK TCSG_E1008020;

typedef TCSG_E1008020 TCSG_E100C020;
typedef struct _e1008021{
	uint16 wVMTime;				//检测累计时间
	T3Bytes VQRate;				//合格率
	T3Bytes VORate;				//越上限率
	uint16 wVUTime;				//越上限累计时间
	uint16 wVMaxRate;				//最大值
	TCSG_DateTimeMDHm tMaxMDHm;	//最大值发生时间
	uint16 wVMinRate;				//最小值
	TCSG_DateTimeMDHm tMinMDHm;	//最小值发生时间
	uint16 wVAvg;					//平均值
	uint16 wV95;					//95%概率值
}PACK TCSG_E1008021;


typedef struct _e100c021{
	T3Bytes wVMTime;			//检测累计时间
	T3Bytes VQRate;				//合格率
	T3Bytes VORate;				//越上限率
	T3Bytes wVUTime;			//越上限累计时间
	uint16 wVMaxRate;			//最大值
	TCSG_DateTimeMDHm tMaxMDHm;	//最大值发生时间
	uint16 wVMinRate;			//最小值
	TCSG_DateTimeMDHm tMinMDHm;	//最小值发生时间
	uint16 wVAvg;				//平均值
	uint16 wV95;				//95%概率值
}PACK TCSG_E100C021;

typedef struct _e1008025{
	uint16 wVMTime;
	T3Bytes VQRate;
	T3Bytes VORate;
	uint16 wVUTime;
	uint16 wVMaxRate;
	TCSG_DateTimeMDHm tMaxMDHm;
	uint16 wVMinRate;
	TCSG_DateTimeMDHm tMinMDHm;
}PACK TCSG_E1008025;
typedef TCSG_E1008025 TCSG_E100C025;
typedef struct _e1008028{
	T3Bytes VMaxRate;
	TCSG_DateTimeSmHDMY tMaxYMDHmS;
	T3Bytes VMinRate;
	TCSG_DateTimeSmHDMY tMinYMDHmS;
	T3Bytes vAvg;
	T3Bytes v95;
}PACK TCSG_E1008028;
typedef TCSG_E1008028 TCSG_E100C028;
typedef struct _e1008040{
	T3Bytes losOfPhaseCnt;
	T3Bytes ALosOfPhaseCnt;
	T3Bytes BLosOfPhaseCnt;
	T3Bytes CLosOfPhaseCnt;
	T3Bytes	LFPTimeCnt;
	T3Bytes	ALFPTimeCnt;
	T3Bytes	BLFPTimeCnt;
	T3Bytes	CLFPTimeCnt;
	TCSG_DateTimeYMDHmS NLFPSTime;
	TCSG_DateTimeYMDHmS ANLFPSTime;
	TCSG_DateTimeYMDHmS BNLFPSTime;
	TCSG_DateTimeYMDHmS CNLFPSTime;
	TCSG_DateTimeYMDHmS NLFPETime;
	TCSG_DateTimeYMDHmS ANLFPETime;
	TCSG_DateTimeYMDHmS BNLFPETime;
	TCSG_DateTimeYMDHmS CNLFPETime;
}PACK TCSG_E1008040;
typedef TCSG_E1008040 TCSG_E100C040;
typedef struct _e1008041{
	T3Bytes losOfVolCnt;
	T3Bytes ALosOfVolCnt;
	T3Bytes BLosOfVolCnt;
	T3Bytes CLosOfVolCnt;
	T3Bytes	LFVTimeCnt;
	T3Bytes	ALFVTimeCnt;
	T3Bytes	BLFVTimeCnt;
	T3Bytes	CLFVTimeCnt;
	uint32	LosVPosAcEngInc;
	uint32	LosVRevAcEngInc;
	uint32	LosVComBinReacEngInc;
	uint32   LosVCombinReacEngInc;
}PACK TCSG_E1008041;
typedef TCSG_E1008041 TCSG_E100C041;


typedef struct _e1008042{
	T3Bytes losOfCurCnt;
	T3Bytes ALosOfCurCnt;
	T3Bytes BLosOfCurCnt;
	T3Bytes CLosOfCurCnt;
	T3Bytes	LFCTimeCnt;
	T3Bytes	ALFCTimeCnt;
	T3Bytes	BLFCTimeCnt;
	T3Bytes	CLFCTimeCnt;
	uint32	LosCPosAcEngInc;
	uint32	LosCRevAcEngInc;
	uint32	LosCComBinReacEngInc;
	uint32   LosCCombinReacEngInc;
}PACK TCSG_E1008042;
typedef TCSG_E1008042 TCSG_E100C042;
typedef struct _e1008043{
	T3Bytes VarTime[11];
}PACK TCSG_E1008043;
typedef TCSG_E1008043 TCSG_E100C043;

typedef struct _e1008047{
	uint8 buf[14];
}PACK TCSG_E1008047;

typedef struct _e1008048{
	uint8 buf[13];
}PACK TCSG_E1008048;

typedef struct _e1008049{
	uint8 buf[14];
}PACK TCSG_E1008049;

typedef struct _e1008050{
	uint8 buf[38];
}PACK TCSG_E1008050;

typedef struct _e1008054{
	uint8 buf[48*3];
}PACK TCSG_E1008054;

typedef struct _05E00001{
	uint8 buf[42];
}PACK TCSG_05E00001;

typedef struct _e1008056{
	uint8 buf[19];
}PACK TCSG_E1008056;

typedef struct _e1008060{
	uint8 buf[29];
}PACK TCSG_E1008060;

typedef struct _e1008064{
	uint8 buf[4];
}PACK TCSG_E1008064;

typedef struct _e1008068{
	uint8 buf[32];
}PACK TCSG_E1008068;

typedef struct _e1008069{
	uint8 buf[6];
}PACK TCSG_E1008069;

typedef struct _e100806A{
	uint8 buf[4];
}PACK TCSG_E100806A;
typedef struct _e100806B{
	uint8 buf[4];
}PACK TCSG_E100806B;
//日冻结时间
typedef struct _E100806C{
	TCSG_DateTimeYMDHm dfrz_time;
}PACK TCSG_E100806C;

typedef struct _E1008072{
	T3Bytes Freq;				//频次
	T3Bytes MaxDuration;		//最大持续时间
	T3Bytes MinDuration;		//最小持续时间
	uint16 MaxVol;				//电压极大值
}PACK TCSG_E1008072;

//日电碳计量统计数据
typedef struct _E1008080 {
#if(MUSER != MAR_GUANG_DONG)
	uint8 byLen;
#endif
	TCSG_DateTimeYMDHM_Positive time;
	uint8 EC_Quantity[5];
	T3Bytes EC_Factor;
	uint8 EC_DD[5];
}PACK TCSG_E1008080;
typedef TCSG_E1008080 TCSG_05E10401;

typedef TCSG_E1008072 TCSG_E100C072;
typedef TCSG_E1008072 TCSG_E1008073;
typedef TCSG_E1008072 TCSG_E100C073;
typedef TCSG_E1008072 TCSG_E1008074;
typedef TCSG_E1008072 TCSG_E100C074;
typedef TCSG_E1008072 TCSG_E1008075;
typedef TCSG_E1008072 TCSG_E100C075;
typedef TCSG_E1008072 TCSG_E1008076;
typedef TCSG_E1008072 TCSG_E100C076;
typedef TCSG_E1008072 TCSG_E1008077;
typedef TCSG_E1008072 TCSG_E100C077;
typedef TCSG_E1008072 TCSG_E1008078;
typedef TCSG_E1008072 TCSG_E100C078;
typedef TCSG_E1008072 TCSG_E1008079;
typedef TCSG_E1008072 TCSG_E100C079;
typedef TCSG_E1008072 TCSG_E100807A;
typedef TCSG_E1008072 TCSG_E100C07A;

typedef struct _e1008100{
	uint16 wXBData;
}PACK TCSG_E1008100;
typedef TCSG_E1008100 TCSG_E100C100;

typedef struct _e1008070{
	T3Bytes LostPowerCnt;
}PACK TCSG_E1008070;

typedef struct _e1006000{
	uint8 byPhase;
	uint8 byType;
	uint8 byR1;
	uint8 byR2;
}PACK TCSG_E1006000;
typedef uint8 TCSG_E1006001;
typedef struct _e1006002{
	uint8 byAddr[6];
}PACK TCSG_E1006002;

typedef struct _e1006003{
	uint16 totalnum;
	uint16 successrate;
	uint16 oncerate;
}PACK TCSG_E1006003;

typedef struct TCSG_LoopGetInfo{
	TCSG_DTField *pDTFiled;
	uint16 *pnArray;
	COMBIN_TYPE combinType;
	uint16 wMPCnt;
	uint32 tmpDI;
	
	uint8 byDISetsCnt;
	const TDI2Size *pFirstDI2Size;
	AFN_TYPE at;

	uint32 dwTaskNo;					//任务号
	uint32 dwNeedArrySize;//每次循环的最大需求
	uint16 wCurFrameSelfCnt;//当前帧的数据组数
	uint16 wNextFrameSelfCnt;//下一帧的数据组数
}TCSG_LoopInfo;
#if (MOS_MSVC)
#pragma pack()
#endif
void DealAfn0D(TCSG_FULL_FRAME_AFN_BASE	*pAfnBase);
uint32 GetAfn0DDISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MoveNextAfn0D( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MovePreAfn0D( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
BOOL sys_afn0d_GetDataIdInfo(uint32 dataid,TSize_dataset *pDataSet);
uint8 sys_GetBlockDataIdAndIndex(uint32 dataid,uint32 *poutid);
uint8 IsExistSignBit(uint32 dataid);
#endif
