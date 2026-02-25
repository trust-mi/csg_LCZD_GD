///////////////////////////////////////////////////////////////
//	文 件 名 : MenuParaFix.c
//	文件功能 : 参数定制菜单
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void LCDAddMeter(HPARA hPara);
extern void SetCommunicatePara(HPARA hPara);
extern void SetLimitPara(HPARA hUser);
extern void SetJLPara(HPARA hUser);

const WIN_STRUCT g_wsViewPara[] = 
{
	{CT_FIXED_MENU, 0, 0, 0, "通信通道设置",		NULL, SetCommunicatePara, NULL, 1},
	{CT_FIXED_MENU, 0, 0, 0, "测量点参数设置",		NULL, LCDAddMeter, NULL, 2},
	{CT_FIXED_MENU, 0, 0, 0, "限值参数查询",		NULL, SetLimitPara, NULL, 1},
	{CT_FIXED_MENU, 0, 0, 0, "级联参数查询与设置",	NULL, SetJLPara, NULL, 0},
};

void ViewParaMenu(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
	
	pWin	= WinOpenOnDesk();
	if(NULL == pWin)
		return;
	p=&pWin->iCfg;
	SetWinStruct( p, g_wsViewPara, ArraySize(g_wsViewPara), 1 );
	SetLineInfoEx( FONT16, 0, p );
	WinOnActive(pWin);
}


