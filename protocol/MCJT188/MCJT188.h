#ifndef __MCJT188_H__
#define __MCJT188_H__
#include "gy.h"
#include "userdb.h"

#define MAX_TX188_SIZE	20
#define MAX_RX188_SIZE	128
#define MIN_RX188_SIZE	13

#define FM188_HEAD  11
#define FM188_TAIL  2

typedef struct _TOad_CJ188_tab{
	uint32 oadd;	
	uint16 wDI;	//数据标识
}TOad_CJ188_tab;

typedef struct _TMCJ188CJInfo{
	uint32	oadd;
	uint16  DI[5];
	uint8   byDINum;
	uint8	byRxValid;			//发送时清0	
}TMCJ188CJInfo;


#pragma pack(1)
typedef struct _TMCJT188Fm{
	uint8	byS68;				//起始68字符
	uint8   byType;             //仪表类型
	uint8	Addr[7];
	uint8   byCtrl;				//控制字
	uint8	byDataLen;			//数据域长度
}TMCJT188Fm;
#pragma pack()

typedef struct _TMCJT188 {
	uint8	byNum;
	uint32  DI[5];
	uint8	byFreshFrzTime;
	uint8	byMeterType;
	BOOL    bRetry;
	TMCJ188CJInfo	CJInfo[5];		
}TMCJT188;

uint32 mcjt188_SearchFrame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
uint16 Tx_MCJ188_Read(BOOL bRejust,uint16 wDI,uint8 *pAddr,uint8 byType,uint8 *pOutBuf);
void Rx_Hot_Meter(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen);
void Rx_Water_Meter(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen);
#endif
