///////////////////////////////////////////////////////////////
//	文 件 名 :ECU_PowerOff.c
//	文件功能 :能源控制器掉电处理
//	作    者 : 孙可
//	创建时间 : 2021年7月24日
//	项目名称 ：Protocol
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "alarm.h"
#include "hal.h"
#if(MOS_LINUX)
#include "libsysfs_gpio.h"
#endif

BOOL GetPowerStatus(int *pStatus)
{
	/* 交流供电/直流供电未知,判掉电监测引脚 */	
	BOOL bRc;
	int state;
#if(MOS_LINUX)
	int ret;
	struct hal_device_power *pwr = (struct hal_device_power *)hal_device_get("power");

	bRc = TRUE;
	state = 0;	
	if(NULL != pwr)
	{
		ret = pwr->mode_get(pwr, 0, &state);
		
		if(ret >= 0)
		{
			*pStatus = state;
			bRc = TRUE;
		}	
		hal_device_release((struct hal_device *)pwr);
	}
#else
	bRc = TRUE;
	state = 1;
#endif
	return bRc;
}

/*	初始化ECU掉电检测引脚 */
void Init_Power_Detect(void)
{
	int state = 0;
	
	if(GetPowerStatus(&state))
		printf("AC power state %d\n", state);
	else
		printf("Get power state fail\n");
	
	gVars.PowerStatus = gVars.PowerStatusBak = (uint8)state;
}

/* 	掉电监视(根据掉电检测引脚或交采值) */
void Power_Off_Daemon(void)
{
static BOOL PowerOff_delay_flag=FALSE;
static uint32 PowerOff_delay_ms=0;
int status = 0x00;

	//定时读取电源状态
    if(GetPowerStatus(&status))
	{
		gVars.PowerStatus = (0x00 == status) ? OFF : ON;
	}

	if(gVars.PowerStatus != gVars.PowerStatusBak)
	{
		gVars.PowerStatusBak = gVars.PowerStatus;
		if(gVars.PowerStatusBak == OFF)
		{/* 交流电掉电 */
			if(!PowerOff_delay_flag)
			{
				Trace("Power off!!!");
				Hook_Save_XL_File();		//转存需量文件
				Hook_Save_Evt_File();		//转存事件文件	
				Hook_Save_Stat_Dat();		//转存统计文件
				Hook_Save_FreezeVar_Dat();	//转存冻结相关变量文件
				Hook_Save_Alarm_File();		//转存告警文件
				PowerOff_delay_flag = TRUE;
				PowerOff_delay_ms	= GetMSecs();
#if(MOS_LINUX)
				sync();
#endif
			}
		}
		else
			Trace("Power on!!!");
	}
	/* 事件掉电特殊处理 */
	if(PowerOff_delay_flag)
	{
		/* 掉电后90s存储掉电数据文件 */
		if((uint32)((GetMSecs() - PowerOff_delay_ms)) >= 90000)
		{
			PowerOff_delay_flag = FALSE;
			if(gVars.PowerStatusBak == OFF)
			{			
				Hook_Save_Alarm_File();		//转存告警文件
				Hook_Save_Evt_File();		//转存事件文件
#if(MOS_LINUX)
				sync();
#endif
				Trace("Power off save file OK!!!");
			}			
		}
	}
}

BOOL GetACPowerStatus(void)
{/*	获取交流电是否有电 */
	return gVars.PowerStatusBak;
}


