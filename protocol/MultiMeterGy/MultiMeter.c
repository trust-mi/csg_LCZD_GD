///////////////////////////////////////////////////////////////
//	文 件 名 :MultiMeterGy.c
//	文件功能 :山东多表规约实现
//	作    者 : 马玉可
//	创建时间 : 2022年4月20日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "MultiMeter.h"
#ifdef MD_MultiMeter

extern uint32 Search645_07Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
extern uint8 MDlt645_07_RxDeal(uint8 *pBuf,uint32 *pdwRxDI,uint8 *pbyErr);
const TOadToDI_tab RealOAD_Tab[]={
	{0x25000200,0x0001FF00 }
};

const TOadToDI_tab DayOAD_Tab[]={
	{0x25000200,0x05060101}
};

BOOL get_RealDI(uint32 oad,uint32 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(RealOAD_Tab);wI++)
	{
		if(RealOAD_Tab[wI].oadd == oad)
		{
			pListDI[byRc++]	= RealOAD_Tab[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

BOOL get_DayDI(uint32 oad,uint32 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(DayOAD_Tab);wI++)
	{
		if(DayOAD_Tab[wI].oadd == oad)
		{
			pListDI[byRc++]	= DayOAD_Tab[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

uint8 putDataToBuf(uint8 *pDes,uint8 byType,TSA *psa)
{
uint8 byI,byLen=0;

	if(pDes!=NULL)
	{
		pDes[byLen++] = byType;
		for( byI=0; byI<(psa->len+1); byI++ )
			pDes[byLen++] = psa->addr[byI];
	}
	return byLen;
}

static uint8 _put_data_type_to_Buf(uint32 dwData,uint8 *pDes)
{
uint8 Len = 0;

	if(IsBCD(dwData))
	{
		dwData = DWBcd2Bin(dwData);
		pDes[Len++] = dt_double_long_unsigned;
		Len	+= gdw698Buf_double_long_unsigned(&pDes[Len],&dwData,TD21);
	}
	else
		pDes[Len++] = dt_null;
	return Len;
}

void rx_water_Data(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf)
{
uint8 *pData = pBuf;
uint32 dwDD,len=0;
uint8 data[50] = {0};

	pData += 1;//单位
	dwDD = MDW(pData[3],pData[2],pData[1],pData[0]);
	len = _put_data_type_to_Buf(dwDD,data);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25000200, data, len);
	pData += 26;
	dwDD = MDW(0,pData[2],pData[1],pData[0]);//累计工作时间
	len = _put_data_type_to_Buf(dwDD,data);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25040200, data, len);
	pData += 10;
	//状态
	len = 0;
	data[len++] = dt_structure;
	data[len++] = 2;
	data[len++] = dt_enum;
	data[len++] = pData[0]&03;
	data[len++] = dt_enum;
	data[len++] = (pData[0]&BIT2)?1:0;
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25060200, data, len);
}

void rx_hot_Data(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf)
{
uint8 byI,*pData = pBuf;
uint32 dwDD,len=0;
uint8 data[50] = {0};

	pData += 5;//结算日热量
	pData += 1;
	dwDD = MDW(pData[3],pData[2],pData[1],pData[0]);//当前热量
	len = _put_data_type_to_Buf(dwDD,data);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25020200, data, len);
	//热功率
	pData += 4;
	pData += 1;
	dwDD = MDW(pData[3],pData[2],pData[1],pData[0]);
	len = _put_data_type_to_Buf(dwDD,data);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25030200, data, len);

	pData += 4;
	pData += 5;//流速
	pData += 1;
	dwDD = MDW(pData[3],pData[2],pData[1],pData[0]);//累计流量
	len = _put_data_type_to_Buf(dwDD,data);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25000200, data, len);
	//温度
	pData += 4;
	len = 0;
	data[len++] = dt_structure;	
	data[len++] = 2;
	for( byI=0; byI<2; byI++)
	{
		dwDD = MDW(0,pData[2],pData[1],pData[0]);
		if(IsBCD(dwDD))
		{
			dwDD = DWBcd2Bin(dwDD);
			data[len++] = dt_double_long_unsigned;
			len	+= gdw698Buf_double_long_unsigned(&data[len],&dwDD,TD21);
		}
		else
			data[len++] = dt_null;
		pData += 3;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25050200, data, len);
	//累计工作时间
	dwDD = MDW(0,pData[2],pData[1],pData[0]);
	len = _put_data_type_to_Buf(dwDD,data);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25040200, data, len);
	
	pData += 3;
	pData += 7;
	len = 0;
	data[len++] = dt_structure;
	data[len++] = 2;
	data[len++] = dt_enum;
	data[len++] = pData[0]&03;
	data[len++] = dt_enum;
	data[len++] = (pData[0]&BIT2)?1:0;
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad,0x25060200, data, len);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_Data
//	函数功能 : 数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年4月20日
//	返 回 值 : void
//	参数说明 : byDataType: 0:实时,1:日冻结
///////////////////////////////////////////////////////////////
void Rx_Data(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen,uint8 byDataType)
{
uint8 byMeterType;

	if(byLen<0x39)
		return;
	if(byDataType)
		pBuf += 8;//3个字节时标日月年,5个字节抄表时间
	else
		pBuf += 5;//5个0xEE
	byMeterType = pBuf[0];
	if(byMeterType==0x10)
		rx_water_Data(pPara,wMPNo,oad,&pBuf[1]);
	else
		rx_hot_Data(pPara,wMPNo,oad,&pBuf[1]);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : rx_DealData
//	函数功能 : 实时数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年4月20日
//	返 回 值 : void
//	参数说明 : 
///////////////////////////////////////////////////////////////
void rx_DealData(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDMeter *pApp=(TMDMeter *)pFramePara->App;
uint32 dwDI,dwOAD=0xFFFFFFFF;
uint8 byRLen,byErr,byI,byJ,byK;
TMultiFmEx *pRxFm=(TMultiFmEx *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[4];

	pFramePara->rxValid	= 1;
	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);
	if(byErr == 0)
	{
		for(byI=0;byI<pApp->byNum;byI++)
		{
			if(pApp->CJInfo[byI].oadd == 0xFFFFFFFF)
				continue;
			if(pFramePara->txOads[byI] != pApp->CJInfo[byI].oadd)
			{//发送和接收的OAD对不起来
				Trace("645应用数据单元[0x%08x]_[0x%08x]异常!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
				continue;
			}
			for(byJ=0;byJ<pApp->CJInfo[byI].byDINum;byJ++)
			{//根据DI反推到OAD
				if(pApp->CJInfo[byI].DI[byJ] == dwDI)
				{
					pApp->CJInfo[byI].byRxValid++;
					dwOAD	= pFramePara->txOads[byI];
					break;
				}
				//对诸如正反有功电量存在读不成功换一个DI读的情形
				for(byK=0;byK<pApp->CJInfo[byI].byreTryDINum;byK++)
				{
					if(pApp->CJInfo[byI].reTryDI[byK] == dwDI)
					{
						pApp->CJInfo[byI].byRxValid++;
						dwOAD	= pFramePara->txOads[byI];
						break;
					}
				}
			}
		}
		if(dwOAD == 0xFFFFFFFF)
		{
			Trace("645应用数据单元0x[%08x]未找到对应的oad!!!",dwDI);
			return;
		}
	}
	else
	{
		if(byErr != 1)
			Trace("645收到长度为[%d]的异常报文[%x]!!!",pBuf[9],dwDI);
		return;
	}
	switch(dwDI)
	{
	case 0x0001ff00:
		Rx_Data(pFramePara,wMPNo,dwOAD,pRead,byRLen,0);	return;
	default:
		Trace("%x_DLT645 [%04x]未处理!!!",pFramePara->dwMainOad,dwDI);
		break;
	}
}

void rx_DayTM(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDMeter *pApp=(TMDMeter *)pFramePara->App;
uint8 data[10] = {0};
uint8 len = 0;
DATETIME_S dtime;
TTime tTime={0};

	tTime.wYear = (uint16)(Bcd2Bin(pBuf[4])+2000);
	tTime.Mon	= Bcd2Bin(pBuf[3]);
	tTime.Day	= Bcd2Bin(pBuf[2]);
	tTime.Hour	= Bcd2Bin(pBuf[1]);
	tTime.Min	= Bcd2Bin(pBuf[0]);
	len = 0;	
	if((Time2Sec(&tTime) != pFramePara->dwDataReqTime) && (Time2Sec(&tTime)!=(pFramePara->dwDataReqTime-60)))
		return;
	if(pFramePara->dwMainOad==0x50040200)
		pApp->byDayFrzTimeValid	= 1;
	data[len++] = dt_datetime_s;
	dtime.year  = (uint16)(Bcd2Bin(pBuf[4])+2000);
	dtime.month = Bcd2Bin(pBuf[3]);
	dtime.day   = Bcd2Bin(pBuf[2]);
	dtime.hour  = Bcd2Bin(pBuf[1]);
	dtime.minute = Bcd2Bin(pBuf[0]);
	dtime.second = 0;
	len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
	gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, oad, &data[0], len);
}

void rx_DayData(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDMeter *pApp=(TMDMeter *)pFramePara->App;
uint32 dwDI,dwOAD=0xFFFFFFFF;
uint8 byRLen,byErr;
uint8 byI,byJ;
TMultiFmEx *pRxFm=(TMultiFmEx *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[4];

	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);
	pApp->byDayFrzTimeCj = 1;
	if(byErr == 0)
	{
		if(dwDI != 0x05060001)
		{
			pFramePara->rxValid	= 1;
			for(byI=0;byI<pApp->byNum;byI++)
			{
				if(pApp->CJInfo[byI].oadd == 0xFFFFFFFF)
					continue;
				if(pFramePara->txOads[byI] != pApp->CJInfo[byI].oadd)
				{//发送和接收的OAD对不起来
					Trace("645应用数据单元[0x%08x]_[0x%08x]异常!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
					continue;
				}
				for(byJ=0;byJ<pApp->CJInfo[byI].byDINum;byJ++)
				{//根据DI反推到OAD
					if(pApp->CJInfo[byI].DI[byJ] == dwDI)
					{
						pApp->CJInfo[byI].byRxValid++;
						dwOAD	= pFramePara->txOads[byI];
						break;
					}
				}
			}
			if(dwOAD == 0xFFFFFFFF)
			{
				Trace("645应用数据单元0x[%08x]未找到对应的oad!!!",dwDI);
				return;
			}
		}
	}
	else
	{//类型未知才召唤
		return;
	}
	switch(dwDI)
	{
	case 0x05060001:
		rx_DayTM(pFramePara,wMPNo,0x20210200,pRead,byRLen);
		return;
	case 0x05060101:
		Rx_Data(pFramePara,wMPNo,dwOAD,pRead,byRLen,1);
		return;
	}
}

uint8 Tx_Read(uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf)
{
TMultiFmEx *pTxFm;
uint8 *pBuf;
uint8 byI,byLen=0;

	pTxFm=(TMultiFmEx *)&pOutBuf[0];
	pBuf=(uint8 *)(pTxFm+1);
	pTxFm->byS68	= 0x68;
#if(VER_2022)
	{uint8 byJ;
		for(byJ=0;byJ<6;byJ++)
			pTxFm->Addr[byJ] = pAddr[5-byJ];
	}
#else	
	memcpy(pTxFm->Addr,pAddr,6);
#endif
	pTxFm->byE68	= 0x68;
	pTxFm->byCtrl	= 0x11;
	pTxFm->byDataLen= (uint8)(0x04+byDataLen);
	pBuf[0]			= (uint8)(LLBYTE(dwDI)+0x33);
	pBuf[1]			= (uint8)(LHBYTE(dwDI)+0x33);
	pBuf[2]			= (uint8)(HLBYTE(dwDI)+0x33);
	pBuf[3]			= (uint8)(HHBYTE(dwDI)+0x33);
	if(byDataLen)
	{
		for(byI=0;byI<byDataLen;byI++)
			pBuf[4+byI]	= (uint8)(pData[byI]+0x33);
	}
	pBuf[4+byDataLen]= CheckSum(&pTxFm->byS68,10+pTxFm->byDataLen);
	pBuf[5+byDataLen]= 0x16;
	byLen	= (uint8)(12+pTxFm->byDataLen);
	return byLen;
}

static BOOL _multiMeter_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDMeter *pApp=(TMDMeter *)pFramePara->App;
uint32 dwOffset=0;
uint8 byI,byJ,byNum,byTxFrame=0;
uint8 Buf[20];
uint8 bufLen=0;
OOP_METER_T meter_cfg;

	*fNext	= 0;
	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	memset(pApp->CJInfo,0,sizeof(pApp->CJInfo));
	pApp->byNum	= 0;
	memset(&meter_cfg,0,sizeof(OOP_METER_T));
	GetMeterCfg(pSa,&meter_cfg);
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if(pFramePara->dwMainOad == 0)
		{
			byNum=ArraySize(pApp->DI);
			if(get_RealDI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
			{
				pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
				if(pFramePara->realTxOadNum)
				{
					if((byNum+byTxFrame) > pFramePara->byMaxFrame)
					{//缓冲不足
						break;
					}
				}
				for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
				{
					if(byTxFrame >= pFramePara->byMaxFrame)
						break;
					byTxFrame++;
					bufLen = putDataToBuf(Buf,pFramePara->byUsrType,pSa);
					dwOffset += Tx_Read(pApp->CJInfo[pApp->byNum].DI[byJ],Buf,bufLen,meter_cfg.extend.add.addr,&pBuf[dwOffset]);
				}
				pApp->CJInfo[pApp->byNum].byDINum = byNum;
				pFramePara->realTxOadNum++;
			}
			else//该OAD没有对应的DI
			{
				pFramePara->realTxOadNum++;
				pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
			}
			pApp->byNum++;
		}
		else if(pFramePara->dwMainOad == 0x50040200)
		{//日冻结
			byNum=ArraySize(pApp->DI);
			if(pApp->byDayFrzTimeCj == 0)
			{				
				pApp->byDayFrzTimeValid	= 0;
				bufLen = putDataToBuf(Buf,pFramePara->byUsrType,pSa);
				dwOffset	= Tx_Read(0x05060001,Buf,bufLen,meter_cfg.extend.add.addr,&pBuf[0]);
				*pwFrameLen	= (uint16)dwOffset;
				return TRUE;
			}
			else if(pApp->byDayFrzTimeValid)
			{
				if(get_DayDI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
				{
					pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
					if(pFramePara->realTxOadNum)
					{
						if((byNum+byTxFrame) > pFramePara->byMaxFrame)
						{//缓冲不足
							break;
						}
					}
					for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
					{
						if(byTxFrame >= pFramePara->byMaxFrame)
							break;
						byTxFrame++;
						bufLen = putDataToBuf(Buf,pFramePara->byUsrType,pSa);
						dwOffset	+= Tx_Read(pApp->CJInfo[pApp->byNum].DI[byJ],Buf,bufLen,meter_cfg.extend.add.addr,&pBuf[dwOffset]);
					}
					pApp->CJInfo[pApp->byNum].byDINum = byJ;
					pFramePara->realTxOadNum++;
				}
				else//该OAD没有对应的DI
				{
					pFramePara->realTxOadNum++;
					pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
				}
			}
			pApp->byNum++;
		}
	}
	*pwFrameLen	= (uint16)dwOffset;
	return (pFramePara->realTxOadNum != 0);
}

static void _multiMeter_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMultiFmEx *pRxFm=(TMultiFmEx *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 byK,addr[8]={0};
uint16 wMPNo;
TSA sa={0};

	for( byK=0; byK<7; byK++ )
	{
	#if(VER_2022)
		addr[byK] = (uint8)(pRxData[pRxFm->byDataLen-1-byK] - 0x33);
	#else
		addr[6-byK] = (uint8)(pRxData[pRxFm->byDataLen-1-byK] - 0x33);
	#endif
	}
	if(memcmp(pAddr,addr,7) == 0)
	{
		sa.len	= 6;
		memcpy(sa.addr,addr,7);
		if(!TSA2MPSeqNo(&sa,0,&wMPNo))
			return;
		if(pFramePara->dwMainOad == 0)
		{
			rx_DealData(pPara,wMPNo,pBuf);
		}
		else if(pFramePara->dwMainOad == 0x50040200)
		{
			rx_DayData(pPara,wMPNo,pBuf);
		}
	}
	else
		Trace("收到一个地址不一致[%02x%02x%02x%02x%02x%02x]的数据包!!!",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
}

uint32 SearchOneFrame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
	return Search645_07Frame(byDirect,bForce,hBuf,dwLen,pdwOffset);
}

static BOOL _multiMeter_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 200;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 3000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMDMeter);
	return TRUE;
}

void gy_MDMultiMeter(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)_multiMeter_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)_multiMeter_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)SearchOneFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)_multiMeter_TxMonitor;
}
#endif
