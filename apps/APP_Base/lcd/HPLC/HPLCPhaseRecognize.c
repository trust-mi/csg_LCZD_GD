///////////////////////////////////////////////////////////////
//	文 件 名 : PhaseRecognize.c 
//	文件功能 : 相位识别
//	作    者 : 终端软件
//	创建时间 : 2025年10月24日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void MeterSelectMp(HPARA hPara);
extern uint16 g_LCDMPNo;
extern BOOL bGetNodePhaseInfo(uint16 wNo,uint8 *pData);
extern void OnCycleKey(HPARA hPara,uint32 dwkey);
extern WIN_STRUCT g_hplc_wsTxt[WS_TXT_SIZE];
extern uint8 byLineShow;
extern BOOL mpReadPhaseDData(uint16 wMPNo,TTime *tTime,uint8 *pPhase,uint8 *pType);
void GetPhaseFailList(HPARA hPara);
void ViewMPPhaseInfo(HPARA hPara);
static void OnPaint(HPARA hPara,int nPage);
static void GetInfo(HPARA hPara);
static void OnSwitchSlt(HPARA hObj);
static void OnBtnOk(HPARA hPara);
static void SetPhaseRecognizeInfo(HPARA hUser);
static TListCtrl lsSwitch={0,2};
static char Day[3],DelayTime[3],szTime[6];

const WIN_STRUCT g_wsPhase[]=
{
	{CT_FIXED_MENU, 0 ,0,0, "设置相位识别参数",			NULL, SetPhaseRecognizeInfo,	NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "单测量点相位识别",			NULL, MeterSelectMp,			NULL, MS_MP_DYXX},
};

const WIN_STRUCT g_wsPhaseInfo[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "任务开关", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0|PS_ROW_CENT,8,5, NULL, &lsSwitch, OnSwitchSlt, NULL, 0},
	{CT_STATIC, 3|PS_ROW_CENT,0,0, "执行周期", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DIT,3|PS_ROW_CENT,8,3, NULL, NULL, NULL, Day, 2},
	{CT_STATIC, 3|PS_ROW_CENT,12,0, "天", NULL, NULL, NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "起始时间", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_TIME,6|PS_ROW_CENT,8,6, NULL, NULL, NULL, szTime, 5},
	{CT_STATIC, 9|PS_ROW_CENT,0,0, "执行时长", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DIT,9|PS_ROW_CENT,8,3, NULL, NULL, NULL, DelayTime, 2},
	{CT_STATIC, 9|PS_ROW_CENT,12,0, "时", NULL, NULL, NULL, 0},
	
	{CT_BTN,	12,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,12,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void PhaseRecognize(void)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsPhase, ArraySize(g_wsPhase), 1 );//1-->byPage
	WinOnActive(pWin);
}

void GetPhaseFailList(HPARA hPara)
{
	MsgBox("提示"," 操作受限!");
	os_Sleep(2000);
	WinClose();
	return;
}

void ViewPhaseInfo(void)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnPaint  = OnPaint;
//	p->hObj = (HPARA)g_LCDMPNo;
	SetWinStruct(p, g_hplc_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}

void OnPaint(HPARA hPara,int nPage)
{
int nIndx = 0;
BOOL bRc=FALSE;
uint8 byPhase,byMPInfo;
uint16 wMPNo = g_LCDMPNo;
uint8 pBuf[5]={0},byTmp;
static char *SequenceTZ[]={"ABC(正常)","ACB(逆相序)","BAC(逆相序)","BCA(逆相序)","CAB(逆相序)","CBA(逆相序)","零火反接","保留"};
static char *LineBS[]={"000","001","010","011","100","101","110","111"};
static char *LineTZ[]={"支持识别","不支持识别","不确定","保留"};
static char *MPType[]={"采集器","单相电表","三相电表","采集器电表"};
static char *MPProtocol[]={"未知规约","645-97","645-07","CJ/T188","保留"};

	SetPageMax(1);
	byLineShow = 0;
	SetLineInfo(FONT16,1);
	SetTxtStyle(0,PS_WIN_LEFT);
	mpReadPhaseDData(wMPNo,NULL,&pBuf[0],&pBuf[1]);
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"      相位信息");
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"      ");
	if(bRc)
	{
		byPhase = pBuf[0];
		byMPInfo = pBuf[1];
		byTmp = (byPhase&0xE0)>>5;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"相序特征:%s",SequenceTZ[byTmp]);
		byTmp = (byPhase&0x18)>>3;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"相线特征:%s",LineTZ[byTmp]);
		byTmp = byPhase&0x07;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"相线标识:%s",LineBS[byTmp]);
		byTmp = (byMPInfo&0xC0)>>6;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"模块类型:%s",MPType[byTmp]);
		byTmp = byMPInfo&0x07;
		if(byTmp>=4)
			byTmp = 4;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"规约类型:%s",MPProtocol[byTmp]);
	}
	else
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"查询失败!!");
	}
}
//台区识别参数设置
void SetPhaseRecognizeInfo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnCreate = GetInfo;
	SetWinStruct(p, g_wsPhaseInfo, ArraySize(g_wsPhaseInfo),1);
	WinOnActive(pWin);
}
void GetInfo(HPARA hPara)
{
uint8 OnOff,pDay,Hour,Min,Duration;

	if (sys_CSGGetPhasePara(&OnOff,&pDay,&Hour,&Min,&Duration))
	{
		lsSwitch.nSelectID = OnOff;
		DF_sprintf(Day,"%02d",pDay);
		DF_sprintf(szTime,"%02d:%02d",Hour,Min);
		DF_sprintf(DelayTime,"%02d",Duration);
	}
	else
	{
		lsSwitch.nSelectID = 0;
		DF_sprintf(Day,"%02d",0);
		DF_sprintf(szTime,"%02d:%02d",0,0);
		DF_sprintf(DelayTime,"%02d",0);
	}
}
void OnSwitchSlt(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 1:	
		p->pszMsg = "开启";	
		break;
	default:
		p->pszMsg = "关闭";	
		break;
	}
}
void OnBtnOk(HPARA hPara)
{
uint8 bySwitch;
uint8 pBuf[5];
	
	memset(&pBuf[0],0,sizeof(pBuf));
	bySwitch = (uint8)lsSwitch.nSelectID;
	pBuf[0] = bySwitch;
	pBuf[3] = Bin2Bcd((uint8)a2i(&Day[0],2));
	pBuf[2] = Bin2Bcd((uint8)a2i(&szTime[0],2));
	pBuf[1] = Bin2Bcd((uint8)a2i(&szTime[3],2));
	pBuf[4] = Bin2Bcd((uint8)a2i(&DelayTime[0],2));
	if (0 == sys_CSGxxParaWrite(0,0xE0001201,pBuf,sizeof(pBuf)))
		MsgBoxAutoClose("提示", "设置成功!", 2);
	else
		MsgBoxAutoClose("提示", "设置失败!", 2);
}
