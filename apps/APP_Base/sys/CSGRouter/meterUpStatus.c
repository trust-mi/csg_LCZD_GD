//////////////////////////////////////////////////////////////////////////
//	文件功能 : 电表主动上报状态字相关处理
//////////////////////////////////////////////////////////////////////////
#include "app_base.h"
#include "meterUpStatus.h"
#include "transproxy.h"
#include "../../protocol/MDLT645/MCSG645.h"

extern uint8 Make645CtrlFrame(uint16 wMPNo, uint8 byCtrl, uint8* pBuf, uint32 dwDI, TTime* tTime, uint8* InBuf, uint8 InBufLen);
extern void _Rx_Vol_Cur_Err_Event(TMasterFramePara* pPara, uint16 wMPNo, uint8 byNo, uint8* pBuf, uint8 byLen);
extern void _Rx_ZeroLine_Err_Event(TMasterFramePara* pPara, uint16 wMPNo, uint8 byNo, uint8* pBuf, uint8 byLen);

//事件在主动上报状态字中的字节序号(1-61)
const uint8 EventNo[] = { 0xFF,20,36,52,69,14,15,16,32,48,17
						  ,33,49,18,34,50,19,35,51,21,37
						  ,53,23,39,55,24,40,56,22,38,54
						  ,64,65,66,67,71,74,80,81,82,83
						  ,84,85,86,87,88,89,90,91,92,10
						  ,11,70,72,73,93,94,95,12,0,13
						  ,68,26
};
//除序号0，14，15及序号52特殊外，其余最低字节为1,必抄项为2个，
const uint32 EventCountDI[] = { 0x04001501//电能表主动上报状态字
	,0x19010001,0x19020001,0x19030001,0x03110000,0x1d000001,0x1e000001,0x10010001,0x10020001,0x10030001,0x11010001
	,0x11020001,0x11030001,0x12010001,0x12020001,0x12030001,0x18010001,0x18020001,0x18030001,0x1c010001,0x1C020001
	,0x1C030001,0x13010001,0x13020001,0x13030001,0x1a010001,0x1a020001,0x1a030001,0x1b010001,0x1b020001,0x1b030001
	,0x14000001,0x15000001,0x16000001,0x17000001,0x1f000001,0x03050000,0x03300000,0x03300100,0x03300200,0x03300300
	,0x03300400,0x03300500,0x03300600,0x03300700,0x03300800,0x03300900,0x03300a00,0x03300b00,0x03300c00,0x03300d00
	,0x03300e00,0x03120000,0x20000001,0x21000000,0x03300f00,0x03301000,0x03301200,0x03350000,0x03360000,0x03370000
	,0x03060000,0x03BD0B00
};
//开始及结束时间DI之间的增量（次高字节）
const uint8 EventBEInc[] = { 0
	,0x20,0x20,0x20,0x00,0x00,0x00,0x24,0x24,0x24,0x24
	,0x24,0x24,0x24,0x24,0x24,0x20,0x20,0x20,0x11,0x11
	,0x11,0x24,0x24,0x24,0x20,0x20,0x20,0x11,0x11,0x11
	,0x11,0x11,0x12,0x12,0x05,0x00,0x00,0x00,0x00,0x00
	,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
	,0x00,0x00,0x12,0x00,0x00,0x00,0x00,0x00,0x00,0x00
	,0x00,0x00
};

meter_upEvent_ctrl* gpMpUpEventCtrl;

static HPARA _PV_mpUpEvent = NULL;

uint8 GetMeterEventTypeNum(void)
{
	return ArraySize(EventNo);
}

uint32 No2EventDI(uint8 byNo)
{//由序号直接到事件计数DI
	if (byNo >= ArraySize(EventCountDI))
		return 0;
	return EventCountDI[byNo];
}

BOOL No2EventNo(uint8* pbyNo, uint8* pbyEventNo, BOOL bDirect)
{//上报状态字中序号转换成对应的事件号(最多62个)
	uint8 byI;

	if (bDirect)
	{
		for (byI = 1; byI < ArraySize(EventNo); byI++)
		{
			if (*pbyNo == EventNo[byI])
			{
				*pbyEventNo = byI;
				return TRUE;
			}
		}
		if ((*pbyNo) < 96)
		{
			*pbyEventNo = 0;
			return TRUE;
		}
	}
	else if ((*pbyEventNo) && ((*pbyEventNo) < ArraySize(EventNo)))
	{
		*pbyNo = EventNo[*pbyEventNo];
		return TRUE;
	}
	return FALSE;
}

BOOL _DI2EventInfo(uint32 dwDI, uint8* pbyType)
{
	uint8 byI;

	for (byI = 1; byI < ArraySize(EventCountDI); byI++)
	{
		if (dwDI == EventCountDI[byI])
		{
			*pbyType = byI;//位置！
			return TRUE;
		}
	}
	return FALSE;
}

