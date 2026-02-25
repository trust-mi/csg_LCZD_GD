///////////////////////////////////////////////////////////////
//	文 件 名 :MDLT645_97.c
//	文件功能 :97规约实现
//	作    者 : myk
//	创建时间 : 2024年2月29日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "MDLT645_97.h"
#ifdef MD_MDLT645_97

const TOad_DI97_tab OAD_Tab[]={
	{0x00100200,0x901F},
	{0x00100201,0x9010},
	{0x00100202,0x9011},
	{0x00100203,0x9012},
	{0x00100204,0x9013},
	{0x00100205,0x9014},
	{0x00200200,0x902F},
	{0x00200201,0x9020},
	{0x00200202,0x9021},
	{0x00200203,0x9022},
	{0x00200204,0x9023},
	{0x00200205,0x9024},
	{0x00300200,0x911F},//组合无功1
	{0x00300201,0x9110},
	{0x00300202,0x9111},
	{0x00300203,0x9112},
	{0x00300204,0x9113},
	{0x00300205,0x9114},
	{0x00400200,0x912F},//组合无功2
	{0x00400201,0x9120},
	{0x00400202,0x9121},
	{0x00400203,0x9122},
	{0x00400204,0x9123},
	{0x00400205,0x9124},
	{0x00500200,0x913F},//1象限
	{0x00500201,0x9130},
	{0x00500202,0x9131},
	{0x00500203,0x9132},
	{0x00500204,0x9133},
	{0x00500205,0x9134},
	{0x00600200,0x915F},//2象限
	{0x00600201,0x9150},
	{0x00600202,0x9151},
	{0x00600203,0x9152},
	{0x00600204,0x9153},
	{0x00600205,0x9154},
	{0x00700200,0x916F},//3象限
	{0x00700201,0x9160},
	{0x00700202,0x9161},
	{0x00700203,0x9162},
	{0x00700204,0x9163},
	{0x00700205,0x9164},
	{0x00800200,0x914F},//4象限
	{0x00800201,0x9140},
	{0x00800202,0x9141},
	{0x00800203,0x9142},
	{0x00800204,0x9143},
	{0x00800205,0x9144},

	{0x20000200,0xb61f},//电压
	{0x20000201,0xb611},
	{0x20000202,0xb612},
	{0x20000203,0xb613},
	{0x20010200,0xb62f},//电流
	{0x20010201,0xb621},
	{0x20010202,0xb622},
	{0x20010203,0xb623},

	{0x20040200,0xb63f},//有功功率
	{0x20040201,0xb630},
	{0x20040202,0xb631},
	{0x20040203,0xb632},
	{0x20040204,0xb633},

	{0x20050200,0xb64f},
	{0x20050201,0xb640},
	{0x20050202,0xb641},
	{0x20050203,0xb642},
	{0x20050204,0xb643},

/*	{0x20060200,0x0205FF00},
	{0x20060201,0x02050000},
	{0x20060202,0x02050100},
	{0x20060203,0x02050200},
	{0x20060204,0x02050300},*/

	{0x200A0200,0xb65f},
	{0x200A0201,0xb650},
	{0x200A0202,0xb651},
	{0x200A0203,0xb652},
	{0x200A0204,0xb653},

//	{0x21310201,0x03100100},//本月电压合格率统计数据
//	{0x21320201,0x03100200},
//	{0x21330201,0x03100300},


	{0x10100200,0xA01F}, //当前正有最大需量数据块
	{0x10100200,0xb01F}, //发生时间
	{0x10200200,0xA02F},
	{0x10200200,0xb02F},
	{0x10300200,0xA11F},
	{0x10300200,0xb11F},
	{0x10400200,0xA12F},
	{0x10400200,0xb12F},
	{0x10500200,0xA13F},
	{0x10500200,0xb13F},
	{0x10600200,0xA15F},
	{0x10600200,0xb15F},
	{0x10700200,0xA16F},
	{0x10700200,0xb16F},
	{0x10800200,0xA14F},
	{0x10800200,0xb14F},
	{0x20140200,0xc020}, //运行状态字
	{0x40000200,0xc010}, //日期!!!!
	{0x40000200,0xc011} //时间---依靠日期进行置位抄读
};

const TOad_DI97_tab Month_Tab[]={
	{0x00100200,0x941f}, //上月正有
	{0x00200200,0x942f},
	{0x00300200,0x951f},	
	{0x00400200,0x952f},
	{0x00500200,0x953f},
	{0x00600200,0x955f},
	{0x00700200,0x956f},	
	{0x00800200,0x954f},

	{0x10100200,0xa41f}, //上月正有需量
	{0x10100200,0xb41f}, //发生时间
	{0x10200200,0xa42f},
	{0x10200200,0xb42f},
	{0x10300200,0xa51f},
	{0x10300200,0xb51f},
	{0x10400200,0xa52f},
	{0x10400200,0xb52f},
	{0x10500200,0xa53f},
	{0x10500200,0xb53f},
	{0x10600200,0xa55f},
	{0x10600200,0xb55f},
	{0x10700200,0xa56f},
	{0x10700200,0xb56f},
	{0x10800200,0xa54f},
	{0x10800200,0xb54f}
};

