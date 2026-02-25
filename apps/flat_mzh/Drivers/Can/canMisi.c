#include "__def.h"
#include "usrfunc.h"
#include <stdlib.h>
#include <string.h>
#include "usros.h"
#include "Flat_MZH.h"
#include "../Serial/misi.h"
#include "canMisi.h"
#include "can.h"
TCanDrv *gpCanDrv[MAX_CAN_NUM+MAX_BUS_NUM+1]={NULL};
extern int serialMQTTWrite(uint32 dwPortOAD,uint8 *pBuf,int32 dataLen,uint16 wCharTimeout,uint16 wFrameTimeOut);

uint32 canTxd_GetChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{
TCanDrv *pSDrv;
TCanBuf *pTxd;
uint32 i,dwBufLen;
	
	pSDrv=gpCanDrv[wPortNo];
	pTxd=&pSDrv->Txd;
	dwBufLen=GetUsedSize(pTxd->dwReadPtr,pTxd->dwWritePtr,pTxd->dwBufSize);
	
	if(dwLen>dwBufLen)
	  dwLen=dwBufLen;
	
	for(i=0;i<dwLen;i++)
	{
		pBuf[i]=pTxd->pBuf[ pTxd->dwReadPtr ];
		pTxd->dwReadPtr++;
		pTxd->dwReadPtr%=pTxd->dwBufSize; 
	}
	return dwLen;
}

static uint32 _Txd_PutChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{ 
TCanDrv *pSDrv;	
TCanBuf *pTxd;
uint32 dwBufLen;
uint32 i;

	pSDrv=gpCanDrv[wPortNo];
	pTxd=&pSDrv->Txd;
	dwBufLen=GetFreeSize(pTxd->dwReadPtr,pTxd->dwWritePtr,pTxd->dwBufSize);
	if(dwLen > dwBufLen)	
	  dwLen	= dwBufLen;
	for(i=0;i<dwLen;i++)
	{
		pTxd->pBuf[ pTxd->dwWritePtr ]=pBuf[i];
		pTxd->dwWritePtr++;
		pTxd->dwWritePtr%=pTxd->dwBufSize; 
	}
	return dwLen;	
}

uint32 canRxd_PutChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{
TCanDrv *pSDrv;	
TCanBuf *pRxd;
uint32 i;

	pSDrv=gpCanDrv[wPortNo];
	pRxd=&pSDrv->Rxd;
	for(i=0;i<dwLen;i++)
	{
		pRxd->pBuf[ pRxd->dwWritePtr ]=pBuf[i];
		pRxd->dwWritePtr++;
		pRxd->dwWritePtr%=pRxd->dwBufSize; 
	}
	return dwLen;
}

static uint32 _Rxd_GetChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{ 
TCanDrv *pSDrv;	
TCanBuf *pRxd;
uint32 dwBufLen;
uint32 i;

	pSDrv = gpCanDrv[wPortNo];
	pRxd = &pSDrv->Rxd;
	dwBufLen = GetUsedSize(pRxd->dwReadPtr,pRxd->dwWritePtr,pRxd->dwBufSize);

	if(dwLen>dwBufLen)	
	  dwLen=dwBufLen;
	for(i=0;i<dwLen;i++)
	{
		pBuf[i]=pRxd->pBuf[ pRxd->dwReadPtr ];
		pRxd->dwReadPtr++;
		pRxd->dwReadPtr%=pRxd->dwBufSize; 
	}
	return dwLen;	
}

uint32 canMisiOpen(uint16 wPortType,uint16 wPortNo,TSerialCfg *pCfg)
{	
void *p;
TCanDrv *pSDrv;
	
	if(wPortNo >= MAX_CAN_NUM+MAX_BUS_NUM)
	{
		Trace("can PortNo[%d]_Max[%d] err!!!",wPortNo,MAX_CAN_NUM);
		return 1;
	}
	//为当前端口信息分配内存
	p=MemAlloc(sizeof(TCanDrv));
	if(NULL == p)
		return 2;
	gpCanDrv[wPortNo]=(TCanDrv*)p;	
	pSDrv=gpCanDrv[wPortNo];
	pSDrv->nfd	= -1;
	p= MemAlloc(TXDBUFLEN);
	if(NULL == p)
	{
		MemFree(gpCanDrv[wPortNo]);
		return 3;
	}	
	pSDrv->Txd.pBuf	= (uint8*)p;
	pSDrv->Txd.dwBufSize = TXDBUFLEN;	
	p= MemAlloc(RXDBUFLEN);
	if(NULL == p)
	{
		MemFree(gpCanDrv[wPortNo]);
		MemFree(pSDrv->Txd.pBuf);
		return 3;
	}	
	pSDrv->Rxd.pBuf = (uint8*)p;
	pSDrv->Rxd.dwBufSize = RXDBUFLEN;
	
	//保存端口配置
	memcpy(&pSDrv->Cfg,pCfg,sizeof(TSerialCfg));
	if(pSDrv->Cfg.dwBaud == 0)
		pSDrv->Cfg.dwBaud	= 9600;
	pSDrv->dwBreakTime	= 30;//.(1000*3*11)/pSDrv->Cfg.dwBaud+10;
	pSDrv->wResetTime	= 100;
	CanReset(wPortNo);    	
	pSDrv->m_hApp	= os_GethTask();
	return 0;
}

