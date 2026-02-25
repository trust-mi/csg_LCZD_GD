///////////////////////////////////////////////////////////////
//	文 件 名 :MJC698.c
//	文件功能 :交流采样698规约
//	作    者 : 蒋剑跃
//	创建时间 : 2021年8月23日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "MJC698.h"
#ifdef MD_MJC698

static uint32 _get_OAD_data_len(uint8 *pOut)
{
uint32 dwRealLen=0;
uint8 choice;

	dwRealLen+= objGetDataLen(dt_OAD,&pOut[dwRealLen],MAX_NUM_NEST);
	choice	= pOut[dwRealLen++];
	if(choice == 0)
		dwRealLen+= objGetDataLen(dt_DAR,&pOut[dwRealLen],MAX_NUM_NEST);
	else if(choice == 1)
		dwRealLen+= objGetDataLen((OBJ_DATA_TYPE)pOut[dwRealLen],&pOut[dwRealLen+1],MAX_NUM_NEST)+1;
	else
		dwRealLen= NOVALID_LEN;
	return dwRealLen;
}

static uint32 _get_REC_data_len(uint8 *pOut)
{
uint32 dwRealLen=0,i,num,j,dwCSDNum;
uint8 choice;

	dwRealLen	+= objGetDataLen(dt_OAD,&pOut[dwRealLen],MAX_NUM_NEST);
	dwCSDNum	= get_csd_num_of_RCSD(&pOut[dwRealLen]);
	dwRealLen	+= objGetDataLen(dt_RCSD,&pOut[dwRealLen],MAX_NUM_NEST);
	choice		= pOut[dwRealLen++];
	if(choice == 0)
		dwRealLen+= objGetDataLen(dt_DAR,&pOut[dwRealLen],MAX_NUM_NEST);
	else if(choice == 1)
	{
		dwRealLen	+= gdw698Buf_Num(&pOut[dwRealLen],&num,TD12);
		if(num>100) num =100;
		for(i=0;i<num;i++)
		{
			for(j=0;j<dwCSDNum;j++)
				dwRealLen+= objGetDataLen((OBJ_DATA_TYPE)pOut[dwRealLen],&pOut[dwRealLen+1],MAX_NUM_NEST)+1;
		}
	}
	else
		dwRealLen= NOVALID_LEN;
	return dwRealLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _TxFmJC698Read
//	函数功能 : 以698格式抄读数据
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月16日
//	返 回 值 : uint16
//	参数说明 : TSA *sa,
//				TGetPara *pPara,
///////////////////////////////////////////////////////////////
static uint16 _TxFmJC698Read(TSA *sa,TGetPara *pPara,BOOL bAddFix,uint8 *pOutBuf)
{
uint8 *pOut;
uint32 dwAPDULen=0;

	pOut= &pOutBuf[0];
	pOut[dwAPDULen++]	= GET_Request;
	pOut[dwAPDULen++]	= pPara->byType;
	pOut[dwAPDULen++]	= 0; //PIID
	switch(pPara->byType)
	{
	case 2://请求多个OAD
	case 4://请求多个REC
		pOut[dwAPDULen++]	= (uint8)pPara->wNum;
		break;
	}
	memcpy(&pOut[dwAPDULen],pPara->pTxBuff,pPara->wBufLen);
	dwAPDULen	+= pPara->wBufLen;
	pOut[dwAPDULen++]	= 0; //无时间标签
	return dwAPDULen;
}

static BOOL _gdw698M_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 50;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 100;	//字符最大间隔
	pCfg->dwRxDelayMax	= 1500;	//最长等待时间
	pCfg->dwAPPSize		= sizeof(TMJC698);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _reFrzJCDayData
//	函数功能 : 交采测量点补日冻结
//	处理过程 :读acMeter冻结的数据,补存给交采点
//	备    注 : 上1日的在本函数调用前就存了
//	作    者 : myk
//	时    间 : 2023年2月15日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
static void _reFrzJCDayData(HPARA *pPara,uint16 wMPNo,uint32 dwOAD,uint8 *pBuf,uint16 wDataLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint8 byJ,byBCDays;
uint8 dataBuf[512]={0};
uint8 tmpData[512];
uint16 wLen;
TTime frzTime;
DATETIME_S dt_time;
uint32 dwSaveTime,dwTmp;

	byBCDays = pFramePara->byBCJCDays&0x3F;
	dwSaveTime = pFramePara->dwDataSaveTime;
	for(byJ=1;byJ<=byBCDays;byJ++)
	{
		wLen = 0;
		dwSaveTime = (pFramePara->dwDataSaveTime-byJ*86400);
		Sec2Time((pFramePara->dwDataReqTime-byJ*86400),&frzTime);
		dataBuf[wLen++] = dt_datetime_s;
		dt_time.year  = frzTime.wYear;
		dt_time.month = frzTime.Mon;
		dt_time.day   = frzTime.Day;
		dt_time.hour  = frzTime.Hour;
		dt_time.minute = frzTime.Min;
		dt_time.second = 0;
		wLen += gdw698buf_DATETIME_S(&dataBuf[wLen],&dt_time,TD21);
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,dwSaveTime,pFramePara->dwMainOad,0x20210200,dataBuf,wLen);
		memset(dataBuf,0,sizeof(dataBuf));
		wLen	= (uint16)(sizeof(tmpData)-2);
		if(pFramePara->byBCJCDays&BIT7)
			dwTmp = dwSaveTime + 60;
		else if(pFramePara->byBCJCDays&BIT6)
			dwTmp = dwSaveTime + 86400;
		else
			dwTmp = dwSaveTime;
		if(gdw698_read_record(1,0,dwTmp,dwTmp,pFramePara->dwMainOad,dwOAD,tmpData,&wLen))
		{
			if( get_data_content(dwOAD,tmpData,&dataBuf[2],&wLen) )
			{
				if(dataBuf[2]==dt_array && dataBuf[3])
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,dwSaveTime,pFramePara->dwMainOad,dwOAD,&dataBuf[2],wLen);
			}
		}
		else//读不到,则用上1次的补给上X次
		{
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,dwSaveTime,pFramePara->dwMainOad,dwOAD,pBuf,wDataLen);
		}
	}
}

