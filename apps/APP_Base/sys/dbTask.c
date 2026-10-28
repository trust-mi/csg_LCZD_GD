///////////////////////////////////////////////////////////////
//	文 件 名 : dbTask.c
//	文件功能 :
//	作    者 :
//	创建时间 :
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "app_base.h"
#include "SdataCenter.h"
#include "Sappmanager.h"
#include "transproxy.h"
#include "./Ctrl/northFunc.h"
#include "./CSGRouter/router.h"
#include "./CSG2019/CSG2019.h"
#ifdef FUNC_LVTS
#include "Smeter.h"
#endif
#define MTID_YX			101				//遥信采集
#define MTID_USER	    111
#define MTID_CHK        112

TCsgUpTaskList *g_pCsgUpTasksList;

#define SECS_JUDGE		60
extern void ctrlFreshDataDaemon(void);
extern void CtrlDaemon(void);
extern void GetRatedCurVol(uint16 wMPNo,int32 *pNV,uint32 * pNA);
extern void DefTaskCheck(BOOL bInit);
extern void ctrlSaveData(void);
extern void UpDateAlm(TCsgAlm *pAlm);
extern void secAuth_check(void);
extern void proxy_timeout(void);
extern void AuxVolDaemon(void);
extern void LoadDbaseReal(void);
#ifdef FUNC_DATASHARE
extern void checkDBPdDev(void);
#endif
extern BOOL mpTime_checkOverFlag(uint16 mpno);
extern BOOL mpTime_getDiff(uint16 mpno,int32 *diffTime);
#ifdef FUNC_CURDROP
extern void curDrop_daemon(void);
#endif
static BOOL gbFreshTdSta=FALSE;

#ifdef FUNC_LVTS
extern FZSta FzStatus;
extern BOOL cllMeter_GetPortSumInfo(uint8 *pOutData,uint16 wMaxLen);
extern void change_Fz_meterParam(void);
#endif

typedef struct
{
	uint8	byAppNo;
}TDbase;

/*************************************任务主动上报*************************************/
//初始化上报缓冲区
void InitCsgUpTaskCtrl(void)
{
	g_pCsgUpTasksList = MemAlloc(sizeof(TCsgUpTaskList));
}

//注册用户
int32 acquire_csgUpTask_user(uint32 userId)
{
	TCsgUpTaskList *pTaskCtrl=g_pCsgUpTasksList;
	int32 i;

	if(NULL != pTaskCtrl)
    {
		for(i=0;i<MAX_UPTASK_USERS;i++)
		{
			if(userId
				&&(pTaskCtrl->userId[i] == userId)
				&&(pTaskCtrl->userFlag[i] == 0)
				)
			{
				pTaskCtrl->userFlag[i] = 1;
				return i;
			}
		}
		for(i=0;i<MAX_UPTASK_USERS;i++)
		{
			if((pTaskCtrl->userFlag[i] == 0)
				&& (pTaskCtrl->userId[i] == 0))
			{
				pTaskCtrl->userFlag[i] = 1;
				pTaskCtrl->userId[i] = userId;
				pTaskCtrl->rPtr[i]=pTaskCtrl->wPtr;
				return i;
			}
		}
		for(i=0;i<MAX_UPTASK_USERS;i++)
		{
			if(pTaskCtrl->userFlag[i] == 0)
			{
				pTaskCtrl->userFlag[i] = 1;
				pTaskCtrl->userId[i] = userId;
				pTaskCtrl->rPtr[i]=pTaskCtrl->wPtr;
				return i;
			}
		}
	}
    return -1;
}

//获取当前用户待上报个数
uint16 GetUpCsgTaskNum(int32 userNo)
{//当前需要上报的任务个数
	TCsgUpTaskList *pTaskCtrl=g_pCsgUpTasksList;
	uint16 num=0;

	if((userNo >= 0)&&(NULL != pTaskCtrl))
		num	= (uint16)(pTaskCtrl->wPtr - pTaskCtrl->rPtr[userNo]);
	return num;
}

//用户读指针++
void IncCsgTaskPtr(int32 userNo)
{
	TCsgUpTaskList *pTaskCtrl=g_pCsgUpTasksList;

	if((userNo >= 0)&&(NULL != pTaskCtrl))
	{
		if(pTaskCtrl->wPtr != pTaskCtrl->rPtr[userNo])
		{
			pTaskCtrl->rPtr[userNo]++;
			pTaskCtrl->rPtr[userNo]%=MAX_TASKLIST_NUM;
		}
	}
}

