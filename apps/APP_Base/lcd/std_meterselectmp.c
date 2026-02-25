///////////////////////////////////////////////////////////////
//	文 件 名 : Std_MeterSelectMp.c
//	文件功能 : 选择测量点
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern BOOL MP_IsValid(uint16 wMPNo);
static void OnBtnOk(HPARA);
extern void ViewCurveData(HPARA hPara);
static void MenuFunSelect(HPARA hPara);
//static void OnPaint(HPARA hPara,int nPage);
extern void MeterRealData(void);
extern void ModifyMeterPara(HPARA hPara);
extern void MeterDayData(void);
extern void MeterMonData(void);
extern void MeterHisData(void);
extern void MeterDirectData(void);
extern void CallMeterData(HPARA hPara);
extern void ViewPhaseInfo(void);
extern void ViewAssetResult(void);
extern void ViewMeterTime(void);
extern void ViewMPStatus(uint8 hUser);
static uint16 MPNo=0;
extern uint16 g_LCDMPNo;

typedef struct _TMPSelectCfg{
	char szStrBuf[30];
	char szMpNo[11];
	uint8 bySelType;
}TLcdMPSelectCfg;

const WIN_STRUCT g_wsSMMp[] =
{
	{CT_STATIC,			1|PS_ROW_CENT,PS_WIN_CENT,0,	NULL,NULL,	NULL,	NULL, 0},
	{CT_STATIC,			2|PS_ROW_CENT,1,0,	"请选择测量点",NULL,	NULL,	NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),4,PS_WIN_CENT,5,NULL,	 NULL,	NULL,	NULL, 4},
	{CT_BTN,			7,PS_WIN_LEFT|4,6, "确定",	NULL,	OnBtnOk,	NULL,	0},
	{CT_BTN_CANCEL,		7,PS_WIN_RIGT|4,6, "取消",	NULL,	NULL,		NULL,	0},
};

static void MenuFunSelect(HPARA hPara)
{
TWin *pWin=GetActiveWin();
TLcdMPSelectCfg *pCfg=(TLcdMPSelectCfg *)(((size_t)pWin->hWinVar)+ArraySize(g_wsSMMp)*sizeof(PARA_WIN_STRUCT));

	CHECKPTR0(pCfg);
	g_LCDMPNo = MPNo;
	if (pCfg->bySelType==MS_MP_MODIFY)
	{//维护电表信息
		ModifyMeterPara(hPara);
	}
	else
	{
		if((g_LCDMPNo && (!csg_mp_IsValid(g_LCDMPNo)))
#if(APP_SEL != APP_FK)
			&&((g_LCDMPNo != 2000)||(pCfg->bySelType!=MS_MP_REAL))
#endif
			)
			return;
		if ( pCfg->bySelType==MS_MP_REAL )
		{//实时数据
			MeterRealData();
		}
		else if (pCfg->bySelType==MS_MP_DAY)
		{//日数据
			//MeterDayData();
			MeterHisData();
		}
		else if (pCfg->bySelType==MS_MP_MONTH)
		{//月数据
			MeterMonData();
		}
		else if (pCfg->bySelType==MS_MP_HIS)
		{//历史数据
			//	MeterHisData();
		}
		else if (pCfg->bySelType==MS_MP_DIRECT)
		{//直抄表
			MeterDirectData();
		}
		else if(pCfg->bySelType == MS_MP_CURV)
		{//曲线
			ViewCurveData((HPARA)(size_t)MPNo);
		}
		else if(pCfg->bySelType == MS_MP_DAYDATA)
		{
			CallMeterData((HPARA)(size_t)g_LCDMPNo);
		}
		else if(pCfg->bySelType == MS_MP_DYDX)
		{//断相
			ViewMPStatus(0);
		}
		else if(pCfg->bySelType == MS_MP_DLJX)
		{//电流极性
			ViewMPStatus(1);
		}
		else if(pCfg->bySelType == MS_MP_DYXX)
		{//电压相序
			ViewMPStatus(2);
		}
		else if (pCfg->bySelType == MS_HPLC_ASSET)
		{
			ViewAssetResult();
		}
		else if (pCfg->bySelType == MS_HPLC_CURVE)
		{

		}
		else if (pCfg->bySelType == MS_HPLC_DYXX)
		{
			if (MPNo != 0)
				ViewPhaseInfo();
			else
				MsgBoxAutoClose("提示","测量点不应为0!",2);
		}
		else if (pCfg->bySelType == MS_HPLC_TIME)
		{
			if (MPNo != 0)
				ViewMeterTime();
			else
				MsgBoxAutoClose("提示","测量点不应为0!",2);
		}
	}
}

void OnBtnOk(HPARA hObj)
{
	TWin *pWin = GetActiveWin();
	TLcdMPSelectCfg *pCfg;

	pCfg	= (TLcdMPSelectCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSMMp)*sizeof(PARA_WIN_STRUCT));

	MPNo = (uint16)ASCII2INT(pCfg->szMpNo, 4);

	if (MPNo > CSG_MAX_MP_NUM)
	{
		MsgBox(NULL, "测量点号不超2048");
	}
	else
	{
		if ((!csg_mp_IsValid(MPNo) && (pCfg->bySelType != MS_MP_MODIFY))
#if(APP_SEL != APP_FK)
			&&((MPNo != 2000)||(pCfg->bySelType!=MS_MP_REAL))
#endif
			)
			MsgBox(NULL, "测量点无效");
		else
			MenuFunSelect(hObj);
	}
}

static void OnCreate(HPARA hPara)
{
	TWin *pWin = GetActiveWin();
	TLcdMPSelectCfg *pCfg;

	pCfg	= (TLcdMPSelectCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSMMp)*sizeof(PARA_WIN_STRUCT));

	DF_sprintf( pCfg->szMpNo, "%04d", 0);
}

void MeterSelectMp(HPARA hPara)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;
TLcdMPSelectCfg *pCfg;
PARA_WIN_STRUCT *pWinPara;
uint32 dwTmp=(uint32)(size_t)hPara;

	CHECKPTR0(pWin);
	pWin->hWinVar = MemAlloc(sizeof(TLcdMPSelectCfg)+ArraySize(g_wsSMMp)*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pWin->hWinVar);
	pCfg	= (TLcdMPSelectCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSMMp)*sizeof(PARA_WIN_STRUCT));
	pCfg->bySelType = (uint8)dwTmp;
	pWinPara= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[0].adwPara[2] = (size_t)(&pCfg->szStrBuf[0]);
	pWinPara[2].adwPara[2] = (size_t)(&pCfg->szMpNo[0]);

	p=&pWin->iCfg;
	p->fOnCreate= OnCreate;
	//p->fOnPaint	= OnPaint;
	g_LCDMPNo = 0;
	SetLineInfoEx(FONT16,4, p);
	SetWinStruct(p, g_wsSMMp, ArraySize(g_wsSMMp), 1);
	WinOnActive(pWin);
}
