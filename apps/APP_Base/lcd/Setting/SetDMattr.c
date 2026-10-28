///////////////////////////////////////////////////////////////
//	文 件 名 : SetDMattr.c
//	文件功能 : 设置冻结属性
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
static void OnDMAttrSet(HPARA hObj);
static void OnDayBcSet(HPARA hObj);

typedef struct _TLcdDMAttrBtn{
	TListCtrl DBcNum;
	TListCtrl DAttr;
	TListCtrl MAttr;
}TLcdDMAttrBtn;

static const WIN_STRUCT g_wsDMAttrFunc[] =
{
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "日补采:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,2,9,10, NULL,	NULL, OnDayBcSet, NULL, 0},

	{CT_STATIC, 6|PS_ROW_CENT,0,0, "日属性:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,9,10, NULL,	NULL, OnDMAttrSet, NULL, 0},

	{CT_STATIC, 10|PS_ROW_CENT,0,0, "月属性:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,10,9,10, NULL,	NULL, OnDMAttrSet, NULL, 0},
	
	{CT_BTN_OK,	13,PS_WIN_LEFT|6,6, "设置", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	13,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void OnDMAttrSet(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "  关 闭  ";	break;
	case 1: p->pszMsg = "  打 开  ";	break;
	}
}

static void OnDayBcSet(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "  3 天  ";	break;
	case 1: p->pszMsg = "  4 天  ";	break;
	case 2: p->pszMsg = "  5 天  ";	break;
	case 3: p->pszMsg = "  6 天  ";	break;
	case 4: p->pszMsg = "  7 天  ";	break;
	case 5: p->pszMsg = "  8 天  ";	break;
	case 6: p->pszMsg = "  9 天  ";	break;
	case 7: p->pszMsg = "  10 天  ";break;
	}
}

static void OnBtnOk(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TLcdDMAttrBtn *pLcdCfg=(TLcdDMAttrBtn *)(((size_t)pWin->hWinVar)+ArraySize(g_wsDMAttrFunc)*sizeof(PARA_WIN_STRUCT));
uint8 buf[2];
TCsgCfg *pSys = pGetCsgCfg();

    //冻结属性
	if(!sys_CSGxxParaRead(0,0xEFFFFFE8,buf,sizeof(buf)))
		memset(buf,0,2);
	if(pLcdCfg->DAttr.nSelectID)
		buf[0] = 1;
	else
		buf[0] = 0;
	if(pLcdCfg->MAttr.nSelectID)
		buf[1] = 1;
	else
		buf[1] = 0;
	//日补采天数
	switch(pLcdCfg->DBcNum.nSelectID)
	{
	default:
	case 0: pSys->bcDayNum = 3; break;
	case 1: pSys->bcDayNum = 4; break;
	case 2: pSys->bcDayNum = 5; break;
	case 3: pSys->bcDayNum = 6; break;
	case 4: pSys->bcDayNum = 7; break;	
	case 5: pSys->bcDayNum = 8; break;
	case 6: pSys->bcDayNum = 9; break;
	case 7: pSys->bcDayNum = 10; break;
	}
	pSys->bcDayNum |= BIT7;

	if(sys_CSGxxParaWrite(0,0xEFFFFFE8,buf,sizeof(buf)))
	{
		MsgBox( "提示","修改失败!" );	
		os_Sleep(2000);
		WinClose();
	}
}

void MenuDMAttrSet(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
TLcdDMAttrBtn *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;
uint8 buf[2];
TCsgCfg *pSys = pGetCsgCfg();
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdDMAttrBtn) + ArraySize(g_wsDMAttrFunc)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdDMAttrBtn *)(((size_t)pWin->hWinVar) + ArraySize(g_wsDMAttrFunc)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->DBcNum);
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->DAttr);
	pWinPara[5].adwPara[1] = (size_t)&(pLcdCfg->MAttr);

	if(sys_CSGxxParaRead(0,0xEFFFFFE8,buf,sizeof(buf)))
	{
		pLcdCfg->DAttr.nSelectID = buf[0]&BIT0;
		pLcdCfg->MAttr.nSelectID = buf[1]&BIT0;
	}
	else
	{
		pLcdCfg->DAttr.nSelectID = 0;
		pLcdCfg->MAttr.nSelectID = 0;
	}
	
	if(pSys->bcDayNum & BIT7)
	{
		uint8 num = pSys->bcDayNum & 0x0F;
		if((num >= 3) && (num <= 10))
			pLcdCfg->DBcNum.nSelectID = (uint8)(num - 3);
		else
			pLcdCfg->DBcNum.nSelectID = 0;
	}
	else
		pLcdCfg->DBcNum.nSelectID = 0;

	pLcdCfg->DAttr.nMaxNum = 2;
	pLcdCfg->MAttr.nMaxNum = 2;
	pLcdCfg->DBcNum.nMaxNum = 8;

	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsDMAttrFunc, ArraySize(g_wsDMAttrFunc), 1 );
	WinOnActive(pWin);
}
