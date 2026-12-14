#ifndef __MCSG645_H__
#define __MCSG645_H__
#include "gy.h"
#include "userdb.h"

#define MIN_RX645FM_SIZE	12
#define LEN_645FM_HEAD		10
#define LEN_645FM_TAIL		2
#define	MAX_RX645FM_SIZE	(230+LEN_645FM_HEAD+LEN_645FM_TAIL)
#define CCO_CURVE_POINTS_PER_FRAME  2
#define LOAD_GAP_CLASS_MAX  11
#define LOAD_GAP_RETRY_SEC  (4*3600)  //没抄到4小时重试一次

//控制字
#define NODATA				0x40
#define CTRL_W_BROADCAST	0x08//广播校时

typedef struct _TOad_DI07_tab{
	uint32 oadd;	
	uint32 dataID;	
}TOad_DI07_tab;

typedef struct _TDI07_spDIstab{
	uint32 DI;	
	uint32 spDI[4];	
	uint8  byNum;	
}TDI07_spDIstab;

#pragma pack(1)
typedef struct _TMDlt645Fm{
	uint8	byS68;				//起始68字符
	uint8	Addr[6];
	uint8    byE68;				//结束68字符
	uint8    byCtrl;			//控制字
	uint8	byDataLen;			//数据域长度
}TMDlt645Fm;

typedef struct
{
	uint8	 byCS;
	uint8	 byE16;	
}T645Tail;

typedef struct _TCCOLoad{
    uint8	service_code;      //业务代码
	uint8	func_code;         //功能码
	uint8   meter_type;        //表类型
	uint8   start_time[5];     //起始点时间
	uint8   point_num;         //采集点数量
	uint8   interv;            //间隔
	uint8   id_num;            //数据项数量
	uint32  firstid;           //数据标识
	uint8   databuf[1];
}TCCOLoad;

#pragma pack()

//
typedef struct _TM645CJInfo{
	uint32	oadd;	
	uint32	DI[5];
	uint8	byDINum;
	uint8	byRxValid;			//发送时清0
	//是否重试（对正反有功电能，如果集合召唤不回，需要用另外一种DI重新召读）
	uint8	byreTryDINo;
	uint8	byreTryDINum;
	uint32	reTryDI[5];	
}TM645CJInfo;

typedef struct _TM645WalletFile {
	uint32 dwRemainAmount;		//剩余金额
	uint32 dwBuyTimes;			//购电次数
}TM645WalletFile;

typedef struct _TLoadDDInfo{
	uint8  validflag;
	uint16 mpno;
	uint32 frztime;
	uint32 apdd;
}TLoadDDInfo;

/* 同一测量点、同一冻结时间的正反向电能，到齐后一次写入 061006FF。
   多点采集窗口最多 12 个冻结时间。 */
#define M645_LOAD_DD_CACHE_NUM 12
#pragma pack(1)
typedef struct _TLoadDDPoint{
	uint32 frztime;
	uint32 ap;
	uint32 ar;
	uint8  apState;		/* 0未到，1有效，2无有效数据 */
	uint8  arState;
}TLoadDDPoint;
typedef struct _TLoadDDCache{
	uint16 mpno;
	uint8  num;
	TLoadDDPoint point[M645_LOAD_DD_CACHE_NUM];
}TLoadDDCache;
#pragma pack()

