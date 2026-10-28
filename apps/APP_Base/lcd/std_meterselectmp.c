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
#ifdef PV_CTRL
extern BOOL GfParamSelectMp(uint16 mpno);
#endif
extern void ViewPhaseInfo(void);
extern void ViewAssetResult(void);
extern void ViewMeterTime(void);
extern void ViewMPStatus(uint8 hUser);
static uint8 funcType=0;
static uint16 MPNo=0;
extern uint16 g_LCDMPNo;

typedef struct _TMPSelectCfg{
	char szMpNo[11];
	char szAddr[13];
}TLcdMPSelectCfg;

const WIN_STRUCT g_wsId[] =
{
	{CT_STATIC,			0|PS_ROW_CENT,	PS_WIN_CENT,	0,	"请选择测量点",	NULL,	NULL,	NULL, 0}, //0
	{CT_STATIC,			4|PS_ROW_CENT,	1,				0,	"测量点编号",	NULL,	NULL,	NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	4,	11,				18, NULL,			NULL,	NULL,	NULL, 4},

	{CT_BTN,			10,				PS_WIN_LEFT|6,	6, "确定",			NULL,	OnBtnOk,  NULL, 0},
	{CT_BTN_CANCEL,		10,				PS_WIN_RIGT|6,	6, "取消",			NULL,	NULL,  NULL, 0},
};

const WIN_STRUCT g_wsIdOraddr[] =
{
	{CT_STATIC,			0|PS_ROW_CENT,	PS_WIN_CENT,	0,	"请输入测量点编号或地址",NULL,	NULL,	NULL, 0}, //0
	{CT_STATIC,			3|PS_ROW_CENT,	1,				0,	"编号",	NULL,	NULL,	NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	3,	6,				20, NULL,			NULL,	NULL,	NULL, 4},
	{CT_STATIC,			5|PS_ROW_CENT,	1,				0,	"地址",	NULL,	NULL,	NULL, 0},
#ifdef FUNC_LVTS//显示16进制
	{(CTRL_TYPE)(CT_EDIT|CT_E_HEX),	5,	6,				20, NULL,			NULL,	NULL,	NULL, 12},
#else
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	5,	6,				20, NULL,			NULL,	NULL,	NULL, 12},
#endif
	{CT_STATIC,			7|PS_ROW_CENT,	PS_WIN_CENT,	0,	"!!地址全0时,地址无效!!",NULL,	NULL,	NULL, 0},
	{CT_BTN,			10,				PS_WIN_LEFT|6,	6, "确定",			NULL,	OnBtnOk,  NULL, 0},
	{CT_BTN_CANCEL,		10,				PS_WIN_RIGT|6,	6, "取消",			NULL,	NULL,  NULL, 0},
};

static BOOL _meter_checkSetFunc(void)
{
	if(funcType == MS_MP_MODIFY)
		return TRUE;
	return FALSE;
}

static BOOL _meter_getWinSize(void)
{
	if(funcType == MS_MP_MODIFY)
		return ArraySize(g_wsId);
	return ArraySize(g_wsIdOraddr);
}

static void MenuFunSelect(HPARA hPara)
{
TWin *pWin=GetActiveWin();
TLcdMPSelectCfg *pCfg=(TLcdMPSelectCfg *)(((size_t)pWin->hWinVar)+_meter_getWinSize()*sizeof(PARA_WIN_STRUCT));

	CHECKPTR0(pCfg);
	g_LCDMPNo = MPNo;
	if (funcType==MS_MP_MODIFY)
	{//维护电表信息
		ModifyMeterPara(hPara);
	}
	else
	{
		if((g_LCDMPNo && (!csg_mp_IsValid(g_LCDMPNo)))
#if(APP_SEL != APP_FK)
			&&((g_LCDMPNo != 2000)||(funcType!=MS_MP_REAL))
#endif
			)
			return;
		if ( funcType == MS_MP_REAL )
		{//实时数据
			MeterRealData();
		}
		else if (funcType == MS_MP_DAY)
		{//日数据
			//MeterDayData();
			MeterHisData();
		}
		else if (funcType == MS_MP_MONTH)
		{//月数据
			MeterMonData();
		}
		else if (funcType == MS_MP_HIS)
		{//历史数据
			//	MeterHisData();
		}
		else if (funcType == MS_MP_DIRECT)
		{//直抄表
			MeterDirectData();
		}
		else if(funcType == MS_MP_CURV)
		{//曲线
			ViewCurveData((HPARA)(size_t)MPNo);
		}
		else if(funcType == MS_MP_DAYDATA)
		{
			CallMeterData((HPARA)(size_t)g_LCDMPNo);
		}
		else if(funcType == MS_MP_DYDX)
		{//断相
			ViewMPStatus(0);
		}
		else if(funcType == MS_MP_DLJX)
		{//电流极性
			ViewMPStatus(1);
		}
		else if(funcType == MS_MP_DYXX)
		{//电压相序
			ViewMPStatus(2);
		}
		else if (funcType == MS_HPLC_ASSET)
		{
			ViewAssetResult();
		}
		else if (funcType == MS_HPLC_CURVE)
		{

		}
		else if (funcType == MS_HPLC_DYXX)
		{
			if (MPNo != 0)
				ViewPhaseInfo();
			else
				MsgBoxAutoClose("提示","测量点不应为0!",2);
		}
		else if (funcType == MS_HPLC_TIME)
		{
			if (MPNo != 0)
				ViewMeterTime();
			else
				MsgBoxAutoClose("提示","测量点不应为0!",2);
		}
#ifdef PV_CTRL
		else if (funcType == MS_MP_PVSET)
		{
			GfParamSelectMp(MPNo);
		}
#endif
	}
}

