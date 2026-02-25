///////////////////////////////////////////////////////////////
//	文 件 名 : MenuPowerCutSta.c
//	文件功能 : 停电统计菜单
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void ViewPowerCut(HPARA hUser);
extern void SelectTime(HPARA hUser);

const WIN_STRUCT g_wsPCS[]=
{
	{CT_FIXED_MENU, 3,0,0, "当前停电统计数据",		NULL, ViewPowerCut,	NULL, POWER_CUT_CUR},
	{CT_FIXED_MENU, 0,0,0, "历史日停电统计数据",	NULL, SelectTime,	NULL, POWER_CUT_DAY},
	{CT_FIXED_MENU, 0,0,0, "历史月停电统计数据",	NULL, SelectTime,	NULL, POWER_CUT_MON},
};

void PowerCutStat(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 3, p );
	SetWinStruct( p, g_wsPCS, ArraySize(g_wsPCS), 1 );
	WinOnActive(pWin);
}
