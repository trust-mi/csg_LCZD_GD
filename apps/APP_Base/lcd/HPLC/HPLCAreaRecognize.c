///////////////////////////////////////////////////////////////
//	文 件 名 : AreaRecognize.c
//	文件功能 : 台区识别
//	作    者 : 终端软件
//	创建时间 : 2025年10月24日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#define MAX_LINE_NUM 3
extern void MeterSelectMp(HPARA hPara);
extern uint16 g_LCDMPNo;
extern BOOL bGetMPAreaSta(uint16 wNo,uint8 *pData);
extern void OnCycleKey(HPARA hPara,uint32 dwkey);
extern BOOL getAreaDiscernSta(uint8 *pData);
extern uint8 sys_CSGxxParaWrite(uint16 mNo,uint32 dataid,uint8 *pData,uint32 wMaxLen);
extern BOOL sys_CSGGetIdaPara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin,uint8 *pDuration);
extern uint8 byLineShow;
void AreaSwitchCtrl(HPARA hUser);
void GetMPAreaResult(HPARA hPara);
static void ViewOutAreaResult(void);
static void SetAreaRecognizeInfo(HPARA hUser);
static void StartAreaRecognize(HPARA hPara);
static void StopAreaRecognize(HPARA hPara);
static void OnCreate(HPARA hPara);
static void OnCreate1(HPARA hPara);
static void OnCreate2(HPARA hPara);
static void OnPaint(HPARA hPara,int nPage);
static void OnPaint1(HPARA hPara,int nPage);
static void OnSwitchSlt(HPARA hObj);
static void GetInfo(HPARA hPara);
static void OnBtnOk(HPARA hPara);
static void ViewAreaResult(void);
static char Day[3],DelayTime[3],szTime[6];//RunTime[4]
static TListCtrl lsSwitch={0,2};

char szTxt[WS_TXT_SIZE][31];

const WIN_STRUCT g_hplc_wsTxt[WS_TXT_SIZE] =
{
	{CT_TXT, 0|PS_ROW_CENT, PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[0], 31},
	{CT_TXT, 2|PS_ROW_CENT, PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[1], 31},
	{CT_TXT, 4|PS_ROW_CENT, PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[2], 31},
	{CT_TXT, 6|PS_ROW_CENT, PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[3], 31},
	{CT_TXT, 8|PS_ROW_CENT, PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[4], 31},
	{CT_TXT, 10|PS_ROW_CENT,PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[5], 31},
	{CT_TXT, 12|PS_ROW_CENT,PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[6], 31},
	{CT_TXT, 14|PS_ROW_CENT,PS_WIN_CENT,0, NULL, NULL, NULL, szTxt[7], 31},
};

typedef struct _TAreaInfo
{
	char OnOff[4];
	char Day[4];
	char Hour[4];
	char Min[4];
	char Duration[2];
}TAreaInfo;

const WIN_STRUCT g_wsAREA[]=
{
	{CT_FIXED_MENU, 0 ,0,0, "启停台区识别",			NULL, AreaSwitchCtrl,	NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "设置台区识别参数",		NULL, SetAreaRecognizeInfo,	NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "查询台区识别结果",		NULL, GetMPAreaResult,	NULL, 1},
	{CT_FIXED_MENU, 0 ,0,0, "查询非本台区识别结果",	NULL, GetMPAreaResult,	NULL, 0},
};

const WIN_STRUCT g_wsSwitch[] =
{
	{CT_STATIC,	2|PS_ROW_CENT,0,0, "执行时长:", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DIT,2,10,3, NULL,	NULL, NULL, NULL, 2},
	{CT_STATIC, 2|PS_ROW_CENT,15,0, "小时", NULL, NULL, NULL, 0},

	{CT_BTN,	8,PS_WIN_LEFT|6,6, "启动", NULL, StartAreaRecognize, NULL, 0},
	{CT_BTN,	8,PS_WIN_RIGT|6,6, "终止",NULL, StopAreaRecognize, NULL, 0},
};

