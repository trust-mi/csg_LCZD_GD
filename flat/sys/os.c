///////////////////////////////////////////////////////////////
//	文 件 名 :os.c
//	文件功能 :操作系统隔离层
//	作    者 : 蒋剑跃
//	创建时间 : 2019年9月2日
//	项目名称 ：Flats
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "os.h"
#include <stdarg.h>
TTask *gTasks=NULL;
static HPARA _PV_task=NULL;
static pthread_key_t g_thread_key;
static pthread_once_t init_done=PTHREAD_ONCE_INIT;
extern void appRoot(void);
extern void InitTrace(void);
extern void InitWatch(void);
extern void KeepCurOneInstance(void);
//extern void SaveTraceFile(void);
static size_t adwPVID[MAX_PVNUM]={0};
static list_object *exitList=NULL;

void list_add(list_object **list, list_object *object)
{
list_object *tmp;
	
	object->link = 0;
	if(NULL == (*list))
		*list = object;
	else
	{
		tmp = *list;
		while(tmp->link){	tmp = tmp->link;	}
		tmp->link = object;
	}
}

void AddExitHookList(list_object *object)
{
	list_add(&exitList, object);
}

static void thread_init(void)
{
	pthread_key_create(&g_thread_key, NULL);
}

static void _supendSYS(void)
{//等待系统结束
TTask *pNext=gTasks;

	while(pNext!=NULL)
	{
		if(pNext->wAttr & BIT15)
		{
			pthread_join( pNext->tht, NULL );
			break;
		}
		pNext	= pNext->pNext;
	}
}

#if(MOS_LINUX)
static int prog_exit=0;
static void signal_handler(int sig)
{
list_object *body = exitList;

	while(body)
	{
		body->list_fun();
		body = body->link;
	}	
	prog_exit	= 1;
}
#endif

static void _PVInit(void)
{//集中初始化PV操作
uint32 i;
size_t Rc;

	for(i=0;i<MAX_PVNUM;i++)
	{
		Rc	= (size_t)os_SEMInit();
		if(Rc == 0)
			return;
		adwPVID[i]	= Rc;
	}
}

void SM_P(uint32 pvID)
{
	if(adwPVID[pvID] && (pvID < MAX_PVNUM))
		os_SEM_P((HPARA)adwPVID[pvID]);
}   

void SM_V(uint32 pvID)
{
	if(adwPVID[pvID] && (pvID < MAX_PVNUM))
		os_SEM_V((HPARA)adwPVID[pvID]);
}   

