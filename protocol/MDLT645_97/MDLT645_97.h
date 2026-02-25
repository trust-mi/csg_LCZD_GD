#ifndef __MDLT645_97_H__
#define __MDLT645_97_H__
#include "gy.h"
#include "userdb.h"

#define MIN_RX64597FM_SIZE	12
#define LEN_64597FM_HEAD	10
#define LEN_64597FM_TAIL	2
#define	MAX_RX64597FM_SIZE	(230+LEN_64597FM_HEAD+LEN_64597FM_TAIL)

//控制字
#define ACKERROR		0x40
#define CTRL_BROADCAST	0x08//广播校时

typedef struct _TOad_DI97_tab{
	uint32 oadd;	
	uint16 dataID;	
}TOad_DI97_tab;

typedef struct _TDI97_spDIstab{
	uint32 DI;	
	uint32 spDI[4];	
	uint8  byNum;	
}TDI97_spDIstab;

#pragma pack(1)
typedef struct _TMDlt645_97Fm{
	uint8	byS68;				//起始68字符
	uint8	Addr[6];
	uint8   byE68;				//结束68字符
	uint8   byCtrl;				//控制字
	uint8	byDataLen;			//数据域长度
}TMDlt645_97Fm;
#pragma pack()

typedef struct _TM645_97CJInfo{
	uint32	oadd;	
	uint16	DI[5];
	uint8	byDINum;
	uint8	byRxValid;			//发送时清0
	//是否重试（对正反有功电能，如果集合召唤不回，需要用另外一种DI重新召读）
	uint8	byreTryDINo;
	uint8	byreTryDINum;
	uint32	reTryDI[5];	
}TM645_97CJInfo;

typedef struct _TMDLT645_97 {
	TSA		mpAddr;
	uint8	byFrameFlag;		//帧标识(BIT0-发送分帧,BIT1-接收无数据需重发另外一个DI)
	uint8	byStepx;			//第几个oad
	uint8	byStepy;			//oad中的第x个DI数据项
	uint8	byNum;
	uint16	DI[5];
	uint32  tempXLData[5];
	uint8   positiveFlag;//正负标识
	TM645_97CJInfo CJInfo[5];

	uint32	dwCurvFrzTime;		//曲线冻结时间	
	uint16	oldTxDI;

	uint8	byFreshFrzTime;
	TTime	meterTime;

//	uint32	DILst[50];				//645规约上送事件要抄读的DI个数
	uint8	byCJDINum;
	uint8	byCJDIRPtr;	
//	uint8	EventBuf[256];
	uint8	byRxDINum;
	uint8	byRxWptr;
//	uint8   byOldTMOffset;//1次抄多个时间点的时间偏移
}TMDLT645_97;

uint8 Tx_M645_97_Read(BOOL bAddPrefix,uint16 wDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
uint32 Search645_97Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
uint8 MDlt645_97_RxDeal(uint8 *pBuf,uint16 *pwRxDI,uint8 *pbyErr);
uint8 Tx_M645_97_Write(BOOL bAddPrefix,uint8 byCtrl,uint16 wDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
void mdlt645_97_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf);
BOOL mdlt645_97_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext);
BOOL Real_OAD2DI(uint32 oad,uint16 *pListDI,uint8 *pbyNum);
BOOL Month_OAD2DI(uint32 oad,uint16 *pListDI,uint8 *pbyNum);
BOOL mdlt97_TxNext(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext);
void Rx_97Date(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_97Time(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_Energy(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_Voltage(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_Current(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_P97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_Q97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_PE97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_XLData(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_XLTime(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void Rx_Status97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
void RxMonitor_RealData(HPARA pPara,uint16 wMPNo,uint8 *pBuf);

#endif