void OnBtnOk(HPARA hObj)
{
	TWin *pWin = GetActiveWin();
	TLcdMPSelectCfg *pCfg;
	uint16 mpNo;

	pCfg	= (TLcdMPSelectCfg *)(((size_t)pWin->hWinVar) + _meter_getWinSize()*sizeof(PARA_WIN_STRUCT));
	
	if((strlen(pCfg->szAddr) != 12)||(check_dataSame((uint8 *)pCfg->szAddr,12,'0'))||(_meter_checkSetFunc()))
	{
		mpNo = (uint16)ASCII2INT(pCfg->szMpNo, 4);
		if (mpNo > CSG_MAX_MP_NUM)
			MsgBox(NULL, "测量点号不超2048");
		else
		{
			if ((!csg_mp_IsValid(mpNo) && (funcType != MS_MP_MODIFY))
#if(APP_SEL != APP_FK)
				&&((mpNo != 2000)||(funcType != MS_MP_REAL))
#endif
				
				&&(!((mpNo == 0)&&(funcType == MS_MP_DIRECT))) //立即抄表:测量点0为交采
				)
			{
				MsgBox(NULL, "测量点无效");
			}
			else
			{
				MPNo = mpNo;
				MenuFunSelect(hObj);
			}
		}
	}
	else
	{
		uint8 addr[6];

		memset(addr,0,6);
		Str2Oct(pCfg->szAddr,addr,6);
		InvertBuf(6,addr);
		if(!csg_MPAddr2No(addr,&mpNo))
		{
			MsgBox(NULL, "测量点地址不存在");
		}
		else
		{
			MPNo = mpNo;
			MenuFunSelect(hObj);
		}
	}
}

static void OnCreate(HPARA hPara)
{
	TWin *pWin = GetActiveWin();
	TLcdMPSelectCfg *pCfg;

	pCfg	= (TLcdMPSelectCfg *)(((size_t)pWin->hWinVar) + _meter_getWinSize()*sizeof(PARA_WIN_STRUCT));

	DF_sprintf( pCfg->szMpNo, "%d", 0);
	DF_sprintf( pCfg->szAddr, "000000000000");
}

void MeterSelectMp(HPARA hPara)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;
TLcdMPSelectCfg *pCfg;
PARA_WIN_STRUCT *pWinPara;

	funcType = (uint8)(size_t)hPara;
	CHECKPTR0(pWin);
	pWin->hWinVar = MemAlloc(sizeof(TLcdMPSelectCfg)+_meter_getWinSize()*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pWin->hWinVar);
	pCfg	= (TLcdMPSelectCfg *)(((size_t)pWin->hWinVar) + _meter_getWinSize()*sizeof(PARA_WIN_STRUCT));
	pWinPara= (PARA_WIN_STRUCT *)pWin->hWinVar;

	if(_meter_checkSetFunc())
		pWinPara[2].adwPara[2] = (size_t)(&pCfg->szMpNo[0]);
	else
	{
		pWinPara[2].adwPara[2] = (size_t)(&pCfg->szMpNo[0]);
		pWinPara[4].adwPara[2] = (size_t)(&pCfg->szAddr[0]);
	}
	p=&pWin->iCfg;
	p->fOnCreate= OnCreate;
	g_LCDMPNo = 0;
	SetLineInfoEx(FONT16,4, p);
	if(_meter_checkSetFunc())
		SetWinStruct(p, g_wsId, ArraySize(g_wsId), 1);
	else
		SetWinStruct(p, g_wsIdOraddr, ArraySize(g_wsIdOraddr), 1);
	WinOnActive(pWin);
}
