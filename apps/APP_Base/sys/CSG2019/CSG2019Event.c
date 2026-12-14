///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019Event.c
//	文件功能 : 南网2013规范事件处理
//	作    者 : jiangjianyue
//	创建时间 : 2015年3月13日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 
//	历史记录 : 
////////////////////////////////////////////////////////////////
#include "app_base.h"
#include "CSG2019.h"
#include "SdataCenter.h"
typedef struct _TCsgEventCtrl{
	uint32	dwImagicB;
	uint32	dwOldRPtr;
	uint32	dwRPtr;
	uint32	dwOldWPtr;
	uint32	dwWPtr;
	TCsgEvent	Event[MAX_EVENT_NUM];
	uint32	dwImagicE;
}TCsgEventCtrl;
TCsgEventCtrl	*gpCsgEventCtrl;

static HPARA _PV_csgEvent=NULL;

#define MAX_SAMETYPEEVENTCNT					10	
#define BACK2FIRSTINDEX(dwTmp)	do														\
								{														\
									if(gpCsgEventCtrl->dwWPtr >= MAX_EVENT_NUM)			\
									{													\
										dwTmp	= gpCsgEventCtrl->dwWPtr-MAX_EVENT_NUM; \
									}													\
								}while(0);	
#if 0
static uint32 csgGetFirstCurEventNo(uint16 wMPNo,uint8 byType)
{
//获取当前同测量点同类型中最先发生的事件。
uint32 dwTmp = 0,dwI;
uint32 dwTimeMin = 0xffffffff,dwRc = 0;

	BACK2FIRSTINDEX(dwTmp);
	for(dwI=dwTmp;dwI<gpCsgEventCtrl->dwWPtr;dwI++)
	{
		if((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].byType == byType)
			&&(wMPNo == gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].wMPNo))
		{
			if( dwTimeMin >  gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].dwTime)
			{
				dwTimeMin = gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].dwTime;
				dwRc = dwI%MAX_EVENT_NUM;
			}
		}
	}
	return dwRc;
}
#endif

uint32 GetEventSize(TCsgEvent *pEvent)
{
	uint32 dwSize = sizeof(TCsgEvtHead);
	
    CHECKPTR(pEvent,0);
	
	switch(pEvent->byType)
	{
	default: break;
	case 1:  dwSize += sizeof(TCsgERD1); break;
	case 2:  dwSize += sizeof(TCsgERD2); break;
	case 3:  dwSize += sizeof(TCsgERD3); break;
	case 4:  dwSize += sizeof(TCsgERD4); break;
	case 5:  dwSize += sizeof(TCsgERD5); break;
	case 6:  dwSize += sizeof(TCsgERD6); break;
	case 7:  dwSize += sizeof(TCsgERD7); break;
	case 8:  dwSize += sizeof(TCsgERD8); break;
	case 9:  dwSize += sizeof(TCsgERD9); break;
	case 10: dwSize += sizeof(TCsgERD10); break;
	case 11: dwSize += sizeof(TCsgERD11); break;
	case 12: dwSize += sizeof(TCsgERD12); break;
	case 13: dwSize += sizeof(TCsgERD13); break;
	case 14: dwSize += sizeof(TCsgERD14); break;
	case 15: dwSize += sizeof(TCsgERD15); break;
	#ifdef FUNC_NEW_BD
	case 16: dwSize += sizeof(TCsgERD16); break;
	case 17: dwSize += sizeof(TCsgERD17); break;
	#endif
	case 18: dwSize += sizeof(TCsgERD18); break;
	case 99: dwSize += sizeof(TCsgERD99); break;
	}
	return dwSize;
}
		
#if(TRUE)
void csgWriteEvent(uint16 wMPNo,TCsgEvent *pEvent)
{//更新事件数据
	uint8 EventMask[33]={0};
	
	if(NULL == gpCsgEventCtrl)
		return;
	sys_CSGGetAlmMask(BIT2,EventMask,sizeof(EventMask));
	os_SEM_P(_PV_csgEvent);
	if(EventMask[(pEvent->byEventNo-1)/8] & (1<<((pEvent->byEventNo-1)&0x07)))
	{
		DBC_INSERTRECORD_T dbIns;
		uint8 addr[6] = {0};
		uint32 dwSize = GetEventSize(pEvent);
		if (csg_mp_info(wMPNo,addr,NULL,NULL))
		{
			SET_DBC_InsertRecord_T(&dbIns,wMPNo,0x0E,0xE2010000+pEvent->byEventNo,pEvent->dwTime,addr,dwSize,(uint8*)pEvent);
			dataCenter_InsertRecord(&dbIns,NULL,0);	
		}
	} 
	os_SEM_V(_PV_csgEvent);
}

