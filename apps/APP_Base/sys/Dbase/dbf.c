///////////////////////////////////////////////////////////////
//	文 件 名 : dbf.c
//	文件功能 :
//	作    者 :
//	创建时间 :
//	项目名称 : 版本管理
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "SdataCenter.h"
#include "Smessage.h"
#include "Sappmanager.h"
#include "appm.h"
#include "hal.h"

extern void CSGSaveTaskInfo(void);
extern void SaveTaskRunInfo(uint16 wTaskNo,uint32 dwTime);
extern void saveSysPara(void);
extern void InitSysParas(uint8 byType);
extern void ClearFKEvent(void);
extern void ClearTaskRunInfo(void);
extern void ctrlNvRam2File(void);
extern void InitTaskParas(BOOL bClear);
extern void ccoInfoSave(void);
extern void write_frozen_data(uint16 mpno, uint32 frozentime, uint32 id, uint8 *pBuf, uint16 wlen);
extern void mpUpEventStatusSave(void);
extern void ClearMpUpEventStatus(void);
#ifdef PEE_DEEP_APP
extern void plug_init(void);
#endif
#ifdef FUNC_VPP
extern void vpp_paramInit(void);
#endif // FUNC_VPP

/***************************数据中心缓冲区***************************/
static TCacheInfo *gcacheInfo = NULL;
static HPARA _PV_cache = NULL;

//缓冲区初始化
void cache_init(void)
{
	_PV_cache = os_SEMInit();
}

//申请缓冲区大小
static TCacheInfo *cache_infoMalloc(void)
{
	TCacheInfo *pCache=NULL;
	
	pCache = (TCacheInfo *)MemAlloc(sizeof(TCacheInfo));
	CHECKPTR(pCache,NULL);
	pCache->next = NULL;
	pCache->pre = NULL;
	return pCache;
}

//注册缓冲区
static TCacheInfo *_cache_register(size_t key)
{
	TCacheInfo *pTmp=NULL;
	TCacheInfo *pNew=NULL;
	
	//申请端口空间
	pNew = cache_infoMalloc();
	CHECKPTR(pNew,NULL);
	os_SEM_P(_PV_cache);
	pNew->key = key;
	if(NULL == gcacheInfo)
	{
		gcacheInfo=pNew;
	}
	else
	{
		pTmp=gcacheInfo;
		while(pTmp->next)
			pTmp = pTmp->next;
		pTmp->next = pNew;
		pNew->pre = pTmp;
	}
	os_SEM_V(_PV_cache);
//	Trace("-----------cache register %X \n",key);
	return pNew;
}

//获取缓存地址，没有则申请一个
static TCacheInfo *pGetCache(void)
{
	TCacheInfo *pTmp=NULL;
	size_t key = (size_t)os_GethApp();
	
	pTmp=gcacheInfo;
	while(pTmp)
	{
		if(pTmp->key == key)
			return (HPARA)pTmp;
		pTmp = pTmp->next;
	}
	//没有找到,注册一个
	pTmp = _cache_register(key);
	return pTmp;
}

//数据区初始化时，初始化所有cache
void cache_initData(void)
{
	TCacheInfo *pTmp=NULL;
	
	pTmp=gcacheInfo;
	while(pTmp)
	{
		pTmp->status = 0;
		pTmp = pTmp->next;
	}
}

//缓冲区数据初始化
void cache_dataInit(uint16 mpno,uint32 sTime,uint32 eTime,uint8 order,uint8 afn,uint32 dataId)
{
	TCacheInfo *pCache = pGetCache();

	if(pCache)
	{
		pCache->sTime = sTime;
		pCache->eTime = eTime;
		pCache->status = 0;
		pCache->order = order;
		pCache->afn = afn;
		pCache->dataId = dataId;
		pCache->mpno = mpno;
		pCache->integrity = 0;
		pCache->lastTime = 0;
		pCache->dealTime = GetMSecs();
		memset(pCache->cache,0,sizeof(pCache->cache));
//		Trace("-----------data init mp %d afn %X fn %08X sTime %X eTime %X",mpno,afn,dataId,sTime,eTime);
	}
}

