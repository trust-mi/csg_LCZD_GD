///////////////////////////////////////////////////////////////
//	文 件 名 : SetESAMFunc.c
//	文件功能 : 设置esam开关
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"

static void OnBtnOk(HPARA hObj);
static void OnESAMSet(HPARA hObj);
extern void CheckPass( FV_H fvh ,HPARA hPara);

typedef struct _TLcdEsamBtn{
	TListCtrl netEsam;
	TListCtrl uartEsam;
}TLcdEsamBtn;

static const WIN_STRUCT g_wsESAMFunc[] =
{
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "远程开关:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,9,10, NULL,	NULL, OnESAMSet, NULL, 0},

	{CT_STATIC, 8|PS_ROW_CENT,0,0, "本地开关:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,9,10, NULL,	NULL, OnESAMSet, NULL, 0},
	
	{CT_BTN_OK,	12,PS_WIN_LEFT|6,6, "设置", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void OnESAMSet(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "  关 闭  ";	break;
	case 1: p->pszMsg = "  打 开  ";	break;
	}
}

static void OnBtnOk(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TLcdEsamBtn *pLcdCfg=(TLcdEsamBtn *)(((size_t)pWin->hWinVar)+ArraySize(g_wsESAMFunc)*sizeof(PARA_WIN_STRUCT));
uint8 buf[4];

	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE000011E,buf,sizeof(buf)))
		memset(buf,0,4);
	if(pLcdCfg->netEsam.nSelectID)
		buf[0] = 1;
	else
		buf[0] = 0;
	if(pLcdCfg->uartEsam.nSelectID)
		buf[1] = 1;
	else
		buf[1] = 0;
	if(sys_CSGxxParaWrite(0,0xE000011E,buf,sizeof(buf)))
	{
		MsgBox( "提示","修改失败!" );	
		os_Sleep(2000);
		WinClose();
	}
}

void _MenuESAMSet(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
TLcdEsamBtn *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;
uint8 buf[4];
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdEsamBtn) + ArraySize(g_wsESAMFunc)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdEsamBtn *)(((size_t)pWin->hWinVar) + ArraySize(g_wsESAMFunc)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->netEsam);
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->uartEsam);

	if(sys_CSGxxParaRead(0,0xE000011E,buf,sizeof(buf))==CSG_PARAM_SUCCESS)
	{
		pLcdCfg->netEsam.nSelectID = buf[0]&BIT0;
		pLcdCfg->uartEsam.nSelectID = buf[1]&BIT0;
	}
	else
	{
		pLcdCfg->netEsam.nSelectID = 0;
		pLcdCfg->uartEsam.nSelectID = 0;
	}
	pLcdCfg->netEsam.nMaxNum = 2;
	pLcdCfg->uartEsam.nMaxNum = 2;

	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsESAMFunc, ArraySize(g_wsESAMFunc), 1 );
	WinOnActive(pWin);
}

void MenuESAMSet(HPARA hUser)
{
	CheckPass(_MenuESAMSet,0);
}