#ifndef __MHYW645_H__
#define __MHYW645_H__
#include "gy.h"
#include "userdb.h"

#define MIN_SPRXFM_SIZE	13
#define LEN_SPFM_HEAD	11
#define LEN_SPFM_TAIL	2
#define	MAX_RXFM_SIZE	(230+LEN_SPFM_HEAD+LEN_SPFM_TAIL)

//事件状态字
#define  RATIO_WARN   BIT0   //超过比差预警值
#define  RATIO_DIFF   BIT1   //超过比差异常值
#define  ANGLE_WARN   BIT2   //超过角差预警值
#define  ANGLE_DIFF   BIT3   //超过角差异常值
#define  REFCH_CHAN_NOSYNC  BIT4   //参考通道未进入同步状态
#define  REFCH_CHAN_LOWVOLTAGE   BIT5  //参考通道低电压
#define  CHAN_LOWVOLTAGE  BIT6  //有通道低电压
#define  ADC_FAULT          BIT9 //采样故障
#define  PPS_FAULT          BIT10  //pps同步故障
//控制字
#define NODATA				0x40

typedef struct _TOad_DI_Array{
	uint32 oadd;	
	uint32 dataID;	
}TOad_DI_Array;

#pragma pack(1)
typedef struct _TMHyw645TxFm{
	uint8	byS68;			//起始68字符
	uint8	Addr[6];
	uint8   byE68;			//结束68字符
	uint8   byCtrl;			//控制字
	uint8	byDataLen;		//数据域长度
}TMHyw645TxFm;

typedef struct _TMHyw645RxFm{
	uint8	byS68;			//起始68字符
	uint8	Addr[6];
	uint8   byE68;			//结束68字符
	uint8   byCtrl;			//控制字
	uint16	wDataLen;		//数据域长度
}TMHyw645RxFm;

#pragma pack()

typedef struct _THYW645CJInfo{
	uint32	oadd;	
	uint32	DI[5];
	uint8	byDINum;
	uint8	byRxValid;//发送时清0
}THYW645CJInfo;

typedef struct _TMHYW645 {
//	TSA		mpAddr;
	uint8	byFrameFlag;		//帧标识(BIT0-发送分帧,BIT1-接收无数据需重发另外一个DI)
//	uint8	byStepx;			//第几个oad
//	uint8	byStepy;			//oad中的第x个DI数据项
	uint8	byNum;
	uint32	DI[5];
	uint32  byFreshFrzTime;
	THYW645CJInfo CJInfo[5];
//	uint8	byCJDINum;
//	uint8	byRxDINum;
//	uint8	byRxWptr;
}TMHYW645;

typedef struct _TRefData{
	BOOL   bValid; //参考互感器数据有效
	TSA    tran_sa; //互感器地址
	uint32 vol[3]; //参考电压
	int32 phase[3];//参考相位
}TRefData;

BOOL mhyw645_GetGyCfg(TGyCfg *pCfg);
BOOL mhyw645_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext);
void mhyw645_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf);
uint32 SearchValid_Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
uint8 Tx_DI_Read(uint32 dwDI,uint32 dwSecs,uint8 *pAddr,uint8 *pOutBuf);
#endif
