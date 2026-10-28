///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019Alm.c
//	文件功能 : 南网2013规范告警处理
//	作    者 : jiangjianyue
//	创建时间 : 2015年3月13日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 负数未特殊处理
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "CSG2019.h"
#include "SdataCenter.h"
static HPARA _PV_sysALM = NULL;
#define MAX_CH_NUM	2
typedef struct
{
	uint16	wNum;
	TCsgAlm	Alm[MAX_ALM_NUM];
}TDispAlarm;

typedef struct
{
	uint16	wWptr;
	uint16	wRptr[MAX_CH_NUM];
	TCsgAlm	Alm[MAX_ALM_NUM];
}TUpAlarm;

typedef struct _TCsgAlmCtrl{
	uint32		dwImagicB;
	TDispAlarm	DispAlarm;
	TUpAlarm	UpAlarm;
	uint32		dwImagicE;
}TCsgAlmCtrl;

TCsgAlmCtrl	*gpCsgAlmCtrl;

extern void InitEvent(void);
extern void ClearCSGEvent(void);
extern void EventSave(void);
extern void InitMpUpEventStatus(void);
#define MAX_LP_MESSAGELEN					20				//掉电后上报条数
#define MAX_SAMETYPEALMCNT					10


uint32 GetAlmSize(TCsgAlm *pAlm)
{
	uint32 dwSize = sizeof(TCsgAlmHead);

    CHECKPTR(pAlm,0);

	switch(pAlm->Head.byType)
	{
	default: break;
	case 1:  dwSize += sizeof(TCsgArd1); break;
	case 2:  dwSize += sizeof(TCsgArd2); break;
	case 3:  dwSize += sizeof(TCsgArd3); break;
	case 4:  dwSize += sizeof(TCsgArd4); break;
	case 5:  dwSize += sizeof(TCsgArd5); break;
	case 6:  dwSize += sizeof(TCsgArd6); break;
	case 7:  dwSize += sizeof(TCsgArd7); break;
	case 8:  dwSize += sizeof(TCsgArd8); break;
	case 9:  dwSize += sizeof(TCsgArd9); break;
	case 10: dwSize += sizeof(TCsgArd10); break;
	case 11: dwSize += sizeof(TCsgArd11); break;
	case 12: dwSize += sizeof(TCsgArd12); break;
	case 13: dwSize += sizeof(TCsgArd13); break;
	case 14: dwSize += sizeof(TCsgArd14); break;
	case 15: dwSize += sizeof(TCsgArd15); break;
	case 16: dwSize += sizeof(TCsgArd16); break;
	case 17: dwSize += sizeof(TCsgArd17); break;
	case 18: dwSize += sizeof(TCsgArd18); break;
	case 19: dwSize += sizeof(TCsgArd19); break;
	case 20: dwSize += sizeof(TCsgArd20); break;
	case 21: dwSize += sizeof(TCsgArd21); break;
	case 22: dwSize += sizeof(TCsgArd22); break;
	case 23: dwSize += sizeof(TCsgArd23); break;
	case 27: dwSize += sizeof(TCsgArd27); break;
	case 28: dwSize += sizeof(TCsgArd28); break;
	case 29: dwSize += sizeof(TCsgArd29); break;
	case 30: dwSize += sizeof(TCsgArd30); break;
	case 33: dwSize += sizeof(TCsgArd33); break;
	case 34: dwSize += sizeof(TCsgArd34); break;
	case 36: dwSize += sizeof(TCsgArd36); break;
	case 37: dwSize += sizeof(TCsgArd37); break;
	case 38: dwSize += sizeof(TCsgArd38); break;
	case 39: dwSize += sizeof(TCsgArd39); break;
	case 40: dwSize += sizeof(TCsgArd40); break;
	case 42: 
		if(pAlm->Ard.Ard42.wFrameLen > 1800)
			pAlm->Ard.Ard42.wFrameLen = 1800;
		dwSize += pAlm->Ard.Ard42.wFrameLen+2; 
		break;
	case 43: dwSize += sizeof(TCsgArd43); break;
	#ifdef FUNC_NEW_BD
	case 73: dwSize += sizeof(TCsgArd73); break;
	#endif
	case 97: dwSize += sizeof(TCsgArd97); break;
	case 99: dwSize += sizeof(TCsgArd99); break;
	case 0x9A:dwSize+= sizeof(TCsgArd9A); break;
	}
	return dwSize;
}


static uint16 csgGetAlmCurRptr(void)
{
	TProtocol *pProtocol=(TProtocol *)GethProtocol();
	TPort *pPort = pGetPort((uint8)pProtocol->dwPortID);

	if(pPort != NULL)
	{
		if(pPort->wPortNo == 11)
		{
			return gpCsgAlmCtrl->UpAlarm.wRptr[0]; //物理以太网接口
		}
	}
	return gpCsgAlmCtrl->UpAlarm.wRptr[1];
}

static void csgSetAlmRptr(uint16 wValue)
{
	TProtocol *pProtocol=(TProtocol *)GethProtocol();
	TPort *pPort = pGetPort((uint8)pProtocol->dwPortID);

	if(pPort!=NULL)
	{
		if(pPort->wPortNo == 11)
		{
			gpCsgAlmCtrl->UpAlarm.wRptr[0] = wValue; //物理以太网接口
			return;
		}
	}
	gpCsgAlmCtrl->UpAlarm.wRptr[1] = wValue;
	return;
}