//刷新缓冲区数据
static void cache_freshInfo(void)
{
	TCacheInfo *pCache = pGetCache();
	DBC_READRECORDBEGIN_RESP_T *pRec = NULL;
	DBC_RECORD_RESP_T *pStep = NULL;
	uint16 i;
	uint16 offset=0;

//	TTime tTime;
	
	if(NULL == pCache)
		return ;
	pRec = (DBC_READRECORDBEGIN_RESP_T *)pCache->cache;
	offset = sizeof(DBC_READRECORDBEGIN_RESP_T)-sizeof(DBC_RECORD_RESP_T);
	for (i=0;i < pRec->currentnum;i++)
	{
		pStep = (DBC_RECORD_RESP_T *)&pCache->cache[offset];
		if((offset+sizeof(DBC_RECORD_RESP_T)-1+pStep->datalen) > MAX_DBCCACHE_SIZE)
		{
			//修整个数
			pCache->status = 2;
			Trace("step %d over max len",i);
			break;
		}

//		Sec2Time(pStep->frozentime,&tTime);
//		Trace("------------%d-%d-%d %d:%d:%d----------------",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
//		TraceHex("nr",pStep->databuf,pStep->datalen);
		if(pCache->order == 0)
		{//正序
			pCache->lastTime = max(pCache->lastTime,pStep->frozentime);
//			Sec2Time(pCache->lastTime,&tTime);
//			Trace("last time %d-%d-%d %d:%d:%d",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
		}
		else
		{//倒序
			if(pCache->lastTime == 0)
				pCache->lastTime = pStep->frozentime;
			else if(pStep->frozentime)
			{
				pCache->lastTime = min(pCache->lastTime,pStep->frozentime);
			}
		}
		offset += (sizeof(DBC_RECORD_RESP_T)+pStep->datalen-1);
	}
	if(i != pRec->currentnum)
	{//修整个数
		pRec->currentnum = i;
		pCache->integrity = 1;
	}
}

//从缓冲区中获取记录
HPARA cache_getTimeRecord(uint16 mpno,uint32 frzTime,uint32 dataId,uint16 *len)
{
	TCacheInfo *pCache = pGetCache();
	DBC_READRECORDBEGIN_RESP_T *pRec = NULL;
	DBC_RECORD_RESP_T *pStep = NULL;
	uint16 i;
	uint16 offset;
//	TTime tTime;

//	Sec2Time(frzTime,&tTime);
//	Trace("------------%d-%d-%d %d:%d:%d----------------",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
	if(NULL == pCache)
		return NULL;
	pRec = (DBC_READRECORDBEGIN_RESP_T *)pCache->cache;
	offset = sizeof(DBC_READRECORDBEGIN_RESP_T)-sizeof(DBC_RECORD_RESP_T);
	for (i=0;i < pRec->currentnum;i++)
	{
		pStep = (DBC_RECORD_RESP_T *)&pCache->cache[offset];
		if((pStep->dataid == dataId)&&(pStep->metid == mpno))
		{
//			Sec2Time(pStep->frozentime,&tTime);
//			Trace("-----save---%d-%d-%d %d:%d:%d----------------",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
			if(pStep->frozentime == frzTime)
			{
				if(len)
					*len = pStep->datalen;
				return pStep->databuf;
			}
		}
		offset += (sizeof(DBC_RECORD_RESP_T)+pStep->datalen-1);
	}
	return NULL;
}

