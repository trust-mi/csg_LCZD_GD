#ifndef _CSG2019REPORT_H_
#define _CSG2019REPORT_H_

#ifdef FUNC_NEW_REPORT
#define MAX_CSGUPTASK_NUM	32

typedef struct _TCsgUpOffset{
	uint8	wNo;	//设备号
	uint16	xPtr;	//设备信息
	uint16	xOldPtr;
	uint16	yPtr;	//数据项
	uint16	yOldPtr;
	uint16	zPtr;	//时间
	uint16	zOldPtr;
}TCsgUpOffset;

typedef struct _TCsgUpTaskInfo{	
	uint8	taskNo;	
	uint8	type;				//任务类别
	uint32	sTime;				//任务启动时间	
	uint16	interval;			//间隔
	uint32	maxAckTime;			//最大回应超时间隔
	uint8	ackFlag;			//0-无需应答，1-需主站应答
	uint32	upInter;			//上报间隔
	TCsgUpOffset upOffset;		//空间信息
}TCsgUpTaskInfo;

typedef struct _TCsgUpTaskCtrl{
	TCsgUpTaskInfo	UpTaskList[MAX_CSGUPTASK_NUM];
	uint8	rPtr;				//读指针
	uint8	wPtr;				//写指针
}TCsgUpTaskCtrl;

#endif
#endif