//读取当前需要上报的任务信息
BOOL ReadNewCsgUpTask(int32 userNo,TTaskListInfo *pInfo)
{
	TCsgUpTaskList *pTaskCtrl=g_pCsgUpTasksList;

	if((userNo >= 0)&&(NULL != pTaskCtrl))
	{
		if(pTaskCtrl->wPtr != pTaskCtrl->rPtr[userNo])
		{
			memcpy(pInfo,&pTaskCtrl->taskList[pTaskCtrl->rPtr[userNo]],sizeof(TTaskListInfo));
			return TRUE;
		}
	}
	return FALSE;
}
#if 0
//检查任务是否需要上报
static BOOL _uptask_start(uint8 type,uint8 taskno,uint8 unitType,uint8 interval,uint32 baseTime,uint32 dwCheckTime,uint32 *pdwStartTime)
{
	TCsgUpTaskList *pTaskCtrl=g_pCsgUpTasksList;
	uint32 baseInter = 0;
	uint32 starTime=0;

	if(type > 2)
		return FALSE;
	if(interval == 0)
		return FALSE;
	if(unitType == 3)
	{//月
		TTime tTime,tTime2,tTime3;

		Sec2Time(dwCheckTime,&tTime);
		Sec2Time(pTaskCtrl->exeTime[type][taskno],&tTime2);
		if((tTime.Mon+tTime.wYear*12) == (tTime2.Mon+tTime2.wYear*12))
		{
			Sec2Time(baseTime,&tTime3);
			//判断基准时间是否满足要求
			if((tTime.Day*24*3600+tTime.Hour*3600+tTime.Min*60+tTime.Sec) <
				(tTime3.Day*24*3600+tTime3.Hour*3600+tTime3.Min*60+tTime3.Sec))
			return FALSE;
		}
		tTime.Day	= 1;
		tTime.Hour	= 0;
		tTime.Min	= 0;
		tTime.Sec	= 0;
		*pdwStartTime	= Time2Sec(&tTime);
		return TRUE;
	}
	else
	{
		if(unitType == 0)
			baseInter = interval*60;
		else if(unitType == 1)
			baseInter = interval*60*60;
		else if(unitType == 2)
			baseInter = interval*24*60*60;
		else
			return FALSE;
		starTime = baseTime/baseInter*baseInter+((dwCheckTime-baseTime)/baseInter)*baseInter;
		if(pTaskCtrl->exeTime[type][taskno] != starTime)
		{
			*pdwStartTime = starTime;
			return TRUE;
		}
	}
	return FALSE;
}

//任务检查
static void _csgUpTaskStartDaemon(void)
{//由外部
	TTask_Para taskPara;
	TTaskListInfo tkInfo={0};
	TCsgUpTaskList *pTaskCtrl=g_pCsgUpTasksList;
	uint32 dwStartTime,dwBaseTime,dwCheckTime;
	uint8 i,j;
	TTime tTime;

	if(NULL == pTaskCtrl)
		return;
	dwCheckTime = GetSec();
	//检索普通和中继任务
	for (j=0;j<2;j++)
	{
		for(i=1;i<=0xFE;i++)
		{
			if(!csgtask_get_info(COMMTASK+j,i,(uint8 *)&taskPara,sizeof(taskPara)))
				continue;
			if(!taskPara.CommTaskPara.byIsValid)
				continue;
			if(taskPara.CommTaskPara.byUpPeriod == 0)
				continue;//0标识不上报
			CSG_DTToTimeYDMHm(&taskPara.CommTaskPara.upBaseTime,&tTime,TD12);
			dwBaseTime = Time2Sec(&tTime);
			if(dwBaseTime > dwCheckTime)
				continue;
			if(_uptask_start(j,i,taskPara.CommTaskPara.byUpPeriodUnit,taskPara.CommTaskPara.byUpPeriod,dwBaseTime,dwCheckTime,&dwStartTime))
			{
				pTaskCtrl->exeTime[j][i-1]	= dwStartTime;
				tkInfo.sTime	= dwStartTime;
				tkInfo.taskNo	= (uint8)(i);
				tkInfo.type		= COMMTASK+j;
				memcpy(&pTaskCtrl->taskList[pTaskCtrl->wPtr],&tkInfo,sizeof(TTaskListInfo));
				pTaskCtrl->wPtr++;
				pTaskCtrl->wPtr%=MAX_TASKLIST_NUM;
			}
		}
	}
}
#endif
/*************************************广播任务*************************************/
//更新广播校时参数
static uint8 _make_64507_broadCast(BOOL bBroad,uint8 *addr,int diff,TTime *tTime,uint8 *pBuf)
{
	uint8 len = 0,crc;
	TTime bcTime;
	uint32 broadTime;

	//组报头
	pBuf[len++] = 0x68;
	if(!bBroad)
		memcpy(&pBuf[len],addr,6);
	else
		memset(&pBuf[len],0x99,6);
	len+=6;
	pBuf[len++] = 0x68;
	pBuf[len++] = 0x08;	//控制字
	pBuf[len++] = 0x06;	//长度

	if(tTime == NULL)
		broadTime = GetSec();
	else
		broadTime = Time2Sec(tTime);
	if(diff)
		broadTime+=diff;
	Sec2Time(broadTime,&bcTime);
	pBuf[len++] = Bin2Bcd(bcTime.Sec)+0x33;
	pBuf[len++] = Bin2Bcd(bcTime.Min)+0x33;
	pBuf[len++] = Bin2Bcd(bcTime.Hour)+0x33;
	pBuf[len++] = Bin2Bcd(bcTime.Day)+0x33;
	pBuf[len++] = Bin2Bcd(bcTime.Mon)+0x33;
	pBuf[len++] = (uint8)(Bin2Bcd((uint8)(bcTime.wYear-2000))+0x33);
	crc = CheckSum(pBuf,len);
	pBuf[len++] = crc;
	pBuf[len++] = 0x16;
	return len;
}

