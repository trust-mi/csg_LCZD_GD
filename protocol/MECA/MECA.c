///////////////////////////////////////////////////////////////
//	文 件 名 :MECA.c
//	文件功能 :ECOA-通信规约 采集河北精品台区土壤传感器数据
//	项目名称 ：Apps
//	操作系统 :  
//	备    注 : 采集土壤传感器 土壤水分、地温、电导率 参数
//	历史记录：
//  示例报文：
/* ********************************************************
	传感器是土壤水分0C地温03电导率0D
	配置地址 0x02 
	[09:59:54.547]发→◇45 43 41 02 02 0D 03 14 0D 0A 
	[09:59:54.652]收←◆45 43 41 02 02 0D 03 14 0D 0A 

	读数据 0x04
	土壤水分 地温 电导率
	[14:12:25.595]收←◆45 43 41 04 02 0C 03 15 0D 0A 
	[14:12:25.649]收←◆45 43 41 04 06 0C 03 66 66 26 40 4B 0D 0A 
	[14:12:26.007]收←◆45 43 41 04 02 03 03 0C 0D 0A 
	[14:12:26.075]收←◆45 43 41 04 06 03 03 9A 99 99 41 1D 0D 0A 
	[14:12:26.456]收←◆45 43 41 04 02 0D 03 16 0D 0A 
						45 43 41 04 06 0D 03 00 00 00 00 1A 0D 0A
******************************************************** */
///////////////////////////////////////////////////////////////
#include "MECA.h"
#ifdef MD_MECA

static const TOad_modinfo_tab OAD_Tab[]={
	 {0x29060200, 0x0C},//土壤水分
	 {0x29070200, 0x03},//地温
	 {0x29080200, 0x0D},//电导率
};

static uint32 _Float2Bin(uint32 *pdwDD)
{
float *fData = (float*)pdwDD;
float fd     = (*fData);

	fd = fd *10;
	return (uint32)(fd);
}

static BOOL real_Oad2Reg(uint32 oad,uint16 *pListReg,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(OAD_Tab);wI++)
	{
		if(OAD_Tab[wI].oadd == oad)
		{
			pListReg[byRc++] = OAD_Tab[wI].regNo;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

static BOOL _meca_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 1000;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 600;	//字符最大间隔
	pCfg->dwRxDelayMax	= 5000; //对方最长等待时间
	pCfg->dwAPPSize		= sizeof(TMECA);
	return TRUE;
}

static uint8 _Tx_ECA_Read(uint16 wDI,uint8 *pAddr,uint8 *pOutBuf)
{
TECAFmTx *pTxFm=(TECAFmTx *)pOutBuf;
uint8 bySum=0,byNum=2;

	pTxFm->byHead_1 	 = Frame_Head_1;
	pTxFm->byHead_2 	 = Frame_Head_2;
	pTxFm->byHead_3 	 = Frame_Head_3;
	pTxFm->byCtrl 		 = CTRL_R_CODE;
	pTxFm->byLen		 = byNum;
	pTxFm->bySensor_type = (uint8)wDI; //传感器类型
	pTxFm->bySensor_No	 = 0x03;//传感器标号
	bySum = (uint8)CheckSum(pOutBuf+3,4);
	pTxFm->byVerify 	 = bySum;
	pTxFm->byTail_1		 = Frame_Tail_1;
	pTxFm->byTail_2		 = Frame_Tail_2;
	return 10;
}

static BOOL _ECA_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMECA *pApp=(TMECA *)pFramePara->App;
uint32 dwOffset=0;
uint8 byI,byJ,byNum,byTxFrame=0;

	*fNext	= 0;
	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	memset(pApp->CJInfo,0,sizeof(pApp->CJInfo));
	pApp->byNum	= 0;
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{//实时数据或者由实时转冻结
			byNum=ArraySize(pApp->regList);
			if(real_Oad2Reg(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].regNo,&byNum))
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
					dwOffset	+= _Tx_ECA_Read(pApp->CJInfo[pApp->byNum].regNo[byJ], pSa->addr, &pBuf[dwOffset]);
				}
				pApp->CJInfo[pApp->byNum].byRegNum = byNum;
				pFramePara->realTxOadNum++;
			}
		}
		else//该OAD没有对应的DI
		{
			pFramePara->realTxOadNum++;
			pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
		}
		pApp->byNum++;
	}
	*pwFrameLen	= (uint16)dwOffset;
	return (pFramePara->realTxOadNum != 0);
}

