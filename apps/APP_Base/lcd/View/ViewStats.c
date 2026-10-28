///////////////////////////////////////////////////////////////
//	文 件 名 : ViewStats.c
//	文件功能 : 查看任务数据统计
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "module.h"
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern BOOL mpReadCurvData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwID,HPARA hData);

typedef struct _TCallDataInfo{
	CycleType_t taskType;
	TTime		wSTime;
	TTime		wETime;
}TTaskDataInfo;

typedef struct _TCallDataShow{
	TTaskDataInfo	dataInfo;
	char Buf[WS_TXT_SIZE][31];
}TTaskDataShow;

typedef struct _TCallMeterData{
	TListCtrl	lsTaskType;	//任务类型
	char		szSDate[20];
	char		szEDate[20];
}TTaskStatsData;

void ViewStats(uint16 Type,TTime Stime,TTime Etime);
void ViewTaskStats(CycleType_t type);
void OnTaskType(HPARA hObj);
static void _OnBtnTaskData(HPARA hPara);

static const WIN_STRUCT g_wsStats[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "任务周期:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 3|PS_ROW_CENT,0,0, "时间(起):",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "时间(止):",  NULL,  NULL,  NULL, 0},
	
	{CT_LISTCTRL,0,10,10,  NULL,	NULL, OnTaskType,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_TIME),	3,10,17,  NULL,	 NULL,  NULL, NULL, 16},
	{(CTRL_TYPE)(CT_EDIT|CT_E_TIME),	6,10,17,  NULL,	 NULL,  NULL, NULL, 16},
	{CT_BTN,	13,PS_WIN_LEFT|4,6, "确定", NULL, _OnBtnTaskData, NULL, 0},
	{CT_BTN_CANCEL,	13,PS_WIN_RIGT|4,6, "取消",NULL, NULL, NULL, 0},
};

//////////////////////////////////////////////////////////////////////////
//	函 数 名 : TaskStatsMenu
//	函数功能 : 任务统计数据菜单
//	处理过程 :
//	备    注 : 
//	作    者 : 
//	时    间 : 2026年 2 月 5 日
//	返 回 值 : void
//	参数说明 : HPARA hPara
//////////////////////////////////////////////////////////////////////////
void MinTaskStats(HPARA hPara)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;
	TTaskStatsData *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	TTime sTime,eTime;
	uint32 tmp;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TTaskStatsData) + ArraySize(g_wsStats)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TTaskStatsData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsStats)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->lsTaskType);
	pWinPara[4].adwPara[2] = (size_t)(pLcdCfg->szSDate);
	pWinPara[5].adwPara[2] = (size_t)(pLcdCfg->szEDate);

	pLcdCfg->lsTaskType.nSelectID = 0;
	pLcdCfg->lsTaskType.nMaxNum = 3;

	memset(pLcdCfg->szSDate,0,sizeof(pLcdCfg->szSDate));
	memset(pLcdCfg->szEDate,0,sizeof(pLcdCfg->szEDate));
	GetTime(&eTime);
	tmp = Time2Min(&eTime);
	tmp -= 1;
	Min2Time(tmp,&sTime);
	DF_sprintf(pLcdCfg->szSDate, "%04d-%02d-%02d %02d:%02d",sTime.wYear, sTime.Mon, sTime.Day, sTime.Hour ,sTime.Min);
	DF_sprintf(pLcdCfg->szEDate, "%04d-%02d-%02d %02d:%02d",eTime.wYear, eTime.Mon, eTime.Day, eTime.Hour ,eTime.Min);

	SetWinStruct(p, g_wsStats, ArraySize(g_wsStats),1);
	WinOnActive(pWin);
}

void OnTaskType(HPARA hPara)
{
	TListInfo *p=(TListInfo *)hPara;
	
	switch(p->nSelectID)
	{
	case CYCLE_TYPE_1MIN:		p->pszMsg = "1分钟";	break;
	case CYCLE_TYPE_15MIN:		p->pszMsg = "15分钟";	break;
	case CYCLE_TYPE_60MIN:		p->pszMsg = "60分钟";	break;
	default:					p->pszMsg = "1分钟";	break;
	}
}