//此函数处理上报
static BOOL _broadcast_deal(BOOL bBroad,uint16 mpno,int diff,TTime *tTime,BOOL bPrec)
{
	TProxyInfo proxy;
	uint32 hash;
	uint8 buf[32];
	uint8 timeOut=0;

	memset(&proxy,0,sizeof(TProxyInfo));
	proxy.hData = buf;
//	app_Trace("broadcast %d mpno %d diff %d",bBroad,mpno,diff);
	if (bBroad)
		timeOut = 1;
	if(!proxy_mpParam(mpno,&proxy,timeOut,200))//超时时间暂定为3秒，与采集保持一致
		return TRUE;
	if(proxy.protocol == 1)
		proxy.len = _make_64507_broadCast(bBroad,proxy.addr,diff,tTime,buf);
	else
		return TRUE;

	proxy.taskWord = 0x80;
	if((bPrec)&&((proxy.port == 0x1F)||(proxy.port == 0x20)))
	{
		cco_precisetime_enable(proxy.hData,proxy.len,tTime);
		return TRUE;
	}
	else
	{
		if(PROXY_ERR_SUCCESS == proxy_send(&proxy,&hash))
		{//广播不回复，直接删除
			proxy_distory(hash);
			return TRUE;
		}
	}

	return FALSE;
}

//处理实时校时
static BOOL _broadcast_real(TBTReal *pReal)
{
	if(pReal->mpno != 0xFFFF)
	{//点对点
		return _broadcast_deal(FALSE,pReal->mpno,pReal->error,NULL,FALSE);
	}
	else
	{//广播方式：1、轮训所有测点，选择不一样的端口，串口参数
		pReal->dealmp = csg_mp_getDiffmp(pReal->dealmp);
		if(pReal->dealmp != 0xFFFF)
		{
			if(_broadcast_deal(TRUE,pReal->dealmp,pReal->error,NULL,FALSE))
				pReal->dealmp++;
			return FALSE;
		}
		else
			return TRUE;
	}
}

static BOOL _broadcast_broad(TBTBroad *pBroad)
{//广播校时
	pBroad->dealmp = csg_mp_getDiffmp(pBroad->dealmp);
	if(pBroad->dealmp != 0xFFFF)
	{
		if(_broadcast_deal(TRUE,pBroad->dealmp,pBroad->error,NULL,FALSE))
			pBroad->dealmp++;
		return FALSE;
	}
	else
		return TRUE;
}

//精准校时
static BOOL _broadcast_precise(TBTPrecise *pRec)
{
	uint32 diff = (uint32)(GetMSecs() - pRec->setTime)/1000;

	if(pRec->mpno != 0xFFFF)
	{//点对点
		return _broadcast_deal(FALSE,pRec->mpno,diff,&pRec->tTime,TRUE);
	}
	else
	{//广播方式：1、轮训所有测点，选择不一样的端口，串口参数
		pRec->dealmp = csg_mp_getDiffmp(pRec->dealmp);
		if(pRec->dealmp != 0xFFFF)
		{
			if(_broadcast_deal(TRUE,pRec->dealmp,diff,&pRec->tTime,TRUE))
				pRec->dealmp++;
			return FALSE;
		}
		else
			return TRUE;
	}
}

static uint16 _broad_getOverTimeMp(uint16 mpno)
{
	uint16 i;

	for (i=mpno;i<CSG_MAX_MP_NUM;i++)
	{
		if(csg_mp_IsPublic(i)&&csg_mp_IsValid(i))
		{
			if(mpTime_checkOverFlag(i))
				return i;
		}
	}
	return 0xFFFF;
}