BOOL IsEventInfo(uint32 dwDI)
{
	BYTE byI;

	for (byI = 1; byI < ArraySize(EventCountDI); byI++)
	{
		if (HIWORD(dwDI) == HIWORD(EventCountDI[byI]))
		{
			return TRUE;
		}
	}
	return FALSE;
}

void AddEventUpMP(WORD wMPNo, uint32 dwFreshFlag)
{//加入事件上报测量点
//byRPtr:正在处理的测量点, byWPtr:下一个可写入位置
	uint8 byI;
	uint16 wMPNo2 = (uint16)(wMPNo & 0x7FFF);

	if (gpMpUpEventCtrl == NULL)
		return;
	if (csg_mp_IsGy07(wMPNo2))
	{
		if ((dwFreshFlag & BIT30) == 0)
			return;
	}
	else
	{//考虑698
		return;
	}
	os_SEM_P(_PV_mpUpEvent);
	if (gpMpUpEventCtrl->byRPtr == gpMpUpEventCtrl->byWPtr)
	{//队列为空,直接加入
		gpMpUpEventCtrl->MPLst[gpMpUpEventCtrl->byWPtr % MAX_EVENTMP_NUM] = wMPNo;
		gpMpUpEventCtrl->byWPtr++;
		gpMpUpEventCtrl->InitFlag[wMPNo2 >> 3] |= (uint8)(1 << (wMPNo2 & 0x07));
		os_SEM_V(_PV_mpUpEvent);
		return;
	}
	/* //正在处理该测量点，放进队列，下一次处理
	if ((gpMpUpEventCtrl->MPLst[gpMpUpEventCtrl->byRPtr % MAX_EVENTMP_NUM] & 0x7FFF) == wMPNo2)
	{//正在处理的就是该测量点,刷新标志,从头再扫
		gpMpUpEventCtrl->MPLst[gpMpUpEventCtrl->byRPtr % MAX_EVENTMP_NUM] |= (wMPNo & BIT15);
		gpMpUpEventCtrl->InitFlag[wMPNo2 >> 3] |= (uint8)(1 << (wMPNo2 & 0x07));
		os_SEM_V(_PV_mpUpEvent);
		return;
	}
	*/
	for (byI = (uint8)(gpMpUpEventCtrl->byRPtr + 1); byI != gpMpUpEventCtrl->byWPtr; byI++)
	{
		if ((gpMpUpEventCtrl->MPLst[byI % MAX_EVENTMP_NUM] & 0x7FFF) == wMPNo2)
		{//队列中已有该测量点,不再加入
			os_SEM_V(_PV_mpUpEvent);
			return;
		}
	}
	/* //IsNeedUpMeterEvent 函数里面判断
	if ((uint8)(gpMpUpEventCtrl->byWPtr - gpMpUpEventCtrl->byRPtr) >= MAX_EVENTMP_NUM)
	{//队列已满,丢掉最旧的一项
		gpMpUpEventCtrl->byRPtr++;
		gpMpUpEventCtrl->byNoOffset = 0;
		gpMpUpEventCtrl->byOldNoOffset = 0;
	}
	*/
	gpMpUpEventCtrl->MPLst[gpMpUpEventCtrl->byWPtr % MAX_EVENTMP_NUM] = wMPNo;
	gpMpUpEventCtrl->byWPtr++;
	gpMpUpEventCtrl->InitFlag[wMPNo2 >> 3] |= (uint8)(1 << (wMPNo2 & 0x07));
	os_SEM_V(_PV_mpUpEvent);
}