//检查当前查询时间是否在cache范围之内
BOOL cache_checkIn(uint16 mpno,uint8 afn,uint32 dataId,uint32 frzTime)
{
	TCacheInfo *pCache = pGetCache();
	BOOL bHit = FALSE;

	//没有申请缓冲区，默认成功
	if(NULL == pCache)
		return TRUE;
	if((pCache->afn != afn)||(pCache->dataId != dataId)||(pCache->mpno != mpno))
		return FALSE;
	if((uint32)(GetMSecs() - pCache->dealTime) > 10*1000)//最多10秒内有效
		return FALSE;
	switch(pCache->status)
	{
	default:
	case 0:	//没有数据，默认不在缓存
		bHit = FALSE;
		break;
	case 1: //数据全部获取
		if(pCache->integrity == 0)
		{
			if((frzTime >= pCache->sTime)&&(frzTime < pCache->eTime))
				bHit = TRUE;
			else
				bHit = FALSE;
			break;
		}
		/* integrity!=0 落入 case2 */
	case 2:	//获取部分数据
		{
			if(pCache->order == 0)
				bHit = ((pCache->lastTime >= frzTime)&&(pCache->sTime <= frzTime));
			else
				bHit = ((pCache->lastTime <= frzTime)&&(pCache->eTime >= frzTime));
			break;
		}
	case 3: //超时，默认全部在范围之内
		bHit = TRUE;
		break;
	}
	return bHit;
}

//////////////////////////////////////////////////////////////////////////

uint16 GetJCType(void)
{
	if(gVars.ACSCfg.wStdVolt == 1000)
		return 0x33;
	//默认为三相四线
	return 0x34;
}

BOOL readRecord(uint16 mpno,uint32 sTime,uint32 eTime,uint8 afn,uint32 dataId,uint8 choice,uint8 order)
{
	TCacheInfo *pCache = pGetCache();
	DBC_READRECORDBEGIN_T dbRd;
	uint16 total,count,totalLen=0,len;
	uint8 res;
	uint8 *pBuf;

	if(pCache == NULL)
		return FALSE;
	//初始化数据
	cache_dataInit(mpno,sTime,eTime,order,afn,dataId);
	pBuf = pCache->cache;
	SET_DBC_ReadRecord_T(&dbRd,mpno,afn,choice,sTime,eTime,order,dataId);

	pCache->dealTime = GetMSecs();
	len = MAX_DBCCACHE_SIZE;
	res = dataCenter_ReadRecordBegin(&dbRd,pBuf,&len);
	if((res==DBC_ERR_BREAK)||(res==DBC_ERR_SUCCESS))
	{
		DBC_READRECORDBEGIN_RESP_T *pRecord = (DBC_READRECORDBEGIN_RESP_T *)pBuf;
		
		totalLen = len;
		total = pRecord->recordcount;
		count = pRecord->currentnum;
		if(count != total)
		{
			if(res == DBC_ERR_SUCCESS)
			{
				DBC_READRECORDSTEP_T *pStep = NULL;
				
				pCache->status = 1;
				for(;pRecord->currentnum<pRecord->recordcount;)
				{
					if((totalLen+2) >= MAX_DBCCACHE_SIZE)
						break;
					len = MAX_DBCCACHE_SIZE - totalLen;
					pStep = (DBC_READRECORDSTEP_T *)&pBuf[totalLen];
					res = dataCenter_ReadRecordStep(pRecord->dbhandle,(uint8 *)pStep,&len);
					if((res == DBC_ERR_SUCCESS)||(res == DBC_ERR_BREAK))
					{
						pRecord->currentnum+=pStep->arrynum;
						if(pStep->arrynum == 0)
						{
							pCache->status = 2;
							break;
						}
//						Trace("add record i %d num %d total %d",count,pRecord->currentnum,pRecord->recordcount);
					//	i+=pStep->arrynum;
						memmove(pStep,&pStep->dataitem,len-sizeof(pStep->arrynum));//-1去掉pStep->arrynum
						totalLen += (len-sizeof(pStep->arrynum));
					}
					if(res != DBC_ERR_SUCCESS)
					{
						pCache->status = 2;
						break;
					}
				}
			}
			else
				pCache->status = 2;
		}
		else
			pCache->status = 1;
		dataCenter_ReadRecordEnd(pRecord->dbhandle,NULL,0);
		//刷新数据
		cache_freshInfo();
        return TRUE;
	}
	pCache->status = 3;
	return FALSE;
}