static void _OnBtnTaskData(HPARA hPara)
{
	TWin *pWin=GetActiveWin();
	TTaskStatsData *pTaskTime=(TTaskStatsData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsStats)*sizeof(PARA_WIN_STRUCT));
	TTime tSTime = {0},tETime = {0};
	uint16 wType;

	wType = pTaskTime->lsTaskType.nSelectID;
	
	tSTime.wYear	= (uint16)ASCII2INT(pTaskTime->szSDate, 4);
	tSTime.Mon	= (uint8)ASCII2INT(&pTaskTime->szSDate[5], 2);
	tSTime.Day	= (uint8)ASCII2INT(&pTaskTime->szSDate[8], 2);
	tSTime.Hour	= (uint8)ASCII2INT(&pTaskTime->szSDate[11], 2);
	tSTime.Min	= (uint8)ASCII2INT(&pTaskTime->szSDate[14], 2);
	
	tETime.wYear	= (uint16)ASCII2INT(pTaskTime->szEDate, 4);
	tETime.Mon	= (uint8)ASCII2INT(&pTaskTime->szEDate[5], 2);
	tETime.Day	= (uint8)ASCII2INT(&pTaskTime->szEDate[8], 2);
	tETime.Hour	= (uint8)ASCII2INT(&pTaskTime->szEDate[11], 2);
	tETime.Min	= (uint8)ASCII2INT(&pTaskTime->szEDate[14], 2);
	
	if(!TimeIsValid(&tSTime)||!TimeIsValid(&tETime))
	{
		MsgBoxAutoClose("提示","Time format error!", 2);	//2秒后自动关闭窗口
		return;
	}

	ViewStats(wType,tSTime,tETime);
}
//////////////////////////////////////////////////////////////////////////
static void readHisCurvData(DATA_SET_UNION *uDataSet,uint32 di,uint8 type)
{
	TWin *pWin = GetActiveWin();
	TTaskDataShow *pCfg = (TTaskDataShow *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint32 dwSTime,dwETime;
	
	dwSTime = Time2Sec(&pCfg->dataInfo.wSTime);
	dwETime = Time2Sec(&pCfg->dataInfo.wETime);
	if(!cache_checkIn(0,0x0D,di,dwSTime))
	{
		readRecord(0,dwSTime,dwETime,0x0D,di,2,0);
	}
    mpReadCurvData(0,type,&pCfg->dataInfo.wSTime,di,(HPARA)uDataSet);
}
static void OnPaint(HPARA hPara,int nPage)
{
	TWin *pWin = GetActiveWin();
	TTaskDataShow *pCfg = (TTaskDataShow *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint8 nIndx = 0;
	int avg_int_part,avg_frac_part;
	TTime tTime;
	DATA_SET_UNION uDataSet;
	
	SetLineInfo(FONT16,4);
	SetTxtStyle( 0, PS_WIN_LEFT );

	memset(&uDataSet,0,sizeof(DATA_SET_UNION));
	readHisCurvData((HPARA)&uDataSet,0xE1800060,MTP_MINCUR_STAT);
	if (uDataSet.dmst.validflag)
	{
		Sec2Time(uDataSet.dmst.timestamp,&tTime);
		avg_int_part = uDataSet.dmst.avg_point_time / 10;
		avg_frac_part = uDataSet.dmst.avg_point_time % 10;
		
		DF_sprintf(pCfg->Buf[nIndx++],"       任务数据统计");	
		DF_sprintf(pCfg->Buf[nIndx++],"采集时间:%04u-%02u-%02u %02u:%02u",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min);
		DF_sprintf(pCfg->Buf[nIndx++],"本轮用时: %03u 秒",uDataSet.dmst.cycle_duration);
		DF_sprintf(pCfg->Buf[nIndx++],"单点平均用时: %04u.%01u 秒",avg_int_part,avg_frac_part);
		DF_sprintf(pCfg->Buf[nIndx++],"总测量点数: %03u",uDataSet.dmst.total_points);
		DF_sprintf(pCfg->Buf[nIndx++],"有效测量点数: %03u",uDataSet.dmst.valid_points);
	}
	else
	{
		ClearWin();
		DF_sprintf(pCfg->Buf[nIndx++],"       任务数据统计");	
		nIndx++;
		nIndx++;
		DF_sprintf(pCfg->Buf[nIndx++],"        无有效数据");
	}
}

void ViewStats(uint16 Type,TTime STime,TTime ETime)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;
	TTaskDataShow *pCfgPara;
	PARA_WIN_STRUCT *pWinPara;
	uint8 byI;

	if(NULL==pWin)
		return ;

	p=&pWin->iCfg;
	p->fOnPaint = OnPaint;
	pWin->hWinVar = MemAlloc(sizeof(TTaskDataShow) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TTaskDataShow *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	
	pCfgPara->dataInfo.taskType = (CycleType_t)Type;
	memcpy(&pCfgPara->dataInfo.wSTime,&STime,sizeof(TTime));
	memcpy(&pCfgPara->dataInfo.wETime,&ETime,sizeof(TTime));

	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

