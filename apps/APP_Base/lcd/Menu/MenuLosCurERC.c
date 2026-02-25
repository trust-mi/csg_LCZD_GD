///////////////////////////////////////////////////////////////
//	文 件 名 : MenuLosCurERC.c
//	文件功能 : 失流事件显示列表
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

const WIN_STRUCT g_wsMECLosCur[]=
{
	{CT_FIXED_MENU, 3,0,0, "A相失流事件",			NULL, ViewEventRecord,	NULL, ERC_LOS_CUR_A},
	{CT_FIXED_MENU, 3,0,0, "B相失流事件",			NULL, ViewEventRecord,	NULL, ERC_LOS_CUR_B},
	{CT_FIXED_MENU, 3,0,0, "C相失流事件",			NULL, ViewEventRecord,	NULL, ERC_LOS_CUR_C},
};

void MenuLosCurERC(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsMECLosCur, ArraySize(g_wsMECLosCur), 1 );
	WinOnActive(pWin);
}
