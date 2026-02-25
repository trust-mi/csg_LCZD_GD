///////////////////////////////////////////////////////////////
//	文 件 名 : MenuHplcCtrl.c
//	文件功能 : 宽带载波高级深化应用
//	作    者 : 终端软件
//	创建时间 : 2025年10月24日
//	项目名称 ：南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void AreaRecognize(HPARA hPara);
extern void PhaseRecognize(HPARA hPara);
extern void ModLoadCurve(HPARA hPara);
extern void ModAssetManage(HPARA hPara);
extern void HPLCSetTime(HPARA hPara);
extern void exportPlcData(HPARA hPara);
extern void MinCurvCfg(HPARA hPara);

const WIN_STRUCT g_wsHPLC[]=
{
	{CT_FIXED_MENU, 0 ,0,0, "台区识别",			NULL, AreaRecognize,	NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "相位识别",			NULL, PhaseRecognize,	NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "模块负荷曲线",		NULL, ModLoadCurve,		NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "模块资产管理",		NULL, ModAssetManage,	NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "精准对时及万年历", NULL, HPLCSetTime,		NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "一键导出",			NULL, exportPlcData,	NULL, 0},//TaskStatsMenu
	{CT_FIXED_MENU, 0 ,0,0, "分钟采集调试",		NULL, MinCurvCfg,		NULL, 0},
};

void HPLCLocalCtrl(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsHPLC, ArraySize(g_wsHPLC), 1 );
	WinOnActive(pWin);
}