//主站对时
static BOOL _broadcast_mainTime(TMSetTime *pRec)
{
	int32 diffTime;
	TTime tTime;
				
	GetTime(&tTime);
	if(pRec->type == 0)
	{//先广播
		pRec->dealmp = csg_mp_getDiffmp(pRec->dealmp);
		if(pRec->dealmp != 0xFFFF)
		{
			_broadcast_deal(TRUE,pRec->dealmp,0,&tTime,FALSE);
			pRec->dealmp++;
		}
		else
		{
			pRec->type = 1;
			pRec->dealmp = 1;
			pRec->step = 0;
		}
		return FALSE;
	}
	else
	{
		if ((uint32)(GetSec() - pRec->dealTime) < 5)
			return FALSE;
		if(pRec->step == 0)
		{
			pRec->dealmp = _broad_getOverTimeMp(pRec->dealmp);
			if(pRec->dealmp != 0xFFFF)
			{
				mpTime_getDiff(pRec->dealmp,&diffTime);
				if(diffTime > 0)
					diffTime -= 5*60;
				else 
					diffTime += 5*60;
				_broadcast_deal(FALSE,pRec->dealmp,diffTime,&tTime,FALSE);
				pRec->dealTime = GetSec();
			}
			else
				return TRUE;
			pRec->step++;
		}
		else
		{
			TTime metTime;
			uint32 metSec;
			uint32 nowTime = GetSec();
			uint32 hash;
			int iRc;
			BOOL bRc = FALSE;

			if(csg_mp_IsValid(pRec->dealmp))
			{
				iRc = north_send(pRec->dealmp,0x0400010C,0,NULL,0,&hash);
				if(iRc == 0)
				{
					TNorthInfo northInfo;
					
					make_ctrl_info(&northInfo,NORTH_TYPE_NORMAL,pRec->dealmp,0);
					iRc = north_revc(&northInfo,hash,5,(HPARA)&metTime);
					if(iRc == 0)
					{
						mpTime_getDiff(pRec->dealmp,&diffTime);
						metSec = Time2Sec(&metTime);
						if(diffTime > 0)
						{//表快
							if((uint32)(metSec - nowTime) <= (uint32)(diffTime - 5*60))
								bRc = TRUE;
						}
						else
						{
							if((uint32)(nowTime - metSec) <= (uint32)(abs(diffTime) - 5*60))
								bRc = TRUE;
						}
						if(bRc)
						{//产生告警
							//TO DO 告警扩展未提供
						}
						mpWriteMeterData(pRec->dealmp,6,metSec);
					}
				}
			}
			pRec->step = 0;
			pRec->dealmp++;
		}
	}
	return FALSE;
}

//分段广播校时
static void _broadcast_subsec(TBTSubData *pSub)
{
	TBTSubsec subsec;
	uint32 nowTime,sTime,eTime,delay=0;
	int32 diffTime;

	if(!sys_broadcastSub(&subsec))
		return;
	if(subsec.blockFlag == 0)
		return ;
	nowTime = GetSec();
	sTime = Time2Sec(&subsec.sTime);
	eTime = Time2Sec(&subsec.eTime);
	if((nowTime < sTime)||(nowTime > eTime))
	{//时间未到，或者超出广播时间
		return;
	}
	//查过次数
	if(pSub->county >= subsec.blockCount)
		return;
	//广播间隔
	if((uint32)(nowTime - pSub->lastBroad) > (uint32)(subsec.blockBroadInter*60))
	{
		if(pSub->county%2)
			diffTime = -(subsec.blockInter*(pSub->county/2)*60);
		else
			diffTime = (subsec.blockInter*(pSub->county/2)*60);
		pSub->dealmp = csg_mp_getDiffmp(pSub->dealmp);
		if(pSub->dealmp != 0xFFFF)
		{
			if(dport_getDelay(pSub->dealmp,&delay))
				delay /= 2;
			diffTime+=delay;
			app_Trace("broad diff sec %d ",diffTime);
			if(_broadcast_deal(TRUE,pSub->dealmp,diffTime,NULL,FALSE))	//延时暂定为1秒
				pSub->dealmp++;
		}
		else
		{
			pSub->dealmp = 0;
			pSub->lastBroad = nowTime;
			pSub->county++;
			app_Trace("broad time count %d",pSub->county);
		}
	}
	return;
}

//广播任务
static void _broadcastDaemon(void)
{
	TSysData *p = pGetSysData();
	TBroadTime *pBroad = &p->broadTime;

	if(pBroad->type&(1<<BROADCAST_TYPE_REAL))
	{//实时对时
		if(_broadcast_real(&pBroad->real))
			pBroad->type&=~(1<<BROADCAST_TYPE_REAL);
	}

	if(pBroad->type&(1<<BROADCAST_TYPE_BROAD))
	{//广播对时
		if(_broadcast_broad(&pBroad->broad))
		{
			pBroad->type&=~(1<<BROADCAST_TYPE_BROAD);
		}
	}

	if(pBroad->type&(1<<BROADCAST_TYPE_PRECISE))
	{//精确对时
		if(_broadcast_precise(&pBroad->precise))
			pBroad->type&=~(1<<BROADCAST_TYPE_PRECISE);
	}

	if(pBroad->type&(1<<BROADCAST_TYPE_SETTIME))
	{
		if(_broadcast_mainTime(&pBroad->mainTime))
			pBroad->type&=~(1<<BROADCAST_TYPE_SETTIME);
	}
	
	//分段对时
	_broadcast_subsec(&pBroad->subsec);
}


