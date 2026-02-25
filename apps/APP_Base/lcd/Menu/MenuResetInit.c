///////////////////////////////////////////////////////////////
//	文 件 名 : MenuResetInit.c
//	文件功能 : 系统初始化菜单
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void CheckPass( FV_H fvh ,HPARA hPara);
extern void LcdReset0(HPARA hUser);
extern void LcdReset1(HPARA hUser);
extern void LcdReset2(HPARA hUser);
extern void LcdReset3(HPARA hUser);
extern void LcdReset4(HPARA hUser);
extern void LcdReset5(HPARA hUser);
extern void LcdReset6(HPARA hUser);
extern void LcdReset7(HPARA hUser);
const WIN_STRUCT g_wsReset[]=
{
	{CT_FIXED_MENU, 0, 0, 0, "终端重启",		NULL, LcdReset0,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "数据初始化",		NULL, LcdReset1,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "参数初始化",		NULL, LcdReset2,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "清除表档案",		NULL, LcdReset3,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "清除任务参数",	NULL, LcdReset4,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "清除抄表配置",	NULL, LcdReset5,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "清除数据推送",	NULL, LcdReset6,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "清除录波文件",	NULL, LcdReset7,		NULL,	0},
};

void _MenuResetInit(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsReset, ArraySize(g_wsReset), 1 );
	WinOnActive(pWin);
}

void MenuResetInit(HPARA hUser)
{
	CheckPass(_MenuResetInit,0);
}