BOOL GetMPEventExFlag(uint16 wMPNo, uint32 dwDI, uint8* pbyNum, uint32* pDI)
{//获得事件扩充标识，如发生时间、结束时间
	uint8 byI, byJ, byNo2, byNum = 0, byNum2;
	uint32 LstDI[6];

	if (!_DI2EventInfo(dwDI, &byNo2))
		return FALSE;
	if (byNum == 0) //..这里完全是记录了，没有抄读必抄项？？？？？？有些不对
	{//没配事件发生时间，有记录的需要完整记录，否则加入必抄项
		if (EventBEInc[byNo2])
		{
			pDI[byNum++] = (dwDI | 0x0000FF00);
		}
	}
	if (dwDI == 0x03120000)
	{//需量超限
		LstDI[0] = 0x03120101;
		LstDI[1] = 0x03120201;
		LstDI[2] = 0x03120301;
		LstDI[3] = 0x03120401;
		LstDI[4] = 0x03120501;
		LstDI[5] = 0x03120601;
		byNum2 = 6;
	}
	else if (dwDI & BIT0)
	{//带事件记录的
//..???????????		if((byNo2 == 14) || (byNo2 == 15))
		if ((byNo2 == 5) || (byNo2 == 6))//..
		{//合闸及跳闸次数特殊
			LstDI[0] = dwDI + 0x100;
			byNum2 = 1;
		}
		else
		{
			LstDI[0] = dwDI + 0x100;
			LstDI[1] = LstDI[0] + (EventBEInc[byNo2] << 8);
			byNum2 = 2;
		}
	}
	else
	{
		LstDI[0] = dwDI + 1;
		byNum2 = 1;
	}
	for (byI = 0; byI < byNum; byI++)
	{
		//如果有抄记录信息的，不需要再抄发生事件结束时间
		if (LHBYTE(pDI[byI]) == 0xFF)
		{
			*pbyNum = byNum;
			return TRUE;
		}
	}
	for (byI = 0; byI < byNum2; byI++)
	{
		for (byJ = 0; byJ < byNum; byJ++)
		{//查找该标识有无
			if (LstDI[byI] == pDI[byJ])
				break;
		}
		if (byJ >= byNum)
		{
			pDI[byNum++] = LstDI[byI];
		}
	}
	*pbyNum = byNum;
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : IsNeedUpMeterEvent
//	函数功能 : 是否有测量点要主动上报事件
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2016年6月5日
//	返 回 值 : BOOL
//	参数说明 : WORD *pwMPNo
///////////////////////////////////////////////////////////////
BOOL IsNeedUpMeterEvent(uint16* pwMPNo, uint8 byCheck)
{
	uint16 wMPNo;
	uint8 byI, byJ, byNum = GetMeterEventTypeNum();

	os_SEM_P(_PV_mpUpEvent);
	if (gpMpUpEventCtrl->byRPtr == gpMpUpEventCtrl->byWPtr)
	{
		os_SEM_V(_PV_mpUpEvent);
		return FALSE;
	}
	if ((BYTE)(gpMpUpEventCtrl->byWPtr - gpMpUpEventCtrl->byRPtr) > MAX_EVENTMP_NUM)
	{//同时发生事件的测量点个数太多,只取前MAX_EVENTMP_NUM
		gpMpUpEventCtrl->byNoOffset = 0;
		gpMpUpEventCtrl->byOldNoOffset = 0;
		gpMpUpEventCtrl->byRPtr = gpMpUpEventCtrl->byWPtr - MAX_EVENTMP_NUM;
	}
	for (byI = gpMpUpEventCtrl->byRPtr; byI != gpMpUpEventCtrl->byWPtr; byI++)
	{
		wMPNo = (WORD)(gpMpUpEventCtrl->MPLst[byI & (MAX_EVENTMP_NUM - 1)] & 0x7FFF);
		if (csg_mp_IsValid(wMPNo))
		{
			if (gpMpUpEventCtrl->InitFlag[wMPNo >> 3] & (1 << (wMPNo & 0x07)))
			{
				gpMpUpEventCtrl->InitFlag[wMPNo >> 3] &= ~(1 << (wMPNo & 0x07));
				gpMpUpEventCtrl->byNoOffset = 0;
				gpMpUpEventCtrl->byOldNoOffset = 0;
			}
			for (byJ = gpMpUpEventCtrl->byNoOffset; byJ < byNum; byJ++)
			{
				if (gpMpUpEventCtrl->mpSatus[wMPNo].EventIncNum[byJ])
				{
					//TMetCfg_Base Cfg = { 0 };
					gpMpUpEventCtrl->byOldNoOffset = byJ;
					if (byCheck == 0)
						gpMpUpEventCtrl->byNoOffset = (BYTE)(byJ + 1);
					*pwMPNo = wMPNo;
					gpMpUpEventCtrl->byRPtr = byI;
					/*if (!sys_GetMPCfg(wMPNo, &Cfg))
					{
						os_SEM_V(_PV_mpUpEvent);
						return FALSE;
					}
					if (Cfg.byProtocolNo == 3)
					{
						pEventCtrl->F32.EventIncNum[byJ] = 0;
						pEventCtrl->MPLst[byI & (MAX_EVENTMP_NUM - 1)] = 0;
					}*/
					os_SEM_V(_PV_mpUpEvent);
					return TRUE;
				}
			}
			if (gpMpUpEventCtrl->MPLst[byI & (MAX_EVENTMP_NUM - 1)] & BIT15)
			{//事件上报结束，通知采集任务重新采集一遍主动上报状态字
				if (csg_mp_IsZBPort(wMPNo))
				{
					gpMpUpEventCtrl->ReReadMPLst[gpMpUpEventCtrl->byWPtr2 % MAX_EVENTMP_NUM] = wMPNo;
					gpMpUpEventCtrl->byWPtr2++;
				}
			}
		}
		gpMpUpEventCtrl->byNoOffset = 0;
		gpMpUpEventCtrl->byOldNoOffset = 0;
	}
	gpMpUpEventCtrl->byRPtr = byI;
	os_SEM_V(_PV_mpUpEvent);
	return FALSE;
}

BOOL IsNeedReReadUpStatus(uint16* pwMPNo)
{//上报完事件后需要重读的测量点号(只对载波)
	uint16 wMPNo;
	uint8 byNum;

	os_SEM_P(_PV_mpUpEvent);
	byNum = (uint8)(gpMpUpEventCtrl->byWPtr2 - gpMpUpEventCtrl->byRPtr2);
	if (byNum == 0)
	{
		os_SEM_V(_PV_mpUpEvent);
		return FALSE;
	}
	if (byNum > MAX_EVENTMP_NUM)
		gpMpUpEventCtrl->byRPtr2 = (BYTE)(gpMpUpEventCtrl->byWPtr2 - MAX_EVENTMP_NUM);
	while (gpMpUpEventCtrl->byRPtr2 != gpMpUpEventCtrl->byWPtr2)
	{
		wMPNo = gpMpUpEventCtrl->ReReadMPLst[gpMpUpEventCtrl->byRPtr2 % MAX_EVENTMP_NUM];
		if (csg_mp_IsZBPort(wMPNo))
		{
			gpMpUpEventCtrl->byRPtr2++;//抄读04001501之后再赋值,后续确认 密码 操作者代码之后屏蔽--todo
			*pwMPNo = wMPNo;
			os_SEM_V(_PV_mpUpEvent);
			return TRUE;
		}
		gpMpUpEventCtrl->byRPtr2++;
	}
	os_SEM_V(_PV_mpUpEvent);
	return FALSE;
}

BOOL GetUpMeterEventDI(uint16 wMPNo, uint8 byMaxDINum, uint8* pbyNum, uint8* pDIBuf)
{
	uint32 dwDI;
	uint8 byI, byJ, byLen = 0, byNum = 0, byCount = 0;
	uint32 DI[12];

	os_SEM_P(_PV_mpUpEvent);
	if ((uint8)(gpMpUpEventCtrl->byWPtr - gpMpUpEventCtrl->byRPtr) > MAX_EVENTMP_NUM)
	{//同时发生事件的测量点个数太多,只取前MAX_EVENTMP_NUM
		gpMpUpEventCtrl->byNoOffset = 0;
		gpMpUpEventCtrl->byOldNoOffset = 0;
		gpMpUpEventCtrl->byRPtr = gpMpUpEventCtrl->byWPtr - MAX_EVENTMP_NUM;
		os_SEM_V(_PV_mpUpEvent);
		return FALSE;
	}
	if (gpMpUpEventCtrl->mpSatus[wMPNo].EventIncNum[gpMpUpEventCtrl->byOldNoOffset] == 0)
	{
		os_SEM_V(_PV_mpUpEvent);
		return FALSE;
	}
	//非主动上报状态字,判断该表有没有配置该事件(获得测量点采集方案小于6)
	dwDI = EventCountDI[gpMpUpEventCtrl->byOldNoOffset];
	if (gpMpUpEventCtrl->byOldNoOffset)
	{
		if (!GetMPEventExFlag(wMPNo, dwDI, &byNum, DI))
		{
			os_SEM_V(_PV_mpUpEvent);
			return FALSE;
		}
	}
	pDIBuf[byLen++] = LLBYTE(dwDI);
	pDIBuf[byLen++] = LHBYTE(dwDI);
	pDIBuf[byLen++] = HLBYTE(dwDI);
	pDIBuf[byLen++] = HHBYTE(dwDI);
	if (gpMpUpEventCtrl->byOldNoOffset)
	{
		for (byI = 0; byI < gpMpUpEventCtrl->mpSatus[wMPNo].EventIncNum[gpMpUpEventCtrl->byOldNoOffset]; byI++)
		{
			for (byJ = 0; byJ < byNum; byJ++)
			{
				pDIBuf[byLen++] = LLBYTE(DI[byJ] + byCount);
				pDIBuf[byLen++] = LHBYTE(DI[byJ]);
				pDIBuf[byLen++] = HLBYTE(DI[byJ]);
				pDIBuf[byLen++] = HHBYTE(DI[byJ]);
			}
			byCount++;
			if (byCount >= 3)//最多上报最近3次
				break;
		}
		*pbyNum = (uint8)(byNum * byCount + 1);
	}
	else
		*pbyNum = 1;
	os_SEM_V(_PV_mpUpEvent);
	return TRUE;
}

BOOL GetMPAllRunInfo(uint16 wMPNo, uint8* pData)
{
	BOOL bRc = FALSE;

	//CHECKPTR(pData, FALSE);
	os_SEM_P(_PV_mpUpEvent);
	if (!bIsNullBuf(gpMpUpEventCtrl->mpSatus[wMPNo].UpStatus,sizeof(gpMpUpEventCtrl->mpSatus[wMPNo].UpStatus)))
	{
		bRc = TRUE;
	}
	else
		memset(&gpMpUpEventCtrl->mpSatus[wMPNo], 0, sizeof(meter_up_status));
	memcpy(pData, &gpMpUpEventCtrl->mpSatus[wMPNo], sizeof(meter_up_status));
	os_SEM_V(_PV_mpUpEvent);
	return bRc;
}

void InitMPAllRunInfo(WORD wMPNo, meter_up_status* pBuf)
{//
	CHECKPTR0(pBuf);
	if (GetMPAllRunInfo(wMPNo, (uint8*)pBuf))
	{
		os_SEM_P(_PV_mpUpEvent);
		if ((gpMpUpEventCtrl->InitFlag[wMPNo >> 3] & (1 << (wMPNo & 0x07))) == 0)
		{//上行任务已读
			memset(&pBuf->EventIncNum[0], 0, sizeof(pBuf->EventIncNum));
		}
		os_SEM_V(_PV_mpUpEvent);
	}
}

BOOL WriteMPAllRunInfo(uint16 wMPNo, meter_up_status data, uint32 dwFreshFlag)
{
	BOOL bRc = TRUE;
	uint16 wMPNo2 = (uint16)(wMPNo & 0x7FFF);

	AddEventUpMP(wMPNo, dwFreshFlag);
	if (dwFreshFlag == 0)
		return FALSE;
	os_SEM_P(_PV_mpUpEvent);
	memcpy(&gpMpUpEventCtrl->mpSatus[wMPNo2].byFramLen, &data, sizeof(meter_up_status));
	os_SEM_V(_PV_mpUpEvent);
	return bRc;
}

BOOL _HaveNewEvent(meter_up_status mpUpStatus, uint8* pFlag, uint8* pStatusFlag)
{
	uint8 byI, byEventNo, byNum = 0, byEventTypeNum = 96;

	if(pFlag==NULL)
		return FALSE;
	*pStatusFlag = 0;
	if (mpUpStatus.byFramLen == 10)
		byEventTypeNum = mpUpStatus.byFramLen * 8;
	else if (mpUpStatus.byFramLen < 12)
		return FALSE;
	for (byI = 0; byI < byEventTypeNum; byI++)
	{
		if (mpUpStatus.UpStatus[byI >> 3] & (1 << (byI & 0x07)))
		{
			if (No2EventNo(&byI, &byEventNo, TRUE))
			{
				if (byEventNo)
				{
					pFlag[byEventNo >> 3] |= (1 << (byEventNo & 0x07));
					//.test USE	*pStatusFlag	= 1;
				}
				else
					*pStatusFlag = 1;
				byNum++;
			}
		}
	}
	return (byNum != 0);
}

uint8 _GetMPIncNum(meter_up_status mpUpStatus, uint8 byType)
{
	uint8 byI, byEventNo, byNum = 0, byOffset = 0;
	uint8* pBuf = &mpUpStatus.FmData[0];//12是AA，13开始是增加的次数

	pBuf += 13;//12是AA，13开始是增加的次数
	if ((mpUpStatus.byFramLen <= 12)
		|| (byType == 0)
		|| (pBuf[0] == 0xAA))
		return 0;
	for (byI = 0; byI < 96; byI++)
	{
		if (mpUpStatus.UpStatus[byI >> 3] & (1 << (byI & 0x07)))
		{
			if (No2EventNo(&byI, &byEventNo, TRUE))
			{
				if (byEventNo == byType)
				{
					byNum = pBuf[byOffset];
					break;
				}
			}
			byOffset++;
			if (pBuf[byOffset] == 0xAA)
				break;
		}
	}
	return byNum;
}

BOOL GetMpEventNum(uint16 mpNo,uint32 dwDI,uint32* dwCount)
{
	uint8 byOffset = 0;

	if (_DI2EventInfo(dwDI, &byOffset))
	{
		os_SEM_P(_PV_mpUpEvent);
		*dwCount = gpMpUpEventCtrl->mpSatus[mpNo].EventNum[byOffset];
		os_SEM_V(_PV_mpUpEvent);
		return TRUE;
	}
	return FALSE;
}

void WriteMpEventNum(uint16 mpNo, uint32 dwDI, uint32 dwCount)
{
	uint8 byOffset = 0;

	if (csg_mp_IsValid(mpNo) == FALSE)
		return;
	if (_DI2EventInfo(dwDI, &byOffset))
	{
		os_SEM_P(_PV_mpUpEvent);
		gpMpUpEventCtrl->mpSatus[mpNo].EventNum[byOffset] = dwCount;
		os_SEM_V(_PV_mpUpEvent);
	}
}

void WriteMPUpStatus(uint16 wMPNo, uint8* pBuf, uint8 byRxLen)
{//电能表主动上报状态字(byRxLen代表帧长度)
	uint8 byUpStatus = 0, BufT[70] = { 0 };
	meter_up_status mpUpStatus = {0};
	uint32 dwI, dwValid = BIT31;
	uint8 byIncNum;


	InitMPAllRunInfo(wMPNo, &mpUpStatus);
	memcpy(mpUpStatus.UpStatus, pBuf, min(12,byRxLen));//拷贝状态字
	memcpy(mpUpStatus.FmData, pBuf, byRxLen);//拷贝原始数据
	mpUpStatus.byFramLen = byRxLen;
	if (_HaveNewEvent(mpUpStatus, BufT, &byUpStatus))
	{
		if (byUpStatus)
		{
			mpUpStatus.EventIncNum[0] = 1;
		}
		for (dwI = 0; dwI < GetMeterEventTypeNum(); dwI++)
		{
			byIncNum = _GetMPIncNum(mpUpStatus, (BYTE)dwI);
			if (byIncNum == 0)
				continue;
			if ((mpUpStatus.ValidFlag[dwI >> 3] & (1 << (dwI & 0x07))) == 0)
			{//个数有效
				mpUpStatus.EventNum[dwI] = 0;
			}
			//在抄读个数时不再生成事件
			//mpUpStatus.EventNum[dwI] |= BIT31;  //暂时未用到
			mpUpStatus.ValidFlag[dwI >> 3] |= (1 << (dwI & 0x07));
			//没有对应的事件记录
			if (byIncNum == 0xFF)
			{
				mpUpStatus.EventIncNum[0] = 1;
			}
			else
				mpUpStatus.EventIncNum[dwI] = byIncNum;
		}
		dwValid |= BIT30;
	}
	else
	{//698处理
		/*TMetCfg_Base cfg;
		WORD wNo;
		BYTE byProtocol;
		MP2No(wMPNo, &wNo);
		sys_GetMPCfg(wNo, &cfg);
		DrvNoMaster2Sys(&cfg.byProtocolNo, &byProtocol, TRUE);
		if (IsDlt698_45(byProtocol))
		{
			GetMPFnIndex(DT_F32, &dwOffset2);
			pF32 = (MPDT_F32*)&pUpBuf[dwOffset2];
			memset(pF32, 0, sizeof(MPDT_F32));
			pF32->EventIncNum[0] = 1;
		}*/
	}
	//BIT15为需要清除主动上报状态字
	WriteMPAllRunInfo((uint16)(wMPNo | BIT15), mpUpStatus, dwValid);
}

BOOL _MeterEventUpDaemon(void)
{//电能表事件透传处理
	uint32 DILst[MAX_METEREVENT_NUM] = { 0 };
	uint8 Data[256];
	TProxyInfo proxy;
	HPARA hData = NULL;
	TTime tTime = { 0 };
	uint32 dwRc, dwOffset,dwId;
	uint32 dwOldCount = 0, dwCount = 0;
	uint32 hash = 0xFFFFFFFF;
	uint16 len;
	uint16 wMPNo;
	uint8 dataLen, res;
	uint8 byI = 0, byNum = 0,byTmp=0;
	uint8* pRec, * pData = NULL;
	TMDlt645Fm* pHead = NULL;

	//透传上报电能表事件
	//IsNeedUpMeterEvent(&wMPNo, 0);
	if (!IsNeedUpMeterEvent(&wMPNo, 0))
	{
		return FALSE;
	}
	
	if (csg_mp_IsGy07(wMPNo))
	{//645-07规约
		if (!GetUpMeterEventDI(wMPNo, 6, &byNum, (BYTE*)&DILst[0]))
		{
			return FALSE;
		}
	}
	else 
	{//698处理
		return FALSE;
	}
	if (csg_mp_IsGy07(wMPNo))
	{
		if ((byNum == 1) && (DILst[0] == 0x04001501))
		{
			/*MPDT_F34 F34;
			if (GetMPRunInfo(wMPNo, DT_F34, &F34))
			{
				wTmp = F34.byFmLen;
				if (wTmp > sizeof(MPDT_F34))
					wTmp = sizeof(MPDT_F34);
				wLen += gdw698Buf_Num(&pBuf[wLen], &wTmp, TD21);
				memcpy(&pBuf[wLen], F34.FmData, wTmp);
				wLen += wTmp;
				para.wNum++;
			}*/
		}
		else
		{
			for (byI = 0; byI < byNum; byI++)
			{
				memset(Data, 0, sizeof(Data));
				memset(&proxy, 0, sizeof(proxy));
				hData = NULL;
				pRec = NULL;

				//组织参数
				proxy_mpParam(wMPNo, &proxy, 0, 200);
				proxy.taskWord = 0x80;

				proxy.len = Make645CtrlFrame(wMPNo, 0x11, Data, DILst[byI], &tTime, NULL, 0);
				proxy.hData = Data;
				if (proxy_send(&proxy, &hash) == PROXY_ERR_SUCCESS)
				{
					res = proxy_revc(hash, &hData, &len, proxy.timeOut + 1);
					//			Trace("result is %d ",res);
					if (res == PROXY_ERR_SUCCESS)
						pRec = (uint8*)hData;
				}
				if (hData)
				{
					dwRc = Search645_07Frame(FALSE, TRUE, pRec, (uint32)len, &dwOffset);
					if ((dwRc & FM_SHIELD) == FM_OK)
					{
						pHead = (TMDlt645Fm*)&pRec[dwOffset];
						if ((pHead->byCtrl & BIT7) && ((pHead->byCtrl & BIT6) == 0))
						{
							pData = (uint8*)(pHead + 1);
							Sub33(pData, pHead->byDataLen);
							if (pHead->byDataLen < sizeof(uint32))
								continue;
							dataLen = (uint8)(pHead->byDataLen - sizeof(uint32));
							dwId = MDW(pData[3], pData[2], pData[1], pData[0]);
							pData += sizeof(uint32);
							if (dwId == DILst[byI])
							{//todo,现在只处理电压逆向序 电流逆向序 零线电流异常
								if(_DI2EventInfo(dwId,&byTmp))
									dwCount = MDW(0, pData[2], pData[1], pData[0]);
								if ((DILst[0] == 0x14000001) || (DILst[0] == 0x15000001) || (DILst[0] == 0x03BD0B00))
								{
									if (byI == 0)
									{//处理次数
										/*switch (DILst[0])
										{
										case 0x14000001:
											mpReadAIEx(wMPNo, 33, &dwOldCount);
											break;
										case 0x15000001:
											dwOldCount = p->currentReverse_count[wMPNo];
											break;
										case 0x03BD0B00:
											dwOldCount = p->zeroLineErr_count[wMPNo];
											break;
										}*/
										if (!GetMpEventNum(wMPNo, DILst[0], &dwOldCount))
											dwOldCount = 0;
										if (dwOldCount)
										{
											if (dwCount <= dwOldCount)
											{//总次数小于等于上次总次数,不抄记录
												break;
											}
											else
											{//总次数大于上次总次数,处理差值
												if (dwCount - dwOldCount < byNum)
												{
													byNum = dwCount - dwOldCount;
													//byNum += 1;//包含上次总次数
												}
												WriteMpEventNum(wMPNo, DILst[0], dwCount);
											}
										}
										else
										{
											WriteMpEventNum(wMPNo, DILst[0], dwCount);
										}
									}
									else
									{//处理记录
										switch (DILst[0])
										{
										case 0x14000001:
											_Rx_Vol_Cur_Err_Event(NULL, wMPNo, 1, pData, dataLen);
											break;
										case 0x15000001:
											_Rx_Vol_Cur_Err_Event(NULL, wMPNo, 4, pData, dataLen);
											break;
										case 0x03BD0B00:
											_Rx_ZeroLine_Err_Event(NULL, wMPNo, 1, pData, dataLen);
											break;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	else
	{//698规约
		//--todo
	}
	return TRUE;
}

BOOL mpClrMeterStatus(uint16 wMPNo, uint8* pszStatus)
{
	uint8 Data[256];
	uint8 InitBuf[12] = { 0 };
	TProxyInfo proxy;
	meter_up_status mpUpStatus = { 0 };
	HPARA hData = NULL;
	TTime tTime = { 0 };
	uint32 dwRc, dwOffset, dwDI;
	uint32 hash = 0xFFFFFFFF;
	uint16 len;
	uint8  res;
	uint8 byI = 0;
	uint8* pRec, * pData = NULL;
	uint8 byDataLen = 0, byErr = 0;

	if (!csg_mp_IsValid(wMPNo))
		return FALSE;
	if (!csg_mp_IsGy07(wMPNo))//todo 698处理
		return FALSE;
	if(!GetMPAllRunInfo(wMPNo,(uint8*) & mpUpStatus))
		return FALSE;
	memset(Data, 0, sizeof(Data));
	memset(&proxy, 0, sizeof(proxy));
	//组织参数
	proxy_mpParam(wMPNo, &proxy, 0, 200);
	proxy.taskWord = 0x80;
	
	dwDI = 0x04001503;
	memset(&InitBuf[0], 0xFF, 12);
	for (byI = 0; byI < 96; byI++)
	{
		if (mpUpStatus.UpStatus[byI >> 3] & (1 << (byI & 0x07)))
			InitBuf[(byI >> 3)] &= ~(1 << (byI & 0x07));
	}
	proxy.len = Make645CtrlFrame(wMPNo, 0x14, Data, dwDI, &tTime, InitBuf, 12);
	proxy.hData = Data;
	if (proxy_send(&proxy, &hash) == PROXY_ERR_SUCCESS)
	{
		res = proxy_revc(hash, &hData, &len, proxy.timeOut + 1);
		//Trace("result is %d ",res);
		if (res == PROXY_ERR_SUCCESS)
			pRec = (uint8*)hData;
	}
	if (hData)
	{
		dwRc = Search645_07Frame(FALSE, TRUE, pRec, (uint32)len, &dwOffset);
		if ((dwRc & FM_SHIELD) == FM_OK)
		{
			pData= &pRec[dwOffset];
			byDataLen = MDlt645_07_RxDeal(pData, &dwDI, &byErr);
			return (byErr == 0);
		}
	}
	return FALSE;
}

BOOL _proxyevent_UpDaemon(void)
{
	uint16 wMPNo;
	BOOL bRec = TRUE;
	HPARA hData = NULL;
	uint8 Data[256];
	TProxyInfo proxy;
	TTime tTime = { 0 };
	uint32 hash = 0xFFFFFFFF;
	uint32 dwDI, dwOffset, dwRc;
	uint16 len;
	uint8  res;
	uint8* pRec = NULL;
	uint8 byDataLen = 0, byErr = 0;

	if (_MeterEventUpDaemon())
	{//电能表事件需要上报
		return TRUE;
	}
	if (IsNeedReReadUpStatus(&wMPNo))
	{//事件上报完后清除电能表状态字(645_07表)
		if (csg_mp_IsGy07(wMPNo))
		{
			//1、清除电能表状态字
			bRec = mpClrMeterStatus(wMPNo, NULL);
			if (bRec == FALSE) 
				return FALSE;

			//2、重读电表状态字
			memset(Data, 0, sizeof(Data));
			memset(&proxy, 0, sizeof(proxy));
			//组织参数
			proxy_mpParam(wMPNo, &proxy, 0, 200);
			proxy.taskWord = 0x80;

			proxy.len = Make645CtrlFrame(wMPNo, 0x11, Data, 0x04001501, &tTime, NULL, 0);
			proxy.hData = Data;
			if (proxy_send(&proxy, &hash) == PROXY_ERR_SUCCESS)
			{
				res = proxy_revc(hash, &hData, &len, proxy.timeOut + 1);
				if (res == PROXY_ERR_SUCCESS)
					pRec = (uint8*)hData;
			}
			if (hData)
			{
				dwRc = Search645_07Frame(FALSE, TRUE, pRec, (uint32)len, &dwOffset);
				if ((dwRc & FM_SHIELD) == FM_OK)
				{
					byDataLen = MDlt645_07_RxDeal(&pRec[dwOffset], &dwDI, &byErr);
					if ((dwDI == 0x04001501) && (byErr == 0))
					{
						WriteMPUpStatus(wMPNo, &pRec[dwOffset + 14], byDataLen);
						/*
						//2、读指针++  04001503可能会因为操作者代码失败
						os_SEM_P(_PV_mpUpEvent);
						gpMpUpEventCtrl->byRPtr2++;
						os_SEM_V(_PV_mpUpEvent);
						*/
					}
				}
			}
			return TRUE;
		}
	}
	return FALSE;
}

void InitMpUpEventStatus(void)
{
	uint32 dwFileLen = sizeof(meter_upEvent_ctrl);
	char iszName[120] = { 0 };
	TFileRead FR;
	TFileInfo FI;

	_PV_mpUpEvent = os_SEMInit();
	gpMpUpEventCtrl = MemAlloc(sizeof(meter_upEvent_ctrl));
	if(!gpMpUpEventCtrl)
	{
		app_Trace("InitMpUpEventStatus MemAlloc failed!\n");
		return;
	}
	GetFileFullName(FILE_METER_UP_STATUS, iszName);
	FileGetInfo(iszName, &FI);
	FR.iszName = iszName;
	if (FI.FileLen != dwFileLen)
	{
		CreateFixed(iszName, dwFileLen);
		memset(gpMpUpEventCtrl, 0, dwFileLen);
		return;
	}
	FR.idwOffset = 0;
	FR.idwBufLen = dwFileLen;
	FR.ipvBuf = gpMpUpEventCtrl;
	FileRead(&FR);
	if ((gpMpUpEventCtrl->dwImagicB == IMAGIC_START)
		&& (gpMpUpEventCtrl->dwImagicE == IMAGIC_END))
	{//文件有效
		return;
	}
	memset(gpMpUpEventCtrl, 0, dwFileLen);
}

void mpUpEventStatusSave(void)
{//掉电存贮事件
	TFileWrite FW;
	uint32 dwFileLen = sizeof(meter_upEvent_ctrl);
	char iszName[120] = { 0 };

	if (gpMpUpEventCtrl == NULL)
		return;
	GetFileFullName(FILE_METER_UP_STATUS, iszName);
	os_SEM_P(_PV_mpUpEvent);
	if ((gpMpUpEventCtrl->dwImagicB == IMAGIC_START)
		&& (gpMpUpEventCtrl->dwImagicE == IMAGIC_END)
		&& (gpMpUpEventCtrl->byOldWPtr == gpMpUpEventCtrl->byWPtr)
		&& (gpMpUpEventCtrl->byOldRPtr == gpMpUpEventCtrl->byRPtr))
	{//读写地址都没有变化
		os_SEM_V(_PV_mpUpEvent);
		return;
	}
	gpMpUpEventCtrl->dwImagicB = IMAGIC_START;
	gpMpUpEventCtrl->dwImagicE = IMAGIC_END;
	gpMpUpEventCtrl->byOldWPtr = gpMpUpEventCtrl->byWPtr;
	gpMpUpEventCtrl->byOldRPtr = gpMpUpEventCtrl->byRPtr;
	FW.iszName = iszName;
	FW.idwOffset = 0;
	FW.idwBufLen = dwFileLen;
	FW.ipvBuf = gpMpUpEventCtrl;
	FileWrite(&FW);
	os_SEM_V(_PV_mpUpEvent);
}

void ClearMpUpEventStatus(void)
{
	if (gpMpUpEventCtrl == NULL)
		return;
	os_SEM_P(_PV_mpUpEvent);
	memset(gpMpUpEventCtrl, 0, sizeof(meter_upEvent_ctrl));
	/*gpMpUpEventCtrl->dwImagicB = IMAGIC_START;
	gpMpUpEventCtrl->dwImagicE = IMAGIC_END;*/
	os_SEM_V(_PV_mpUpEvent);
}