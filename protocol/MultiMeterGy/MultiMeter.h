#ifndef __MULTIMETER_H__
#define __MULTIMETER_H__
#include "gy.h"
#include "userdb.h"

#define MIN_RXFM_SIZE	12
#define LEN_FM_HEAD		10
#define LEN_FM_TAIL		2
#define	MAX_RXFM_SIZE	(230+LEN_FM_HEAD+LEN_FM_TAIL)

//控制字
#define NODATA	0x40

typedef struct _TOadToDI_tab{
	uint32 oadd;	
	uint32 dataID;	
}TOadToDI_tab;

#pragma pack(1)
typedef struct _TMultiFmEx{
	uint8	byS68;				//起始68字符
	uint8	Addr[6];
	uint8   byE68;				//结束68字符
	uint8   byCtrl;				//控制字
	uint8	byDataLen;			//数据域长度
}TMultiFmEx;
#pragma pack()

typedef struct _TMCJInfo{
	uint32	oadd;	
	uint32	DI[5];
	uint8	byDINum;
	uint8	byRxValid;			//发送时清0
	uint8	byreTryDINum;
	uint32	reTryDI[5];	
}TMCJInfo;

typedef struct _TMDMeter {
	uint8	byNum;
	uint32	DI[5];
	TMCJInfo CJInfo[5];
	uint8	byDayFrzTimeCj;
	uint8	byDayFrzTimeValid;
}TMDMeter;

uint8 Tx_Read(uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
uint32 SearchOneFrame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
void rx_DealData(HPARA pPara,uint16 wMPNo,uint8 *pBuf);
void rx_DayData(HPARA pPara,uint16 wMPNo,uint8 *pBuf);
BOOL get_RealDI(uint32 oad,uint32 *pListDI,uint8 *pbyNum);
BOOL get_DayDI(uint32 oad,uint32 *pListDI,uint8 *pbyNum);
uint8 putDataToBuf(uint8 *pDes,uint8 byType,TSA *psa);
void rx_water_Data(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf);
void rx_hot_Data(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf);
void Rx_Data(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen,uint8 byDataType);
void rx_DayTM(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen);
#endif