void csgWriteEvent_Update(uint16 wMPNo,TCsgEvent *pEvent)
{//更新事件数据
	uint8 EventMask[33]={0};
	
	if(NULL == gpCsgEventCtrl)
		return;
	sys_CSGGetAlmMask(BIT2,EventMask,sizeof(EventMask));
	os_SEM_P(_PV_csgEvent);
	if(EventMask[(pEvent->byEventNo-1)/8] & (1<<((pEvent->byEventNo-1)&0x07)))
	{
		DBC_UPDATERECORD_T dbIns;
		uint8 addr[6] = {0};
		uint32 dwSize = GetEventSize(pEvent);
		if (csg_mp_info(wMPNo,addr,NULL,NULL))
		{
			SET_DBC_UpdateRecord_T(&dbIns,wMPNo,0x0E,0xE2010000+pEvent->byEventNo,1,pEvent->dwTime,addr,dwSize,(uint8*)pEvent);
			dataCenter_UpdateRecord(&dbIns,NULL,0);	
		}
	} 
	os_SEM_V(_PV_csgEvent);
}

#else	
void csgWriteEvent(uint16 wMPNo,TCsgEvent *pEvent)
{//更新事件数据
uint8 byRc = 0;
uint32 dwNo = 0;
uint32 dwI;
uint8 EventMask[33]={0};
	
	if(NULL == gpCsgEventCtrl)
		return;
	sys_CSGGetAlmMask(BIT2,EventMask,sizeof(EventMask));
	os_SEM_P(_PV_csgEvent);
	if(EventMask[(pEvent->byType-1)/8] & (1<<((pEvent->byType-1)&0x07)))
	{
		dwI = (gpCsgEventCtrl->dwWPtr >= MAX_EVENT_NUM)?(gpCsgEventCtrl->dwWPtr-MAX_EVENT_NUM):(0);
		for (;dwI < gpCsgEventCtrl->dwWPtr;dwI++)
		{
			if ((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].byType == pEvent->byType) &&
				(wMPNo == gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].wMPNo))
			{
				byRc++;
			}
		}
		if (byRc >= MAX_SAMETYPEEVENTCNT)
		{//同种事件只存储MAX_SAMETYPEEVENTCNT条,覆盖最早发生那条
			dwNo = csgGetFirstCurEventNo(wMPNo,pEvent->byType);
			memcpy(&gpCsgEventCtrl->Event[dwNo%MAX_EVENT_NUM],pEvent,sizeof(TCsgEvent));
			gpCsgEventCtrl->dwWPtr++;
			os_SEM_V(_PV_csgEvent);
			return;
		}
		memcpy(&gpCsgEventCtrl->Event[gpCsgEventCtrl->dwWPtr%MAX_EVENT_NUM],pEvent,sizeof(TCsgEvent));
		gpCsgEventCtrl->dwWPtr++;	
	}
	os_SEM_V(_PV_csgEvent);
}
#endif

void csgWriteEventRecovery(uint8 byType,TCsgEvent *pEvent)
{//更新事件数据
uint32 dwNum=(gpCsgEventCtrl->dwWPtr >= MAX_EVENT_NUM)?MAX_EVENT_NUM:gpCsgEventCtrl->dwWPtr;
uint32 dwJ,dwI = (gpCsgEventCtrl->dwWPtr >= MAX_EVENT_NUM)?(gpCsgEventCtrl->dwWPtr-MAX_EVENT_NUM):(0);
uint8 EventMask[33]={0};
	
	CHECKPTR0(gpCsgEventCtrl);
	CHECKPTR0(pEvent);
	sys_CSGGetAlmMask(BIT2,EventMask,sizeof(EventMask));
	os_SEM_P(_PV_csgEvent);
	if(EventMask[(pEvent->byType-1)/8] & (1<<((pEvent->byType-1)&0x07)))
	{
		for (dwJ=0; dwJ<dwNum;dwI++,dwJ++)
		{
			if ((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].byType == byType)
				&&(pEvent->wMPNo == gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].wMPNo))
			{
				if (gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].ERD.ERD3.dwETime == 0xFFFFFFFF)
				{//结束时间为空
					memcpy(&gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM],pEvent,sizeof(TCsgEvent));	
					break;	
				}
			}
		}	
	}
	os_SEM_V(_PV_csgEvent);
}