void UpDateAlm(TCsgAlm *pAlm)
{
	uint16 wI;
	uint8 UpMask[32];
	TDispAlarm *pDispAlarm;
	TUpAlarm *pUpAlarm;

	if (gpCsgAlmCtrl)
	{
		os_SEM_P(_PV_sysALM);
		pDispAlarm = &gpCsgAlmCtrl->DispAlarm;
		if (pDispAlarm->wNum < MAX_ALM_NUM)
			memcpy(&pDispAlarm->Alm[pDispAlarm->wNum ++],pAlm,sizeof(TCsgAlm));
		else if (pDispAlarm->wNum == MAX_ALM_NUM)
		{
			for (wI=0;wI<(uint16)(MAX_ALM_NUM-1);wI++)
			{
				memcpy(&pDispAlarm->Alm[wI],&pDispAlarm->Alm[wI+1],sizeof(TCsgAlm));
			}
			memcpy(&pDispAlarm->Alm[pDispAlarm->wNum-1],pAlm,sizeof(TCsgAlm));
		}
		else
			memset(pDispAlarm,0,sizeof(TDispAlarm));

		if (sys_CSGGetAlmMask(BIT0,UpMask,sizeof(UpMask)))
		{
			if((UpMask[(pAlm->Head.byAlmNo-1)/8] & (uint8)(1<<((pAlm->Head.byAlmNo-1)&0x07))))
			{
//				Trace("-----update up cache no %02X-----",pAlm->byAlmNo);
				pUpAlarm = &gpCsgAlmCtrl->UpAlarm;
				memcpy(&pUpAlarm->Alm[pUpAlarm->wWptr%MAX_ALM_NUM],pAlm,sizeof(TCsgAlm));
				pUpAlarm->wWptr ++;
			}
		}
		os_SEM_V(_PV_sysALM);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : csgWriteAlm
//	函数功能 : 更新告警信息
//	处理过程 :
//	备    注 :
//	作    者 : jiangjianyue
//	时    间 : 2015年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				TCsgAlm *pAlm
///////////////////////////////////////////////////////////////
void csgWriteAlm(uint16 wMPNo,TCsgAlm *pAlm)
{//更新告警数据
	uint8 AlmMask[33]={0};
	uint8 AlmUpMask[33]={0};

	if(NULL == gpCsgAlmCtrl)
		return;
	Trace("-----alm write no %02X-----",pAlm->Head.byAlmNo);
	sys_CSGGetAlmMask(BIT1,AlmMask,sizeof(AlmMask));
	sys_CSGGetAlmMask(BIT0,AlmUpMask,sizeof(AlmUpMask));
	//os_SEM_P(_PV_sysALM);
	if(AlmMask[(pAlm->Head.byAlmNo-1)/8] & (1<<((pAlm->Head.byAlmNo-1)&0x07)))
	{//告警没有屏蔽
		DBC_INSERTRECORD_T dbIns;
		uint8 addr[6] = {0};
		uint32 len = (uint32)GetAlmSize(pAlm);
		csg_mp_info(wMPNo,addr,NULL,NULL);
		if((pAlm->Head.byType == 20)||(pAlm->Head.byType == 43))
		{
			SET_DBC_InsertRecord_T(&dbIns,wMPNo,0x13,(uint32)(0xE2000000+pAlm->Head.byAlmNo),(uint32)(pAlm->Head.nTimeMs/1000),addr,len,(uint8*)pAlm);
		}
		else
		{
			SET_DBC_InsertRecord_T(&dbIns,wMPNo,0x13,(uint32)(0xE2000000+pAlm->Head.byAlmNo),pAlm->Head.dwTime,addr,len,(uint8*)pAlm);
		}
		dataCenter_InsertRecord(&dbIns,NULL,0);
		if(AlmUpMask[(pAlm->Head.byAlmNo-1)/8] & (1<<((pAlm->Head.byAlmNo-1)&0x07)))
		{
			UpDateAlm(pAlm);
		}
	}
	//os_SEM_V(_PV_sysALM);
}


///////////////////////////////////////////////////////////////
//	函 数 名 : csgGetAlmNum
//	函数功能 : 告警数量
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2025年03月05日
//	返 回 值 : uint32
//	参数说明 : void
///////////////////////////////////////////////////////////////
uint32 csgGetAlmNum(uint16 wType,TTime *pSTime,TTime *pETime)
{
	uint32 dwRc=0;
	uint32 dwSTime=0,dwETime=0;
	uint16 wTmp,wTmpRptr = 0;
	uint16 wI,wIndex;

	//开始时间、结束时间
	if(NULL != pSTime)
		dwSTime	= Time2Sec(pSTime);
	if(NULL != pETime)
		dwETime	= Time2Sec(pETime);
	if(NULL != gpCsgAlmCtrl)
	{
		os_SEM_P(_PV_sysALM);
		if(HIBYTE(wType) == 0x10)
		{//所有未主动上送成功的告警数据
			wTmpRptr = csgGetAlmCurRptr();
			wTmp	= (uint16)(gpCsgAlmCtrl->UpAlarm.wWptr - wTmpRptr);
			if(wTmp >= MAX_ALM_NUM)
			{
				wTmp	= MAX_ALM_NUM;
				csgSetAlmRptr((uint16)(gpCsgAlmCtrl->UpAlarm.wWptr-MAX_ALM_NUM));
			}
			dwRc = wTmp;
			if(dwRc >= MAX_LP_MESSAGELEN)//如果掉电重启后最多上报的数据20条
				dwRc = MAX_LP_MESSAGELEN;
		}
		else
		{//指定类型
			wTmpRptr = csgGetAlmCurRptr();
			wTmp	= (uint16)(gpCsgAlmCtrl->UpAlarm.wWptr - wTmpRptr);
			if(wTmp >= MAX_ALM_NUM)
			{
				wTmp	= MAX_ALM_NUM;
				csgSetAlmRptr((uint16)(gpCsgAlmCtrl->UpAlarm.wWptr-MAX_ALM_NUM));
			}
			wTmpRptr = csgGetAlmCurRptr();
			for(wI=0;wI<wTmp;wI++)
			{
				wIndex = (wTmpRptr+wI)%MAX_ALM_NUM;
				if((gpCsgAlmCtrl->UpAlarm.Alm[wIndex].Head.byAlmNo == LOBYTE(wType))
					||(HIBYTE(wType) == 0xFF))
				{
					if(((gpCsgAlmCtrl->UpAlarm.Alm[wIndex].Head.dwTime >= dwSTime) || (dwSTime == 0))
						&&((gpCsgAlmCtrl->UpAlarm.Alm[wIndex].Head.dwTime < dwETime) || (dwETime == 0)))
					{
						dwRc++;
					}
				}
			}
		}
		os_SEM_V(_PV_sysALM);
	}
	return dwRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : csgReadAlm
//	函数功能 : 读指定类型告警数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjianyue
//	时    间 : 2015年3月16日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPNo,
//				TTime *pTime,
//				uint32 dwNo,告警号
//				TCsgAlm *pAlm
///////////////////////////////////////////////////////////////
uint16 csgReadAlm(uint16 wMPNo,uint32 dwDI,TTime *pSTime,TTime *pETime,uint8 byOrder,uint8 *pBuf,uint16 wMaxLen,uint8 *next)
{
	uint8 *pData = NULL;
	uint16 wNum;
	uint16 wI;
	uint16 wLen;
	DBC_RECORD_RESP_T *pItem;
	uint8 *pNext;

	wNum = 0;
	if(next)
		*next = 0;
	pData = MemAlloc(2048);
	if (pData)
	{
		if(db_GetAlarmDataByTime(wMPNo,pSTime,pETime,dwDI,byOrder,pData,2048))
		{
			DBC_READRECORDBEGIN_RESP_T *presp = (DBC_READRECORDBEGIN_RESP_T*)pData;
			wLen = 0;
			pItem = &presp->dataitem;
//			Trace("total %d",presp->recordcount);
			for (wI=0;wI<presp->arrynum;wI++)
			{
				if ((uint16)(wLen+pItem->datalen) <= wMaxLen)
				{
					memcpy(&pBuf[wLen],pItem->databuf,pItem->datalen);
					wLen += pItem->datalen;
					wNum += 1;
					pNext = (uint8 *)(pItem->databuf+pItem->datalen);
					pItem = (DBC_RECORD_RESP_T *)pNext;
				}
				else
				{
					Trace("csgReadAlm Size Out[%u][%u-%u]",wMaxLen,wLen,presp->dataitem.datalen);
					break;
				}
			}
			if((presp->currentnum != presp->recordcount)
				||(wNum != presp->currentnum))
			{
				if(next)
					*next = 1;
			}
		}
		MemFree(pData);
	}
	return wNum;
}


BOOL csgReadUpAlm(uint16 wMPNo,uint16 wType,TCsgAlm *pAlm)
{
	uint16 wI,wTmp=0;

	os_SEM_P(_PV_sysALM);
	if(HIBYTE(wType) == 0x10)
	{//所有未主动上送成功的告警数据
		wTmp	= csgGetAlmCurRptr();
		for(wI=wTmp;wI!=gpCsgAlmCtrl->UpAlarm.wWptr;wI++)
		{
			memcpy(pAlm,&gpCsgAlmCtrl->UpAlarm.Alm[wI%MAX_ALM_NUM],sizeof(TCsgAlm));
			csgSetAlmRptr((uint16)(wI+1));
			break;
		}
	}
	os_SEM_V(_PV_sysALM);
	return (wI<gpCsgAlmCtrl->UpAlarm.wWptr);
}

/**************************************************************
 *	函 数 名 : ReadAlmInfo
 *	函数功能 : 液晶显示事件信息
 *	处理过程 :
 *	备    注 :
 *	作    者 : 张东
 *	时    间 : 2016年1月28日
 *	返 回 值 : void
 *	参数说明 : uint8 byType,
//				uint8 byNo,
//				uint8 *pbyERC,
//				TTime *pTime
**************************************************************/
TCsgAlm *pGetDispLastAlmInfo(uint16 wNo)
{
	TDispAlarm *pDispAlarm = NULL;

	if(gpCsgAlmCtrl == NULL)
		return NULL;
	pDispAlarm = &gpCsgAlmCtrl->DispAlarm;
	if (pDispAlarm->wNum)
	{
		if (wNo == 0)
			return &pDispAlarm->Alm[pDispAlarm->wNum-1];
		else if (wNo <= pDispAlarm->wNum)
			return &pDispAlarm->Alm[pDispAlarm->wNum-wNo];
		else if (wNo == 0xFFFF)
			return &pDispAlarm->Alm[pDispAlarm->wNum-1];
		else
			 return NULL;
	}
	else
		return NULL;
}

void AlmUpComplete(void)
{//上报完成：成功或者失败都是一样
	os_SEM_P(_PV_sysALM);

	os_SEM_V(_PV_sysALM);
}
void AlmACDSet(uint8 byNeedAcd)
{

}
uint8 AlmACDGet(void)
{
	return 0;
}

BOOL AlmNeedsUp(void)
{
	uint16 wLen;
	uint16 wTmpRptr = csgGetAlmCurRptr();

    wLen	= (uint16)(gpCsgAlmCtrl->UpAlarm.wWptr - wTmpRptr);
	if(wLen > MAX_ALM_NUM)
	{
		wLen	= MAX_ALM_NUM;
		csgSetAlmRptr((uint16)(gpCsgAlmCtrl->UpAlarm.wWptr-MAX_ALM_NUM));
	}
	return (wLen > 0);
}

//事件组合无功转换
static uint32 _kvarToBuf(uint32 data)
{
	int32 lTmp = (int32)data;
	uint32 dwTmp;
	
	dwTmp = data;	
	if (lTmp < 0)
	{
		dwTmp = (uint32)(0 - lTmp);
		dwTmp	= DWBin2Bcd(dwTmp);
		dwTmp |= BIT31;
	}
	else
		dwTmp = DWBin2Bcd(dwTmp);
	
	return dwTmp;
}

//: 0~2A~C电压、3~5A~C电流、6~9总及A~C有、10~13无功率、14~17总及A~C功率因素、
//  18零序电流、19~21A~C电压相位角、22~24A~C电流相位角、25~28视在功率、29~32 15分钟平均功率
//0正有、5反有、10正无、15反无、20, 25, 30, 35 一~四象限
//40 A相正有、41 B相正有、42 C相正有 43 A相反有、44 B相反有、45 C相反有
//46 A相正无、47 B相正无、48 C相正无 49 A相反无、50 B相反无、51 C相反无
//52 铜损、53 铁损 55_59 组合有功，60~64-正向视在电能 65~69-反向向视在电能
void ARD2ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint32 dwTmp;

	almPoit.pAlmARD2 = (TCSG_ARD2*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD2->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD2->almHead.byAlmStatus = Bin2Bcd(pAlm->Head.byStatus);
	for (byI = 0; byI < 2; byI++)
	{
		dwTmp	= pAlm->Ard.Ard2.DD[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD2->ard2.DD[byI] = dwTmp;
	}
	for (byI = 2; byI < 4; byI++)
	{//组合有符号
		almPoit.pAlmARD2->ard2.DD[byI] = _kvarToBuf(pAlm->Ard.Ard2.DD[byI]);
	}
	for (byI = 0; byI < 3; byI++)
	{
		//电压
		dwTmp	= (uint32)pAlm->Ard.Ard2.YC[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD2->ard2.YC_V[byI] = (uint16)dwTmp;
		//电流
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard2.YC[byI+3],3,1,TRUE);
		almPoit.pAlmARD2->ard2.YC_C[byI] = Dword2T3Byte(dwTmp);
	}
	for (byI = 3; byI < 9; byI++)
	{
		almPoit.pAlmARD2->ard2.YC_V[byI] = 0xFFFF;
	}
	for (byI = 4; byI < 6; byI++)
	{
		almPoit.pAlmARD2->ard2.YC_C[byI] = Dword2T3Byte(0xFFFFFFFF);
	}
	for (byI = 0; byI < 4; byI++)
	{
		//有功功率
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard2.YC[byI+6],3,1,TRUE);
		almPoit.pAlmARD2->ard2.YC_ACPW[byI] = Dword2T3Byte(dwTmp);
		//无功功率
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard2.YC[byI+10],3,1,TRUE);
		almPoit.pAlmARD2->ard2.YC_NGPW[byI] = Dword2T3Byte(dwTmp);
		//功率因数
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard2.YC[byI+14],2,1,TRUE);
		almPoit.pAlmARD2->ard2.YC_PF[byI] =	(uint16)dwTmp;
	}
}

void ARD14ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint16 wTmp;

	almPoit.pAlmARD14 = (TCSG_ARD14*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD14->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD14->almHead.byAlmStatus = Bin2Bcd(pAlm->Head.byStatus);

	for (byI=0;byI<3;byI++)
	{
		almPoit.pAlmARD14->ard14.VXB[byI] = (uint16)DWBin2Bcd(pAlm->Ard.Ard14.VXB[byI]);
		almPoit.pAlmARD14->ard14.IXB[byI] = (uint16)DWBin2Bcd(pAlm->Ard.Ard14.IXB[byI]);

		if (pAlm->Ard.Ard14.Vbias[byI] < 0)
			wTmp = (uint16)(0-pAlm->Ard.Ard14.Vbias[byI]);
		else
			wTmp = (uint16)pAlm->Ard.Ard14.Vbias[byI];		
		if (pAlm->Ard.Ard14.Vbias[byI] < 0)
			wTmp |= BIT15;
		almPoit.pAlmARD14->ard14.Vbias[byI] = SwapWord(wTmp);

		almPoit.pAlmARD14->ard14.wVdistortion[byI] = WBin2Bcd(pAlm->Ard.Ard14.wVdistortion[byI]);
	}

	almPoit.pAlmARD14->ard14.Freqbias = WBin2Bcd(pAlm->Ard.Ard14.Freqbias);
	almPoit.pAlmARD14->ard14.wUnbal_Vmax = WBin2Bcd(pAlm->Ard.Ard14.wUnbal_Vmax);

	for (byI=0;byI<2;byI++)
	{
		almPoit.pAlmARD14->ard14.Flicker[byI] = WBin2Bcd(pAlm->Ard.Ard14.Flicker[byI]);
	}
}

void ARD4ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint32 dwTmp;

	almPoit.pAlmARD4 = (TCSG_ARD4*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD4->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD4->almHead.byAlmStatus = pAlm->Head.byStatus;
	for (byI = 0; byI < 2; byI++)
	{
		dwTmp	= pAlm->Ard.Ard4.DD[byI];
		if(dwTmp != 0xFFFFFFFF)
			dwTmp	= DWBin2Bcd(dwTmp);
		almPoit.pAlmARD4->ard4.DD[byI] = dwTmp;
	}
	for(byI=2;byI<4;byI++)
		almPoit.pAlmARD4->ard4.DD[byI] = _kvarToBuf(pAlm->Ard.Ard4.DD[byI]);
	//剩余金额
	dwTmp	= pAlm->Ard.Ard4.dwLeftDD;
	if(dwTmp != 0xFFFFFFFF)
	{
		dwTmp	/= 1000;
		dwTmp	= DWBin2Bcd(dwTmp);
	}
	almPoit.pAlmARD4->ard4.dwLeftDD	= dwTmp;
}

void ARD3ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint32 dwTmp;
uint8 byI;

	almPoit.pAlmARD3 = (TCSG_ARD3*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD3->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD3->almHead.byAlmStatus = Bin2Bcd(pAlm->Head.byStatus);
	for (byI = 0; byI < 2; byI++)
	{
		dwTmp	= pAlm->Ard.Ard3.DDbef[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD3->ard3.DD[byI] = dwTmp;
		dwTmp	= pAlm->Ard.Ard3.DDaft[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD3->ard3._DD[byI] = dwTmp;
	}
	for (byI = 2; byI < 4; byI++)
	{//组合有符号
		almPoit.pAlmARD3->ard3.DD[byI] = _kvarToBuf(pAlm->Ard.Ard3.DDbef[byI]);
		almPoit.pAlmARD3->ard3._DD[byI] = _kvarToBuf(pAlm->Ard.Ard3.DDaft[byI]);
	}
	for (byI = 0; byI < 3; byI++)
	{
		//告警前电压
		dwTmp	= pAlm->Ard.Ard3.YCbef[byI];
		if((uint32)dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= WBin2Bcd((uint16)dwTmp);
		}
		almPoit.pAlmARD3->ard3.YC_V[byI] = (uint16)dwTmp;
		//告警前电流
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard3.YCbef[byI+3],3,1,TRUE);
		almPoit.pAlmARD3->ard3.YC_C[byI] = Dword2T3Byte(dwTmp);
		//告警后电压
		dwTmp	= pAlm->Ard.Ard3.YCaft[byI];
		if((uint32)dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= WBin2Bcd((uint16)dwTmp);
		}
		almPoit.pAlmARD3->ard3._YC_V[byI] = (uint16)dwTmp;
		//告警后电流
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard3.YCaft[byI+3],3,1,TRUE);
		almPoit.pAlmARD3->ard3._YC_C[byI] = Dword2T3Byte(dwTmp);
	}
	for (byI = 0; byI < 4; byI++)
	{
		//告警前有功功率
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard3.YCbef[byI+6],3,1,TRUE);
		almPoit.pAlmARD3->ard3.YC_ACPW[byI] = Dword2T3Byte(dwTmp);
		//告警前无功功率
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard3.YCbef[byI+10],3,1,TRUE);
		almPoit.pAlmARD3->ard3.YC_NGPW[byI] = Dword2T3Byte(dwTmp);
		//告警后有功功率
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard3.YCaft[byI+6],3,1,TRUE);
		almPoit.pAlmARD3->ard3._YC_ACPW[byI] = Dword2T3Byte(dwTmp);
		//告警后无功功率
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard3.YCaft[byI+10],3,1,TRUE);
		almPoit.pAlmARD3->ard3._YC_NGPW[byI] = Dword2T3Byte(dwTmp);
	}
}