//判断时间有效性
void dealMetDiffTime(uint32 sendTime,uint32 revTime,uint32 metTime,uint32 *diffTime,uint8 *valid)
{
	uint32 dwDelay=0,diffTmp;
	TTime T1,T2,T3;
	
	if(!sys_downCommTime(&dwDelay))
		dwDelay = 30;
	if(dwDelay == 0)
		dwDelay = 30;
	Sec2Time(sendTime,&T1);
	Sec2Time(revTime,&T2);
	Sec2Time(metTime,&T3);
	diffTmp = (uint32)(revTime - sendTime)/2;
	if(diffTmp <= dwDelay)
		*valid = 0;//0：有效，1：无效
	else
		*valid = 1;
	*diffTime = abs(revTime-metTime-diffTmp);
}

//获取时间
BOOL getMetDiffTime(uint16 mpno,uint32 *sendTime,uint32 *revTime,uint32 *metTime)
{
	TTime tTime;
	uint32 hash;
	int iRc;
	
	if((mpno == 0)||(NULL == sendTime)||(NULL == revTime)||(NULL == metTime))
		return FALSE;
	if(!csg_mp_IsValid(mpno))
		return FALSE;
	memset(&tTime,0,sizeof(tTime));
	//发送时间
	*sendTime = GetSec();
	//召读时间
	iRc = north_send(mpno,0x0400010C,0,NULL,0,&hash);
	if(iRc == 0)
	{
		TNorthInfo northInfo;
		
		make_ctrl_info(&northInfo,NORTH_TYPE_NORMAL,mpno,0);
		iRc = north_revc(&northInfo,hash,5,(HPARA)&tTime);
		if(iRc == 0)
		{
			*revTime = GetSec();
			*metTime = Time2Sec(&tTime);
			//更新通道延时
			dport_freshDelay(mpno,(uint32)(*revTime - *sendTime));
			return TRUE;
		}
	}
	return FALSE;
}


//定时刷新数据
static void _dataFresh(void)
{//定时数据刷新
	sysFreshDaemon();
	sysEventDaemon();
	ctrlFreshDataDaemon();
	ctrlSaveData();
	mpFreshDataDaemon();
	_broadcastDaemon();
	AuxVolDaemon();
#ifdef FUNC_CURDROP
	curDrop_daemon();
#endif // FUNC_CURDROP
}

static BOOL _is_otherDay(uint8 type)
{
	TSysData *p=pGetSysData();
	TTime tTime;

	if(type == 0)
	{
		if(p->dwLastDSTM != (GetSec()/60/1440)*1440)
			return TRUE;
	}
	else
	{
		GetTime(&tTime);
		tTime.Mon--;
		if(tTime.Mon == 0)
		{
			tTime.Mon	= 12;
			tTime.wYear--;
		}
		if(p->dwLastMSTM != MDW((uint8)(tTime.wYear%100),tTime.Mon,0,0))
			return TRUE;
	}
	return FALSE;
}

//刷新停电数据
static void _fresh_tdTime(uint32 stopTime)
{
	TSysData *p = pGetSysData();
	TTime tTime,sTime,dTime;

//	app_Trace("system start td day %d mon %d",p->DData.Sta[6],p->MData.Sta[6]);
	GetTime(&tTime);
	Min2Time(stopTime,&sTime);
	if(Time2Min(&tTime) < stopTime)
		return;
	if((tTime.wYear*12+tTime.Mon) == (sTime.wYear*12+sTime.Mon))
	{//在同一个月
		if(tTime.Day == sTime.Day)
		{//在同一天
			p->DData.Sta[6] += Time2Min(&tTime)-Time2Min(&sTime);
		}
		else
		{
			if(_is_otherDay(0))
			{
				p->DData.Sta[6] += 1440 - stopTime%1440;
				gbFreshTdSta = TRUE;
			}
			else
				p->DData.Sta[6] = Time2Min(&tTime)%1440;
		}
		p->MData.Sta[6] += (uint32)(Time2Min(&tTime)-stopTime);
	}
	else
	{
		memcpy(&dTime,&sTime,sizeof(TTime));

		//日
		if(_is_otherDay(0))
		{
			p->DData.Sta[6] += 1440 - stopTime%1440;
		}
		else
		{
			p->DData.Sta[6] = Time2Min(&tTime)%1440;
		}

		//月
		dTime.Day = 1;
		dTime.Hour = 0;
		dTime.Min = 0;
		dTime.Sec = 0;
		dTime.Mon++;
		if(dTime.Mon > 12)
		{
			dTime.wYear++;
			dTime.Mon=1;
		}
		if(_is_otherDay(1))
			p->MData.Sta[6] += (uint32)(Time2Min(&dTime)-Time2Min(&sTime));
		else
			p->MData.Sta[6] = (tTime.Day-1)*1440+tTime.Hour*60+tTime.Min;
		gbFreshTdSta = TRUE;
	}
//	app_Trace("system end td day %d mon %d",p->DData.Sta[6],p->MData.Sta[6]);
	if(p->DData.Sta[6] > 1440)
		p->DData.Sta[6] = 1440;
	memcpy(&dTime,&sTime,sizeof(TTime));
	//月
	dTime.Day = 1;
	dTime.Hour = 0;
	dTime.Min = 0;
	dTime.Mon++;
	if(dTime.Mon>12)
	{
		dTime.wYear++;
		dTime.Mon=1;
	}
	Min2Time((Time2Min(&dTime)-1),&dTime);
	if(p->MData.Sta[6] > (uint32)dTime.Day*1440)
		p->MData.Sta[6] = dTime.Day*1440;
}