uint32 csgGetEventNum(uint16 wType,TTime *pSTime,TTime *pETime)
{
uint32 dwRc=0,dwI;
uint32 dwTmp=0,dwSTime=0,dwETime=0;
	//开始时间、结束时间 
	if(NULL != pSTime)
		dwSTime	= Time2Sec(pSTime);
	if(NULL != pETime)
		dwETime	= Time2Sec(pETime);
	if(NULL != gpCsgEventCtrl)
	{
		os_SEM_P(_PV_csgEvent);			

		BACK2FIRSTINDEX(dwTmp);
	
		for(dwI=dwTmp;dwI<gpCsgEventCtrl->dwWPtr;dwI++)
		{
			if((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].byType == LOBYTE(wType))
				||(LOBYTE(wType) == 0xFF))
			{
				if(((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].dwTime >= dwSTime) || (dwSTime == 0))
					&&((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].dwTime < dwETime) || (dwETime == 0)))
				{
					dwRc++;		
				}
			}
		}
		os_SEM_V(_PV_csgEvent);
	}
	return dwRc;	
}

//返回序号个数及存储的数组
//返回值代表是否有事件
typedef struct time_No
{
	uint32 key;
	uint32 dwNo;
}TTimeNo;
#define VALUETYPE	TTimeNo	
#define SORTTYPE	>						//降序
void InsertionSort(void * pData,int count,uint16 dwTypeSize)
{
int i,j,k;
VALUETYPE tmp;
VALUETYPE *p = (VALUETYPE*) pData;
	
	for ( i = 1; i < count; i++)
	{
		memcpy(&tmp,&p[i],dwTypeSize);
		for ( j = 0; j < i; j++)
		{
			if(p[i].key SORTTYPE p[j].key)
			{
				break;
			}
		}
		for (k = i; k > j; k--)
		{
			memcpy(&p[k],& p[k-1],dwTypeSize);
		}
		memcpy(&p[j],&tmp,dwTypeSize);
	}	
}
#if(TRUE)
uint16 csgReadEvent(uint16 wMPNo,uint32 dwDI,TTime *pSTime,TTime *pETime,uint8 *pBuf,uint16 wMaxLen,uint8 *next)
{
	uint8 *pData = NULL;
	uint16 wNum;
	uint16 wI;
	uint16 wLen;
	DBC_RECORD_RESP_T *pItem;
	uint8 *pNext;

	wNum = 0;
	pData = MemAlloc(2048);
	*next = 0;
	if (pData)
	{
		if(db_GetEventDataByTime(wMPNo,pSTime,pETime,dwDI,pData,2048))
		{
			DBC_READRECORDBEGIN_RESP_T *presp = (DBC_READRECORDBEGIN_RESP_T*)pData;
			wLen = 0;
			pItem = &presp->dataitem;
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
					Trace("csgReadEvent Size Out[%u][%u-%u]",wMaxLen,wLen,presp->dataitem.datalen);
					break;
				}
				if(wI >= MAX_SAMETYPEEVENTCNT)
					break;
			}
			if((presp->recordcount!=presp->currentnum)
				||(wNum != presp->currentnum))
				*next = 1;
		}
		MemFree(pData);
	}
	return wNum;	
}
#else
BOOL csgReadEvent(uint16 wMPNo,uint16 wType,TTime *pTime,uint32 dwNo,TCsgEvent *pEvent)
{
uint32 dwRc=0,dwI;
uint32 dwTmp=0,dwSTime=0;
TTimeNo theTTimeNo[MAX_SAMETYPEEVENTCNT+1];
		
	CHECKPTR(pEvent,FALSE)
	//开始时间
	if(NULL != pTime)
		dwSTime	= Time2Sec(pTime);
	os_SEM_P(_PV_csgEvent);			
	BACK2FIRSTINDEX(dwTmp);
	for(dwI=dwTmp;dwI<gpCsgEventCtrl->dwWPtr;dwI++)
	{
		if((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].byType == LOBYTE(wType))
			||(LOBYTE(wType) == 0xFF))
		{
			if(((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].dwTime >= dwSTime) || (dwSTime == 0))
				&&((wMPNo == 0xFFFF) || (wMPNo == gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].wMPNo)))
			{
				theTTimeNo[dwRc].key = gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].dwTime;
				theTTimeNo[dwRc].dwNo = dwI;
