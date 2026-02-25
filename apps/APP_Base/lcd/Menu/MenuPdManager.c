///////////////////////////////////////////////////////////////
//	文 件 名 : MenuPdManager.c
//	文件功能 : 配电物联管理与维护
//	作    者 : 终端软件
//	创建时间 : 2025年10月10日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#ifdef SOFTWARE_PLAT_EULER
#if(APP_SEL == APP_STTU)
extern void ViewQRCode(HPARA hUser);
extern void SetPDChannel(HPARA hUser);
extern void SysPdSetPortMenu(HPARA hUser);
const WIN_STRUCT g_wsPDM[] = {
	{CT_FIXED_MENU, 0, 0, 0, "物联二维码",				NULL, ViewQRCode		, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "智能运维参数设置",		NULL, SetPDChannel		, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "物联业务通道参数设置",	NULL, SetPDChannel		, NULL, 1},
	{CT_FIXED_MENU, 0, 0, 0, "端口及路由转发设置",		NULL, SysPdSetPortMenu	, NULL, 0},
};

void SysPdManageMenu(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	
	p=&pWin->iCfg;
	SetLineInfoEx( FONT16, 0, p );
	SetWinStruct( p, g_wsPDM, ArraySize(g_wsPDM), 1 );
	WinOnActive(pWin);
}
#endif
#endif