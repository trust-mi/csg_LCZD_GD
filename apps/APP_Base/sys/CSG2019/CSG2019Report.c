#include "CSG2019.h"

#ifdef FUNC_NEW_REPORT
static TCsgUpTaskInfo *pGetUpTaskInfo(TCSG2019 *p)
{//获得当前执行上报任务信息,当前任务发生调整作特殊处理
	if(p->upTask.rPtr != p->upTask.wPtr)
	{
		return &p->upTask.UpTaskList[p->upTask.rPtr%MAX_CSGUPTASK_NUM];
	}
	return NULL;
}

static void _addUpTaskToExeQueue(TCSG2019 *p,TCsgUpTaskInfo *pTaskInfo)
{//向队列中添加任务，无优先级不需要调整
	memcpy(&p->upTask.UpTaskList[p->upTask.wPtr%MAX_CSGUPTASK_NUM],pTaskInfo,sizeof(TCsgUpTaskInfo));
	p->upTask.wPtr++;
}

//处理上报数据
static BOOL _deal_taskUp(TCSG2019 *p)
{
	TCsgUpTaskInfo *pTaskUp=pGetUpTaskInfo(p);
	TTask_Para taskPara;
	TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
	TCSG_DATA_SHELL_BASE shBaseUp;
	TCSG_DATA_UNIT_ID dateUnit;

	if(NULL == pTaskUp)
		return FALSE;
	//获取参数
	if(!csgtask_get_info(pTaskUp->type,pTaskUp->taskNo,(uint8 *)&taskPara,sizeof(taskPara)))
		return FALSE;
	if (WR_ERR == SmockWriteAFNup( p->UpInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_12, NULL ))
		return FALSE;
	dateUnit.byDA1 = 0;
	dateUnit.byDA2 = 0;
	return TRUE;
}

//上报任务处理
BOOL _task_upDemo(TCSG2019 *p)
{
	TProtocol *pProtocol=(TProtocol *)GethProtocol();
	TPort *pPort = pGetPort((uint8)pProtocol->dwPortID);
	TCsgUpTaskInfo taskInfo;
	TTaskListInfo taskList;
	uint16 taskNum,leftNum,i;

	//两个
	if((pPort->wPortNo != 11)&&(pPort->wPortNo != 12))
		return FALSE;
	//1、检查当前任务是否已经执行完毕
	for (;p->upTask.rPtr != p->upTask.wPtr;p->upTask.rPtr++)
	{
		if(_deal_taskUp(p))
		{
			if(p->upTask.UpTaskList[p->upTask.rPtr%MAX_CSGUPTASK_NUM].ackFlag)
				p->upNoAckCount++;
			p->lastUpTime=GetSec();
			return TRUE;
		}
	}
	//2、检查是否有新任务需要执行
	taskNum = GetUpCsgTaskNum(p->taskUserNo);
	//计算最大可填充任务个数
	leftNum	= (uint8)(p->upTask.wPtr-p->upTask.rPtr);
	if(leftNum < MAX_CSGUPTASK_NUM)
		leftNum	= MAX_CSGUPTASK_NUM-leftNum;
	else
		leftNum	= 0;
	if(taskNum > leftNum)
		taskNum = leftNum;
	if(taskNum)
	{
		for (i=0;i<taskNum;i++)
		{
			if(ReadNewCsgUpTask(p->taskUserNo,&taskList))
			{
				IncTaskPtr(p->taskUserNo);
				memset(&taskInfo,0,sizeof(taskInfo));
				taskInfo.taskNo = taskList.taskNo;
				taskInfo.sTime = taskList.sTime;
				taskInfo.type = taskList.type;
				taskInfo.ackFlag = 1;
				taskInfo.maxAckTime = 2000;
				taskInfo.upInter = 1000;
				_addUpTaskToExeQueue(p,&taskInfo);
			}
		}
	}
	return FALSE;
}
#endif