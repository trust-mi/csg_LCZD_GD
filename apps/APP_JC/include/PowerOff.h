/*	PowerOff.h
	能源控制器掉电检测 */

#ifndef _PowerOff_h
#define _PowerOff_h

enum{
	POWER_OFF_NO_DELAY		=	0,
	POWER_OFF_DELAY_1Min	=	1,
};

/*	初始化ECU掉电检测引脚 */
void Init_Power_Detect(void);

/* 	掉电监视(根据掉电检测引脚或交采值) */
void Power_Off_Daemon(void);

/*	获取交流电是否有电  */
BOOL GetACPowerStatus(void);

#endif


