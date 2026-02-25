///////////////////////////////////////////////////////////////
//	文 件 名 : ViewCtrl.c
//	文件功能 : 控制信息显示
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "sysData.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void OnCtrlType(HPARA hObj);
static void OnCycleNum(HPARA hObj);
static void OnBtnOk(HPARA hObj);
static uint8 gctrlIndex = 0;
static uint8 gtype = 0;

extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint16 ykJumpStatus(uint8 type);
extern uint32 dualchan_yxStatus(void);
extern uint8 dualchan_lcdTest(uint8 index,uint8 type);
extern BOOL dualchan_getStep(uint8 index,uint8 type,char *info,uint8 len);

typedef struct _TCtrlInfo{
	char Buf[WS_TXT_SIZE][31];
}TCtrlInfo;

static void _viewCtrlInfo(void)
{
	TWin *pWin = GetActiveWin();
	TCtrlInfo *pCfg = (TCtrlInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint16 status = sysCSGCtrlStatus();
	uint8 nIndx = 0;

	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndx++], "保电  状态: %s", status&BIT0?"投入":"解除" );
	DF_sprintf(pCfg->Buf[nIndx++], "上电自保电: %s", status&BIT1?"投入":"解除" );
	DF_sprintf(pCfg->Buf[nIndx++], "掉线自保电: %s", status&BIT2?"投入":"解除" );
	DF_sprintf(pCfg->Buf[nIndx++], "月  电  控: %s", status&BIT3?"投入":"解除" );
	DF_sprintf(pCfg->Buf[nIndx++], "购  电  控: %s", status&BIT4?"投入":"解除" );
	DF_sprintf(pCfg->Buf[nIndx++], "功  率  控: %s", status&BIT5?"投入":"解除" );
	DF_sprintf(pCfg->Buf[nIndx++], "厂  休  控: %s", status&BIT6?"投入":"解除" );
	DF_sprintf(pCfg->Buf[nIndx++], "临时限电控: %s", status&BIT7?"投入":"解除" );
}

static void _viewSwitch(void)
{
	TWin *pWin = GetActiveWin();
	TCtrlInfo *pCfg = (TCtrlInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint16 status = ykJumpStatus(0);
	uint8 nIndx = 0,i,k;

	SetTxtStyle(0,PS_WIN_LEFT);
	nIndx = 1;
	for (i=0;i<MAX_YK_NUM/2;i++)
	{
		k = MAX_YK_NUM/2+i;
		DF_sprintf(pCfg->Buf[nIndx++], "遥控%02d: %s       遥控%02d: %s", i+1,status&(1<<i)?"分":"合", k+1,status&(1<<k)?"分":"合");
	}
}

static void _viewYxInfo(void)
{
	TWin *pWin = GetActiveWin();
	TCtrlInfo *pCfg = (TCtrlInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint16 status = (uint16)dualchan_yxStatus();
	uint8 nIndx = 0,i,k;

	SetTxtStyle(0,PS_WIN_LEFT);
	nIndx = 1;
	for (i=0;i<MAX_YK_NUM/2;i++)
	{
		k = MAX_YK_NUM/2+i;
		DF_sprintf(pCfg->Buf[nIndx++], "遥信%02d: %s       遥信%02d: %s", i+1,status&(1<<i)?"合":"分", k+1,status&(1<<k)?"合":"分");
	}
}

static void _Onpaint(HPARA hPara,int nPage)
{
	switch (nPage)
	{
	case 0: _viewCtrlInfo();
		break;
	case 1: _viewSwitch();
		break;
	case 2:_viewYxInfo();
		break;
	default:
		break;
	}
}

void ViewCtrlInfo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TCtrlInfo *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnPaint = _Onpaint;
	p->fOnTimeOut = StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TCtrlInfo) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TCtrlInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 3 );
	WinOnActive(pWin);
}


//双路控制测试

typedef struct _TLcdCtrlTest{
	TListCtrl	type;
	TListCtrl	cyclenum;
}TLcdCtrlTest;