static uint16 _rx_OAD_Reponse(uint16 wMPNo,HPARA *pPara,uint8 *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMJC698 *p=(TMJC698*)pFramePara->App;
uint32 oadd,dataLen,Len=0;
uint16 wLen=0,wTmp,wRc=_get_OAD_data_len(pData);
uint8 choice,byI;
uint8 tmpVal[512],OldValue[512]={0};
DATETIME_S dt_time;
TTime tTime;
uint32 dwTempSec=0;

	wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
	choice	= pData[wLen++];
	if(choice)
	{
		dataLen = objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
		//避免交采App重启时,初始几包延时回应导致非请求数据入库!!!
		for(byI=0;byI<pFramePara->realTxOadNum;byI++)
		{
			if((pFramePara->txOads[byI]&0xFFFFFF00) == (oadd&0xFFFFFF00))
			{
				break;
			}
		}
		if(byI >= pFramePara->realTxOadNum)
		{
			Trace("MJC698 receive no req data!!!");
			return wRc;
		}	
		if(pFramePara->dwMainOad == 0)
		{
			pFramePara->rxValid	= 1;
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, oadd, &pData[wLen], dataLen);
		}
		else if((pFramePara->dwMainOad == 0x50020200)
			||(pFramePara->dwMainOad == 0x50030200)
			||(pFramePara->dwMainOad == 0x50040200)
			||(pFramePara->dwMainOad == 0x50050200)
			||(pFramePara->dwMainOad == 0x50060200))
		{//对实时转冻结,写冻结时标
			pFramePara->rxValid	= 1;
			if(p->byFreshFrzTime == 0)
			{//一轮接收只写一次
				Len	 = 0;
				p->byFreshFrzTime	= 1;
				if(pFramePara->dwMainOad == 0x50020200 || pFramePara->dwMainOad == 0x50030200)
					Sec2Time(pFramePara->dwDataSaveTime,&tTime);//防止1小时4个点的情形
				else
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
			//对冻结数据需确认系统是否已经由交采APP冻结了(逻辑设备1,测量点号0)
			wTmp	= (uint16)(sizeof(tmpVal)-2);
			dwTempSec = pFramePara->dwDataSaveTime;
			if((pFramePara->dwMainOad==0x50040200) || (pFramePara->dwMainOad==0x50060200))
			{
				if(pFramePara->byBCJCDays&BIT7)
					dwTempSec = pFramePara->dwDataSaveTime+60;//acMeter默认存当日00:00
				else if(pFramePara->byBCJCDays&BIT6)
					dwTempSec = pFramePara->dwDataSaveTime+86400;
				else
					dwTempSec = (pFramePara->dwDataSaveTime+60)/86400*86400;  //解决23:59存储查询不到交采数据
			}
			if(gdw698_read_record(1,0,dwTempSec,dwTempSec,pFramePara->dwMainOad,oadd,tmpVal,&wTmp))
			{
				if( get_data_content(oadd,tmpVal,OldValue,&wTmp) )
				{
					if(OldValue[0]==dt_array && OldValue[1])
					{
						gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,OldValue,wTmp);
						if((pFramePara->dwMainOad==0x50040200)&&(pFramePara->byExtFunc&BIT1)&&pFramePara->byBCJCDays)
							_reFrzJCDayData(pPara,wMPNo,oadd,OldValue,wTmp);
					}
					else
					{
						gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,OldValue,wTmp);
					}
				}
			}
			else
			{
				if(pData[wLen]==dt_array && pData[wLen+1])
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,&pData[wLen],dataLen);
				else if((oadd==0x20170200)||(oadd==0x20180200)||(oadd==0x20010400)||(oadd==0x20010600)||(oadd==0x20010800))
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,&pData[wLen],dataLen);
				else if(LLBYTE(oadd))
				{//转换成数据
					OldValue[0] = dt_array;
					OldValue[1] = 1;
					memcpy(&OldValue[2],&pData[wLen],dataLen);
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,(oadd&0xFFFFFF00),OldValue,(dataLen+2));
				}
				else
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,&pData[wLen],dataLen);
			}
		}
	}
	return wRc;
}