static void _current_tdTime(void)
{//当前周期停电数据
	TSysData *p = pGetSysData();
	uint32 stopTime = p->dwStopTime/60;
	TTime tTime,sTime,dTime;
	//uint32 mDiff=0,dDiff=0;

	if(!gbFreshTdSta)
		return;
	gbFreshTdSta = FALSE;
	GetTime(&tTime);
	Min2Time(stopTime,&sTime);
	if(Time2Min(&tTime) < stopTime)
		return;
	if((tTime.wYear*12+tTime.Mon) == (sTime.wYear*12+sTime.Mon))
	{//在同一个月
		if(tTime.Day != sTime.Day)
			p->DData.Sta[6] = Time2Min(&tTime)%1440;
	}
	else
	{
		memcpy(&dTime,&sTime,sizeof(TTime));

		//日
		p->DData.Sta[6] = Time2Min(&tTime)%1440;

		//月
		dTime.Day = 1;
		dTime.Hour = 0;
		dTime.Min = 0;
		dTime.Sec = 0;
		dTime.Mon++;
		if(dTime.Mon>12)
		{
			dTime.wYear++;
			dTime.Mon=1;
		}
		p->MData.Sta[6] = (tTime.Day-1)*1440+tTime.Hour*60+tTime.Min;
	}
//	app_Trace("system add td day %d mon %d",p->DData.Sta[6],p->MData.Sta[6]);
	SaveSysNvRam();
#if(MOS_LINUX)
	system("sync");
#endif
}

static void _dataSave(void)
{
	static uint32 dwOldTime=0;

	if(dwOldTime != gVars.dwRunTime)
	{//1分钟分钟进一次
		dwOldTime	= gVars.dwRunTime;
		//存贮终端本身设备数据
		sys_SaveAI(dwOldTime);
		//存贮测量点数据
		mpSaveData(dwOldTime);
		//不存当前数据
		_current_tdTime();
		//更新NVRAM
	}
}

#define TD_SHARK_COUNT	10
//贵州要求：在增加辅助电源的情况下， 通过判断交流采样电压数据确定是否停电
static void _check_power(void)
{
//	static BOOL bMainPwr=FALSE;
	static uint8 acFlag = 0xFF;
	static uint32 lastTime=0;
	static uint8 freshStep = 0;//0-刷新数据 1-刷新完成 2-停电 3-上电
	static uint8 AcCnt = 0;
	static uint8 DcCnt = 0;
	TSysData *p = pGetSysData();
	TCsgCfg *pSysCfg=pGetCsgCfg();
	BOOL bACFlag = TRUE;
	uint32	nowTime=GetSec();

	if((freshStep == 0)||(_is_otherDay(0)))
	{//刷新停电时间
		if(p->dwStopTime)
		{
			if(p->dwStartTime <= p->dwStopTime)
				_fresh_tdTime(p->dwStopTime/60);
		}
		if(freshStep == 0)
			freshStep = 1;
	}
	if(lastTime==0)
		lastTime = nowTime;
	if(IsACSupply())
	{//交流电生效
		int32 ratedV=gVars.ACSCfg.wStdVolt;
		int32 value,maxU=0;
		uint8 i,flag=0;

		DcCnt = 0;
		if(acFlag != 0x5A)
		{
			AcCnt += 1;
			if (AcCnt < TD_SHARK_COUNT)
				return;

			AcCnt = 0;
			acFlag = 0x5A;
			appman_emergency("poweron","poweron");
		}

		if (acFlag == 0x5A)
		{
			for(i=0;i<3;i++)
			{
				if(mpReadAI(0,i,&value))
				{//获取电压
					maxU = max(maxU,value);
					flag = 1;
				}
			}
			if(ratedV == 0)
				ratedV = 2200;
			if(flag == 1)
			{//电压数据有效
				if(maxU >= (int32)(ratedV*6)/10)
				{//主电源有效
#if(MUSER != MAR_GUI_ZHOU)
//					bMainPwr = TRUE;
#endif
				}
				else
					bACFlag = FALSE;
			}
		}
	}
	else
	{
		AcCnt = 0;
		if(acFlag != 0xA5)
		{
			DcCnt += 1;
			if (DcCnt < TD_SHARK_COUNT)
				return;
			DcCnt = 0;
			acFlag = 0xA5;
			appman_emergency("poweroff","poweroff");
		}
		if (acFlag == 0xA5)
		{
			bACFlag = FALSE;
			//主备都掉，重新刷新状态
//			bMainPwr = FALSE;
		}
	}
	if(bACFlag)
	{//上电
		if(pSysCfg->byACDCFlag != 0x5A)
		{
			if((uint32)(nowTime-lastTime) >= (SECS_JUDGE))
			{
				pSysCfg->byACDCFlag = 0x5A;
				p->dwStartTime	= GetSec()-(SECS_JUDGE);
				mpCSGWriteAlmARD2(0,0x34,p->dwStartTime,1);
				SaveSysNvRam();
				app_Trace("power on....");
				#if(!MOS_MSVC)
				sync();
				#endif
				if(freshStep == 2)
				{
					freshStep = 3;
					if(p->dwStopTime)
					{
						_fresh_tdTime((p->dwStopTime+SECS_JUDGE)/60);
					}
				}
			}
		}
		else
		{
			lastTime = nowTime;
		//	app_Trace("sd-------------");
		}
	}
	else
	{//停电
		if(pSysCfg->byACDCFlag != 0xA5)
		{
			if((uint32)(nowTime-lastTime) >= (SECS_JUDGE))
			{
				pSysCfg->byACDCFlag		= 0xA5;
				p->dwStopTime	= (uint32)(GetSec()-(SECS_JUDGE));
				if(p->dwStartTime > p->dwStopTime)//预防对时
					p->dwStartTime = p->dwStopTime;
				gVars.OldRunTime.dwTime	= p->dwStopTime;
				sys_AddSta(7,1);
				mpCSGWriteAlmARD2(0,0x33,p->dwStopTime,1);
				SaveSysNvRam();
				//再次刷新紧急事件，预防数据丢失
				appman_emergency("poweroff","poweroff");
				app_Trace("power off....");
				#if(!MOS_MSVC)
				sync();
				#endif
				freshStep = 2;
			}
		}
		else
		{
			lastTime = nowTime;
		//	app_Trace("td-------------");
		}
	}
}