BOOL Real_OAD2DI(uint32 oad,uint16 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(OAD_Tab);wI++)
	{
		if(OAD_Tab[wI].oadd == oad)
		{
			pListDI[byRc++]	= OAD_Tab[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

BOOL Month_OAD2DI(uint32 oad,uint16 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;
	
	for(wI=0;wI<ArraySize(Month_Tab);wI++)
	{
		if(HIWORD(Month_Tab[wI].oadd) == HIWORD(oad))
		{
			pListDI[byRc++]	= Month_Tab[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

BOOL mdlt97_TxNext(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{//发送后续帧
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645_97 *pApp=(TMDLT645_97 *)pFramePara->App;
//TMeterEvtInfo *pEvtInfo;
uint32 dwOffset=0;
uint8 byJ,byTxFrame=0;

	*fNext	= 0;
	*pwFrameLen	= 0;
	if(pFramePara->dwMainOad == 0xDF620302)
	{//召唤突发上送的事件
		return FALSE;
	}
/*	else if(pApp->byFrameFlag & BIT1)
	{//收到否认
		if(pFramePara->dwMainOad == 0)
		{
			//确定否认的包
			for(byI=0;byI<pApp->byNum;byI++)
			{
				if(pApp->CJInfo[byI].byRxValid)
					continue;
				if(pApp->CJInfo[byI].byreTryDINo < pApp->CJInfo[byI].byreTryDINum)
				{//需要重发
					for(;(pApp->CJInfo[byI].byreTryDINo<pApp->CJInfo[byI].byreTryDINum)&&(byTxFrame<pFramePara->byMaxFrame);pApp->CJInfo[byI].byreTryDINo++)
					{
						byTxFrame++;
						dwOffset	+= Tx_M645_97_Read(pFramePara->bAddPrefix,pApp->CJInfo[byI].reTryDI[pApp->CJInfo[byI].byreTryDINo],NULL,0,pSa->addr,&pBuf[dwOffset]);
					}
				}
			}
			if(byI >= pApp->byNum)
				pApp->byFrameFlag &= ~BIT1;
		}	
		else if(pFramePara->dwMainOad == 0xDF620301)
		{//事件采集
			return TRUE;
		}		
		if(dwOffset)
		{
			*fNext	= (uint32)mdlt97_TxNext;
			*pwFrameLen	= (uint16)dwOffset;
			return TRUE;
		}
	}*/
	if(pApp->byFrameFlag & BIT0)
	{//发送上一包没有发送结束的帧
		for(byJ=pApp->byStepy;(byJ<pApp->CJInfo[pApp->byStepx].byDINum)&&(byTxFrame<pFramePara->byMaxFrame);byJ++)
		{
			byTxFrame++;
			dwOffset	+= Tx_M645_97_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byStepx].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
		}
		pApp->byStepy= byJ;
		if(byJ>=pApp->CJInfo[pApp->byStepx].byDINum)
		{
			pApp->byFrameFlag &= ~BIT0;
		}
		else
		{
			pApp->byStepy	= byJ;
			*fNext	= (uint32)mdlt97_TxNext;
		}
	}
	*pwFrameLen	= (uint16)dwOffset;
	return (byTxFrame != 0);
}

BOOL mdlt645_97_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645_97 *pApp=(TMDLT645_97 *)pFramePara->App;
uint32 dwOffset=0;
uint8 byI,byJ,byNum,byTxFrame=0;

	*fNext	= 0;
	if(pFramePara->dwMainOad == 0xDF620302)
	{//97暂时不要求
		return FALSE;
	}
	if(pFramePara->dwMainOad == 0xDF620305)
	{
		return FALSE;
	}
	pApp->byFrameFlag	= 0;
	pApp->oldTxDI		= 0;	
	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	memset(pApp->CJInfo,0,sizeof(pApp->CJInfo));
	pApp->byNum	= 0;
	if(pFramePara->dwMainOad == 0xDF620301)
	{//事件抄读
		return FALSE;
	}
	if((pFramePara->dwMainOad == 0x50020200)
		||(pFramePara->dwMainOad == 0x50030200)||(pFramePara->dwMainOad == 0x50040200))
	{
		pFramePara->byReal_Frz	= 1;
	}		
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{//实时数据或者由实时转冻结
			byNum=ArraySize(pApp->DI);
			if(Real_OAD2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
			{
				if(pFramePara->txOads[byI] == 0x40000200)	//时间分2次接收，可能不全
					memset(&pApp->meterTime,0xFF,sizeof(TTime));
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
					dwOffset	+= Tx_M645_97_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byNum].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
				}
				pApp->CJInfo[pApp->byNum].byDINum = byNum;
				if(byJ<byNum)
				{
					pApp->byStepx= pApp->byNum;
					pApp->byStepy= byJ;
					*fNext	= (uint32)mdlt97_TxNext;
					//发送分帧
					pApp->byFrameFlag	|= BIT0;
					pApp->byNum++;
				}
				else if(pApp->CJInfo[pApp->byNum].byreTryDINum)
				{//异常情况下重读
					*fNext	= (uint32)mdlt97_TxNext;
				}
				pFramePara->realTxOadNum++;
				if(pApp->byFrameFlag & BIT0)
					break;
			}
			else//该OAD没有对应的DI
			{
				pFramePara->realTxOadNum++;
				pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
			}
			pApp->byNum++;
			pApp->dwCurvFrzTime	= 0;
		}
		else if(pFramePara->dwMainOad == 0x50060200)
		{//月冻结
			byNum=ArraySize(pApp->DI);
			if(Month_OAD2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
			{
				pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
				if(pFramePara->realTxOadNum)
				{
					if((byNum+byTxFrame) > pFramePara->byMaxFrame)
						break;
				}
				for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
				{
					if(byTxFrame >= pFramePara->byMaxFrame)
						break;
					byTxFrame++;
					dwOffset	+= Tx_M645_97_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byNum].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
				}
				pApp->CJInfo[pApp->byNum].byDINum = byNum;
				if(byJ<byNum)
				{
					pApp->byStepx= pApp->byNum;
					pApp->byStepy= byJ;
					*fNext	= (uint32)mdlt97_TxNext;
					//发送分帧
					pApp->byFrameFlag	|= BIT0;
					pApp->byNum++;
				}
				else if(pApp->CJInfo[pApp->byNum].byreTryDINum)
				{//异常情况下重读
					*fNext	= (uint32)mdlt97_TxNext;
				}
				pFramePara->realTxOadNum++;
				if(pApp->byFrameFlag & BIT0)
					break;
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

void Rx_97Date(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645_97 *p=(TMDLT645_97*)pPara->App;

	if(byLen==4)
	{
		p->meterTime.wYear = 2000+Bcd2Bin(pBuf[3]);
		p->meterTime.Mon   = Bcd2Bin(pBuf[2]);
		p->meterTime.Day   = Bcd2Bin(pBuf[1]);
	}
}

void Rx_97Time(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645_97 *p=(TMDLT645_97*)pPara->App;
DATETIME_S dtime;
uint8 data[32] = {0};
uint8 len = 0;

	if(byLen == 3)
	{
		p->meterTime.Hour = Bcd2Bin(pBuf[2]);
		p->meterTime.Min  = Bcd2Bin(pBuf[1]);
		p->meterTime.Sec  = Bcd2Bin(pBuf[0]);
		p->meterTime.wMSec = 0;
		if(TimeIsValid(&p->meterTime))
		{
			data[len++] = dt_datetime_s;
			dtime.year  = p->meterTime.wYear;
			dtime.month = p->meterTime.Mon;
			dtime.day   = p->meterTime.Day;
			dtime.hour  = p->meterTime.Hour;
			dtime.minute = p->meterTime.Min;
			dtime.second = p->meterTime.Sec;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
			gdw698_write_record(wMPNo, pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, oad, data, len);			
		}
		else
			Trace("meter time err[%02d-%02d-%02d %02d:%02d:%02d]",p->meterTime.wYear%100,p->meterTime.Mon,p->meterTime.Day,p->meterTime.Hour,p->meterTime.Min,p->meterTime.Sec);
	}
	else
		Trace("frame length[%d]error",byLen);
}

void Rx_Energy(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint8 byNo;
uint32 dwDD,len=0;
uint8 data[50] = {0};

	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/4),5);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = LLBYTE(oad);
		for (byNo=0;byNo<LLBYTE(oad)-1;byNo++)
			data[len++] = dt_null;
	}
	for(byNo=0;(byNo<(byLen/4))&&(byNo<5);byNo++)
	{
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if((HIWORD(oad)==0x0000) ||  (HIWORD(oad) == 0x0030) || (HIWORD(oad)==0x0040))
		{
			if (pBuf[3]&BIT7)
				dwDD = MDW((uint8)(pBuf[3]&0x7F),pBuf[2],pBuf[1],pBuf[0]);
		}
		if(IsBCD(dwDD))
		{
			dwDD = DWBcd2Bin(dwDD);
			if((HIWORD(oad)==0x0000) ||  (HIWORD(oad) == 0x0030) || (HIWORD(oad)==0x0040))
			{
			    int32 ltmp = 0;
				data[len++] = dt_double_long;
				if (pBuf[3]&BIT7)
					ltmp	= (int32)(0-dwDD);
				else
					ltmp	= (int32)dwDD;
				len	+= gdw698Buf_double_long(&data[len],&ltmp,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwDD,TD21);
			}
		}
		else
			data[len++] = dt_null;
		pBuf += 4;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

void Rx_Voltage(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint32 dwVCV;
uint16 wData;
uint8 byNo,len = 0;
uint8 data[30] = {0};
uint8 dataLen = 2;
	
	if(byLen<2)
		return;
	else if(byLen-1>6)
		dataLen = 3;
	else if(byLen==3)
		dataLen = 3;
	else
		dataLen = 2;
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/dataLen),3);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/dataLen))&&(byNo<3);byNo++)
	{//将BCD转化为二进制
		if(dataLen==3)
		{
			dwVCV = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			wData = (uint16)(dwVCV>>4);
		}
		else
		{
			dwVCV = MDW(0,0,pBuf[1],pBuf[0]);
			wData = (uint16)(dwVCV<<4);
		}		
		if(IsBCD(dwVCV))
		{
			data[len++] = dt_long_unsigned;
			wData = WBcd2Bin(wData);
			len	+= gdw698Buf_long_unsigned(&data[len],&wData,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += dataLen;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

void Rx_Current(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint32 dwVCI,dwValue = 0;
uint8 byNo,len = 0;
uint8 data[30] = {0};
uint8 dataLen = 2;

	if(byLen<2)
		return;
	else if(byLen-1>6)
		dataLen = 3;
	else if(byLen==3)
		dataLen = 3;
	else
		dataLen = 2;
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/dataLen),3);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/dataLen))&&(byNo<3);byNo++)
	{
		if(dataLen==3)
			dwVCI = MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		else
		{
			dwVCI = MDW(0,0,(uint8)(pBuf[1]&0x7f),pBuf[0]);
			dwVCI = (dwVCI<<4);
		}
		if(IsBCD(dwVCI))
		{
			dwVCI = DWBcd2Bin(dwVCI);
			data[len++] = dt_double_long;
			if(pBuf[dataLen - 1]&0x80)
			{//取符号
				dwValue = (0-dwVCI);
			}
 			else
 				dwValue = dwVCI;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += dataLen;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}
/*******
有功功率********/
void Rx_P97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint32 dwData;
int32 dwValue = 0;
uint8 byNo,len = 0;
uint8 data[30] = {0};

	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/3),4);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/3))&&(byNo<4);byNo++)
	{
		dwData		= MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwData))
		{
			dwData		= DWBcd2Bin(dwData);
			data[len++] = dt_double_long;
			if(pBuf[2]&0x80)
			{//取符号
				dwValue = (0-dwData);
			}
 			else
 				dwValue = dwData;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += 3;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}
