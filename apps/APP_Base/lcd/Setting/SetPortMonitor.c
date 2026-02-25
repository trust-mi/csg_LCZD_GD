///////////////////////////////////////////////////////////////
//	文 件 名 : setsystem.c
//	文件功能 : 端口授权
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "csgFunc.h"
#include "lcd.h"
extern void CheckPass( FV_H fvh ,HPARA hPara);
static void OnBtnOk(HPARA hObj);
static void OnPortType(HPARA hObj);
static void OnPortValue(HPARA hObj);

typedef struct _TLcdPortMon{
	TListCtrl type;
	TListCtrl value;
}TLcdPortMon;

static const WIN_STRUCT g_wsPortMonitor[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,PS_WIN_CENT,0, "终端维护授权设置", NULL, NULL, NULL, 0},

	{CT_STATIC, 4|PS_ROW_CENT,1,0, "端口类别:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,11,14, NULL,	NULL, OnPortType, NULL, 0},

	{CT_STATIC, 8|PS_ROW_CENT,1,0, "端口状态:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,11,14, NULL,	NULL, OnPortValue, NULL, 0},
	
	{CT_BTN_OK,	12,PS_WIN_LEFT|6,6, "设置", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void OnPortType(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "SSH端口";	break;
	case 1: p->pszMsg = "维护485";	break;
	case 2: p->pszMsg = "蓝牙端口";	break;
	case 3: p->pszMsg = "MQTT";		break;
	case 4: p->pszMsg = "telnet";	break;
	}
}

void OnPortValue(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "开启";	break;
	case 1: p->pszMsg = "关闭";	break;
	}
}

static void OnBtnOk(HPARA hObj)
{
	TWin *pWin=GetActiveWin();
	TLcdPortMon *pLcdCfg=(TLcdPortMon *)(((size_t)pWin->hWinVar)+ArraySize(g_wsPortMonitor)*sizeof(PARA_WIN_STRUCT));
	BOOL bRes=TRUE;
	uint8 type=SER_MONITOR_MAX;
	uint8 value = 255;
	uint16 port=0;

	if(pLcdCfg->type.nSelectID == 0)
		type = SER_MONITOR_SSH;
	else if(pLcdCfg->type.nSelectID == 1)
		type = SER_MONITOR_RS485;
	else if(pLcdCfg->type.nSelectID == 2)
		type = SER_MONITOR_BT;
	else if(pLcdCfg->type.nSelectID == 3)
		type = SER_MONITOR_MQTT;
	else if(pLcdCfg->type.nSelectID == 4)
	{
		type = SER_MONITOR_MAX;
		port = 23;
	}
	if(pLcdCfg->value.nSelectID == 1)
		value = 0;
	bRes = add_safeMonitor(type,port,value,GetSec(),FALSE);
	if(!bRes)
	{
		MsgBox( "提示","修改失败!" );	
		os_Sleep(2000);
		WinClose();
	}
}

void _MenuPortMonitor(HPARA hUser)
{
	PARA_WIN_STRUCT *pWinPara;
	TLcdPortMon *pLcdCfg;
	TWin *pWin;
	TDCCfg *p;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdPortMon) + ArraySize(g_wsPortMonitor)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdPortMon *)(((size_t)pWin->hWinVar) + ArraySize(g_wsPortMonitor)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	
	pWinPara[2].adwPara[1] = (size_t)&(pLcdCfg->type);

	pWinPara[4].adwPara[1] = (size_t)&(pLcdCfg->value);
	
	pLcdCfg->type.nSelectID = 0;
	pLcdCfg->type.nMaxNum = 5;

	pLcdCfg->value.nSelectID = 0;
	pLcdCfg->value.nMaxNum = 2;
	
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsPortMonitor, ArraySize(g_wsPortMonitor), 1 );
	WinOnActive(pWin);
}

void MenuPortMonitor(HPARA hUser)
{
	CheckPass(_MenuPortMonitor,0);
}