void os_Init(void)
{
#if(MOS_LINUX)
	signal(SIGINT, signal_handler);
	signal(SIGKILL, signal_handler);
	signal(SIGTERM,signal_handler);
#endif
	pthread_once( &init_done, thread_init );
	//1、初始化内存
	MEMInit();
	_PVInit();
	InitTrace();
	InitWatch();

	//单例运行
	KeepCurOneInstance();


	//2、创建任务用PV
	_PV_task	= os_SEMInit();
	
	//3、初始化任务死机监控狗
	//.initSysDog();

	//4、进入用户程序
	appRoot();

	//5、等待第一个任务退出
	_supendSYS();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : os_SEMInit
//	函数功能 : PV操作相关
//	处理过程 :
//	备    注 : (使用maloc进行内存分配)
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : HPARA
//	参数说明 : void
///////////////////////////////////////////////////////////////
HPARA os_SEMInit(void)
{
pthread_mutex_t *pmt;

	pmt	= malloc(sizeof(pthread_mutex_t));
	if(NULL != pmt)
		pthread_mutex_init(pmt, NULL);
	return pmt;
}

void os_SEM_P(HPARA hPV)
{
	if(NULL != hPV)
		pthread_mutex_lock((pthread_mutex_t*)hPV);
}

void os_SEM_V(HPARA hPV)
{
	if(NULL != hPV)
		pthread_mutex_unlock((pthread_mutex_t*)hPV);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : os_Sleep
//	函数功能 : 系统延时
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : void
//	参数说明 : uint32 dwMs
///////////////////////////////////////////////////////////////
void os_Sleep(uint32 dwMs)
{
struct timespec req={0},rem={0};

	if(dwMs == 0)
		return;
	req.tv_sec	= (long)(dwMs/1000);
	req.tv_nsec	= (dwMs%1000)*1000*1000;
	nanosleep(&req,&rem);
}

void _AddToQueue(TTask *pTask)
{
TTask *pNext;

	pTask->pNext= NULL;
	if(NULL == gTasks)
	{
		gTasks	= pTask;
		gTasks->pPre	= gTasks;
		return;
	}
	pNext = gTasks;
	while(pNext->pNext)
		pNext = pNext->pNext;

	pNext->pNext= pTask;
	pTask->pPre	= pNext;
}

void _DelFromQueue(TTask *pTask)
{
TTask *pNext,*pPre;

	pNext	= pTask->pNext;
	if(pTask == gTasks)
	{
		gTasks	= pNext;
		if(pNext)
			pNext->pPre	= gTasks;
	}
	else
	{
		pPre	= pTask->pPre;
		if(pNext)
		{
			pNext->pPre	= pPre;
		}
		pPre->pNext	= pNext;
	}
	MemFree(pTask);
}

static void os_TaskQuit(void)
{
TTask *pTask=(TTask *)pthread_getspecific( g_thread_key );

	os_SEM_P(_PV_task);
	_DelFromQueue(pTask);
	os_SEM_V(_PV_task);
	pthread_exit(0);
}

static void *_CreateTask(void * arg)
{
TTask *pTask=(TTask *)arg;
size_t hPara;

#if(MOS_MSVC || MOS_LINUX)
	pthread_setspecific( g_thread_key, pTask );
	//系统任务可以直接启动，其余任务需等到平台启动后可以运行
	while(!pTask->bValid)
#endif
		os_Sleep(10);
	hPara	= pTask->TaskReg[0];
	if (pTask->pTaskEntry)
		pTask->pTaskEntry((HPARA)hPara);
	//任务退出
	os_TaskQuit();
	return NULL;
}

static int32 _tkInstall(TTKI *pTKI,TTask *pTask)
{
pthread_attr_t attrt;
int nPolicy;
struct sched_param schParam;

	memset(pTask->szName,0,sizeof(pTask->szName));
	memcpy(pTask->szName,pTKI->iszName, sizeof(pTask->szName)-1);
	pTask->pTaskEntry = pTKI->ifTaskEntry;
	pTask->byEnMonitor= 0;	
	pTask->dwTaskErr  = 0;	
	pTask->TaskReg[0] = (size_t)pTKI->iArg;
	//创建任务
	if(pthread_attr_init(&attrt))
		return TASK_ERR_CREATE;
	//设置堆栈大小
	if(pthread_attr_setstacksize(&attrt, (PTHREAD_STACK_MIN+pTKI->idwStackSize)))
		return TASK_ERR_CREATE;
	//设置分离属性
	if(!pTKI->bNoDetached)
	{//需要分离
		if(pthread_attr_setdetachstate(&attrt, PTHREAD_CREATE_DETACHED))
			return TASK_ERR_CREATE;
	}
	else
	{//系统中有且只能有一个非分离属性的任务
		pTask->wAttr	|= BIT15;
		pthread_attr_setschedpolicy(&attrt,SCHED_RR);
	}
	//优先级
	if(pthread_attr_getschedpolicy( &attrt, &nPolicy ))
		return TASK_ERR_CREATE;
	switch(nPolicy)
	{
	default://不支持，尝试
		nPolicy = SCHED_FIFO;
		if (pthread_attr_setschedpolicy( &attrt, nPolicy ))
		{//失败
			if(pthread_attr_setschedpolicy( &attrt, nPolicy ))
				return TASK_ERR_CREATE;
		}
		break;
	case SCHED_FIFO:
	case SCHED_RR:
		schParam.sched_priority = (int)(pTKI->iPri);
		pthread_attr_setschedparam( &attrt, &schParam );
		break;
	}
	if(pthread_create( &pTask->tht, &attrt, _CreateTask, (void*)pTask))
		return TASK_ERR_CREATE;
	pthread_attr_destroy(&attrt);
	pTask->bValid	= TRUE;
	_AddToQueue(pTask);
	return 0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : os_tkInstall
//	函数功能 : 加载任务
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : int32
//	参数说明 : TTKI *pTKI
///////////////////////////////////////////////////////////////
int32 os_tkInstall(TTKI *pTKI)
{
int32 Rc=0;
TTask *pTask;

	if(NULL == pTKI->ifTaskEntry)
		return TASK_ERR_INVALIDENTRY;		//无效入口
	pTask	= MemAlloc(sizeof(TTask));
	if(NULL == pTask)
		return TASK_ERR_NOPCB;
	os_SEM_P(_PV_task);
	Rc	= _tkInstall(pTKI,pTask);
	os_SEM_V(_PV_task);
	if(Rc)
	{//安装不成功
		MemFree(pTask);
	}
	return Rc;
}

HPARA os_GethTaskByName(char *pszTaskName)
{//获得当前任务名
TTask *pTask=gTasks;
int len=(int)strlen(pszTaskName);

	if(len > (int)sizeof(pTask->szName))
		len = sizeof(pTask->szName);
	while(NULL != pTask)		
	{		
		if(strcmp(pszTaskName,pTask->szName) == 0)
			return pTask;
		pTask	= pTask->pNext;
	}
	return NULL;
}

HPARA os_GethTask(void)
{
	return pthread_getspecific( g_thread_key );
}

///////////////////////////////////////////////////////////////
//	函 数 名 : os_SetTimer
//	函数功能 : 设置定时器
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月4日
//	返 回 值 : BOOL
//	参数说明 : uint32 dwTimerID,
//				uint32 dwMSTime
///////////////////////////////////////////////////////////////
BOOL os_SetTimer(uint32 dwTimerID,uint32 dwMSTime)
{
TTask *pTask=(TTask *)pthread_getspecific( g_thread_key );
uint32 i;

	for(i=0;i<MAX_TIMER;i++)
    {
		if(pTask->Timer[i].IsUsing
			&& (pTask->Timer[i].dwTimerID ==dwTimerID))
			os_KillTimer(dwTimerID);
	}
	for(i=0;i<MAX_TIMER;i++)
	{
		if(!pTask->Timer[i].IsUsing)
        {
            pTask->Timer[i].dwTimerID = dwTimerID;
            pTask->Timer[i].IsUsing = TRUE;
			pTask->Timer[i].dwTickCount	= 0;
			pTask->Timer[i].dwTickSetVal= dwMSTime/10;
            return TRUE;
        }
    }
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : os_KillTimer
//	函数功能 : 取消定时器
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月4日
//	返 回 值 : void
//	参数说明 : uint32 dwTimerID
///////////////////////////////////////////////////////////////
void os_KillTimer(uint32 dwTimerID)
{
TTask *pTask=(TTask *)pthread_getspecific( g_thread_key );
uint32 i;

	for(i=0;i<MAX_TIMER;i++)
    {
		if(!pTask->Timer[i].IsUsing)
			continue;
		if(pTask->Timer[i].dwTimerID != dwTimerID)
			continue;
		pTask->Timer[i].IsUsing = FALSE;
		return;
    }
}

void os_OnCommand(MCMD CMDID,HPARA fFun)
{
TTask *pTask=(TTask *)pthread_getspecific( g_thread_key );

	if(pTask->byEnMonitor == 0)
	{//允许监控
		pTask->byEnMonitor= 1;	
	}
	switch(CMDID)
	{
	case MCMD_ONTIMEOUT:
		pTask->OnTimeOut=(FV_D)fFun;
		break;
	case MCMD_ONEVENT:
		pTask->OnEvent =(FV_D)fFun;
		break;
	case MCMD_ONMESSAGE:
		pTask->OnMessage =(FV_V)fFun;
		break;
	}
}

void os_DisableMonitor(void)
{
TTask *pTask=(TTask *)pthread_getspecific( g_thread_key );
	
	if(pTask)
	{//禁止监控
		pTask->byEnMonitor = 0;	
	}
}

void ev_receive(uint32 *events_r)
{
uint32 dwNo,dwEvent;
uint32 bitmask=EV_TIMERSTART;
TTask *pTask;

	*events_r = 0;
	while(1)
	{
		pTask = (TTask*)pthread_getspecific( g_thread_key );
		os_Sleep(10);
		//1、定时器事件检查
		for(dwNo=0;dwNo<MAX_TIMER;dwNo++)
		{
			if(pTask->Timer[dwNo].IsUsing)
			{
				pTask->Timer[dwNo].dwTickCount++;
				if(pTask->Timer[dwNo].dwTickCount >= pTask->Timer[dwNo].dwTickSetVal)
				{
					pTask->Timer[dwNo].dwTickCount	= 0;
					*events_r	|= (bitmask<<dwNo);
				}
			}
		}
		//2、消息检查
		if(pTask->dwMsgReadPtr != pTask->dwMsgWritePtr)
		{
			*events_r	|= EV_MESSAGE;
		}
		//3、事件检查
		dwEvent	= pTask->dwEvent;
		if(dwEvent)
		{
			*events_r	|= EV_EVENT;
			pTask->dwEventArg0	= dwEvent;
			pTask->dwEvent	= 0;
		}
		pTask->dwRunTime	= 0;
		if(*events_r)
			break;
	}	
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnTimeOut
//	函数功能 : 处理定时器事件
//	处理过程 :
//	备    注 : 内部函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TTask *pTask,任务句柄
//				uint32 dwEvents，事件标志
///////////////////////////////////////////////////////////////
static void OnTimeOut(TTask *pTask,uint32 dwEvents)
{
uint32 bitm=EV_TIMERSTART;
uint32 i;

	for(i=0;i<MAX_TIMER;i++)
	{
		if(dwEvents & bitm)
		{
			pTask->OnTimeOut(pTask->Timer[i].dwTimerID );
			dwEvents^=bitm;
			if(dwEvents == 0)
				return;
		}
		bitm <<= 1;
	}
}

void T_Dispatch(HPARA hTask,uint32 dwEvents)
{
	TTask *p=(TTask *)hTask;

	if(dwEvents&EV_MESSAGE)
	{
		if(p->OnMessage)
			p->OnMessage();
	}
	if(dwEvents&EV_EVENT)
	{
		if(p->OnEvent)
			p->OnEvent(p->dwEventArg0);
	}
	if(dwEvents&0xFF)
	{//定时事件
		OnTimeOut(hTask,dwEvents&0xFF);
	}
}

void _os_Run(void)
{
TTask *pTask=(TTask *)pthread_getspecific( g_thread_key );
uint32 dwEvents=0;

	while (1)
	{
		ev_receive(&dwEvents);
		T_Dispatch(pTask,dwEvents);
	#if(MOS_LINUX)
		if(pTask->wAttr & BIT15)
		{
			if(prog_exit)
			{
				SaveTraceFile();
				break;
			}
		}
	#endif
	}
}

int t_setreg(uint32 regNo, size_t reg_value)
{
TTask *pTask=(TTask*)pthread_getspecific( g_thread_key );

	if(regNo >= MAX_REG_NUM)
		return -1;
	pTask->TaskReg[regNo] = reg_value;
	return 0;
}

int t_getreg(uint32 regNo, size_t *reg_value)
{
TTask *pTask=(TTask*)pthread_getspecific( g_thread_key );

	*reg_value	= 0;
	if(regNo >= MAX_REG_NUM)
		return -1;
	*reg_value	= pTask->TaskReg[regNo];
	return 0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : StdTaskEntry
//	函数功能 : 标准任务入口
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月5日
//	返 回 值 : void
//	参数说明 : FB_V fInit,
//				HPARA hArg
//				 uint32 dwAppMemSize
///////////////////////////////////////////////////////////////
void StdTaskEntry(FB_H fInit,HPARA hArg, uint32 dwAppMemSize)
{
HPARA hApp=NULL;

	if(dwAppMemSize)
	{
		hApp=MemAlloc(dwAppMemSize);
		if(NULL == hApp)
			return;
		t_setreg(1,(size_t)hApp);
	}	
	if(fInit)
	{
		if(!fInit(hArg))
		{
			if(NULL != hApp)
				MemFree(hApp);
			return;
		}
	}
	_os_Run();
}

HPARA os_GethApp(void)
{
size_t hApp;

	if(t_getreg(1, &hApp))
		return NULL;
	return (HPARA)hApp;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : os_msgPost
//	函数功能 : 发送消息到指定的任务
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : BOOL
//	参数说明 : HPARA hTask,
//				TMsg *pMsg
///////////////////////////////////////////////////////////////
BOOL os_msgPost(HPARA hTask,TMsg *pMsg)
{
TTask *pTask=(TTask *)hTask;
TMsg *pMessage;
uint32 dwWritePtr;

	if(NULL != pTask)
	{
		if((uint32)(pTask->dwMsgWritePtr - pTask->dwMsgReadPtr)>=MAX_MESSAGE_NUM)
			pTask->dwMsgReadPtr++;

		dwWritePtr=pTask->dwMsgWritePtr%MAX_MESSAGE_NUM;
		pMessage=&pTask->Message[dwWritePtr];
		memcpy(pMessage,pMsg,sizeof(TMsg));
		pTask->dwMsgWritePtr++;
		return TRUE;
	}
	return FALSE;
}

BOOL os_msgRec(TMsg *pMsg)
{
TTask *pTask=(TTask*)pthread_getspecific( g_thread_key );
uint32 dwReadPtr;
TMsg *pMessage;

	if(pTask->dwMsgWritePtr == pTask->dwMsgReadPtr)
		return FALSE;//消息缓冲区空
	//PostMessage时作了冲尾保护，故不需作冲尾判断
	dwReadPtr=pTask->dwMsgReadPtr%MAX_MESSAGE_NUM;
	pMessage=&pTask->Message[dwReadPtr];
	memcpy(pMsg,pMessage,sizeof(TMsg));
	pTask->dwMsgReadPtr++;
	return TRUE;
}

void os_eventPost(HPARA hTask,uint32 dwArg0)
{
TTask *pTask=(TTask *)hTask;

	pTask->dwEvent |= dwArg0;
}

void OS_RunDaemon(uint32 *pdwStatus)
{
TTask *pNext;
uint32 dwStatus=0,dwMs,dwTmp;
static uint32 oldCheckTime=0;

	*pdwStatus	= 0;
	if(NULL == gTasks)
	{
		return;
	}
	os_SEM_P(_PV_task);
	if(oldCheckTime == 0)
		oldCheckTime	= GetMSecs();
	dwTmp	= GetMSecs();	
	dwMs	= (uint32)(dwTmp-oldCheckTime)/1000;	
	if(dwMs > 60)
		dwMs	= 60;
	oldCheckTime	= dwTmp;
	pNext = gTasks;
	while(pNext != NULL)
	{
		if(pNext->byEnMonitor)
		{
			if(pNext->dwTaskErr)
			{
				dwStatus++;
				if(pNext->dwRunTime < 600)
				{
					Trace("%s run resume!!!",pNext->szName);
					pNext->dwTaskErr	= 0;
				}
			}
			else
			{
				pNext->dwRunTime	+= dwMs;
				if(pNext->dwRunTime >= 600)
				{
					pNext->dwTaskErr	= 1;
					Trace("task[%s] run err!!!",pNext->szName);
					dwStatus++;
				}
			}			
		}		
		pNext = pNext->pNext;	
	}
	os_SEM_V(_PV_task);
	*pdwStatus	= dwStatus;	
}

#if(MOS_MSVC)
void printf(const char * fmt, ... )
{
va_list ap;
char tmp[2048];

	va_start(ap, fmt);
	vsprintf(tmp, fmt, ap);
	va_end(ap);

	MSVCTrace(tmp);
}
#endif