static uint32 _eca_SearchFrame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TECAFmRx *pRxFm;
uint8 *pBuf=(uint8 *)hBuf;
uint32 dwFmLen,dwOffset=0,dwDataLen=dwLen;
uint8 bySum1,bySum2;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_RXSENFM_SIZE)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		pRxFm	= (TECAFmRx *)&pBuf[dwOffset];
		if (CTRL_R_CODE != pRxFm->byCtrl)
		{
			dwOffset++;
			continue;
		}
		//检验帧长度是否合格
		dwFmLen = pRxFm->byLen + 8;// 固定3字节+命令字1字节+长度1字节+校验1字节+帧尾2字节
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
		//检验校验
		bySum1	= (uint8)CheckSum((uint8 *)&pBuf[dwOffset+3],(uint8)(pRxFm->byLen + 2));
		bySum2	= pBuf[dwOffset+pRxFm->byLen +2+ 3];//(2==命令码+长度)
		if(bySum1 != bySum2)
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

static void _Rx_TRSF(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint32 *pBuf,uint8 byLen)
{//土壤水分
	uint32 dwValue = 0;
	uint8 len = 0;
	uint8 data[30] = {0};

	len = 0;
	data[len++] = dt_array;
	data[len++] = 1;
	data[len++] = dt_long;
	data[len++] = LHBYTE(*pBuf);
	data[len++] = LLBYTE(*pBuf);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_DW(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint32 *pBuf,uint8 byLen)
{ // 地温
	uint32 dwValue = 0;
	uint8 len = 0;
	uint8 data[30] = {0};

	len = 0;
	data[len++] = dt_array;
	data[len++] = 1;
	data[len++] = dt_long;
	data[len++] = LHBYTE(*pBuf);
	data[len++] = LLBYTE(*pBuf);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_Ddao(TMasterFramePara *pPara,uint16 wMpNo,uint32 oad,uint32 *pBuf, uint8 byLen)
{  // 电导率
    uint32 dwValue = 0;
    uint8  len = 0;
    uint8  data[30] = {0};

    len = 0;
    data[len++] = dt_array;
    data[len++] = 1;
    data[len++] = dt_long;
    data[len++] = LHBYTE(*pBuf);
    data[len++] = LLBYTE(*pBuf);
    gdw698_write_record(wMpNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _RxMonitor_Real
//	函数功能 : 实时数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年7月5日
//	返 回 值 : void
//	参数说明 : HPARA pPara,
//				uint16 wMPNo,
//				uint8 *pBuf
///////////////////////////////////////////////////////////////
static void _RxMonitor_Real(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMECA *pApp=(TMECA *)pFramePara->App;
uint32 dwOAD=0xFFFFFFFF;
uint16 wRegNo;
uint8 byI;
TECAFmRx *pRxFm=(TECAFmRx *)pBuf;
uint8 *pRead=(uint8*)&pRxFm[1];
uint32 D_tmp = MDW(pRead[5],pRead[4],pRead[3],pRead[2]);
uint32 Data  = _Float2Bin(&D_tmp);
uint8 OldValue[60],Len;
TTime tTime;
DATETIME_S dt_time;

	pFramePara->rxValid	= 1;
	if(pFramePara->byReal_Frz && (pApp->byFreshFrzTime == 0)
		&& pFramePara->dwMainOad)
	{//一轮接收只写一次
		Len	 = 0;
		pApp->byFreshFrzTime	= 1;
		Sec2Time(pFramePara->dwDataSaveTime,&tTime);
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
		if(pFramePara->txOads[byI] != pApp->CJInfo[byI].oadd)
		{//发送和接收的OAD对不起来
		//	Trace("modbus apdu[0x%08x]_[0x%08x]err!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
			continue;
		}
		wRegNo	= pApp->CJInfo[byI].regNo[0];
		pApp->CJInfo[byI].byRxValid++;
		dwOAD	= pFramePara->txOads[byI];
		break;
	}
	if(dwOAD == 0xFFFFFFFF)
	{
		Trace("ECA register 0x[%08x]cannot find oad!!!",wRegNo);
		return;
	}
	switch(dwOAD)
	{
	case 0x29060200:
		_Rx_TRSF(pFramePara,wMPNo,dwOAD,&Data,pRxFm->byLen);
		return;
	case 0x29070200:
		_Rx_DW(pFramePara,wMPNo,dwOAD,&Data,pRxFm->byLen);
		return;
	case 0x29080200:
		_Rx_Ddao(pFramePara,wMPNo,dwOAD,&Data,pRxFm->byLen);
		return;
	default:
		Trace("%x_modbus [%04x] cannot deal!!!",pFramePara->dwMainOad,wRegNo);
		break;
	}
}

static void _meca_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint16 wMPNo;
TSA sa={0};

	{
		sa.len	= 5;
		memcpy(sa.addr,pAddr,6);
		if(!TSA2MPSeqNo(&sa,0,&wMPNo))
			return;
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{
			_RxMonitor_Real(pPara,wMPNo,pBuf);
		}
	}
}

void gy_MECA(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)_meca_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)_meca_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)_eca_SearchFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)_ECA_TxMonitor;
}
#endif
