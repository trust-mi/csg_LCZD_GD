///////////////////////////////////////////////////////////////
//	文 件 名 : SetLimit.c
//	文件功能 : 设置限值参数
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "../sys/CSG2019/CSG2019.h"

static void OnCreate(HPARA hPara);
//////////////////集中器配置//////////////////////////
static void DrawCon(HPARA hPara);

static void OnLogType(HPARA hObj);
//////////////////负控终端配置//////////////////////////

extern uint16 g_LCDMPNo;
extern void CheckPass( FV_H fvh ,HPARA hPara);
typedef struct _TLcdTermiLimit{
	//集中器配置
	char FlowLmt[7];
	char MPClock[3];
	char MPRun[3];
	char MPStop[6];
	TListCtrl LogList;
	//负控终端配置
	char CurImbThresh[6];
	char CurRecvThresh[6];
	char QuaVolHLmt[6];
	char QuaVolLLmt[6];
	char OverLoadRdo[6];
	char OverLoadRec[6];

	char ZeroCurLam[6];
	char ZeroRecThresh[6];
	char CurFlwRdo[6];
	char CurFlwRec[6];
	char VolImbThresh[6];
	char VolRecvThresh[6];

	char VolDistThre[6];
	char VolDistRec[6];
	char CurDistThre[6];
	char CueDistRec[6];
	char VolDecHLmt[6];
	char VolDecLLmt[6];

	char FreqDecHLmt[6];
	char FreqDecLLmt[6];
	char VolLFlicLmt[6];
	char VolSFlicLmt[6];
	char PerQThre[6];
	char PerQRec[6];

	char PowerFac[9][6];
	char RFADDR[10];
	char FIndWalue[6];
	char FTSeg[6];
	char wFCmpMPNo[6];
	TListCtrl FTCtrlList;
	TListCtrl FTMouldeStatus;

	uint16 wMPNo;
}TLcdTermiLimit;

///////////////////////////////////////////////////////

static const WIN_STRUCT g_wsLmt[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "月流量限值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),0,12,14, NULL,NULL, NULL, NULL, 7},//1
	{CT_STATIC, 0|PS_ROW_CENT,27,0, "kB", NULL, NULL, NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "电表时钟超差", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),2,12,14, NULL,NULL, NULL, NULL, 2},//4
	{CT_STATIC, 2|PS_ROW_CENT,27,0, "分", NULL, NULL, NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "电表飞走阀值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),4,12,14, NULL,NULL, NULL, NULL, 2},//7
	{CT_STATIC, 4|PS_ROW_CENT,27,0, "倍", NULL, NULL, NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "停走阀值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT|CT_E_FLT),6,12,14, NULL,NULL, NULL, NULL, 5},//10
	{CT_STATIC, 6|PS_ROW_CENT,27,0, "kWh", NULL, NULL, NULL, 0},
	{CT_STATIC, 8,0,0, "日志记录", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,12,17, NULL, NULL, OnLogType, NULL, 0},//13

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},
	//page 1
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "电流不平衡阀值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),0,14,15, NULL,	NULL, NULL, NULL,5},//16
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "恢复    阀值 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),2,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "合格电压上限 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),4,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "合格电压下限 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),6,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "负荷过载比例 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),8,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, " 负荷过载恢复 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),10,14,15, NULL,	NULL, NULL, NULL,5},//26

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},
	//page2
	{CT_STATIC, 0|PS_ROW_CENT,0,0, " 零项电流报警 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),0,14,15, NULL,	NULL, NULL, NULL,5},//29
	{CT_STATIC, 2|PS_ROW_CENT,0,0, " 恢复    阀值 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),2,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, " 电流过流比例 ", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),4,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "电流过负荷恢复", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),6,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "电压不平衡阀值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),8,14,15, NULL,	NULL, NULL, NULL,5},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "电压不平衡恢复", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),10,14,15, NULL,	NULL, NULL, NULL,5},//39

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},

	//page3
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "电压畸变阀值", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_FLT,0,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 2|PS_ROW_CENT,0,0, "电压畸变恢复", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),2,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 4|PS_ROW_CENT,0,0, "电流畸变阀值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),4,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 6|PS_ROW_CENT,0,0, "电流畸变恢复", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),6,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 8|PS_ROW_CENT,0,0, "电压偏差上限", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),8,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 10|PS_ROW_CENT,0,0, "电压偏差下限", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),10,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},

	//page4
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "频率偏差上限", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),0,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 2|PS_ROW_CENT,0,0, "频率偏差下限", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),2,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 4|PS_ROW_CENT,0,0, "电压长闪限值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),4,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 6|PS_ROW_CENT,0,0, "电压短闪限值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),6,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 8|PS_ROW_CENT,0,0, "无功补偿阀值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),8,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC,10|PS_ROW_CENT,0,0, "无功补偿恢复", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),10,14,15, NULL,	NULL, NULL, NULL,5},

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},

	{CT_STATIC, 0,0,0, "功因区段:", NULL, NULL, NULL, 0},

	{CT_STATIC, 0,15,0, "PF1", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),0,19,10, NULL,NULL, NULL, NULL,5},

	{CT_STATIC, 2,0,0, "PF2", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),2,4,10, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 2,15,0, "PF3", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),2,19,10, NULL,NULL, NULL, NULL,5},

	{CT_STATIC, 4,0,0, "PF4", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),4,4,10, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 4,15,0, "PF5", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),4,19,10, NULL,NULL, NULL, NULL,5},

	{CT_STATIC, 6,0,0, "PF6", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),6,4,10, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 6,15,0, "PF7", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),6,19,10, NULL,NULL, NULL, NULL,5},

	{CT_STATIC, 8,0,0, "PF8", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),8,4,10, NULL,	NULL, NULL, NULL,5},

	{CT_STATIC, 8,15,0, "PF9", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_FLT),8,19,10, NULL,NULL, NULL, NULL,5},

