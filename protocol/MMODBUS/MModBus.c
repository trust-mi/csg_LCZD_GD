///////////////////////////////////////////////////////////////
//	文 件 名 :MModBus.c
//	文件功能 :
//	作    者 : 蒋剑跃
//	创建时间 : 2021年11月11日
//	项目名称 ：Apps
//	操作系统 :  0x29010200
//	备    注 : 河南精品台区使用(只支持0x29010200(湿度),0x29000200(温度))
//	历史记录： : 针对河南和冀北传感器，目前暂定通过修改 Usr 变量来切换用户
///////////////////////////////////////////////////////////////
#include "MModBus.h"
#ifdef MD_MMODBUS
static int Usr = MAR_JI_BEI;
 
static const TOad_modinfo_tab OAD_Tab[]={
	 // JI_BEI
	{0x29010200, 0, MAR_JI_BEI},	//湿度
	{0x29000200, 1, MAR_JI_BEI},	//温度
	{0x29030200, 4, MAR_JI_BEI},	//PM2.5
	{0x29040200, 1, MAR_JI_BEI},	//振动传感器
	{0x29050200, 0, MAR_JI_BEI},    //烟雾传感器
	// HE_NAN
	{0x29010200, 1, MAR_HE_NAN},	//湿度
	{0x29000200, 0, MAR_HE_NAN},	//温度
};

static BOOL real_Oad2Reg(uint32 oad,uint16 *pListReg,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(OAD_Tab);wI++)
	{
		if((OAD_Tab[wI].oadd == oad) && (Usr == OAD_Tab[wI].usr_type))
		{
			pListReg[byRc++] = OAD_Tab[wI].regNo;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

static BOOL _mmodbus_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 1000;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 600;	//字符最大间隔
	pCfg->dwRxDelayMax	= 5000; //对方最长等待时间
	pCfg->dwAPPSize		= sizeof(TMMODBUS);
	return TRUE;
}

static WORD _CRC16_IBM(BYTE *pdata,BYTE datalen)
{
WORD wRc=0xffff;
BYTE byNo,byNo1;

	for(byNo=0;byNo<datalen;byNo++)
	{
		wRc ^= pdata[byNo];
		for(byNo1=0;byNo1<8;byNo1++)
		{
			if(wRc & 1)
				wRc = (wRc>>1)^0xa001;
			else
				wRc >>= 1;
		}
	}
	return wRc;
}

static uint8 _Tx_Modbus_Read(uint16 wDI,uint8 *pAddr,uint8 *pOutBuf)
{
TModBusFmTx *pTxFm=(TModBusFmTx *)pOutBuf;
uint16 wCRC=0,wNum=1;
	
	if(Usr == MAR_JI_BEI) 
	{
		if (pAddr[0] == 0x02)//振动传感器
			wNum = 3;
		if (pAddr[0] == 0x03)//烟雾传感器
			wNum = 2;
	}
#if VER_2022
	pTxFm->byAddr = pAddr[5];
#else
	pTxFm->byAddr = pAddr[0];
#endif
	pTxFm->byCtrl = CTRL_R_CODE;
	pTxFm->byHRegAddr = HIBYTE(wDI);
	pTxFm->byLRegAddr = LOBYTE(wDI);
	pTxFm->byHNum = HIBYTE(wNum);
	pTxFm->byLNum = LOBYTE(wNum);
	wCRC = _CRC16_IBM(pOutBuf,6);
	pTxFm->byLCrc = LOBYTE(wCRC);
	pTxFm->byHCrc = HIBYTE(wCRC);	
	return 8;
}

static BOOL _modBus_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMMODBUS *pApp=(TMMODBUS *)pFramePara->App;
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
					dwOffset	+= _Tx_Modbus_Read(pApp->CJInfo[pApp->byNum].regNo[byJ],pSa->addr,&pBuf[dwOffset]);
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

static uint32 _modbus_SearchFrame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TModBusFmRx *pRxFm;
uint8 *pBuf=(uint8 *)hBuf;
uint32 dwFmLen,dwOffset=0,dwDataLen=dwLen;
uint16 wCRC1,wCRC2;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_RXSENFM_SIZE)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}		
		pRxFm	= (TModBusFmRx *)&pBuf[dwOffset];
		if ((CTRL_R_CODE != pRxFm->byCtrl) 
			&& (CTRL_E_CODE != pRxFm->byCtrl))
		{
			dwOffset++;
			continue;
		}
		//检验帧长度是否合格
		dwFmLen = pRxFm->byLen + 5;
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
		wCRC1= _CRC16_IBM((uint8 *)&pBuf[dwOffset],(uint8)(pRxFm->byLen + 3));
		wCRC2 = MW(pBuf[dwOffset+pRxFm->byLen+1+3], pBuf[dwOffset+pRxFm->byLen+3]);//(3==地址+控制码+长度)
		if(wCRC1 != wCRC2)
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

