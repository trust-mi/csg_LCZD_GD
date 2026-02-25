///////////////////////////////////////////////////////////////
//	文 件 名 :usros.h
//	文件功能 :操作系统隔离层接口
//	作    者 : jiangjy
//	创建时间 : 2015年7月21日
//	项目名称 ：
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#ifndef _USROS_H_
#define _USROS_H_
#ifdef __cplusplus
 #if __cplusplus
	extern "C" {
 #endif
#endif
#if(MOS_MSVC)
#include "VLinuxTypes.h"
#elif(MOS_LINUX)
#include <pthread.h>
#include <sys/fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <termios.h>
#include <limits.h>
#include <dirent.h>
#include <unistd.h>
#include <utime.h>
#include <asm/ioctl.h>
#include <sys/reboot.h>
#include <linux/rtc.h>
#include <net/if.h>
#include <net/route.h>
#include <net/if_arp.h>
#include <signal.h>
#include <errno.h>
#include <stdlib.h>
#endif

#define TASK_ERR_CREATE		  (-1)
#define TASK_ERR_INVALIDENTRY (-2)	//入口函数错误
#define TASK_ERR_NOPCB		  (-3)	//没有足够的控制块

//任务优先级定义
#ifdef _MSC_VER
#define MTPRI_WATCHDOG	-13         //WATCHDOG优先级
#define MTPRI_ROOT		-12         //ROOT优先级
#define MTPRI_HIGH		-10         //高优先级
#define MTPRI_NORMAL	0			//中优先级
#define MTPRI_LOW		13          //低优先级
#define MTPRI_SYSTEM	MTPRI_HIGH  //默认系统任务优先级
#define MTPRI_USER		MTPRI_NORMAL//默认用户任务优先级
#elif(MOS_LINUX)
#define MTPRI_WATCHDOG	90			//WATCHDOG优先级
#define MTPRI_ROOT		85			//WATCHDOG优先级
#define MTPRI_HIGH		80			//高优先级
#define MTPRI_NORMAL	50			//中优先级
#define MTPRI_LOW		20          //低优先级
#define MTPRI_SYSTEM	MTPRI_HIGH  //默认系统任务优先级
#define MTPRI_USER		MTPRI_NORMAL//默认用户任务优先级
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : os_Init
//	函数功能 : 基础平台入口
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void os_Init(void);
void os_Sleep(uint32 dwMs);

typedef struct _TTKI{
	char *iszName;
	FV_H ifTaskEntry;
	uint32 iPri;
	uint32 idwStackSize;
	HPARA iArg;
	BOOL	bNoDetached;				//禁止分离（ＴＲＵＥ时，只有已经安装的任务返回时才返回）
	uint32	dwSlice_MaxRunSecs;			//任务执行最多执行秒数
}TTKI;
///////////////////////////////////////////////////////////////
//	函 数 名 : os_tkInstall
//	函数功能 : 安装任务
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : INT >=0时为实际的APPID号,否则为错误原因
//	参数说明 : TTKI *pTKI
///////////////////////////////////////////////////////////////
INT os_tkInstall(TTKI *pTKI);
HPARA os_GethTaskByName(char *pszTaskName);
HPARA os_GethApp(void);
HPARA os_GethTask(void);

///////////////////////////////////////////////////////////////
//	函 数 名 : StdTaskEntry
//	函数功能 : 标准任务入口
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月5日
//	返 回 值 : void
//	参数说明 : FB_V fInit,-需要执行的初始化操作
//				HPARA hPara 传入fInit的参数
//				 uint32 dwAppMemSize--任务私有空间大小
///////////////////////////////////////////////////////////////
void StdTaskEntry(FB_H fInit, HPARA hPara,uint32 dwAppMemSize);

//设置、取消定时器
BOOL os_SetTimer(uint32 dwTimerID,uint32 dwMSTime);
void os_KillTimer(uint32 dwTimerID);
typedef enum{MCMD_ONTIMEOUT=1,MCMD_ONEVENT,MCMD_ONMESSAGE}MCMD;//定时、事件、消息
///////////////////////////////////////////////////////////////
//	函 数 名 : os_OnCommand
//	函数功能 : 关联消息处理函数 
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月4日
//	返 回 值 : void
//	参数说明 : MCMD CMDID,
//				HPARA fFun
///////////////////////////////////////////////////////////////
void os_OnCommand(MCMD CMDID,HPARA fFun);

///////////////////////////////////////////////////////////////
//	函 数 名 : os_SEMInit
//	函数功能 : PV操作初始化
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : HPARA
//	参数说明 : void
///////////////////////////////////////////////////////////////
HPARA os_SEMInit(void);
void os_SEM_P(HPARA hPV);
void os_SEM_V(HPARA hPV);
void os_DisableMonitor(void);
void SaveTraceFile(void);
void SetTracePath(char* path);
void Trace(char *szLogInfo,...);
void AddTrace(HPARA hszLogInfo);
uint16 ReadLogInfo( uint32 dwRPtr, uint8* szBuf);
void TraceHex(char *pInfo,uint8 *pBuf,uint16 wDataLen);
char* ctimestr(uint8 type,uint32 data);
//系统定制PV(最大8个)
#define MPV_GVARS    		0		
#define MPV_BSP	    		1
#define MPV_EVENTPTR   		2		
void SM_P(uint32 pvID);
void SM_V(uint32 pvID);

typedef struct _TMsg{
	size_t dwSTKID;					//发送方任务ID
	uint32 dwMsgID;					//消息名称
	uint32 adwArgs[8];				//消息参数
}TMsg;
///////////////////////////////////////////////////////////////
//	函 数 名 : os_msgPost
//	函数功能 : 发送消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : BOOL
//	参数说明 : HPARA hApp,
//				TMsg *pMsg
///////////////////////////////////////////////////////////////
BOOL os_msgPost(HPARA hApp,TMsg *pMsg);
BOOL os_msgRec (TMsg *pMsg);
void os_eventPost(HPARA hApp,uint32 dwArg0);

void initSysDog(uint8 dogType);

#ifdef __cplusplus
 #if __cplusplus
	}
 #endif
#endif
#endif