//				if(dwRc == dwNo)
//				{
//					memcpy(pEvent,&gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM],sizeof(TCsgEvent));
//					break;	
//				}
				dwRc++;	
			}
		}
	}
	InsertionSort(theTTimeNo,dwRc,sizeof(TTimeNo));
	memcpy(pEvent,&gpCsgEventCtrl->Event[theTTimeNo[dwRc-dwNo-1].dwNo%MAX_EVENT_NUM],sizeof(TCsgEvent));
	
	os_SEM_V(_PV_csgEvent);
	return (theTTimeNo[dwRc-dwNo-1].dwNo<gpCsgEventCtrl->dwWPtr);//(dwI<gpCsgEventCtrl->dwWPtr);		
}
#endif
//返回所有的EVENT个数
uint32 csgAllEventCnt(void)
{
	return (gpCsgEventCtrl->dwWPtr > MAX_EVENT_NUM)?MAX_EVENT_NUM:gpCsgEventCtrl->dwWPtr;
}

BOOL csgGetEventNo(/*uint16 wMPNo,*/uint16 wType,uint32 * pNoBuf,uint8 *pbyCount)
{
//获取有序的同类同测量点事件号
uint32 dwTmp = 0,dwI;
uint8 byCount = 0;
TTimeNo theTTimeNo[20];

	CHECKPTR(pNoBuf,0);
	os_SEM_P(_PV_csgEvent);
	BACK2FIRSTINDEX(dwTmp);

	for(dwI=dwTmp;dwI<gpCsgEventCtrl->dwWPtr;dwI++)
	{
		if((gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].byType == LOBYTE(wType))
				/*&&(wMPNo == gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].wMPNo)*/)
		{//取数
			theTTimeNo[byCount].key = gpCsgEventCtrl->Event[dwI%MAX_EVENT_NUM].dwTime;
			theTTimeNo[byCount].dwNo = dwI;
			byCount++;
		}
	}
	//排序
	InsertionSort(theTTimeNo,byCount,sizeof(TTimeNo));
	//赋值
	for (dwI = 0; dwI < byCount; dwI++)
	{
		pNoBuf[dwI] = theTTimeNo[dwI].dwNo;
	}
	*pbyCount = byCount; 
	os_SEM_V(_PV_csgEvent);
	if(byCount != 0) 
		return TRUE;
	return FALSE;
}
//根据序号取数
void csgGetEventByNo(uint32 dwNo,TCsgEvent *pEvent)
{
	os_SEM_P(_PV_csgEvent);
	memcpy(pEvent,&gpCsgEventCtrl->Event[dwNo%MAX_EVENT_NUM],sizeof(TCsgEvent));
	os_SEM_V(_PV_csgEvent);
}
static void ERD1ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		 afn0EPoint;
TTime			 tUp;

	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);

	afn0EPoint.pEventERD1 = (TCSG_ERD1*)pBuf;
	Sec2Time(pEvent->ERD.ERD1.dwTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD1->eTime,&tUp,TD21)	;					//系统时间再转换成事件规约条文时间
	DataofDB2CSGBCD(sizeof(uint8),&afn0EPoint.pEventERD1->byCommType,&pEvent->ERD.ERD1.byComType);
	afn0EPoint.pEventERD1->byDICnt = pEvent->ERD.ERD1.byDINum;						//BIN 码
	memcpy(&afn0EPoint.pEventERD1->byContent,
		pEvent->ERD.ERD1.Buf,
		pEvent->ERD.ERD1.byBufLen);
}

