///////////////////////////////////////////////////////////////
//	文 件 名 : MenuSysMangPara.c
//	文件功能 : 系统使用信息
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void ViewSysUsage(HPARA hUser);

const WIN_STRUCT g_wsMPM[] = {
	{CT_FIXED_MENU, 0, 0, 0, "CPU占用率",		NULL, ViewSysUsage	, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "内存占用率",		NULL, ViewSysUsage	, NULL, 1},
	{CT_FIXED_MENU, 0, 0, 0, "存储空间使用率",	NULL, ViewSysUsage	, NULL, 2},
};

void SysManageMenu(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	
	p=&pWin->iCfg;
	SetLineInfoEx( FONT16, 0, p );
	SetWinStruct( p, g_wsMPM, ArraySize(g_wsMPM), 1 );
	WinOnActive(pWin);
}
