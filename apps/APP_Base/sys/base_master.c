///////////////////////////////////////////////////////////////
//	文 件 名 : base_master.c
//	文件功能 : 主动式规约驱动
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "base_master.h"
#include "gy.h"
#include "userdb.h"
#include "./CSG2019/CSG2019.h"
#include "Smeter.h"
#include "SdataCenter.h"
#include "sysData.h"
#include "transproxy.h"
#include "./CSGRouter/router.h"
#include "sysPara.h"
#include "app_base.h"

#define	M_MAX_TXDFM_SIZE		512
#define	M_MAX_RXDFM_SIZE		2048	//(抄表规约中兰吉尔需要的接收空间大)
extern BOOL M645_IsCurveCheckSupported(uint32 originalId);
extern void M645_CheckCurveRange(uint16 mpno,const uint32 *originalIds,uint8 num,const TCurveCheckRange *range,uint8 *valid);
extern int32 acquire_BroadCasts_user(uint32 user_critical);
extern uint8 Tx_M645_07_Read(BOOL bAddPrefix,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf);
extern CSG_METER_T *pGetMeter(uint16 mNo);
extern uint16 csg_GetMPBaud(uint16 mpno);
extern uint8 task_get_priority(TCSGXTaskCfg *pCfg);
extern uint8 task_get_datatype(TCSGXTaskCfg *pCfg);
extern void task_get_csgxxtask_cfg(uint16 wNo,TCSGXTaskCfg *pcfg);
extern BOOL task_is_need_start(HPARA hPort,TCSGXTaskCfg *pCfg,uint32 dwCheckTime,uint32 *pdwStartTime);
extern void WriteSearchMeter(uint8 *pAddr,uint8 byFlag);
extern uint16 sys_afn0c_GetDataIdIndex(uint32 dataid);
extern BOOL SwitchToTask(uint16 taskno,uint32 dwTkTime,TCSGXTaskCfg *pCfg,uint8 *pReal2Frz);
extern void InitCSGTaskCtrl(void);
extern uint32 Search645_07Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
extern uint32 protocol_CsgId2Dlt645Id(uint32 dwID, TRANS_DIR td);
#ifdef PEE_DEEP_APP
void ondeal_plug_event(uint16 datalen,uint8 *pBuf);
#endif

#ifdef FUNC_LVTS
extern FZSta FzStatus;
#endif

static TTASKSCHED* pGetTaskSched(uint8 byType);
static BOOL GetReadyTaskInfo(TMaster *pMaster);
BOOL _GetTaskQueueIndex(TTASKSCHED *pSched,uint16 wTaskNo,uint32 dwTaskTime,uint16 *pIndex);
static BOOL _addr2Channel2(TMaster *pMaster,TSA *psa,uint8 *pbyChannelNo);
uint16 GetTaskId(TMaster *pMaster);

#define MAX_SMETER_RPT_NUM  (48)
typedef struct _TSmeterRxDataCtrl {
	TSmeterReportData dataArry[MAX_SMETER_RPT_NUM];
	uint8 r_pos[MAX_SERIAL_NUM+1];
	uint8 w_pos;
}TSmeterRxDataCtrl;

static TSmeterRxDataCtrl gSmeterRxDataCtrl={0};

static HPARA _PV_SmeterRxCtrl = NULL;

TTaskRunInfoQueue g_TaskRunInfos[MASTER_CJ_TASK_NUM+1] = {0};

#define EN_TRACE_LOG  (NO)

