///////////////////////////////////////////////////////////////
//	文 件 名 : SetTestChannel.c
//	文件功能 : 测试通道设置
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void CheckPass( FV_H fvh ,HPARA hPara);
static void OnCreate(HPARA hObj);
typedef struct _TSetTestChanel{
	TListCtrl IsPort;
}TSetTestChanel;

//485通道设置
static void _On485PortFunc(HPARA hPara);
static void _OnBtnSet485(HPARA hPara);
extern void OnBaudSel(HPARA hObj);
extern void OnChkSel(HPARA hObj);
extern void OnDataSel(HPARA hObj);
extern void OnStopSel(HPARA hObj);

typedef struct _TTSet485Channel{
	uint8	  byPortIndex;	//485端口索引
	TListCtrl lsPortFunc;	//端口功能
	TListCtrl lsBaud;		//通信波特率； 300/600/1200/2400/4800/9600/19200
	TListCtrl lsChk;		//0：无校验；1：偶校验；2：奇校验；缺省为偶校验;
	TListCtrl lsStop;		//0：1位；1：1.5位；2：2位；缺省1
	TListCtrl lsData;		//数据位，5,6,7,8；缺省8位；
}TTSet485Channel;


static const WIN_STRUCT g_ws485Channel[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "功 能", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,10, NULL,	NULL, _On485PortFunc, NULL, 0},

	{CT_STATIC, 2|PS_ROW_CENT,0,0, "波特率", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,2,9,10, NULL,	NULL, OnBaudSel, NULL, 0},

	{CT_STATIC, 4|PS_ROW_CENT,0,0, "校验位", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,9,10, NULL,	NULL, OnChkSel, NULL, 0},

	{CT_STATIC, 6|PS_ROW_CENT,0,0, "数据位", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,9,10, NULL,	NULL, OnDataSel, NULL, 0},

	{CT_STATIC,  8|PS_ROW_CENT,0,0, "停止位", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,9,10, NULL,	NULL, OnStopSel, NULL, 0},

	{CT_BTN,	11,PS_WIN_LEFT|6,6, "确定", NULL, _OnBtnSet485, NULL, 0},
	{CT_BTN_CANCEL, 11,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void _On485PortFunc(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "485抄表";				break;
	case 1:	p->pszMsg = "485总线级联";			break;
	case 2:	p->pszMsg = "485被抄";				break;
	case 3:	p->pszMsg = "485上传";				break;
	case 4:	p->pszMsg = "485任务数据发送";		break;
	default: p->pszMsg = "485抄表";				break;
	}
}

static void _OnBtnSet485(HPARA hPara)
{
TWin *pWin=GetActiveWin();
TTSet485Channel *pLcdCfg=(TTSet485Channel *)(((size_t)pWin->hWinVar) + ArraySize(g_ws485Channel)*sizeof(PARA_WIN_STRUCT));
uint8 data[5] = {0};
	//TODO 根据端口号设置端口配置
	data[0] = pLcdCfg->lsPortFunc.nSelectID;
	data[1] = pLcdCfg->lsBaud.nSelectID;
	data[2] = pLcdCfg->lsChk.nSelectID;
	data[3] = pLcdCfg->lsData.nSelectID;
	data[4] = pLcdCfg->lsStop.nSelectID;
	if (sys_CSGxxParaWrite(0,0xE0000A00+pLcdCfg->byPortIndex,data,5) == 0)
	{
		MsgBoxAutoClose("提示","设置成功!",2);
	}
	else
	{
		MsgBoxAutoClose("提示","设置失败!",2);
	}
}

static void _Modify485PortFunc(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TTSet485Channel *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;


	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TTSet485Channel) + ArraySize(g_ws485Channel)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TTSet485Channel *)(((size_t)pWin->hWinVar) + ArraySize(g_ws485Channel)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->lsPortFunc);
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->lsBaud);
	pWinPara[5].adwPara[1] = (size_t)&(pLcdCfg->lsChk);
	pWinPara[7].adwPara[1] = (size_t)&(pLcdCfg->lsData);
	pWinPara[9].adwPara[1] = (size_t)&(pLcdCfg->lsStop);

	/*pLcdCfg->lsPortFunc.nSelectID = 0;
	pLcdCfg->lsPortFunc.nMaxNum = 2;
	pLcdCfg->lsBaud.nSelectID = 0;
	pLcdCfg->lsBaud.nMaxNum = 7;
	pLcdCfg->lsChk.nSelectID = 0;
	pLcdCfg->lsChk.nMaxNum = 3;
	pLcdCfg->lsData.nSelectID = 0;
	pLcdCfg->lsData.nMaxNum = 4;
	pLcdCfg->lsStop.nSelectID = 0;
	pLcdCfg->lsStop.nMaxNum = 3;*/

	pLcdCfg->byPortIndex = (uint8)(size_t)hPara;

	p->fOnCreate = OnCreate;

	SetWinStruct(p, g_ws485Channel, ArraySize(g_ws485Channel),1);
	WinOnActive(pWin);
}