static void ERD2ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		 afn0EPoint;
TTime			 tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD2 = (TCSG_ERD2*)pBuf;
	Sec2Time(pEvent->ERD.ERD2.dwTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(afn0EPoint.pEventERD2,&tUp,TD21);	

}

static void ERD3ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		 afn0EPoint;
TTime			 tUp;
uint32			 dwDD[4];
uint8 byI;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD3 = (TCSG_ERD3*)pBuf;
	Sec2Time(pEvent->ERD.ERD3.dwSTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD3->stTime,&tUp,TD21);
	if(pEvent->ERD.ERD3.dwETime != 0xFFFFFFFF)
	{
		Sec2Time(pEvent->ERD.ERD3.dwETime,&tUp);											//存储的秒数转化成系统时间
		CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD3->edTime,&tUp,TD21);
	}
	else
	{
		memset(&afn0EPoint.pEventERD3->edTime,0xFF,sizeof(TCSG_DateTimeSmHDMY));
	}
	memcpy(dwDD,pEvent->ERD.ERD3.DD,4*sizeof(uint32));
	for(byI = 0; byI < 4; byI++)
	{
		if (0xFFFFFFFF == dwDD[byI]) 
		{
			afn0EPoint.pEventERD3->DD[byI] = 0xFFFFFFFF;
			continue;
		}
		DataofDB2CSGBCD(sizeof(uint32),&afn0EPoint.pEventERD3->DD[byI],&dwDD[byI]);
	}
	
}

static void ERD4ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		 afn0EPoint;
TTime			 tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD4 = (TCSG_ERD4*)pBuf;
	Sec2Time(pEvent->ERD.ERD4.dwStopTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD4->stTime,&tUp,TD21);	
	Sec2Time(pEvent->ERD.ERD4.dwUpTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD4->edTime,&tUp,TD21);	
}

#if 0
static void ERD5ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		 afn0EPoint;
TTime			 tUp;
uint8			 byI;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD5 = (TCSG_ERD5*)pBuf;
	Sec2Time(pEvent->ERD.ERD5.dwSTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD5->stTime,&tUp,TD21);	
	Sec2Time(pEvent->ERD.ERD5.dwETime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD5->edTime,&tUp,TD21);
	for (byI = 0; byI < 8; byI++)
	{
		if (0xFFFFFFFF == pEvent->ERD.ERD5.YC[byI]) 
		{
			afn0EPoint.pEventERD5->YC[byI] = 0xFFFFFFFF;
			continue;
		}
		DataofDB2CSGBCD(sizeof(uint32),&afn0EPoint.pEventERD5->YC[byI],&pEvent->ERD.ERD5.YC[byI]);
	}
}
#endif

static void ERD6ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		  afn0EPoint;
TTime			 tUp;
uint32			  dwDD[2];
uint8			 byI;
	
	afn0EPoint.pEventERD6 = (TCSG_ERD6*)pBuf;
	Sec2Time(pEvent->ERD.ERD6.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD6->eTime,&tUp,TD21);
	DataofDB2CSGBCD(sizeof(uint8),&afn0EPoint.pEventERD6->byCtrlEType ,&pEvent->ERD.ERD6.byCtrlType);
	memcpy(dwDD,pEvent->ERD.ERD6.DD,2*sizeof(uint32));
	for(byI = 0; byI < 2; byI++)
	{
		if (0xFFFFFFFF == dwDD[byI]) 
		{
			afn0EPoint.pEventERD6->DD[byI] = 0xFFFFFFFF;
			continue;
		}
		DataofDB2CSGBCD(sizeof(uint32),&afn0EPoint.pEventERD6->DD[byI],&dwDD[byI]);
	}

}

static void ERD7ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		  afn0EPoint;
TTime			 tUp;

	afn0EPoint.pEventERD7 = (TCSG_ERD7*)pBuf;
	Sec2Time(pEvent->ERD.ERD7.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD7->eTime,&tUp,TD21);
	memcpy(afn0EPoint.pEventERD7->byPw,pEvent->ERD.ERD7.pw,16);
	afn0EPoint.pEventERD7->byMAddr = pEvent->ERD.ERD7.msa;
}

