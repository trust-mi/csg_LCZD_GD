///////////////////////////////////////////////////////////////
//	文 件 名 :task698.c
//	文件功能 :任务操作
//	作    者 : 蒋剑跃
//	创建时间 : 2019年9月11日
//	项目名称 ：APP_FK
//	操作系统 :
//	备    注 :
//	1、当工程配置为上行任务（比如stAmr或puAmr）时，须在App中定时调用UpTaskStartDaemon 来更新任务启动列表
//	历史记录： :
// 2021.10.4 加入上行任务启动列表
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "userdb.h"
OOP_TASK_T *gpTask698=NULL;
TUpTasksCtrl *g_pUpTasksCtrl;
void InitTask698(uint16 wTaskNum)
{
uint32 dwNum=0,dwMax;
uint16 wJ,i;

	if(wTaskNum)
	{
		gpTask698	= MemAlloc(wTaskNum*sizeof(OOP_TASK_T));
		dwMax		= gdw698_get_storage_num(0x60120200);
		if(dwMax == 0)
			os_Sleep(1000);
		for(i=0;i<3;i++)
		{//任务配置参数
			dwNum	= 0;
			dwMax		= gdw698_get_storage_num(0x60120200);
			for (wJ=1; (wJ<=wTaskNum)&&(dwNum<dwMax); wJ++)
			{
				if (DB_Read_Normal(wJ, 0x60120200, &gpTask698[wJ-1],sizeof(OOP_TASK_T)))
				{
					if ((gpTask698[wJ-1].id >= 1) && (gpTask698[wJ-1].id <= MAX_698TASK_NUM))
					{
						dwNum += 1;
					}
					else
						gpTask698[wJ-1].id	= 0;
				}
				else
					gpTask698[wJ-1].id	= 0;
			}
			if(dwNum == dwMax)
				break;
			Trace("init%d tasks[%d]_real[%d]",i,dwMax,dwNum);
			os_Sleep(1000);	
		}		
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : taskCfgFreshDaemon
//	函数功能 : 任务配置刷新监控
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年7月30日
//	返 回 值 : void
//	参数说明 : TDBFreshInfo *pOadInfo
///////////////////////////////////////////////////////////////
void taskCfgFreshDaemon(TDBFreshInfo *pOadInfo)
{//
OOP_TASK_T tkcfg;
uint32 size;

	if(pOadInfo->oad == 0x60120200)
	{
		DB_Delete_Normal(pOadInfo->devNo, 0x60340200);//任务监控数据
		if(pOadInfo->devNo == 0xFFFF)
		{
			if(NULL != gpTask698)
			{
				size = MAX_698TASK_NUM*sizeof(OOP_TASK_T);
				memset(gpTask698,0, size);
			}
			return;
		}
		if((uint16)(pOadInfo->devNo-1) < MAX_698TASK_NUM)
		{
			if (DB_Read_Normal(pOadInfo->devNo, 0x60120200, &tkcfg, sizeof(OOP_TASK_T)))
				memcpy(&gpTask698[pOadInfo->devNo-1],&tkcfg,sizeof(OOP_TASK_T));
			else
				memset(&gpTask698[pOadInfo->devNo-1],0,sizeof(OOP_TASK_T));
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_set_task_cfg
//	函数功能 : 设置任务参数
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月11日
//	返 回 值 : void
//	参数说明 : uint8 byTaskID,
//				TOad60130200 *ptkcfg
///////////////////////////////////////////////////////////////
BOOL sys_set_task_cfg(uint8 byTaskID,OOP_TASK_T *ptkcfg)
{
	return DB_Write_Normal(ptkcfg->id, 0x60120200, ptkcfg, sizeof(OOP_TASK_T));
}

BOOL sys_get_task_cfg(uint8 byTaskID,OOP_TASK_T *ptkcfg)
{
	if((uint16)(byTaskID-1) < MAX_698TASK_NUM)
	{
		if(gpTask698[byTaskID-1].id == byTaskID)
		{
			memcpy(ptkcfg,&gpTask698[byTaskID-1],sizeof(OOP_TASK_T));
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_del_task_cfg
//	函数功能 : 删除指定任务
//	处理过程 :
//	备    注 : byTaskID为0，删除全部任务
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月11日
//	返 回 值 : void
//	参数说明 : uint8 byTaskID
///////////////////////////////////////////////////////////////
void sys_del_task_cfg(uint8 byTaskID)
{
	if(NULL == gpTask698)
		return;
	if (byTaskID == 0)
	{
		DB_Delete_Normal(0xFFFF, 0x60120200);
	}
	else
		DB_Delete_Normal(byTaskID, 0x60120200);
}

void set_task_status(uint8 byTaskID,uint8 task_status)
{
OOP_TASK_T tkCfg={0};

	DB_Read_Normal(byTaskID, 0x60120200,&tkCfg,sizeof(OOP_TASK_T));
	if(tkCfg.id==byTaskID)
	{
		tkCfg.state	= task_status;
		DB_Write_Normal(byTaskID, 0x60120200, &tkCfg, sizeof(OOP_TASK_T));	
	}
}

uint16 get_taskcfg_num(uint8 byMask)
{
	return (uint16)gdw698_get_storage_num(0x60120200);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : *pGet698NoTaskCfg
//	函数功能 : 获得内存中第x号任务配置
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年11月8日
//	返 回 值 : TOad60130200
//	参数说明 : uint8 byNo
///////////////////////////////////////////////////////////////
OOP_TASK_T *pGet698NoTaskCfg(uint8 byTaskID)
{
	if((uint16)(byTaskID-1)<MAX_698TASK_NUM)
	{
		if(gpTask698[byTaskID-1].id == byTaskID)
			return &gpTask698[byTaskID-1];
	}
	return NULL;
}

void InitUpTaskCtrl(void)
{
	g_pUpTasksCtrl	= MemAlloc(sizeof(TUpTasksCtrl));
}

static BOOL _uptask_start(uint8 task_no,uint32 dwCheckTime,uint32 *pdwStartTime)
{/** @brief 判断启动条件	*/
OOP_TASK_T *pCfg=pGet698NoTaskCfg(task_no);
TUpTasksCtrl *pTaskCtrl=g_pUpTasksCtrl;
uint32 dwInterval,delay;
uint32 dwStartTime,dwI,dwTime;
uint32 dwBeginTime,dwEndTime;
TTime tTime,tTime2;
TSUp698Para *pSUp698Para=pGetSUp698Para();
OOP_PLAN_REPORT_T *pSch=NULL;

	if((NULL == pCfg)||(NULL == pTaskCtrl) || (NULL == pSUp698Para))
		return FALSE;
	//判断任务有效性
	if(pCfg->state != 1)
		return FALSE;
	dwInterval	= TI2Secs(&pCfg->acqFreq);
	if(dwInterval==0)
		dwInterval = 3600;
	delay	= TI2Secs(&pCfg->acqDelay);
	if(delay == 0xFFFFFFFF)
		return FALSE;
	//防止未抄完就上报
	if(((GetUserType() == MAR_JI_LIN) || (GetUserType() == MAR_TIAN_JIN)) && (dwInterval >= 60) && (dwInterval <= 3600) && (0 == delay))
	{
		uint32 dwMin = dwInterval / 60;
		uint8 byByte = (uint8)(dwMin / 8);
		if(byByte < 8)
		{
			//判断是否报当前周期
			if(pSUp698Para->UpOffset[byByte] & (1 << (dwMin & 0x07)))
			{
				if((dwInterval >= 60) && (dwInterval < 300))
					delay = 10;
				else if((dwInterval >= 300) && (dwInterval < 900))
					delay = 120;
				else if((dwInterval >= 900) && (dwInterval < 1800))
					delay = 180;
				else if(dwInterval >= 1800)
					delay = 300;
			}
		}
	}
	else if(delay<45 && dwInterval==60) 
		delay=45;
	//判断时段是否该任务启动
	DATETIME_S_Time(&pCfg->startTime, &tTime, TD12);
	dwBeginTime = Time2Sec(&tTime);
	DATETIME_S_Time(&pCfg->endTime, &tTime, TD12);
	dwEndTime = Time2Sec(&tTime);
	if(!((dwCheckTime >= (dwBeginTime+delay))
		&&(dwCheckTime < dwEndTime)))
		return FALSE;
	if(dwInterval == 0xFFFFFFFF)
	{//月间隔
		Sec2Time(dwCheckTime,&tTime);
		Sec2Time(pTaskCtrl->exeTime[task_no-1],&tTime2);
		if((tTime.Mon+tTime.wYear*12) == (tTime2.Mon+tTime2.wYear*12))
		{//已经执行过了
			return FALSE;
		}
		else if(pTaskCtrl->exeTime[task_no-1] != 0)
		{//初始默认执行一次任务
			if((uint32)(((tTime.Day-1)*1440+tTime.Hour*60+tTime.Min)*60+tTime.Sec) < delay)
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
		dwStartTime  = dwBeginTime/dwInterval*dwInterval+((dwCheckTime-dwBeginTime-delay)/dwInterval)*dwInterval;		
	}
	if(pTaskCtrl->exeTime[task_no-1] == dwStartTime)
		return FALSE;	
	//检查是否在任务1启动时间
	dwTime	= (dwCheckTime/60)%1440;
	for(dwI=0;(dwI<pCfg->workPeriod.nNum)&&(dwI<OOP_MAX_WORKPERIOD);dwI++)
	{
		if((dwTime >= (uint32)(pCfg->workPeriod.period[dwI].startHour*60 + pCfg->workPeriod.period[dwI].startMin))
			 &&(dwTime < (uint32)(pCfg->workPeriod.period[dwI].endHour*60 + pCfg->workPeriod.period[dwI].endMin)))
			break;
	}
	//if((dwI>=pCfg->workPeriod.nNum)||(dwI >= OOP_MAX_WORKPERIOD))
	//	return FALSE;
	*pdwStartTime	= dwStartTime;
	if(GetUserType() == MAR_AN_HUI)
	{
		pSch	= pGetReportSch(pCfg->planID);
		if(NULL == pSch)
			return FALSE;
		if(pSch->data.choice==0)
			return TRUE;
		if(pSch->data.record.tRSD.choice==7 || pSch->data.record.tRSD.choice==10)
		{//用户类型
			uint16 wNo = 1,i;
			TMetCfg_Base Cfg;
			for(wNo=1;wNo<=MAX_MP_NUM;wNo++)
			{
				if(!MP_IsValid(wNo))
					continue;
				if(sys_GetMPCfg(wNo,&Cfg))
				{
					if(pSch->data.record.tRSD.sel10.ms.choice==2)
					{
						for(i=0;i<pSch->data.record.tRSD.sel10.ms.mst.size;i++)
						{
							if(Cfg.byUserType == pSch->data.record.tRSD.sel10.ms.mst.type[i])
								return TRUE;
						}
					}
					else if(pSch->data.record.tRSD.sel7.ms.choice==2)
					{
						for(i=0;i<pSch->data.record.tRSD.sel7.ms.mst.size;i++)
						{
							if(Cfg.byUserType == pSch->data.record.tRSD.sel7.ms.mst.type[i])
								return TRUE;
						}
					}
					else
						return TRUE;
				}
			}
			if(wNo>MAX_MP_NUM)
				return FALSE;
		}
	}
	return TRUE;
}

void UpTaskStartDaemon(uint32 dwCheckTime)
{//由外部
OOP_TASK_T *pTaskCfg;
TUpTaskInfo tkInfo={0};
TUpTasksCtrl *pTaskCtrl=g_pUpTasksCtrl;
uint32 dwStartTime,dwTime;
uint16 wI,wInterval;

	if(NULL == pTaskCtrl)
		return;
	for(wI=1;wI<=MAX_698TASK_NUM;wI++)
	{
		pTaskCfg	= pGet698NoTaskCfg((uint8)wI);
		if(NULL == pTaskCfg)
			continue;
		if(pTaskCfg->planType != TT_REPORT)
			continue;
		if(_uptask_start((uint8)(wI),dwCheckTime,&dwStartTime))
		{
			pTaskCtrl->exeTime[wI-1]	= dwStartTime;
			wInterval	= TI2Mins(&pTaskCfg->acqFreq);
			if(((wInterval %1440) == 0)&&wInterval)
			{
				dwTime	= ((dwCheckTime/60)%1440);				
				if((dwTime >= 1438)||(dwTime < TI2Mins(&pTaskCfg->acqDelay)))
					continue;
			}
			tkInfo.dwTime	= dwStartTime;
			tkInfo.taskNo	= (uint8)(wI);
			if(wInterval == 0)
				wInterval	= 15;
			tkInfo.dwInterval= wInterval*60;			
			if(wInterval == 0xFFFF)
				tkInfo.dwPrio	= (uint32)((pTaskCfg->priority<<16)+1999);//相同优先级下,采集周期越短的任务先执行
			else
				tkInfo.dwPrio	= (uint32)((pTaskCfg->priority<<16)+(uint16)wInterval);//相同优先级下,采集周期越短的任务先执行
			memcpy(&pTaskCtrl->tasklist[pTaskCtrl->byWPtr],&tkInfo,sizeof(TUpTaskInfo));
			pTaskCtrl->byWPtr++;
		}
	}
}

int32 acquire_UpTask_user(uint32 user_critical)
{
TUpTasksCtrl *pTaskCtrl=g_pUpTasksCtrl;
int32 i;

	if(NULL != pTaskCtrl)
    {
		for(i=0;i<MAX_UPTASK_USERS;i++)
		{
			if(user_critical
				&&(pTaskCtrl->user_critical[i] == user_critical)
				&&(pTaskCtrl->user_flag[i] == 0)
				)
			{
				pTaskCtrl->user_flag[i] = 1;
				return i;
			}
		}
		for(i=0;i<MAX_UPTASK_USERS;i++)
		{
			if((pTaskCtrl->user_flag[i] == 0)
				&& (pTaskCtrl->user_critical[i] == 0))
			{
				pTaskCtrl->user_flag[i] = 1;
				pTaskCtrl->user_critical[i] = user_critical;
				pTaskCtrl->r_pos[i] = pTaskCtrl->byWPtr;
				return i;
			}
		}
		for(i=0;i<MAX_UPTASK_USERS;i++)
		{
			if(pTaskCtrl->user_flag[i] == 0)
			{
				pTaskCtrl->user_flag[i] = 1;
				pTaskCtrl->user_critical[i] = user_critical;
				pTaskCtrl->r_pos[i] = pTaskCtrl->byWPtr;
				return i;
			}
		}
	}
    return -1;
}

uint8 GetUpTaskNum(int32 userNo)
{//当前需要上报的任务个数
TUpTasksCtrl *pTaskCtrl=g_pUpTasksCtrl;
uint8 byNum=0;

	if((userNo >= 0)&&(NULL != pTaskCtrl))
	{
		byNum	= (uint8)(pTaskCtrl->byWPtr - pTaskCtrl->r_pos[userNo]);
	}
	return byNum;
}

void IncTaskPtr(int32 userNo)
{
TUpTasksCtrl *pTaskCtrl=g_pUpTasksCtrl;

	if((userNo >= 0)&&(NULL != pTaskCtrl))
	{
		if(pTaskCtrl->byWPtr != pTaskCtrl->r_pos[userNo])
			pTaskCtrl->r_pos[userNo]++;
	}
}

BOOL ReadNewUpTask(int32 userNo,TUpTaskInfo *pInfo)
{
TUpTasksCtrl *pTaskCtrl=g_pUpTasksCtrl;

	if((userNo >= 0)&&(NULL != pTaskCtrl))
	{
		if(pTaskCtrl->byWPtr != pTaskCtrl->r_pos[userNo])
		{
			memcpy(pInfo,&pTaskCtrl->tasklist[pTaskCtrl->r_pos[userNo]],sizeof(TUpTaskInfo));
			return TRUE;
		}
	}
	return FALSE;
}
