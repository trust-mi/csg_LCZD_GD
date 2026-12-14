///////////////////////////////////////////////////////////////
//	文 件 名 : taskCSGReal.c
//	文件功能 : 任务数据接口
//	作    者 : jiangjy
//	创建时间 : 2015年5月8日
//	项目名称 : Apps
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "transproxy.h"
#include "../../../CSG2019/CSG2019.h"
#include "SdataCenter.h"

#define MTID_FWD_USER       131

typedef struct _TCSGTaskInfo{
	uint32	dwLastUpTime;			//上次上送时间
	uint32	dwLastCjTime;			//上次采集时间
	uint32	dwExeNum;				//已执行次数
}TCSGTaskInfo;

typedef struct _TCSGTasksInfo{
	uint32	dwImagicB;
	TCSGTaskInfo GTasks[2][CSG_MAX_TASK_NO];
	TCSGTaskInfo FwdTasks[2][CSG_MAX_TASK_NO];
	TCSGTaskInfo MpTasks[2][CSG_MAX_TASK_NO];
	uint32	dwImagicE;
}TCSGTasksInfo;

static TCSGTasksInfo *gpCSGTaskCtrl;
static void InitFwdCjTask(void);
extern BOOL csgtask_get_info(TASK_PARA_TYPE tpType,uint8 byTaskNo,uint8* pPara,uint32 size);

BOOL InitCSGTaskData(void)
{
uint32 dwFileLen=sizeof(TCSGTasksInfo);
TFileRead FR;
TFileInfo FI;
char szName[120]={0};

	GetFileFullName(FILE_TSKDATA,szName);
	//启动中继采集任务
	InitFwdCjTask();
	gpCSGTaskCtrl	= MemAlloc(sizeof(TCSGTasksInfo));
	if((gpCSGTaskCtrl->dwImagicB == IMAGIC_START) && (gpCSGTaskCtrl->dwImagicE == IMAGIC_END))
		return TRUE;
	if(!FileGetInfo(szName,&FI))
	{
		CreateFixed(szName,dwFileLen);
		memset(gpCSGTaskCtrl,0,sizeof(TCSGTasksInfo));
		return FALSE;
	}
	FR.iszName	= szName;
	FR.idwOffset= 0;
	FR.idwBufLen= min(FI.FileLen,sizeof(TCSGTasksInfo));
	FR.ipvBuf	= gpCSGTaskCtrl;
	FileRead(&FR);
	if(FI.FileLen != dwFileLen)
		CreateFixed(szName,dwFileLen);
	return TRUE;
}

void CSGSaveTaskInfo(void)
{//掉电或复位存贮
	uint32 dwFileLen=sizeof(TCSGTasksInfo);
	TFileWrite FW;
	char szName[120]={0};

	GetFileFullName(FILE_TSKDATA,szName);
	gpCSGTaskCtrl->dwImagicB = IMAGIC_START;
	gpCSGTaskCtrl->dwImagicE = IMAGIC_END;
	FW.iszName	= szName;
	FW.idwOffset= 0;
	FW.idwBufLen= dwFileLen;
	FW.ipvBuf	= gpCSGTaskCtrl;
	FileWrite(&FW);
}

void InitCSGTaskCtrl(void)
{
	if(gpCSGTaskCtrl)
		memset(gpCSGTaskCtrl,0,sizeof(TCSGTasksInfo));
	CSGSaveTaskInfo();
}

static uint8 getTaskPortIndex(void)
{
	uint8 portno = (uint8)GetPortNo();

    if(portno == 12)
	{
		return 1;
	}
	return 0;
}