/*******
无功功率********/
void Rx_Q97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint32 dwData;
int32 dwValue = 0;
uint8 byNo,len = 0;
uint8 data[30] = {0};
	
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/2),4);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/2))&&(byNo<4);byNo++)
	{
		dwData = MDW(0,0,(uint8)(pBuf[1]&0x7f),pBuf[0]);
		if(IsBCD(dwData))
		{
			dwData		= DWBcd2Bin(dwData) * 100;
			data[len++] = dt_double_long;
			if(pBuf[1]&0x80)
			{//取符号
				dwValue = (0-dwData);
			}
			else
				dwValue = dwData;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += 2;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

void Rx_PE97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint16 wData;
long dwValue = 0;
uint8 byNo,len = 0;
uint8 data[30] = {0};

	len = 0;
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/2),4);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/2))&&(byNo<4);byNo++)
	{
		wData = MW((uint8)(pBuf[1]&0x7f),pBuf[0]);
		if(IsBCD(wData))
		{
			wData		= WBcd2Bin(wData);
			data[len++] = dt_long;
			if(pBuf[1]&0x80)
			{//取符号
				dwValue = (0-wData);
			}
 			else
 				dwValue = wData;
			len	+= gdw698Buf_long(&data[len],(short*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += 2;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

void Rx_XLData(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645_97 *p=(TMDLT645_97*)pPara->App;
uint8 byNo;
uint32 dwValue;

	p->positiveFlag = 0;
	memset(p->tempXLData,0,sizeof(p->tempXLData));
	for(byNo=0;(byNo<(byLen/3))&&(byNo<5);byNo++)
	{
		if((oad==0x10300200) || (oad==0x10400200))//只有无功有符号
		{
			if((pBuf[2]&0x80)==0x80)//1: 组合无功最大需量的最高位是符号位，0正1负。取值范围：0.0000～79.0000。
			{
				pBuf[2]&=0x7F;
				dwValue = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
				p->positiveFlag |= (1<<byNo);
			}
			else
			{
				dwValue = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
			}
		}
		else
		{
			dwValue = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
		}
		p->tempXLData[byNo] = dwValue;
		pBuf += 3;
	}
}

void Rx_XLTime(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645_97 *p=(TMDLT645_97*)pPara->App;
DATETIME_S dtime;
uint8 byNo;
uint32 len = 0,dwValue = 0;
uint8 data[100] = {0};
int32 ldata=0;
TTime tTime;
	
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/4),5);
	}
	GetTime(&tTime);
	for(byNo=0;(byNo<(byLen/4))&&(byNo<5);byNo++)
	{
		data[len++] = dt_structure;
		data[len++] = 2;
		
		if((oad==0x10300200) || (oad==0x10400200))
		{
			if(p->positiveFlag&(1<<byNo))
			{
				ldata = (int32)(0-p->tempXLData[byNo]);
			}
			else
			{
				ldata = (int32)p->tempXLData[byNo];
			}
			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],&ldata,TD21);
		}
		else
		{
			dwValue = p->tempXLData[byNo];
			data[len++] = dt_double_long_unsigned;
			len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);
		}
		data[len++] = dt_datetime_s;
		dtime.month =  Bcd2Bin(pBuf[3]);
		dtime.day   =  Bcd2Bin(pBuf[2]);
		dtime.hour  =  Bcd2Bin(pBuf[1]);
		dtime.minute = Bcd2Bin(pBuf[0]);
		dtime.second = 0;
		if(dtime.month && dtime.day)
		{
			if((pPara->dwMainOad==0x50060200) &&(dtime.month==12))//需量发生时间没有年,12月代表去年
				tTime.wYear--;
			dtime.year  = tTime.wYear;
		}
		else
			dtime.year  = 0;
		len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		pBuf += 4;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, oad, data, len);
}

