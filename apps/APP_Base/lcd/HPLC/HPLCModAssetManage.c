///////////////////////////////////////////////////////////////
//	文 件 名 : ModAssetManage.c 
//	文件功能 : 模块资产管理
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
extern void OnCycleKey(HPARA hPara,uint32 dwkey);
extern WIN_STRUCT g_hplc_wsTxt[WS_TXT_SIZE];
extern uint8 byLineShow;
void AssetSwitchCtrl(HPARA hUser);
void GetAllAssetResult(HPARA hPara);
void SetAssetInfo(HPARA hPara);
static void StartAssetRecognize(HPARA hPara);
static void StopAssetRecognize(HPARA hPara);
static void OnCreate(HPARA hPara);
static void OnDestroy(HPARA hPara);
static void OnPaint(HPARA hPara,int nPage);
static void OnTimeType(HPARA hObj);
static void OnSwitchSlt(HPARA hObj);
static void GetInfo(HPARA hPara);
static void OnBtnOk(HPARA hPara);
static TListCtrl TimeList = {0,2};
static TListCtrl lsSwitch={0,2};
static char Day[3],szTime[6];

const WIN_STRUCT g_wsAsset[]=
{
	{CT_FIXED_MENU, 0 ,0,0, "启停资产管理",			NULL, AssetSwitchCtrl,		NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "设置资产管理参数",		NULL, SetAssetInfo,			NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "查询测量点资产信息",	NULL, MeterSelectMp,		NULL, MS_HPLC_ASSET},
//	{CT_FIXED_MENU, 0 ,0,0, "查询全台区资产信息",	NULL, GetAllAssetResult,	NULL, 0},
};

const WIN_STRUCT g_wsAssetSwitch[] = 
{
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "执行时长:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,2,9,8, NULL,	&TimeList, OnTimeType, NULL, 0},

	{CT_BTN,	8,PS_WIN_LEFT|6,6, "启动", NULL, StartAssetRecognize, NULL, 0},
	{CT_BTN,	8,PS_WIN_RIGT|6,6, "终止",NULL, StopAssetRecognize, NULL, 0},
};
const WIN_STRUCT g_wsAssetInfo[] = 
{
	{CT_STATIC, 1|PS_ROW_CENT,0,0, "任务开关", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,1|PS_ROW_CENT,8,5, NULL, &lsSwitch, OnSwitchSlt, NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "执行周期", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DIT,4|PS_ROW_CENT,8,3, NULL, NULL, NULL, Day, 2},
	{CT_STATIC, 4|PS_ROW_CENT,12,0, "天", NULL, NULL, NULL, 0},
	{CT_STATIC, 7|PS_ROW_CENT,0,0, "起始时间", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_TIME,7|PS_ROW_CENT,8,6, NULL, NULL, NULL, szTime, 5},
	
	{CT_BTN,	11,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,11,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void ModAssetManage(void)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsAsset, ArraySize(g_wsAsset), 1 );//1-->byPage
	WinOnActive(pWin);
}
//启停资产管理
void AssetSwitchCtrl(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnTimeOut = StdTimeOut;
	p->fOnCreate = OnCreate;
	SetLineInfoEx(FONT16, 4, p );
	SetWinStruct( p, g_wsAssetSwitch, ArraySize(g_wsAssetSwitch), 1 );
	WinOnActive(pWin);
}
void OnCreate(HPARA hPara)
{//资产管理参数没有执行时间的概念，默认显示“2小时”
	TimeList.nSelectID = 0;
}
void OnTimeType(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "2小时";	break;
	case 1:	p->pszMsg = "3小时";	break;
	default:	break;
	}
}
void StartAssetRecognize(HPARA hObj)
{
TTime tTime;
uint8 pBuf[4];

	GetTime(&tTime);
	memset(pBuf,0,sizeof(pBuf));
	pBuf[0] = 1;				
	pBuf[3] = 0;						
	pBuf[2] = Bin2Bcd(tTime.Hour);			
	pBuf[1] = Bin2Bcd((uint8)(tTime.Min+1));	
	if (0 == sys_CSGxxParaWrite(0,0xE000120A,pBuf,sizeof(pBuf)))
		MsgBoxAutoClose("提示", "启动成功!", 2);
	else
		MsgBoxAutoClose("提示", "启动失败!", 2);
}
void StopAssetRecognize(HPARA hPara)
{
uint8 pBuf[4];

	memset(pBuf,0,sizeof(pBuf));
	if (0 == sys_CSGxxParaWrite(0,0xE000120A,pBuf,sizeof(pBuf)))
		MsgBoxAutoClose("提示", "终止成功!", 2);
	else
		MsgBoxAutoClose("提示", "终止失败!", 2);
}
//////////////////////////////////////////////////////////////////////////
//设置资产管理参数
void SetAssetInfo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