void ARD1ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;

	almPoit.pAlmARD1 = (TCSG_ARD1*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD1->aTime,&tUp,TD21);
	almPoit.pAlmARD1->byAlmStatus = pAlm->Head.byStatus;
}

void ARD6ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint32 dwTmp;

	almPoit.pAlmARD6 = (TCSG_ARD6*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD6->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD6->almHead.byAlmStatus = pAlm->Head.byStatus;
	for (byI = 0; byI < 2; byI++)
	{
		dwTmp	= pAlm->Ard.Ard6.DD[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD6->ard6.DD[byI] = dwTmp;
	}
	for (byI = 2; byI < 4; byI++)
		almPoit.pAlmARD6->ard6.DD[byI] = _kvarToBuf(pAlm->Ard.Ard6.DD[byI]);
	DataofDB2CSGBCD(sizeof(T3Bytes),&almPoit.pAlmARD6->ard6.wConstP,&pAlm->Ard.Ard6.AConstbef);

	DataofDB2CSGBCD(sizeof(T3Bytes),&almPoit.pAlmARD6->ard6.wConstR,&pAlm->Ard.Ard6.RConstbef);
	DataofDB2CSGBCD(sizeof(T3Bytes),&almPoit.pAlmARD6->ard6._wConstP,&pAlm->Ard.Ard6.AConstaft);
	DataofDB2CSGBCD(sizeof(T3Bytes),&almPoit.pAlmARD6->ard6._wConstR,&pAlm->Ard.Ard6.RConstaft);
}

void ARD5ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint32 dwTmp;

	almPoit.pAlmARD5 = (TCSG_ARD5*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD5->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD5->almHead.byAlmStatus = pAlm->Head.byStatus;
	for (byI = 0; byI < 2; byI++)
	{
		dwTmp	= pAlm->Ard.Ard5.DD[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD5->ard5.DD[byI] = dwTmp;
	}
	for (byI = 2; byI < 4; byI++)
	{
		almPoit.pAlmARD5->ard5.DD[byI] = _kvarToBuf(pAlm->Ard.Ard5.DD[byI]);
	}
	almPoit.pAlmARD5->ard5.wPT = WBin2Bcd(pAlm->Ard.Ard5.PTbef);
	almPoit.pAlmARD5->ard5.wCT = WBin2Bcd(pAlm->Ard.Ard5.CTbef);

	almPoit.pAlmARD5->ard5._wPT = WBin2Bcd(pAlm->Ard.Ard5.PTaft);
	almPoit.pAlmARD5->ard5._wCT = WBin2Bcd(pAlm->Ard.Ard5.CTaft);
}

void ARD7ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint32 dwTmp;

	almPoit.pAlmARD7 = (TCSG_ARD7*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD7->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD7->almHead.byAlmStatus = pAlm->Head.byStatus;
	for (byI = 0; byI < 4; byI++)
	{
		if(byI<2)
		{
			dwTmp	= pAlm->Ard.Ard7.DD[byI];
			if(dwTmp != 0xFFFFFFFF)
				dwTmp	= DWBin2Bcd(dwTmp);
			almPoit.pAlmARD7->ard7.DD[byI] = dwTmp;
		}
		else
			almPoit.pAlmARD7->ard7.DD[byI] = _kvarToBuf(pAlm->Ard.Ard7.DD[byI]);
		if(pAlm->Ard.Ard7.XL[byI].dwTime)
		{
			DataofDB2CSGBCD(sizeof(T3Bytes),&almPoit.pAlmARD7->ard7.XL[byI].XL,&pAlm->Ard.Ard7.XL[byI].dwValue);
			Sec2Time(pAlm->Ard.Ard7.XL[byI].dwTime,&tUp);
			CSG_DTToTimeYDMHm(&almPoit.pAlmARD7->ard7.XL[byI].tYMDHm,&tUp,TD21);
		}
	}
}

void ARD9ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;

	almPoit.pAlmARD9 = (TCSG_ARD9*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD9->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD9->almHead.byAlmStatus = pAlm->Head.byStatus;
	for (byI = 0; byI <= 0x0E; byI++)
	{
		if((pAlm->Ard.Ard9.valid&(1<<byI)) == 0)
			continue;
		if(pAlm->Ard.Ard9.dwOldYX & (0x1 << byI))
			almPoit.pAlmARD9->byBefstatus[byI] = 0x1;
		else
			almPoit.pAlmARD9->byBefstatus[byI] = 0x0;
		if(pAlm->Ard.Ard9.dwNewStatus & (0x1 << byI))
			almPoit.pAlmARD9->byAftstatus[byI] = 0x1;
		else
			almPoit.pAlmARD9->byAftstatus[byI] = 0x0;
	}
}

void ARD10ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;

	almPoit.pAlmARD10 = (TCSG_ARD10*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD10->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD10->almHead.byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD10->MonFlow = Dword2T3Byte(DWBin2Bcd(pAlm->Ard.Ard10.dwMonFlow/1000));
}

void ARD11ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint32 dwTmp;

	almPoit.pAlmARD11 = (TCSG_ARD11*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD11->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD11->almHead.byAlmStatus = pAlm->Head.byStatus;
	dwTmp	= DWBin2Bcd(pAlm->Ard.Ard11.dwNum);
	almPoit.pAlmARD11->byOCnt[0]	= LLBYTE(dwTmp);
	almPoit.pAlmARD11->byOCnt[1]	= LHBYTE(dwTmp);
	almPoit.pAlmARD11->byOCnt[2]	= HLBYTE(dwTmp);
	for (byI = 0; byI < 6; byI++)
	{
		dwTmp	= pAlm->Ard.Ard11.DDbef[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD11->BefDD[byI] = dwTmp;
		dwTmp	= pAlm->Ard.Ard11.DDaft[byI];
		if(dwTmp != 0xFFFFFFFF)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
		}
		almPoit.pAlmARD11->AftDD[byI] = dwTmp;
	}
}

void ARD12ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;

	almPoit.pAlmARD12 = (TCSG_ARD12*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD12->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD12->almHead.byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD12->ard12.wStatus = pAlm->Ard.Ard12.wStatus;
}

void ARD21ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint16 wI,wMPNo,wJ;

	almPoit.pAlmARD21 = (TCSG_ARD21*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	memset(pBuf,0,sizeof(TCSG_ARD21));
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD21->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD21->almHead.byAlmStatus = pAlm->Head.byStatus;
	for(wI=0;wI<100;wI++)
	{
		for(wJ=0;wJ<8;wJ++)
		{
			if(pAlm->Ard.Ard21.MPFlag[wI] & (1<<wJ))
			{
				wMPNo	= pAlm->Ard.Ard21.wStartNo+8*wI+wJ;
				almPoit.pAlmARD21->MPFlag[wMPNo/8]	|= 1<<(wMPNo&0x07);
			}
		}
	}
}

void ARD13ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;

	almPoit.pAlmARD13 = (TCSG_ARD13*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD13->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD13->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Ard.Ard13.dwMetTime,&tUp);
	CSG_DTToTimeYDMW(&almPoit.pAlmARD13->meterDateTime,&tUp,TD21);
	CSG_DTToTimeHmS(&almPoit.pAlmARD13->meterCurTime,&tUp,TD21);
	Sec2Time(pAlm->Ard.Ard13.dwSysTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD13->TerDateTime,&tUp,TD21);
}

void ARD15ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint32 dwTmp;

	almPoit.pAlmARD15 = (TCSG_ARD15*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD15->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD15->almHead.byAlmStatus = pAlm->Head.byStatus;
	dwTmp	= pAlm->Ard.Ard15.Num[0];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD15->byAEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard15.staTime[0];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD15->byACTime,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard15.Num[1];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD15->byBEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard15.staTime[1];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD15->byBCTime,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard15.Num[2];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD15->byCEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard15.staTime[2];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD15->byCCTime,&dwTmp,3);
}

