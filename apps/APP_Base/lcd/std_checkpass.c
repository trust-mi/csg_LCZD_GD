///////////////////////////////////////////////////////////////
//	文 件 名 : Std_CheckPass.c
//	文件功能 : 密码验证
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
void getLcdPass(char *pass);
static FV_H s_fvh = NULL;
static uint8 PassErroNum = 0;
extern BOOL bOpenPass;
extern uint32 dwLastPassTime;

typedef struct _TLcdPassCfg{
	char BHostAddress[9];
	char szDesc[20];
	uint8 bySelType;
}TLcdPassCfg;

const WIN_STRUCT g_wsCP[] = {
	{CT_STATIC,				2,	PS_WIN_CENT,	0,	"请输入密码:",	NULL,	NULL,		NULL,	0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_PWDS),	5,	PS_WIN_CENT,	7,	NULL,			NULL,	NULL,		NULL,	6},
	{CT_STATIC,				7,	PS_WIN_CENT,	7,	NULL,			NULL,	NULL,		NULL,	6},
	{CT_BTN,				8,	PS_WIN_LEFT|6,	6,	"确定",			NULL,	OnBtnOk,	NULL,	0},
	{CT_BTN_CANCEL,			8,	PS_WIN_RIGT|6,	6,	"取消",			NULL,	NULL,		NULL,	0}
};

void CheckPass( FV_H fvh ,HPARA hPara)
{
TLcdPassCfg *pCfg;
PARA_WIN_STRUCT *pWinPara;
TWin *pWin;
TDCCfg *p;

	if (!bOpenPass)
	{
		if ( fvh != NULL )
			fvh(hPara);
		return;
	}
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	pWin->hWinVar = MemAlloc(sizeof(TLcdPassCfg)+ArraySize(g_wsCP)*sizeof(PARA_WIN_STRUCT));
 	pCfg		= (TLcdPassCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsCP)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	pCfg->bySelType = (uint8)(size_t)hPara;
 	//初始化参数
 	pWinPara[1].adwPara[2]	= (size_t)(pCfg->BHostAddress);
 	pWinPara[2].adwPara[0]	= (size_t)(pCfg->szDesc);
 	pWinPara[2].adwPara[2]	= (size_t)(pCfg->BHostAddress);
 	pCfg->szDesc[0] = '\0';
 	memset( pCfg->BHostAddress,'\0', sizeof(pCfg->BHostAddress) );
	if (MUSER != MAR_SHEN_ZHEN)
	{
		DF_sprintf(pCfg->BHostAddress, "000000");
	}
	p=&pWin->iCfg;
	s_fvh =	fvh;
	SetWinStruct( p, g_wsCP, ArraySize(g_wsCP), 1 );
	WinOnActive(pWin);
}

void OnBtnOk(HPARA hPara)
{
char pass[6]={0};
uint8 byLen;
TWin *pWin=GetActiveWin();
TLcdPassCfg *pCfg=(TLcdPassCfg *)(((size_t)pWin->hWinVar)+ArraySize(g_wsCP)*sizeof(PARA_WIN_STRUCT));

	getLcdPass(pass);
	byLen = (uint8)strlen(pCfg->BHostAddress);
	if((byLen==sizeof(pass)) && (strncmp(pCfg->BHostAddress,pass,sizeof(pass))==0))
 	{
		if (bOpenPass)
		{
			bOpenPass = FALSE;
			dwLastPassTime = GetSec();
		}
		PassErroNum = 0;
		pCfg->szDesc[0] = '\0';
		WinClose();
		if ( s_fvh != NULL )
		{
			s_fvh((HPARA)(size_t)pCfg->bySelType);
		}
		return;
	}
	else if ((byLen==sizeof(pass)) && (strncmp(pCfg->BHostAddress,"620326",6)==0)) //超级用户
	{
		pCfg->bySelType = 1;
		PassErroNum = 0;
		pCfg->szDesc[0] = '\0';
		WinClose();
		if ( s_fvh != NULL )
		{
			s_fvh((HPARA)(size_t)pCfg->bySelType);
		}
		return;
	}
#if(MOS_MSVC)
	else
	{
		PassErroNum = 0;
		pCfg->bySelType = 1;
		pCfg->szDesc[0] = '\0';
		WinClose();
		if ( s_fvh != NULL )
		{
			s_fvh((HPARA)(uint32)pCfg->bySelType);
		}
		return;
	}
#endif
	PassErroNum++;
	if (PassErroNum >= 5)
	{
		TSysData *pSysData = pGetSysData();

		if (pSysData)
		{
			PassErroNum=0;
			pSysData->lock_screen_stime = GetSec();
			MsgBoxAutoClose("提示","屏幕已锁24h!", 2);
			return;
		}
	}
	MsgBoxAutoClose("提示","密码错误!", 2);
}
