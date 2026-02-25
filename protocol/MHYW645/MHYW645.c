///////////////////////////////////////////////////////////////
//	文 件 名 :MHYW645.c
//	文件功能 :特殊645规约实现
//	作    者 : 马玉可
//	创建时间 : 2022年1月25日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :抄读电容式互感器监测仪的规约,与标准645区别：1、读数据时控制码0x1D，2、发送帧长度1个字节
// 2、接收帧长度是两个字节
//	历史记录
///////////////////////////////////////////////////////////////
#include "MHYW645.h"
#include <stdlib.h>
#ifdef MD_MHYW645
const TOad_DI_Array Real_Array[]={
	{0x20680200,0x20FFFF00}//互感器检测数据
};
static TRefData RefData={0};

static BOOL _real_Oad2DI(uint32 oad,uint32 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(Real_Array);wI++)
	{
		if(Real_Array[wI].oadd == oad)
		{
			pListDI[byRc++]	= Real_Array[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_DI_Read
//	函数功能 : 规约读
//	处理过程 :
//	备    注 : 读数据时,控制码是0x1D
//	作    者 : 马玉可
//	时    间 : 2022年1月25日
//	返 回 值 : uint8
//	参数说明 : uint32 dwDI,			
//			   uint32 dwSecs,
//			   uint8 *pAddr,
//			   uint8 *pOutBuf
///////////////////////////////////////////////////////////////
uint8 Tx_DI_Read(uint32 dwDI,uint32 dwSecs,uint8 *pAddr,uint8 *pOutBuf)
{
TMHyw645TxFm *pTxFm;
uint8 *pBuf;
uint8 byLen=0;
TTime time1;

	if(dwSecs)
	{
		Sec2Time(dwSecs,&time1);
		memset(pOutBuf,0xFE,4);
		pTxFm=(TMHyw645TxFm *)&pOutBuf[4];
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
		pTxFm->byCtrl	= 0x1D;
		pBuf[byLen++]	= (uint8)(LLBYTE(dwDI)+0x33);
		pBuf[byLen++]	= (uint8)(LHBYTE(dwDI)+0x33);
		pBuf[byLen++]	= (uint8)(HLBYTE(dwDI)+0x33);
		pBuf[byLen++]	= (uint8)(HHBYTE(dwDI)+0x33);
		pBuf[byLen++]   = 0x38; //数据密度 5分钟
		pBuf[byLen++]   = 0x36; //点数 3
		pBuf[byLen++]   = (Bin2Bcd(time1.Min) + 0x33);
		pBuf[byLen++]   = (Bin2Bcd(time1.Hour) + 0x33);
		pBuf[byLen++]   = (Bin2Bcd(time1.Day) + 0x33);
		pBuf[byLen++]   = (Bin2Bcd(time1.Mon) + 0x33);
		pBuf[byLen++]   = (Bin2Bcd((uint8)(time1.wYear%2000)) + 0x33);
		pTxFm->byDataLen = byLen;
		pBuf[byLen++] = CheckSum(&pTxFm->byS68,10+pTxFm->byDataLen);
		pBuf[byLen++] = 0x16;
		byLen	+= (4+LEN_SPFM_HEAD-1);
	}
	return byLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _CalcuDiff
//	函数功能 : 计算误差数据
//	处理过程 :
//	备    注 : 
//	作    者 : 马玉可
//	时    间 : 2022年1月27日
//	返 回 值 : void
//	参数说明 : uint8 *Buf
///////////////////////////////////////////////////////////////
static void _CalcuDiff(TMasterFramePara *pPara,uint16 wMPNo,uint32 *pVol,int32 *pPhase)
{
//.TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint8 byI,errStatus=0;
uint16 len=0;
uint8  data[100];
uint32 dwTmp=0;
int32  intTmp;
TSA  sa;

	if(!GetMPAddr(wMPNo,&sa))
		return;
	if((!RefData.bValid) || (memcmp(&RefData.tran_sa,&sa,sizeof(TSA))==0))
	{
		RefData.bValid = TRUE;
		memcpy(&RefData.tran_sa,&sa,sizeof(TSA));
		for( byI=0; byI<3; byI++ )
		{
			RefData.vol[byI] = pVol[byI];
			RefData.phase[byI] = pPhase[byI];
		}
		return;
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 3;
		for( byI=0; byI<3; byI++ )
		{
			errStatus = 0;
			data[len++] = dt_structure;
			data[len++] = 3;
			if(RefData.vol[byI])
			{//比值差
				data[len++] = dt_double_long;
				dwTmp = abs(pVol[byI]-RefData.vol[byI]);
				dwTmp = dwTmp/RefData.vol[byI];
				len += gdw698Buf_double_long(&data[len],(int32*)&dwTmp,TD21);
			}
			else
				data[len++] = dt_null;
			//相位差 ???????????该计算方法可能不对
			data[len++] = dt_double_long;
			intTmp = pPhase[byI] - RefData.phase[byI];
			len += gdw698Buf_double_long(&data[len],&intTmp,TD21);
			errStatus |= BIT0;
			data[len++] = dt_bit_string;
			len += gdw698buf_Bit8Str(&data[len],&errStatus,TD21);
			data[len++] = 0;//误差状态字的高字节未使用,故为0
		}
		gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, 0x20690200, data, len);
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_DI_Read
//	函数功能 : 判断采集状态
//	处理过程 :
//	备    注 : 用压力数据代表传输状态信息
//	作    者 : 马玉可
//	时    间 : 2022年1月26日
//	返 回 值 : uint6
//	参数说明 : uint8 *Buf
///////////////////////////////////////////////////////////////
static uint16 _JudgeStatus(uint8 *Buf)
{
uint8 *pTmp = Buf;
uint16 cjStatus=0;
uint32 dwTmp;

	pTmp += 108;
	dwTmp = MDW(0,pTmp[2],pTmp[1],pTmp[0]);
	dwTmp = DWBcd2Bin(dwTmp);
	//判断同步状态
	if(dwTmp&(REFCH_CHAN_NOSYNC|REFCH_CHAN_LOWVOLTAGE|PPS_FAULT))
		cjStatus |= (1<<8);
	//判断计量状态
	if(dwTmp&(RATIO_WARN|RATIO_DIFF|ANGLE_WARN|ANGLE_DIFF))
		cjStatus |= BIT0;
	if(dwTmp&(CHAN_LOWVOLTAGE|ADC_FAULT))
		cjStatus |= BIT1;
	return cjStatus;
}

static void _Rx_Huganqi(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint16 wLenth)
{
uint8 byNo,byTmp,data[100] = {0};
uint16 wStatus=0;
uint32 len=0,dwData=0;
uint32 dwFrq;
int32  intPhase;
uint32 array_V[3]={0};
int32 array_P[3]={0};
	
	if(wLenth<158)
		return;
	pBuf += 5;//跳过时间
	{//温度
		dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwData))
		{
			data[len++] = dt_long;
			dwData = DWBcd2Bin(dwData);
			len += gdw698Buf_long(&data[len],(short *)&dwData,TD21);
		}
		else
			data[len++] = dt_null;
	//	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, 0x20100200, data, len);
		pBuf += 3;
	}
	{//湿度
		/*len=0;
		dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwData))
		{
			data[len++] = dt_long;
			dwData = DWBcd2Bin(dwData);
			len += gdw698Buf_long(&data[len],&dwData,TD21);
		}
		else
			data[len++] = dt_null;
		gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, 0x20100200, data, len);*/
		pBuf += 3;
	}
	dwFrq = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwFrq = DWBcd2Bin(dwFrq);
	pBuf += 3;
	pBuf += 9;//跳过误差、零序二次电流有效值和相位值
	wStatus = _JudgeStatus(pBuf);
	len = 0;
	data[len++] = dt_array;
	data[len++] = 3;
	for(byNo=0;byNo<3;byNo++)
	{//A B C 电表二次侧电压有效值和相位
		data[len++] = dt_structure;
		data[len++] = 4;
		data[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&data[len],&dwFrq,TD21);
		dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		intPhase = MDW(0,pBuf[5],pBuf[4],pBuf[3]);
		pBuf += 6;
		if(IsBCD(dwData))
		{
			data[len++] = dt_double_long_unsigned;
			dwData = DWBcd2Bin(dwData);
			len += gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
			array_V[byNo] = dwData;
		}
		else
		{
			data[len++] = dt_null;
			array_V[byNo] = 0;
		}
		if(IsBCD(intPhase))
		{
			data[len++] = dt_double_long;
			intPhase = DWBcd2Bin(intPhase);
			len += gdw698Buf_double_long(&data[len],&intPhase,TD21);
			array_P[byNo] = intPhase;
		}
		else
		{
			data[len++] = dt_null;
			array_P[byNo] = 0;
		}
		data[len++] = dt_bit_string;
		byTmp = LOBYTE(wStatus);
		len += gdw698buf_Bit8Str(&data[len],&byTmp,TD21);
		byTmp = HIBYTE(wStatus);
		len += gdw698buf_Bit8Str(&data[len],&byTmp,TD21);
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, 0x20680200, data, len);
	_CalcuDiff(pPara,wMPNo,array_V,array_P);
}

static uint16 _RxDeal(uint8 *pBuf,uint32 *pdwRxDI,uint8 *pbyErr)
{
TMHyw645RxFm *pRxFm=(TMHyw645RxFm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead;
uint16 wI,wLen=0;

	//无所请求的数据
	if(pRxFm->byCtrl & NODATA)
	{
		*pbyErr	= 1;
		return 0;
	}
	*pbyErr	= 0;
	if(pRxFm->wDataLen)
	{//恢复数据类型
		*pdwRxDI= MDW((uint8)(pRxData[3]-0x33),(uint8)(pRxData[2]-0x33),(uint8)(pRxData[1]-0x33),(uint8)(pRxData[0]-0x33));
		pRead	= &pRxData[4];
		wLen	= (uint8)(pRxFm->wDataLen-4);
		if(wLen >= MAX_RXFM_SIZE)
		{
			*pbyErr	= 2;
			return 0;
		}
		for(wI=0;wI<wLen;wI++)
		{
			pRead[wI]	-= 0x33;
		}
	}
	return wLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _RxMonitor_Real
//	函数功能 : 实时数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年1月25日
//	返 回 值 : void
//	参数说明 : HPARA pPara,
//				uint16 wMPNo,
//				uint8 *pBuf
///////////////////////////////////////////////////////////////
static void _RxMonitor_Real(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMHYW645 *pApp=(TMHYW645 *)pFramePara->App;
TMHyw645RxFm *pRxFm=(TMHyw645RxFm *)pBuf;
uint32 dwDI,dwOAD=0xFFFFFFFF;
uint8 byErr,byI,byJ;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[4];
uint8 OldValue[60],Len=0;
uint16 wRLen;
TTime tTime;
DATETIME_S dt_time;

	pFramePara->rxValid	= 1;
	wRLen	= _RxDeal(pBuf,&dwDI,&byErr);
	if(pFramePara->byReal_Frz && (pApp->byFreshFrzTime == 0))
	{//一轮接收只写一次
		pApp->byFreshFrzTime = 1;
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
	if(byErr == 0)
	{
		for(byI=0;byI<pApp->byNum;byI++)
		{
			if(pApp->CJInfo[byI].oadd == 0xFFFFFFFF)
				continue;
			if(pFramePara->txOads[byI] != pApp->CJInfo[byI].oadd)
			{//发送和接收的OAD对不起来
				Trace("OAD error [0x%08x]_[0x%08x]",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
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
			Trace("unfind DI 0x%x",dwDI);
			return;
		}
	}
	else
	{
		if(byErr != 1)
			Trace("Receive DI=%x len=0x%x%x  frame",dwDI,pBuf[10],pBuf[9]);
		return;
	}
	switch(dwDI)
	{
	case 0x20FFFF00: _Rx_Huganqi(pFramePara,wMPNo,dwOAD,pRead,wRLen); return;
	default:
		Trace("MainOAD=%x [%04x]undo!!!",pFramePara->dwMainOad,dwDI);
		break;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : SearchValid_Frame
//	函数功能 : 检查规约格式是否正确
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年1月25日
//	返 回 值 : uint32
//	参数说明 : uint8 byDirect,
///////////////////////////////////////////////////////////////
uint32 SearchValid_Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMHyw645RxFm *pRxFm;
uint8 *pBuf=(uint8 *)hBuf;
uint32 dwFmLen,dwRc,dwOffset=0,dwDataLen=dwLen;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_SPRXFM_SIZE)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		dwRc = SearchHead2(&pBuf[dwOffset],dwDataLen,0,0x68,7,0x68);
		if(dwRc)
		{
			dwOffset	+= dwRc;
			continue;
		}
		pRxFm	= (TMHyw645RxFm *)&pBuf[dwOffset];
		//检验帧长度是否合格
		dwFmLen = pRxFm->wDataLen + LEN_SPFM_HEAD + LEN_SPFM_TAIL;
		if(dwFmLen > MAX_RXFM_SIZE)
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
		else if(((pRxFm->byCtrl&0x80) == 0) && (pRxFm->byCtrl != 0x14))
		{
			dwOffset++;
			continue;
		}
		//检验校验是否合格
		if(pBuf[pRxFm->wDataLen+dwOffset+LEN_SPFM_HEAD] != CheckSum(&pBuf[dwOffset],pRxFm->wDataLen + LEN_SPFM_HEAD))
		{
			dwOffset++;
			continue;
		}
		if(pBuf[dwOffset+pRxFm->wDataLen+1+LEN_SPFM_HEAD] != 0x16 )
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

void mhyw645_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint16 wMPNo,i;
TSA sa;

	for(i=0;i<6;i++)
	{
#if VER_2022
		sa.addr[5-i] = pBuf[i+1];
#else
		sa.addr[i] = pBuf[i+1];
#endif
	}
	if(memcmp(pAddr,sa.addr,6) == 0)
	{
		memset(&sa,0,sizeof(TSA));
		sa.len	= 5;
		memcpy(sa.addr,pAddr,6);
		if(!TSA2MPSeqNo(&sa,0,&wMPNo))
			return;
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{
			_RxMonitor_Real(pPara,wMPNo,pBuf);
		}
	}
	else
	{
	#if(VER_2022)
		Trace("Receive unknow frame addr [%02x%02x%02x%02x%02x%02x]!!!",pBuf[1],pBuf[2],pBuf[3],pBuf[4],pBuf[5],pBuf[6]);
	#else
		Trace("Receive unknow frame addr [%02x%02x%02x%02x%02x%02x]!!!",pBuf[6],pBuf[5],pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
	#endif
	}
}

BOOL mhyw645_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMHYW645 *pApp=(TMHYW645 *)pFramePara->App;
uint32 dwOffset=0;
uint8 byI,byJ,byNum,byTxFrame=0;

	*fNext	= 0;
	pApp->byFrameFlag	= 0;
	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	memset(pApp->CJInfo,0,sizeof(pApp->CJInfo));
	pApp->byNum	= 0;
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{//实时数据或者由实时转冻结
			byNum=ArraySize(pApp->DI);
			if(_real_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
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
					dwOffset	+= Tx_DI_Read(pApp->CJInfo[pApp->byNum].DI[byJ],pFramePara->dwDataReqTime,pSa->addr,&pBuf[dwOffset]);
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
	}
	*pwFrameLen	= (uint16)dwOffset;
	return (pFramePara->realTxOadNum != 0);
}

BOOL mhyw645_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 200;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 3000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMHYW645);
	return TRUE;
}

void gy_MHYW645(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)mhyw645_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)mhyw645_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)SearchValid_Frame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)mhyw645_TxMonitor;
}
#endif