void ARD16ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint32 dwTmp;

	almPoit.pAlmARD16 = (TCSG_ARD16*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD16->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD16->almHead.byAlmStatus = pAlm->Head.byStatus;
	dwTmp	= pAlm->Ard.Ard16.Num[0];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD16->byAEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard16.staTime[0];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD16->byACTime,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard16.Num[1];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD16->byBEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard16.staTime[1];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD16->byBCTime,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard16.Num[2];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD16->byCEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard16.staTime[2];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD16->byCCTime,&dwTmp,3);
}

void ARD17ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint32 dwTmp;

	almPoit.pAlmARD17 = (TCSG_ARD17*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD17->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD17->almHead.byAlmStatus = pAlm->Head.byStatus;
	dwTmp	= pAlm->Ard.Ard17.Num[0];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD17->byAEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard17.staTime[0];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD17->byACTime,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard17.Num[1];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD17->byBEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard17.staTime[1];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD17->byBCTime,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard17.Num[2];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD17->byCEffecCnt,&dwTmp,3);
	dwTmp	= pAlm->Ard.Ard17.staTime[2];
	if(dwTmp != 0xFFFFFFFF)
		dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(&almPoit.pAlmARD17->byCCTime,&dwTmp,3);
}

void ARD18ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint32 dwTmp;

	almPoit.pAlmARD18 = (TCSG_ARD18*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD18->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD18->almHead.byAlmStatus = pAlm->Head.byStatus;
	dwTmp	= pAlm->Ard.Ard18.dwNum;
	dwTmp	= DWBin2Bcd(dwTmp);
	memcpy(almPoit.pAlmARD18->byPraCnt,&dwTmp,3);
}

