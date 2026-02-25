///////////////////////////////////////////////////////////////
//	文 件 名 : MenuEnergyQuality.c
//	文件功能 : 查看实时数据菜单
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 : 
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void ViewEnergyMonitor(HPARA hUser);

const WIN_STRUCT g_wsMEM[]=
{
	{CT_FIXED_MENU, 0,0,0, "谐波数据",					NULL, ViewEnergyMonitor,	NULL, ENGY_MON_HARMO},
	{CT_FIXED_MENU, 0,0,0, "电压监测数据",				NULL, ViewEnergyMonitor,	NULL, ENGY_MON_VOLT},
	{CT_FIXED_MENU, 0,0,0, "电压不平衡度越限统计数据",	NULL, ViewEnergyMonitor,	NULL, ENGY_MON_VOL_LMT},
	{CT_FIXED_MENU, 0,0,0, "电流不平衡度越限统计数据",	NULL, ViewEnergyMonitor,	NULL, ENGY_MON_CUR_LMT},
	{CT_FIXED_MENU, 0,0,0, "功率因数区段统计数据",		NULL, ViewEnergyMonitor,	NULL, ENGY_MON_FAC},
};

void EnergyQuality(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsMEM, ArraySize(g_wsMEM), 1 );
	WinOnActive(pWin);
}