static uint8 DataBuf[2048];
void notifyDaemon(void)
{
	uint16 wI;
	TDbase *pDbase;
	DBC_UPDATEINF_T tNotifyInfo;

	pDbase = (TDbase *)os_GethApp();
	for (wI=0;wI<512;wI++)
	{//512需要获取当前可用数量，或者下面处理，预防套圈  todo
		if (userGetNotifyInfo(pDbase->byAppNo,&tNotifyInfo))
		{
			if (tNotifyInfo.afn == 0x13)
			{
				uint32 dwTime,dwTimeEnd;
				TCsgAlm *pCsgAlm;
				TTime tSTime;
				TTime tETime;

				GetTime(&tETime);
				dwTime = Time2Sec(&tETime);
				dwTimeEnd = dwTime + 1;
				dwTime /= 86400;
				dwTime *= 86400;
				Sec2Time(dwTime,&tSTime);
                Sec2Time(dwTimeEnd,&tETime);
				if (csgReadAlm(tNotifyInfo.metid,tNotifyInfo.dataid,&tSTime,&tETime,Order_Rev,DataBuf,sizeof(DataBuf),NULL))
				{
					pCsgAlm = (TCsgAlm *)DataBuf;
					UpDateAlm(pCsgAlm);
				}
			}
			else if (tNotifyInfo.dataid == 0x040005FF)//状态字
			{
				LoadDbaseReal();
			}
//			else if (tNotifyInfo.afn == 0x0E)
//			{
//				Trace("Notify Event");
//			}
//			else
//				Trace("Notify:%02X",tNotifyInfo.afn);
		}
		else
			break;
	}
}

static void _check_ac_mp(void)
{
	BOOL bRc;
	CSG_METER_T *p_mp;


	bRc = TRUE;
	p_mp = pGetMeter(0);
	if (p_mp)
	{
		if (p_mp->cfg.basic.nvalid == 1)
		{
			if (p_mp->cfg.basic.ncategory == 5)
				bRc = FALSE;
		}
	}
	if (bRc)
		InitMPParas();
}