const WIN_STRUCT g_wsAreaInfo[] =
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

void AreaRecognize(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsAREA, ArraySize(g_wsAREA), 1 );//1-->byPage
	WinOnActive(pWin);
}
//启停台区识别
void AreaSwitchCtrl(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TAreaInfo *pArea;
TDCCfg *p;
PARA_WIN_STRUCT *pWinPara;

	pWin->hWinVar = MemAlloc(sizeof(TAreaInfo) + ArraySize(g_wsSwitch)*sizeof(PARA_WIN_STRUCT));
	pArea	= (TAreaInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSwitch)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	//p->fOnTimeOut = StdTimeOut;
	p->fOnCreate = OnCreate;
	pWinPara[1].adwPara[2] = (size_t)(pArea->Duration);
	SetLineInfoEx(FONT16, 4, p );
	SetWinStruct( p, g_wsSwitch, ArraySize(g_wsSwitch), 1 );
	WinOnActive(pWin);
}

void OnCreate(HPARA hPara)
{
TWin *pWin=GetActiveWin();
TAreaInfo *pArea = (TAreaInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSwitch)*sizeof(PARA_WIN_STRUCT));
uint8 OnOff,Day,Hour,Min,Duration;

	if (sys_CSGGetIdaPara(&OnOff,&Day,&Hour,&Min,&Duration))
	{
		DF_sprintf(pArea->Duration,"%03d",Duration);
	}
	else
	{
		DF_sprintf(pArea->Duration,"%04d",0);
	}
}

void StartAreaRecognize(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TAreaInfo *pArea = (TAreaInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSwitch)*sizeof(PARA_WIN_STRUCT));
uint8 byTmp = 0;
uint8 pBuf[5];
TTime tTime;

	GetTime(&tTime);
	memset(pBuf,0,sizeof(pBuf));
	byTmp = a2i(pArea->Duration,4);

	if((byTmp>0)&&(byTmp<=12))
	{
		pBuf[0] = BIT0;
		pBuf[1] = Bin2Bcd((uint8)(tTime.Min+1));//1分钟后启动
		pBuf[2] = Bin2Bcd(tTime.Hour);
		pBuf[3] = 0;//日为0，单次执行
		pBuf[4] = Bcd2Bin(byTmp);
		if (0 == sys_CSGxxParaWrite(0,0xE0001200,pBuf,sizeof(pBuf)))
			MsgBoxAutoClose("提示", "启动成功!", 2);
		else
			MsgBoxAutoClose("提示", "启动失败!", 2);
	}
	else
	{
		MsgBoxAutoClose("提示", "启动失败!", 2);
	}
}

void StopAreaRecognize(HPARA hPara)
{
uint8 pBuf[5];

	memset(pBuf,0,sizeof(pBuf));

	if (0 == sys_CSGxxParaWrite(0,0xE0001200,pBuf,sizeof(pBuf)))
		MsgBoxAutoClose("提示", "终止成功!", 2);
	else
		MsgBoxAutoClose("提示", "终止失败!", 2);
	return;
}

void GetMPAreaResult(HPARA hPara)
{
	uint8 pBuf[3];
	uint8 type = (uint8)(size_t)hPara;
	if(getAreaDiscernSta(pBuf))//台区识别结束
	{
		IdaResult_T *pIda = pGetIdaResult();
		if (pIda->ida_state == 1)
		{
			MsgBoxAutoClose("提示", "识别中...", 2);
		}
		else
		{
			if (type)
			{
				ViewAreaResult();
			}
			else
			{
				ViewOutAreaResult();
			}
		}
	}
	else
	{
		MsgBoxAutoClose("提示", "识别中...", 2);
	}
}

//显示单地址台区识别结果页面
void ViewAreaResult(void)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnPaint  = OnPaint;
	p->fOnCreate = OnCreate1;
	SetWinStruct(p, g_hplc_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}

