///////////////////////////////////////////////////////////////
//	文 件 名 : SetHplcCurv.c
//	文件功能 : 选择曲线信息
//	作    者 : 终端软件
//	创建时间 : 2025年10月26日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include <stdlib.h>

static void OnBtnOk(HPARA hObj);
extern void ViewHAPPCurve(uint16 mpno,uint32 di,TTime tTime,uint8 num);
static void OnCreate(HPARA hObj);
static void OnDISel(HPARA hObj);

typedef struct TSelecCurv
{
	TListCtrl di;
	char szFDate[20];
	char no[3];
	char mpNo[11];
}TSelecCurv;

static const WIN_STRUCT g_wsAN[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "数据项:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   2|PS_ROW_CENT,0,0, "开始时间:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   4|PS_ROW_CENT,0,0, "点数:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   6|PS_ROW_CENT,0,0, "测量点:",  NULL,  NULL,  NULL, 0},

	{(CTRL_TYPE)(CT_LISTCTRL),	0,10,17,NULL,	 NULL,	OnDISel,	NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_TIME),	2,10,17,  NULL,	 NULL,  NULL, NULL, 16},
	{(CTRL_TYPE)(CT_EDIT|CT_E_TIME),	4,10,3,  NULL,	 NULL,  NULL, NULL, 2},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	6,10,5,NULL,	 NULL,	NULL,	NULL, 4},
	{CT_BTN,	10,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	10,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void SetCurvInfo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TSelecCurv* pCurv = NULL;
PARA_WIN_STRUCT *pWinPara;
	
	CHECKPTR0(pWin);
	pWin->hWinVar = MemAlloc(sizeof(TSelecCurv) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	pCurv	= (TSelecCurv *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 4, p );
	pWinPara[4].adwPara[1] = (size_t)&(pCurv->di);
	pWinPara[5].adwPara[2] = (size_t)(pCurv->szFDate);
	pWinPara[6].adwPara[2] = (size_t)(pCurv->no);
	pWinPara[7].adwPara[2] = (size_t)(pCurv->mpNo);
	p->fOnCreate = OnCreate;
	
	pCurv->di.nSelectID = 0;
	pCurv->di.nMaxNum = 8;
	SetWinStruct(p, g_wsAN, ArraySize(g_wsAN),1);
	WinOnActive(pWin);
}

void OnCreate(HPARA hObj)
{
	TTime time;
	TWin *pWin = GetActiveWin();
	TSelecCurv *pSelecCurv;
	
	pSelecCurv = (TSelecCurv *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	GetTime(&time);
	DF_sprintf( pSelecCurv->szFDate, "%04d-%02d-%02d %02d:%02d", time.wYear, time.Mon, time.Day, time.Hour ,time.Min);
	DF_sprintf( pSelecCurv->no, "%d", 1 );
	DF_sprintf( pSelecCurv->mpNo, "%d", 0);
}

void OnBtnOk(HPARA hObj)
{
	TWin *pWin=GetActiveWin();
	TSelecCurv *pCurv = (TSelecCurv *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	TTime tTime = {0};
	uint32 dataDi,curMins;
	uint16 mpno;
	uint8 curvNum;
	
	dataDi = 0x061200FF + (0x0100 * (pCurv->di.nSelectID+1));
	mpno = (uint16)atoi(pCurv->mpNo);//a2Hex(pCurv->mpNo, 4);
	curvNum = (uint8)atoi(pCurv->no);//a2Hex(pCurv->no, 2);
	tTime.wYear	= (uint16)ASCII2INT(pCurv->szFDate, 4);
	tTime.Mon	= (uint8)ASCII2INT(&pCurv->szFDate[5], 2);
	tTime.Day	= (uint8)ASCII2INT(&pCurv->szFDate[8], 2);
	tTime.Hour	= (uint8)ASCII2INT(&pCurv->szFDate[11], 2);
	tTime.Min	= (uint8)ASCII2INT(&pCurv->szFDate[14], 2);

	curMins = Time2Min(&tTime);
	curMins = (curMins+14)/15*15;
	Min2Time(curMins,&tTime);

	if( (dataDi < 0x061201FF)||(dataDi > 0x061208FF))
	{
		MsgBoxAutoClose("提示","无效告警标识!",2);
		return;
	}
	if(!csg_mp_IsValid(mpno))
	{
		MsgBoxAutoClose("提示","测量点号无效!",2);
		return;
	}
	if(curvNum > 96)
	{
		MsgBoxAutoClose("提示","最多读取96点!",2);
		return;
	}
	ViewHAPPCurve(mpno,dataDi,tTime,curvNum);
}

void OnDISel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "电压";				break;
	case 1: p->pszMsg = "电流";				break;
	case 2: p->pszMsg = "有功功率";			break;
	case 3: p->pszMsg = "无功功率";			break;
	case 4: p->pszMsg = "功率因数";			break;
	case 5: p->pszMsg = "有功无功电量";		break;
	case 6: p->pszMsg = "四象限无功电量";	break;
	case 7: p->pszMsg = "有无功需量";		break;
	}
}