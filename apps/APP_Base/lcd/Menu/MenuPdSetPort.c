///////////////////////////////////////////////////////////////
//	文 件 名 : MenuPdSetPort.c
//	文件功能 : 配电端口及路由转发
//	作    者 : 终端软件
//	创建时间 : 2025年11月02日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#ifdef SOFTWARE_PLAT_EULER
#if(APP_SEL == APP_STTU)
extern void SetPortCfg(HPARA hUser);
extern void SetSerCfg(HPARA hUser);
extern void SetPDVideo(HPARA hUser);
const WIN_STRUCT g_wsPDSM[] = {
	{CT_FIXED_MENU, 0, 0, 0, "安全维护端口设置",	NULL, SetSerCfg		,NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "通用端口外部设置",	NULL, SetPortCfg	,NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "路由转发规则设置",	NULL, SetPDVideo	,NULL, 0},
};

void SysPdSetPortMenu(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	
	p=&pWin->iCfg;
	SetLineInfoEx( FONT16, 0, p );
	SetWinStruct( p, g_wsPDSM, ArraySize(g_wsPDSM), 1 );
	WinOnActive(pWin);
}
#endif
#endif