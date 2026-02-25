///////////////////////////////////////////////////////////////
//	文 件 名 :MCJT188.c
//	文件功能 :CJT188规约 水表热表
//	作    者 : 马玉可
//	创建时间 : 2022年1月20日
//	项目名称 ：Apps
//	操作系统 :  
//	备    注 : 累计流量
//	历史记录：
///////////////////////////////////////////////////////////////
#include "MCJT188.h"
#ifdef MD_MCJT188
 
static const TOad_CJ188_tab OAD_Tab[]={
	{0x25000200,0x901F},
};

static BOOL real_Oad2DI(uint32 oad,uint16 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(OAD_Tab);wI++)
	{
		if(OAD_Tab[wI].oadd == oad)
		{
			pListDI[byRc++] = OAD_Tab[wI].wDI;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

static BOOL _mcjt188_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 1000;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 600;	//字符最大间隔
	pCfg->dwRxDelayMax	= 3000; //对方最长等待时间
	pCfg->dwAPPSize		= sizeof(TMCJT188);
	return TRUE;
}

uint16 Tx_MCJ188_Read(BOOL bRejust,uint16 wDI,uint8 *pAddr,uint8 byType,uint8 *pOutBuf)
{
TMCJT188Fm *pTxFm;
uint8 *pBuf;

	memset(pOutBuf,0xFE,4);
	pTxFm=(TMCJT188Fm *)&pOutBuf[4];
	pBuf=(uint8 *)(pTxFm+1);
	pTxFm->byS68	= 0x68;
	pTxFm->byType   = byType;
#if(VER_2022)
	{uint8 i;
		for (i=0;i<7;i++)
			pTxFm->Addr[i] = pAddr[6-i];
	}
#else	
	memcpy(pTxFm->Addr,pAddr,7);
#endif
	pTxFm->byCtrl	 = 1;
	pTxFm->byDataLen = 3;
	if(!bRejust)
	{
		pBuf[0]	= LOBYTE(wDI);
		pBuf[1]	= HIBYTE(wDI);
	}
	else
	{
		pBuf[0]	= HIBYTE(wDI);
		pBuf[1]	= LOBYTE(wDI);
	}
	pBuf[2]		= 0;
	pBuf[3]     = CheckSum(&pTxFm->byS68,14);
	pBuf[4]     = 0x16;
	return 20;
}

static BOOL _mcjt188_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMCJT188 *pApp=(TMCJT188 *)pFramePara->App;
uint16 wOffset=0;
uint8 byI,byJ,byNum,byTxFrame=0;

	*fNext	= 0;	
	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	memset(pApp->CJInfo,0,sizeof(pApp->CJInfo));
	pApp->byNum	= 0;
	pApp->byMeterType = pFramePara->byUsrType;
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{//实时数据或者由实时转冻结
			byNum=ArraySize(pApp->DI);
			if(real_Oad2DI(pFramePara->txOads[byI],&pApp->CJInfo[pApp->byNum].DI[0],&byNum))
			{
				if(pFramePara->realTxOadNum)
				{
					if((byNum+byTxFrame) > pFramePara->byMaxFrame)
					{//缓冲不足
						break;
					}
				}
				pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
				for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
				{
					if(byTxFrame >= pFramePara->byMaxFrame)
						break;
					byTxFrame++;
					wOffset	+= Tx_MCJ188_Read(pApp->bRetry,pApp->CJInfo[pApp->byNum].DI[byJ],pSa->addr,pApp->byMeterType,&pBuf[wOffset]);
				}
				pApp->CJInfo[pApp->byNum].byDINum = byNum;
				pApp->bRetry = TRUE;//未收到时重读
				pFramePara->realTxOadNum++;
			}
			else
			{//该OAD没有对应的DI
				pFramePara->realTxOadNum++;
				pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
			}
		}
		pApp->byNum++;		
	}		
	*pwFrameLen	= wOffset;
	return (pFramePara->realTxOadNum != 0);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _SearchHead188
//	函数功能 : 188格式判定
//	处理过程 :
//	备    注 : 0x901F或者0x1F90是固定的
//	作    者 : 马玉可
//	时    间 : 2022年1月20日
//	返 回 值 : uint32
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint32 _SearchHead188(uint8 *pBuf,uint32 dwLen,uint8 Offset,uint8 Key)
{
uint8 *Buf = pBuf;
uint16 wDI;
uint32 dwI;
uint32 Len=0;

	if(Buf==NULL)
		return Len;
	if(Offset>dwLen)
		return Len;
	Len = Offset;
	for(dwI=0;dwI<(dwLen-Len);dwI++)
	{
		if(Buf[Offset+dwI]==Key)
		{
			wDI = MW(Buf[Offset+dwI+11],Buf[Offset+dwI+12]);
			if((wDI==0x901F) || (wDI==0x1F90))
				return dwI;
		}
	}
	return dwI;
}

