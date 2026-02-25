///////////////////////////////////////////////////////////////
//	文 件 名 : MenuMpStatus.c
//	文件功能 : 事件记录菜单文件
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 : 
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void MeterSelectMp(HPARA);
extern void ViewModule(HPARA hUser);

const WIN_STRUCT g_wsMpStatus[]=
{
	{CT_FIXED_MENU, 0,0,0, "终端状态",			NULL, ViewModule,		NULL, LCD_VS_STST},
	{CT_FIXED_MENU, 0,0,0, "编程状态",			NULL, ViewModule,		NULL, LCD_VS_PROG_STA},
	{CT_FIXED_MENU, 0,0,0, "停电统计",			NULL, ViewModule,		NULL, LCD_VS_PC},
	{CT_FIXED_MENU, 0,0,0, "电压断相",			NULL, MeterSelectMp,	NULL, MS_MP_DYDX},
	{CT_FIXED_MENU, 0,0,0, "电流极性",			NULL, MeterSelectMp,	NULL, MS_MP_DLJX},
	{CT_FIXED_MENU, 0,0,0, "电压相序",			NULL, MeterSelectMp,	NULL, MS_MP_DYXX},
};

void MenuMpStatus(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsMpStatus, ArraySize(g_wsMpStatus), 1 );
	WinOnActive(pWin);
}
