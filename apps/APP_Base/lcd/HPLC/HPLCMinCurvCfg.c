///////////////////////////////////////////////////////////////
//	文 件 名 : ViewStats.c
//	文件功能 : 查看任务数据统计
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "module.h"
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
//static int nFuncType;

void MinTaskStats(HPARA hPara);
void MinCurvUpSta(HPARA hUser);
void StartReportLoadData(HPARA hPara);
void StopReportLoadData(HPARA hPara);

typedef struct _TLcdMinCurv{
	char Buf[WS_TXT_SIZE][31];
}TLcdMinCurv;

const WIN_STRUCT g_wsMinCurv[]=
{
	{CT_FIXED_MENU, 0,0,0, "分钟采集开关设置",		NULL, MinCurvUpSta, NULL, 0},
//	{CT_FIXED_MENU, 2,0,0, "分钟采集任务数据统计",	NULL, MinTaskStats, NULL, 0},
};
const WIN_STRUCT g_wsMODUPSET[] =
{
	{CT_STATIC, 2|PS_ROW_CENT,PS_WIN_CENT,0, "分钟采集开关", NULL, NULL, NULL, 0},

	{CT_BTN,	8,PS_WIN_LEFT|4,6, "开启", NULL, StartReportLoadData, NULL, 0},
	{CT_BTN,	8,PS_WIN_RIGT|4,6, "关闭",NULL, StopReportLoadData, NULL, 0},
};
//////////////////////////////////////////////////////////////////////////
//	函 数 名 : TaskStatsMenu
//	函数功能 : 任务统计数据菜单
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2026年 2 月 5 日
//	返 回 值 : void
//	参数说明 : HPARA hPara
//////////////////////////////////////////////////////////////////////////
void MinCurvCfg(HPARA hPara)
{
	TWin *pWin;
	TDCCfg *p;

	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p=&pWin->iCfg;

	SetWinStruct(p, g_wsMinCurv, ArraySize(g_wsMinCurv), 1);
	SetLineInfoEx(FONT16, 4, p );
	WinOnActive(pWin);
}
void MinCurvUpSta(HPARA hPara)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnTimeOut = StdTimeOut;
//	p->fOnCreate = OnCreate;
	SetLineInfoEx(FONT16, 4, p );
	SetWinStruct( p, g_wsMODUPSET, ArraySize(g_wsMODUPSET), 1 );
	WinOnActive(pWin);
}
/*void MinCurvUpSta(HPARA hUser)
{
	TWin *pWin = WinOpenOnDesk();
	TLcdMinCurv *pCfgPara;
	PARA_WIN_STRUCT *pWinPara;
	TDCCfg *p;
	uint8 byI;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	nFuncType = (int)(size_t)hUser;
	p->fOnTimeOut = StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TLcdMinCurv) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdMinCurv *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
	{
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	}
	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}*/

void GetModUpSta(HPARA hPara)
{
	uint8 buf;

	if(sys_CSGxxParaRead(0,0xE000120B,&buf,1)==CSG_PARAM_SUCCESS)
	{
		switch(buf)
		{
		case 0:
			MsgBox(NULL,"上报关闭");
			break;
		case 1:
			MsgBox(NULL,"上报开启");
			break;
		default:
			MsgBox(NULL,"查询失败!");
			break;
		}
		os_Sleep(3000);
		WinClose();
		return;
	}
	else
	{
		MsgBox(NULL,"查询失败!");
		os_Sleep(2000);
		WinClose();
		return;
	}
}

void SetModUpSta(HPARA hPara)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 4, p );
	SetWinStruct( p, g_wsMODUPSET, ArraySize(g_wsMODUPSET), 1 );
	WinOnActive(pWin);
}

void StartReportLoadData(HPARA hPara)
{
	uint8 buf;

	if(sys_CSGxxParaWrite(0,0xE000120B,&buf,1))
		MsgBox(NULL, "启动成功!");
	else
		MsgBox(NULL, "启动失败!");
	os_Sleep(2000);
	WinClose();
	return;
}

void StopReportLoadData(HPARA hPara)
{
	uint8 buf;

	if(sys_CSGxxParaWrite(0,0xE000120B,&buf,1))
		MsgBox(NULL, "关闭成功!");
	else
		MsgBox(NULL, "关闭失败!");
	os_Sleep(2000);
	WinClose();
	return;
}
