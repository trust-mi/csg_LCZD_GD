///////////////////////////////////////////////////////////////
//	文 件 名 : MenuEventRecord.c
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
extern void ViewEventRecord(HPARA hPara);
extern void MenuVolERC(HPARA hUser);
extern void MenuLosCurERC(HPARA hUser);
extern void MenuOutPhrERC(HPARA hUser);

const WIN_STRUCT g_wsMEC[]=
{
	{CT_FIXED_MENU, 0,0,0, "需量事件",			NULL, ViewEventRecord,	NULL, ERC_XL_Man},
	{CT_FIXED_MENU, 0,0,0, "编程事件",			NULL, ViewEventRecord,  NULL, ERC_PROG},
	{CT_FIXED_MENU, 0,0,0, "失压事件",			NULL, MenuVolERC,		NULL, 0},
	{CT_FIXED_MENU, 0,0,0, "失流事件",			NULL, MenuLosCurERC,	NULL, 0},
	{CT_FIXED_MENU, 0,0,0, "断相事件",			NULL, MenuOutPhrERC,	NULL, 0},
	{CT_FIXED_MENU, 0,0,0, "掉电/上电事件",		NULL, ViewEventRecord,	NULL, ERC_POWER_CUT},
	{CT_FIXED_MENU, 0,0,0, "清零事件",			NULL, ViewEventRecord,	NULL, ERC_CLEAR},
	{CT_FIXED_MENU, 0,0,0, "校时事件",			NULL, ViewEventRecord,	NULL, ERC_TIMING},
	{CT_FIXED_MENU, 0,0,0, "表端钮盒开启事件",	NULL, ViewEventRecord,	NULL, ERC_MP_ON},
	{CT_FIXED_MENU, 0,0,0, "表盖开启事件",		NULL, ViewEventRecord,	NULL, ERC_MP_OPEN},
	{CT_FIXED_MENU, 0,0,0, "箱门开闭事件",		NULL, ViewEventRecord,	NULL, ERC_DOOR_CLOSE},
	{CT_FIXED_MENU, 0,0,0, "消息认证错误事件",	NULL, ViewEventRecord,	NULL, ERC_AUTH_ERR},
};

void MenuERC(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsMEC, ArraySize(g_wsMEC), 1 );
	WinOnActive(pWin);
}
