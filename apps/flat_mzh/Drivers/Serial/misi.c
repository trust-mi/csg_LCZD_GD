#include "__def.h"
#include "usrfunc.h"
#include <stdlib.h>
#include <string.h>
#include "usros.h"
#include "Flat_MZH.h"
#include "misi.h"
#include "serial.h"
#include "hal.h"
TSerialDrv *gpSerialDrv[MAX_SERIAL_NUM]={NULL};
extern int serialMQTTWrite(uint32 dwPortOAD,uint8 *pBuf,int32 dataLen,uint16 wCharTimeout,uint16 wFrameTimeOut);
extern int btMQTTWrite(uint16 wPortNo,uint8 *pBuf,int32 dataLen);

uint8 Txd_GetAChar(uint32 wPortNo)
{ 
TSerialDrv *pSDrv;	
TSerialBuf *pTxd;
uint8 Rc;
	
	pSDrv=gpSerialDrv[wPortNo];
	pTxd=&pSDrv->Txd;

	Rc=pTxd->pBuf[ pTxd->dwReadPtr ];
	pTxd->dwReadPtr++;
	pTxd->dwReadPtr%=pTxd->dwBufSize; 
	return Rc;
}

uint32 Txd_GetChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{
TSerialDrv *pSDrv;
TSerialBuf *pTxd;
uint32 i,dwBufLen;
	
	pSDrv=gpSerialDrv[wPortNo];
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

void Txd_PutAChar(uint32 wPortNo,uint8 ch)
{ 
TSerialDrv *pSDrv;	
TSerialBuf *pTxd;

	pSDrv=gpSerialDrv[wPortNo];
	pTxd=&pSDrv->Txd;

	pTxd->pBuf[ pTxd->dwWritePtr ]=ch;
	pTxd->dwWritePtr++;
	pTxd->dwWritePtr%=pTxd->dwBufSize; 
}

uint32 Txd_PutChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{ 
TSerialDrv *pSDrv;	
TSerialBuf *pTxd;
uint32 dwBufLen;
uint32 i;

	pSDrv=gpSerialDrv[wPortNo];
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

void Rxd_PutAChar(uint32 wPortNo,uint8 ch)
{ 
TSerialDrv *pSDrv;	
TSerialBuf *pRxd;

	pSDrv=gpSerialDrv[wPortNo];
	pRxd=&pSDrv->Rxd;

	pRxd->pBuf[ pRxd->dwWritePtr ]=ch;
	pRxd->dwWritePtr++;
	pRxd->dwWritePtr%=pRxd->dwBufSize; 
}

uint32 Rxd_PutChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{
TSerialDrv *pSDrv;	
TSerialBuf *pRxd;
uint32 i;

	pSDrv=gpSerialDrv[wPortNo];
	pRxd=&pSDrv->Rxd;
	for(i=0;i<dwLen;i++)
	{
		pRxd->pBuf[ pRxd->dwWritePtr ]=pBuf[i];
		pRxd->dwWritePtr++;
		pRxd->dwWritePtr%=pRxd->dwBufSize; 
	}
	return dwLen;
}

uint32 Rxd_GetChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen)
{ 
TSerialDrv *pSDrv;	
TSerialBuf *pRxd;
uint32 dwBufLen;
uint32 i;

	pSDrv = gpSerialDrv[wPortNo];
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

uint32 MisiOpen(uint16 wPortType,uint16 wPortNo,TSerialCfg *pCfg)
{	
void *p;
TSerialDrv *pSDrv;
	
	if(wPortNo >= MAX_SERIAL_NUM)
	{
		Trace("serial PortNo[%d]_Max[%d] err!!!",wPortNo,MAX_SERIAL_NUM);
	}
	//为当前端口信息分配内存
	p=MemAlloc(sizeof(TSerialDrv));
	if(NULL == p)
		return 2;
	gpSerialDrv[wPortNo]=(TSerialDrv*)p;	
	pSDrv=gpSerialDrv[wPortNo];
	pSDrv->nfd	= -1;
	p= MemAlloc(TXDBUFLEN);
	if(NULL == p)
	{
		MemFree(gpSerialDrv[wPortNo]);
		return 3;
	}	
	pSDrv->Txd.pBuf	= (uint8*)p;
	pSDrv->Txd.dwBufSize = TXDBUFLEN;	
	p= MemAlloc(RXDBUFLEN);
	if(NULL == p)
	{
		MemFree(gpSerialDrv[wPortNo]);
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
	SerialReset(wPortNo);    	
	pSDrv->m_hApp	= os_GethTask();
	pSDrv->dwValid	= DRV_SERIAL_VALID;
	return 0;
}

uint32 MisiWrite(uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen,uint32 dwMode)
{
	uint32 dwRealLen;
	TSerialDrv *pSDrv;	
	TSerialBuf *pTxd;
	TSerialMsgCtrl *pMsgCtrl;	
	
	pSDrv=gpSerialDrv[wPortNo];
#if(ECU && VER_2022)
	if(pSDrv->Cfg.byType == MT_UART_MANG)
	{
//		uint32 dwPortOAD = 0xF2010201+wPortNo;
		uint16 wUART_MANGCommIdle=100;
		uint16 wTime,wDiff=0;
		//字符间超时时间
		//if((pSDrv->Cfg.wUART_MANGCommIdle >= 50)&&(pSDrv->Cfg.wUART_MANGCommIdle <= 1000))
		//	wUART_MANGCommIdle	= pSDrv->Cfg.wUART_MANGCommIdle;
        wTime = (uint16)(GetMSecs() & 0xFFFF);
		wDiff = (uint16)(wTime - pSDrv->Cfg.wUART_MANGFrameTimeout);
        if(wDiff >= wUART_MANGCommIdle)
			wUART_MANGCommIdle = 0;
		else
			wUART_MANGCommIdle = (uint16)(wUART_MANGCommIdle - wDiff);
		serialMQTTWrite(MDW2(wPortType,wPortNo),pBuf,(int32)dwLen,wUART_MANGCommIdle,pSDrv->Cfg.wUART_MANGFrameTimeout);
		pSDrv->Cfg.wUART_MANGFrameTimeout = wTime;
#if(MOS_LINUX)
		if(NULL != pSDrv->pHalLed)
		{
			LED_INDEX_E index[]={EMLED_485IT,EMLED_485IIT};
			LED_ON_OFF_RATIO_E ledRatio={0};
			if(wPortNo < 2)//只有本体2路的灯受控
			{
				pSDrv->LedTDelay[wPortNo]	= 3;
				pSDrv->pHalLed->led_state_set(pSDrv->pHalLed,index[wPortNo],LED_ON,COM_MODE,&ledRatio,0);
			}
		}
#endif
		return dwLen;
	}
	else if(pSDrv->Cfg.byType == MT_BT)
	{
		btMQTTWrite((uint16)wPortNo,pBuf,(int32)dwLen);
	}
#endif
	pTxd = &pSDrv->Txd;	
	dwRealLen=Txd_PutChars(wPortNo,pBuf,dwLen);
	pMsgCtrl=&gpSerialDrv[wPortNo]->MsgCtrl;
	pTxd->dwIdleCnt=0;
	if(dwRealLen != dwLen)
		pMsgCtrl->dwWriteCont = dwLen - dwRealLen;
	pMsgCtrl->dwRealCommIdle = pMsgCtrl->dwCommIdle;
	return dwRealLen;
}

uint32 MisiRead(uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen)
{
TSerialDrv *pSDrv;	
uint32 dwRealLen=0;
	
	pSDrv=gpSerialDrv[wPortNo];
	if(NULL != pSDrv)
	{
		dwRealLen=Rxd_GetChars(wPortNo,pBuf,dwLen);
	}	
	return dwRealLen;
}

uint32 MisiCtrl(uint16 wPortType,uint16 wPortNo,uint32 EventID,size_t EventValue)
{
TSerialDrv *pSDrv=gpSerialDrv[wPortNo];
TSerialMsgCtrl *pMsgCtrl;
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
			pSDrv->Cfg.wUART_MANGFrameTimeout	= pCfg->wUART_MANGFrameTimeout;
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
	case MCC_GETCOMMCFG:
		pCfg	= (TSerialCfg *)EventValue;
		if(NULL != pCfg)
		{//!!!!!!只更新 byCharSize | dwBaud | dwFlags  
			memcpy(pCfg,&pSDrv->Cfg,sizeof(TSerialCfg));			
		}
		break;
	}
	return TRUE;
}