void OnCreate(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TTSet485Channel *pLcdCfg=(TTSet485Channel *)(((size_t)pWin->hWinVar) + ArraySize(g_ws485Channel)*sizeof(PARA_WIN_STRUCT));
uint8 data[5];

	if (sys_CSGxxParaRead(0,0xE0000A00+pLcdCfg->byPortIndex,data,sizeof(data)) == CSG_PARAM_SUCCESS)
	{
		pLcdCfg->lsPortFunc.nSelectID = data[0];
		pLcdCfg->lsPortFunc.nMaxNum = 5;
		pLcdCfg->lsBaud.nSelectID = data[1];
		pLcdCfg->lsBaud.nMaxNum = 7;
		pLcdCfg->lsChk.nSelectID = data[2];
		pLcdCfg->lsChk.nMaxNum = 3;
		pLcdCfg->lsData.nSelectID = data[3];
		pLcdCfg->lsData.nMaxNum = 4;
		pLcdCfg->lsStop.nSelectID = data[4];
		pLcdCfg->lsStop.nMaxNum = 3;
	}
	else
	{
		pLcdCfg->lsPortFunc.nSelectID = 0;
		pLcdCfg->lsPortFunc.nMaxNum = 5;
		pLcdCfg->lsBaud.nSelectID = 2;
		pLcdCfg->lsBaud.nMaxNum = 7;
		pLcdCfg->lsChk.nSelectID = 1;
		pLcdCfg->lsChk.nMaxNum = 3;
		pLcdCfg->lsData.nSelectID = 3;
		pLcdCfg->lsData.nMaxNum = 4;
		pLcdCfg->lsStop.nSelectID = 0;
		pLcdCfg->lsStop.nMaxNum = 3;
	}
}

//修改载波端口的功能配置
static void _OnCcoChannel(HPARA hPara);
static void _OnCollType(HPARA hPara);
static void _OnCcoTimeout(HPARA hPara);
static void _OnMeterTime(HPARA hPara);
static void _OnBandFreq(HPARA hPara);
static void _OnBtnSetCco(HPARA hPara);

typedef struct _TTSetCcoChannel{
	TListCtrl lsCcoChannel;		//载波通道
	TListCtrl lsCollType;		//采集模式
	TListCtrl lsTimeout;		//超时时间
	TListCtrl lsMeterTime;		//电表时钟
	TListCtrl lsBandFreq;		//宽带频段
}TTSetCcoChannel;

static const WIN_STRUCT g_wsCcoChannel[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "载波通道", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,11,12, NULL,	NULL, _OnCcoChannel, NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "采集模式", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,2,11,12, NULL,	NULL, _OnCollType, NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "超时时间", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,11,12, NULL,	NULL, _OnCcoTimeout, NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "电表时钟", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,11,12, NULL,	NULL, _OnMeterTime, NULL, 0},
	{CT_STATIC,  8|PS_ROW_CENT,0,0, "宽带频段", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,11,12, NULL,	NULL, _OnBandFreq, NULL, 0},

	{CT_BTN,	11,PS_WIN_LEFT|6,6, "确定", NULL, _OnBtnSetCco, NULL, 0},
	{CT_BTN_CANCEL, 11,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void _OnCcoChannel(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "标准硬路由";	break;
	default: p->pszMsg = "东软兼容硬";break;
	}
}
static void _OnCollType(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "标准模式";	break;
	case 1: p->pszMsg = "扩展模式"; break;
	default: p->pszMsg = "透传模式";break;
	}
}
static void _OnCcoTimeout(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "标准模式";	break;
	case 1: p->pszMsg = "最大30分"; break;
	default: p->pszMsg = "最大60分";break;
	}
}
static void _OnMeterTime(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "不抄时间";	break;
	default: p->pszMsg = "抄时间";break;
	}
}
static void _OnBandFreq(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "频段0";	break;
	case 1: p->pszMsg = "频段1";	break;
	default: p->pszMsg = "频段2";break;
	}
}

static void _OnBtnSetCco(HPARA hPara)
{

	//TODO 修改载波端口配置
	Trace("modify ccorouter port cfg");
}

static void _ModifyCcorouterChannel(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TTSetCcoChannel *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;


	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TTSetCcoChannel) + ArraySize(g_wsCcoChannel)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TTSetCcoChannel *)(((size_t)pWin->hWinVar) + ArraySize(g_wsCcoChannel)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->lsCcoChannel);
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->lsCollType);
	pWinPara[5].adwPara[1] = (size_t)&(pLcdCfg->lsTimeout);
	pWinPara[7].adwPara[1] = (size_t)&(pLcdCfg->lsMeterTime);
	pWinPara[9].adwPara[1] = (size_t)&(pLcdCfg->lsBandFreq);

	pLcdCfg->lsCcoChannel.nSelectID = 0;
	pLcdCfg->lsCcoChannel.nMaxNum = 2;
	pLcdCfg->lsCollType.nSelectID = 0;
	pLcdCfg->lsCollType.nMaxNum = 3;
	pLcdCfg->lsTimeout.nSelectID = 0;
	pLcdCfg->lsTimeout.nMaxNum = 3;
	pLcdCfg->lsMeterTime.nSelectID = 0;
	pLcdCfg->lsMeterTime.nMaxNum = 2;
	pLcdCfg->lsBandFreq.nSelectID = 0;
	pLcdCfg->lsBandFreq.nMaxNum = 3;

	SetWinStruct(p, g_wsCcoChannel, ArraySize(g_wsCcoChannel),1);
	WinOnActive(pWin);
}


static const WIN_STRUCT g_wsTestChan[] =
{
	{CT_FIXED_MENU, 0, 0, 0, "485I",		NULL, _Modify485PortFunc	, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "485II",		NULL, _Modify485PortFunc	, NULL, 1},
	{CT_FIXED_MENU, 0, 0, 0, "485III",	NULL, _Modify485PortFunc	, NULL, 2},
	{CT_FIXED_MENU, 0, 0, 0, "载波",	NULL, _ModifyCcorouterChannel	, NULL, 0},
};

void _SelectTestChanel(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;

	p=&pWin->iCfg;
	SetLineInfoEx( FONT16, 0, p );
	SetWinStruct( p, g_wsTestChan, ArraySize(g_wsTestChan), 1 );
	WinOnActive(pWin);
}

void SelectTestChanel(HPARA hUser)
{
	CheckPass(_SelectTestChanel,0);
}