BOOL db_GetAlarmDataByTime(uint16 wMPNo,TTime *pSTime,TTime *pETime,uint32 dataid,uint8 byOrder,uint8 *pBuf,uint16 wLen)
{
	DBC_READRECORDBEGIN_T dbRd;
	uint32 time_from,time_to;
	uint8 iRc;

	time_from = Time2Sec(pSTime);
	time_to   = Time2Sec(pETime);

	SET_DBC_ReadRecord_T(&dbRd,wMPNo,0x13,2,time_from,time_to,byOrder,dataid);

	iRc = dataCenter_ReadRecordBegin(&dbRd,pBuf,&wLen);
	if((iRc == DBC_ERR_SUCCESS)||(iRc == DBC_ERR_BREAK))
	{
		DBC_READRECORDBEGIN_RESP_T *pRecord = (DBC_READRECORDBEGIN_RESP_T *)pBuf;
		dataCenter_ReadRecordEnd((char*)pRecord->dbhandle,NULL,0);
        return TRUE;
	}
	return FALSE;
}

BOOL db_GetEventDataByTime(uint16 wMPNo,TTime *pSTime,TTime *pETime,uint32 dataid,uint8 *pBuf,uint16 wLen)
{
	DBC_READRECORDBEGIN_T dbRd;
	uint32 time_from,time_to;
	uint8 iRc;
	
	time_from = Time2Sec(pSTime);
	time_to   = Time2Sec(pETime);
	
	SET_DBC_ReadRecord_T(&dbRd,wMPNo,0x0E,2,time_from,time_to,0,dataid);
	
	iRc = dataCenter_ReadRecordBegin(&dbRd,pBuf,&wLen);
	if((iRc == DBC_ERR_SUCCESS)||(iRc == DBC_ERR_BREAK))
	{
		DBC_READRECORDBEGIN_RESP_T *pRecord = (DBC_READRECORDBEGIN_RESP_T *)pBuf;
		dataCenter_ReadRecordEnd((char*)pRecord->dbhandle,NULL,0);
        return TRUE;
	}
	return FALSE;
}

