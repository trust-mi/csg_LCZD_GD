///////////////////////////////////////////////////////////////
//	文 件 名 : SetPassword.c
//	文件功能 : 密码设置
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
extern void SetLcdPass(char *Pass);
static void OnBtnPass(HPARA hPara);
static void OnBtnAsk(HPARA hPara);

static const WIN_STRUCT g_wsPWD[] = 
{
	{CT_STATIC,				2,	PS_WIN_CENT,	0,		"请输入新密码:",NULL,		NULL,		NULL,	0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_PWDS),	5,	PS_WIN_CENT,	7,		NULL,			NULL,		NULL,		NULL,   6},
	{CT_STATIC,				7,	PS_WIN_CENT,	7,		NULL,			NULL,		NULL,		NULL,	6},
	{CT_BTN,				8,	PS_WIN_LEFT|6,	6,		"确定",			NULL,		OnBtnAsk,	NULL,	0},
	{CT_BTN_CANCEL,			8,	PS_WIN_RIGT|6,	6,		"取消",			NULL,		NULL,		NULL,	0},
};

static void SetPass(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
PARA_WIN_STRUCT *pWinPara;
uint8 *pPassBuf;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(7 + ArraySize(g_wsPWD)*sizeof(PARA_WIN_STRUCT));
	pPassBuf  = (uint8 *)( ((size_t)pWin->hWinVar) + ArraySize(g_wsPWD)*sizeof(PARA_WIN_STRUCT) );
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	p=&pWin->iCfg;
	memset(pPassBuf,0,7);
//	DF_sprintf((char*)pPassBuf,"%06d", 0 );
	pWinPara[1].adwPara[2] = (size_t)(&pPassBuf[0]);
	pWin->ibKeepBackGround = TRUE;
	SetWinStruct( p, g_wsPWD, ArraySize(g_wsPWD), 1 );
	WinOnActive(pWin);
}

static void OnBtnAsk(HPARA hPara)
{
	AckMsgBox("确认修改密码?",OnBtnPass,  NULL, NULL, NULL);
}

static void OnBtnPass(HPARA hPara)
{
char *pPassBuf;
TWin *pWin = GetActiveWin();
	
	pPassBuf = (char *)(((size_t)pWin->hWinVar) + ArraySize(g_wsPWD)*sizeof(PARA_WIN_STRUCT));
	if(strlen(pPassBuf)==6)
	{//密码长度不等于6
		SetLcdPass(pPassBuf);
		MsgBoxAutoClose("提示", "成功", 2);
		//WinClose();
	}
	else
		MsgBoxAutoClose("提示","密码格式错误!", 2);
}

void SetPWD(HPARA hUser)
{
	CheckPass( SetPass ,0);
}