static BOOL fwd_task_start(TCSG_RelayTaskPara *pCfg,uint8 byTaskNo,uint32 dwCheckTime,uint32 *pdwStartTime)
{//判断中继任务是否需要执行
	uint16 wInterval,delay=1;
	uint32 dwStartTime;
	TTime sTime;
    uint32 tk_startTime;

	wInterval	= Period2Mins(pCfg->bySamplePeriodUnit,pCfg->bySamplePeriod);
    CSG_DTToTimeYDMHm(&pCfg->sampleBaseTime,&sTime,TD12);
	//判断时段是否该任务启动
	tk_startTime = Time2Min(&sTime);
	if(!(dwCheckTime >= Time2Min(&sTime)))
		return FALSE;

	if(wInterval == 0xFFFF)
	{//月间隔
		TTime tTime,tTime2;
		Min2Time(dwCheckTime,&tTime);
		Min2Time(gpCSGTaskCtrl->FwdTasks[0][byTaskNo].dwLastCjTime,&tTime2);
		if((tTime.Mon+tTime.wYear*12) == (tTime2.Mon+tTime2.wYear*12))
		{
			return FALSE;
		}
		else
		{
			if(gpCSGTaskCtrl->FwdTasks[0][byTaskNo].dwLastCjTime != 0)
			{//初始默认执行一次任务
				if(((tTime.Day-1)*1440+tTime.Hour*60+tTime.Min) < delay)
					return FALSE;
			}
		}
		tTime.Day	= 1;
		tTime.Hour	= 0;
		tTime.Min	= 0;
		tTime.Sec	= 0;
		dwStartTime	= Time2Min(&tTime);
		*pdwStartTime	= dwStartTime;
		return TRUE;
	}
	else
	{
		dwStartTime	= (tk_startTime/wInterval)*wInterval+((dwCheckTime-tk_startTime)/wInterval)*wInterval;
	}
	if(gpCSGTaskCtrl->FwdTasks[0][byTaskNo].dwLastCjTime == dwStartTime)
	{
		return FALSE;
	}
	*pdwStartTime	= dwStartTime;
	return TRUE;
}