static void ERD8ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		  afn0EPoint;
TTime			 tUp;

	afn0EPoint.pEventERD8 = (TCSG_ERD8*)pBuf;
	Sec2Time(pEvent->ERD.ERD8.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD8->eTime,&tUp,TD21);
	memcpy(&afn0EPoint.pEventERD8->dwDI,
		pEvent->ERD.ERD8.DI, 
		pEvent->ERD.ERD8.byDINum*sizeof(uint32));
}

static void ERD9ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT		  afn0EPoint;
TTime			 tUp;
uint32			 dwDD[2];	
uint8			 byI;

	afn0EPoint.pEventERD9 = (TCSG_ERD9*)pBuf;
	Sec2Time(pEvent->ERD.ERD9.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD9->eTime,&tUp,TD21);
	memcpy(dwDD,pEvent->ERD.ERD9.DD,2*sizeof(uint32));
	for(byI = 0; byI < 2; byI++)
	{
		if (0xFFFFFFFF == dwDD[byI]) 
		{
			afn0EPoint.pEventERD9->dwDD[byI] = 0xFFFFFFFF;
			continue;
		}
		DataofDB2CSGBCD(sizeof(uint32),&afn0EPoint.pEventERD9->dwDD[byI],&dwDD[byI]);
	}
}

static void ERD10ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT	afn0EPoint;
TTime		tUp;
uint32		dwDD[4];
uint8		byI;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD10 = (TCSG_ERD10*)pBuf;
	Sec2Time(pEvent->ERD.ERD10.dwSTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD10->stTime,&tUp,TD21);
	if(pEvent->ERD.ERD10.dwETime != 0xFFFFFFFF)
	{
		Sec2Time(pEvent->ERD.ERD10.dwETime,&tUp);										//存储的秒数转化成系统时间
		CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD10->edTime,&tUp,TD21);
	}
	else
	{
		memset(&afn0EPoint.pEventERD10->edTime,0xFF,sizeof(TCSG_DateTimeSmHDMY));
	}
	memcpy(dwDD,pEvent->ERD.ERD10.DD,4*sizeof(uint32));
	for(byI = 0; byI < 4; byI++)
	{
		if (0xFFFFFFFF == dwDD[byI]) 
		{
			afn0EPoint.pEventERD10->dwDD[byI] = 0xFFFFFFFF;
			continue;
		}
		DataofDB2CSGBCD(sizeof(uint32),&afn0EPoint.pEventERD10->dwDD[byI],&dwDD[byI]);
	}	
}

static void ERD11ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT	afn0EPoint;
TTime		tUp;
uint32		dwDD[4];
uint8		byI;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD11 = (TCSG_ERD11*)pBuf;
	Sec2Time(pEvent->ERD.ERD11.dwSTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD11->stTime,&tUp,TD21);
	if(pEvent->ERD.ERD11.dwETime != 0xFFFFFFFF)
	{
		Sec2Time(pEvent->ERD.ERD11.dwETime,&tUp);										//存储的秒数转化成系统时间
		CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD11->edTime,&tUp,TD21);
	}
	else
	{
		memset(&afn0EPoint.pEventERD11->edTime,0xFF,sizeof(TCSG_DateTimeSmHDMY));
	}
	memcpy(dwDD,pEvent->ERD.ERD11.DD,4*sizeof(uint32));
	DataofDB2CSGBCD(sizeof(uint8),&afn0EPoint.pEventERD11->bySta ,&pEvent->ERD.ERD11.bySta);
	for(byI = 0; byI < 4; byI++)
	{
		if (0xFFFFFFFF == dwDD[byI]) 
		{
			afn0EPoint.pEventERD11->dwDD[byI] = 0xFFFFFFFF;
			continue;
		}
		DataofDB2CSGBCD(sizeof(uint32),&afn0EPoint.pEventERD11->dwDD[byI],&dwDD[byI]);
	}	
}