static uint16 _rx_OADS_Reponse(uint16 wMPNo,HPARA *pPara,uint8 *pData)
{
uint32 num,i;
uint16 wLen=0;

	wLen	+= gdw698Buf_Num(&pData[wLen],&num,TD12);
	for(i=0;i<num;i++)
	{		
		wLen	+= _rx_OAD_Reponse(wMPNo,pPara,&pData[wLen]);
	}
	return wLen;
}

static uint16 _rx_REC_Reponse(uint16 wMPNo,HPARA pPara,uint8 *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint32 oadd,num,dwInterval=0;
uint16 wLen=0,i,wCSDNum,wRc=_get_REC_data_len(pData),dateLen=0;
uint8 *pRCSD;
uint8 choice,j;
CSD csdd;

	wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
	pRCSD	= &pData[wLen];
	wLen	+= objGetDataLen(dt_RCSD,&pData[wLen],MAX_NUM_NEST);
	wCSDNum	= get_csd_num_of_RCSD(pRCSD);
	choice	= pData[wLen++];
	if(choice)
	{//有数据
		wLen		+= gdw698Buf_Num(&pData[wLen],&num,TD12);
		if((oadd == 0x50020200) || (oadd == 0x50030200))
			dwInterval	= TI2Secs(&pFramePara->recdRow.ti);
		pFramePara->rxValid	= 1;
		for(j=0;j<min(num,pFramePara->wTMNum);j++)
		{
			for(i=0;i<wCSDNum;i++)
			{
				get_no_csd_of_RCSD(pRCSD,i,&csdd);
				dateLen = objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
				if(csdd.choice == 0)
				{
					if(	(oadd == 0x50020200) && (csdd.oad.value&0x000000FF) )
					{
						uint8 Data[256];
						csdd.oad.value = (csdd.oad.value&0xFFFFFF00);
						if(pData[wLen]==dt_array && pData[wLen+1])
						{
							gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime+j*dwInterval,oadd, csdd.oad.value, &pData[wLen], dateLen);
						}
						else
						{
							Data[0] = dt_array;
							Data[1] = 1;
							memcpy(&Data[2],&pData[wLen], dateLen);
							gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime+j*dwInterval,oadd, csdd.oad.value, Data, dateLen+2);
						}
					}
					else
						gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime+j*dwInterval,oadd, csdd.oad.value, &pData[wLen], dateLen);

				}
				else
				{
					if(	(oadd == 0x50020200) && (csdd.road.oadCols.oad[i].value&0x000000FF) )
					{
						uint8 byData[256];
						csdd.road.oadCols.oad[i].value = (csdd.road.oadCols.oad[i].value&0xFFFFFF00);
						if(pData[wLen]==dt_array && pData[wLen+1])
						{
							gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime+j*dwInterval,oadd, csdd.road.oadCols.oad[i].value, &pData[wLen], dateLen);
						}
						else
						{
							byData[0] = dt_array;
							byData[1] = 1;
							memcpy(&byData[2],&pData[wLen], dateLen);
							gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime+j*dwInterval,oadd, csdd.road.oadCols.oad[i].value, byData, dateLen+2);
						}
					}
					else
						gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime+j*dwInterval,oadd, csdd.road.oadCols.oad[i].value, &pData[wLen], dateLen);
				}
				wLen	+= dateLen;
			}
		}
	}
	else
		pFramePara->rxValid	= 1;
	return wRc;
}

