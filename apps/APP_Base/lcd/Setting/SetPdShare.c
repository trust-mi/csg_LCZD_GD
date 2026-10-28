///////////////////////////////////////////////////////////////
//	文 件 名 : SetPdShare.c
//	文件功能 : 设置开启数据共享
//	作    者 : 终端软件
//	创建时间 : 2025年11月27日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#if 1
static void OnShareSelect(HPARA hObj);
static void OnBtnOk(HPARA hObj);

typedef struct _TLcdDataShareSet{
	TListCtrl DataShare;
}TLcdDataShareSet;

static const WIN_STRUCT g_wsHplcFunc[] =
{
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "数据共享:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,9,5, NULL,	NULL, OnShareSelect, NULL, 0},

	{CT_BTN,	12,PS_WIN_LEFT|6,6, "设置", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void OnShareSelect(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "打开";	break;
	case 1: p->pszMsg = "关闭";	break;
	}
}

static void OnBtnOk(HPARA hObj)
{
	TWin *pWin=GetActiveWin();
	TLcdDataShareSet *pLcdCfg=(TLcdDataShareSet *)(((size_t)pWin->hWinVar)+ArraySize(g_wsHplcFunc)*sizeof(PARA_WIN_STRUCT));
	uint8 dataShare;

	dataShare = pLcdCfg->DataShare.nSelectID;

	if(sys_CSGxxParaWrite(0,0xEFFFFFF6,&dataShare,sizeof(dataShare)))
	{
		MsgBox( "提示","修改失败!" );	
		os_Sleep(2000);
		WinClose();
	}
	MsgBoxAutoClose( "提示","设置成功!",2);
}

void MenuDataShareSet(HPARA hUser)
{
	TWin *pWin;
	TDCCfg *p;
	TLcdDataShareSet *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	uint8 dataShare=0;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdDataShareSet) + ArraySize(g_wsHplcFunc)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdDataShareSet *)(((size_t)pWin->hWinVar) + ArraySize(g_wsHplcFunc)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->DataShare);

	if(!sys_CSGxxParaRead(0,0xEFFFFFF6,&dataShare,sizeof(dataShare)))
		dataShare = 0;
	if(dataShare > 1)
		dataShare = 0;
	pLcdCfg->DataShare.nSelectID = dataShare;
	pLcdCfg->DataShare.nMaxNum = 2;

	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsHplcFunc, ArraySize(g_wsHplcFunc), 1 );
	WinOnActive(pWin);
}
#endif
