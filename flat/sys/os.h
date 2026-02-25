#ifndef _OS_H_
#define	_OS_H_
#include "__def.h"
#include <stdlib.h>
#include <string.h>
#include "usros.h"
#include "usrtime.h"
#include "usrfunc.h"

void MEMInit(void);

#define SYSDEBUG_WATCH	0xDF620312
#define SYSDEBUG_TRACE	0xDF620389

#define MAX_PVNUM		8			//系统默认PV个数
#define	MAX_TIMER		8			//单任务最多定时器个数
#define	MAX_REG_NUM		8			
#define MAX_MESSAGE_NUM	128			//128条消息

#define EV_TIMERSTART   (1<<0)		//定时器对应的起始事件位
#define	EV_TIMERSTOP	(1<<MAX_TIMER)	
#define EV_EVENT		(1<<9)		//事件
#define EV_MESSAGE		(1<<10)		//消息事件

typedef struct _TTimer{    
    uint32   dwTimerID;				/*程序设置的定时器名称*/    
	uint32	dwTickCount;		
	uint32	dwTickSetVal;
	BOOL	IsUsing;                /*该定时器是否使用标志*/
}TTimer;

typedef struct _TTask{
	struct	_TTask *pNext;
	struct	_TTask *pPre;
	BOOL		bValid;
	char		szName[32];			//任务名称	
	
	uint32       dwRunTime;  
	uint32       dwMsgTime;			//最后一次消息的时间,用于临控不发消息的情况死机
	
	uint8		byPri;	
	uint8		byEnMonitor;
	uint16		wAttr;				//任务属性(BIT15-见监控任务（该任务退出则这个程序退出,系统中有且只能有一个）)
	uint32		dwTaskErr;

	pthread_t	tht;				//任务对应的线程ID
	uint32       dwTKID;				//gpTask 下标

    uint32       dwMsgReadPtr;		//消息的读指针
    uint32       dwMsgWritePtr;		//消息的写指针
    TMsg		Message[MAX_MESSAGE_NUM];//消息区

	uint32		dwEvent;			//事件	
	uint32		dwEventArg0;		//事件参数

    TTimer		Timer[MAX_TIMER];

	FV_D		OnTimeOut;			//定时事件处理入口
	FV_D		OnEvent;			//事件处理入口 
	FV_V		OnMessage;			//驱动事件处理入口 
	
	size_t		TaskReg[MAX_REG_NUM];
	FV_H		pTaskEntry;
}TTask;
#endif