void ARD20ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;

	almPoit.pAlmARD20 = (TCSG_ARD20*)pBuf;
	MSec2Time(pAlm->Head.nTimeMs,&tUp);
	CSG_DTToTimeYMDHMSMs(&almPoit.pAlmARD20->aTime,&tUp,TD21);
	almPoit.pAlmARD20->byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD20->byType = pAlm->Ard.Ard20.byType;
	almPoit.pAlmARD20->wDurationpe = WBin2Bcd((uint16)(pAlm->Ard.Ard20.wDurationpe/10));
	almPoit.pAlmARD20->wVol = WBin2Bcd(pAlm->Ard.Ard20.wVol);
}

void ARD22ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;

	almPoit.pAlmARD22 = (TCSG_ARD22*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD22->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD22->almHead.byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD22->byMeterCnt = (uint8)pAlm->Ard.Ard22.byNum;
	memcpy(&almPoit.pAlmARD22->byConStart,
	pAlm->Ard.Ard22.SMeter,sizeof(TSMeter)*almPoit.pAlmARD22->byMeterCnt);
}

void ARD27ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;

	almPoit.pAlmARD27 = (TCSG_ARD27*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD27->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD27->almHead.byAlmStatus = pAlm->Head.byStatus;
	memcpy(almPoit.pAlmARD27->szIMEI,pAlm->Ard.Ard27.szIMEI,min(sizeof(pAlm->Ard.Ard27.szIMEI),sizeof(almPoit.pAlmARD27->szIMEI)));
	memcpy(almPoit.pAlmARD27->szICCID,pAlm->Ard.Ard27.szICCID,min(sizeof(pAlm->Ard.Ard27.szICCID),sizeof(almPoit.pAlmARD27->szICCID)));
}