static const WIN_STRUCT g_wsCtrlTest[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,PS_WIN_CENT,0, "控制验证", NULL, NULL, NULL, 0},

	{CT_STATIC, 4|PS_ROW_CENT,1,0, "控制类别:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,11,14, NULL,	NULL, OnCtrlType, NULL, 0},

	{CT_STATIC, 8|PS_ROW_CENT,1,0, "控制轮次:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,	8,11,14,NULL,	NULL ,	OnCycleNum,	NULL,0},

	{CT_BTN,	12,PS_WIN_LEFT|6,6, "开始", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void OnCtrlType(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "单次试跳";	break;
	case 1: p->pszMsg = "断线检测";	break;
	}
}

void OnCycleNum(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "第一轮";	break;
	case 1: p->pszMsg = "第二轮";	break;
	case 2: p->pszMsg = "第三轮";	break;
	case 3: p->pszMsg = "第四轮";	break;
	case 4: p->pszMsg = "第五轮";	break;
	case 5: p->pszMsg = "第六轮";	break;
	case 6: p->pszMsg = "第七轮";	break;
	case 7: p->pszMsg = "第八轮";	break;
	case 8: p->pszMsg = "第九轮";	break;
	case 9: p->pszMsg = "第十轮";	break;
	case 10: p->pszMsg = "第十一轮";	break;
	case 11: p->pszMsg = "第十二轮";	break;
	}
}

static void _OnCtrlPaint(HPARA hPara,int nPage)
{
	TWin *pWin = GetActiveWin();
	TCtrlInfo *pCfg = (TCtrlInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint8 nIndx = 0;

	SetTxtStyle(0,PS_WIN_CENT);
	DF_sprintf(pCfg->Buf[nIndx++], "当前调试状态");

	nIndx += 2;
	if(!dualchan_getStep(gctrlIndex,gtype,pCfg->Buf[nIndx++],31))
	{
		nIndx++;
		DF_sprintf(pCfg->Buf[nIndx++], "测试完成,请返回!!");
	}
}

void viewCtrlStep(void)
{
	TWin *pWin = WinOpenOnDesk();
	TCtrlInfo *pCfgPara;
	PARA_WIN_STRUCT *pWinPara;
	TDCCfg *p;
	uint8 byI;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnPaint = _OnCtrlPaint;
	p->fOnTimeOut = StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TCtrlInfo) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TCtrlInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];

	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

void OnBtnOk(HPARA hObj)
{
	TSysData *pSysData = pGetSysData();

	TWin *pWin=GetActiveWin();
	TLcdCtrlTest *pLcdCfg=(TLcdCtrlTest *)(((size_t)pWin->hWinVar)+ArraySize(g_wsCtrlTest)*sizeof(PARA_WIN_STRUCT));
	uint8 iRc = 0;

#if(MOS_LINUX)
	if (pSysData->Program.byStatus != 0x5A)
	{
		MsgBox(NULL,"未处于编程状态!");
	}
	else
#endif
	{
		//gctrlIndex = (uint8)ASCII2INT(pLcdCfg->index, 2);
		gctrlIndex = pLcdCfg->cyclenum.nSelectID;
		gtype = pLcdCfg->type.nSelectID;
		iRc = dualchan_lcdTest(gctrlIndex,gtype);
		if(iRc == 0)
		{
			viewCtrlStep();
		}
		else if(iRc == 1)
		{
			MsgBox(NULL,"脉冲类型为电平模式");
			os_Sleep(2000);
			WinClose();
		}
	}
}

//控制验证
void MenuCtrlTest(HPARA hUser)
{
	PARA_WIN_STRUCT *pWinPara;
	TLcdCtrlTest *pLcdCfg;
	TWin *pWin;
	TDCCfg *p;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdCtrlTest) + ArraySize(g_wsCtrlTest)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdCtrlTest *)(((size_t)pWin->hWinVar) + ArraySize(g_wsCtrlTest)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[2].adwPara[1] = (size_t)&(pLcdCfg->type);

	pWinPara[4].adwPara[1] = (size_t)&(pLcdCfg->cyclenum);

	pLcdCfg->type.nSelectID = 0;
	pLcdCfg->type.nMaxNum = 2;

	pLcdCfg->cyclenum.nSelectID = 0;
	pLcdCfg->cyclenum.nMaxNum = 12;

	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsCtrlTest, ArraySize(g_wsCtrlTest), 1 );
	WinOnActive(pWin);
}