static void ERD12ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT	afn0EPoint;
TTime		tUp;
uint32		dwDD[2];
uint8		byI;

	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);

	afn0EPoint.pEventERD12 = (TCSG_ERD12*)pBuf;
	Sec2Time(pEvent->ERD.ERD12.dwSTime,&tUp);											//存储的秒数转化成系统时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD12->stTime,&tUp,TD21);
	if(pEvent->ERD.ERD12.dwETime != 0xFFFFFFFF)
	{
		Sec2Time(pEvent->ERD.ERD12.dwETime,&tUp);										//存储的秒数转化成系统时间
		CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD12->edTime,&tUp,TD21);
	}
	else
	{
		memset(&afn0EPoint.pEventERD12->edTime,0xFF,sizeof(TCSG_DateTimeSmHDMY));
	}
	memcpy(dwDD,pEvent->ERD.ERD12.DD,2*sizeof(uint32));
	for(byI = 0; byI < 2; byI++)
	{
		if (0xFFFFFFFF == dwDD[byI]) 
		{
			afn0EPoint.pEventERD12->dwDD[byI] = 0xFFFFFFFF;
			continue;
		}
		DataofDB2CSGBCD(sizeof(uint32),&afn0EPoint.pEventERD12->dwDD[byI],&dwDD[byI]);
	}	
}

static void ERD13ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
TCSG_POINT	afn0EPoint;
TTime		tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD13 = (TCSG_ERD13*)pBuf;
	Sec2Time(pEvent->ERD.ERD13.dwTime,&tUp);											//存储的秒数转化成时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD13->eTime,&tUp,TD21);
}

static void ERD14ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
	TCSG_POINT	afn0EPoint;
	TTime		tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD14 = (TCSG_ERD14*)pBuf;
	Sec2Time(pEvent->ERD.ERD14.dwTime,&tUp);											//存储的秒数转化成时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD14->eTime,&tUp,TD21);
	afn0EPoint.pEventERD14->type = pEvent->ERD.ERD14.type;
}

static void ERD15ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
	TCSG_POINT	afn0EPoint;
	TTime		tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD15 = (TCSG_ERD15*)pBuf;
	Sec2Time(pEvent->ERD.ERD15.dwTime,&tUp);											//存储的秒数转化成时间
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD15->eTime,&tUp,TD21);
	afn0EPoint.pEventERD15->slot = pEvent->ERD.ERD15.slot;
	memcpy(afn0EPoint.pEventERD15->after,&pEvent->ERD.ERD15.after,sizeof(afn0EPoint.pEventERD15->after));
	memcpy(afn0EPoint.pEventERD15->before,&pEvent->ERD.ERD15.before,sizeof(afn0EPoint.pEventERD15->before));
}

#ifdef FUNC_NEW_BD
static void ERD16ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
	TCSG_POINT	afn0EPoint;
	TTime		tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD16 = (TCSG_ERD16*)pBuf;
	Sec2Time(pEvent->ERD.ERD16.dwTime,&tUp);								
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD16->eTime,&tUp,TD21);
}

static void ERD17ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
	TCSG_POINT	afn0EPoint;
	TTime		tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD17 = (TCSG_ERD17*)pBuf;
	Sec2Time(pEvent->ERD.ERD17.dwSTime,&tUp);				
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD17->stTime,&tUp,TD21);
	if(pEvent->ERD.ERD17.dwETime != 0xFFFFFFFF)
	{
		Sec2Time(pEvent->ERD.ERD17.dwETime,&tUp);								
		CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD17->edTime,&tUp,TD21);
	}
	else
	{
		memset(&afn0EPoint.pEventERD17->edTime,0xFF,sizeof(TCSG_DateTimeSmHDMY));
	}
}
#endif