static BOOL FwdCjDamon(uint8 byNo)
{//中继采集
TTask_Para TaskPara;
TProxyInfo proxy;
HPARA hData=NULL;
uint16 len;
uint32 hash;
uint32 dwTaskTime=0;
uint8 byIndex = 0,res;
uint8 aux[6]={0};

	if( !csgtask_get_info(RELAYTASK,byNo,TaskPara.TaskBuf,sizeof(TaskPara.TaskBuf)) )
		return FALSE;
	if( !TaskPara.RealyTaskPara.byIsValid )
		return FALSE;
	if(TaskPara.RealyTaskPara.wExeCnt
		&& (gpCSGTaskCtrl->FwdTasks[byIndex][byNo].dwExeNum >= TaskPara.RealyTaskPara.wExeCnt))
		return FALSE;
	if( !fwd_task_start(&TaskPara.RealyTaskPara,byNo,gVars.dwRunTime,&dwTaskTime) )
		return FALSE;
	gpCSGTaskCtrl->FwdTasks[byIndex][byNo].dwLastCjTime = dwTaskTime;
	if(TaskPara.RealyTaskPara.wExeCnt)
		gpCSGTaskCtrl->FwdTasks[byIndex][byNo].dwExeNum ++;
	memset(&proxy,0,sizeof(TProxyInfo));
	//端口参数
	proxy.param.databit = TaskPara.RealyTaskPara.byDataBits;
	proxy.param.bps = (uint32)(TaskPara.RealyTaskPara.byBudNum*300);
	if(proxy.param.bps == 0)
		proxy.param.bps	= 2400;
	if(TaskPara.RealyTaskPara.byCsType == 1)
		proxy.param.parity = 'E';
	else if(TaskPara.RealyTaskPara.byCsType == 2)
		proxy.param.parity = 'O';
	else
		proxy.param.parity = 'N';
	if(TaskPara.RealyTaskPara.byCsType == 2)
		proxy.param.stopbit  = 2;
	else
		proxy.param.stopbit  = 1;
	proxy.param.timeout_ms = 100;//字符超时100ms
	proxy.param.max_byte = 300;

	//协议配置
	proxy.timeOut = TaskPara.RealyTaskPara.byTimeout;
	if(proxy.timeOut == 0)
		proxy.timeOut = 3;
	proxy.taskWord = 0x80;
	proxy.port = TaskPara.RealyTaskPara.byPortNum;
	proxy.len = TaskPara.RealyTaskPara.byRMessageLen;
	proxy.hData = &TaskPara.RealyTaskPara.byContent;
	if(proxy_send(&proxy,&hash) == PROXY_ERR_SUCCESS)
	{
		res = proxy_revc(hash,&hData,&len,proxy.timeOut+1);
		if(res == PROXY_ERR_SUCCESS)
		{
			if(len)
			{
				DBC_INSERTRECORD_T dbIns;
				SET_DBC_InsertRecord_T(&dbIns,byNo,0x12,(uint32)(0xE0000401+byNo-1),dwTaskTime*60,aux,len,hData);
				dataCenter_InsertRecord(&dbIns,NULL,0);
			}
		}
		proxy_distory(hash);
	}
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : taskCSGReadFwd
//	函数功能 : 读历史中继数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年5月8日
//	返 回 值 : BOOL
//	参数说明 : TTime *pTime,
//				uint8 byTaskNo,
//				uint8 *pBuf,
//				uint8 *pbyLen
///////////////////////////////////////////////////////////////
BOOL taskCSGReadFwd(TTime *pTime,uint8 byTaskNo,uint8 *pBuf,uint8 *pbyLen)
{
	DBC_READRECORDBEGIN_T dbRd;
	uint32 time_from,time_to;
	uint32 dataid = (uint32)(0xE0000401+byTaskNo-1);
	uint8 Buffer[512]={0};
	uint16 len = sizeof(Buffer);
	uint8 iRc;
	
	time_from = Time2Sec(pTime);
	time_to   = time_from + 60;
	
	SET_DBC_ReadRecord_T(&dbRd,byTaskNo,0x12,2,time_from,time_to,0,dataid);
	
	iRc = dataCenter_ReadRecordBegin(&dbRd,Buffer,&len);
	if((iRc == DBC_ERR_SUCCESS)||(iRc == DBC_ERR_BREAK))
	{
		DBC_READRECORDBEGIN_RESP_T *pRecord = (DBC_READRECORDBEGIN_RESP_T *)Buffer;
		dataCenter_ReadRecordEnd(pRecord->dbhandle,NULL,0);
		if(pRecord->dataitem.datalen)
		{
			*pbyLen = min(pRecord->dataitem.datalen,256);
			memcpy(pBuf,pRecord->dataitem.databuf,*pbyLen);
			return TRUE;
		}
	}
	return FALSE;
}

void taskCSGWriteUpTime(uint8 byTaskNo,uint8 byType,uint32 dwTime)
{
	uint8 byNo=byTaskNo;
	uint8 byIndex;

	if(byNo == 0)
		return;
	byNo -= 1;
	byIndex = getTaskPortIndex();

	if(byType == 0)//普通任务
		gpCSGTaskCtrl->GTasks[byIndex][byNo].dwLastUpTime = dwTime;
	else if(byType == 1)//中继任务
		gpCSGTaskCtrl->FwdTasks[byIndex][byNo].dwLastUpTime	= dwTime;
	else//表端任务
		gpCSGTaskCtrl->MpTasks[byIndex][byNo].dwLastUpTime = dwTime;
}

void taskCSGReadUpTime(uint8 byTaskNo,uint8 byType,uint32 *pdwTime)
{
	uint8 byNo=byTaskNo;
	uint8 byIndex;

	if(byNo == 0)
		return;
	byNo -= 1;
	byIndex = getTaskPortIndex();
	if(byType == 0)														//普通任务
	{
		*pdwTime = gpCSGTaskCtrl->GTasks[byIndex][byNo].dwLastUpTime;
	}
	else if(byType == 1)												//中继任务
	{
		*pdwTime = gpCSGTaskCtrl->FwdTasks[byIndex][byNo].dwLastUpTime;
	}
	else																//表端任务
		*pdwTime = gpCSGTaskCtrl->MpTasks[byIndex][byNo].dwLastUpTime;
}

uint32 getCommTaskUpTime(uint8 byTaskNo,uint8 portIndex)
{//获取普通任务上报时间
	if(byTaskNo == 0)
		return 0;
	byTaskNo -= 1;
    if(portIndex < 2)
		return gpCSGTaskCtrl->GTasks[portIndex][byTaskNo].dwLastUpTime;
	return 0;
}

void TimeInOrder(TTask_Para *pTaskPara,uint8 byTaskNo,uint8 byTaskType,TTime *pSTime,TTime *pETime,TTime *pUpTime)
{
TCSGUpTimeCalc UpCalc;
uint32 dwNowMin = GetSec()/60;
uint32 dwInterval,dwCjInterval;
uint32 dwUpBaseTime,dwSampleBaseTime;
uint16 wUpInterval,wCjInterval;
uint8 byUpUnit,byCjUnit,bySampleRatio;
TTime Time,tSampleBase;
	if(!pTaskPara || !pSTime || !pETime || !pUpTime)
	{
		return;
	}

	switch(byTaskType)
	{
	case 0: /* COMMTASK */
		byUpUnit    = pTaskPara->CommTaskPara.byUpPeriodUnit;
		wUpInterval = pTaskPara->CommTaskPara.byUpPeriod;
		byCjUnit    = pTaskPara->CommTaskPara.bySamplePeriodUnit;
		wCjInterval = pTaskPara->CommTaskPara.bySamplePeriod;
		bySampleRatio = pTaskPara->CommTaskPara.bySampleRatio;
		CSG_DTToTimeYDMHm(&pTaskPara->CommTaskPara.upBaseTime, &Time, TD12);
		CSG_DTToTimeYDMHm(&pTaskPara->CommTaskPara.sampleBaseTime, &tSampleBase, TD12);
		break;
	case 1: /* RELAYTASK */
		byUpUnit    = pTaskPara->RealyTaskPara.byUpPeriodUnit;
		wUpInterval = pTaskPara->RealyTaskPara.byUpPeriod;
		byCjUnit    = pTaskPara->RealyTaskPara.bySamplePeriodUnit;
		wCjInterval = pTaskPara->RealyTaskPara.bySamplePeriod;
		bySampleRatio = pTaskPara->RealyTaskPara.bySampleRatio;
		CSG_DTToTimeYDMHm(&pTaskPara->RealyTaskPara.upBaseTime, &Time, TD12);
		CSG_DTToTimeYDMHm(&pTaskPara->RealyTaskPara.sampleBaseTime, &tSampleBase, TD12);
		break;
	case 2: /* MPTASK */
		byUpUnit    = pTaskPara->MpTaskPara.byUpPeriodUnit;
		wUpInterval = pTaskPara->MpTaskPara.byUpPeriod;
		byCjUnit    = pTaskPara->MpTaskPara.bySamplePeriodUnit;
		wCjInterval = pTaskPara->MpTaskPara.bySamplePeriod;
		bySampleRatio = pTaskPara->MpTaskPara.bySampleRatio;
		CSG_DTToTimeYDMHm(&pTaskPara->MpTaskPara.upBaseTime, &Time, TD12);
		CSG_DTToTimeYDMHm(&pTaskPara->MpTaskPara.sampleBaseTime, &tSampleBase, TD12);
		break;
	default:
		return;
	}
	dwUpBaseTime     = Time2Min(&Time);			//上报基准时间
	dwSampleBaseTime = Time2Min(&tSampleBase);	//采集基准时间

	UpCalc.byUpUnit = byUpUnit;
	UpCalc.byCjUnit = byCjUnit;
	UpCalc.dwUpBaseMin = dwUpBaseTime;
	UpCalc.dwSampleBaseMin = dwSampleBaseTime;
	UpCalc.dwUpIntervalMin = csgPeriodToMinutes(byUpUnit,wUpInterval);
	UpCalc.dwCjIntervalMin = csgPeriodToMinutes(byCjUnit,wCjInterval);
	UpCalc.bySampleRatio = bySampleRatio;
	dwInterval   = UpCalc.dwUpIntervalMin;
	dwCjInterval = UpCalc.dwCjIntervalMin;

	if((dwCjInterval > 0) && (byUpUnit <= 2) && ((dwInterval / dwCjInterval) > 1))
	{//多点采集
		uint32 dwWindowStart, dwWindowEnd, dwUpTime;

		taskCSGReadUpTime(byTaskNo, byTaskType, &dwUpTime);
		dwUpTime /= 60;
		if(dwUpTime == 0)
			dwUpTime = dwUpBaseTime;
		if((uint32)(dwNowMin - dwUpTime) > dwInterval)
			dwUpTime = dwNowMin - dwInterval;
		dwUpTime = csgTimeAlignDown(dwUpTime,dwUpBaseTime,dwInterval);
		
		dwUpTime += dwInterval;
		if(!csgUpTimeReportWindow(dwUpTime,&UpCalc,&dwWindowStart,&dwWindowEnd))
			return;
		Min2Time(dwWindowStart, pSTime);
		Min2Time(dwWindowEnd, pETime);
		Min2Time(dwUpTime, pUpTime);
		return;
	}

	else
	{
		uint32 dwUpTime, dwDataTime, dwMon;
		TTime Time1,tTime;

		if(dwInterval == 0)
			dwInterval = 60;
		taskCSGReadUpTime(byTaskNo, byTaskType, &dwUpTime);
		dwUpTime /= 60;

		if(byUpUnit <= 2)
		{
			if(dwUpTime == 0)											//上1个理论上报时间
			{
				dwUpTime = dwUpBaseTime;
				Min2Time(dwUpTime,pUpTime);
				Min2Time(dwUpTime,pETime);
				Min2Time((uint32)(dwUpTime-dwInterval),pSTime);
			}
			else
			{
				if((uint32)(dwNowMin - dwUpTime) > (uint32)(dwInterval))
					dwUpTime = dwNowMin - dwInterval;
				dwUpTime = (dwUpTime - dwUpBaseTime) / dwInterval * dwInterval + dwUpBaseTime;

				dwDataTime = dwUpTime;
				if(dwUpBaseTime % dwInterval)
					dwDataTime += dwCjInterval;
				else
				{
#ifdef FUNC_MINUTE_CJ
					if((dwInterval == 1) && (byTaskType == 2))
						dwDataTime += dwCjInterval;
#endif
				}
				Min2Time(dwDataTime,pSTime);
				Min2Time((uint32)(dwDataTime+dwInterval),pETime);
				//上报时间
				Min2Time((uint32)(dwUpTime+dwInterval),pUpTime);
			}
		}
		else
		{

			Min2Time(dwUpBaseTime,&tTime);
			Min2Time(dwNowMin,&Time);
			if(dwUpTime == 0)											//当前时间的上1个理论上报时间
			{
				dwMon  = Time.wYear*12+Time.Mon-1-1;
				Min2Time(dwUpBaseTime,&Time1);
				Time1.wYear = (uint16)(dwMon/12);
				Time1.Mon	= (uint8)(dwMon%12+1);
				dwUpTime	= Time2Min(&Time1);
			}
			Min2Time(dwUpTime,&Time1);//上次上报的月份
			dwMon = Time1.wYear*12+Time1.Mon-1;
			if((Time.wYear*12+Time.Mon-1-dwMon) > 1)
				dwMon = (uint32)(Time.wYear*12+Time.Mon-1-1);
			memset(pSTime,0,sizeof(TTime));
			memset(pETime,0,sizeof(TTime));
			memset(pUpTime,0,sizeof(TTime));
			pSTime->Day  = 1;
			pSTime->Mon  = (uint8)(dwMon%12+1);
			pSTime->wYear= (uint16)(dwMon/12);
			dwMon ++;
			pETime->Day  = 1;
			pETime->Mon  = (uint8)(dwMon%12+1);
			pETime->wYear= (uint16)(dwMon/12);

			dwMon += (dwInterval-1);
			pUpTime->Min = tTime.Min;
			pUpTime->Hour= tTime.Hour;
			pUpTime->Day = 1;
			pUpTime->Mon = (uint8)(dwMon%12+1);
			pUpTime->wYear=(uint16)(dwMon/12);
		}
	}
}

//判断台区识别结果上报任务
BOOL IsAreaTask(uint32 DIArray[],uint8 DICnt)
{
	uint8 byI;

	for (byI=0;byI<DICnt;byI++)											//任务号
	{
		if ((DIArray[byI] == 0xE1800034)||(DIArray[byI] == 0xE1800035))	//本台区识别结果
		{
			return TRUE;
		}
	}
	return FALSE;
}

#ifdef FUNC_VPP
BOOL IsVppTask(uint32 DIArray[],uint8 DICnt)
{
	uint8 byI;
	
	for (byI=0;byI<DICnt;byI++)											
	{
		if ((DIArray[byI] == 0x022502FF)
			||(DIArray[byI] == 0x022503FF)
			||(DIArray[byI] == 0x022507FF))	
		{
			return TRUE;
		}
	}
	return FALSE;
}
#endif

void taskCSGFwdCjDaemon(void)
{
	static uint8 fwdIndex = 1;
	uint8 i;
	
	if(gVars.byParaInitIng) //参数初始化过程中，暂停任务调度
		return;
	for(i=fwdIndex;i<=CSG_RELY_TASK_NUM_5;i++)
	{
		if(FwdCjDamon(i))
		{
			fwdIndex++;
			break;
		}
	}
	if((i==0) || (i > CSG_RELY_TASK_NUM_5))
		fwdIndex = 1;
	if((fwdIndex==0) || (fwdIndex > CSG_RELY_TASK_NUM_5))
		fwdIndex = 1;
}

static BOOL _Init(HPARA hArg)
{
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)taskCSGFwdCjDaemon);
	os_SetTimer(MTID_FWD_USER,2000);
	return TRUE;
}

void TK_Fwd(HPARA hArg)
{
    StdTaskEntry(_Init,0, 0);
}

static void InitFwdCjTask(void)
{
	TTKI tki = {0};

	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_Fwd;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "csg_Fwd";
	os_tkInstall(&tki);
}