#ifdef FUNC_LVTS
static void checkFzStatus()//检索分支状态
{
	CLL_PORTSUM_T presp;
	uint8 i;
    const uint16 mask_branch1 = 0x001F;  // bit0~4  // 定义每个分支对应的 Fzmp_valid 掩码（仅操作低12位）
    const uint16 mask_branch2 = 0x0060;  // bit5~6
    const uint16 mask_branch3 = 0x0F80;  // bit7~1

	memset(&presp,0,sizeof(CLL_PORTSUM_T));
	cllMeter_GetPortSumInfo((uint8*)&presp,sizeof(CLL_PORTSUM_T));
	
	if(presp.portnum == 0)
		return;
	else
		FzStatus.lasttime = GetSec();

	// ----- 先清除所有分支相关位 -----
    FzStatus.Fzmp_valid &= ~(mask_branch1 | mask_branch2 | mask_branch3);

	for(i=0; i<presp.portnum; i++)
	{
		if(presp.chginfo[i].portid == 0x34)
		{//本体分支
			if(presp.chginfo[i].state == e_cll_state_online)//分支在线
			{
				FzStatus.Fzmp_valid |= mask_branch1; //对应地址有效
			}
			else if(presp.chginfo[i].state == e_cll_state_offline)
			{
				FzStatus.Fzmp_valid &= ~mask_branch1; //对应地址无效
			}
		}
		else if(presp.chginfo[i].portid == 0x36)
		{//扩展坞分支1
			if(presp.chginfo[i].state == e_cll_state_online)
			{
				FzStatus.Fzmp_valid |= mask_branch2;
			}
			else if(presp.chginfo[i].state == e_cll_state_offline)
			{
				FzStatus.Fzmp_valid &= ~mask_branch2;
			}
		}
		else if(presp.chginfo[i].portid == 0x37)
		{//扩展坞分支2
			if(presp.chginfo[i].state == e_cll_state_online)
			{
				FzStatus.Fzmp_valid |= mask_branch3;
			}
			else if(presp.chginfo[i].state == e_cll_state_offline)
			{
				FzStatus.Fzmp_valid &= ~mask_branch3;
			}
		}
	}
	return;
}
#endif

static void _OnTimeOut(uint32 dwTimerID)
{
	if(dwTimerID == MTID_YX)
	{
		//上报消息处理
		notifyDaemon();
	}
	else if(dwTimerID == MTID_USER)
	{
		secAuth_check();
		//代理超时检查
		proxy_timeout();
		//任务处理
//		_csgUpTaskStartDaemon();
		//电源监控
		_check_power();
		//交采测量点检查
		_check_ac_mp();
		//定时存贮监控
		//if(pSysCfg->byACDCFlag == 0x5A)
		if(IsACSupply())
		{
			//数据刷新
			_dataFresh();
			_dataSave();
		}
#ifdef FUNC_DATASHARE
		checkDBPdDev();
#endif
#ifdef FUNC_LVTS
		if((GetSec() - FzStatus.lasttime) > 60)
		{
			checkFzStatus();//一分钟查询一次端口信息
			change_Fz_meterParam();//更新测量点状态
		}
#endif
	}
	else if(dwTimerID == MTID_CHK)
	{
		static uint32 last_check_time = 0;
		DefTaskCheck(FALSE);
		/* 防错检查 */
		if(gVars.byParaInitIng)
		{
			if(last_check_time == 0)
				last_check_time = GetSec();
			else if((uint32)(GetSec() - last_check_time) >= 60)
			{
				gVars.byParaInitIng = 0;
				last_check_time = 0;
			}
		}
	}
	gVars.dwRunTime = GetSec()/60;
}

static BOOL InitSetSubscribe(void)
{//订阅数据中心事件
	DBC_SETSUBSCRIBE_T para;
	uint8 num=0,classNum=0;

	memset(&para,0,sizeof(DBC_SETSUBSCRIBE_T));
	para.params[num].idclass[classNum++] = 1;				//para
	para.params[num].idclass[classNum++] = 2;				//para
	para.params[num].idclass[classNum++] = 3;				//para
	para.params[num].idclass[classNum++] = 4;				//para
	para.params[num].idclass[classNum++] = 5;				//para
	para.params[num].idclass[classNum++] = 20;				//real （T7）交采现很少写实时数据到数据中心(状态字)
	para.params[num].idclass[classNum++] = 30;				//real 交采现很少写实时数据到数据中心(状态字实现)
	para.params[num].idclass[classNum++] = 53;				//task
	para.params[num].metid = 0;
	para.params[num].classnum = classNum;
	num++;

	classNum = 0;
	para.params[num].idclass[classNum ++] = 51;				//alarm
	para.params[num].idclass[classNum ++] = 52;				//event
	para.params[num].metid = 0xFFFF;
	para.params[num].classnum = classNum;
	num++;
	para.num = num;

	return dataCenter_SetSubscribe(&para,NULL,0);
}

static BOOL _Init(HPARA hArg)
{
	TDbase *pDbase;

	gbFreshTdSta = FALSE;
	InitCsgUpTaskCtrl();
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_OnTimeOut);
	os_SetTimer(MTID_USER,1000);
	os_SetTimer(MTID_YX,100);
	os_SetTimer(MTID_CHK,30000);
	pDbase = (TDbase *)os_GethApp();
	if (InitSetSubscribe())
		pDbase->byAppNo = acquire_DBC_user((uint32)(size_t)_OnTimeOut);
	return TRUE;
}

void TK_Dbase(HPARA hArg)
{
    StdTaskEntry(_Init,hArg,sizeof(TDbase));
}