static uint8 _invertBit(uint8 data)
{
int i =0;
char byTmp = 0, byVal= 0;

	for(i=0;i<8;i++)
	{
		byTmp = (data&(1<<i))?1:0;
		byVal |= (byTmp <<(7-i) );
	}
	return byVal;
}
void Rx_Status97(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint8 len=0,byI;
uint8 data[60] = {0};

	data[len++] = dt_array;
	data[len++] = byLen;
 	for(byI=0;byI<byLen;byI++)
 	{
		data[len++] = dt_bit_string;
		data[len++] = 8;
		data[len++] = _invertBit(pBuf[0]);
 	}
	if(byLen==0)
		data[len++] = dt_null;
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, oad, data, len);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : RxMonitor_RealData
//	函数功能 : 实时数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 
//	时    间 : 2024年2月29日
//	返 回 值 : void
//	参数说明 : HPARA pPara,
//				uint16 wMPNo,
//				uint8 *pBuf
///////////////////////////////////////////////////////////////
void RxMonitor_RealData(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645_97 *pApp=(TMDLT645_97 *)pFramePara->App;
uint32 dwOAD=0xFFFFFFFF;
uint8 byRLen,byErr,byI,byJ;
TMDlt645_97Fm *pRxFm=(TMDlt645_97Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[2];
uint8 OldValue[60],Len;
uint16 wDI;
TTime tTime;
DATETIME_S dt_time;

	pFramePara->rxValid	= 1;
	byRLen	= MDlt645_97_RxDeal(pBuf,&wDI,&byErr);
	if((pFramePara->byReal_Frz && (pApp->byFreshFrzTime == 0))
		||((pFramePara->dwMainOad==0x50060200) && (pApp->byFreshFrzTime == 0)))
	{//一轮接收只写一次
		uint32 dwTime;
		Len	 = 0;
		pApp->byFreshFrzTime = 1;
		if((pFramePara->dwMainOad == 0x50040200)||(pFramePara->dwMainOad == 0x50060200))
		{
			dwTime = abs(pFramePara->dwDataReqTime-pFramePara->dwDataSaveTime);
			if(dwTime==60)//上日23:59
				dwTime = pFramePara->dwDataSaveTime + 60;
			else if(dwTime==86400)//上日00:00
				dwTime = pFramePara->dwDataSaveTime + 86400;
			else
				dwTime = pFramePara->dwDataSaveTime;
		}
		else
			dwTime = pFramePara->dwDataSaveTime;
		Sec2Time(dwTime,&tTime);
		OldValue[Len++] = dt_datetime_s;
		dt_time.year  = tTime.wYear;
		dt_time.month = tTime.Mon;
		dt_time.day   = tTime.Day;
		dt_time.hour  = tTime.Hour;
		dt_time.minute = tTime.Min;
		dt_time.second = tTime.Sec;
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
				Trace("645 DI[0x%08x]_[0x%08x]error!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
				continue;
			}
			for(byJ=0;byJ<pApp->CJInfo[byI].byDINum;byJ++)
			{//根据DI反推到OAD
				if(pApp->CJInfo[byI].DI[byJ] == wDI)
				{
					pApp->CJInfo[byI].byRxValid++;
					dwOAD	= pFramePara->txOads[byI];
					break;
				}
			}
		}
		if(dwOAD == 0xFFFFFFFF)
		{
			Trace("645 DI0x[%08x] can't find oad!!!",wDI);
			return;
		}
	}
	else
	{
		if(byErr != 1)
			Trace("645 recv length[%d]err DI[%x]!!!",pBuf[9],wDI);
		else
		{//对正反有无功电能在回应异常的情况下，需要检验是否需要重读
			pApp->byFrameFlag |= BIT1;
		}
		return;
	}
	switch(wDI)
	{
	case 0xc010: Rx_97Date(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;//日期
	case 0xc011: Rx_97Time(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;//时间
	case 0x901f: //正向有功
	case 0x9010:
	case 0x9011:
	case 0x9012:
	case 0x9013:
	case 0x9014:

	case 0x902F:
	case 0x9020:
	case 0x9021:
	case 0x9022:
	case 0x9023:
	case 0x9024:

	case 0x911F:
	case 0x9110:
	case 0x9111:
	case 0x9112:
	case 0x9113:
	case 0x9114:
		
	case 0x912F:
	case 0x9120:
	case 0x9121:
	case 0x9122:
	case 0x9123:
	case 0x9124:

	case 0x913F:
	case 0x9130:
	case 0x9131:
	case 0x9132:
	case 0x9133:
	case 0x9134:
	case 0x915F:
	case 0x9150:
	case 0x9151:
	case 0x9152:
	case 0x9153:
	case 0x9154:
	case 0x916F:
	case 0x9160:
	case 0x9161:
	case 0x9162:
	case 0x9163:
	case 0x9164:
	case 0x914F:
	case 0x9140:
	case 0x9141:
	case 0x9142:
	case 0x9143:
	case 0x9144:
	case 0x941f:
	case 0x942f:
	case 0x951f:
	case 0x952f:
	case 0x953f:
	case 0x954f:
	case 0x955f:
	case 0x956f:
		Rx_Energy(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0xb61f:
	case 0xb611:
	case 0xb612:
	case 0xb613: Rx_Voltage(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0xb62f:
	case 0xb621:
	case 0xb622:
	case 0xb623: Rx_Current(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0xb63f: //有功
	case 0xb630:
	case 0xb631:
	case 0xb632:
	case 0xb633: Rx_P97(pFramePara,wMPNo,dwOAD,pRead,byRLen); return;
	case 0xb64f: //无功
	case 0xb640:
	case 0xb641:
	case 0xb642:
	case 0xb643: Rx_Q97(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0xb65f:
	case 0xb650:
	case 0xb651:
	case 0xb652:
	case 0xb653: Rx_PE97(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0xA01F:
	case 0xA02F:
	case 0xA11F:
	case 0xA12F:
	case 0xA13F:
	case 0xA14F:
	case 0xA15F:
	case 0xA16F:
	case 0xa41f:
	case 0xa42f:
	case 0xa51f:
	case 0xa52f:
	case 0xa53f:
	case 0xa54f:
	case 0xa55f:
	case 0xa56f:
		Rx_XLData(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0xb01f:
	case 0xb02f:
	case 0xb11f:
	case 0xb12f:
	case 0xb13f:
	case 0xb14f:
	case 0xb15f:
	case 0xb16f:
	case 0xb41f:
	case 0xb42f:
	case 0xb51f:
	case 0xb52f:
	case 0xb53f:
	case 0xb54f:
	case 0xb55f:
	case 0xb56f:
		Rx_XLTime(pFramePara,wMPNo,dwOAD,pRead,byRLen); return;
	case 0xc020: Rx_Status97(pFramePara,wMPNo,dwOAD,pRead,byRLen); return;
	default:
		Trace("%x_DLT645 [%04x] no deal!!!",pFramePara->dwMainOad,wDI);
		break;
	}
}
/*
static void _Rx_EventCount(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pInBuf,uint8 byLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
TMeterEvtInfo *pEvtInfo=pGetEvtInfo(wMPNo);
uint32 dwNum = MDW(0,pInBuf[2],pInBuf[1],pInBuf[0]);
uint16 wOI=HIWORD(oad);
uint8 byNo;

	if(NULL == pEvtInfo)
		return;
	if(IsBCD(dwNum) && OI_EventNo(&wOI,&byNo,TD12) )
	{
		if( byNo<64 )
		{
			if(pEvtInfo->ValidFlag[byNo>>3] & (1<<(byNo&0x07)))
			{
				if(pEvtInfo->EventNum[byNo] != dwNum)
				{//抄事件
					pApp->byFrameFlag	|= BIT1;
				}
			}
			else
			{
				pEvtInfo->ValidFlag[byNo>>3] |= (1<<(byNo&0x07));
				if((pFramePara->byExtFunc&BIT3) && dwNum)
					pApp->byFrameFlag |= BIT1;
			}
			pEvtInfo->EventNum[byNo] = dwNum;
		}
	}
}

static void _makeVaiantData(uint8 *pBufIn,Variant *pVar,uint8 dataType)
{
uint32 dwTmp;
long ltemp=0;

	switch(dataType)
	{
	case 0x1C:
		pVar->tmVal.second = Bcd2Bin((uint8)(pBufIn[0]&0x7f));
		pVar->tmVal.minute = Bcd2Bin((uint8)(pBufIn[1]&0x7f));
		pVar->tmVal.hour   = Bcd2Bin((uint8)(pBufIn[2]&0x7f));
		pVar->tmVal.day    = Bcd2Bin((uint8)(pBufIn[3]&0x7f));
		pVar->tmVal.month  = Bcd2Bin((uint8)(pBufIn[4]&0x7f));
		pVar->tmVal.year   = (uint16)(Bcd2Bin((uint8)pBufIn[5]) + 2000);
		break;
	case 0x5:
		dwTmp = MDW(0,(uint8)(pBufIn[2]&0x7F),pBufIn[1],pBufIn[0]);
		dwTmp = DWBcd2Bin(dwTmp);
		if(pBufIn[2]&0x80)
			ltemp = (long)(0-dwTmp);
		else
			ltemp = (long)dwTmp;
		pVar->nVal = ltemp;
		break;
	case 0x6:
		dwTmp = MDW(pBufIn[3],pBufIn[2],pBufIn[1],pBufIn[0]);
		pVar->dwVal = DWBcd2Bin(dwTmp);
		break;
	case 0x12:
		dwTmp = MDW(0,0,pBufIn[1],pBufIn[0]);
		pVar->wVal = (uint16)DWBcd2Bin(dwTmp);
		break;
	default:break;
	}
	pVar->type = dataType;
}

static uint16 _FindOadValue(uint8 *pBuf,uint32 dwDataDI,uint32 dwOad,uint8 *pOADValue,TTime *stime,TTime *etime)
{
uint8 byTmp=0;
uint16 wLen1=0;
uint32 dwTemp=0;
uint16 wOI = (uint16)(dwDataDI>>16);
Variant var;

	memset(&var,0,sizeof(Variant));
	var.type = 0;
	switch(dwOad)
	{
	case 0x201E0200://开始时间
	case 0x40002200:
		if(dwDataDI==0x03300401)//校时记录
			pBuf += 4;
		_makeVaiantData(pBuf,&var,0x1C);
		DATETIME_S_Time(&var.tmVal,stime,TD12);
		break;
	case 0x20200200://结束时间
	case 0x40008200:
		if(dwDataDI == 0x03300401)
			pBuf += 10;
		else if( wOI==0x1001 || wOI==0x1002 || wOI==0x1003 || wOI==0x1101 || wOI==0x1102 || wOI==0x1103 ||
			wOI==0x1201 || wOI==0x1202 || wOI==0x1203 || wOI==0x1301 || wOI==0x1302 || wOI==0x1303 )
			pBuf += 125;
		else if( wOI==0x1400 || wOI==0x1500 || wOI==0x1B01 || wOI==0x1B02 ||
			wOI==0x1B03|| wOI==0x1C01 || wOI==0x1C02 || wOI==0x1C03 )
			pBuf += 70;
		else if(wOI==0x1600 || wOI==0x1700 || wOI==0x2000)
			pBuf += 73;
		else if(wOI==0x1F00)
			pBuf += 22;
		else if( wOI==0x1801 || wOI==0x1802 || wOI==0x1803 || wOI==0x1901 ||
			wOI==0x1902 || wOI==0x1903 || wOI==0x1A01 || wOI==0x1A02 || wOI==0x1A03 )
			pBuf += 109;
		else if(wOI==0x0311 || wOI==0x0306 || dwDataDI==0x03300D01 || dwDataDI==0x03300E01 ||
			dwDataDI==0x03301201 || dwDataDI==0x03350001 || dwDataDI==0x03360001 || dwDataDI==0x03370001)
		{
			pBuf += 6;
		}
		else if(wOI==0x0305)//全失压
			pBuf += 9;
		else if(dwDataDI==0x03300101)
		{
			var.type = 0x1C;
			break;
		}
		_makeVaiantData(pBuf,&var,0x1C);
		DATETIME_S_Time(&var.tmVal,etime,TD12);
		break;
	case 0x00102201://发生时正有总
		if(dwDataDI==0x03300D01 || dwDataDI==0x03300E01 || dwDataDI==0x03370001 || dwDataDI==0x03350001)
			pBuf += 12;
		else if(dwDataDI == 0x03360001)
			pBuf += 13;
		else if(dwDataDI == 0x03300101)
			pBuf += 10;
		else if(wOI==0x1400 || wOI==0x1B01 || wOI==0x1B02 || wOI==0x1B03)
			pBuf += 6;
 		else//..没有返回空，防止大数据
 		{
 			pOADValue[wLen1++] = dt_null;
 			return wLen1;
 		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00108201://结束时正有总
		if(dwDataDI==0x03300D01 || dwDataDI==0x03300E01)
			pBuf += 36;
		else if(dwDataDI == 0x03350001)
			pBuf += 20;
		else if(dwDataDI == 0x03360001)
			pBuf += 21;
		else if(wOI==0x1400 || wOI==0x1B01 || wOI==0x1B02 || wOI==0x1B03)
			pBuf += 76;
 		else//..没有返回空，防止大数据
 		{
 			pOADValue[wLen1++] = dt_null;
 			return wLen1;
 		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00202201://发生时反有总
		if(dwDataDI == 0x03300101)
			pBuf += 14;
		else if((dwDataDI == 0x03370001)||(dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01)||(dwDataDI==0x03350001))
			pBuf += 16;
		else//..没有返回空，防止大数据
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
 		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00208201://结束时反有总
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 40;
		else if(dwDataDI==0x03350001)
			pBuf += 24;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00502201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 20;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00602201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 24;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00702201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 28;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00802201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 32;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00508201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 44;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00608201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 48;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00708201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 52;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00808201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 56;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x20002200://电压
		if(1)
		{
			pOADValue[wLen1++] = dt_array;
			pOADValue[wLen1++] = 3;
			for (byTmp=0;byTmp<3;byTmp++)
			{
				if( !((wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
					||(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
					||(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903))
					)
				{
					pOADValue[wLen1++] = dt_null;
					continue;
				}
				if( byTmp==0 )
				{//A
					pBuf += 38;
				}
				if( byTmp==1 )
				{//B
					pBuf += (67-38);
				}
				if(  byTmp==2 )
				{//C
					pBuf += (96-67);
				}
				_makeVaiantData(pBuf,&var,0x12);
				wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
			}
			return wLen1;
		}
	case 0x20002201:
	case 0x20002202:
	case 0x20002203:
		if(wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
		{//A
			pBuf += 38;
		}
		else if(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
		{//B
			pBuf += 67;
		}
		else if(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903)
		{//C
			pBuf += 96;
		}
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x12);
		break;
	case 0x20012200://电流
		if(1)
		{
			if(wOI==0x0305)
			{
				pOADValue[wLen1++] = dt_array;
				pOADValue[wLen1++] = 1;
				pBuf += 6;
				_makeVaiantData(pBuf,&var,0x5);
				wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
				return wLen1;
			}
			pOADValue[wLen1++] = dt_array;
			pOADValue[wLen1++] = 3;
			for (byTmp=0;byTmp<3;byTmp++)
			{
				if( !((wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
					||(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
					||(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903))
					)
				{
					pOADValue[wLen1++] = dt_null;
					continue;
				}
				if(byTmp==0)
				{
					pBuf += 40;
				}
				if(byTmp==1)
				{
					pBuf += (69-40);
				}
				if(byTmp==2)
				{
					pBuf += (98-69);
				}
				_makeVaiantData(pBuf,&var,0x5);
				wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
			}
			return wLen1;
		}
	case 0x20012201:
	case 0x20012202:
	case 0x20012203:
		if(wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
		{
			pBuf += 40;
		}
		else if(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
		{
			pBuf += 69;
		}
		else if(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903)
		{
			pBuf += 98;
		}
		else if(wOI==0x0305)
		{
			pBuf += 6;
		}
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x5);
		break;
	case 0x20266200://电压不平衡率
		if(wOI == 0x1600)
		{
			pBuf += 70;
			dwTemp = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			var.wVal = (uint16)DWBcd2Bin(dwTemp);
			var.type = 0x12;
		}
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		break;
		}
	wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
	return wLen1;
}

static void _Rx_EventInfo(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pInBuf,uint8 byLen,uint32 dwDI)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TTime bTime;
TMeterEvtInfo *pEvtInfo=pGetEvtInfo(wMPNo);
OOP_EVENT_T Event698={0};
uint16 wDataLen = 0;
uint8 byI,byNo;
uint16 wOI = HIWORD(oad);

	Event698.nIndex = 0;
	if(NULL == pEvtInfo)
		return;
	for (byI=0;(byI<pFramePara->eventRoad.oadCols.nNum)&&(byI<32);byI++)
	{
		if(pFramePara->eventRoad.oadCols.oad[byI].value==0x20220200)
		{//事件次数填充进去
			if(OI_EventNo(&wOI,&byNo,TD12))
				Event698.nIndex = DWBcd2Bin(pEvtInfo->EventNum[byNo]);
		}
		else if(pFramePara->eventRoad.oadCols.oad[byI].value == 0x201E0200 )
		{
			_FindOadValue(pInBuf,dwDI,0x201E0200,Event698.data.buf,&bTime,&bTime);
			 DATETIME_S_Time(&Event698.tmStart,&bTime,TD21);
		}
		else if(pFramePara->eventRoad.oadCols.oad[byI].value == 0x20200200)
		{
			_FindOadValue(pInBuf,dwDI,0x20200200,Event698.data.buf,&bTime,&bTime);
			if(dwDI>0x03300000 && dwDI<0x03300D00 && dwDI!=0x03300401)
				memset(&Event698.tmEnd,0xFF,7);
			else
				DATETIME_S_Time(&Event698.tmEnd,&bTime,TD21);
		}
		else
		{
			Event698.data.cols.oad[Event698.data.cols.nNum].value = pFramePara->eventRoad.oadCols.oad[byI].value;
			Event698.data.idLen[Event698.data.cols.nNum] = (uint8)_FindOadValue(pInBuf,dwDI,pFramePara->eventRoad.oadCols.oad[byI].value,&Event698.data.buf[wDataLen],&bTime,&bTime);
			wDataLen += Event698.data.idLen[Event698.data.cols.nNum];
			Event698.data.cols.nNum++;
		}
	}
	Event698.data.len = (uint8)wDataLen;
	WriteEvent(wMPNo,(oad&0xFFFFFF00), &Event698);
}

static void _RxMonitor_Event(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint32 dwDI;
uint8 byRLen,byErr;
TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];

	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);
	pFramePara->rxValid	= 1;
	if(byErr)
		return;
	switch(dwDI)
	{
	default:
		break;
	case 0x03110000://掉电次数
	case 0x03370000://电源异常
	case 0x03300D00://开盖
	case 0x03300E00://开端钮盒
	case 0x03360000://负荷开关误动作
	case 0x03350000://恒定磁场
	case 0x03300000://编程
	case 0x03300100://电表清零
	case 0x03300200: //需量清零
	case 0x03300300: //事件清零
	case 0x03300400: //校时事件
	case 0x14000001://电压逆相序
	case 0x03020000: //欠压事件(停用)
	case 0x11010001:
	case 0x11020001: //欠压事件
	case 0x11030001://欠压事件
	case 0x13010001: //断相事件
	case 0x13020001: //断相事件
	case 0x13030001: //断相事件
	case 0x19010001://过流A相
	case 0x19020001://过流B相
	case 0x19030001://过流C相
	
		_Rx_EventCount(pFramePara,wMPNo,pFramePara->eventRoad.oadMain.value,&pRxData[4],byRLen);
		return;
	case 0x03300D01://开盖事件
	case 0x03300E01://开端钮盒事件
	case 0x03360001://负荷开关误动作事件
	case 0x03350001://恒定磁场事件
	case 0x03110001://掉电事件
	case 0x03370001://电源事件
	case 0x03300001://编程
	case 0x03300101://恒定磁场事件
	case 0x03300201: //需量清零
	case 0x03300301: //事件清零
	case 0x03300401: //校时事件
	case 0x1400FF01: //电压逆相序事件
	case 0x1101FF01:
	case 0x1102FF01: //欠压事件
	case 0x1103FF01://欠压事件
	case 0x1301FF01: //断相事件
	case 0x1302FF01: //断相事件
	case 0x1303FF01: //断相事件
	case 0x1901FF01://过流A相
	case 0x1902FF01://过流B相
	case 0x1903FF01://过流C相		
		_Rx_EventInfo(pFramePara,wMPNo,pFramePara->eventRoad.oadMain.value,&pRxData[4],byRLen,dwDI);
		return;
	}
}

static void _RxMonitor_CjEx(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{// 收到状态字后的召唤
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
TDataCjPara *pDataCjPara;
uint32 dwDI,dwTmp;
uint8 byRLen,byErr;
uint16 wlen = 0, count = 0;
uint8 eventBuf[1024];
OOP_METER_T meterCfg;

	if(pFramePara->wReqType || (pFramePara->byStep != 0x81))//非重新召读状态字(byStep == 0x81)时进行解析(-0x33),MastHPLC.c中对事件透传时需要完整帧(_DealReport645)
		byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr); // 数据域长度	
	if(pFramePara->wReqType == 0)
	{
		if(pFramePara->byStep >= 0x80)//重抄状态字
			return;
		if(byErr == 0)
		{
			if(dwDI == pApp->DILst[pApp->byCJDIRPtr-1])
			{
				if((byRLen+pApp->byRxWptr) >= 247)
				{					
					if(pApp->byRxDINum)
					{
						wlen = 0;
						wlen += 2;//前面两个字节存储长度
						GetMP698Para(wMPNo,&meterCfg);
						wlen += gdw698buf_OAD(&eventBuf[wlen],&meterCfg.basic.port.value,TD21);
						eventBuf[wlen++] = 0;
						if((pApp->byCJDINum != 1)||(pApp->DILst[0] != 0x04001501))
						{
							eventBuf[6]	= pApp->byRxDINum;
							memcpy(&eventBuf[wlen],pApp->EventBuf,pApp->byRxWptr);
							wlen	+= pApp->byRxWptr;
						}
						eventBuf[0] = HIBYTE(wlen);
						eventBuf[1] = LOBYTE(wlen);
						if(eventBuf[6])
						{
							pDataCjPara	= pGetDataCjPara();
							SM_P(MPV_GVARS);
							dwTmp	= ++pDataCjPara->dwEvNo;
							SM_V(MPV_GVARS);
							DB_Write_Normal((uint16)(dwTmp%MAX_MP_NUM),0xFF100B00,eventBuf,wlen);									
						}
						pApp->byRxDINum	= 0;
						pApp->byRxWptr	= 0;
					}
					else return;
				}
				dwTmp	= byRLen+LEN_645FM_HEAD+LEN_645FM_TAIL+4;
				pApp->byRxWptr	+= (uint8)gdw698Buf_Num(&pApp->EventBuf[pApp->byRxWptr],&dwTmp,TD21);				    
				for(count=0;count<byRLen;count++)
				{
					pBuf[14+count] += 0x33;
				}					
				memcpy(&pApp->EventBuf[pApp->byRxWptr], &pBuf[0], dwTmp);
				pApp->byRxWptr	+= (uint8)dwTmp;
				pApp->byRxDINum++;
			}
		}
		if(pApp->byCJDIRPtr >= pApp->byCJDINum)
		{//写事件
			if(pApp->byRxDINum)
			{
				wlen = 0;
				wlen += 2;//前面两个字节存储长度
				GetMP698Para(wMPNo,&meterCfg);
				wlen += gdw698buf_OAD(&eventBuf[wlen],&meterCfg.basic.port.value,TD21);
				eventBuf[wlen++] = 0;
				if((pApp->byCJDINum != 1)||(pApp->DILst[0] != 0x04001501))
				{
					eventBuf[6]	= pApp->byRxDINum;
					memcpy(&eventBuf[wlen],pApp->EventBuf,pApp->byRxWptr);
					wlen	+= pApp->byRxWptr;
				}
				eventBuf[0] = HIBYTE(wlen);
				eventBuf[1] = LOBYTE(wlen);
				if(eventBuf[6])
				{
					pDataCjPara	= pGetDataCjPara();
					SM_P(MPV_GVARS);
					dwTmp	= ++pDataCjPara->dwEvNo;
					SM_V(MPV_GVARS);
					DB_Write_Normal((uint16)(dwTmp%MAX_MP_NUM),0xFF100B00,eventBuf,wlen);					
				}
				pApp->byRxDINum	= 0;
				pApp->byRxWptr	= 0;
			}
		}
	}
}*/

void mdlt645_97_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint16 wMPNo;
TSA sa={0};
uint8 i;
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
		sa.len	= 5;
		memcpy(sa.addr,pAddr,6);
		if(!TSA2MPSeqNo(&sa,0,&wMPNo))
			return;
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz||(pFramePara->dwMainOad == 0x50060200))
		{
			RxMonitor_RealData(pPara,wMPNo,pBuf);
		}
	/*	else if(pFramePara->dwMainOad == 0xDF620301)
		{//事件采集
			_RxMonitor_Event(pPara,wMPNo,pBuf);
		}
		else if(pFramePara->dwMainOad == 0xDF620302)
		{//突发采集
			_RxMonitor_CjEx(pPara,wMPNo,pBuf);
		}*/
	}
	else
		Trace("recv err address[%02x%02x%02x%02x%02x%02x]data!!!",pBuf[6],pBuf[5],pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
}

static BOOL mdlt645_97_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 200;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 600;	//字符最大间隔
	pCfg->dwRxDelayMax	= 5000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMDLT645_97);
	return TRUE;
}

void gy_MDLT645_97(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)mdlt645_97_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)mdlt645_97_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)Search645_97Frame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)mdlt645_97_TxMonitor;
}
#endif
