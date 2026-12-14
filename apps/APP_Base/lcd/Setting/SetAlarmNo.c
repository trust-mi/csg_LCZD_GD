///////////////////////////////////////////////////////////////
//	文 件 名 : SetAlarmNo.c
//	文件功能 : 选择告警信息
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
extern void ViewAlarmInfo(uint16 no,uint32 di,TTime ftime,TTime ttime);
static void OnCreate(HPARA hObj);

typedef struct TSelecAlarm
{
	char AlarmNo[11];
	char szFDate[20];
	char szTDate[20];
	char mpNo[11];
}TSelecAlarm;

static const WIN_STRUCT g_wsAN[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "告警类型:",  NULL,  NULL,  NULL, 0},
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

void SetAlarmNo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TSelecAlarm* pAlarm = NULL;
PARA_WIN_STRUCT *pWinPara;
	
	CHECKPTR0(pWin);

	pWin->hWinVar = MemAlloc(sizeof(TSelecAlarm) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	pAlarm	= (TSelecAlarm *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	
	p=&pWin->iCfg;
	pWinPara[4].adwPara[2] = (size_t)(pAlarm->AlarmNo);
	pWinPara[5].adwPara[2] = (size_t)(pAlarm->szFDate);
	pWinPara[6].adwPara[2] = (size_t)(pAlarm->szTDate);
	pWinPara[7].adwPara[2] = (size_t)(pAlarm->mpNo);
	p->fOnCreate = OnCreate;
	
	SetWinStruct(p, g_wsAN, ArraySize(g_wsAN),1);
	WinOnActive(pWin);
}

void OnCreate(HPARA hObj)
{
	TTime sTime,eTime;
	TWin *pWin = GetActiveWin();
	TSelecAlarm *pSelectAlarm;
	uint32 tmp;
	
	pSelectAlarm = (TSelecAlarm *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	GetTime(&eTime);
	tmp = Time2Min(&eTime);
	tmp -= 60;
	Min2Time(tmp,&sTime);
	DF_sprintf( pSelectAlarm->AlarmNo, "%08X", 0xE2000001);
	DF_sprintf( pSelectAlarm->szFDate, "%04d-%02d-%02d %02d:%02d", sTime.wYear, sTime.Mon, sTime.Day, sTime.Hour ,sTime.Min);
	DF_sprintf( pSelectAlarm->szTDate, "%04d-%02d-%02d %02d:%02d", eTime.wYear, eTime.Mon, eTime.Day, eTime.Hour ,eTime.Min);
	DF_sprintf( pSelectAlarm->mpNo, "%d", 0);
}

void OnBtnOk(HPARA hObj)
{
TTime tFTime = {0}; TTime tTTime = {0};
uint32 dwAlmNo = 0, dwMpNo = 0;
TWin *pWin=GetActiveWin();
TSelecAlarm *pAlarm = (TSelecAlarm *)(((size_t)pWin->hWinVar) + ArraySize(g_wsAN)*sizeof(PARA_WIN_STRUCT));
	
	dwAlmNo = a2Hex(pAlarm->AlarmNo, 8);
	dwMpNo  = (uint32)ASCII2INT(pAlarm->mpNo, 4);

	tFTime.wYear	= (uint16)ASCII2INT(pAlarm->szFDate, 4);
	tFTime.Mon	= (uint8)ASCII2INT(&pAlarm->szFDate[5], 2);
	tFTime.Day	= (uint8)ASCII2INT(&pAlarm->szFDate[8], 2);
	tFTime.Hour	= (uint8)ASCII2INT(&pAlarm->szFDate[11], 2);
	tFTime.Min	= (uint8)ASCII2INT(&pAlarm->szFDate[14], 2);
	
	tTTime.wYear	= (uint16)ASCII2INT(pAlarm->szTDate, 4);
	tTTime.Mon	= (uint8)ASCII2INT(&pAlarm->szTDate[5], 2);
	tTTime.Day	= (uint8)ASCII2INT(&pAlarm->szTDate[8], 2);
	tTTime.Hour	= (uint8)ASCII2INT(&pAlarm->szTDate[11], 2);
	tTTime.Min	= (uint8)ASCII2INT(&pAlarm->szTDate[14], 2);

	if( (dwAlmNo<0xE2000001)||(dwAlmNo>0xE20000FC))
	{
		MsgBoxAutoClose("提示","无效告警标识!",2);
		return;
	}
	if(dwMpNo>=2048)
	{
		MsgBoxAutoClose("提示","测量点号大于2048!",2);
		return;
	}
	ViewAlarmInfo((uint16)dwMpNo,dwAlmNo,tFTime,tTTime);
}