uint32 canMisiWrite(uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen,uint32 dwMode)
{
	uint32 dwRealLen;
	TCanDrv *pSDrv;	
	TCanBuf *pTxd;
	TCanMsgCtrl *pMsgCtrl;	

	pSDrv=gpCanDrv[wPortNo];
#if(VER_2022)
	if(pSDrv->Cfg.byType == MT_UART_MANG)
	{
		uint32 dwPortOAD;
		uint16 wUART_MANGCommIdle=500;
		//字符间超时时间
		if((pSDrv->Cfg.wUART_MANGCommIdle >= 50)&&(pSDrv->Cfg.wUART_MANGCommIdle <= 1000))
			wUART_MANGCommIdle	= pSDrv->Cfg.wUART_MANGCommIdle;
		
		if(wPortNo<MAX_CAN_NUM)
			dwPortOAD = 0xF2210201+wPortNo;
		else
			dwPortOAD = 0xF2200201+wPortNo-MAX_CAN_NUM;
		serialMQTTWrite(dwPortOAD,pBuf,(int32)dwLen,wUART_MANGCommIdle,pSDrv->Cfg.wUART_MANGFrameTimeout);	
		return dwLen;
	}
#endif
	pTxd = &pSDrv->Txd;	
	dwRealLen=_Txd_PutChars(wPortNo,pBuf,dwLen);
	pMsgCtrl=&gpCanDrv[wPortNo]->MsgCtrl;
	pTxd->dwIdleCnt=0;
	if(dwRealLen != dwLen)
		pMsgCtrl->dwWriteCont = dwLen - dwRealLen;
	pMsgCtrl->dwRealCommIdle = pMsgCtrl->dwCommIdle;
	return dwRealLen;
}

uint32 canMisiRead(uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen)
{
TCanDrv *pSDrv;	
uint32 dwRealLen=0;
	
	pSDrv=gpCanDrv[wPortNo];
	if(NULL != pSDrv)
		dwRealLen=_Rxd_GetChars(wPortNo,pBuf,dwLen);
//.if(dwRealLen)
//.TraceHex("Rx",pBuf,dwRealLen);
	return dwRealLen;
}

uint32 canMisiCtrl(uint16 wPortType,uint16 wPortNo,uint32 EventID,size_t EventValue)
{
TCanDrv *pSDrv=gpCanDrv[wPortNo];
TCanMsgCtrl *pMsgCtrl;
TSerialCfg *pCfg;
int i;
	
	if(NULL == pSDrv)
		return FALSE;
	pMsgCtrl=&pSDrv->MsgCtrl;
	switch(EventID)
	{
	case MCC_ReadComm:
		if(EventValue > RXDBUFLEN)
			EventValue = RXDBUFLEN/2;
		pMsgCtrl->dwReadComm = (uint32)EventValue;
		break;
	case MCC_WriteComm:
		if(EventValue > TXDBUFLEN)
			EventValue = TXDBUFLEN/2;
		pMsgCtrl->dwWriteComm = (uint32)EventValue;
		break;
	case MCC_CommIdle:
		pMsgCtrl->dwCommIdle = (uint32)EventValue;
		break;
	case MCC_CommTxdIdle:
		pMsgCtrl->dwCommTxdIdle = (uint32)EventValue;
		break;
	case MCC_CFGCOMM:
		pCfg	= (TSerialCfg *)EventValue;
		if(NULL != pCfg)
		{
			if((pSDrv->Cfg.dwBaud==pCfg->dwBaud)
				&&(pSDrv->Cfg.byCharSize == pCfg->byCharSize)
				&&(pSDrv->Cfg.dwFlags == pCfg->dwFlags))
				break;
		}
	case MCC_INITCOMM:
		pCfg	= (TSerialCfg *)EventValue;
		if(NULL != pCfg)
		{//!!!!!!只更新 byCharSize | dwBaud | dwFlags  
			pSDrv->Cfg.byCharSize	= pCfg->byCharSize;
			pSDrv->Cfg.dwBaud		= pCfg->dwBaud; 
			pSDrv->Cfg.dwFlags		= pCfg->dwFlags;
			pSDrv->dwBreakTime		= 30;//(1000*3*11)/pSDrv->Cfg.dwBaud+10;			
			pSDrv->Cfg.wUART_MANGCommIdle	= pCfg->wUART_MANGCommIdle;
			pSDrv->Cfg.wUART_MANGFrameTimeout= pCfg->wUART_MANGFrameTimeout;			
		}
		pSDrv->Rxd.dwReadPtr	= pSDrv->Rxd.dwWritePtr;
		pSDrv->Rxd.dwReadPtr	%=pSDrv->Rxd.dwBufSize; 
		pSDrv->bResetOK		= FALSE;				
		for(i=0;i<200;i++)
		{
			os_Sleep(10);
			if(pSDrv->bResetOK)
				break;
		}
		break;
	}
	return TRUE;
}
