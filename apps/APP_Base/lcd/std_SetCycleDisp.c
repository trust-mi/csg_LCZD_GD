///////////////////////////////////////////////////////////////
//	文 件 名 : std_SetCycleDisp.c
//	文件功能 : 巡显内容设置
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static void OnBtnOk(HPARA hPara);
static void OnCycleDispTopic(HPARA hObj);
static void OnCycleDispType(HPARA hObj);
extern void CheckPass( FV_H fvh ,HPARA hPara);
extern void InitCycleDispStatus();
extern uint8 GetCycleDispPage();
extern BOOL GetCycleDispStatus(uint8 byPage, char** ppPageName,  BOOL* pShow);
extern BOOL SetCycleDispStatus(uint8 byPage, BOOL bShow);

typedef struct _TLcdEthStationPara{
	TListCtrl CycleDispTopic;
	TListCtrl DispType;
	uint8	nLastSelectID;
}TCycleDispPara;


static const WIN_STRUCT s_cycleDispState[] = {
	{CT_STATIC,		0,	PS_WIN_CENT,	0,	"轮显界面",	NULL,	NULL,				NULL, 0},
	{CT_LISTCTRL,	2,	PS_WIN_CENT,	16,	NULL,		NULL,	OnCycleDispTopic,	NULL, 0},
	{CT_STATIC,		5,	PS_WIN_CENT,	0,	"显示方式", NULL,	NULL,				NULL, 0},
	{CT_LISTCTRL,	7,	PS_WIN_CENT,	16,	NULL,		NULL,	OnCycleDispType,	NULL, 0},
	{CT_BTN,		10,	PS_WIN_LEFT|6,	6,	"设置",		NULL,	OnBtnOk,			NULL, 0},
	{CT_BTN_CANCEL,	10,	PS_WIN_RIGT|6,	6,	"返回",		NULL,	NULL,				NULL, 0},
};

static void OnCycleDispTopic(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
BOOL bShow = FALSE;
TWin *pWin = GetActiveWin();	
TCycleDispPara *pLcdCfg=(TCycleDispPara *)(((size_t)pWin->hWinVar) + ArraySize(s_cycleDispState)*sizeof(PARA_WIN_STRUCT));

	GetCycleDispStatus((uint8)p->nSelectID,&p->pszMsg,&bShow);

	if(pLcdCfg->nLastSelectID != p->nSelectID)
	{
		pLcdCfg->DispType.nSelectID = bShow ? 0 : 1;
		pLcdCfg->nLastSelectID = p->nSelectID;
	}
}

static void OnCycleDispType(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	if(p->nSelectID)
		p->pszMsg = "隐藏";
	else
		p->pszMsg = "显示";
}

static void OnBtnOk(HPARA hPara)
{
TWin *pWin = GetActiveWin();	
TCycleDispPara *pLcdCfg=(TCycleDispPara *)(((size_t)pWin->hWinVar) + ArraySize(s_cycleDispState)*sizeof(PARA_WIN_STRUCT));
	
	SetCycleDispStatus((uint8)pLcdCfg->CycleDispTopic.nSelectID,(0 == pLcdCfg->DispType.nSelectID)?TRUE:FALSE);	
	MsgBoxAutoClose("提示", "成功", 2);
}

void _SetCycleDispState(HPARA hPara)
{
TWin *pWin;
TDCCfg *p;
TCycleDispPara *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	
	pWin->hWinVar = MemAlloc(sizeof(TCycleDispPara) + ArraySize(s_cycleDispState)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TCycleDispPara *)(((size_t)pWin->hWinVar) + ArraySize(s_cycleDispState)*sizeof(PARA_WIN_STRUCT));		
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	pWinPara[1].adwPara[1] = (size_t)(&pLcdCfg->CycleDispTopic);
	pWinPara[3].adwPara[1] = (size_t)(&pLcdCfg->DispType);	
	pLcdCfg->CycleDispTopic.nMaxNum = GetCycleDispPage();
	pLcdCfg->CycleDispTopic.nSelectID = 0;
	pLcdCfg->DispType.nMaxNum = 2;
	pLcdCfg->DispType.nSelectID = 0;
	pLcdCfg->nLastSelectID = 0;
	//InitCycleDispStatus();
	p = &pWin->iCfg;
	SetLineInfoEx(FONT16, 4, p);
	SetWinStruct( p, s_cycleDispState, ArraySize(s_cycleDispState), 1 );
	WinOnActive(pWin);
}

void SetCycleDispState(HPARA hPara)
{
	CheckPass(_SetCycleDispState,0);
}