void OnCreate1(HPARA hPara)
{
	uint16 wPageNum;
	uint16 wResultNum;

	wResultNum = GetAreaResultNum_L();
	if (wResultNum%3)
		wPageNum = (wResultNum / 3);
	else
		wPageNum = (wResultNum / 3)+ 1;
	if(wResultNum)
		SetPageMax(wPageNum+1);
	else
		SetPageMax(1);
}

void OnPaint(HPARA hPara,int nPage)
{
IdaResult_T *pIda = pGetIdaResult();
int nIndx = 0;
uint16 wI;
uint8 addr[6];

	SetTxtStyle(0,PS_WIN_CENT);
	SetLineInfo(FONT16,1);
	if (nPage == 0)
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf," 台区识别结果");
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"    ");
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf," 台区节点总数量:%d",pIda->ida_result_l.wAreaNum);
	}
	else
	{
		for (wI = (nPage-1)*3; wI < (nPage*3); wI++)
		{
			memcpy(addr,pIda->ida_result_l.AreaResult[wI].CommAddr,6);
			DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"节点%d地址:%02X%02X%02X%02X%02X%02X",wI,addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
			switch(pIda->ida_result_l.AreaResult[wI].byResult)
			{
			case 0:
				DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"属于终端台区");
				break;
			case 1:
				DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"不属于终端台区");
				break;
			case 2:
				DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"该测量点无法通信");
				break;
			case 3:
				DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"无法判断");
				break;
			case 4:
				DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"测量点不支持");
				break;
			default:
				DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"未知");
				break;
			}
		}
	}
}
//显示非本台区识别结果
void ViewOutAreaResult(void)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnPaint  = OnPaint1;
	p->fOnCreate = OnCreate2;
	SetWinStruct(p, g_hplc_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}

void OnCreate2(HPARA hPara)
{
	uint16 wPageNum;
	uint16 wResultNum;

	wResultNum = GetAreaResultNum_N();
	if (wResultNum%4)
		wPageNum = (wResultNum / 4);
	else
		wPageNum = (wResultNum / 4)+ 1;
	if(wResultNum)
		SetPageMax(wPageNum+1);
	else
		SetPageMax(1);
}

void OnPaint1(HPARA hPara,int nPage)
{
IdaResult_T *pIda = pGetIdaResult();
int nIndx = 0;
uint16 wI;
uint8 addr[6],addr1[6];

	SetTxtStyle(0,PS_WIN_CENT);
	SetLineInfo(FONT16,1);
	if (nPage == 0)
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf," 非台区识别结果");
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"    ");
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf," 非台区节点总数量:%d",pIda->ida_result_n.wAreaNum);
	}
	else
	{
		for (wI = (nPage-1)*4; wI < (nPage*4); wI++)
		{
			memcpy(addr,pIda->ida_result_n.AreaResult[wI].CommAddr,6);
			memcpy(addr1,pIda->ida_result_n.AreaResult[wI].AreaAddr.MainAddr,6);
			DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"节点%d地址:%02X%02X%02X%02X%02X%02X",wI,addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
			DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"应属地址:%02X%02X%02X%02X%02X%02X",addr1[5],addr1[4],addr1[3],addr1[2],addr1[1],addr1[0]);
		}
	}
}
//台区识别参数设置
void SetAreaRecognizeInfo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnCreate = GetInfo;
	SetWinStruct(p, g_wsAreaInfo, ArraySize(g_wsAreaInfo),1);
	WinOnActive(pWin);
}

void GetInfo(HPARA hPara)
{
uint8 OnOff,pDay,Hour,Min,Duration;

	if (sys_CSGGetIdaPara(&OnOff,&pDay,&Hour,&Min,&Duration))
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
	if (0 == sys_CSGxxParaWrite(0,0xE0001200,pBuf,sizeof(pBuf)))
		MsgBoxAutoClose("提示", "设置成功!", 2);
	else
		MsgBoxAutoClose("提示", "设置失败!", 2);
}