CHECKPTR0(pWin);
p=&pWin->iCfg;
p->fOnCreate = GetInfo;
SetWinStruct(p, g_wsAssetInfo, ArraySize(g_wsAssetInfo),1);
WinOnActive(pWin);
}
void GetInfo(HPARA hPara)
{
uint8 OnOff,pDay,Hour,Min;
	
	if (sys_CSGGetAssetPara(&OnOff,&pDay,&Hour,&Min))
	{
		lsSwitch.nSelectID = OnOff;
		DF_sprintf(Day,"%02d",pDay);
		DF_sprintf(szTime,"%02d:%02d",Hour,Min);
	}
	else
	{
		lsSwitch.nSelectID = 0;
		DF_sprintf(Day,"%02d",0);
		DF_sprintf(szTime,"%02d:%02d",0,0);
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
uint8 pBuf[4];
	
	memset(&pBuf[0],0,sizeof(pBuf));
	bySwitch = (uint8)lsSwitch.nSelectID;
	pBuf[0] = bySwitch;
	pBuf[3] = Bin2Bcd((uint8)a2i(&Day[0],2));
	pBuf[2] = Bin2Bcd((uint8)a2i(&szTime[0],2));
	pBuf[1] = Bin2Bcd((uint8)a2i(&szTime[3],2));
	if (0 == sys_CSGxxParaWrite(0,0xE000120A,pBuf,sizeof(pBuf)))
		MsgBoxAutoClose("提示", "设置成功!", 2);
	else
		MsgBoxAutoClose("提示", "设置失败!", 2);
}
//////////////////////////////////////////////////////////////////////////
//显示单地址资产信息页面
void ViewAssetResult(void)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnPaint  = OnPaint;
//	p->hObj = (size_t)g_LCDMPNo;
	p->fOnDestroy = OnDestroy;
	SetWinStruct(p, g_hplc_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}
void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}
void OnPaint(HPARA hPara,int nPage)
{
TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
int nIndx = 0;
uint16 wMPNo = g_LCDMPNo;
uint8 byDay,byMon,byYear;

	SetTxtStyle(0,PS_WIN_LEFT);
	SetPageMax(1);
	SetLineInfo(FONT16,1);
	//CHECKPTR(pNodeInfo,FALSE);
	if (!pNodeInfo)
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"   无法读取资产信息");
	}
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"      资产信息");
	if (pNodeInfo->vaildflag[wMPNo])
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"编号");
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%s",pNodeInfo->tNodeArry[wMPNo].szAssetCode);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"厂商代码:%c%c",pNodeInfo->tNodeArry[wMPNo].szFac[0],pNodeInfo->tNodeArry[wMPNo].szFac[1]);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"软件版本:%02X%02X",pNodeInfo->tNodeArry[wMPNo].bySVer_C[1],pNodeInfo->tNodeArry[wMPNo].bySVer_C[0]);
		byDay = (pNodeInfo->tNodeArry[wMPNo].bySVerTime_M[0]);
		byMon = (pNodeInfo->tNodeArry[wMPNo].bySVerTime_M[1]);
		byYear = (pNodeInfo->tNodeArry[wMPNo].bySVerTime_M[2]);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"发布日期:%02d-%02d-%02d",byYear,byMon,byDay);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"MAC地址:%02X%02X%02X%02X%02X%02X",pNodeInfo->tNodeArry[wMPNo].byMainAddr_M[5],pNodeInfo->tNodeArry[wMPNo].byMainAddr_M[4],
		pNodeInfo->tNodeArry[wMPNo].byMainAddr_M[3],pNodeInfo->tNodeArry[wMPNo].byMainAddr_M[2],pNodeInfo->tNodeArry[wMPNo].byMainAddr_M[1],pNodeInfo->tNodeArry[wMPNo].byMainAddr_M[0]);
	}
	else
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"   无法读取资产信息");
	}
}
void GetAllAssetResult(HPARA hPara)
{
	MsgBoxAutoClose("提示"," 操作受限!",2);
	return;
}
