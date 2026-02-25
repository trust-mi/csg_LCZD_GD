#include "os.h"
#include "usrfunc.h"
#if(!MOS_MSVC)
#include "hal.h"

#if(ECU)
static WATCHDOG_DEVICE *shWatchDog=NULL;
#endif

#endif
#define	TIMERID_1000MS	101

extern void OS_RunDaemon(uint32 *pdwStatus);
static void _WatchDog(void)
{
#if(!MOS_MSVC)

#if(ECU)
	if(NULL!= shWatchDog)
		shWatchDog->watchdog_clear(shWatchDog);
#endif

#endif
}

static void _OnTimerOut(uint32 dwTimerID)
{
uint32 dwStatus=0;

	OS_RunDaemon(&dwStatus);
	if(dwStatus == 0)	
		_WatchDog();
}

static BOOL _Init(HPARA hArg)
{//打开端口上的驱动(hArg为端口ID)
	//1、关联消息处理	
	os_OnCommand(MCMD_ONTIMEOUT,_OnTimerOut);
	os_SetTimer(TIMERID_1000MS,1000);	
	return TRUE;
}

void *TK_WatchDog(void *arg)
{
	StdTaskEntry(_Init,0,0);
	return NULL;
}

void initSysDog(uint8 dogType)
{
TTKI tki={0};
uint32 dwTimeOut=300;

#if(!MOS_MSVC)
#if(ECU)
	if(dogType)
	{
		shWatchDog = (struct tag_WATCHDOG_DEVICE *)hal_device_get(HW_DEVICE_ID_WATCHDOG);
		if(NULL != shWatchDog)
		{
			shWatchDog->watchdog_set_period(shWatchDog,dwTimeOut);
		}
		else
		{
			Trace("init watchdog err!!!");
			return;
		}	
	}
#endif
#endif
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_WatchDog;
	tki.iPri		= 90;
	tki.idwStackSize= 0x10000;
	tki.iszName		= "watchdog";
	tki.iArg		= (HPARA)dwTimeOut;
	os_tkInstall(&tki);
}