void ARD28ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime tUp;

	almPoit.pAlmARD28 = (TCSG_ARD28*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD28->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD28->almHead.byAlmStatus = pAlm->Head.byStatus;
	memcpy(almPoit.pAlmARD28->szMD5,pAlm->Ard.Ard28.szMD5,sizeof(almPoit.pAlmARD28->szMD5));
}

void ARD29ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime tUp;

	almPoit.pAlmARD29 = (TCSG_ARD29*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD29->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD29->almHead.byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD29->ErrNo = pAlm->Ard.Ard29.ErrNo;
}

void ARD30ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime tUp;

	almPoit.pAlmARD30 = (TCSG_ARD30*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD30->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD30->almHead.byAlmStatus = pAlm->Head.byStatus;
	memcpy(almPoit.pAlmARD30->almBuf,pAlm->Ard.Ard30.moduleInfo[0].szFac,sizeof(almPoit.pAlmARD30->almBuf));
}

#ifdef FUNC_CURDROP
void ARD33ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime tUp;
	uint8 byI;
	uint32 dwTmp;
	
	almPoit.pAlmARD33 = (TCSG_ARD33*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD33->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD33->almHead.byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD33->flag =  pAlm->Ard.Ard33.flag;

	for (byI = 0; byI < 12; byI++)
	{
		dwTmp	= (uint32)pAlm->Ard.Ard33.data[byI];
		if (byI < 3)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
			almPoit.pAlmARD33->lastV[byI] = (uint16)dwTmp;
		}
		else if (byI < 6)
		{
			dwTmp = Long2CSGSignBcd(dwTmp,3,1,TRUE);
			almPoit.pAlmARD33->lastI[byI-3] = Dword2T3Byte(dwTmp);
		}
		else if (byI < 9)
		{
			dwTmp	= DWBin2Bcd(dwTmp);
			almPoit.pAlmARD33->V[byI-6] = (uint16)dwTmp;
		}
		else
		{
			dwTmp = Long2CSGSignBcd(dwTmp,3,1,TRUE);
			almPoit.pAlmARD33->I[byI-9] = Dword2T3Byte(dwTmp);
		}
	}
}
#else
void ARD33ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime tUp;
	
	almPoit.pAlmARD33 = (TCSG_ARD33*)pBuf;
	Sec2Time(pAlm->Head.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD33->almHead.aTime,&tUp,TD21);
	almPoit.pAlmARD33->almHead.byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD33->install =  pAlm->Ard.Ard33.byInstall;
	almPoit.pAlmARD33->value =  WBin2Bcd(pAlm->Ard.Ard33.wVal);
}
#endif

void ARD34ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime Time;

	almPoit.pAlmARD34 = (TCSG_ARD34*)pBuf;

	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD34->almHead.aTime,&Time,TD21);
	almPoit.pAlmARD34->almHead.byAlmStatus = pAlm->Head.byStatus;

	almPoit.pAlmARD34->byNum = pAlm->Ard.Ard34.byNum;

	Sec2Time(pAlm->Ard.Ard34.dwHappenTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD34->HappenTime,&Time,TD21);

	Sec2Time(pAlm->Ard.Ard34.dwOverTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD34->OverTime,&Time,TD21);
}

void ARD36ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime Time;

	almPoit.pAlmARD36 = (TCSG_ARD36*)pBuf;

	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD36->almHead.aTime,&Time,TD21);
	almPoit.pAlmARD36->almHead.byAlmStatus = pAlm->Head.byStatus;

	almPoit.pAlmARD36->wMPNum = pAlm->Ard.Ard36.wMPNum;

	memcpy(almPoit.pAlmARD36->byAddr,pAlm->Ard.Ard36.byAddr,sizeof(almPoit.pAlmARD36->byAddr));
	memcpy(almPoit.pAlmARD36->byMAC,pAlm->Ard.Ard36.byMAC,sizeof(almPoit.pAlmARD36->byMAC));
}

void ARD37ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	uint8 i;
	
	almPoit.pAlmARD37 = (TCSG_ARD37*)pBuf;
	
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD37->almHead.aTime,&Time,TD21);
	almPoit.pAlmARD37->almHead.byAlmStatus = pAlm->Head.byStatus;
	for(i=0;i<12;i++)
	{
		almPoit.pAlmARD37->info[i].mpno = pAlm->Ard.Ard37.info[i].mpno;
		almPoit.pAlmARD37->info[i].status = pAlm->Ard.Ard37.info[i].status;
		memcpy(almPoit.pAlmARD37->info[i].addr,pAlm->Ard.Ard37.info[i].addr,6);
	}
}

void ARD38ToBuf (TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	uint32 tmp;
	uint8 i;
	
	almPoit.pAlmARD38 = (TCSG_ARD38*)pBuf;
	
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD38->almHead.aTime,&Time,TD21);
	almPoit.pAlmARD38->almHead.byAlmStatus = pAlm->Head.byStatus;

	for(i=0;i<4;i++)
	{

		tmp = Long2CSGSignBcd(pAlm->Ard.Ard38.YCbef[i],3,1,TRUE);
		almPoit.pAlmARD38->beP[i] = Dword2T3Byte(tmp);

		tmp = Long2CSGSignBcd(pAlm->Ard.Ard38.YCaft[i],3,1,TRUE);
		almPoit.pAlmARD38->afP[i] = Dword2T3Byte(tmp);
	}
}

void ARD39ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	
	almPoit.pAlmARD39 = (TCSG_ARD39*)pBuf;
	
	almPoit.pAlmARD39->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD39->almHead.aTime,&Time,TD21);
	almPoit.pAlmARD39->tem = pAlm->Ard.Ard39.tem;
	memcpy(almPoit.pAlmARD39->cpuRate,pAlm->Ard.Ard39.cpuRate,3);
	almPoit.pAlmARD39->mem = pAlm->Ard.Ard39.mem;
	memcpy(almPoit.pAlmARD39->flash,pAlm->Ard.Ard39.flash,3);
	memcpy(almPoit.pAlmARD39->memUse,pAlm->Ard.Ard39.memUse,3);
	memcpy(almPoit.pAlmARD39->flashUse,pAlm->Ard.Ard39.flashUse,3);
	memcpy(almPoit.pAlmARD39->runTime,pAlm->Ard.Ard39.runTime,4);
}