BOOL db_GetEventDataByNo(uint16 wMPNo, uint32 No_from, uint32 No_to, uint32 dataid, uint8 *pBuf, uint16 wLen, uint32 No)
{
    uint8 *pData = NULL;
    uint16 wI;
    uint32 currentRecord = 0,recordsToSkip;
    uint32 recordsNeeded = No;
    DBC_READRECORDBEGIN_T dbRd = {0};
    DBC_READRECORDBEGIN_RESP_T *pRecord = NULL;
    DBC_RECORD_RESP_T *pItem = NULL;
    uint8 *pNext = NULL;
    BOOL result = FALSE;
	uint16 len = 4096;
	uint8 iRc;
 
    if (pBuf == NULL || wLen == 0) 
	{
        return FALSE;
    }
	
    pData = MemAlloc(4096);
    if (pData == NULL) 
	{
        return FALSE;
    }
	
    SET_DBC_ReadRecord_T(&dbRd, wMPNo, 0x0E, 3, No_from, No_to, 1, dataid);
    iRc = dataCenter_ReadRecordBegin(&dbRd, pData, &len);
    if((iRc == DBC_ERR_SUCCESS)||(iRc == DBC_ERR_BREAK)) 
	{
        pRecord = (DBC_READRECORDBEGIN_RESP_T *)pData;
        currentRecord = pRecord->currentnum;
		
        
        if (pRecord->recordcount < No) 
		{
            goto cleanup;
        }
		
        while (currentRecord < recordsNeeded) 
		{
            memset(pData, 0, 4096);
            if (DBC_ERR_SUCCESS != dataCenter_ReadRecordStep(pRecord->dbhandle, pData, &len)) 
			{
                break;
            }
            currentRecord += pRecord->arrynum;
        }
		
        recordsToSkip = recordsNeeded - (currentRecord - pRecord->arrynum);
        pItem = &pRecord->dataitem;
        
        for (wI = 0; wI < pRecord->arrynum; wI++) 
		{
            if (pItem->datalen > wLen) 
			{
                continue;
            }
			
            if (wI == recordsToSkip) 
			{
                memcpy(pBuf, pItem->databuf, pItem->datalen);
                result = TRUE;
                break;
            }
			
           
            pNext = (uint8 *)(pItem->databuf + pItem->datalen);
            pItem = (DBC_RECORD_RESP_T *)pNext;
        }
		
        dataCenter_ReadRecordEnd((char*)pRecord->dbhandle, NULL, 0);
    }
	
cleanup:
    MemFree(pData);
    return result;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : db_WriteRecordData
//	函数功能 : 往数据库写记录数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年10月6日
//	返 回 值 : 数据中心确认写入成功返回TRUE，否则返回FALSE
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL db_WriteRecordData(uint16 mpno,uint32 dataid,uint32 frztime,uint8 *pBuf,uint16 wlen)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	DBC_INSERTRECORD_T dbIns;
	BOOL bRc;

    CHECKPTR(p_mp,FALSE);
	SET_DBC_InsertRecord_T(&dbIns,mpno,0x0D,dataid,frztime*60,p_mp->cfg.basic.addr.szaddr,wlen,pBuf);
	bRc = dataCenter_InsertRecord(&dbIns,NULL,0);
#ifdef FUNC_DATASHARE
	write_frozen_data(mpno, frztime*60, dataid, pBuf, wlen);
#endif
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : db_WriteNormalData
//	函数功能 : 往数据库写普通数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年10月6日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
int db_WriteNormalData(uint16 mpno,uint8 afn,uint32 dataid,uint8 *pBuf,uint16 wlen)
{
	DBC_WRITEDATA_T dbWr;
	DBC_WRITEDATA_RESP_T dbResp;
	SET_DBC_WriteData_T(&dbWr,mpno,afn,dataid,wlen,pBuf);
	memset(&dbResp,0,sizeof(dbResp));
	if(!dataCenter_WriteNormalData(&dbWr,(uint8*)&dbResp,sizeof(dbResp)))
		return -1;
	if(dbResp.arrynum && (dbResp.retmsg[0].errmsg!=0))
		return 1;
	return 0;
}

BOOL db_ReadNormalData(uint16 mpno,uint8 afn,uint32 dataid,uint8 *pBuf,uint16 wlen)
{
	DBC_READDATA_T dbRd;
	
	SET_DBC_ReadData_T(&dbRd,mpno,afn,dataid);
	
	return dataCenter_ReadNormalData(&dbRd,pBuf,wlen);
}
///////////////////////////////////////////////////////////////
//数据共享接口
///////////////////////////////////////////////////////////////
#ifdef FUNC_DATASHARE
BOOL db_WriteFrozenData(uint16 mpno,uint32 timestamp,uint32 dataCount,char** dataName,double *dataValue,uint8 frozentype)
{
	DBC_Frozen pFrozen = {0};
	BOOL bRet = FALSE;
	TTime time;
	
	if (!csg_mp_GetGuid(mpno,pFrozen.check,pFrozen.guid))
		return FALSE;
	if (frozentype)
		memcpy(pFrozen.type,"day",sizeof(pFrozen.type));
	else
		memcpy(pFrozen.type,"min",sizeof(pFrozen.type));
	pFrozen.dataCount = dataCount;
	pFrozen.dataName = dataName;
	pFrozen.dataValue = dataValue;
	strncpy(pFrozen.model,"DC_Meter_frozen",sizeof(pFrozen.model)-1);
	Sec2Time(timestamp,&time);
	sprintf(pFrozen.timestamp, "%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", time.wYear, time.Mon, time.Day, time.Hour, time.Min, time.Sec, time.wMSec);
	bRet = dataCenter_setFrozen((HPARA)&pFrozen);
	dataCenter_brdUpdateFrozen((HPARA)&pFrozen);
	return bRet;
}

BOOL db_WriteRealData(uint16 mpno,char** dataName, uint8 datatype,double* value,char **datastring ,int count, uint8 quality,char* time)
{
	DBC_Real realInfo = { 0 };
	BOOL bRet = FALSE;
	TTime tTime;

	if (!csg_mp_GetStaGuid(mpno,NULL,realInfo.guid))
		return FALSE;
	if (mpno)
		strncpy(realInfo.model,"DC_STA",sizeof(realInfo.model)-1);
	else
		strncpy(realInfo.model,"DC_CCO",sizeof(realInfo.model)-1);
	
	realInfo.dataName = dataName;
	if(NULL == value && NULL == datastring)
		return FALSE;
	realInfo.datatype = datatype;
	realInfo.datastring = datastring;
	realInfo.dataValue = value;
	realInfo.dataCount = count;
	realInfo.quality = quality;
	if(NULL == time)
	{
		GetTime(&tTime);
		sprintf(realInfo.timestamp, "%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec);
	}
	else
		strncpy(realInfo.timestamp, time, sizeof(realInfo.timestamp) - 1);
	bRet = dataCenter_setReal((HPARA)&realInfo);
	dataCenter_brdRealdata((HPARA)&realInfo);
	return bRet;
}
#endif

void InitFKData(BOOL bData)
{
	//系统数据初始化
	ResetSysData();
	//初始化测量点数据
	mpResetData();
	//清告警及事件
	ClearFKEvent();
	//清除任务信息
	ClearTaskRunInfo();
	appInfo_dataInit();

	//清楚cache缓存数据
	cache_initData();
	ctrlResetData(bData);
#ifdef PEE_DEEP_APP
	plug_init();
#endif
#ifdef FUNC_TWOWAY_INTERACTION
	//清除主动上报状态字信息
	ClearMpUpEventStatus();
#endif
}

///////////////////////////////////////////////////////////////
//	函 数 名 : InitPara
//	函数功能 : 初始化系统参数
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年5月13日
//	返 回 值 : void
//	参数说明 : uint8 byType 0-所有参数，1-除通信参数的所有参数
///////////////////////////////////////////////////////////////
void InitPara(uint8 byType)
{//参数区初始化
	InitSysParas(byType);
	//初始化测量点参数
	InitMPParas();
	//初始化任务参数
    InitTaskParas(TRUE);
#ifdef FUNC_VPP
	vpp_paramInit();
#endif // FUNC_VPP
}

/**************************************************************
 *	函 数 名 : SaveSysNvRam
 *	函数功能 : 掉电存贮NvRam
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月20日
 *	返 回 值 : void
 *	参数说明 : void
**************************************************************/
void SaveSysNvRam(void)
{
	sysSaveNvRam();
	almSave();
#ifdef FUNC_TWOWAY_INTERACTION
	mpUpEventStatusSave();
#endif
	mpDataNvRam2File();
	ctrlNvRam2File();
    saveSysPara();
	CSGSaveTaskInfo();
	SaveTaskRunInfo(0xFFFF,0);
    ccoInfoSave();
}

TMetEveUpCtrl MetEveUpCtrl;
///////////////////////////////////////////////////////////////
//	函 数 名 : pGetMetEveUpCtrl
//	函数功能 : 获取事件上报控制信息
//	处理过程 :
//	备    注 :
//	作    者 : 张顺
//	时    间 : 2021年09月24日
//	返 回 值 :
//	参数说明 : void
///////////////////////////////////////////////////////////////
TMetEveUpCtrl *pGetMetEveUpCtrl(void)
{
	return &MetEveUpCtrl;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : WriteMetEveBuf
//	函数功能 : 写事件上报内容
//	处理过程 :
//	备    注 :
//	作    者 : 张顺
//	时    间 : 2021年09月24日
//	返 回 值 :
//	参数说明 : wMPNo 测量点号 pData 数据指针 byLen数据长度
///////////////////////////////////////////////////////////////
void WriteMetEveBuf(uint16 wMPNo,uint8 *pData,uint8 byLen)
{
TMetEveUpCtrl *pMetEveUpCtrl = NULL;
TMetEveUpUnit *pMetEveUpUnit = NULL;

	pMetEveUpCtrl = pGetMetEveUpCtrl();
	if (pMetEveUpCtrl)
	{
		if (pMetEveUpCtrl->byWPtr < MAX_EVENT_UP)
		{
			pMetEveUpUnit = &pMetEveUpCtrl->MetEveUpUnit[pMetEveUpCtrl->byWPtr];
			if (byLen <= sizeof(pMetEveUpUnit->Buf))
			{
				memcpy(pMetEveUpUnit->Buf,pData,byLen);
				pMetEveUpUnit->byLen = byLen;
				pMetEveUpUnit->wMPNo = wMPNo;
				pMetEveUpCtrl->byWPtr ++;
			}
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : IsHaveEveUp
//	函数功能 : 是否有新事件上报
//	处理过程 :
//	备    注 :
//	作    者 : 张顺
//	时    间 : 2021年09月24日
//	返 回 值 : BOOL
//	参数说明 : void
///////////////////////////////////////////////////////////////
BOOL IsHaveEveUp(void)
{
TMetEveUpCtrl *pMetEveUpCtrl = NULL;
BOOL bRc;

	bRc = FALSE;
	pMetEveUpCtrl = pGetMetEveUpCtrl();
	if (pMetEveUpCtrl)
	{
		if (pMetEveUpCtrl->byRPtr >= pMetEveUpCtrl->byWPtr)
		{
			pMetEveUpCtrl->byRPtr = 0;
			pMetEveUpCtrl->byWPtr = 0;
		}

		if (pMetEveUpCtrl->byWPtr > pMetEveUpCtrl->byRPtr)
			bRc = TRUE;
	}
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : pGetMetEveUpUnit
//	函数功能 : 获取待上报事件单元
//	处理过程 :
//	备    注 :
//	作    者 : 张顺
//	时    间 : 2021年09月24日
//	返 回 值 :
//	参数说明 : void
///////////////////////////////////////////////////////////////
TMetEveUpUnit *pGetMetEveUpUnit(void)
{
TMetEveUpCtrl *pMetEveUpCtrl = NULL;
TMetEveUpUnit *pMetEveUpUnit = NULL;

	pMetEveUpCtrl = pGetMetEveUpCtrl();
	if (pMetEveUpCtrl)
	{
		pMetEveUpUnit = &pMetEveUpCtrl->MetEveUpUnit[pMetEveUpCtrl->byRPtr%MAX_EVENT_UP];
		pMetEveUpCtrl->byRPtr ++;
	}
	return pMetEveUpUnit;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : SystemReset
//	函数功能 : 系统复位
//	处理过程 :
//	备    注 :
//	作    者 : 吴成谱
//	时    间 : 2004年2月3日
//	返 回 值 : void
//	参数说明 : char *Msg  复位原因
///////////////////////////////////////////////////////////////
void SystemReset(char *Msg)
{
	sys_AddSta(1,1);
	SaveSysNvRam();

	appman_emergency("shutdown","shutdown");

	os_Sleep(1000);
#if(MOS_LINUX)
	system("sync");
#endif
	os_Sleep(1000);

	app_Trace(Msg);
#if EN_ZLOG
	Log_Lib_fini();
#endif
#if(MOS_LINUX)
	system("reboot");
#endif
}

