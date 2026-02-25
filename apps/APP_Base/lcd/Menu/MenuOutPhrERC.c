///////////////////////////////////////////////////////////////
//	文 件 名 : MenuOutPhrERC.c
//	文件功能 : 断相事件显示列表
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

const WIN_STRUCT g_wsMECOutPhr[]=
{
	{CT_FIXED_MENU, 3,0,0, "A相断相事件",			NULL, ViewEventRecord,	NULL, ERC_OUT_PHR_A},
	{CT_FIXED_MENU, 3,0,0, "B相断相事件",			NULL, ViewEventRecord,	NULL, ERC_OUT_PHR_B},
	{CT_FIXED_MENU, 3,0,0, "C相断相事件",			NULL, ViewEventRecord,	NULL, ERC_OUT_PHR_C},
};

void MenuOutPhrERC(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsMECOutPhr, ArraySize(g_wsMECOutPhr), 1 );
	WinOnActive(pWin);
}
