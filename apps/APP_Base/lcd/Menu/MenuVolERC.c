///////////////////////////////////////////////////////////////
//	文 件 名 : MenuVolERC.c
//	文件功能 : 失压事件菜单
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

const WIN_STRUCT g_wsMECVol[]=
{
	{CT_FIXED_MENU, 3,0,0, "A相失压事件",			NULL, ViewEventRecord,	NULL, ERC_LOS_VOL_A},
	{CT_FIXED_MENU, 3,0,0, "B相失压事件",			NULL, ViewEventRecord,	NULL, ERC_LOS_VOL_B},
	{CT_FIXED_MENU, 3,0,0, "C相失压事件",			NULL, ViewEventRecord,	NULL, ERC_LOS_VOL_C},
};

void MenuVolERC(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsMECVol, ArraySize(g_wsMECVol), 1 );
	WinOnActive(pWin);
}
