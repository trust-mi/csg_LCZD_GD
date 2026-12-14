///////////////////////////////////////////////////////////////
//	文 件 名 : SetAlarmNo.c
//	文件功能 : 选择事件信息
//	作    者 : 终端软件
//	创建时间 : 2025年10月22日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static void OnBtnOk(HPARA hObj);
extern void ViewEventRecord(uint16 mpno,uint32 di,TTime ftime,TTime ttime);
static void OnCreate(HPARA hObj);

typedef struct TSelecErc
{
	char ErcNo[11];
	char szFDate[20];
	char szTDate[20];
	char mpNo[11];
}TSelecErc;

static const WIN_STRUCT g_wsAN[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "事件类型:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 3|PS_ROW_CENT,0,0, "时间(起):",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "时间(止):",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 9|PS_ROW_CENT,0,0, "测量点:",  NULL,  NULL,  NULL, 0},

	{(CTRL_TYPE)(CT_EDIT|CT_E_HEX),	0,10,9,NULL,	 NULL,	NULL,	NULL, 8},
	{(CTRL_TYPE)(CT_EDIT|CT_E_TIME),	3,10,17,  NULL,	 NULL,  NULL, NULL, 16},
	{(CTRL_TYPE)(CT_EDIT|CT_E_TIME),	6,10,17,  NULL,	 NULL,  NULL, NULL, 16},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	9,10,5,NULL,	 NULL,	NULL,	NULL, 4},
	{CT_BTN,	13,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	13,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void SetErcInfo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TSelecErc* pAlarm = NULL;
PARA_WIN_STRUCT *pWinPara;
	
	CHECKPTR0(pWin);

	pWin->hWinVar = MemAlloc(sizeof(TSelecErc) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	pAlarm	= (TSelecErc *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	
	p=&pWin->iCfg;
	pWinPara[4].adwPara[2] = (size_t)(pAlarm->ErcNo);
	pWinPara[5].adwPara[2] = (size_t)(pAlarm->szFDate);
	pWinPara[6].adwPara[2] = (size_t)(pAlarm->szTDate);
	pWinPara[7].adwPara[2] = (size_t)(pAlarm->mpNo);
	p->fOnCreate = OnCreate;
	
	SetWinStruct(p, g_wsAN, ArraySize(g_wsAN),1);
	WinOnActive(pWin);
}

void OnCreate(HPARA hObj)
{
	TTime time;
	TWin *pWin = GetActiveWin();
	TSelecErc *pSelectAlarm;
	
	pSelectAlarm = (TSelecErc *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	GetTime(&time);
	DF_sprintf( pSelectAlarm->ErcNo, "%08X", 0XE2010001);
	DF_sprintf( pSelectAlarm->szFDate, "%04d-%02d-%02d %02d:%02d", time.wYear, time.Mon, time.Day, time.Hour, time.Min );
	DF_sprintf( pSelectAlarm->szTDate, "%04d-%02d-%02d %02d:%02d", time.wYear, time.Mon, time.Day, time.Hour, time.Min );
	DF_sprintf( pSelectAlarm->mpNo, "%04d", 0);
}

void OnBtnOk(HPARA hObj)
{
TTime tFTime = {0}; TTime tTTime = {0};
uint32 dwErcNo = 0, dwMpNo = 0;
TWin *pWin=GetActiveWin();
TSelecErc *pErc = (TSelecErc *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	
	dwErcNo = a2Hex(pErc->ErcNo, 8);
	dwMpNo = (uint32)ASCII2INT(pErc->mpNo, 4);

	tFTime.wYear	= (uint16)ASCII2INT(pErc->szFDate, 4);
	tFTime.Mon	= (uint8)ASCII2INT(&pErc->szFDate[5], 2);
	tFTime.Day	= (uint8)ASCII2INT(&pErc->szFDate[8], 2);
	tFTime.Hour	= (uint8)ASCII2INT(&pErc->szFDate[11], 2);
	tFTime.Min	= (uint8)ASCII2INT(&pErc->szFDate[14], 2);
	
	tTTime.wYear	= (uint16)ASCII2INT(pErc->szTDate, 4);
	tTTime.Mon	= (uint8)ASCII2INT(&pErc->szTDate[5], 2);
	tTTime.Day	= (uint8)ASCII2INT(&pErc->szTDate[8], 2);
	tTTime.Hour	= (uint8)ASCII2INT(&pErc->szTDate[11], 2);
	tTTime.Min	= (uint8)ASCII2INT(&pErc->szTDate[14], 2);

	if( (dwErcNo<0xE2010001)||(dwErcNo>0xE2010027))
	{
		MsgBoxAutoClose("提示","无效事件标识!",2);
		return;
	}
	if(dwMpNo>=2048)
	{
		MsgBoxAutoClose("提示","测量点号大于2048!",2);
		return;
	}
	ViewEventRecord((uint16)dwMpNo,dwErcNo,tFTime,tTTime);
}