void ARD40ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	
	almPoit.pAlmARD40 = (TCSG_ARD40*)pBuf;
	
	almPoit.pAlmARD40->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD40->almHead.aTime,&Time,TD21);
	
	memcpy(almPoit.pAlmARD40->name,pAlm->Ard.Ard40.name,sizeof(almPoit.pAlmARD40->name));
	memcpy(almPoit.pAlmARD40->version,pAlm->Ard.Ard40.version,sizeof(almPoit.pAlmARD40->version));
	memcpy(almPoit.pAlmARD40->fatCode,pAlm->Ard.Ard40.fatCode,sizeof(almPoit.pAlmARD40->fatCode));
	memcpy(almPoit.pAlmARD40->cpu,pAlm->Ard.Ard40.cpu,sizeof(almPoit.pAlmARD40->cpu));
	memcpy(almPoit.pAlmARD40->memory,pAlm->Ard.Ard40.memory,sizeof(almPoit.pAlmARD40->memory));
	almPoit.pAlmARD40->status = pAlm->Ard.Ard40.status;
}

void ARD42ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	uint8 *pdata;

	almPoit.pAlmARD42 = (TCSG_ARD42*)pBuf;
	almPoit.pAlmARD42->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD42->almHead.aTime,&Time,TD21);
	almPoit.pAlmARD42->framelen = min(pAlm->Ard.Ard42.wFrameLen,1800);
	pdata = (uint8*)&almPoit.pAlmARD42->framelen;
	pdata += 2;
	memcpy(pdata,pAlm->Ard.Ard42.Buf,almPoit.pAlmARD42->framelen);
}

void ARD43ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
TCSG_POINT almPoit;
TTime tUp;
uint8 byI;
uint8 byJ;
uint32 dwTmp;

	almPoit.pAlmARD43 = (TCSG_ARD43*)pBuf;
	MSec2Time(pAlm->Head.nTimeMs,&tUp);
	CSG_DTToTimeYMDHMSMs(&almPoit.pAlmARD43->aTime,&tUp,TD21);
	almPoit.pAlmARD43->byAlmStatus = pAlm->Head.byStatus;
	almPoit.pAlmARD43->byType = pAlm->Ard.Ard43.byType;
	if (pAlm->Ard.Ard43.wDurationpe >= 0xEE60)
		almPoit.pAlmARD43->wDurationpe = pAlm->Ard.Ard43.wDurationpe;
	else
		almPoit.pAlmARD43->wDurationpe = WBin2Bcd((uint16)(pAlm->Ard.Ard43.wDurationpe/10));
	almPoit.pAlmARD43->wVol = WBin2Bcd(pAlm->Ard.Ard43.wVol);

	for (byI=0;byI<3;byI++)
	{
		almPoit.pAlmARD43->OccData.U[byI] = WBin2Bcd(pAlm->Ard.Ard43.OccData.U[byI]);
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.OccData.I[byI],3,1,FALSE);
		almPoit.pAlmARD43->OccData.I[byI]  = Dword2T3Byte(dwTmp);
	}
	dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.OccData.P,3,1,FALSE);
	almPoit.pAlmARD43->OccData.P  = Dword2T3Byte(dwTmp);

	for (byI=0;byI<3;byI++)
	{
		almPoit.pAlmARD43->RecData.U[byI] = WBin2Bcd(pAlm->Ard.Ard43.RecData.U[byI]);
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.RecData.I[byI],3,1,FALSE);
		almPoit.pAlmARD43->RecData.I[byI]  = Dword2T3Byte(dwTmp);
	}
	dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.RecData.P,3,1,FALSE);
	almPoit.pAlmARD43->RecData.P  = Dword2T3Byte(dwTmp);

	for (byJ=0;byJ<20;byJ++)
	{
		for (byI=0;byI<3;byI++)
		{
			almPoit.pAlmARD43->OccWave[byJ].U[byI] = WBin2Bcd(pAlm->Ard.Ard43.OccWave[byJ].U[byI]);
			dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.OccWave[byJ].I[byI],3,1,FALSE);
			almPoit.pAlmARD43->OccWave[byJ].I[byI]  = Dword2T3Byte(dwTmp);
		}
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.OccWave[byJ].P,3,1,FALSE);
		almPoit.pAlmARD43->OccWave[byJ].P  = Dword2T3Byte(dwTmp);
	}

	for (byJ=0;byJ<20;byJ++)
	{
		for (byI=0;byI<3;byI++)
		{
			almPoit.pAlmARD43->RecWave[byJ].U[byI] = WBin2Bcd(pAlm->Ard.Ard43.RecWave[byJ].U[byI]);
			dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.RecWave[byJ].I[byI],3,1,FALSE);
			almPoit.pAlmARD43->RecWave[byJ].I[byI]  = Dword2T3Byte(dwTmp);
		}
		dwTmp = Long2CSGSignBcd(pAlm->Ard.Ard43.RecWave[byJ].P,3,1,FALSE);
		almPoit.pAlmARD43->RecWave[byJ].P  = Dword2T3Byte(dwTmp);
	}
}

#ifdef FUNC_NEW_BD
#if (1) //固定使用老保电结构
void ARD73ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	
	almPoit.pAlmARD73 = (TCSG_ARD73*)pBuf;
	
	almPoit.pAlmARD73->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD73->almHead.aTime,&Time,TD21);
	
	almPoit.pAlmARD73->byNum = pAlm->Ard.Ard73.byNum;
	almPoit.pAlmARD73->wMpNo = pAlm->Ard.Ard73.wMpNo;
	almPoit.pAlmARD73->dwDatabef = pAlm->Ard.Ard73.dwDatabef;
	almPoit.pAlmARD73->dwDataaft = pAlm->Ard.Ard73.dwDataaft;
}
#else
void ARD73ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	
	almPoit.pAlmARD73 = (TCSG_ARD73*)pBuf;
	
	almPoit.pAlmARD73->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD73->almHead.aTime,&Time,TD21);
	
	almPoit.pAlmARD73->wYxData = pAlm->Ard.Ard73.wYxData;
	almPoit.pAlmARD73->dwDatabef = pAlm->Ard.Ard73.dwDatabef;
	almPoit.pAlmARD73->dwDataaft = pAlm->Ard.Ard73.dwDataaft;
}
#endif
#endif

void ARD97ToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	uint8 *pdata;

	almPoit.pAlmARD97 = (TCSG_ARD97*)pBuf;
	
	almPoit.pAlmARD97->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD97->almHead.aTime,&Time,TD21);
	
	almPoit.pAlmARD97->wNum = pAlm->Ard.Ard97.wNum;
	pdata = (uint8*)&almPoit.pAlmARD97->wNum;
	pdata += 2;
	memcpy(pdata,pAlm->Ard.Ard97.Data,sizeof(TTdInfo)*pAlm->Ard.Ard97.wNum);
}