static void _Rx_temperature(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{//温度
	uint32 dwValue = 0;
	uint8 len = 0;
	uint8 data[30] = {0};

	len = 0;
	data[len++] = dt_array;
	data[len++] = 1;
	if (Usr == MAR_JI_BEI)
		data[len++] = dt_long;
	if (Usr == MAR_HE_NAN)
		data[len++] = dt_long_unsigned;
	dwValue		= MDW(0,0,pBuf[0],pBuf[1]);
	data[len++] = LHBYTE(dwValue);
	data[len++] = LLBYTE(dwValue);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_humidity(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{ // 湿度
	uint32 dwValue = 0;
	uint8 len = 0;
	uint8 data[30] = {0};

	len = 0;
	data[len++] = dt_array;
	data[len++] = 1;
	data[len++] = dt_long;
	dwValue		= MDW(0,0,pBuf[0],pBuf[1]);
	if(Usr == MAR_HE_NAN)
		dwValue		= dwValue *10;
	data[len++] = LHBYTE(dwValue);
	data[len++] = LLBYTE(dwValue);
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_pm25(TMasterFramePara *pPara,uint16 wMpNo,uint32 oad,uint8 *pBuf, uint8 byLen)
{  // PM2.5
    uint32 dwValue = 0;
    uint8  len = 0;
    uint8  data[30] = {0};
   
    len = 0;
    data[len++] = dt_array;
    data[len++] = 1;
    data[len++] = dt_long_unsigned;
    dwValue     = MDW(0,0,pBuf[0],pBuf[1]);
    data[len++] = LHBYTE(dwValue);
    data[len++] = LLBYTE(dwValue);
    gdw698_write_record(wMpNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_vibration(TMasterFramePara *pPara,uint16 wMpNo,uint32 oad,uint8 *pBuf, uint8 byLen)
{  // 振动值 X轴、Y轴、Z轴
	uint32 dwValue = 0;
	uint8 len = 0, byI;
	uint8 data[30] = {0};

	len = 0;
	data[len++]  = dt_array;
	data[len++]  = byLen/2;
	for (byI=0; (byI<3)&&(byI<byLen/2); byI++)
	{
		dwValue = MDW(0, 0, pBuf[byI*2], pBuf[byI*2+1]);
		data[len++] = dt_long;
		data[len++] = LHBYTE(dwValue);
		data[len++] = LLBYTE(dwValue);
	}
	gdw698_write_record(wMpNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_smoke(TMasterFramePara *pPara, uint16 wMpNo, uint32 oad, uint8 *pBuf, uint8 byLen)
{ // 烟雾传感器
	uint32 dwValue = 0;
	uint8 len = 0;
	uint8 data[30] = {0};

	len = 0;
	data[len++] = dt_array;
	data[len++] = 2;
	dwValue = MDW(0, 0, pBuf[0], pBuf[1]);	// 烟雾浓度
	data[len++] = dt_long_unsigned;
	data[len++] = LHBYTE(dwValue);
	data[len++] = LLBYTE(dwValue);
	data[len++] = dt_enum;
	data[len++] = pBuf[3];	// 报警状态
	
	gdw698_write_record(wMpNo, pPara->dwDataReqTime, pPara->dwTimeSuc, pPara->dwDataSaveTime, pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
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
TMMODBUS *pApp=(TMMODBUS *)pFramePara->App;
uint32 dwOAD=0xFFFFFFFF;
uint16 wRegNo;
uint8 byI;
TModBusFmRx *pRxFm=(TModBusFmRx *)pBuf;
uint8 *pRead=(uint8*)&pRxFm[1];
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
			Trace("modbus apdu[0x%08x]_[0x%08x]err!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
			continue;
		}		
		wRegNo	= pApp->CJInfo[byI].regNo[0];
		pApp->CJInfo[byI].byRxValid++;
		dwOAD	= pFramePara->txOads[byI];
		break;		
	}
	if(dwOAD == 0xFFFFFFFF)
	{
		Trace("modbus register 0x[%08x]cannot find oad!!!",wRegNo);
		return;
	}
	switch(dwOAD)
	{
	case 0x29000200: 
		_Rx_temperature(pFramePara,wMPNo,dwOAD,pRead,pRxFm->byLen);
		return;
	case 0x29010200: 
		_Rx_humidity(pFramePara,wMPNo,dwOAD,pRead,pRxFm->byLen);	
		return;
	case 0x29030200: 
		_Rx_pm25(pFramePara,wMPNo,dwOAD,pRead,pRxFm->byLen);
		return;
	case 0x29040200: 
		_Rx_vibration(pFramePara,wMPNo,dwOAD,pRead,pRxFm->byLen);
		return;
	case 0x29050200:
		_Rx_smoke(pFramePara,wMPNo,dwOAD,pRead,pRxFm->byLen);
	default:
		Trace("%x_modbus [%04x] cannot deal!!!",pFramePara->dwMainOad,wRegNo);
		break;
	}
}

static void _mmodbus_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint16 wMPNo;
TSA sa={0};
#if VER_2022
	if(pAddr[5] == pBuf[0])
#else
	if(pAddr[0] == pBuf[0])	
#endif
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
	else
		Trace("receive pack from addr[%02x%02x%02x%02x%02x%02x]!!!",pBuf[6],pBuf[5],pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
}

void gy_MModBus(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)_mmodbus_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)_mmodbus_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)_modbus_SearchFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)_modBus_TxMonitor;
}
#endif
