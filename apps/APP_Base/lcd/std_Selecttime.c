///////////////////////////////////////////////////////////////
//	文 件 名 : Std_SelectTime.c
//	文件功能 : 选择时间
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static void OnCreate(HPARA);
static void OnBtnOk(HPARA);
//extern void FailListView(void);
extern void MeterSelectMp(HPARA hPara);
extern void ViewPowerCut(HPARA hUser);

uint32 g_dwLcdMins=0; //液晶选择的当前时间,分钟

typedef struct TSelectTime
{
	char szStrBuf[30];
	char szDate[11];
	uint8 datatype;
}TSelectTime;

const WIN_STRUCT g_wsST[] =
{
	{CT_STATIC,			1|PS_ROW_CENT,PS_WIN_CENT,0,	NULL,NULL,	NULL,	NULL, 0},
	{CT_STATIC,			2|PS_ROW_CENT,1,0,	"请选择查询日期",NULL,	NULL,	NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DATE),4,PS_WIN_CENT,11,NULL,	 NULL,	NULL,	NULL, 10},
	{CT_BTN,			7,PS_WIN_LEFT|6,6, "确定",	NULL,	OnBtnOk,	NULL,	0},
	{CT_BTN_CANCEL,		7,PS_WIN_RIGT|6,6, "取消",	NULL,	NULL,		NULL,	0},
};

void SelectTime(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
PARA_WIN_STRUCT *pWinPara;
TSelectTime *pSelectTime;
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TSelectTime) + ArraySize(g_wsST)*sizeof(PARA_WIN_STRUCT));
	pSelectTime  = (TSelectTime *)(((size_t)pWin->hWinVar) + ArraySize(g_wsST)*sizeof(PARA_WIN_STRUCT));
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;

	pSelectTime->datatype = (uint8)(size_t)hPara;
	CHECKPTR0(pWin);
	p	= &pWin->iCfg;
	pWinPara[0].adwPara[2] = (size_t)(&pSelectTime->szStrBuf[0]);
	pWinPara[2].adwPara[2] = (size_t)(&pSelectTime->szDate[0]);
	p->fOnCreate = OnCreate;
	if (pSelectTime->datatype==TIMETYPE_DAY || pSelectTime->datatype==POWER_CUT_DAY)
	{
		DF_sprintf(pSelectTime->szStrBuf ,"%s","日数据查询");
	}
	else if (pSelectTime->datatype==TIMETYPE_MON || pSelectTime->datatype==POWER_CUT_MON )
	{
		DF_sprintf(pSelectTime->szStrBuf ,"%s","月数据查询");
	}
	else if (pSelectTime->datatype==TIMETYPE_HIS)
	{
		DF_sprintf(pSelectTime->szStrBuf ,"%s","历史数据查询");
	}
	else if (pSelectTime->datatype==TIMETYPE_FAIL)
	{
		DF_sprintf(pSelectTime->szStrBuf ,"%s","失败列表查询");
	}

	SetLineInfoEx(FONT16,4, p);
	SetWinStruct( p, g_wsST, ArraySize(g_wsST), 1 );
	WinOnActive(pWin);
}

void OnCreate(HPARA hObj)
{
TTime time;
TWin *pWin = GetActiveWin();
TSelectTime *pSelectTime;

	pSelectTime = (TSelectTime *)(((size_t)pWin->hWinVar) + ArraySize(g_wsST)*sizeof(PARA_WIN_STRUCT));
	GetTime(&time);
	if((pSelectTime->datatype == TIMETYPE_DAY)
		|| (pSelectTime->datatype == TIMETYPE_HIS)
		|| (pSelectTime->datatype == TIMETYPE_FAIL)
		|| (pSelectTime->datatype == POWER_CUT_DAY)
		)
	    DF_sprintf( pSelectTime->szDate, "%04d-%02d-%02d", time.wYear, time.Mon, time.Day );
	else
	    DF_sprintf( pSelectTime->szDate, "%04d-%02d   ", time.wYear, time.Mon );
}

void OnBtnOk(HPARA hObj)
{
TTime time1,time = {0};
TSelectTime *pSelectTime;
TWin *pWin = GetActiveWin();

	pSelectTime = (TSelectTime *)(((size_t)pWin->hWinVar) + ArraySize(g_wsST)*sizeof(PARA_WIN_STRUCT));
	time.wYear	= (uint16)ASCII2INT(pSelectTime->szDate, 4);
	time.Mon	= (uint8)ASCII2INT(&pSelectTime->szDate[5], 2);
	if (pSelectTime->datatype==0)
	{
		time.Day = (uint8)ASCII2INT(&pSelectTime->szDate[8], 2);
		if(!TimeIsValid(&time))
		{
			MsgBoxAutoClose("提示","输入日期无效!",2);
			return;
		}
	}

	GetTime(&time1);
	if (pSelectTime->datatype==TIMETYPE_MON|| pSelectTime->datatype==POWER_CUT_MON)
	{//月数据
		time.Day = 1;
		if(!TimeIsValid(&time))
		{
			MsgBoxAutoClose("提示","输入日期无效!",2);
			return;
		}
		else if(((time1.wYear==time.wYear)&&(time1.Mon < time.Mon))
			||(time1.wYear < time.wYear))
		{
			MsgBoxAutoClose("提示","输入日期冻结未到!",2);
			return;
		}
		g_dwLcdMins = Time2Min(&time);
		if (pSelectTime->datatype == POWER_CUT_MON)
		{
			ViewPowerCut((HPARA)POWER_CUT_MON);
		}
		else
		{
			MeterSelectMp((HPARA)MS_MP_MONTH);
		}
	}
	else
	{
		time.Day = a2i(&pSelectTime->szDate[8], 2);
		if(!TimeIsValid(&time))
		{
			MsgBoxAutoClose("提示","输入日期无效!",2);
			return;
		}
		else if(((time1.wYear==time.wYear)&&(time1.Mon == time.Mon)&&(time1.Day < time.Day))
			||((time1.wYear==time.wYear)&&(time1.Mon < time.Mon))||(time1.wYear < time.wYear))
		{
			MsgBoxAutoClose("提示","输入日期冻结未到!",2);
			return;
		}
		g_dwLcdMins = Time2Min(&time);

		if (pSelectTime->datatype==TIMETYPE_DAY)
		{//日数据
			MeterSelectMp((HPARA)MS_MP_DAY);
		}
		else if(pSelectTime->datatype == POWER_CUT_DAY)
		{//停电日数据
			ViewPowerCut((HPARA)POWER_CUT_DAY);
		}
		else if(pSelectTime->datatype == TIMETYPE_HIS)
		{//历史数据
			MeterSelectMp((HPARA)MS_MP_HIS);
		}
		else if(pSelectTime->datatype == TIMETYPE_FAIL)
		{//失败列表
			//FailListView();
		}
	}
}