void ARD9AToBuf(TCsgAlm *pAlm,uint8 *pBuf)
{
	TCSG_POINT almPoit;
	TTime Time;
	
	almPoit.pAlmARD9A = (TCSG_ARD9A*)pBuf;
	
	almPoit.pAlmARD9A->almHead.byAlmStatus = pAlm->Head.byStatus;
	Sec2Time(pAlm->Head.dwTime,&Time);
	CSG_DTToTimeSmHDMY(&almPoit.pAlmARD9A->almHead.aTime,&Time,TD21);
	
	almPoit.pAlmARD9A->num = pAlm->Ard.Ard9A.num;
	memcpy(almPoit.pAlmARD9A->addr,pAlm->Ard.Ard9A.addr,6);
	almPoit.pAlmARD9A->phase = pAlm->Ard.Ard9A.phase;
	almPoit.pAlmARD9A->result = pAlm->Ard.Ard9A.result;
	memcpy(almPoit.pAlmARD9A->father,pAlm->Ard.Ard9A.father,6);
	almPoit.pAlmARD9A->longitude = pAlm->Ard.Ard9A.longitude;
	almPoit.pAlmARD9A->latitude = pAlm->Ard.Ard9A.latitude;
	almPoit.pAlmARD9A->high = Dword2T3Byte(pAlm->Ard.Ard9A.high);
}

BOOL Alm2Buf(TCsgAlm *pAlm,uint8 *pBuf)
{
	switch(pAlm->Head.byType)
	{
	case 1:		ARD1ToBuf(pAlm,pBuf);	return TRUE;
	case 2:		ARD2ToBuf(pAlm,pBuf);	return TRUE;
	case 3:		ARD3ToBuf(pAlm,pBuf);	return TRUE;
	case 4:		ARD4ToBuf(pAlm,pBuf);	return TRUE;
	case 5:		ARD5ToBuf(pAlm,pBuf);	return TRUE;
	case 6:		ARD6ToBuf(pAlm,pBuf);	return TRUE;
	case 7:		ARD7ToBuf(pAlm,pBuf);	return TRUE;
	case 9:		ARD9ToBuf(pAlm,pBuf);	return TRUE;
	case 10:	ARD10ToBuf(pAlm,pBuf);	return TRUE;
	case 11:	ARD11ToBuf(pAlm,pBuf);	return TRUE;
	case 12:	ARD12ToBuf(pAlm,pBuf);	return TRUE;
	case 13:	ARD13ToBuf(pAlm,pBuf);	return TRUE;
	case 14:	ARD14ToBuf(pAlm,pBuf);	return TRUE;
	case 15:	ARD15ToBuf(pAlm,pBuf);	return TRUE;
	case 16:	ARD16ToBuf(pAlm,pBuf);	return TRUE;
	case 17:	ARD17ToBuf(pAlm,pBuf);	return TRUE;
	case 18:	ARD18ToBuf(pAlm,pBuf);	return TRUE;
	case 20:	ARD20ToBuf(pAlm,pBuf);	return TRUE;
	case 21:	ARD21ToBuf(pAlm,pBuf);	return TRUE;
	case 22:	ARD22ToBuf(pAlm,pBuf);	return TRUE;
	case 27:	ARD27ToBuf(pAlm,pBuf);	return TRUE;
	case 28:    ARD28ToBuf(pAlm,pBuf);  return TRUE;
	case 29:    ARD29ToBuf(pAlm,pBuf);  return TRUE;
	case 30:    ARD30ToBuf(pAlm,pBuf);  return TRUE;
	case 33:	ARD33ToBuf(pAlm,pBuf);  return TRUE;
	case 34:	ARD34ToBuf(pAlm,pBuf);	return TRUE;
	case 36:	ARD36ToBuf(pAlm,pBuf);	return TRUE;
	case 37:	ARD37ToBuf(pAlm,pBuf);	return TRUE;
	case 38:	ARD38ToBuf(pAlm,pBuf);	return TRUE;
	case 39:	ARD39ToBuf(pAlm,pBuf);	return TRUE;
	case 40:	ARD40ToBuf(pAlm,pBuf);	return TRUE;
	case 42:    ARD42ToBuf(pAlm,pBuf);  return TRUE;
	case 43:	ARD43ToBuf(pAlm,pBuf);	return TRUE;
	#ifdef FUNC_NEW_BD
	case 73:	ARD73ToBuf(pAlm,pBuf);	return TRUE;
	#endif
	case 97:	ARD97ToBuf(pAlm,pBuf);	return TRUE;
	case 0x9A:	ARD9AToBuf(pAlm,pBuf);	return TRUE;
	}
	return FALSE;
}

static void _InitAlm(void)
{//分配告警数据空间
uint32 dwFileLen=sizeof(TCsgAlmCtrl);
char szName[80]={0};
TFileRead FR;
TFileInfo FI;

    GetFileFullName(FILE_SYSALM,szName);
	gpCsgAlmCtrl	= MemAlloc(sizeof(TCsgAlmCtrl));
	FileGetInfo(szName,&FI);
	FR.iszName	= szName;
	if(FI.FileLen != dwFileLen)
	{
		CreateFixed(szName,dwFileLen);
		memset(gpCsgAlmCtrl,0,dwFileLen);
		return;
	}
	FR.idwOffset= 0;
	FR.idwBufLen= dwFileLen;
	FR.ipvBuf	= gpCsgAlmCtrl;
	FileRead(&FR);
	if((gpCsgAlmCtrl->dwImagicB == IMAGIC_START)
		&& (gpCsgAlmCtrl->dwImagicE == IMAGIC_END))
	{//文件有效
		return;
	}
	memset(gpCsgAlmCtrl,0,dwFileLen);
}

void InitAlm(void)
{
	_PV_sysALM = os_SEMInit();
	//初始化告警数据
	_InitAlm();
	//初始化事件数据
	InitEvent();
#ifdef FUNC_TWOWAY_INTERACTION
	//初始化主动上报状态字
	InitMpUpEventStatus();
#endif
}

void almSave(void)
{//掉电存贮告警
TFileWrite FW;
uint32 dwFileLen=sizeof(TCsgAlmCtrl);
char szName[80]={0};

    GetFileFullName(FILE_SYSALM,szName);
    os_SEM_P(_PV_sysALM);
	FW.iszName	 = szName;
	FW.idwOffset = 0;
	FW.idwBufLen = dwFileLen;
	FW.ipvBuf	 = gpCsgAlmCtrl;
	FileWrite(&FW);
	os_SEM_V(_PV_sysALM);
	//存贮事件
	EventSave();
}

void ClearFKEvent(void)
{
	memset(gpCsgAlmCtrl,0,sizeof(TCsgAlmCtrl));
	gpCsgAlmCtrl->dwImagicB = IMAGIC_START;
	gpCsgAlmCtrl->dwImagicE = IMAGIC_END;
	ClearCSGEvent();
}

void csg_WriteEvent(uint16 wEventNo,uint32 dwFlag,uint32 *pData,uint8 byDataCnt)
{//对南网本函数无效

}

//#endif
