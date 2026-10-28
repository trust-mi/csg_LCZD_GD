#ifndef __MDLT645_H__
#define __MDLT645_H__
#include "gy.h"
#include "userdb.h"

#define MIN_RX645FM_SIZE	12
#define LEN_645FM_HEAD		10
#define LEN_645FM_TAIL		2
#define	MAX_RX645FM_SIZE	(230+LEN_645FM_HEAD+LEN_645FM_TAIL)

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
	uint8    byCtrl;				//控制字
	uint8	byDataLen;			//数据域长度
}TMDlt645Fm;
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
	uint8  byLastDays;
}TMDLT645;

uint8 Tx_M645_07_Read(BOOL bAddPrefix,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
uint32 Search645_07Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
//BOOL GetUpMeterEventDI(uint16 wMPNo,uint8 byMaxDINum,uint8 *pbyNum,uint8 *pDIBuf);
uint8 MDlt645_07_RxDeal(uint8 *pBuf,uint32 *pdwRxDI,uint8 *pbyErr);
//uint8 GetMeterEventTypeNum(void);
uint8 Tx_M645_07_Write(BOOL bAddPrefix,uint8 byCtrl,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
void Rx_MonVolRate(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
#endif