typedef struct _TMDLT645 {
	TSA		mpAddr;
	uint8	byFrameFlag;		//帧标识(BIT0-发送分帧,BIT1-接收无数据需重发另外一个DI)
	uint8	byStepx;			//第几个oad
	uint8	byStepy;			//oad中的第x个DI数据项
	uint8	byNum;
	uint32	DI[5];
	TM645CJInfo CJInfo[16];

	uint32	dwCurvFrzTime;		//曲线冻结时间
	uint32	dwCurvCjStep;		//曲线采集步聚
	uint32	dwCurvBlockValid;	//曲线块有效	
	uint32	oldTxDI;
	uint8	noCurvDataCount;
	uint8	haveCurvDataCount;
	uint8	curvNoData;
	uint8	byDayFrzTimeCj;
	uint8	byDayFrzTimeValid;

	uint8	byFreshFrzTime;
	TTime	meterTime;
	TM645WalletFile		meterWalletFile;

	uint32	DILst[50];				//645规约上送事件要抄读的DI个数
	uint8	byCJDINum;
	uint8	byCJDIRPtr;	
	uint8	EventBuf[256];
	uint8	byRxDINum;
	uint8	byRxWptr;
	uint8   byMonTimeCJ; //月冻结采集月末日冻结时
	uint8   byMonTimeValid;
	uint8   byDaysNum;
	uint8   byOldTMOffset;//1次抄多个时间点的时间偏移
	
	TMeterEsamPara tMeterPara;
	uint8   byLastDays;
	uint8	bySySlDx;		//失压失流断相第一次招测0~2值1有效
	uint32  dwOpenNum;
	uint32  dwOpenNum1;
	uint32	dwJLFailNum;
	uint32  dwXLClrNum;
	uint32  dwProgFlag;
	TLastProgInfo	 LastProgInfo;								//需要统计标志

	//采集过程信息
	uint8   isReceveDayTime; //是否收到日冻结时标响应帧
	uint32  last_cj_dataid;
	uint32  ccoRequestIds[9]; 	  /* 整个分段采集窗口内请求的数据标识。 */
	uint8   ccoValidPrefix[9];    /* 各请求DI从窗口起点连续有效的采样点数 */
	uint8   ccoRequestNum;        /* 本轮CCO请求的数据标识DI数量 */
	uint8   curveSplitMode;       /* 曲线拆帧模式：0-未拆帧，1-0610单点拆帧，2-0612每帧最多2点 */
	uint8   curveSplitIndex;      /* 当前拆分帧序号，从0开始 */
	uint8   curveSplitTotal;      /* 本轮需要发送的拆分帧总数 */
	uint16  curveSplitFlag;       /* 0610拆帧对应的采集标志，用于置位并触发下一帧 */
	uint16  curveSplitMpNo;       /* 当前拆帧所属的测量点编号 */
	uint32  curveSplitTaskTime;   /* 当前拆帧所属任务的执行时间，用于识别是否为同一轮任务 */
	uint32  curveSplitDataId;     /* 当前拆帧采集的数据标识DI */
	uint8   curveRequestNum;      /* 本次实际请求的点数 */
	uint8   curveSplitValid;      /* 正常任务拆帧中已完整回复的点数 */
    uint8   curveSplitEnergyValid; /* 电能块在全部拆分帧中均有效 */
	uint32  curveSplitBaseTime;   /* 本轮拆帧第一个采集点的存储时间，单位：分钟时间戳 */
    TLoadDDInfo ddInfo;      //小时冻结 05040101/05040201 暂存
    TLoadDDCache loadDd;     //曲线 06100601/06100602 按冻结时间暂存
	//全事件采集临时数据
    uint32  event_flag;      //事件标识
    uint8   event_inc_num;   //事件新增数量
	uint8   event_cur_idx;   //事件采集当前索引
}TMDLT645;
typedef struct _TLoadGapMap {
	uint32 dwCurveDI;   /* 任务中的0610数据标识 */
	uint32 dwGapDI;     /* 0x04000A02..0x04000A13 */
	uint8  byGapClass;  /* 1..13 */
}TLoadGapMap;

uint8 Tx_M645_07_Read(BOOL bAddPrefix,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
uint32 Search645_07Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
BOOL GetUpMeterEventDI(uint16 wMPNo,uint8 byMaxDINum,uint8 *pbyNum,uint8 *pDIBuf);
uint8 MDlt645_07_RxDeal(uint8 *pBuf,uint32 *pdwRxDI,uint8 *pbyErr);
uint8 Tx_M645_07_Write(BOOL bAddPrefix,uint8 byCtrl,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
void _SetEventIncInfo(TMasterFramePara *pPara,uint32 dataflag,uint8 incNum);
BOOL _IsEventID(uint8 type,uint32 dataId);
uint32 _EventProcess(TMasterFramePara *pPara,uint32 dataFlag,uint32 dataId);
BOOL M645_IsCurveCheckSupported(uint32 originalId);
void M645_CheckCurveRange(uint16 mpno,const uint32 *originalIds,uint8 num,const TCurveCheckRange *range,uint8 *valid);
void M645_ResetAllLoadGap(void);
void M645_ResetLoadGap(uint16 wMPNo);
BOOL M645_LoadLoadGapFromDb(uint16 wMPNo, uint8 byClass);

extern void WriteDD(uint16 wMPNo,uint32 dwNo,uint32 dwValue);
extern void  WriteYC(uint16 wMPNo,uint32 dwNo,int32 nValue);
extern void  WriteXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);
extern void WriteMeterCfg(uint16 wMPNo,uint32 dwNo,uint32 dwVal);
extern void WriteAIEx(uint16 wMPNo,uint32 dwNo,uint32 dwAI);
extern BOOL ReadAIEx(uint16 wMPNo,uint32 dwNo,uint32 *pdwAI);
extern void WriteDayXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);
extern void  WriteMonXL(uint32 dwNo,TXL *pXL);
extern void WritePre(uint16 wMPNo,uint32 dwNo,uint32 dwValue);
extern BOOL ReadPre(uint16 wMPNo,uint32 dwNo,uint32 *pValue);
extern void WriteDayDD(uint8 byLastDays,uint16 wMPNo,uint32 dwNo,uint32 dwValue);
extern void WriteMonDD(uint16 wMPNo,uint32 dwNo,uint32 dwValue);
extern void WriteMeterData(uint16 wMPNo,uint32 dwNo,uint32 dwVal);
extern void csgWriteAlm(WORD wMPNo,TCsgAlm *pAlm);
extern BOOL dealInfo(uint16 wMPNo,uint32 dwNo,uint32 dwVal);
extern void WriteOtherData(uint16 wMPNo,uint32 dwNo,uint32 dwVal);
#endif
