///////////////////////////////////////////////////////////////
//	文 件 名 : HPLCSetTime.c
//	文件功能 : 精准对时及万年历
//	作    者 : 终端软件
//	创建时间 : 2025年10月24日
//	项目名称 :
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static char MPNo[5];
extern uint8 byLineShow;
extern uint16 g_LCDMPNo;
extern WIN_STRUCT g_hplc_wsTxt[WS_TXT_SIZE];
extern void OnCycleKey(HPARA hPara,uint32 dwkey);
extern BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 diNum,uint8 *pOutBuf,uint8 *status);
extern void StartBoradCastTime(uint16 wDealyTime,uint16 wMPNo);
extern void Rec_MetDateTime(uint8 *pData);
extern void MeterSelectMp(HPARA hPara);
extern BOOL Task_Check(uint16 wTaskNo);
static void BroadcastSetTime(HPARA hObj);
static void BroadcastSend(HPARA hObj);
static void UnicastSetTime(HPARA hObj);
static void UnicastSetMp(HPARA hObj);
static void OnCreate(HPARA hPara);
static void OnPaint(HPARA hPara,int nPage);
static void OnDestroy(HPARA hPara);
static void OnGetTime(HPARA hPara);
static TTime gTime;
static BOOL bDateTime=FALSE;

const WIN_STRUCT g_wsTIME[]=
{
	{CT_FIXED_MENU,	0,0,0, "广播校时", NULL, BroadcastSetTime, NULL, 0},
	{CT_FIXED_MENU,	0,0,0, "单播校时", NULL, UnicastSetMp, NULL, 0},
	{CT_FIXED_MENU,	0,0,0, "查询时间", NULL, MeterSelectMp, NULL, MS_HPLC_TIME},
};

const WIN_STRUCT g_wsUnicast[]=
{
	{CT_STATIC, 1|PS_ROW_CENT,2,0, "测量点号:", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DIT,1,12,5, NULL,	NULL, NULL, MPNo, 4},
	{CT_BTN_OK,	6,PS_WIN_CENT,10, "启动校时", NULL, UnicastSetTime, NULL, 0},
};

void HPLCSetTime(void)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	p->fOnTimeOut = StdTimeOut;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsTIME, ArraySize(g_wsTIME), 1 );
	WinOnActive(pWin);
}
//////////////////////////////////////////////////////////////////////////
//广播校时
void BroadcastSend(HPARA hObj)
{
TSysData *p = pGetSysData();

	p->broadTime.type |= (1<<BROADCAST_TYPE_BROAD);
	p->broadTime.broad.error = 0;
	MsgBoxAutoClose("提示", "成功，等待校时!",2);
}
void BroadcastSetTime(HPARA hPara)
{
	AckMsgBox("确认广播校时?",BroadcastSend, hPara, NULL, NULL);
}
//////////////////////////////////////////////////////////////////////////
//单播校时
void UnicastSetMp(HPARA hObj)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	p->fOnTimeOut = StdTimeOut;
	p->fOnCreate = OnCreate;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsUnicast, ArraySize(g_wsUnicast), 1 );
	WinOnActive(pWin);
}
//启动校时
void OnCreate(HPARA hPara)
{
uint32 dwMPNo;

	dwMPNo = 0;
	DF_sprintf(MPNo,"%0d",dwMPNo);
}
void UnicastSetTime(HPARA hObj)
{
TSysData *p = pGetSysData();
uint16 wMPNo;
TTime tTime;

	wMPNo = a2i(&MPNo[0],sizeof(MPNo));
	if ((wMPNo > 0) && (wMPNo <= CSG_MAX_MP_NUM))
	{
		GetTime(&tTime);
		p->broadTime.precise.mpno = wMPNo;
		p->broadTime.precise.setTime = GetMSecs();
		p->broadTime.precise.tTime = tTime;
		p->broadTime.type |= (1<<BROADCAST_TYPE_PRECISE);
		MsgBoxAutoClose("提示","成功，等待校时!",3);
	}
	else
	{
		MsgBoxAutoClose("提示","测量点无效!",2);
	}
}
//////////////////////////////////////////////////////////////////////////
//显示查询时钟结果页面
void ViewMeterTime(void)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnCreate  = OnGetTime;
	p->fOnPaint  = OnPaint;
//	p->hObj = (HPARA)g_LCDMPNo;
	p->fOnDestroy = OnDestroy;
	SetWinStruct(p, g_hplc_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}
void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}
void OnGetTime(HPARA hPara)
{
uint8 byRxBuf[512];	//透抄接收缓冲区
uint32 di1 = 0x04000101;
uint32 di2 = 0x04000102;
	MsgBoxAutoClose("提示", "开始查询...",2);
	memset(&gTime,0,sizeof(TTime));
	bDateTime = bDirectGetData(g_LCDMPNo,&di1,1,&byRxBuf[0],NULL);
	bDateTime = bDirectGetData(g_LCDMPNo,&di2,1,&byRxBuf[4],NULL);
	if(bDateTime)
	{
		gTime.wYear = (uint16)(2000+Bcd2Bin(byRxBuf[3]));
		gTime.Mon = Bcd2Bin(byRxBuf[2]);
		gTime.Day = Bcd2Bin(byRxBuf[1]);
		gTime.Hour = Bcd2Bin(byRxBuf[6]);
		gTime.Min = Bcd2Bin(byRxBuf[5]);
		gTime.Sec = Bcd2Bin(byRxBuf[4]);
	}
}
void OnPaint(HPARA hPara,int nPage)
{
int nIndx = 0;

	SetTxtStyle(0,PS_WIN_CENT);
	SetPageMax(1);
	SetLineInfo(FONT16,1);
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"表计时间");
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"    ");
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"    ");
	if(bDateTime)
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%04d年%02d月%02d日",gTime.wYear,gTime.Mon,gTime.Day);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%02d:%02d:%02d",gTime.Hour,gTime.Min,gTime.Sec);
	}
	else
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"查询失败!");
	}
}
