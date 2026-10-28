///////////////////////////////////////////////////////////////
//	文 件 名 : MenuCustomAction.c
//	文件功能 : 自定义操作
//	作    者 : 终端软件
//	创建时间 : 2025年10月28日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void CheckPass( FV_H fvh ,HPARA hPara);
extern void TerminalNo(HPARA hUser);
extern void SetMAClNo(HPARA hUser);
extern void MenuDMAttrSet(HPARA hUser);
extern void MenuHplcHzSet(HPARA hUser);
extern void MenuDataShareSet(HPARA hUser);
extern void MenuCcoPwSet(HPARA hUser);
extern void MenuCCOReboot(HPARA hUser);

const static WIN_STRUCT g_root_wsSPM[] =
{
	{CT_FIXED_MENU, 0, 0, 0, "终端编号设置",			NULL, TerminalNo,		NULL,	1},
	{CT_FIXED_MENU, 0, 0, 0, "冻结属性",				NULL, MenuDMAttrSet,	NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "终端MAC地址设置",			NULL, SetMAClNo,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "宽带载波频段",			NULL, MenuHplcHzSet,	NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "本地路由功率",			NULL, MenuCcoPwSet,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "本地路由复位",			NULL, MenuCCOReboot,	NULL,	0},
#if (APP_SEL == APP_STTU)
#ifdef FUNC_DATASHARE
	{CT_FIXED_MENU, 0, 0, 0, "数据共享设置",			NULL, MenuDataShareSet,	NULL,	0},
#endif
#endif
};

const static WIN_STRUCT g_wsSPM[] =
{
	{CT_FIXED_MENU, 0, 0, 0, "冻结属性",				NULL, MenuDMAttrSet,	NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "宽带载波频段",			NULL, MenuHplcHzSet,	NULL,	0},
#if (APP_SEL == APP_STTU)
#ifdef FUNC_DATASHARE
	{CT_FIXED_MENU, 0, 0, 0, "数据共享设置",			NULL, MenuDataShareSet,	NULL,	0},
#endif
#endif
};

void _UserDefineMenu(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
uint8 root = (uint8)(size_t)hUser;

	pWin	= WinOpenOnDesk();
	if(NULL == pWin)
		return;
	p=&pWin->iCfg;
	if (root)
	{
		SetWinStruct( p, g_root_wsSPM, ArraySize(g_root_wsSPM), 1 );
	}
	else
	{
		SetWinStruct( p, g_wsSPM, ArraySize(g_wsSPM), 1 );
	}
	SetLineInfoEx( FONT16, 0, p );
	WinOnActive(pWin);
}

void UserDefineMenu(HPARA hUser)
{
	CheckPass(_UserDefineMenu,0);
}