/*	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},
	{CT_BTN,	10,PS_WIN_LEFT|6,6, "设置", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	10,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},*/
};
void OnFTimeLType(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "15分钟";		break;
	case 1:	p->pszMsg = "30分钟";		break;
	case 2:	p->pszMsg = "45分钟";		break;
	case 3:	p->pszMsg = "60分钟";		break;
	default:	break;
	}
}
void OnFModuleSType(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "站地址招回";		break;
	case 1:	p->pszMsg = "站地址设置";		break;
	case 2:	p->pszMsg = "模块地址召回";		break;
	case 3:	p->pszMsg = "模块地址设置";		break;
	case 4:	p->pszMsg = "参数召回";		break;
	case 5:	p->pszMsg = "参数设置";		break;
	case 6:	p->pszMsg = "链路查询";		break;
	case 7:	p->pszMsg = "链路复位";		break;
	case 8:	p->pszMsg = "总召";		break;
	default:	break;
	}
}
void SetLimitPara(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
TLcdTermiLimit *pCfg;
PARA_WIN_STRUCT *pWinPara;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	pWin->hWinVar = MemAlloc(sizeof(TLcdTermiLimit)+ArraySize(g_wsLmt)*sizeof(PARA_WIN_STRUCT));
	pCfg		= (TLcdTermiLimit *)(((size_t)pWin->hWinVar) + ArraySize(g_wsLmt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
// #if(LCD_SHOW_MODE == LSM_CSG_LCT)
// 	pCfg->wMPNo = GetJCMPNo();
// #endif

	pWinPara[1].adwPara[2] = (size_t)(pCfg->FlowLmt);
	pWinPara[4].adwPara[2] = (size_t)(pCfg->MPClock);
	pWinPara[7].adwPara[2] = (size_t)(pCfg->MPRun);
	pWinPara[10].adwPara[2] = (size_t)(pCfg->MPStop);
	pWinPara[13].adwPara[1] = (size_t)&(pCfg->LogList);

	pWinPara[16].adwPara[2] = (size_t)(pCfg->CurImbThresh);
	pWinPara[18].adwPara[2] = (size_t)(pCfg->CurRecvThresh);
	pWinPara[20].adwPara[2] = (size_t)(pCfg->QuaVolHLmt);
	pWinPara[22].adwPara[2] = (size_t)(pCfg->QuaVolLLmt);
	pWinPara[24].adwPara[2] = (size_t)(pCfg->OverLoadRdo);
	pWinPara[26].adwPara[2] = (size_t)(pCfg->OverLoadRec);

	pWinPara[29].adwPara[2] = (size_t)(pCfg->ZeroCurLam);
	pWinPara[31].adwPara[2] = (size_t)(pCfg->ZeroRecThresh);
	pWinPara[33].adwPara[2] = (size_t)(pCfg->CurFlwRdo);
	pWinPara[35].adwPara[2] = (size_t)(pCfg->CurFlwRec);
	pWinPara[37].adwPara[2] = (size_t)(pCfg->VolImbThresh);
	pWinPara[39].adwPara[2] = (size_t)(pCfg->VolRecvThresh);

	pWinPara[42].adwPara[2] = (size_t)(pCfg->VolDistThre);
	pWinPara[44].adwPara[2] = (size_t)(pCfg->VolDistRec);
	pWinPara[46].adwPara[2] = (size_t)(pCfg->CurDistThre);
	pWinPara[48].adwPara[2] = (size_t)(pCfg->CueDistRec);
	pWinPara[50].adwPara[2] = (size_t)(pCfg->VolDecHLmt);
	pWinPara[52].adwPara[2] = (size_t)(pCfg->VolDecLLmt);

	pWinPara[55].adwPara[2] = (size_t)(pCfg->FreqDecHLmt);
	pWinPara[57].adwPara[2] = (size_t)(pCfg->FreqDecLLmt);
	pWinPara[59].adwPara[2] = (size_t)(pCfg->VolLFlicLmt);
	pWinPara[61].adwPara[2] = (size_t)(pCfg->VolSFlicLmt);
	pWinPara[63].adwPara[2] = (size_t)(pCfg->PerQThre);
	pWinPara[65].adwPara[2] = (size_t)(pCfg->PerQRec);

	pWinPara[69].adwPara[2] = (size_t)(pCfg->PowerFac[0]);
	pWinPara[71].adwPara[2] = (size_t)(pCfg->PowerFac[1]);
	pWinPara[73].adwPara[2] = (size_t)(pCfg->PowerFac[2]);
	pWinPara[75].adwPara[2] = (size_t)(pCfg->PowerFac[3]);
	pWinPara[77].adwPara[2] = (size_t)(pCfg->PowerFac[4]);
	pWinPara[79].adwPara[2] = (size_t)(pCfg->PowerFac[5]);
	pWinPara[81].adwPara[2] = (size_t)(pCfg->PowerFac[6]);
	pWinPara[83].adwPara[2] = (size_t)(pCfg->PowerFac[7]);
	pWinPara[85].adwPara[2] = (size_t)(pCfg->PowerFac[8]);

	pCfg->LogList.nSelectID = 0;
	pCfg->LogList.nMaxNum = 2;
	pCfg->FTCtrlList.nSelectID = 0;
	pCfg->FTCtrlList.nMaxNum = 4;
	pCfg->FTMouldeStatus.nSelectID = 0;
	pCfg->FTMouldeStatus.nMaxNum = 9;

	p=&pWin->iCfg;

	OnCreate(pCfg);

	SetLineInfoEx(FONT16, 4, p );
	SetWinStruct( p, g_wsLmt, ArraySize(g_wsLmt), 7 | MASK_PAGE_SHOW );
	WinOnActive(pWin);
}

/*void SetLimitPara(HPARA hUser)
{
	CheckPass(_SetLimitPara,0);
}*/

void OnCreate(HPARA hPara)
{
	DrawCon(hPara);
}


void DrawCon(HPARA hPara)
{
	TCSG_E000018F Para = {0};
	TCSG_E080010F Para_1 = {0};
	TLcdTermiLimit *pCfg = (TLcdTermiLimit*)hPara;
	uint16 wdata,wbuf[9] = {0},i;
	memset(&Para,0,sizeof(TCSG_E000018F));	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE000018F,(uint8*)&Para,sizeof(TCSG_E000018F)))
	{
		DF_sprintf(pCfg->FlowLmt,"%X%02X%02X",Para.threshold_monflow.szMonFlow[2],Para.threshold_monflow.szMonFlow[1],Para.threshold_monflow.szMonFlow[0]);
		DF_sprintf(pCfg->MPClock,"%X",Para.threshold_timeErrMin);
		DF_sprintf(pCfg->MPRun,"%X",Para.threshold_flyErr);
		wdata = WBcd2Bin(Para.threshold_ddStop);
		DF_sprintf(pCfg->MPStop,"%02d.%02d",(wdata/100),(wdata%100));
	}
	else
	{
		DF_sprintf(pCfg->FlowLmt,"0");
		DF_sprintf(pCfg->MPClock,"10");
		DF_sprintf(pCfg->MPRun,"10");
		DF_sprintf(pCfg->MPStop,"0.1");
	}
	
	memset(&Para_1,0,sizeof(TCSG_E080010F));
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE080010F, (uint8*)&Para_1, sizeof(TCSG_E080010F)))
	{
		wdata = WBcd2Bin(Para_1.threshold_IUnbalOn);
		DF_sprintf(pCfg->CurImbThresh, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_IUnbalOff);
		DF_sprintf(pCfg->CurRecvThresh, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_VMaxHg);
		DF_sprintf(pCfg->QuaVolHLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_VMinHg);
		DF_sprintf(pCfg->QuaVolLLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_PExLoadOn);
		DF_sprintf(pCfg->OverLoadRdo, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_PExLoadOff);
		DF_sprintf(pCfg->OverLoadRec, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_I0AlmOn);
		DF_sprintf(pCfg->ZeroCurLam, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_I0AlmOff);
		DF_sprintf(pCfg->ZeroRecThresh, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_IExLoad);
		DF_sprintf(pCfg->CurFlwRdo, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_IExLoadOff);
		DF_sprintf(pCfg->CurFlwRec, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_VUnbalOn);
		DF_sprintf(pCfg->VolImbThresh, "%02d.%02d", (wdata / 100), (wdata % 100));
		wdata = WBcd2Bin(Para_1.threshold_VUnbalOff);
		DF_sprintf(pCfg->VolRecvThresh, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE0800200, (uint8*)&wdata, sizeof(TCSG_E0800200)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->VolDistThre, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE0800202, (uint8*)&wdata, sizeof(TCSG_E0800202)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->VolDistRec, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE0800201, (uint8*)&wdata, sizeof(TCSG_E0800201)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->CurDistThre, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE0800203, (uint8*)&wdata, sizeof(TCSG_E0800203)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->CueDistRec, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE0800207, (uint8*)&wdata, sizeof(TCSG_E0800207)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->VolDecHLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE0800208, (uint8*)&wdata, sizeof(TCSG_E0800208)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->VolDecLLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE0800209, (uint8*)&wdata, sizeof(TCSG_E0800209)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->FreqDecHLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE080020A, (uint8*)&wdata, sizeof(TCSG_E080020A)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->FreqDecLLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE080020B, (uint8*)&wdata, sizeof(TCSG_E080020B)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->VolLFlicLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE080020C, (uint8*)&wdata, sizeof(TCSG_E080020C)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->VolSFlicLmt, "%02d.%02d", (wdata / 100), (wdata % 100));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE080020D, (uint8*)&wdata, sizeof(TCSG_E080020D)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->PerQThre, "%d.%03d", (wdata / 1000), (wdata % 1000));
	}
	
	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE080020E, (uint8*)&wdata, sizeof(TCSG_E080020E)))
	{
		wdata = WBcd2Bin(wdata);
		DF_sprintf(pCfg->PerQRec, "%d.%03d", (wdata / 1000), (wdata % 1000));
	}

	if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0800205,(uint8 *)wbuf,sizeof(TCSG_E0800205)))
	{
		for(i=0;i<9;i++)
		{
			wdata = WBcd2Bin(wbuf[i]);
			DF_sprintf(pCfg->PowerFac[i],"%d.%03d",(wdata/1000),(wdata%1000));
		}
	}
}


void OnLogType(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "关闭";		break;
	case 1:	p->pszMsg = "打开";		break;
	default:	break;
	}
}