uint32 mcjt188_SearchFrame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMCJT188Fm *pRxFm;
uint8 *pBuf=(uint8 *)hBuf;
uint32 dwFmLen,dwRc,dwOffset=0,dwDataLen=dwLen;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_RX188_SIZE)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		dwRc = _SearchHead188(&pBuf[dwOffset],dwDataLen,0,0x68);
		if(dwRc)
		{
			dwOffset	+= dwRc;
			continue;
		}
		pRxFm	= (TMCJT188Fm *)&pBuf[dwOffset];
		//检验帧长度是否合格
		dwFmLen = pRxFm->byDataLen + FM188_HEAD + FM188_TAIL;
		if(dwFmLen > MAX_RX188_SIZE)
		{
			dwOffset++;
			continue;
		}
		if(dwFmLen > dwDataLen)
		{
			if(bForce)
			{
				dwOffset++;
				continue;
			}
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		//判断传送方向
		if(byDirect)
		{//发送
			if(pRxFm->byCtrl&0x80)
			{
				dwOffset++;
				continue;
			}
		}
		else if((pRxFm->byCtrl&0x80) == 0)
		{
			dwOffset++;
			continue;
		}
		//检验校验是否合格
		if(pBuf[pRxFm->byDataLen+dwOffset+FM188_HEAD] != CheckSum(&pBuf[dwOffset],pRxFm->byDataLen + FM188_HEAD))
		{
			dwOffset++;
			continue;
		}
		if(pBuf[dwOffset+pRxFm->byDataLen+1+FM188_HEAD] != 0x16 )
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_Water_Meter
//	函数功能 : 水表数据接收处理
//	处理过程 :
//	备    注 : 原始数据2位小数,规定25000200是4位小数,故数据乘100
//	作    者 : 马玉可
//	时    间 : 2022年1月20日
//	返 回 值 : void
//	参数说明 : HPARA pPara,
//				uint16 wMPNo,
//				uint8 *pBuf   uint8 byLen
///////////////////////////////////////////////////////////////
void Rx_Water_Meter(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
uint32 dwData = 0;
uint16 len = 0;
uint8 data[30] = {0};

	if(byLen>=22)
	{
		pBuf += 3;//0x1F 0x90 0x01
		dwData		= MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwData))
		{
			dwData = DWBcd2Bin(dwData)*100;
			data[len++] = dt_double_long_unsigned;
			len += gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
		}
		else
			data[len++] = dt_null;
		gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25000200, data, len);
		pBuf += 17;//累计、结算日、当前时间
		len = 0;
		data[len++] = dt_structure;
		data[len++] = 2;
		data[len++] = dt_enum;
		if((pBuf[0]&0x03)==2)
			data[len++] = dt_null;
		else
			data[len++] = pBuf[0]&0x03;
		data[len++] = dt_enum;
		data[len++] = (pBuf[0]>>2)&BIT0;
		gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25060200, data, len);
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_Hot_Meter
//	函数功能 : 热表数据接收处理
//	处理过程 :
//	备    注 : 热表没有累计热量，拿结算日顶替
//	作    者 : 马玉可
//	时    间 : 2022年1月20日
//	返 回 值 : void
//	参数说明 : HPARA pPara,
// 热表数据: 单位有在数据前面和后面的区分
///////////////////////////////////////////////////////////////
void Rx_Hot_Meter(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
uint32 dwData = 0;
uint16 len = 0;
uint8 byI,data[30] = {0};

	if(byLen>=0x2E)
	{
		pBuf += 3;//90 1F 01
		{// 结算日热量
			dwData = MDW(pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
			if(IsBCD(dwData))
			{
				dwData = DWBcd2Bin(dwData);
				data[len++] = dt_double_long_unsigned;
				len += gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
			}
			else
				data[len++] = dt_null;
			gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25020200, data, len);
			pBuf += 5;
		}
		pBuf += 5;//当前热量
		{//热功率
			len = 0;
			dwData = MDW(pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
			if(IsBCD(dwData))
			{
				dwData = DWBcd2Bin(dwData);
				data[len++] = dt_double_long_unsigned;
				len += gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
			}
			else
				data[len++] = dt_null;
			gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25030200, data, len);
			pBuf += 5;
		}
		pBuf += 5;//瞬时流量
		{//累计流量
			len = 0;
			dwData = MDW(pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
			if(IsBCD(dwData))
			{
				dwData = DWBcd2Bin(dwData)*100;
				data[len++] = dt_double_long_unsigned;
				len += gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
			}
			else
				data[len++] = dt_null;
			gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25000200, data, len);
			pBuf += 5;
		}
		{//进水 回水温
			len = 0;
			data[len++] = dt_structure;
			data[len++] = 2;
			for(byI=0;byI<2;byI++)
			{
				dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
				if(IsBCD(dwData))
				{
					dwData = DWBcd2Bin(dwData);
					data[len++] = dt_double_long_unsigned;
					len += gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
				}
				else
					data[len++] = dt_null;
				pBuf += 3;
			}
			gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25050200, data, len);
		}
		{//累计工作时间
			len = 0;
			dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			if(IsBCD(dwData))
			{
				dwData = DWBcd2Bin(dwData);
				data[len++] = dt_double_long_unsigned;
				len += gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
			}
			else
				data[len++] = dt_null;
			gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25040200, data, len);
			pBuf += 3;
		}
		pBuf += 7;//表计实时时间
		{//状态ST
			len = 0;
			data[len++] = dt_structure;
			data[len++] = 2;
			data[len++] = dt_enum;
			if((pBuf[0]&0x03)==2)
				data[len++] = dt_null;
			else
				data[len++] = pBuf[0]&0x03;
			data[len++] = dt_enum;
			data[len++] = (pBuf[0]>>2)&BIT0;
			gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25060200, data, len);
			pBuf += 2;
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _RxMonitor_Real
//	函数功能 : 实时数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年1月20日
//	返 回 值 : void
//	参数说明 : HPARA pPara,
//				uint16 wMPNo,
//				uint8 *pBuf
///////////////////////////////////////////////////////////////
static void _RxMonitor_Real(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMCJT188 *pApp=(TMCJT188 *)pFramePara->App;
uint8 byI;
TMCJT188Fm *pRxFm=(TMCJT188Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 byType;
uint8 OldValue[60],Len;
TTime tTime;
DATETIME_S dt_time;

	pFramePara->rxValid	= 1;
	pApp->bRetry = FALSE;
	byType = pRxFm->byType;
	if(pFramePara->byReal_Frz && (pApp->byFreshFrzTime == 0))
	{//一轮接收只写一次
		Len	 = 0;
		pApp->byFreshFrzTime	= 1;
		Sec2Time(pFramePara->dwDataReqTime,&tTime);
		OldValue[Len++] = dt_datetime_s;
		dt_time.year  = tTime.wYear;
		dt_time.month = tTime.Mon;
		dt_time.day   = tTime.Day;
		dt_time.hour  = tTime.Hour;
		dt_time.minute = tTime.Min;
		dt_time.second = 0;
		Len	+= gdw698buf_DATETIME_S(&OldValue[Len],&dt_time,TD21);
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,OldValue,Len);
	}
	for(byI=0;byI<pApp->byNum;byI++)
	{
		if(pApp->CJInfo[byI].oadd == 0xFFFFFFFF)
			continue;
		break;
	}
	switch(byType)
	{
	case 0x10: Rx_Water_Meter(pFramePara,wMPNo,pRxData,pRxFm->byDataLen);	return;
	case 0x20: Rx_Hot_Meter(pFramePara,wMPNo,pRxData,pRxFm->byDataLen);return;
	case 0x30: return;
	default:
		Trace("Meter type %x unKnow!!!",byType);
		break;
	}
}

static void _mcjt188_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint16 wMPNo,i;
TSA sa={0};

	for(i=0;i<7;i++)
	{
#if VER_2022
		sa.addr[6-i] = pBuf[i+2];
#else
		sa.addr[i] = pBuf[i+2];
#endif
	}

	if(memcmp(pAddr,sa.addr,7) == 0)
	{
		sa.len	= 6;
		memcpy(sa.addr,pAddr,7);
		if(!TSA2MPSeqNo(&sa,0,&wMPNo))
			return;
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{
			_RxMonitor_Real(pPara,wMPNo,pBuf);
		}
	}
	else
		Trace("Receive address [%02x%02x%02x%02x%02x%02x] frame!!!",pBuf[7],pBuf[6],pBuf[5],pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
}

void gy_MCJT188(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)_mcjt188_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)_mcjt188_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)mcjt188_SearchFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)_mcjt188_TxMonitor;
}
#endif
