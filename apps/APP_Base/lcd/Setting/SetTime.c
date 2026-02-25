///////////////////////////////////////////////////////////////
//	文 件 名 : SetTime.c 
//	文件功能 : 终端时钟设置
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
static void OnBtnTime(HPARA hPara);

typedef struct {
//	char szDateTime[20];
	char szDate[11];
	char szTime[9];
}TLcdTerminalTime;

static const WIN_STRUCT g_wsTM[] = 
{
	{CT_STATIC,			1,	PS_WIN_CENT, 0,	 "终端时钟设置", NULL, NULL,	 NULL,	0},
	{CT_EDIT|CT_E_DATE,	4,	PS_WIN_CENT, 11, NULL,			 NULL, NULL,	 NULL,10},
	{CT_EDIT|CT_E_TIME,	8,	PS_WIN_CENT, 9,	 NULL,			 NULL, NULL,	 NULL,8},
//	{CT_EDIT|CT_E_DATE_TIME,	5,	PS_WIN_CENT, 20, NULL,	 NULL, NULL,	 NULL, 19},
	{CT_BTN,			12,	3,			 6,	 "确定",		 NULL, OnBtnTime, NULL,	0},
	{CT_BTN_CANCEL,		12,	11,			 6,	 "取消",		 NULL, NULL,	 NULL,	0},
};

/*
static void OnPaint(HPARA hPara,int nPage)
{
TTime time;
TWin *pWin = GetActiveWin();
TLcdTerminalTime *pCfg = (TLcdTerminalTime *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTM)*sizeof(PARA_WIN_STRUCT));

	memset(pCfg->szDate,0,sizeof(pCfg->szDate));
	memset(pCfg->szTime,0,sizeof(pCfg->szTime));
	GetTime(&time);
	DF_sprintf( pCfg->szDate, "%04d-%02d-%02d", time.wYear, time.Mon, time.Day );
	DF_sprintf( pCfg->szTime, "%02d:%02d:%02d", time.Hour,  time.Min, time.Sec );
//	DF_sprintf(pCfg->szDateTime,"%04d-%02d-%02d %02d:%02d:%02d",time.wYear,time.Mon,time.Day,time.Hour,time.Min,time.Sec);
}
*/
void OnCreate(HPARA hPara)
{
TTime time;
TWin *pWin = GetActiveWin();
TLcdTerminalTime *pCfg = (TLcdTerminalTime *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTM)*sizeof(PARA_WIN_STRUCT));
	
	memset(pCfg->szDate,0,sizeof(pCfg->szDate));
	memset(pCfg->szTime,0,sizeof(pCfg->szTime));
	GetTime(&time);
	DF_sprintf( pCfg->szDate, "%04d-%02d-%02d", time.wYear, time.Mon, time.Day );
	DF_sprintf( pCfg->szTime, "%02d:%02d:%02d", time.Hour,  time.Min, time.Sec );
}

void _SetLcdTime(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
PARA_WIN_STRUCT *pWinPara;
TLcdTerminalTime* pTimeCfg = NULL;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	p=&pWin->iCfg;

	p->fOnCreate    = OnCreate;
	p->fOnTimeOut	= StdTimeOut;
	pWin->ibKeepBackGround = TRUE;

	pWin->hWinVar = MemAlloc(sizeof(TLcdTerminalTime) + ArraySize(g_wsTM)*sizeof(PARA_WIN_STRUCT));
	pTimeCfg	= (TLcdTerminalTime *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTM)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	pWinPara[1].adwPara[2] = (size_t)(pTimeCfg->szDate);
	pWinPara[2].adwPara[2] = (size_t)(pTimeCfg->szTime);

	//p->fOnPaint = OnPaint;
	SetWinStruct(p,g_wsTM,ArraySize(g_wsTM),1);
	WinOnActive(pWin);
}

void SetLcdTime(HPARA hUser)
{
	CheckPass(_SetLcdTime,0);
}

static void OnSetTerminalTime(HPARA hPara)
{
TTime time= {0};
TWin *pWin=GetActiveWin();
TLcdTerminalTime *pLcdCfg=(TLcdTerminalTime *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTM)*sizeof(PARA_WIN_STRUCT));
	
	time.wYear = ASCII2INT(&pLcdCfg->szDate[0],4);
	time.Mon   = ASCII2INT(&pLcdCfg->szDate[5],2);
	time.Day   = ASCII2INT(&pLcdCfg->szDate[8],2);
	time.Hour  = ASCII2INT(&pLcdCfg->szTime[0],2);
	time.Min   = ASCII2INT(&pLcdCfg->szTime[3],2); 
	time.Sec   = ASCII2INT(&pLcdCfg->szTime[6],2);

	if(!TimeIsValid(&time))
	{
		MsgBoxAutoClose("提示","Time format error!", 2);	//2秒后自动关闭窗口
		return;
	}

	SetTime(&time);
	WinClose();
}

static void OnBtnTime(HPARA hPara)
{
	AckMsgBox("确认修改时间?", OnSetTerminalTime,  NULL, NULL, NULL);
}
