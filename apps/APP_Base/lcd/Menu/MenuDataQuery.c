///////////////////////////////////////////////////////////////
//	文 件 名 : MenuDataQuery.c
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
extern void MeterSelectMp(HPARA hPara);
extern void SelectTime(HPARA hPara);
extern void MeterReadStat(HPARA hPara);
extern void SetAlarmNo(HPARA hUser);
extern void MenuERC(HPARA hUser);
extern void PowerCutStat(HPARA hUser);
extern void SetErcInfo(HPARA hUser);
extern void HPLCLocalCtrl(HPARA hUser);
extern void FailListView(HPARA hPara);

const WIN_STRUCT g_wsVRM[] = {
	{CT_FIXED_MENU, 0, 0, 0, "实时数据",				NULL, MeterSelectMp,  NULL, MS_MP_REAL},
	{CT_FIXED_MENU, 0, 0, 0, "历史日数据",				NULL, SelectTime,	  NULL, TIMETYPE_DAY},
	{CT_FIXED_MENU, 0, 0, 0, "历史月数据",				NULL, SelectTime,	  NULL, TIMETYPE_MON},
	{CT_FIXED_MENU, 0, 0, 0, "曲线数据",				NULL, MeterSelectMp,  NULL, MS_MP_CURV},
	{CT_FIXED_MENU, 0, 0, 0, "数据召读",				NULL, MeterSelectMp,  NULL, MS_MP_DAYDATA},//需添加
	{CT_FIXED_MENU, 0, 0, 0, "抄表统计数据",			NULL, MeterReadStat,  NULL, 0},
#if(APP_SEL == APP_JZQ || APP_SEL == APP_STTU)
	{CT_FIXED_MENU, 0 ,0, 0, "宽带深化应用本地调试",	NULL, HPLCLocalCtrl,  NULL, 0},
#endif
	{CT_FIXED_MENU, 0, 0, 0, "异常告警",				NULL, SetAlarmNo,	  NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "事件记录",				NULL, SetErcInfo,	  NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "停电统计",				NULL, PowerCutStat,   NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "失败列表",				NULL, FailListView,	  NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "立即抄表",				NULL, MeterSelectMp,  NULL, MS_MP_DIRECT},
#ifdef PV_CTRL
	{CT_FIXED_MENU, 0, 0, 0, "光伏协议转换器",			NULL, MeterSelectMp,  NULL, MS_MP_PVSET},
#endif
};

void ViewRealMenu(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
	
	pWin	= WinOpenOnDesk();
	if(NULL == pWin)
		return;
	p=&pWin->iCfg;
	SetLineInfoEx( FONT16, 0, p );
	SetWinStruct( p, g_wsVRM, ArraySize(g_wsVRM), 1 );
	WinOnActive(pWin);
}