static void ERD18ToBuf(TCsgEvent *pEvent,uint8 *pBuf)
{
	TCSG_POINT	afn0EPoint;
	TTime		tUp;
	
	CHECKPTR0(pEvent);
	CHECKPTR0(pBuf);
	
	afn0EPoint.pEventERD18 = (TCSG_ERD18*)pBuf;
	Sec2Time(pEvent->ERD.ERD18.dwTime,&tUp);
	CSG_DTToTimeSmHDMY(&afn0EPoint.pEventERD18->tTime,&tUp,TD21);
	afn0EPoint.pEventERD18->mode = pEvent->ERD.ERD18.mode;
	afn0EPoint.pEventERD18->di = pEvent->ERD.ERD18.di;
	memcpy(afn0EPoint.pEventERD18->actPwrPct,&pEvent->ERD.ERD18.actPwrPct,sizeof(afn0EPoint.pEventERD18->actPwrPct));
	afn0EPoint.pEventERD18->result = pEvent->ERD.ERD18.result;
}

 BOOL Event2Buf(TCsgEvent *pEvent,uint8 *pBuf)
{
	if(pEvent->byType == 1)
	{//ERD1
		ERD1ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 2) 
	{//ERD2
		ERD2ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 3)
	{//ERD3
		ERD3ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 4)
	{//ERD4
		ERD4ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 6)
	{//ERD6
		ERD6ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 7)
	{//ERD7
		ERD7ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 8)
	{//ERD8
		ERD8ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 9)
	{//ERD9
		ERD9ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 10)
	{//ERD10
		ERD10ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 11)
	{//ERD11
		ERD11ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 12)
	{//ERD12
		ERD12ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 13)
	{//ERD13
		ERD13ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 14)
	{//ERD14
		ERD14ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 15)
	{//ERD15
		ERD15ToBuf(pEvent,pBuf);
	}
	#ifdef FUNC_NEW_BD
	else if(pEvent->byType == 16)
	{//ERD16
		ERD16ToBuf(pEvent,pBuf);
	}
	else if(pEvent->byType == 17)
	{//ERD17
		ERD17ToBuf(pEvent,pBuf);
	}
	#endif
	else if(pEvent->byType == 18)
	{//ERD18
		ERD18ToBuf(pEvent,pBuf);
	}
	else return FALSE;
	return TRUE;
}

 void InitEvent(void)
 {
	 uint32 dwFileLen=sizeof(TCsgEventCtrl);
	 char iszName[120]={0};
	 TFileRead FR;
	 TFileInfo FI;
	 
	 _PV_csgEvent = os_SEMInit();
	 gpCsgEventCtrl	= MemAlloc(sizeof(TCsgEventCtrl));
	 GetFileFullName(FILE_EVENT,iszName);
	 FileGetInfo(iszName,&FI);
	 FR.iszName	= iszName;
	 if(FI.FileLen != dwFileLen)
	 {
		 CreateFixed(iszName,dwFileLen);
		 memset(gpCsgEventCtrl,0,dwFileLen);
		 return;
	 }
	 FR.idwOffset= 0;
	 FR.idwBufLen= dwFileLen;
	 FR.ipvBuf	= gpCsgEventCtrl;
	 FileRead(&FR);
	 if((gpCsgEventCtrl->dwImagicB == IMAGIC_START) 
		 && (gpCsgEventCtrl->dwImagicE == IMAGIC_END))
	 {//文件有效
		 return;
	 }
	 memset(gpCsgEventCtrl,0,dwFileLen);	
 }

void EventSave(void)
{//掉电存贮事件
TFileWrite FW;
uint32 dwFileLen=sizeof(TCsgEventCtrl);
char iszName[120]={0};

    GetFileFullName(FILE_EVENT,iszName);
	os_SEM_P(_PV_csgEvent);
	if((gpCsgEventCtrl->dwImagicB == IMAGIC_START) 
		&& (gpCsgEventCtrl->dwImagicE == IMAGIC_END)
		&& (gpCsgEventCtrl->dwOldWPtr == gpCsgEventCtrl->dwWPtr)
		&& (gpCsgEventCtrl->dwOldRPtr == gpCsgEventCtrl->dwRPtr))
	{//读写地址都没有变化
		os_SEM_V(_PV_csgEvent);
		return;		
	}
	gpCsgEventCtrl->dwImagicB = IMAGIC_START;
	gpCsgEventCtrl->dwImagicE = IMAGIC_END;
	gpCsgEventCtrl->dwOldWPtr = gpCsgEventCtrl->dwWPtr;
	gpCsgEventCtrl->dwOldRPtr = gpCsgEventCtrl->dwRPtr;
	FW.iszName	 = iszName;
	FW.idwOffset = 0;
	FW.idwBufLen = dwFileLen;
	FW.ipvBuf	 = gpCsgEventCtrl;
	FileWrite(&FW);
	os_SEM_V(_PV_csgEvent);
}

void ClearCSGEvent(void)
{
	memset(gpCsgEventCtrl,0,sizeof(TCsgEventCtrl));	
}
//#endif