///////////////////////////////////////////////////////////////
//	函 数 名 : calculate_cycle_duration
//	函数功能 : 计算本轮用时
//	处理过程 :
//	备    注 : 必须在本轮采集结束后计算
//	作    者 : LQ
//	时    间 : 2026年3月15日
//	返 回 值 : uint16
//	参数说明 : dwTaskTime 数据时标
//           : last_receive_time 最后一帧时间
///////////////////////////////////////////////////////////////
uint16 calculate_cycle_duration(CycleType_t type,uint32 dwTaskTime,uint32 last_receive_time) 
{
uint32 timestamp = 0;
uint16 duration;
	
    timestamp = dwTaskTime * 60;
    if (last_receive_time > timestamp && timestamp != 0) 
    {
        duration = (uint16)(last_receive_time - timestamp);
		
        if (type == CYCLE_TYPE_1MIN && duration > 60)
        {
            duration = 60;
        } 
        else if (type == CYCLE_TYPE_15MIN && duration > 900) 
        {
            duration = 900;
        }
		else if (type == CYCLE_TYPE_60MIN && duration > 3600) 
        {
            duration = 3600;
        }
        
        return duration;
    }
    
    return 0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : calculate_avg_point_time
//	函数功能 : 计算当前周期测量点平均用时
//	处理过程 :
//	备    注 : 必须在本轮采集结束后计算
//	作    者 : LQ
//	时    间 : 2026年3月15日
//	返 回 值 : uint16
//	参数说明 : cycle_duration 本轮用时
//           : valid_point_num 有效测量点数量
///////////////////////////////////////////////////////////////
uint16 calculate_avg_point_time(CycleType_t type,uint16 cycle_duration,uint16 valid_point_num)
{
uint32 cycle_duration_x10 = 0;
uint32 cycle_avg_time = 0;
	
    if (valid_point_num > 0) 
	{
		cycle_duration_x10 = (uint32)cycle_duration * 10;
		cycle_avg_time = cycle_duration_x10 / valid_point_num;//单点平均值x10存储
        return (uint16)cycle_avg_time;
    }
    
    return 0;
}

static TTaskRunInfoQueue *pGetTaskQueueInfo(uint16 wTaskNo)
{
	return &g_TaskRunInfos[wTaskNo];
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _SetHisTaskStatus
//	函数功能 : 设置任务信息
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年5月25日
//	返 回 值 : uint32
//	参数说明 : uint16 wTaskNo - 任务号
//           : uint32 dwTaskTime - 任务时间
//           : uint32 dwCJTime - 采集完成时间
//           : uint8 byStatus - 任务状态
///////////////////////////////////////////////////////////////
static void _SetHisTaskStatus(TPort *pPort,uint16 wTaskNo,uint32 dwTaskTime,uint32 dwCJTime,uint8 byStatus)
{
TTaskRunInfoQueue *pTaskQ = pGetTaskQueueInfo(wTaskNo);
uint16 i,min_index=0;
uint16 ptno = pPort->wPortNo;

	if(ptno >= PORT_DWN_MAX_NUM)
		return;
	for(i=0; i<TASK_MAX_RETRY_NUM; i++)
	{
		if(pTaskQ->task_cycle[i].frztime == dwTaskTime)
			break;
		if(pTaskQ->task_cycle[min_index].frztime > pTaskQ->task_cycle[i].frztime)
			min_index = i;
	}

	if(i >= TASK_MAX_RETRY_NUM)
	{
        memset(&pTaskQ->task_cycle[min_index],0,sizeof(pTaskQ->task_cycle[min_index]));
		pTaskQ->task_cycle[min_index].frztime = dwTaskTime;
		pTaskQ->task_cycle[min_index].status[ptno] = byStatus;
		pTaskQ->task_cycle[min_index].cjtime[ptno] = dwCJTime;
		pTaskQ->task_cycle[min_index].roundx[ptno] = 0;
	}
	else
	{
		pTaskQ->task_cycle[i].frztime = dwTaskTime;
		pTaskQ->task_cycle[i].status[ptno] = byStatus;
		pTaskQ->task_cycle[i].cjtime[ptno] = dwCJTime;
		pTaskQ->task_cycle[i].roundx[ptno]++;
	}
}

static void _GetHisTaskStatus(uint16 wTaskNo,uint32 dwTime,TTaskStamp *pStamp)
{
TTaskRunInfoQueue *pTaskQ = pGetTaskQueueInfo(wTaskNo);
uint16 i;

	for(i=0; i<TASK_MAX_RETRY_NUM; i++)
	{
		if(pTaskQ->task_cycle[i].frztime == dwTime)
		{
			memcpy(pStamp,&pTaskQ->task_cycle[i],sizeof(TTaskStamp));
			return;
		}
	}
	for(i=0; i<PORT_DWN_MAX_NUM; i++)
	{
		pStamp->status[i] = TASK_EXEC_NULL;
		pStamp->roundx[i] = 0;
		pStamp->cjtime[i] = 0;
	}
	pStamp->frztime= 0;
}

static void _ResetHisTaskRound(TPort *pPort,uint16 wTaskNo,uint32 dwTime)
{
TTaskRunInfoQueue *pTaskQ = pGetTaskQueueInfo(wTaskNo);
uint16 ptno = pPort->wPortNo;
uint16 i;

	if(ptno >= PORT_DWN_MAX_NUM)
		return;

	for(i=0; i<TASK_MAX_RETRY_NUM; i++)
	{
		if(pTaskQ->task_cycle[i].frztime == dwTime)
		{
			pTaskQ->task_cycle[i].roundx[ptno] = 0;
			break;
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _GetTaskRunInfoOffset
//	函数功能 : 获得任务信息存储偏移
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年5月25日
//	返 回 值 : uint32
//	参数说明 : uint16 wTaskNo,uint32 dwTime,uint16 wInterv
///////////////////////////////////////////////////////////////
static uint32 _GetTaskRunInfoOffset(uint16 wTaskNo,uint32 dwTime,uint16 wInterv)
{
	uint32 dwOffset  = 0;
	uint32 dwTaskLen = TASK_MAX_RETRY_NUM*sizeof(TBaseTaskRunInfo);

	if((wTaskNo==0) || (wInterv==0))
		return 0;
	dwOffset = (dwTime/wInterv)%TASK_MAX_RETRY_NUM;
	if(wTaskNo <= TASK_MAX_FIXED_STORAGE_NO)
		return (uint32)((wTaskNo-1)*dwTaskLen + dwOffset*sizeof(TBaseTaskRunInfo));
	else
		return (uint32)(dwOffset*sizeof(TBaseTaskRunInfo));
}

static void _GetTaskFileName(uint16 wTaskNo,char *pFileName)
{//获取指定任务号对应的存储文件名
	char szName[30] = {0};

	if(wTaskNo <= TASK_MAX_FIXED_STORAGE_NO)
		strncpy(szName,FILE_TSKINFO,sizeof(szName)-1);
	else
		DF_sprintf(szName,"task_%03d.inf",wTaskNo);
	GetFileFullName(szName,pFileName);
}

static void _CreateTaskRunFile(uint16 wTaskNo)
{//创建指定任务运行信息文件
	char iszName[120]={0};
	TFileInfo FI;
	uint32 dwTaskLen = TASK_MAX_RETRY_NUM*sizeof(TBaseTaskRunInfo);

    if((wTaskNo > TASK_MAX_FIXED_STORAGE_NO) && (wTaskNo <= MASTER_CJ_TASK_NUM))
	{
        _GetTaskFileName(wTaskNo,iszName);
		if(!FileGetInfo(iszName,&FI))
		{
			CreateFixed(iszName,dwTaskLen);
		}
		else if(FI.FileLen != dwTaskLen)
			CreateFixed(iszName,dwTaskLen);
	}
}

static void _GetTaskRunInfo(uint16 wTaskNo,uint32 dwTime,uint16 wInterv,uint8 *pOutData)
{
	char iszName[120]={0};
	TFileRead FR;
	uint32 dwFileLen= sizeof(TBaseTaskRunInfo);
	uint32 dwOffset = _GetTaskRunInfoOffset(wTaskNo,dwTime,wInterv);

	_GetTaskFileName(wTaskNo,iszName);
	if((wTaskNo > TASK_MAX_FIXED_STORAGE_NO) && !FileIsExist(iszName))
		_CreateTaskRunFile(wTaskNo);

	FR.iszName	= iszName;
	FR.idwOffset= dwOffset;
	FR.ipvBuf	= pOutData;
	FR.idwBufLen= dwFileLen;
	FileRead(&FR);
}

void SaveTaskRunInfo(uint16 wTaskNo,uint32 dwTime)
{
	TFileWrite FW;
	char iszName[120]={0};
	uint32 dwFileLen= sizeof(TBaseTaskRunInfo);
	uint32 dwOffset = 0;
	uint16 i,k,startno,endno;
	TTaskRunInfoQueue *pTaskQ=NULL;

	if(wTaskNo == 0xFFFF)
	{//1、存储内存中所有有效信息
		startno = 0;
		endno   = ArraySize(g_TaskRunInfos);
	}
	else if(wTaskNo <= MASTER_CJ_TASK_NUM)
	{//2、存储指定任务信息
		startno = wTaskNo;
		endno	= wTaskNo+1;
	}
	else return;

	for(i=startno; i<endno; i++)
	{
		pTaskQ = pGetTaskQueueInfo(i);
		if(pTaskQ->task_id != i)
			continue;
		for(k=0; k<ArraySize(pTaskQ->RunInfos); k++)
		{
			if(pTaskQ->RunInfos[k].byStatus != 0xA5)
				continue;
			if(wTaskNo != 0xFFFF)
			{
				if(pTaskQ->RunInfos[k].dwTaskTime != dwTime)
					continue;
			}
			memset(iszName,0,sizeof(iszName));
			_GetTaskFileName(i,iszName);
			if((i > TASK_MAX_FIXED_STORAGE_NO) && !FileIsExist(iszName))
				_CreateTaskRunFile(i);

			FW.iszName	= iszName;
			FW.idwBufLen= dwFileLen;
			dwOffset = _GetTaskRunInfoOffset(i,pTaskQ->RunInfos[k].dwTaskTime,pTaskQ->RunInfos[k].wTaskInterv);
			FW.idwOffset= dwOffset;
			FW.ipvBuf	= (uint8*)&pTaskQ->RunInfos[k];
			FileWrite(&FW);
			os_Sleep(2);
		}
	}
}

BOOL InitTaskRunInfo(void)
{//上电创建任务运行信息文件
	uint32 dwFileLen=(uint32)(TASK_MAX_FIXED_STORAGE_NO * TASK_MAX_RETRY_NUM * sizeof(TBaseTaskRunInfo));
	TFileInfo FI;
	char szName[120]={0};

	/*
	* 为了平衡单文件太大与频繁创建/删除文件的问题:
	* ->前TASK_MAX_FIXED_STORAGE_NO高频任务固定创建
	* ->其他任务跟据有效性动态创建
	*/
	GetFileFullName(FILE_TSKINFO,szName);
	if(!FileGetInfo(szName,&FI))
	{
		CreateFixed(szName,dwFileLen);
		return FALSE;
	}
	if(FI.FileLen != dwFileLen)
		CreateFixed(szName,dwFileLen);
	return TRUE;
}

void task_ClearMemInfo(uint16 wTaskNo,uint16 mpno)
{//清除指定任务内存中的运行信息
	uint16 j;
	uint16 info_num = ArraySize(g_TaskRunInfos[0].RunInfos);
	uint32 flag_size= sizeof(g_TaskRunInfos[0].RunInfos[0].collect_mp_flags);
	uint32 mask_size= sizeof(g_TaskRunInfos[0].RunInfos[0].data_item_mask);
	TTaskRunInfoQueue *pTaskQ = NULL;

	if(wTaskNo > MASTER_CJ_TASK_NUM)
		return;
	pTaskQ = pGetTaskQueueInfo(wTaskNo);
	if(pTaskQ->task_id == 0)
		return;

	memset((uint8*)&pTaskQ->task_cycle[0],0,sizeof(pTaskQ->task_cycle));
	for(j=0; j<info_num; j++)
	{
		if(pTaskQ->RunInfos[j].byStatus == 0xA5)
		{
			memset(&pTaskQ->RunInfos[j].collect_mp_flags[0],0,flag_size);
			memset((uint8*)&pTaskQ->RunInfos[j].data_item_mask[0],0,mask_size);
			//memset(&pTaskQ->RunInfos[j].failure_mp_flags[0],0,flag_size);
			if((mpno>0) && (mpno<CSG_MAX_MP_NUM))
			{
				pTaskQ->RunInfos[j].failure_mp_flags[mpno>>3] |= (1<<(mpno&0x07));
			}
			else if(mpno == CSG_MAX_MP_NUM)
			{
				pTaskQ->RunInfos[j].byStatus = 0;
			}
		}
	}
}

void task_ClearAllMemInfo(void)
{//清除所有任务运行信息
	TCsgCfg *pSysPara=pGetCsgCfg();
	uint16 i,task_num = ArraySize(g_TaskRunInfos);

	if(pSysPara)
	{
		memset((uint8*)&pSysPara->OldTaskTime[0][0],0,sizeof(pSysPara->OldTaskTime));
	}
	memset((uint8*)gVars.cuvdata_reup,0,sizeof(gVars.cuvdata_reup));
	for(i=0; i<task_num; i++)
	{
		task_ClearMemInfo(i,CSG_MAX_MP_NUM);
	}
}

void ClearTaskRunInfo(void)
{//清除任务运行信息
	char szName[120]={0};
	char szTask[20]={0};
	uint16 i;

	//1、删除文件
	GetFileFullName(FILE_TSKINFO,szName);
    FileDelete(szName);
	for(i=TASK_MAX_FIXED_STORAGE_NO+1; i<MASTER_CJ_TASK_NUM; i++)
	{
		memset(szName,0,sizeof(szName));
        DF_sprintf(szTask,"task_%03d.inf",i);
		GetFileFullName(szTask,szName);
		if(FileIsExist(szName))
			FileDelete(szName);
	}
	InitTaskRunInfo();
	task_ClearAllMemInfo();
	InitCSGTaskCtrl();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Is_Important_DI
//	函数功能 : 获取电表规约中的重要数据标识
//	处理过程 :
//	备    注 : 简化电表是否采集成功的判断，只选择重要数据
//	作    者 : WANG.KC
//	时    间 : 2025年5月25日
//	返 回 值 : BOOL
//	参数说明 : [IN]indata-传入数据标识
//           : [OUT]poutdata-传出数据标识 （用于从数据库中读取数据）
//           : [OUT]poutbit-对应数据位
///////////////////////////////////////////////////////////////
BOOL Is_Important_DI(uint32 indata,uint32 *poutdata,uint8 *poutbit)
{
    static const T_IMPORTANT_DI imp_dataset[] = {
		//------------645协议----------------------------
		{2,0x0001FF00,0},  /* 正向有功 */
		{2,0x0002FF00,1},  /* 反向有功 */
		{2,0x0003FF00,2},  /* 组合无功1 */
		{2,0x0004FF00,3},  /* 组合无功2 */
		{2,0x0005FF00,4},  /* 第一象限无功 */
		{2,0x0008FF00,5},  /* 第四象限无功 */
		{2,0x0101FF00,6},  /* 当前正向有功最大需量 */
		{2,0x0102FF00,7},  /* 当前反向有功最大需量 */
		{2,0x0201FF00,8},  /* 电压 */
		{2,0x0202FF00,9},  /* 电流 */
		{2,0x0203FF00,10}, /* 有功功率 */
		{2,0x0206FF00,11}, /* 功率因数 */
		{0,0x02800001,12}, /* 零线电流 */
		{1,0x040005FF,15}, /* 运行状态字 */

		{1,0x050601FF,0},  /* 日冻结正向有功 */
		{1,0x050602FF,1},  /* 日冻结反向有功 */
		{1,0x050603FF,2},  /* 日冻结组合无功1 */
		{1,0x050604FF,3},  /* 日冻结组合无功2 */
		{1,0x050605FF,4},  /* 日冻结第一象限无功 */
		{1,0x050606FF,5},  /* 日冻结第二象限无功 */
		{1,0x050607FF,6},  /* 日冻结第三象限无功 */
		{1,0x050608FF,7},  /* 日冻结第四象限无功 */
		{1,0x050609FF,8},  /* 日冻结正向有功最大需量 */
		{1,0x05060AFF,9},  /* 日冻结反向有功最大需量 */

        {2,0x0001FF01,0},  /* 月冻结正向有功 */
		{2,0x0002FF01,1},  /* 月冻结反向有功 */
		{2,0x0003FF01,2},  /* 月冻结组合无功1 */
		{2,0x0004FF01,3},  /* 月冻结组合无功2 */
		{2,0x0005FF01,4},  /* 月冻结第一象限无功 */
		{2,0x0006FF01,5},  /* 月冻结第二象限无功 */
		{2,0x0007FF01,6},  /* 月冻结第三象限无功 */
		{2,0x0008FF01,7},  /* 月冻结第四象限无功 */
		{2,0x0101FF01,8},  /* 月冻结正向有功最大需量 */
		{2,0x0102FF01,9},  /* 月冻结反向有功最大需量 */

		{0,0x06100601,13}, /* 正向有功曲线 */
		{0,0x06100602,14}, /* 反向有功曲线 */
        {1,0x061001FF,0},  /* 电压曲线 */
		{1,0x061002FF,1},  /* 电流曲线 */
		{1,0x061003FF,2},  /* 有功功率曲线 */
		{1,0x061004FF,3},  /* 无功功率曲线 */
		{1,0x061005FF,4},  /* 功率因数曲线 */
		{1,0x061006FF,5},  /* 电能曲线 */

		{1,0x061201FF,6},  /* CCO电压曲线 */
		{1,0x061202FF,7},  /* CCO电流曲线 */
		{1,0x061203FF,8},  /* CCO有功功率曲线 */
		{1,0x061204FF,9},  /* CCO无功功率曲线 */
		{1,0x061205FF,10},  /* CCO功率因数曲线 */
		{1,0x061206FF,11},  /* CCO电能曲线 */
		{0,0x06120900,12},  /* CCO零线电流曲线 */

		//-------------------add other protocol-----------------------

		//...
	};

	uint16 i;
	BOOL bRc=FALSE;

	for(i=0;i<ArraySize(imp_dataset);i++)
	{
		if(imp_dataset[i].byte_idx == 0)
		{//直接比较
			if(indata == imp_dataset[i].data_oid)
				bRc = TRUE;
		}
		else if(imp_dataset[i].byte_idx == 1)
		{//最低字节变化节变化
			if((uint32)(indata & 0xFFFFFF00) == (uint32)(imp_dataset[i].data_oid & 0xFFFFFF00))
				bRc = TRUE;
		}
		else if(imp_dataset[i].byte_idx == 2)
		{//次低字节变化
			if((uint32)(indata & 0xFFFF00FF) == (uint32)(imp_dataset[i].data_oid & 0xFFFF00FF))
				bRc = TRUE;
		}
		if(bRc)
		{
			if(NULL != poutdata)
				*poutdata = imp_dataset[i].data_oid;
			if(NULL != poutbit)
				*poutbit = imp_dataset[i].data_bit;
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : pGetBaseTaskRunInfo
//	函数功能 : 获得指定时刻任务运行信息
//	处理过程 :
//	备    注 : 在此函数中完成任务信息从内存到文件的双向处理
//	作    者 : WANG.KC
//	时    间 : 2025年5月25日
//	返 回 值 : TBaseTaskRunInfo *
//	参数说明 : uint16 wTaskNo,uint32 dwTaskTime
///////////////////////////////////////////////////////////////
TBaseTaskRunInfo *pGetBaseTaskRunInfo(uint16 wTaskNo,uint32 dwTaskTime)
{
	TTaskRunInfoQueue *pTaskQ = pGetTaskQueueInfo(wTaskNo);
	uint16 minOffset = 0;
	uint16 i,num = 0;

	if(wTaskNo > MASTER_CJ_TASK_NUM)
		return NULL;
	num = ArraySize(pTaskQ->RunInfos);
	//1、内存中是否存在该时刻任务
	for(i=0; i<num; i++)
	{
		if(pTaskQ->RunInfos[i].dwTaskTime == dwTaskTime)
		{
			return &pTaskQ->RunInfos[i];
		}
	}
	//2、找到空位,从文件中加载
    for(i=0; i<num; i++)
	{
		if(pTaskQ->RunInfos[i].dwTaskTime == 0)
		{
			_GetTaskRunInfo(wTaskNo,dwTaskTime,pTaskQ->task_interv,(uint8*)&pTaskQ->RunInfos[i]);
			if(pTaskQ->RunInfos[i].dwTaskTime != dwTaskTime)
			{
				memset((uint8*)&pTaskQ->RunInfos[i],0,sizeof(TBaseTaskRunInfo));
			}
			return &pTaskQ->RunInfos[i];
		}
	}
	//3、无空位,先存储,再加载
	for(i=1; i<num; i++)
	{
		if(pTaskQ->RunInfos[i].dwTaskTime < pTaskQ->RunInfos[minOffset].dwTaskTime)
		{
			minOffset = i;
		}
	}
	SaveTaskRunInfo(wTaskNo,pTaskQ->RunInfos[minOffset].dwTaskTime);
	memset((uint8*)&pTaskQ->RunInfos[minOffset],0,sizeof(TBaseTaskRunInfo));
    _GetTaskRunInfo(wTaskNo,dwTaskTime,pTaskQ->task_interv,(uint8*)&pTaskQ->RunInfos[minOffset]);
	if(pTaskQ->RunInfos[minOffset].dwTaskTime != dwTaskTime)
	{
		memset((uint8*)&pTaskQ->RunInfos[minOffset],0,sizeof(TBaseTaskRunInfo));
	}
	return &pTaskQ->RunInfos[minOffset];
}

void Init_cj_task(uint16 wNo,uint32 dwTaskTime,TCSGXTaskCfg *pCfg)
{//初始化任务（任务启动时调用）
TTaskRunInfoQueue *pTaskQ=pGetTaskQueueInfo(wNo);
TBaseTaskRunInfo *pRunInfo=NULL;
uint16 daValue,diValue;
uint16 wInterv,bitmask=0;
uint8 i,bitindex=0;

	if(wNo > MASTER_CJ_TASK_NUM)
		return;
    daValue = CRC16_1021(0x6203,pCfg->szMet,sizeof(pCfg->szMet));
	diValue = CRC16_1021(0x6203,(uint8*)pCfg->DiArray,pCfg->byDiNum*4);
	wInterv = Period2Mins(pCfg->byPeriodUnit,pCfg->byPeriod);
	for(i=0; i<pCfg->byDiNum; i++)
	{
		if(Is_Important_DI(pCfg->DiArray[i],NULL,&bitindex))
			bitmask |= (1<<bitindex);
	}
    if((pTaskQ->task_id != wNo) || (pTaskQ->task_interv != wInterv))
	{
		memset((uint8*)pTaskQ,0,sizeof(TTaskRunInfoQueue));
		pTaskQ->task_id = wNo;
		pTaskQ->task_interv = wInterv;
	}

	pRunInfo = pGetBaseTaskRunInfo(wNo,dwTaskTime);
	CHECKPTR0(pRunInfo);
	if((pRunInfo->byStatus != 0xA5)           /* 未初始化过 */
		||(pRunInfo->wTaskInterv != wInterv)  /* 任务周期变化 */
		||(pRunInfo->di_chk_value != diValue) /* 任务采集数据项变化 */
		||(pRunInfo->da_chk_value != daValue))/* 任务关联测量点变化 */
	{
		memset((uint8*)pRunInfo,0,sizeof(TBaseTaskRunInfo));
		pRunInfo->dwTaskTime	= dwTaskTime;
		pRunInfo->wTaskInterv	= wInterv;
		pRunInfo->di_chk_value  = diValue;
		pRunInfo->da_chk_value  = daValue;
		pRunInfo->data_item_succ_mask = bitmask;
		memcpy(pRunInfo->failure_mp_flags,pCfg->szMet,sizeof(pRunInfo->failure_mp_flags));
		pRunInfo->byStatus		= 0xA5;
	}
}

void fresh_task_fail(uint16 wMPNo,uint16 wTaskNo,uint32 dwTaskTime,uint32 dwID)
{
	TBaseTaskRunInfo *pRunInfo=pGetBaseTaskRunInfo(wTaskNo,dwTaskTime);
	uint8 bitindex=0;

	CHECKPTR0(pRunInfo);
	if(wMPNo >= CSG_MAX_MP_NUM)
		return;

	if(pRunInfo->data_item_succ_mask == 0)
	{//1、采集方案中无重要标识，采集到数据就算成功
		pRunInfo->failure_mp_flags[wMPNo>>3] &= ~(1<<(wMPNo&0x07));
	}
	else
	{
		if(Is_Important_DI(dwID,NULL,&bitindex))
		{
			pRunInfo->data_item_mask[wMPNo] |= (1<<bitindex);
		}
	}
}

static void _FreshTaskCJStatus(uint16 wTaskNo,uint32 dwTime,uint16 wMPNo)
{//单个测量点采集结束后刷新信息
	TBaseTaskRunInfo *pRunInfo=pGetBaseTaskRunInfo(wTaskNo,dwTime);
	
	CHECKPTR0(pRunInfo);
	if(wMPNo >= CSG_MAX_MP_NUM)
		return;
	
    pRunInfo->collect_mp_flags[wMPNo>>3] |= (1<<(wMPNo&0x07));
	if(pRunInfo->data_item_succ_mask)
	{
		if((pRunInfo->data_item_mask[wMPNo] == pRunInfo->data_item_succ_mask)
			|| ((uint16)(pRunInfo->data_item_mask[wMPNo] & pRunInfo->data_item_succ_mask) == pRunInfo->data_item_succ_mask))
		{
			pRunInfo->failure_mp_flags[wMPNo>>3] &= ~(1<<(wMPNo&0x07));
		}
	}
}

static void _SetTaskCJStatusOK(uint16 wTaskNo,uint32 dwTime,uint16 wMPNo)
{//设置测量点采集状态为成功
TBaseTaskRunInfo *pRunInfo=pGetBaseTaskRunInfo(wTaskNo,dwTime);

	CHECKPTR0(pRunInfo);
	if(wMPNo >= CSG_MAX_MP_NUM)
		return;

    pRunInfo->collect_mp_flags[wMPNo>>3] |= (1<<(wMPNo&0x07));
	pRunInfo->failure_mp_flags[wMPNo>>3] &= ~(1<<(wMPNo&0x07));
}

static BOOL IsTaskExecSuccess(TPort *pPort,uint16 wTaskNo,uint32 dwTaskTime)
{//端口指定时刻任务是否采集成功
	TBaseTaskRunInfo *pRunInfo=NULL;
	uint16 ptno = pPort->wPortNo;

	if(wTaskNo > MASTER_CJ_TASK_NUM)
		return FALSE;
	if(ptno >= PORT_DWN_MAX_NUM)
		return FALSE;
	if(g_TaskRunInfos[wTaskNo].task_id != wTaskNo)
		return FALSE;
	//根据任务具体执行情况判断
	pRunInfo = pGetBaseTaskRunInfo(wTaskNo,dwTaskTime);
	if(bIsNullBuf(pRunInfo->failure_mp_flags,sizeof(pRunInfo->failure_mp_flags)))
	{//任务所有表采集成功
#if(EN_TRACE_LOG)
		app_Trace("p_%d task %d %s success",ptno,wTaskNo,ctimestr(0,dwTaskTime));
#endif
		return TRUE;
	}
	{//检查该端口所有表采集成功
		uint8 buffer[(CSG_MAX_MP_NUM+7)/8];
		uint16 i,j,num;

		memset(buffer,0,sizeof(buffer));
		if(ptno == PORT_PLC_NO)
			num = GetMPNum(18,buffer);
		else
		{
			ptno--;
			num = GetMPNum((uint8)(11+ptno),buffer);
		}
		if(num == 0)
			return TRUE;
        for(i=0; i<sizeof(buffer); i++)
		{
			if(buffer[i] == 0)
				continue;
			for(j=0; j<8; j++)
			{
				if(buffer[i] & (1<<j))
				{//有效测量点
					if(pRunInfo->failure_mp_flags[i] & (1<<j))
					{//未采集成功
						return FALSE;
					}
				}
			}
		}
	}
#if(EN_TRACE_LOG)
	app_Trace("p_%d task %d %s success >>>",pPort->wPortNo,wTaskNo,ctimestr(0,dwTaskTime));
#endif
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _Master_RxMonitor2
//	函数功能 : 主动式规约数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月25日
//	返 回 值 : void
//	参数说明 : uint32 dwForce
///////////////////////////////////////////////////////////////
static void _Master_RxMonitor2(uint8 Channel,BOOL bForce)
{
TMaster *pMaster=(TMaster *)os_GethApp();
TProtocol *pProtocol=&pMaster->protocol;
uint32 Rc=0,dwTmp,dwRxFrame=0,dwTxFrame=0,OldReadPtr=pProtocol->m_Rxd.ReadPtr;
uint32 Len;//已处理过的字节数
int16 MsgLen;
uint16 wFrameLen;
uint8 Buf[MAX_TXDFM_SIZE];

	while(1)
	{
		MsgLen = (int16)(pProtocol->m_Rxd.WritePtr-pProtocol->m_Rxd.ReadPtr);
		if(MsgLen	<= 0)
		{
			if(pProtocol->m_Rxd.ReadPtr > OldReadPtr)
			{
				if(IsInWatching(MDW2(pProtocol->wPortType,pProtocol->wPortNo)))
					WriteRxWatch(&pProtocol->m_Rxd.Buf[OldReadPtr], pProtocol->m_Rxd.ReadPtr-OldReadPtr, "ERR");
			}
			pProtocol->m_Rxd.WritePtr	= 0;
			pProtocol->m_Rxd.ReadPtr	= 0;
			pProtocol->m_dwHaveRxdFm	= 0;
			//对有回应的人为制造超时
			if(dwRxFrame && (dwTxFrame == 0))
			{
				if(Channel < MAX_Paralle_NUM)
				{
					pMaster->ParalleRunInfo[Channel].dwRxDelay = pMaster->frameCtrl.dwRxDelayMax;
				}
			}
			return;
		}
		dwTmp	= 0;
		if(Channel < MAX_Paralle_NUM)
		{
			if(pMaster->ParalleRunInfo[Channel].gyInfo.fSearchOneFrame)
				Rc	= pMaster->ParalleRunInfo[Channel].gyInfo.fSearchOneFrame(0,bForce,&pProtocol->m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr],MsgLen,&dwTmp);
		}
		pProtocol->m_Rxd.ReadPtr	+= dwTmp;
		Len = Rc & (~FM_SHIELD);		//已处理过的字节数
		switch(Rc & FM_SHIELD)
		{
		case FM_OK:
			dwRxFrame++;
			pMaster->errCout	= 0;
			pProtocol->m_dwResetPortCnt	= 0;	//清自动复位端口计数器
			DisableRetry(pProtocol);
            pProtocol->m_RxdFrame.Buf	= &pProtocol->m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr];  //记录有效报文的起始地址
            pProtocol->m_RxdFrame.WritePtr = Len; //记录有效报文的长度
			if(pProtocol->m_dwGBAddressFlag == 0)//非广播报文
			{
				DevCommRegister(DCR_Rxd);
			}
			if(IsInWatching(MDW2(pProtocol->wPortType,pProtocol->wPortNo)))
				WriteRxWatch(&pProtocol->m_Rxd.Buf[OldReadPtr], pProtocol->m_Rxd.ReadPtr-OldReadPtr+Len, "OK");
			if(pMaster->ParalleRunInfo[Channel].gyInfo.fRxMonitor)
			{
				pMaster->ParalleRunInfo[Channel].noAckCout = 0;
				pMaster->ParalleRunInfo[Channel].gyInfo.fRxMonitor(&pMaster->ParalleRunInfo[Channel].framePara,pMaster->ParalleRunInfo[Channel].sa.addr,&pProtocol->m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr]);
				if(pMaster->fNext)
				{
					wFrameLen	= MAX_TXDFM_SIZE;
					if(pMaster->fNext(&pMaster->ParalleRunInfo[Channel].framePara,&pMaster->ParalleRunInfo[Channel].sa,Buf,&wFrameLen,&pMaster->fNext))
					{//发送后续帧
						if(wFrameLen)
						{
							memcpy(pMaster->protocol.m_Txd.Buf,Buf,wFrameLen);
							pMaster->protocol.m_Txd.ReadPtr	= 0;
							pMaster->protocol.m_Txd.WritePtr= wFrameLen;
							
							dwTxFrame++;
//							pMaster->dwRxDelay = 0;
//							WriteToComm(0);
							pMaster->ParalleRunInfo[Channel].dwRxDelay = 0;
							{//有数据发送
								CLL_ADDNORMTASK_T add;
								
								memcpy(pMaster->protocol.m_Txd.Buf,Buf,wFrameLen);
								pMaster->protocol.m_Txd.ReadPtr	= 0;
								pMaster->protocol.m_Txd.WritePtr= wFrameLen;
								
								add.portid        = LLBYTE(pMaster->dwPortOAD);
								add.taskid        = GetTaskId(pMaster);
								{
									add.patternword = pMaster->ParalleRunInfo[Channel].framePara.patternword;
									if(add.patternword == 0)
										add.patternword = 0x81;
								}
								add.param.bps     = csg_GetMPBaud(pMaster->wSeqMetNo);
								add.param.databit = 8;
								add.param.stopbit = 1;
								add.param.parity  = csg_GetMPParity(pMaster->wSeqMetNo);
								if(add.param.bps < 9600)
									add.param.timeout_ms = 500;
								else
									add.param.timeout_ms = 100;
								add.param.max_byte= 512;
								{
									add.dstAddr[0]    = pMaster->ParalleRunInfo[Channel].sa.addr[5];
									add.dstAddr[1]    = pMaster->ParalleRunInfo[Channel].sa.addr[4];
									add.dstAddr[2]    = pMaster->ParalleRunInfo[Channel].sa.addr[3];
									add.dstAddr[3]    = pMaster->ParalleRunInfo[Channel].sa.addr[2];
									add.dstAddr[4]    = pMaster->ParalleRunInfo[Channel].sa.addr[1];
									add.dstAddr[5]    = pMaster->ParalleRunInfo[Channel].sa.addr[0];
								}
								add.protocol      = 1;
								add.timeout       = (pMaster->dwPortOAD==0x1F)?45:3;
								add.pframe        = pMaster->protocol.m_Txd.Buf;
								add.framelen      = pMaster->protocol.m_Txd.WritePtr;
								cllMeter_AddNormTask(&add,Buf,sizeof(Buf));
							
							}
						}
					}
				}
			}
			pProtocol->m_Rxd.ReadPtr += Len; //指针移到下一报文处
			OldReadPtr	= pProtocol->m_Rxd.ReadPtr;
			break;
		default: Trace("no here!!!");
		case FM_LESS:
			if(bForce)
			{//报头符合,但是此时接收已经超时,需要跳过包头看看后面还有没有合适的报文
				pProtocol->m_Rxd.ReadPtr++;
				break;
			}
			if(IsInWatching(MDW2(pProtocol->wPortType,pProtocol->wPortNo)))
				WriteRxWatch(&pProtocol->m_Rxd.Buf[OldReadPtr], pProtocol->m_Rxd.ReadPtr-OldReadPtr, "ER");
			return;
		}
	}
}

uint16 GetTaskId(TMaster *pMaster)
{
	uint16 id;

	if(pMaster->tx_task_id < MAX_REALTASK_NUM)
		pMaster->tx_task_id = MAX_REALTASK_NUM;
	id = pMaster->tx_task_id;
	pMaster->tx_task_id++;
	return id;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : __masterTxMonitor
//	函数功能 : 主动式抄读发送处理
//	处理过程 :
//	备    注 : 有数据发送时pMaster->frameCtrl.dwStatus 必须发生状态变化，否则接收处无法收到数据
//	作    者 : 蒋剑跃
//	时    间 : 2021年5月31日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
static BOOL __masterTxMonitor(uint8 Channel)
{
	TMaster *pMaster=(TMaster *)os_GethApp();
	uint8 Buf[512];
	BOOL bRc=FALSE;
    uint16 wFrameLen;

	//	if(!bACStatus)
	//		return;
	if(Channel >= MAX_Paralle_NUM)
		return FALSE;
	pMaster->fNext		= NULL;
	wFrameLen	= 256;

	pMaster->ParalleRunInfo[Channel].framePara.wTaskNo        = pMaster->wTaskNo;
	pMaster->ParalleRunInfo[Channel].framePara.wTaskType      = pMaster->wTaskType;
	pMaster->ParalleRunInfo[Channel].framePara.dwDataSaveTime = pMaster->framePara.dwDataSaveTime;
	pMaster->ParalleRunInfo[Channel].framePara.byReal_Frz     = pMaster->framePara.byReal_Frz;
	pMaster->ParalleRunInfo[Channel].framePara.bAddPrefix     = 1;
	pMaster->ParalleRunInfo[Channel].framePara.wMaxFrameLen   = 256-50;

	pMaster->ParalleRunInfo[Channel].framePara.dwTaskTime     = pMaster->framePara.dwTaskTime;
	pMaster->ParalleRunInfo[Channel].framePara.byMpPointNum     = pMaster->framePara.byMpPointNum;
	pMaster->ParalleRunInfo[Channel].framePara.dwMpCjInterval   = pMaster->framePara.dwMpCjInterval;
	if(pMaster->ParalleRunInfo[Channel].gyInfo.fTxMonitor)
	{
		if(pMaster->ParalleRunInfo[Channel].gyInfo.fTxMonitor(&pMaster->ParalleRunInfo[Channel].framePara,&pMaster->ParalleRunInfo[Channel].sa,Buf,&wFrameLen,&pMaster->fNext))
		{
			mpAddTxCount(pMaster->wSeqMetNo);
			pMaster->ParalleRunInfo[Channel].noAckCout++;
			if(mpIsCommFail(pMaster->ParalleRunInfo[Channel].mpno,pMaster->ParalleRunInfo[Channel].noAckCout))
			{
//				Trace("paralle_%d mp %d comm fail...",Channel,pMaster->ParalleRunInfo[Channel].mpno);
				return FALSE;
			}
			if(wFrameLen && (wFrameLen < pMaster->protocol.m_Txd.BufSize))
			{//有数据发送
				CLL_ADDNORMTASK_T add;

				memcpy(pMaster->protocol.m_Txd.Buf,Buf,wFrameLen);
				pMaster->protocol.m_Txd.ReadPtr	= 0;
				pMaster->protocol.m_Txd.WritePtr= wFrameLen;

				add.portid        = LLBYTE(pMaster->dwPortOAD);
				add.taskid        = GetTaskId(pMaster);
// 				if(pMaster->ParalleRunInfo[Channel].framePara.isBroadcastFrame)
// 					add.patternword   = 0x01;
// 				else
				{
					add.patternword = pMaster->ParalleRunInfo[Channel].framePara.patternword;
					if(add.patternword == 0)
						add.patternword = 0x81;
				}
				add.param.bps     = csg_GetMPBaud(pMaster->wSeqMetNo);
				add.param.databit = 8;
				add.param.stopbit = 1;
				add.param.parity  = csg_GetMPParity(pMaster->wSeqMetNo);
				if(add.param.bps < 9600)
					add.param.timeout_ms = 500;
				else
					add.param.timeout_ms = 100;
				add.param.max_byte= 512;
// 				if(pMaster->ParalleRunInfo[Channel].framePara.isBroadcastFrame)
// 					memset(add.dstAddr,0x99,6);
// 				else
				{
					add.dstAddr[0]    = pMaster->ParalleRunInfo[Channel].sa.addr[5];
					add.dstAddr[1]    = pMaster->ParalleRunInfo[Channel].sa.addr[4];
					add.dstAddr[2]    = pMaster->ParalleRunInfo[Channel].sa.addr[3];
					add.dstAddr[3]    = pMaster->ParalleRunInfo[Channel].sa.addr[2];
					add.dstAddr[4]    = pMaster->ParalleRunInfo[Channel].sa.addr[1];
					add.dstAddr[5]    = pMaster->ParalleRunInfo[Channel].sa.addr[0];
				}
				add.protocol      = 1;
				add.timeout       = (pMaster->dwPortOAD==0x1F)?45:3;
				add.pframe        = pMaster->protocol.m_Txd.Buf;
				add.framelen      = pMaster->protocol.m_Txd.WritePtr;
#if EN_ZLOG
				log_frame(LOGTX,add.pframe,add.framelen);
#endif
				cllMeter_AddNormTask(&add,Buf,sizeof(Buf));
				bRc	= TRUE;
			}
			pMaster->ParalleRunInfo[Channel].framePara.patternword = 0;
		}
	}
	return bRc;
}
#if 0
static void _MasterRxMonitor(void)
{

	TMaster *pMaster=os_GethApp();

	if(pMaster->frameCtrl.dwStatus != FRAME_STS_RXING)
	{
		ResetRxdPtr(&pMaster->protocol);
		return;
	}
	pMaster->dwRxDelay	= 0;
	//只有规约类须在此处理
	if(pMaster->frameCtrl.dwType == FRAME_T_METER_READ)
	{
		_Master_RxMonitor2(FALSE);
	}
}
#endif

void Tx_Search_645(TCommIO *pTx,uint8 *pAddr,BOOL bDlt645_2007)
{
	pTx->WritePtr	= pTx->ReadPtr	= 0;
	pTx->WritePtr	= Tx_M645_07_Read(TRUE,0x00010000,NULL,0,pAddr,pTx->Buf);
}

/* 按原有规则检查本地电表数据是否有效，不修改任务采集标志。
 * 曲线数据由调用方另行按时间范围检查完整性。 */
static BOOL _HasLegacyMeterData(uint16 wMPNo,uint32 dwTaskTime,uint8 byDiNum,
                               uint32 *pDiArry,BOOL bReal2Frz)
{
    DBC_READDATA_T dbRds[DBC_MAX_READ_NUM] = {0};
    DBC_READRECORDBEGIN_T dbRec;
    BOOL bHisData;
    uint32 dataid;
    uint8 i,szBuf[2048] = {0},readnum = 0,iRc;
    uint16 len;

    if(!byDiNum || !pDiArry || !pGetMeter(wMPNo))
        return FALSE;
	dataid = sys_afn0c_GetDataIdIndex(pDiArry[0]);
	bHisData = (dataid == 0xFFFF) ? TRUE : FALSE;
	if( !bHisData && bReal2Frz)
	{//1、实时转存按照冻结数据判断
		bHisData = TRUE;
	}
	if( !bHisData )
	{//2.1、实时数据
		for(i=0; i<byDiNum; i++)
		{
			if(Is_Important_DI(pDiArry[i],&dataid,NULL))
			{
				SET_DBC_ReadData_T(&dbRds[readnum],wMPNo,0x0C,dataid);
				if(++readnum >= DBC_MAX_READ_NUM)
					break;
			}
		}
		if(readnum == 0) /* 如果没有重要数据标识,以采集方案的第一个数据为准 */
		{
			SET_DBC_ReadData_T(&dbRds[readnum],wMPNo,0x0C,pDiArry[0]);
			readnum++;
		}

		if(dataCenter_mult_ReadNormalData(&dbRds[0],readnum,szBuf,sizeof(szBuf)))
		{
			DBC_READDATA_RESP_T *presp = (DBC_READDATA_RESP_T *)szBuf;
			DBC_NORMDATA_RESP_T *pNormal = (DBC_NORMDATA_RESP_T *)&presp->dataitem;
			if(presp->arrynum == readnum)
			{
				for(i=0; i<readnum; i++)
				{
					if(pNormal->datalen == 0)
						break;
					if((pNormal->datalen == 1) && (pNormal->databuf[0] == dt_null))
						break;
					else if((pNormal->databuf[0]==dt_array) || (pNormal->databuf[0]==dt_structure))
					{
						if(bIsNullBuf(&pNormal->databuf[2],(uint32)pNormal->databuf[1]))
							break;
					}
					if((uint32)(pNormal->createdtime-8*60*60) < dwTaskTime*60) //非本周期数据
						break;
					if((uint32)(pNormal->createdtime-8*60*60) >= (dwTaskTime+180)*60) //非本周期数据
						break;
					pNormal = (DBC_NORMDATA_RESP_T *)((uint8*)pNormal + sizeof(DBC_NORMDATA_RESP_T) + pNormal->datalen - 1);
				}
				if(i >= readnum)
				{//collection successful
					return TRUE;
				}
			}
		}
	}
        else
	{//2.2、历史数据
		dbRec.idnum = 0;
		for(i=0; i<byDiNum; i++)
		{
			if(Is_Important_DI(pDiArry[i],&dataid,NULL))
			{
				if(dbRec.idnum == 0)
					SET_DBC_ReadRecord_T(&dbRec,wMPNo,0x0D,2,dwTaskTime*60,dwTaskTime*60+60,0,dataid);
				else
					SET_DBC_ReadRecord_ID_T(&dbRec,dataid);
				if(dbRec.idnum >= DBC_MAX_RECORD_ID_NUM)
					break;
			}
		}
		if(dbRec.idnum == 0)
		{
			uint32 dwQueryId = pDiArry[0];

			if((pDiArry[0]==0x06E80102)||(pDiArry[0] == 0xE0000367))
				dwQueryId=0x06E80101;
			else if (pDiArry[0] == 0x06E80002)
				dwQueryId = 0x06E80001;
			else if (pDiArry[0] == 0xE000036F)
				dwQueryId = 0x05E80001;
			else
				dwQueryId = pDiArry[0];
			SET_DBC_ReadRecord_T(&dbRec, wMPNo, 0x0D, 2, dwTaskTime * 60, dwTaskTime * 60 + 60, 0, dwQueryId);
		}
		len = sizeof(szBuf);
		iRc = dataCenter_ReadRecordBegin(&dbRec,szBuf,&len);
		if((iRc == DBC_ERR_SUCCESS)||(iRc == DBC_ERR_BREAK))
		{
			DBC_READRECORDBEGIN_RESP_T *pRecord = (DBC_READRECORDBEGIN_RESP_T *)szBuf;
			DBC_RECORD_RESP_T *pItem = &pRecord->dataitem;
			CSG_METER_T *p_mp = pGetMeter(wMPNo);

			if(pRecord->dbhandle[0])
			{
				if(pRecord->arrynum == dbRec.idnum)
				{
					for(i=0; i<pRecord->arrynum; i++)
					{
						if(pItem->datalen == 0)
							break;
						if((pItem->datalen == 1) && (pItem->databuf[0] == dt_null))
							break;
						else if((pItem->databuf[0]==dt_array) || (pItem->databuf[0]==dt_structure))
						{
							if(bIsNullBuf(&pItem->databuf[2],(uint32)pItem->databuf[1]))
								break;
						}
						if(memcmp(pItem->crcaux,p_mp->cfg.basic.addr.szaddr,6) != 0)
							break;
						pItem = (DBC_RECORD_RESP_T *)((uint8*)((pItem->datalen) ? (&pItem->databuf + pItem->datalen) : (&pItem->databuf + 1)));
					}
					if(i >= pRecord->arrynum)
					{//collection successful
						dataCenter_ReadRecordEnd((char*)pRecord->dbhandle,szBuf,sizeof(szBuf));
						return TRUE;
					}
				}
				dataCenter_ReadRecordEnd((char*)pRecord->dbhandle,szBuf,sizeof(szBuf));
			}
		}
	}
    return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _IsMeterCjOK
//	函数功能 : 判断测量点是否采集成功
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年5月31日
//	返 回 值 : BOOL
//	参数说明 : [IN]dwTaskTime -任务基准时间 （分）
//           : [OUT]pOutNum - 已采集成功的数据项数量
//           : [OUT]pOutId -已采集成功的数据项
///////////////////////////////////////////////////////////////
BOOL _IsMeterCjOK(uint16 mpNo,uint16 taskNo,uint32 taskTime,uint8 diCount,uint32 *ids,BOOL real2Frz,uint8 *succNum,uint32 *succIds)
{
    TBaseTaskRunInfo *run = pGetBaseTaskRunInfo(taskNo,taskTime);
    uint8 i,bitIndex,count = 0;
    uint8 meterBit = (uint8)(1 << (mpNo & 7));

    if(succNum)
        *succNum = 0;
    if(!run || mpNo >= CSG_MAX_MP_NUM || !diCount || diCount > 64)
        return FALSE;
    if(run->collect_mp_flags[mpNo >> 3] & meterBit)
    {
        if(!(run->failure_mp_flags[mpNo >> 3] & meterBit))
            return TRUE;
    }
    else if(_HasLegacyMeterData(mpNo,taskTime,diCount,ids,real2Frz))
    {
        _SetTaskCJStatusOK(taskNo,taskTime,mpNo);
        return TRUE;
    }
    if(succNum && succIds && (run->collect_mp_flags[mpNo >> 3] & meterBit))
    {
        for(i = 0; i < diCount; i++)
        {
            if(Is_Important_DI(ids[i],NULL,&bitIndex) &&
               (run->data_item_mask[mpNo] & (1 << bitIndex)))
                succIds[count++] = ids[i];
        }
        *succNum = count;
    }
    return FALSE;
}

/* 按原始数据标识识别0610、0612曲线数据。 */
static BOOL _IsCurveDataId(uint32 id)
{
    return HIWORD(id) == 0x0610 || HIWORD(id) == 0x0612;
}

/* 非实时任务只要包含曲线数据，就按曲线范围检查流程处理。 */
static BOOL _TaskHasCurveData(TCSGXTaskCfg *cfg)
{
    uint8 i;

    if(task_get_datatype(cfg) == REQ_REAL)
        return FALSE;
    for(i = 0; i < cfg->byDiNum && i < ArraySize(cfg->DiArray); i++)
        if(_IsCurveDataId(cfg->DiArray[i]))
            return TRUE;
    return FALSE;
}

/* 普通采集复用原有成功标志；历史补采在发请求前核对已有曲线。 */
static BOOL _IsMeterPointCjOK(TMaster *master,uint8 *succNum,uint32 *succIds)
{
    TBaseTaskRunInfo *run;
    TCurveCheckRange range;
    uint32 curves[64];
    uint8 valid[64],i,n=0,bit;
    BOOL complete=TRUE;

    *succNum = 0;
    if(task_get_datatype(&master->tskCfg)==REQ_REAL)
        return FALSE;
    if(!_TaskHasCurveData(&master->tskCfg))
        return _IsMeterCjOK(master->wSeqMetNo,master->wTaskNo,master->dwBaseTkTime,
            master->tskCfg.byDiNum,master->tskCfg.DiArray,master->bReal2Frz,succNum,succIds);
    if(!master->tskCfg.byDiNum || master->tskCfg.byDiNum>ArraySize(curves) ||
        master->wSeqMetNo>=CSG_MAX_MP_NUM || !pGetMeter(master->wSeqMetNo))
        return FALSE;
    run = pGetBaseTaskRunInfo(master->wTaskNo,master->dwBaseTkTime);
    if(!run)
        return FALSE;
    bit = (uint8)(1 << (master->wSeqMetNo & 7));
    /* 复用原有任务成功标志；失败项不能凭类别位跳过完整性检查。 */
    if((run->collect_mp_flags[master->wSeqMetNo>>3] & bit) &&
        !(run->failure_mp_flags[master->wSeqMetNo>>3] & bit))
        return TRUE;
    /* 普通任务不预读、不回读曲线数据库，成功由协议层完整接收后登记。 */
    if(master->byTaskQueue!=1)
        return FALSE;

    range.startTimeMin = master->cjMpCfg.dwWinStart;
    range.intervalMin = master->cjMpCfg.dwCjInterval;
    range.pointCount = master->cjMpCfg.wPointNum;
    for(i=0; i<master->tskCfg.byDiNum; i++)
        if(_IsCurveDataId(master->tskCfg.DiArray[i]))
            curves[n++] = master->tskCfg.DiArray[i];
    M645_CheckCurveRange(master->wSeqMetNo,curves,n,&range,valid);
    run->data_item_mask[master->wSeqMetNo] = 0;
    run->failure_mp_flags[master->wSeqMetNo>>3] |= bit;
    run->collect_mp_flags[master->wSeqMetNo>>3] &= ~bit;
    n = 0;
    for(i=0; i<master->tskCfg.byDiNum; i++)
    {
        uint32 id = master->tskCfg.DiArray[i];
        BOOL ok;
        if(_IsCurveDataId(id))
            ok = valid[n++];
        else
            ok = _HasLegacyMeterData(master->wSeqMetNo,master->dwBaseTkTime,1,&id,master->bReal2Frz);
        if(ok)
        {
            succIds[(*succNum)++] = id;
            fresh_task_fail(master->wSeqMetNo,master->wTaskNo,master->dwBaseTkTime,id);
        }
        else
            complete = FALSE;
    }
    if(complete)
        _SetTaskCJStatusOK(master->wTaskNo,master->dwBaseTkTime,master->wSeqMetNo);
    else
        run->failure_mp_flags[master->wSeqMetNo>>3] |= bit;
    return complete;
}

/* 从待采DI生成请求，避免共用协议标志的项目互相清除。 */
static void _InitPendingMeterFlags(TMaster *master,TZBChannel *channel,uint8 succNum,uint32 *succIds)
{
    uint32 pendingIds[64];
    uint8 i,j,n=0;

    if(!channel->gyInfo.fInitCJFlag || master->tskCfg.byDiNum>ArraySize(pendingIds))
        return;
    if(!_TaskHasCurveData(&master->tskCfg))
    {
        if(succNum)
            channel->gyInfo.fInitCJFlag(succNum,succIds,channel->framePara.cj_Flags,1);
        return;
    }
    /* 新一轮曲线从首段开始，不能继承上轮超时退出的分段状态。 */
    memset(channel->framePara.App,0,sizeof(channel->framePara.App));
    for(i=0; i<master->tskCfg.byDiNum; i++)
    {
        for(j=0; j<succNum; j++)
            if(master->tskCfg.DiArray[i]==succIds[j])
                break;
        if(j==succNum)
            pendingIds[n++] = master->tskCfg.DiArray[i];
    }
    /* 正反向有功按块写入，本轮缺一项时把另一项也重新采集。 */
    {
        BOOL hasAp = FALSE, hasAr = FALSE;
        for(i=0; i<n; i++)
        {
            if(pendingIds[i]==0x06100601)
                hasAp = TRUE;
            else if(pendingIds[i]==0x06100602)
                hasAr = TRUE;
        }
        if(hasAp!=hasAr && n<ArraySize(pendingIds))
        {
            uint32 other = hasAp ? 0x06100602 : 0x06100601;
            for(i=0; i<master->tskCfg.byDiNum; i++)
                if(master->tskCfg.DiArray[i]==other)
                {
                    pendingIds[n++] = other;
                    break;
                }
        }
    }
    memset(channel->framePara.cj_Flags,0,sizeof(channel->framePara.cj_Flags));
    if(n)
        channel->gyInfo.fInitCJFlag(n,pendingIds,channel->framePara.cj_Flags,0);
}

/* 无可发送的协议请求不代表曲线数据齐全；曲线任务不能据此直接置成功。 */
static void _SkipMeterWithoutRequest(TMaster *master,uint16 mpNo)
{
    uint8 i;

    if(_TaskHasCurveData(&master->tskCfg))
    {
        /* 0612不适用于非载波端口；其他无请求的曲线不能直接算成功。 */
        if(LLBYTE(master->dwPortOAD)==0x1F)
            return;
        for(i=0; i<master->tskCfg.byDiNum; i++)
            if(HIWORD(master->tskCfg.DiArray[i])!=0x0612 ||
                !M645_IsCurveCheckSupported(master->tskCfg.DiArray[i]))
                return;
    }
    _SetTaskCJStatusOK(master->wTaskNo,master->dwBaseTkTime,mpNo);
}

/* 统一生成采集时间范围，协议请求与数据库完整性检查使用相同的起点、间隔和点数。 */
static BOOL _ConfigureTaskCurveRange(TMaster *master)
{
    TCjMpCfg *range = &master->cjMpCfg;
    TCSGXTaskCfg *cfg = &master->tskCfg;
    uint32 count,span;
    TTASKSCHED *sched = pGetTaskSched(master->byTaskQueue);
    TTKBODY *body = NULL;
    uint16 index;

    if(sched && _GetTaskQueueIndex(sched,master->wTaskNo,master->dwBaseTkTime,&index))
        body = &sched->task_normal_body[index];
    if(!cfg->byDiNum || cfg->byDiNum > ArraySize(cfg->DiArray))
        return FALSE;
    range->bMulti = FALSE;
    range->wPointNum = 1;
    range->dwWinStart = master->dwBaseTkTime;
    range->dwWinEnd = master->dwBaseTkTime;
    range->dwCjInterval = 0;
    /* 普通任务转入补采仍采原窗口；历史扫描新建的任务按单点补采。 */
    if((master->byTaskQueue!=1 || (body && body->tk_curve_window)) && cfg->bMulti &&
       cfg->dwUpIntervalMin && cfg->dwCjIntervalMin)
    {
        count = cfg->dwUpIntervalMin / cfg->dwCjIntervalMin;
        if(count > 12)//多点采集最多12个点
            return FALSE;
        if(count > 1)
        {
            range->dwWinEnd = csgTimeAlignDown(master->dwBaseTkTime,0,cfg->dwCjIntervalMin);
            span = (count - 1) * cfg->dwCjIntervalMin;
            if(span > range->dwWinEnd || cfg->dwCjIntervalMin > 0xFFFFFFFFUL / 60)
                return FALSE;
            range->bMulti = TRUE;
            range->wPointNum = (uint16)count;
            range->dwWinStart = range->dwWinEnd - span;
            range->dwCjInterval = cfg->dwCjIntervalMin;
        }
    }
    /* 范围时间单位为分钟，协议采集间隔转换为秒。 */
    master->framePara.dwDataSaveTime = range->dwWinStart;
    master->framePara.byMpPointNum = (uint8)range->wPointNum;
    master->framePara.dwMpCjInterval = range->dwCjInterval * 60;
    return TRUE;
}

static BOOL _SwitchToNext(TMaster *pMaster,uint16 *pwNo)
{//切换到下一个有效序号
	uint16 wI;
	uint8 chl = pMaster->byParalleIndex;
	CSG_METER_T *pcfg;
    TGyCfg gyCfg;
	BOOL bSamePort = FALSE;
	uint8 addr[6] = {0};

	wI	= (uint16)((*pwNo)+1);
	for(;wI<CSG_MAX_MP_NUM;wI++)
	{
		//1、判断该测量点是否在本端口下
		pcfg = pGetMeter(wI);
		if(NULL == pcfg)
			continue;
		if(pcfg->cfg.basic.nport == LLBYTE(pMaster->dwPortOAD))
			bSamePort = TRUE;
		else if((pcfg->cfg.basic.nport == 0x20) && (LLBYTE(pMaster->dwPortOAD) == 0x1F))
			bSamePort = TRUE;
		else
			bSamePort = FALSE;
		if (memcmp(pcfg->cfg.basic.addr.szaddr,addr,6) == 0)//地址全0
			continue;
		if(pcfg->cfg.basic.nvalid  && bSamePort)
		{
			//2、判断该测量点是否在任务配置中
			if(pMaster->tskCfg.szMet[wI>>3] & (1<<(wI&0x07)))
			{
				uint16 protocol = pcfg->cfg.basic.protocol;

				// 网关表管理单元支持规约切换
				if(pcfg->cfg.basic.ntype == 6 && protocol != 3)
				{
					pMaster->ParalleRunInfo[chl].byDualPhase = 1;
				}
				else
					pMaster->ParalleRunInfo[chl].byDualPhase = 0;
#ifdef FUNC_VPP
				if(pcfg->cfg.basic.ncategory == Bin2Bcd(0x30) && protocol == 1)
					protocol = 203;
#endif
				if(GetMGyInfo(protocol,&pMaster->ParalleRunInfo[chl].gyInfo))
				{
					if(pMaster->ParalleRunInfo[chl].gyInfo.fGetCfg)
					{
						pMaster->ParalleRunInfo[chl].gyInfo.fGetCfg(&gyCfg);

						if(gyCfg.wCommIdleTime == 0)
							gyCfg.wCommIdleTime = 50;
						else if(gyCfg.wCommIdleTime > 500)
							gyCfg.wCommIdleTime	= 500;

						if(gyCfg.dwRxDelayMax == 0)
							gyCfg.dwRxDelayMax = 2000;
						else if(gyCfg.dwRxDelayMax > 30000)
							gyCfg.dwRxDelayMax	= 30000;
					}
					else
					{
						gyCfg.wCommIdleTime	= 500;
						gyCfg.dwRxDelayMax	= 3000;
					}
					pMaster->frameCtrl.dwCommIdleTime	= gyCfg.wCommIdleTime;
					if(pMaster->dwPortOAD >= 0x1F)
						pMaster->frameCtrl.dwRxDelayMax = 30000;
					else
						pMaster->frameCtrl.dwRxDelayMax	= gyCfg.dwRxDelayMax;

					*pwNo	= wI;
					break;
				}
				else
				{
					memset(&pMaster->ParalleRunInfo[chl].gyInfo,0,sizeof(TMGyInfo));
				}
			}
		}
	}
	if(wI >= CSG_MAX_MP_NUM)
		*pwNo	= 0xFFFF;

	return (*pwNo != 0xFFFF);
}

static void _ParalleChReset(TMaster *pMaster, uint8 byNo)
{//复位并发通道状态

	if(byNo >= MAX_Paralle_NUM)
		return;
    pMaster->ParalleRunInfo[byNo].mpno = 0xFFFF;
	pMaster->ParalleRunInfo[byNo].dwCJSts = FRAME_STS_IDLE;
	pMaster->ParalleRunInfo[byNo].dwRxDelay = 0;
	pMaster->ParalleRunInfo[byNo].noAckCout = 0;
	pMaster->ParalleRunInfo[byNo].byDualPhase = 0;

	pMaster->ParalleUse[byNo]       = 0;
	memset(pMaster->ParalleRunInfo[byNo].framePara.cj_Flags,0,sizeof(pMaster->ParalleRunInfo[byNo].framePara.cj_Flags));
	if(pMaster->byParalleNum)
	{
		pMaster->byParalleNum--;
	}
}

static BOOL _IsParalleAllIdle(TMaster *pMaster)
{
uint16 i;

	for(i=0; i<MAX_Paralle_NUM; i++)
	{
		if(pMaster->ParalleUse[i] != 0)
			return FALSE;
	}
	return TRUE;
}

BOOL _GetTaskQueueIndex(TTASKSCHED *pSched, uint16 wTaskNo, uint32 dwTaskTime, uint16 *pIndex)
{
	uint16 i;

	for(i=0; i<pSched->task_normal_num; i++)
	{
		if((pSched->task_normal_body[i].tk_id == wTaskNo)
			&& (pSched->task_normal_body[i].tk_base_time == dwTaskTime))
		{
			*pIndex = i;
			return TRUE;
		}
	}
    return FALSE;
}

static uint32 _TaskSched_Ctrl(TMaster *pMaster,uint32 ctlPara,uint32 dwData)
{
	TTASKSCHED *pSched = pGetTaskSched(pMaster->byTaskQueue);
	TTKBODY *pTaskBody;
	uint32 dwRc=0;
	uint16 idx;

	if( !_GetTaskQueueIndex(pSched, pMaster->wTaskNo, pMaster->dwBaseTkTime, &idx) )
		return 0;
	pTaskBody = &pSched->task_normal_body[idx];
	switch(ctlPara)
	{
	case TKCTRL_GETSTATE: //获取任务状态
		dwRc = pTaskBody->state;
        break;
	case TKCTRL_INIT:    //任务初始化
        if(pTaskBody->state == PS_WAIT_CJ)
		{
			pTaskBody->tk_exec_round = 0;
			pTaskBody->tk_recj_round = 0;
			pTaskBody->tk_recj_total_round = 0;
			//clear task backup
			memset(&pTaskBody->tk_bak,0,sizeof(TTKDATABAK));
		}
		pTaskBody->state = PS_WAIT_CJ;
		break;
	case TKCTRL_START:    //任务开始
        pTaskBody->tk_start_time = dwData;
		pTaskBody->tk_end_time   = 0;
        if(pMaster->byTaskQueue==0)
            pTaskBody->tk_curve_window = pMaster->cjMpCfg.bMulti;
        if(pTaskBody->state == PS_SUSPEND)
		{//task recovery

		}
		pTaskBody->state = PS_RUNNING;
		break;
	case TKCTRL_FINISH:   //任务结束
        pTaskBody->tk_end_time = dwData;
		if(pTaskBody->tk_recj_flag)
			pTaskBody->tk_recj_round += 1;
		else
			pTaskBody->tk_exec_round += 1;
		pTaskBody->state = PS_FINISH;
		//		Trace("p_%d_%d task %d ctrl_finish",pPort->byType,pPort->byPhyNo,pMaster->byTaskNo);
		break;
	case TKCTRL_SUSPEND: //任务暂停


		break;
	case TKCTRL_SUSPEND_JUDGE: //任务暂停判断
		if(pTaskBody->tk_allow_preemp)
		{
			//	if((uint32)(dwData - pTaskBody->tk_start_time) >= pSched->task_min_timeslice)
			{
                TTASKSCHED *pExecSched = pGetTaskSched(0);
				if(NULL != pExecSched)
				{
					if(pExecSched->task_normal_num && (pExecSched->task_normal_body[0].tk_xpriority < pTaskBody->tk_xpriority)
						&& (pExecSched->task_normal_body[0].state != PS_FINISH))
					{
						pTaskBody->state = PS_SUSPEND;
						dwRc = 1;
					}
				}
			}
		}
		break;
	default:
		break;
	}

	return dwRc;
}

#ifdef FUNC_VPP
static BOOL _check_cjHitFlag(uint8 *flag,uint32 size)
{
	uint32 i;

	for (i=0;i<size;i++)
	{
		if(flag[i] != 0)
			return TRUE;
	}
	return FALSE;
}
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : _TxMonitor
//	函数功能 : 发送及超时处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年5月31日
//	返 回 值 : void
//	参数说明 : TMaster *pMaster
///////////////////////////////////////////////////////////////
static void _TxMonitor(TMaster *pMaster)
{
TPort *pPort=pGetPort((uint8)pMaster->protocol.dwPortID);
TCommIO *pRx=GetRx();
uint16 wI;
uint8 byTmp=0;
uint32 succId[64]={0};
uint32 bSuspend = FALSE;

    if(gVars.byParaInitIng) //参数初始化过程中，暂停任务调度
        return;

    switch(pMaster->m_collect_status)
	{
    default:
		pMaster->m_collect_status = MSTS_SCHEDLING;
		return ;

	case MSTS_SCHEDLING: //1、任务调度

		if( !GetReadyTaskInfo(pMaster) )
			return ;
		if((pMaster->wTaskNo == 0)||(pMaster->wTaskNo > MASTER_CJ_TASK_NUM))
			return ;
		pMaster->m_collect_status = MSTS_INIT;

	case MSTS_INIT: //2、采集初始化

		pMaster->byParalleIndex = 0;
		pMaster->byParalleNum   = 0;
		pMaster->wSeqMetNo = 0;

		for(wI=0; wI<MAX_Paralle_NUM; wI++)
		{
			_ParalleChReset(pMaster, (uint8)wI);
		}
		pMaster->m_collect_status = MSTS_TASK_SEL;

	case MSTS_TASK_SEL: //3、任务初始化

		if(!SwitchToTask(pMaster->wTaskNo,pMaster->dwBaseTkTime,&pMaster->tskCfg,&pMaster->framePara.byReal_Frz))
		{
			_TaskSched_Ctrl(pMaster,TKCTRL_FINISH,GetSec());
			pMaster->m_collect_status = MSTS_SCHEDLING;
			break;
		}
		//根据已缓存的配置计算多点采集窗口
        if(!_ConfigureTaskCurveRange(pMaster))
        {
            _TaskSched_Ctrl(pMaster,TKCTRL_FINISH,GetSec());
            pMaster->m_collect_status = MSTS_SCHEDLING;
            break;
        }

		pMaster->bReal2Frz = pMaster->framePara.byReal_Frz;
		Init_cj_task(pMaster->wTaskNo,pMaster->dwBaseTkTime,&pMaster->tskCfg);
		pMaster->m_collect_status = MSTS_TASK_EXCE;
		_TaskSched_Ctrl(pMaster,TKCTRL_START,GetSec());
#if(EN_TRACE_LOG)
		app_Trace("p_%d switch to task 0x%02X %s",pPort->wPortNo,pMaster->wTaskNo,ctimestr(0,pMaster->dwBaseTkTime));
#endif
		pMaster->framePara.wTaskNo = pMaster->wTaskNo;
		pMaster->framePara.dwTaskTime = pMaster->dwBaseTkTime;
		pMaster->framePara.wTaskType = pMaster->wTaskType;

	case MSTS_TASK_EXCE: //4、任务执行

        bSuspend = _TaskSched_Ctrl(pMaster,TKCTRL_SUSPEND_JUDGE,pMaster->dwCheckTime);
		//4.1、执行
        if(pPort->wPortNo == PORT_PLC_NO) /* HPLC 0x1F */
		{
			uint8 palIndex = pMaster->byParalleIndex;

			if(pMaster->ParalleUse[palIndex] == 0) /* 并发通道空闲 */
			{
				if ((pMaster->wSeqMetNo != 0xFFFF) && (bSuspend == FALSE)) /* 还有电表未轮询采集且任务不处于挂起状态 */
				{
					if( _SwitchToNext(pMaster, &pMaster->wSeqMetNo) )
					{
						csg_GetMPAddr(pMaster->wSeqMetNo,&pMaster->ParalleRunInfo[palIndex].sa);
						if(pMaster->ParalleRunInfo[palIndex].gyInfo.fInitCJFlag)
						{
							pMaster->ParalleRunInfo[palIndex].gyInfo.fInitCJFlag(pMaster->tskCfg.byDiNum,&pMaster->tskCfg.DiArray[0], \
								pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags,0);
							if(bIsNullBuf(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags,sizeof(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags)))
							{//无可采集标识
								_SkipMeterWithoutRequest(pMaster,pMaster->wSeqMetNo);
							}
						}
#ifdef FUNC_VPP
						if(!_TaskHasCurveData(&pMaster->tskCfg) && !_check_cjHitFlag(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags,sizeof(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags)))
						{
							app_Trace("plc task %d mp %d channel %d no cj data",pMaster->wTaskNo,pMaster->wSeqMetNo,palIndex);					
						}
						else
#endif
						{
							if( !_IsMeterPointCjOK(pMaster,&byTmp,&succId[0]) )
							{//4.2.1、采集失败继续采集，采集成功则跳过
								pMaster->ParalleUse[palIndex] = 1;
								pMaster->byParalleNum++;
								pMaster->ParalleRunInfo[palIndex].mpno = pMaster->wSeqMetNo;
                                _InitPendingMeterFlags(pMaster,&pMaster->ParalleRunInfo[palIndex],byTmp,succId);
#if(EN_TRACE_LOG)
								app_Trace("Init paralle_%d mp %d",palIndex,pMaster->ParalleRunInfo[palIndex].mpno);
#endif
							}
						}
					}
				}
			}

			for(wI=0; wI<MAX_Paralle_NUM; wI++) /* 通道接收超时计算 */
			{
				if(pMaster->ParalleUse[wI] && (pMaster->ParalleRunInfo[wI].dwCJSts == FRAME_STS_RXING))
				{
					pMaster->ParalleRunInfo[wI].dwRxDelay += TIME_COMM_IDLE;
				}
			}

			if(pMaster->ParalleUse[palIndex]) /* 并发通道采集中 */
			{
				if(pMaster->ParalleRunInfo[palIndex].mpno == 0xFFFF) /* 不应出现此情况 */
				{
					_ParalleChReset(pMaster,palIndex);
					Trace("paralle_%d error mp lose !!!",palIndex);
				}
				else
				{
					switch(pMaster->ParalleRunInfo[palIndex].dwCJSts)
					{
					case FRAME_STS_RXING:
						if(pRx->WritePtr && (pMaster->ParalleRunInfo[palIndex].dwRxDelay >= pMaster->frameCtrl.dwCommIdleTime))
						{
							byTmp = 1;
						}
						else if(pMaster->ParalleRunInfo[palIndex].dwRxDelay >= pMaster->frameCtrl.dwRxDelayMax)
							byTmp = 2;
						else
							break; //continue to wait
						pMaster->ParalleRunInfo[palIndex].dwCJSts = FRAME_STS_IDLE;
						ResetRxdPtr(&pMaster->protocol);
					default:
						if( __masterTxMonitor(palIndex) )
						{
							pMaster->ParalleRunInfo[palIndex].dwCJSts	= FRAME_STS_RXING;
							pMaster->ParalleRunInfo[palIndex].dwRxDelay = 0;
							pMaster->ParalleRunInfo[palIndex].sendTime = GetRSecs();
						}
						else
						{
#if(EN_TRACE_LOG)
							app_Trace("paralle_%d mp %d cjover release ...",palIndex,pMaster->ParalleRunInfo[palIndex].mpno);
#endif
							// 网关表管理单元支持规约切换
							if(pMaster->ParalleRunInfo[palIndex].byDualPhase == 1)
							{
								TMGyInfo gyInfo698;
								if(GetMGyInfo(3, &gyInfo698))
								{
									pMaster->ParalleRunInfo[palIndex].gyInfo = gyInfo698;
									pMaster->ParalleRunInfo[palIndex].dwCJSts = FRAME_STS_IDLE;
									pMaster->ParalleRunInfo[palIndex].dwRxDelay = 0;
									pMaster->ParalleRunInfo[palIndex].noAckCout = 0;
									pMaster->ParalleRunInfo[palIndex].byDualPhase = 2;
									memset(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags,0,sizeof(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags));
									if(pMaster->ParalleRunInfo[palIndex].gyInfo.fInitCJFlag)
										pMaster->ParalleRunInfo[palIndex].gyInfo.fInitCJFlag(pMaster->tskCfg.byDiNum,&pMaster->tskCfg.DiArray[0],
											pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags,0);
									if(bIsNullBuf(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags,sizeof(pMaster->ParalleRunInfo[palIndex].framePara.cj_Flags)))
										_SkipMeterWithoutRequest(pMaster,pMaster->ParalleRunInfo[palIndex].mpno);
									ResetRxdPtr(&pMaster->protocol);
								}
								else
								{
									pMaster->ParalleRunInfo[palIndex].byDualPhase = 0;
									_FreshTaskCJStatus(pMaster->wTaskNo,pMaster->dwBaseTkTime,pMaster->ParalleRunInfo[palIndex].mpno);
									_ParalleChReset(pMaster,palIndex);
								}
							}
							else
							{
								_FreshTaskCJStatus(pMaster->wTaskNo,pMaster->dwBaseTkTime,pMaster->ParalleRunInfo[palIndex].mpno);
								_ParalleChReset(pMaster,palIndex);
							}
						}
						break;
					}
				}
			}

			pMaster->byParalleIndex = (palIndex+1)%MAX_Paralle_NUM; /* 执行下一通道 */

			//4.1.x、测量点全部采集后，等待并发通道空闲，切下一任务
			if((pMaster->wSeqMetNo == 0xFFFF) || bSuspend)
			{
				if( _IsParalleAllIdle(pMaster) )
				{
					pMaster->m_collect_status = MSTS_SCHEDLING;
					_TaskSched_Ctrl(pMaster,TKCTRL_FINISH,GetSec());
				}
			}
		}
		else /* RS485 & Wireless */
		{
			pMaster->byParalleIndex = 0; /* 固定使用0通道 */
			if(pMaster->ParalleUse[0] == 0)
			{
				if(_SwitchToNext(pMaster, &pMaster->wSeqMetNo))
				{
#if(EN_TRACE_LOG)
					Trace("p_%d single_chl switch to mp %d",pPort->wPortNo,pMaster->wSeqMetNo);
#endif
					csg_GetMPAddr(pMaster->wSeqMetNo,&pMaster->ParalleRunInfo[0].sa);
					if(pMaster->ParalleRunInfo[0].gyInfo.fInitCJFlag)
					{
						pMaster->ParalleRunInfo[0].gyInfo.fInitCJFlag(pMaster->tskCfg.byDiNum,&pMaster->tskCfg.DiArray[0], \
							pMaster->ParalleRunInfo[0].framePara.cj_Flags,0);
						if(bIsNullBuf(pMaster->ParalleRunInfo[0].framePara.cj_Flags,sizeof(pMaster->ParalleRunInfo[0].framePara.cj_Flags)))
						{//无可采集标识
							_SkipMeterWithoutRequest(pMaster,pMaster->wSeqMetNo);
						}
#ifdef FUNC_LVTS
						if(pMaster->wSeqMetNo >= 1640 && pMaster->wSeqMetNo <= 1651)
						{//分支感应模块测量点不参与采集任务，直接置位
							_SetTaskCJStatusOK(pMaster->wTaskNo,pMaster->dwBaseTkTime,pMaster->wSeqMetNo);
						}

						if(pMaster->tskCfg.isAllMet == 1)//当前任务为测量点全采集，分支测量点不参与
						{
							if(pMaster->wSeqMetNo >= 1600 && pMaster->wSeqMetNo <= 1611)
							{
								_SetTaskCJStatusOK(pMaster->wTaskNo,pMaster->dwBaseTkTime,pMaster->wSeqMetNo);
							}
						}
						else//其他任务
						{
							if (pMaster->wSeqMetNo >= 1600 && pMaster->wSeqMetNo <= 1611)
							{
								// 检测分支测量点是否被屏蔽，屏蔽则不参与采集，由业务APP采集
								if(FzStatus.Fzmp_Regisvalid & (1 << (pMaster->wSeqMetNo - 1600)))
								{
									_SetTaskCJStatusOK(pMaster->wTaskNo,pMaster->dwBaseTkTime,pMaster->wSeqMetNo);
								}
							}

						}
#endif
					}
#ifdef FUNC_VPP
					if(!_TaskHasCurveData(&pMaster->tskCfg) && !_check_cjHitFlag(pMaster->ParalleRunInfo[0].framePara.cj_Flags,sizeof(pMaster->ParalleRunInfo[0].framePara.cj_Flags)))
					{
						pMaster->wSeqMetNo = 0;
						pMaster->m_collect_status = MSTS_SCHEDLING;
						_TaskSched_Ctrl(pMaster,TKCTRL_FINISH,GetSec());
						app_Trace("task %d mp %d no cj data",pMaster->wTaskNo,pMaster->wSeqMetNo);
					}
					else
#endif
					{
						if( !_IsMeterPointCjOK(pMaster,&byTmp,&succId[0]) )
						{//4.2.1、采集失败继续采集，采集成功则跳过
							pMaster->ParalleUse[0]      = 1;
							pMaster->ParalleRunInfo[0].mpno = pMaster->wSeqMetNo;
                                _InitPendingMeterFlags(pMaster,&pMaster->ParalleRunInfo[0],byTmp,succId);
						}
					}
				}
				else
				{
					pMaster->wSeqMetNo = 0;
					pMaster->m_collect_status   = MSTS_SCHEDLING;
					_TaskSched_Ctrl(pMaster,TKCTRL_FINISH,GetSec());
#if(EN_TRACE_LOG)
					Trace("p_%d task %d single_chl collect finish",pPort->wPortNo,pMaster->wTaskNo);
#endif
				}
			}
			if(pMaster->ParalleUse[0])
			{
				switch(pMaster->ParalleRunInfo[0].dwCJSts)
				{
				case FRAME_STS_RXING:
					pMaster->ParalleRunInfo[0].dwRxDelay += TIME_COMM_IDLE;
					if(pRx->WritePtr && (pMaster->ParalleRunInfo[0].dwRxDelay >= pMaster->frameCtrl.dwCommIdleTime))
					{
						byTmp = 1;
					}
					else if(pMaster->ParalleRunInfo[0].dwRxDelay >= pMaster->frameCtrl.dwRxDelayMax)
						byTmp = 2;
					else
						break; //continue to wait
					pMaster->ParalleRunInfo[0].dwCJSts = FRAME_STS_IDLE;
					ResetRxdPtr(&pMaster->protocol);
				default:
					if( __masterTxMonitor(0) )
					{
						pMaster->ParalleRunInfo[0].dwCJSts	 = FRAME_STS_RXING;
						pMaster->ParalleRunInfo[0].dwRxDelay = 0;
						pMaster->ParalleRunInfo[0].sendTime = GetRSecs();
					}
					else
					{
						if(pMaster->ParalleRunInfo[0].byDualPhase == 1)
						{
							TMGyInfo gyInfo698;
							if(GetMGyInfo(3, &gyInfo698))
							{
								pMaster->ParalleRunInfo[0].gyInfo = gyInfo698;
								pMaster->ParalleRunInfo[0].dwCJSts = FRAME_STS_IDLE;
								pMaster->ParalleRunInfo[0].dwRxDelay = 0;
								pMaster->ParalleRunInfo[0].noAckCout = 0;
								pMaster->ParalleRunInfo[0].byDualPhase = 2;
								memset(pMaster->ParalleRunInfo[0].framePara.cj_Flags,0,sizeof(pMaster->ParalleRunInfo[0].framePara.cj_Flags));
								if(pMaster->ParalleRunInfo[0].gyInfo.fInitCJFlag)
									pMaster->ParalleRunInfo[0].gyInfo.fInitCJFlag(pMaster->tskCfg.byDiNum,&pMaster->tskCfg.DiArray[0],
										pMaster->ParalleRunInfo[0].framePara.cj_Flags,0);
								if(bIsNullBuf(pMaster->ParalleRunInfo[0].framePara.cj_Flags,sizeof(pMaster->ParalleRunInfo[0].framePara.cj_Flags)))
									_SkipMeterWithoutRequest(pMaster,pMaster->ParalleRunInfo[0].mpno);
								ResetRxdPtr(&pMaster->protocol);
							}
							else
							{
								pMaster->ParalleRunInfo[0].byDualPhase = 0;
								_FreshTaskCJStatus(pMaster->wTaskNo,pMaster->dwBaseTkTime,pMaster->ParalleRunInfo[0].mpno);
								_ParalleChReset(pMaster,0);
							}
						}
						else
						{
							_FreshTaskCJStatus(pMaster->wTaskNo,pMaster->dwBaseTkTime,pMaster->ParalleRunInfo[0].mpno);
							_ParalleChReset(pMaster,0);
						}
					}
					break;
				}
			}
		}
		break;
	}
}

BOOL smeter_getInfo(uint16 wPortNo,uint32 dwPortOAD,TSmeterReportData *pData)
{
	TSmeterRxDataCtrl *pRxDataCtrl=&gSmeterRxDataCtrl;
	uint8 index;
	uint8 portid = LLBYTE(dwPortOAD);
	BOOL bRc = FALSE;

	if(wPortNo >= ArraySize(pRxDataCtrl->r_pos))
	{
		Trace("smeter_getinfo err!! %d",wPortNo);
		return FALSE;
	}
	os_SEM_P(_PV_SmeterRxCtrl);
	if(pRxDataCtrl->w_pos != pRxDataCtrl->r_pos[wPortNo])
	{
		index = pRxDataCtrl->r_pos[wPortNo]%MAX_SMETER_RPT_NUM;
		if(pRxDataCtrl->dataArry[index].portid == portid)
		{
			memcpy((uint8*)pData,(uint8*)&pRxDataCtrl->dataArry[index],sizeof(TSmeterReportData));
			pRxDataCtrl->r_pos[wPortNo]++;
			bRc = TRUE;
		}
		else
		{
			pRxDataCtrl->r_pos[wPortNo]++;
		}
	}
	os_SEM_V(_PV_SmeterRxCtrl);

	return bRc;
}

static BOOL _channel_getSendTime(TMaster *pMaster,uint8 index,uint32 *sendTime)
{
	if(index>=MAX_Paralle_NUM)
		return FALSE;
	if(sendTime)
		*sendTime = pMaster->ParalleRunInfo[index].sendTime;
	return TRUE;
}

static void _RxMonitor(TMaster *pMaster)
{
	TSmeterReportData Sdata;

	if(smeter_getInfo(pMaster->protocol.wPortNo,pMaster->dwPortOAD,&Sdata))
	{
		if(pMaster->protocol.m_Rxd.WritePtr >= pMaster->protocol.m_Rxd.BufSize)
		{
			pMaster->protocol.m_Rxd.ReadPtr	= 0;
			pMaster->protocol.m_Rxd.WritePtr	= 0;
		}
		if(pMaster->protocol.m_Rxd.ReadPtr >= pMaster->protocol.m_Rxd.WritePtr)
		{
			pMaster->protocol.m_Rxd.ReadPtr	= 0;
			pMaster->protocol.m_Rxd.WritePtr	= 0;
		}
		if((pMaster->protocol.m_Rxd.WritePtr + Sdata.datalen) < pMaster->protocol.m_Rxd.BufSize)
		{
			memcpy(&pMaster->protocol.m_Rxd.Buf[pMaster->protocol.m_Rxd.WritePtr],Sdata.data,Sdata.datalen);
			pMaster->protocol.m_Rxd.WritePtr += Sdata.datalen;
			pMaster->protocol.m_dwNoDataDelay = 0;
			pMaster->protocol.m_dwHaveRxdFm = 1;
		}
	}
	else
		pMaster->protocol.m_dwHaveRxdFm = 0;
	if(pMaster->protocol.m_dwHaveRxdFm)
	{
		uint8 index;
		TSA sa;
        uint8 k=0;
		uint8 *pBuf=&pMaster->protocol.m_Rxd.Buf[pMaster->protocol.m_Rxd.ReadPtr];
		uint32 dwRc,dwOffset;
		pMaster->dwRxDelay = 0;
		//TODO
		for(k=0;k<8;k++)
		{
			if(pMaster->protocol.m_Rxd.Buf[pMaster->protocol.m_Rxd.ReadPtr+k] == 0x68)
				break;
		}	
		dwRc	= Search645_07Frame(0,TRUE,pBuf,(uint32)(pMaster->protocol.m_Rxd.WritePtr-pMaster->protocol.m_Rxd.ReadPtr),&dwOffset);
		if((dwRc & FM_SHIELD) == FM_OK)
		{
			memcpy(sa.addr,&pBuf[dwOffset+1],6);
		}
		else
		{
			if((uint8)pBuf[4+k] & BIT5) //有扩展逻辑地址
				memcpy(sa.addr,&pBuf[6+k],6);
			else
				memcpy(sa.addr,&pBuf[5+k],6);
		}
		
	//	memcpy(sa.addr,&pMaster->protocol.m_Rxd.Buf[pMaster->protocol.m_Rxd.ReadPtr+1+k],6);
		if(_addr2Channel2(pMaster,&sa,&index))
		{
			uint32 sendTime;
			uint16 mpno;
			
			if(csg_MPAddr2No(sa.addr,&mpno)&&_channel_getSendTime(pMaster,index,&sendTime))
			{//获取收发延时时间
				dport_freshDelay(mpno,(uint32)(GetRSecs() - sendTime));
			}
			_Master_RxMonitor2(index,FALSE);
		}
	}
}

static void _OnEvent(uint32 dwEventID)
{
	TMaster *pMaster=os_GethApp();


	if(dwEventID & (MEV_COMMIDLE))
	{//收到空闲消息则检查发送处理(空闲消息的的时间固定)
		_TxMonitor(pMaster);
	}
	_RxMonitor(pMaster);
	pMaster->protocol.fEventMonitor(&pMaster->protocol,dwEventID);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetReadyTaskInfo
//	函数功能 : 获取当前端口应该执行的任务
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年4月10日
//	返 回 值 : BOOL
//	参数说明 : [IN] pMaster
///////////////////////////////////////////////////////////////
BOOL GetReadyTaskInfo(TMaster *pMaster)
{
	uint16 i;
	uint16 eIdx,bExecFlag = FALSE;
	uint16 rIdx,bRecjFlag = FALSE;

	if(pMaster->taskExecQueue.is_task_updating || pMaster->taskRecjQueue.is_task_updating)
		return FALSE;
	pMaster->wTaskNo = 0xFFFF;
	//1、检索执行队列
	for(i=0; i<pMaster->taskExecQueue.task_normal_num; i++)
	{
		if(pMaster->taskExecQueue.task_normal_body[i].state < PS_FINISH)
		{
			eIdx = i;
			bExecFlag = TRUE;
			break;
		}
	}
	//2、检索补采队列
	for(i=0; i<pMaster->taskRecjQueue.task_normal_num; i++)
	{
		if(pMaster->taskRecjQueue.task_normal_body[i].state < PS_FINISH)
		{
			rIdx = i;
			bRecjFlag = TRUE;
			break;
		}
	}
	//3、执行队列与补采队列交替执行（补采任务优先级高时）
	if(bExecFlag && bRecjFlag)
	{
		if(pMaster->byTaskQueue == 0)
		{
			if(pMaster->taskRecjQueue.task_normal_body[0].tk_xpriority < pMaster->taskExecQueue.task_normal_body[0].tk_xpriority)
			{
				bExecFlag = FALSE;
			}
		}
	}
    if(bExecFlag)
	{
		pMaster->byTaskQueue  = 0;
		pMaster->wTaskNo     = pMaster->taskExecQueue.task_normal_body[eIdx].tk_id;
		pMaster->wTaskType   = pMaster->taskExecQueue.task_normal_body[eIdx].tk_type;
		pMaster->dwBaseTkTime = pMaster->taskExecQueue.task_normal_body[eIdx].tk_base_time;
		pMaster->taskExecQueue.task_normal_body[eIdx].tk_recj_flag = 0;
		pMaster->taskRecjQueue.recent_sched_time = pMaster->dwCheckTime;
		return TRUE;
	}
	else if(bRecjFlag)
	{
		pMaster->byTaskQueue  = 1;
		pMaster->wTaskNo     = pMaster->taskRecjQueue.task_normal_body[rIdx].tk_id;
		pMaster->wTaskType   = pMaster->taskRecjQueue.task_normal_body[rIdx].tk_type;
		pMaster->dwBaseTkTime = pMaster->taskRecjQueue.task_normal_body[rIdx].tk_base_time;
		pMaster->taskRecjQueue.task_normal_body[rIdx].tk_recj_flag = 1;
		pMaster->taskRecjQueue.recent_sched_time = pMaster->dwCheckTime;
		return TRUE;
	}

	return FALSE;
}

TTASKSCHED* pGetTaskSched(uint8 byType)
{//获取端口任务队列
	TMaster *pMaster=os_GethApp();

	if(NULL != pMaster)
	{
		if(byType)
			return &pMaster->taskRecjQueue;
		else
			return &pMaster->taskExecQueue;
	}
	return NULL;
}

// 比较两个TTKBODY的信息，返回排序结果
// 返回1表示a应该排在b后面
// 返回-1表示a应该排在b前面
// 返回0表示两者相等
static int compare_tkbody(TTKBODY *a, TTKBODY *b) 
{
    if(a->tk_xpriority < b->tk_xpriority) 
	{
        return -1;  
    } 
	else if(a->tk_xpriority > b->tk_xpriority) 
	{
        return 1;  
    } 
	else 
	{//优先级相等时
		
		//针对日冻结，tk_base_time越大，优先级越高（广东反向测试1000只测量点日冻结采集时修改 202604）
		if(a->tk_dt_type != b->tk_dt_type)
			return 0;
		if(a->tk_dt_type != REQ_DFRZ)
			return 0;
		
		if(a->tk_base_time > b->tk_base_time) 
		{
			return -1;  
		} 
		else if(a->tk_base_time < b->tk_base_time) 
		{
			return 1;   
		} 
		else 
		{
			return 0;   // 完全相等
		}	
    }
}

void SortTaskList(TTKBODY *pBodyList,uint16 wNum)
{
uint16 i,j;

	/* sort by priority */
	if(wNum)
	{
		for (i = 0; i < wNum-1; i++)
		{
			for (j = 0; j < wNum-1-i; j++)
			{
			//	if(pBodyList[j].tk_xpriority > pBodyList[j+1].tk_xpriority)
				if(compare_tkbody(&pBodyList[j+1],&pBodyList[j]) < 0)
				{
					TTKBODY tbody;
					memset(&tbody,0,sizeof(TTKBODY));
					memcpy(&tbody, &pBodyList[j], sizeof(TTKBODY));
					memcpy(&pBodyList[j], &pBodyList[j+1], sizeof(TTKBODY));
					memcpy(&pBodyList[j+1], &tbody, sizeof(TTKBODY));
				}
			}
		}
	}
}

static void CleanTaskQueue(TTASKSCHED *pSched)
{
	//1.1、优先级排序
	if(pSched->task_normal_num > MAX_SCHED_NORM_TASK)
		pSched->task_normal_num = MAX_SCHED_NORM_TASK;
	SortTaskList(&pSched->task_normal_body[0],pSched->task_normal_num);
	//1.2、删除最低优先级的
	if(pSched->task_normal_num)
	{
		memset(&pSched->task_normal_body[pSched->task_normal_num-1],0,sizeof(TTKBODY));
		pSched->task_normal_num--;
		Trace("clean normal task %d",pSched->task_normal_body[pSched->task_normal_num].tk_id);
	}
}

static BOOL _AddToTaskQueue(HPARA hPort,uint8 byType,TTKBODY *pBody)
{
	TTASKSCHED *pSched = pGetTaskSched(byType);
	uint16 i;

	//1.1、先检查是否存在相同任务
	for(i=0; i<pSched->task_normal_num; i++)
	{
		if(pBody->tk_id == 519)
		{
			if(pBody->tk_id == pSched->task_normal_body[i].tk_id)
			{
				return FALSE;
			}
		}
		else
		{
			if((pBody->tk_id == pSched->task_normal_body[i].tk_id)
				&& (pBody->tk_base_time == pSched->task_normal_body[i].tk_base_time))
			{
				return FALSE;
			}
		}
	}
	//1.2、如果队列满，删除一个
	if(pSched->task_normal_num >= MAX_SCHED_NORM_TASK)
		CleanTaskQueue(pSched);
	//1.3、添加到最后
	if(pSched->task_normal_num < MAX_SCHED_NORM_TASK)
	{
		memcpy(&pSched->task_normal_body[pSched->task_normal_num],pBody,sizeof(TTKBODY));
		pSched->task_normal_num++;
	}
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sub_AdjustExecTaskList
//	函数功能 : 执行任务调度主逻辑
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年4月10日
//	返 回 值 : BOOL
//	参数说明 : [IN] pSched
///////////////////////////////////////////////////////////////
static void _sub_AdjustExecTaskList(HPARA hPort,TTASKSCHED *pSched,uint32 dwTime)
{
TPort *pPort=(TPort *)hPort;
TCSGXTaskCfg cfg;
TTKBODY *pBodyList,body;
TTime tTime,tTime2;
uint32 dwNowMin,dwTmp;
uint16 wInterv;
uint16 i,j,cycle;
uint16 wNum;

	GetTime(&tTime);
	dwNowMin = Time2Min(&tTime);
	pBodyList = &pSched->task_normal_body[0];
	wNum = min(pSched->task_normal_num,MAX_SCHED_NORM_TASK);
	for(i=0; i<wNum; i++)
	{
		//1.1、删除已经无效的任务
		if(pBodyList[i].tk_id == 0)
		{
			pBodyList[i].state = PS_INVALID;
//			Trace("p_%d exec task %d invalid del",pPort->wPortNo,pBodyList[i].tk_id);
			continue;
		}
		task_get_csgxxtask_cfg(pBodyList[i].tk_id,&cfg);
        if(!cfg.byIsValid)
		{
			pBodyList[i].state = PS_INVALID;
//			Trace("p_%d exec task %d invalid del",pPort->wPortNo,pBodyList[i].tk_id);
			continue;
		}
		//1.2、删除因往回校时导致的未来任务
		if(pBodyList[i].tk_base_time > dwNowMin)
		{
			pBodyList[i].state = PS_INVALID;
//			Trace("p_%d exec task %d time back del %d %d",pPort->wPortNo,pBodyList[i].tk_id,pBodyList[i].tk_base_time,dwNowMin);
			continue;
		}
		//1.3、删除执行结束的任务
		if(pBodyList[i].state == PS_FINISH)
		{
			pBodyList[i].state = PS_INVALID;
			if( !IsTaskExecSuccess(pPort,pBodyList[i].tk_id,pBodyList[i].tk_base_time) )
			{//1.3.1、任务结束但还有表计未采集成功的加入补采队列
				memset((uint8*)&body,0,sizeof(TTKBODY));
				memcpy((uint8*)&body,(uint8*)&pBodyList[i],sizeof(TTKBODY));
				body.state = PS_WAIT_CJ;
				body.tk_start_time  = 0;
				body.tk_vip_ack_time= 0;
				body.tk_arrive_time = dwTime;
				_AddToTaskQueue(pPort,1,&body);
				_SetHisTaskStatus(pPort,pBodyList[i].tk_id,pBodyList[i].tk_base_time,dwTime,TASK_EXEC_FAIL);
#if(EN_TRACE_LOG)
				app_Trace("p_%d exec task %d %s finish to recj",pPort->wPortNo,pBodyList[i].tk_id,ctimestr(0,pBodyList[i].tk_base_time));
#endif
			}
			else
			{
				_SetHisTaskStatus(pPort,pBodyList[i].tk_id,pBodyList[i].tk_base_time,dwTime,TASK_EXEC_SUCCESS);
#if(EN_TRACE_LOG)
				app_Trace("p_%d exec task %d %s finish success",pPort->wPortNo,pBodyList[i].tk_id,ctimestr(0,pBodyList[i].tk_base_time));
#endif
			}
			continue;
		}
		//1.4、删除部分跨周期任务
        if(pBodyList[i].tk_interv == 1)
            cycle = 3; //1.3.1、保留最近3个周期的1分钟任务
		else if(pBodyList[i].tk_interv < 15)
			cycle = 3; //1.3.2、保留最近3个周期的5分钟任务（实时转存，实际保留当前即可，为了少漏点，上同）
		else if(pBodyList[i].tk_interv == 15)
			cycle = 3;
		else
			cycle = 2; //1.3.3、保留最近2个周期的任务
		if(pBodyList[i].tk_interv)
		{
			wInterv = pBodyList[i].tk_interv;
			if(wInterv == 0xFFFF)
			{
				Min2Time(pBodyList[i].tk_base_time,&tTime2);
				if(tTime2.Mon != tTime.Mon)
				{//1.4.1、跨周期月任务不补采了
					if(pBodyList[i].state != PS_RUNNING)
					{
						pBodyList[i].state = PS_INVALID;
						continue;
					}
				}
			}
			else
			{
				dwTmp = (uint32)((dwNowMin/wInterv)*wInterv - cycle*wInterv);
				if(pBodyList[i].tk_base_time <= dwTmp)
				{
					if(pBodyList[i].state != PS_RUNNING)
					{
						
						pBodyList[i].state = PS_INVALID;
					/*	{//1.4.2、先加入补采队列
							memset((uint8*)&body,0,sizeof(TTKBODY));
							memcpy((uint8*)&body,(uint8*)&pBodyList[i],sizeof(TTKBODY));
							body.state = PS_WAIT_CJ;
							body.tk_start_time  = 0;
							body.tk_vip_ack_time= 0;
							body.tk_arrive_time = dwTime;
							_AddToTaskQueue(pPort,1,&body);
						} */
#if(EN_TRACE_LOG)
						app_Trace("p_%d exec task %d %s cycle limit to recj",pPort->wPortNo,pBodyList[i].tk_id,ctimestr(0,pBodyList[i].tk_base_time));
#endif
						continue;
					}
				}
			}
		}
	}

	for(i=0; i<wNum; i++)
	{
		if(pBodyList[i].state == PS_INVALID)
		{
			memset((uint8*)&pBodyList[i],0,sizeof(TTKBODY));
			for(j=i+1; j<wNum; j++)
			{
				if(pBodyList[j].state != PS_INVALID)
				{
					memcpy(&pBodyList[i],&pBodyList[j],sizeof(TTKBODY));
					pBodyList[j].state = PS_INVALID;
					break;
				}
			}
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sub_AdjustRecjTaskList
//	函数功能 : 补采任务调度主逻辑
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年4月10日
//	返 回 值 : BOOL
//	参数说明 : [IN] pSched
///////////////////////////////////////////////////////////////
static void _sub_AdjustRecjTaskList(HPARA hPort,TTASKSCHED *pSched,uint32 dwTime)
{
TPort *pPort=(TPort *)hPort;
TCSGXTaskCfg cfg;
TTKBODY *pBodyList;
TTime tTime,tTime2;
uint32 dwNowMin,dwTmp;
uint16 wInterv;
uint16 i,j;
uint16 wNum;
uint8 max_recj_round;

	GetTime(&tTime);
	dwNowMin = Time2Min(&tTime);
	pBodyList = &pSched->task_normal_body[0];
	wNum = min(pSched->task_normal_num,MAX_SCHED_NORM_TASK);
	for(i=0; i<wNum; i++)
	{
		//1.1、删除已经无效的任务
		if(pBodyList[i].tk_id == 0)
		{
			pBodyList[i].state = PS_INVALID;
			Trace("p_%d recj task %d invalid del",pPort->wPortNo,pBodyList[i].tk_id);
			continue;
		}
		task_get_csgxxtask_cfg(pBodyList[i].tk_id,&cfg);
        if(!cfg.byIsValid)
		{
			pBodyList[i].state = PS_INVALID;
//			Trace("p_%d recj task %d invalid del",pPort->wPortNo,pBodyList[i].tk_id);
			continue;
		}
		//1.2、删除因往回校时导致的未来任务
		if(pBodyList[i].tk_base_time > dwNowMin)
		{
			pBodyList[i].state = PS_INVALID;
//			Trace("p_%d recj task %d time back del %d %d",pPort->wPortNo,pBodyList[i].tk_id,pBodyList[i].tk_base_time,dwNowMin);
			continue;
		}
		//1.3、删除无法进行补抄的任务
		if(pBodyList[i].tk_interv)
		{
			BOOL bRc = FALSE;
			wInterv = pBodyList[i].tk_interv;
			if(wInterv == 0xFFFF)
			{
				Min2Time(pBodyList[i].tk_base_time,&tTime2);
				if(tTime2.Mon != tTime.Mon)
					bRc = TRUE;
			}
			else
			{
				if(pBodyList[i].tk_base_time != (dwNowMin/wInterv)*wInterv)
					bRc = TRUE;
			}
			if(bRc)
			{//非当前周期
				if(pBodyList[i].state != PS_RUNNING)
				{
					if(pBodyList[i].tk_type == TT_DATA_CJ)
					{
						if(pBodyList[i].tk_dt_type == REQ_REAL)
						{
							pBodyList[i].state = PS_INVALID;
#if(EN_TRACE_LOG)
							app_Trace("p_%d recj task %d unable del interv %d %s at %s",pPort->wPortNo,pBodyList[i].tk_id,pBodyList[i].tk_interv,ctimestr(0,pBodyList[i].tk_base_time),ctimestr(0,dwNowMin));
#endif
							continue;
						}
					}
					else
					{
						pBodyList[i].state = PS_INVALID;
#if(EN_TRACE_LOG)
						app_Trace("p_%d recj task %d unable del interv %d %s at %s",pPort->wPortNo,pBodyList[i].tk_id,pBodyList[i].tk_interv,ctimestr(0,pBodyList[i].tk_base_time),ctimestr(0,dwNowMin));
#endif
						continue;
					}
				}
			}
		}
        //1.4、删除长时间未被调度的任务
		if(dwNowMin >= pBodyList[i].tk_arrive_time)
		{
			if((pBodyList[i].tk_start_time==0) && (dwNowMin-pBodyList[i].tk_arrive_time) >= 1440)
			{
				pBodyList[i].state = PS_INVALID;
#if(EN_TRACE_LOG)
				app_Trace("p_%d recj task %d timeout arrive %s %s ",pPort->wPortNo,pBodyList[i].tk_id,ctimestr(0,pBodyList[i].tk_arrive_time),ctimestr(0,dwNowMin));
#endif
				continue;
			}
			if(pBodyList[i].state != PS_RUNNING)
			{
				if(pBodyList[i].tk_start_time && pBodyList[i].tk_end_time && (dwNowMin-pBodyList[i].tk_end_time/60) >= 1440)
				{
					pBodyList[i].state = PS_INVALID;
#if(EN_TRACE_LOG)
					app_Trace("p_%d recj task %d timeout start %s %s",pPort->wPortNo,pBodyList[i].tk_id,ctimestr(0,pBodyList[i].tk_start_time/60),ctimestr(0,dwNowMin));
#endif
					continue;
				}
			}
		}
		//1.5、删除采集成功或者已经补抄多轮的任务
		if(pBodyList[i].state == PS_FINISH)
		{
			if(IsTaskExecSuccess(pPort,pBodyList[i].tk_id,pBodyList[i].tk_base_time))
			{
				pBodyList[i].state = PS_INVALID;
                _SetHisTaskStatus(pPort,pBodyList[i].tk_id,pBodyList[i].tk_base_time,dwTime,TASK_EXEC_SUCCESS);
#if(EN_TRACE_LOG)
				app_Trace("p_%d recj task %d %s success del at %s",pPort->wPortNo,pBodyList[i].tk_id,ctimestr(0,pBodyList[i].tk_base_time),ctimestr(0,dwNowMin));
#endif
			}
			else
			{
				max_recj_round = pBodyList[i].tk_vip_flag ? 3 : 2;

				if(pBodyList[i].tk_recj_round >= max_recj_round)
				{
					pBodyList[i].state = PS_INVALID;
					_SetHisTaskStatus(pPort,pBodyList[i].tk_id,pBodyList[i].tk_base_time,dwTime,TASK_EXEC_FAIL);
#if(EN_TRACE_LOG)
					app_Trace("p_%d recj task %d %s round del at %s",pPort->wPortNo,pBodyList[i].tk_id,ctimestr(0,pBodyList[i].tk_base_time),ctimestr(0,dwNowMin));
#endif
				}
				else
				{
					pBodyList[i].state = PS_WAIT_RECJ;
#if(EN_TRACE_LOG)
					app_Trace("p_%d recj task %d round  %d",pPort->wPortNo,pBodyList[i].tk_id,pBodyList[i].tk_recj_round);
#endif
				}
			}
		}
	}
    if(wNum > MAX_SCHED_SING_TASK)
	{//2、删除队列中数量过多的单个任务
		uint8 TaskNum[MASTER_CJ_TASK_NUM+1]={0};
		uint16 minIndex = 0;
		//2.1、计算各任务当前数量
		for(i=0; i<wNum; i++)
		{
			if(pBodyList[i].state == PS_INVALID)
				continue;
			if((pBodyList[i].tk_id == 0) || (pBodyList[i].tk_id > MASTER_CJ_TASK_NUM))
				continue;
			TaskNum[pBodyList[i].tk_id]++;
		}
		//2.2、任务数量超限后，删除最早达到的任务
		dwTmp = 0xFFFFFFFF;
		for(j=0; j<MASTER_CJ_TASK_NUM+1; j++)
		{
			if(TaskNum[j] > MAX_SCHED_SING_TASK)
			{
				for(i=0; i<wNum; i++)
				{
					if(pBodyList[i].state == PS_INVALID)
						continue;
					if(pBodyList[i].tk_id != j)
						continue;
					if(pBodyList[i].tk_arrive_time < dwTmp)
					{
						dwTmp = pBodyList[i].tk_arrive_time;
						minIndex = i;
					}
				}
				if(pBodyList[minIndex].state != PS_RUNNING)
				{
					pBodyList[minIndex].state = PS_INVALID;
					Trace("p_%d recj sing task %d del %d ",pPort->wPortNo,pBodyList[minIndex].tk_id,pBodyList[minIndex].tk_base_time);
				}
			}
		}
	}

	for(i=0; i<wNum; i++)
	{
		if(pBodyList[i].state == PS_INVALID)
		{
			memset((uint8*)&pBodyList[i],0,sizeof(TTKBODY));
			for(j=i+1; j<wNum; j++)
			{
				if(pBodyList[j].state != PS_INVALID)
				{
					memcpy(&pBodyList[i],&pBodyList[j],sizeof(TTKBODY));
					pBodyList[j].state = PS_INVALID;
					break;
				}
			}
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _AdjustTaskQueue
//	函数功能 : 调整任务队列
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年4月12日
//	返 回 值 : uint32
//	参数说明 : [IN] hPort
//           : [IN] byType 0-执行队列 1-补采队列
//           : [IN] dwTime 当前时间（分）
///////////////////////////////////////////////////////////////
static void _AdjustTaskQueue(HPARA hPort,uint8 byType,uint32 dwTime)
{
TTASKSCHED *pSched = pGetTaskSched(byType);
uint16 i;

    CHECKPTR0(pSched);

    if(byType)
		_sub_AdjustRecjTaskList(hPort,pSched,dwTime);
	else
		_sub_AdjustExecTaskList(hPort,pSched,dwTime);
	pSched->task_normal_num = 0;
    for(i=0; i<MAX_SCHED_NORM_TASK; i++)
	{
		if(pSched->task_normal_body[i].tk_id)
			pSched->task_normal_num++;
		else
			break;
	}
	SortTaskList(&pSched->task_normal_body[0],pSched->task_normal_num);

}

///////////////////////////////////////////////////////////////
//	函 数 名 : IsHisTaskNeedExec
//	函数功能 : 检查当前时刻是否有任务需要补抄
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年4月12日
//	返 回 值 : uint32
//	参数说明 : [IN] wTaskNo 索引
//           : [IN] dwTime 当前时间
//           : [OUT]pTkTime 任务时间
///////////////////////////////////////////////////////////////
BOOL IsHisTaskNeedExec(TPort *pPort,TCSGXTaskCfg *pcfg,uint32 dwTime,uint32 *pTkTime)
{
TCsgCfg *pSys = pGetCsgCfg();
TSysData *p=pGetSysData();
TTaskStamp  task_stamp_t;
uint32 start_time,task_time = dwTime;
uint16 i,wInterv = Period2Mins(pcfg->byPeriodUnit,pcfg->byPeriod);
uint16 ptno = pPort->wPortNo;
uint8 data_type = task_get_datatype(pcfg);
uint8 bc_num = 0;
TTime ttime,ttime2;
BOOL bRc = FALSE;
BOOL bFlag = FALSE;

	if(ptno >= PORT_DWN_MAX_NUM) {
		return FALSE;
	}
	if(data_type == REQ_DFRZ)
	{//日冻结数据
		if((dwTime%1440 < 2) || (dwTime%1440 >= 1438))
		{//23:58-00:02不允许补采
			return FALSE;
		}
		task_time = (task_time/1440)*1440;
#if((MUSER == MAR_GUI_ZHOU) && (APP_SEL == APP_FK))
		bc_num  = 10;
#else
		bc_num	= 3; /* 默认补采最近3天 */
#endif
		if(pSys->bcDayNum & BIT7)
		{
			bc_num = pSys->bcDayNum & 0x0F;			
			if(bc_num > 10)
				bc_num = 10;			
			if(bc_num < 1)
				bc_num = 1;
		}
		if(p && p->lastDataInitTime)
		{//数据初始化当天不向前进行补抄，跨日后，正常补采
			if(p->lastDataInitTime/1440 == dwTime/1440)
			{
				bc_num = 1;
			}
		}
		for(i=0; i<bc_num; i++)
		{
			_GetHisTaskStatus(pcfg->wTaskId,task_time,&task_stamp_t);
			if(i == 0)
				bFlag = (task_stamp_t.status[ptno] == TASK_EXEC_FAIL) ? TRUE : FALSE; /* 当前周期必须等执行后再进行补采 */
			else
				bFlag = (task_stamp_t.status[ptno] == TASK_EXEC_SUCCESS) ? FALSE : TRUE;
			if(bFlag)
			{
				if((task_stamp_t.roundx[ptno] == 0) || (dwTime/60 != task_stamp_t.cjtime[ptno]/60))
				{//每小时触发
#if(EN_TRACE_LOG)
					app_Trace("p_%d req day %s round %d",ptno,ctimestr(0,task_time),task_stamp_t.roundx[ptno]);
#endif
					*pTkTime = task_time;
					bRc = TRUE;
					break;
				}
			}
			task_time -= 1440;
		}
	}
	else if(data_type == REQ_MFRZ)
	{//月冻结数据
		if((dwTime%1440 < 5) || (dwTime%1440 >= 1438))
		{//23:58-00:05不允许补采
			return FALSE;
		}
		Min2Time(dwTime,&ttime2);
		memcpy(&ttime,&ttime2,sizeof(TTime));
		ttime.Day = 1;
		ttime.Hour= 0;
		ttime.Min = 0;
		ttime.Sec = 0;
		task_time = Time2Min(&ttime);
		bc_num	= 3; /* 默认补采最近3月 */
		if(p && p->lastDataInitTime)
		{//数据初始化当天不向前进行补抄，跨日后，正常补采
			if(p->lastDataInitTime/1440 == dwTime/1440)
			{
				bc_num = 1;
			}
		}
		for(i=0; i<bc_num; i++)
		{
			_GetHisTaskStatus(pcfg->wTaskId,task_time,&task_stamp_t);
			if(i == 0)
				bFlag = (task_stamp_t.status[ptno] == TASK_EXEC_FAIL) ? TRUE : FALSE; /* 当前周期必须等执行后再进行补采 */
			else
				bFlag = (task_stamp_t.status[ptno] == TASK_EXEC_SUCCESS) ? FALSE : TRUE;
			if(bFlag)
			{
				if((i == 0) && (ttime2.Day == 1))
				{//当前周期，每月1号，按小时间隔补抄
					if((task_stamp_t.roundx[ptno] == 0) || (dwTime/60 != task_stamp_t.cjtime[ptno]/60))
					{
						*pTkTime = task_time;
						bRc = TRUE;
						break;
					}
				}
				else
				{//按日间隔补抄
					if((task_stamp_t.roundx[ptno] == 0) || (dwTime/1440 != task_stamp_t.cjtime[ptno]/1440))
					{
						*pTkTime = task_time;
						bRc = TRUE;
						break;
					}
				}
			}
			TimeMonCalc(&ttime,-1,&ttime);
			task_time = Time2Min(&ttime);
		}
	}
	else if(data_type == REQ_CURV)
	{//曲线数据
		TTime tCjBase;
		uint32 dwCurWinEnd = 0;
		uint32 dwFirstTaskTime  = 0;
		BOOL bMulti = FALSE;
		BOOL bFlag = FALSE;
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU)||(MUSER == MAR_SHEN_ZHEN))
		if( !sys_IsBcEnable() )
		{
			return FALSE;
		}
#endif
		if(wInterv == 0 || wInterv%15 != 0)
		{
			return FALSE;
		}
		task_time  = (task_time/wInterv)*wInterv;

		if(pcfg->bMulti	&& pcfg->dwUpIntervalMin && pcfg->dwCjIntervalMin)
		{
			bMulti = TRUE;
			CSG_DTToTimeYDMHm(&pcfg->cjBaseTime,&tCjBase,TD12);
			dwCurWinEnd = csgTimeAlignDown(dwTime,Time2Min(&tCjBase),pcfg->dwUpIntervalMin);
			dwCurWinEnd = (dwCurWinEnd / wInterv) * wInterv;
			task_time = dwCurWinEnd;
			dwFirstTaskTime = task_time;
		}

#if((MUSER == MAR_GUI_ZHOU) && (APP_SEL == APP_FK))
		start_time = (task_time-(1440 * 7))/1440 * 1440;
#else
		// 开机6小时后开始补采到前一日零点 
		if(gVars.dwStartUpTime)
		{
			if((uint32)(dwTime - gVars.dwStartUpTime/60) < 360)
			{
				start_time = (uint32)(gVars.dwStartUpTime/60);
			}
			else
			{
				start_time = (task_time-1440)/1440 * 1440;
			}
		}
		else
		{
			start_time = (task_time-1440)/1440 * 1440;
		}
#endif
		if(p && p->lastDataInitTime)
		{//数据初始化当天不向前进行补抄，跨日后，最多补采到前一日零点
			//比如10月11日数据初始化，11日只采集当前周期任务，不补采，进入12日后，可逐步补采到11日零点的数据
			if(p->lastDataInitTime/1440 == dwTime/1440)
			{
				start_time = (uint32)(task_time - wInterv);
			}
		}
		i = 0;
		while(task_time >= start_time)
		{
			_GetHisTaskStatus(pcfg->wTaskId,task_time,&task_stamp_t);
            if(bMulti)
			{
				bFlag = (task_stamp_t.status[ptno] != TASK_EXEC_SUCCESS);
			}
			else if(i == 0)
			{
				bFlag = (task_stamp_t.status[ptno] == TASK_EXEC_FAIL);
			}
			else
			{
				bFlag =	(task_stamp_t.status[ptno] != TASK_EXEC_SUCCESS);
			}

			if(bFlag && task_stamp_t.roundx[ptno] == 0)
			{
				*pTkTime = task_time;
				bRc = TRUE;
				break;
			}
			task_time -= wInterv;
			i++;
		}
		if(bRc == FALSE)
		{//无任务需补采，重置轮次，再次补采
			if(bMulti)
				task_time = dwFirstTaskTime;
			else
				task_time = (dwTime/wInterv)*wInterv;
			while(task_time >= start_time)
			{
				_GetHisTaskStatus(pcfg->wTaskId,task_time,&task_stamp_t);
				if(task_stamp_t.status[ptno] == TASK_EXEC_FAIL)
				{
					_ResetHisTaskRound(pPort,pcfg->wTaskId,task_time);
				}
				task_time -= wInterv;
			}
		}
	}
	else if(data_type == REQ_REAL)
	{//实时数据（只需考虑当前周期）
		uint8 waittime = 15;
		if(wInterv == 0)
			return FALSE;
		task_time  = (task_time/wInterv)*wInterv;
		if(wInterv == 1440)
			waittime = 60;
		else
			waittime = 15;
		_GetHisTaskStatus(pcfg->wTaskId,task_time,&task_stamp_t);
		if(task_stamp_t.status[ptno] == TASK_EXEC_FAIL)
		{
			if(task_stamp_t.roundx[ptno] == 0)
			{
				*pTkTime = task_time;
				bRc = TRUE;
			}
			else if((uint32)(dwTime - task_stamp_t.cjtime[ptno]) >= waittime)
			{
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
				if((pcfg->byDiNum == 1) && (pcfg->DiArray[0] == 0x040005FF))
				{//广东-日实时状态字采集增加补抄
					*pTkTime = task_time;
					bRc = TRUE;
				}
#endif
			}
		}
	}
	return bRc;
}

BOOL IsExistRecjTask(HPARA hPort,uint32 dwTime,TTKBODY *pBody)
{
TPort *pPort=(TPort *)hPort;
TTASKSCHED *pSched = pGetTaskSched(0);
TTASKSCHED *pRecjSched = pGetTaskSched(1);
TCSGXTaskCfg cfg;
uint32 dwTkTime;
uint16 wInterv;
uint16 i,j;
BOOL bRc=FALSE;
uint16 bcMaxNum = (CSG_COMM_TASK_NUM_1 + CSG_METR_TASK_NUM_2 + CSG_PORT__CFG_NUM_3);

#if(!MOS_MSVC)	
	//上电2分钟后开始检查
	if((uint32)(dwTime - gVars.dwStartUpTime/60) <= 2)
	{
		return FALSE;
	}
#endif	
	for(i=1; i<=bcMaxNum; i++) 
	{
		if((i>=519) && (i<=524)) //跳过用于跑台体的几个任务
			continue;
		memset(&cfg,0,sizeof(cfg));
		task_get_csgxxtask_cfg(i,&cfg);
		if(!cfg.byIsValid)
			continue;
		if(cfg.byPeriod == 0)
			continue;
		//如果补抄队列中存在相同任务，暂不添加
		for(j=0; j<pSched->task_normal_num; j++)
		{
			if(pSched->task_normal_body[j].tk_id == cfg.wTaskId)
				break;
		}
		if(j < pSched->task_normal_num)
		{
			continue;
		}
		//如果执行队列中存在相同任务，暂不添加
		for(j=0; j<pRecjSched->task_normal_num; j++)
		{
			if(pRecjSched->task_normal_body[j].tk_id == cfg.wTaskId)
				break;
		}
		if(j < pRecjSched->task_normal_num)
		{
			continue;
		}

		bRc = FALSE;
		wInterv = Period2Mins(cfg.byPeriodUnit,cfg.byPeriod);
		if(wInterv)
		{//2、时间倒序检查
			if(IsHisTaskNeedExec(pPort,&cfg,dwTime,&dwTkTime))
			{
#if(EN_TRACE_LOG)
				app_Trace("p_%d task %d need recj %s",pPort->wPortNo,cfg.wTaskId,ctimestr(0,dwTkTime));
#endif
				bRc = TRUE;
			}
		}
		if(bRc)
		{
            memset((uint8*)pBody,0,sizeof(TTKBODY));
			pBody->state   = PS_WAIT_CJ;
			pBody->tk_id   = cfg.wTaskId;
			pBody->tk_type = TT_DATA_CJ;
			pBody->tk_prio = task_get_priority(&cfg);
			pBody->tk_interv = wInterv;
			pBody->tk_allow_preemp = 0;//1;
			pBody->tk_cj_type = 1;
			pBody->tk_dt_type = task_get_datatype(&cfg);
			//VIP
			if(pBody->tk_prio == TK_PRIO_1)
			{
				pBody->tk_vip_flag = 1;
			}
			pBody->tk_xpriority = MDW2( MW(pBody->tk_prio,0), wInterv );

			pBody->tk_arrive_time = dwTime;
			pBody->tk_base_time   = dwTkTime;
			break;
		}
	}
	return bRc;
}
//0x30负荷类日前响应型、0x31负荷类小时响应型、0x32负荷类直控型、0x33发电类
//0x10 参加需求响应；0x11 参与电能量；0x12 参与辅助服务
#ifdef FUNC_VPP
BOOL check_taskHaveVpp(uint16 taskNo)
{
	if((taskNo == 156)||(taskNo == 158)||(taskNo == 159))
	{
		if(!csg_mp_isHave(Bin2Bcd(0x30),0,Bin2Bcd(0x11),0x05))
			return FALSE;
	}
	else if(taskNo == 157)
	{
		if(!csg_mp_isHave(Bin2Bcd(0x30),0,Bin2Bcd(0x12),0x05))
			return FALSE;
	}
	return TRUE;
}
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : CjTaskMonitor
//	函数功能 : 采集任务监控
//	备    注 : >>>>>> !!!任务队列增删调整都在此函数!!! <<<<<<
//	作    者 : WANG.KC
//	时    间 : 2024年4月12日
//	返 回 值 : uint32
//	参数说明 : [IN] hPort
//             [IN] dwTime （分）
///////////////////////////////////////////////////////////////
static void CjTaskMonitor(HPARA hPort,uint32 dwTime)
{
TPort *pPort=(TPort *)hPort;
TTASKSCHED *pSched = pGetTaskSched(0);
TCSGXTaskCfg cfg;
TTKBODY body;
uint32 dwTaskTime;
uint16 i,wInterv;

	if(gVars.byParaInitIng)
	{
		return;
	}

    pSched->is_task_updating = TRUE;

	//1、检查需要添加到队列的普通任务
    for(i=1; i<=MASTER_CJ_TASK_NUM; i++)
	{
		memset(&cfg,0,sizeof(cfg));
		task_get_csgxxtask_cfg(i,&cfg);
		if(!cfg.byIsValid)
			continue;
		if(cfg.byPeriod == 0)
			continue;
		wInterv = Period2Mins(cfg.byPeriodUnit,cfg.byPeriod);
		if(task_is_need_start(pPort,&cfg,dwTime,&dwTaskTime))
		{
			memset((uint8*)&body,0,sizeof(TTKBODY));
			body.state   = PS_WAIT_CJ;
			body.tk_id   = cfg.wTaskId;
			body.tk_type = cfg.byEventLevel ? TT_EVENT_CJ : TT_DATA_CJ;
			body.tk_prio = task_get_priority(&cfg);
			body.tk_interv = wInterv;
			if(body.tk_type == TT_DATA_CJ)
				body.tk_allow_preemp = 0;
			else if(body.tk_type == TT_EVENT_CJ)
				body.tk_allow_preemp = 1;
			body.tk_cj_type = 1;
			body.tk_dt_type = task_get_datatype(&cfg);
			//VIP
			if(body.tk_prio == TK_PRIO_1)
			{
				body.tk_vip_flag = 1;
			}
			body.tk_xpriority = MDW2( MW(body.tk_prio,0), wInterv );

			body.tk_arrive_time = dwTime;
			body.tk_base_time   = dwTaskTime;
			_AddToTaskQueue(hPort,0,&body);
#if(EN_TRACE_LOG)
			app_Trace("port %d add task %d",pPort->wPortNo,cfg.wTaskId);
#endif
		}
	}
	pSched->task_min_timeslice = 60;
	//2、主动检查历史数据，把未采集成功的加入补采队列
    if(IsExistRecjTask(hPort,dwTime,&body))
	{
		_AddToTaskQueue(hPort,1,&body);
	}
	//3、队列调整
	_AdjustTaskQueue(hPort,0,dwTime);
	_AdjustTaskQueue(hPort,1,dwTime);

	pSched->is_task_updating = FALSE;
}

static void _OnMessage(void)
{
TMsg msg;

	while(os_msgRec(&msg))
	{
		switch(msg.dwMsgID)
		{
		case MMSG_CJ_START	: //采集启动

			break;
		case MMSG_CJ_END	: //采集终止(停止所有任务[当前执行/未执行])

			break;
		case MMSG_MP_CHANGE	: //测量点变动(更新未执行任务的测量点列表)

			break;
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : smeter_revdata_callback
//	函数功能 : 数据接收回调函数
//	备    注 : 从报文分发中接收报文
//	作    者 : WANG.KC
//	时    间 : 2024年4月12日
//	返 回 值 : uint32
//	参数说明 : [IN] type
//             [IN] hData
///////////////////////////////////////////////////////////////
void smeter_revdata_callback(uint16 type,HPARA hData)
{
    if(type == CM_FID_RPT_DATA)
	{
		CLL_REPORTDATA_T *pReport = (CLL_REPORTDATA_T *)hData;
		TSmeterRxDataCtrl *pRxDataCtrl = &gSmeterRxDataCtrl;
		TSmeterReportData *pSdata;
#if EN_ZLOG
		log_frame(LOGRX,pReport->pframe,pReport->datalen);
#endif
		if(NULL != pRxDataCtrl)
		{
			if(pReport->taskid < MAX_REALTASK_NUM)
			{//1、中继透传
				proxy_dealMsg(pReport->taskid,pReport->pframe,pReport->datalen);
			}
			os_SEM_P(_PV_SmeterRxCtrl);
			if(pReport->taskid >= MAX_REALTASK_NUM)
			{//2、普通采集
				uint8 addr[6] = {0};
				pSdata = &pRxDataCtrl->dataArry[pRxDataCtrl->w_pos%MAX_SMETER_RPT_NUM];
				pSdata->datalen	= pReport->datalen;
				pSdata->portid  = pReport->portid;
				pSdata->taskid  = pReport->taskid;
				//2.1、接收CCO负荷曲线数据，格式非标准645，重组报文
				//格式：表地址+上行报文(参见深化应用V2.1)
				memcpy(addr,pReport->pframe,6);
				InvertBuf(6,addr);
				if((pReport->pframe[6]==0x02)
					&&(pReport->pframe[7]==0x02)
					&&(pReport->pframe[8]==0x00 || pReport->pframe[8]==0x01)
					&&(pReport->datalen > 6)
					&&(csg_mp_IsAddrValid(addr)))
				{
					uint32 idd = 0x0612FFFF;
					pReport->datalen -= 6;
					pSdata->data[0] = 0x68;
					memcpy(&pSdata->data[1],addr,6);
					pSdata->data[7] = 0x68;
					pSdata->data[8] = 0x91;
					pSdata->data[9] = (uint8)(4+pReport->datalen);
					memcpy(&pSdata->data[10],(uint8*)&idd,4);
					memcpy(&pSdata->data[14],&pReport->pframe[6],pReport->datalen);
                    Add33(&pSdata->data[10],(uint16)(4+pReport->datalen));
					pSdata->data[14+pReport->datalen] = CheckSum(pSdata->data,14+pReport->datalen);
					pSdata->data[14+pReport->datalen+1] = 0x16;
					pSdata->datalen = (uint32)(16+pReport->datalen);
				}
				else
				{
					memcpy(pSdata->data,pReport->pframe,pReport->datalen);
				}
				pRxDataCtrl->w_pos++;
			}
			os_SEM_V(_PV_SmeterRxCtrl);
		}
	}
	else if(type == CM_FID_RPT_EVENT)
	{
        CLL_REPORTEVENT_T *pReport = (CLL_REPORTEVENT_T *)hData;
		uint8 i;

		if(pReport->DI == 0xE8050503)
		{//上报激活从节点主动注册节点信息
			for(i=0;i<pReport->datalen/6;i++)
			{
				WriteSearchMeter(&pReport->pframe[i*6],BIT0);
			}
		}
		else if(pReport->DI == 0xE8050504)
		{//从节点主动注册结束
			ondeal_search_finish();
		}
		else if(pReport->DI == 0xE8050502)
		{//从节点事件
			ondeal_cco_event(pReport->datalen,pReport->pframe);
		}
#ifdef FUNC_MINUTE_CJ
		else if(pReport->DI == 0xE80505F1)
		{
			ondeal_cco_minutedata(pReport->datalen,pReport->pframe);
		}
		else if(pReport->DI == 0xE80505F2)
		{
            ondeal_cco_minutefinish();
		}
#endif
#ifdef PEE_DEEP_APP
		else if(pReport->DI == 0xE80505A0)
		{
			ondeal_plug_event(pReport->datalen,pReport->pframe);
		}
#endif
	}
	else if(type == CM_FID_RPT_STA)
	{
		CLL_REPORTSTATE_RESP_T *presp = (CLL_REPORTSTATE_RESP_T *)hData;
		if(presp->taskid < MAX_REALTASK_NUM)
		{//1、中继透传
			proxy_dealMsg(presp->taskid,NULL,0);
		}
	}
}

static BOOL _addr2Channel2(TMaster *pMaster,TSA *psa,uint8 *pbyChannelNo)
{//根据地址找到对应的并发通道号
	uint8 byI;

	for(byI=0;byI<MAX_Paralle_NUM;byI++)
	{
		if(memcmp(pMaster->ParalleRunInfo[byI].sa.addr,psa->addr,6) == 0)
		{
			*pbyChannelNo	= byI;
			return TRUE;
		}
	}
	*pbyChannelNo	= 0;
	return FALSE;
}

static void _OnTimeOut(uint32 dwTimerID)
{
	TMaster *pMaster=os_GethApp();
	if(dwTimerID == 1)
	{
		TPort *pPort=pGetPort((uint8)pMaster->protocol.dwPortID);
		TTime tTime;
		GetTime(&tTime);
		CjTaskMonitor(pPort,Time2Min(&tTime));
	}
}

static BOOL _Init(HPARA hArg)
{//打开端口上的驱动(hArg为端口ID)
	TMaster *pMaster=os_GethApp();
	TPMI PMI={0};
	TMasterPara *pPara;
	TPort *pPort;
	uint8 PortID=(uint8)((size_t)hArg);

	PMI.dwMaxErrCount	= 60;				//连续出错dwMaxErrCount次后通知数据库
	PMI.dwMinLogicDevNum= 0;
	PMI.dwMinRealDevNum = 0;
	pPort	= pGetPort(PortID);
	pPara	= (TMasterPara *)pPort->hPara;
	PMI.dwMaxDevNum		= pPara->wMaxDevNum;
	PMI.dwGBAddress		= 0xAAAAAAAA;
	if(PMI.dwMaxDevNum == 0)
		PMI.dwMaxDevNum	= CSG_MAX_MP_NUM;
	if(pPara->wMaxTxBufSize)
		PMI.dwTxdBufSize	= pPara->wMaxTxBufSize;
	else
		PMI.dwTxdBufSize	= M_MAX_TXDFM_SIZE;
	if(pPara->wMaxRxBufSize)
		PMI.dwRxdBufSize	= pPara->wMaxRxBufSize;
	else
		PMI.dwRxdBufSize	= M_MAX_RXDFM_SIZE;
	if((NULL == pPara->fGetGyInfo)
		||(NULL == pPara->fGetDeviceCfg)
		||(NULL == pPara->fGetRealDevNum)
		||(NULL == pPara->fGetRealDev))
	{
		Trace("Port[%x] config no valid,Master start fail!!!",MDW2(pMaster->protocol.wPortType,pMaster->protocol.wPortNo));
		return FALSE;
	}
	SetPMI(&pMaster->protocol,&PMI);
	//将端口号转换为OAD
	if(pPort->wPortType == PORT_SERIAL)
	{
		if(pPort->wPortNo == PORT_PLC_NO)
			pMaster->dwPortOAD = 0x1F;
		else if(pPort->wPortNo == PORT_FZ1_NO)//分支
			pMaster->dwPortOAD = 0x34;
		else if(pPort->wPortNo == PORT_FZ2_NO)
			pMaster->dwPortOAD = 0x36;
		else if(pPort->wPortNo == PORT_FZ3_NO)
			pMaster->dwPortOAD = 0x37;
		else
			pMaster->dwPortOAD	= (uint8)(pPort->wPortNo-1);
	}
	else if(pPort->wPortType == PORT_CAN)
	{
		pMaster->dwPortOAD	= 0xF2210201+pPort->wPortNo;
	}
	else
		pMaster->dwPortOAD	= 0xFFFFFFFF;
	pMaster->protocol.hPara		= pPort->hPara;
	pMaster->protocol.wPortType	= pPort->wPortType;
	pMaster->protocol.wPortNo	= pPort->wPortNo;
	pMaster->protocol.dwPortID	= PortID;
	pMaster->protocol.gyMode	= MGYM_MASTER;
	if(proInit(&pMaster->protocol)!=TRUE)
		return FALSE;
	//向数据库任务定任务启动消息
	//1、关联事件处理(通道空闲、发送空闲、读、写消息)
	os_OnCommand(MCMD_ONEVENT,_OnEvent);
	//2、关联消息处理
	os_OnCommand(MCMD_ONMESSAGE,_OnMessage);
	//3、设置缺省事件时间
	StartCommEvent(&pMaster->protocol,MCC_CommIdle,TIME_COMM_IDLE);
	StartCommEvent(&pMaster->protocol,MCC_ReadComm,200);
	//接收处理
//	pMaster->protocol.fRxMonitor= _MasterRxMonitor;
	//	pMaster->transfd	= acquire_TransData_user(MDW2(pPort->wPortType,pPort->wPortNo));
	//	pMaster->broadfd	= acquire_BroadCasts_user(MDW2(pPort->wPortType,pPort->wPortNo));
	os_OnCommand(MCMD_ONTIMEOUT,_OnTimeOut);
	os_OnCommand(MCMD_ONMESSAGE,_OnMessage);
	os_SetTimer(1, 5000);
	if(NULL == _PV_SmeterRxCtrl)
	{
		_PV_SmeterRxCtrl = os_SEMInit();
	}
	//注册数据接收回调函数
	cllMeter_Register_RecFunction((FV_WH)smeter_revdata_callback);
	return TRUE;
}

void TK_BaseMaster(HPARA hArg)
{
	StdTaskEntry(_Init,hArg,sizeof(TMaster));
}