static uint16 _rx_RECS_Reponse(uint16 wMPNo,HPARA pPara,uint8 *pData)
{
uint32 num,i;
uint16 wLen=0;

	wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
	for(i=0;i<num;i++)
	{
		wLen	+= _rx_REC_Reponse(wMPNo,pPara,&pData[wLen]);
	}
	return wLen;
}

static void _rs_Get(uint16 wMPNo,HPARA pPara,uint8  *pDataAPDU)
{
	switch(pDataAPDU[0])
	{
	case 1: _rx_OAD_Reponse(wMPNo,pPara,&pDataAPDU[2]);	break;	//获得响应
	case 2: _rx_OADS_Reponse(wMPNo,pPara,&pDataAPDU[2]);break;	//获得若干对象的响应
	case 3:	_rx_REC_Reponse(wMPNo,pPara,&pDataAPDU[2]);	break;
	case 4:	_rx_RECS_Reponse(wMPNo,pPara,&pDataAPDU[2]);break;
	}
}

static uint32 _gdw698_SearchOneFrame(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{//搜索有效帧
uint8 *pBuf=(uint8*)hBuf;
uint32 dwReqRxLen=3,Num,i;

	*pdwOffset	= 0;
	if(pBuf[0] == GET_Response)
	{
		switch(pBuf[1])
		{
		case 1:
			dwReqRxLen	+= _get_OAD_data_len(&pBuf[dwReqRxLen]);
			break;
		case 2:
			dwReqRxLen	+= gdw698Buf_Num(&pBuf[dwReqRxLen],&Num,TD12);
			for(i=0;i<Num;i++)
			{
				dwReqRxLen	+= _get_OAD_data_len(&pBuf[dwReqRxLen]);
			}		
			break;
		case 3:
			dwReqRxLen	+= _get_REC_data_len(&pBuf[dwReqRxLen]);
			break;
		case 4:
			dwReqRxLen	+= gdw698Buf_Num(&pBuf[dwReqRxLen],&Num,TD12);
			for(i=0;i<Num;i++)
			{
				dwReqRxLen	+= _get_REC_data_len(&pBuf[dwReqRxLen]);
			}
			break;
		default:
			*pdwOffset	= dwLen;
			return FM_LESS;
		}
		if(dwReqRxLen > dwLen)
		{			
			return FM_LESS;
		}	
		return FM_OK | dwLen;
	}
	else
	{
		*pdwOffset	= dwLen;
		return FM_LESS;	
	}	
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _gdw698M_RxMonitor
//	函数功能 : 接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月13日
//	返 回 值 : void
//	参数说明 : HPARA pPara
///////////////////////////////////////////////////////////////
static void _gdw698M_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TSA sa={0};
uint16 wMPNo=0;

	sa.len	= 5;
	memcpy(sa.addr,pAddr,6);
	wMPNo = GetJCMPNo();//交采地址可能和电表地址重复,这样TSA2MPSeqNo返回结果不对,F2080201最准
	if(wMPNo==0xFFFF)
		TSA2MPSeqNo(&sa,0,&wMPNo);
	if(wMPNo && (wMPNo!=0xFFFF))
	{
		if(pBuf[0] == GET_Response)
			_rs_Get(wMPNo,pPara,&pBuf[1]);
	}
}

static BOOL _gdw698M_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMJC698 *pApp=(TMJC698*)pFramePara->App;
uint8 byI;
TGetPara Para={0};
RSD rsdd={0};
TTime tTime,oldtTime;
uint8 byClass,Buf[256];
uint16 wInterval;
uint32 oad;

	*fNext	= 0;
	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 10;
	pFramePara->realTxOadNum	= 0;
	*pwFrameLen	= 0;
	Para.pTxBuff= Buf;
	Para.bUseSafeMode	= FALSE;
	if(pFramePara->dwTMOffset != pApp->byOldTMOffset)
	{
		pApp->byOldTMOffset = (uint8)pFramePara->dwTMOffset;
		pApp->byFreshFrzTime = 0;
	}
	if((pFramePara->dwMainOad == 0)||(pFramePara->byReal_Frz))
	{//实时数据	(对电能\电压\电流召总不回则召分相)
		for(byI=0;byI<pFramePara->oadNum;byI++)
		{
			if(!oi2class((HIWORD(pFramePara->txOads[byI])),&byClass))
				byClass = 0;
			if(LLBYTE(pFramePara->txOads[byI])&&((uint8)(byClass-1)<5))
			{//交采分相抄读 04.16
				oad = pFramePara->txOads[byI]&0xFFFFFF00;
				Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&oad,TD21);
			}
			else
				Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[byI],TD21);
			Para.wNum++;
			pFramePara->realTxOadNum++;
		}
		if(Para.wNum)
		{
			Para.byType		= 2;
			*pwFrameLen	= _TxFmJC698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
		}
	}
	else //.if((pFramePara->dwMainOad == 0x5002)||(pFramePara->dwMainOad == 0x5003))
	{//分钟冻结、小时冻结
		switch(pFramePara->recdRow.choice)
		{
		case 1: //按上x次采集
			rsdd.choice	= 9;
			rsdd.sel9.nLast	= pFramePara->recdRow.num;
			break;
		case 2: //按冻结时标采集
			rsdd.choice	= 1;
			Sec2Time(pFramePara->dwDataReqTime,&tTime);
			rsdd.sel1.oad.value		= 0x20210200;	//冻结时间
			rsdd.sel1.value.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel1.value.tmVal,&tTime,TD21);
			break;
		case 3: //按区间采集(曲线)
			rsdd.choice	= 2;
			if(pFramePara->wTMNum > 1)
			{
				Sec2Time(pFramePara->dwDataSaveTime,&oldtTime);
				Sec2Time(pFramePara->dwDataSaveTime+(TI2Secs(&pFramePara->recdRow.ti)*(pFramePara->wTMNum-1)+1),&tTime);
			}
			else
			{
				Sec2Time(pFramePara->dwDataReqTime,&oldtTime);
				Sec2Time(pFramePara->dwDataReqTime+60,&tTime);
			}
			rsdd.sel2.from.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel2.from.tmVal,&oldtTime,TD21);
			rsdd.sel2.to.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel2.to.tmVal,&tTime,TD21);
			rsdd.sel2.oad.value	= 0x20210200;	//冻结时标
			rsdd.sel2.span.type	= dt_TI;
			rsdd.sel2.span.ti.unit	= pFramePara->recdRow.ti.unit;
			rsdd.sel2.span.ti.value	= pFramePara->recdRow.ti.value;
			//电表要求曲线分钟冻结的单位只能是分,小时1冻结的单位只能是小时
			if((pFramePara->dwMainOad == 0x50020200)&&(rsdd.sel2.span.ti.unit != 1))
			{
				wInterval	= TI2Mins(&pFramePara->recdRow.ti);
				rsdd.sel2.span.ti.unit	= 1;//分钟的单位
				rsdd.sel2.span.ti.value	= wInterval;
			}
			else if((pFramePara->dwMainOad == 0x50030200)&&(rsdd.sel2.span.ti.unit != 2))
			{
				wInterval	= TI2Mins(&pFramePara->recdRow.ti);
				rsdd.sel2.span.ti.unit	= 2;
				rsdd.sel2.span.ti.value	= wInterval/60;
			}
			break;
		default:
			Trace("select choice[%d] error!!!",pFramePara->recdRow.choice);
			return FALSE;
		}
		if(pFramePara->byReal_Frz)
		{
			for(byI=0;byI<pFramePara->oadNum;byI++)
			{
				if(pFramePara->txOads[byI] != 0x20210200)
				{
					Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[byI],TD21);
					Para.wNum++;
				}
				pFramePara->realTxOadNum++;
			}
			if(Para.wNum)
			{
				Para.byType		= 2;
				*pwFrameLen	= _TxFmJC698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
			}
		}
		else
		{
			Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->dwMainOad,TD21);
			Para.wBufLen	+= gdw698buf_RSD(&Para.pTxBuff[Para.wBufLen],&rsdd,TD21);
			Para.pTxBuff[Para.wBufLen++]	= pFramePara->oadNum;
			for(byI=0;byI<pFramePara->oadNum;byI++)
			{
				Para.pTxBuff[Para.wBufLen++]	= 0;
				Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[byI],TD21);
				pFramePara->realTxOadNum++;
			}
			Para.wNum	= 1;
			Para.byType	= 3;
			*pwFrameLen	= _TxFmJC698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
		}
	}
	return ((*pwFrameLen) != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : gy_MJC698
//	函数功能 : 交流采样698表接口
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : void
//	参数说明 : HPARA hPara
///////////////////////////////////////////////////////////////
void gy_MJC698(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)_gdw698M_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)_gdw698M_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)_gdw698_SearchOneFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)_gdw698M_TxMonitor;
}
#endif
