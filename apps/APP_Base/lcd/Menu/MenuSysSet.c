///////////////////////////////////////////////////////////////
//	文 件 名 : MenuSysSet.c
//	文件功能 : 系统维护菜单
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
extern void ViewVersion(HPARA hUser);
extern void TerminalNo(HPARA hUser);
extern void LcdSet(HPARA hPara);
extern void MenuMpStatus(HPARA hUser);
extern void ViewSigBatMenu(HPARA hUser);
extern void ViewModule(HPARA hUser);
extern void SetLcdTime(HPARA hUser);
extern void SetPWD(HPARA hUser);
extern void SelectTestChanel(HPARA hUser);
extern void SetMAClNo(HPARA hUser);
extern void SigBatMenu(HPARA hPara);
extern void XLClear(HPARA hPara);
extern void ViewDW(HPARA hPara);
extern void USBFunc(HPARA hUser);
extern void MenuESAMSet(HPARA hUser);
extern void ClearJCCmd(uint32 dwOad);
extern void SetCycleDispState(HPARA hPara);
extern void ViewCtrlInfo(HPARA hPara);
extern void CheckPass( FV_H fvh ,HPARA hPara);
extern void MenuResetInit(HPARA hUser);
extern void MenuDMAttrSet(HPARA hUser);
extern void MenuPortMonitor(HPARA hUser);
extern void ViewEsamInfo(HPARA hPara);
extern void UserDefineMenu(HPARA hUser);
#if(APP_SEL == APP_FK)
extern void MenuCtrlTest(HPARA hUser);
#endif

const static WIN_STRUCT g_wsSPM[] = 
{
	{CT_FIXED_MENU, 0, 0, 0, "重启终端",				NULL, MenuResetInit,    NULL,	0},
#if(APP_SEL == APP_FK)
	{CT_FIXED_MENU, 0, 0, 0, "控制验证",				NULL, MenuCtrlTest,    NULL,	0},
#endif
	{CT_FIXED_MENU, 0, 0, 0, "终端版本",				NULL, ViewModule,		NULL,	LCD_VS_SYS},
	{CT_FIXED_MENU, 0, 0, 0, "终端编号",				NULL, TerminalNo,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "液晶调节",				NULL, LcdSet,			NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "状态查看",				NULL, MenuMpStatus,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "信号强度与电池电量",		NULL, SigBatMenu,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "无线实时状态",			NULL, ViewModule,		NULL,	LCD_VS_NET},
	{CT_FIXED_MENU, 0, 0, 0, "定位信息",			    NULL, ViewDW,		    NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "终端时间设置",			NULL, SetLcdTime,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "界面密码设置",			NULL, SetPWD,			NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "测试通道设置",			NULL, SelectTestChanel, NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "本地通信模块信息",		NULL, ViewModule,		NULL,	LCD_VS_MODUINFO},
	{CT_FIXED_MENU, 0, 0, 0, "最大需量清零",			NULL, XLClear,			NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "USB功能",					NULL, USBFunc,			NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "ESAM开关",				NULL, MenuESAMSet,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "ESAM信息查询",			NULL, ViewEsamInfo,		NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "轮显界面设置",			NULL, SetCycleDispState,NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "保电及控制状态",			NULL, ViewCtrlInfo,		NULL,	0},
#if((MUSER == MAR_GUANG_ZHOU) && (APP_SEL == APP_FK))
	{CT_FIXED_MENU, 0, 0, 0, "光伏四可调试",			NULL, MenuCtrlTest,    NULL,	0},
#endif
	{CT_FIXED_MENU, 0, 0, 0, "端口授权",				NULL, MenuPortMonitor,	NULL,	0},
	{CT_FIXED_MENU, 0, 0, 0, "自定义操作",				NULL, UserDefineMenu,	NULL,	0},
};

void ParaSetMenu(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;

	pWin	= WinOpenOnDesk();
	if(NULL == pWin)
		return;
	p=&pWin->iCfg;

	SetWinStruct( p, g_wsSPM, ArraySize(g_wsSPM), 1 );
	SetLineInfoEx( FONT16, 0, p );
	WinOnActive(pWin);
}

//void ParaSetMenu(HPARA hUser)
//{
//	CheckPass(_ParaSetMenu,0);
//}

/************************************************************************/
/* 最大需量清零                                                         */
/************************************************************************/
void DoXlClear(HPARA hPara)
{
	TSysData *pSysData = pGetSysData();

	if (pSysData->Program.byStatus == 0x5A)
	{
#if(MOS_LINUX)
		ClearJCCmd(0x43000600);							//需量清零
#endif
		MsgBox(NULL,"需量清零成功!");
	}
	else
	{
		MsgBox(NULL,"未处于编程状态!");
	}
}

void _XLClear(HPARA hPara)
{
	AckMsgBox("确认最大需量清零?",DoXlClear, hPara, NULL, NULL);
}

void XLClear(HPARA hPara)
{
	CheckPass(_XLClear,0);
}

void ViewDW(HPARA hPara)
{
	MsgBoxAutoClose("提示","未获取定位信息",2);
}