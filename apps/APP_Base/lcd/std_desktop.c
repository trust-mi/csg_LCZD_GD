///////////////////////////////////////////////////////////////
//	文 件 名 : std_desktop.c
//	文件功能 : 量测终端界面
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "Sdistributor.h"
#include "module.h"

extern TWin *pWinDeskTop;
extern FV_V fWinFreshTitle;
extern FV_V fWinFreshStaus;
extern TCsgAlm *pGetDispLastAlmInfo(uint16 wNo);
extern BOOL getMsgSta(char *status,uint8 len);
extern uint8 g_LCDAlmFlag;

char szTitle[32];											//标题栏
char szStatus[32]={0};							//主状态栏
static char *szNet[] = {"  ","  ","2G","3G","4G","5G"};
extern BOOL bLocalWriteEnable;
extern uint16 g_LCDMPNo;
extern uint32 dwLastKeyTime;

typedef struct  
{
	uint8	byAlmNo;		//告警编号
	char	szAlmName[32];	//告警名称
}TAlmInfo;

extern BOOL ViewParaMenu(HPARA hUser);
extern BOOL ViewRealMenu(HPARA hUser);
extern void ParaSetMenu(HPARA hUser);
extern void SysManageMenu(HPARA hUser);
extern void EnergyQuality(HPARA hUser);
extern void DeskCycleDisp(void);
#if(APP_SEL == APP_STTU)
extern void SysPdManageMenu(HPARA hUser);
#endif
const WIN_STRUCT g_wsODT2[] =
{
	{CT_FIXED_MENU, 0, 0, 0, "数据查询",			NULL, (FV_H)ViewRealMenu, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "电能质量监测",		NULL, EnergyQuality, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "参数设置与查询",		NULL, (FV_H)ViewParaMenu, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "终端管理与维护",		NULL, ParaSetMenu, NULL, 1},
	{CT_FIXED_MENU, 0, 0, 0, "系统运行参数",		NULL, SysManageMenu, NULL, 10},
#ifdef SOFTWARE_PLAT_EULER
#if(APP_SEL == APP_STTU)
	{CT_FIXED_MENU, 0, 0, 0, "配电物联管理与维护",	NULL, SysPdManageMenu, NULL, 10},
#endif
#endif
};


void FreshStatus(void)
{
	if(!getMsgSta(szStatus,sizeof(szStatus)))
	{
		memset(szStatus,0,sizeof(szStatus));
	}
	else
		printf("msg %s \n",szStatus);
	SetStatus(0,PS_WIN_LEFT,szStatus);
}

static void FreshTitle(void)
{
	static uint8 count = 0;
	TSysData *pSysData = pGetSysData();
	TCsgAlm *pCsgAlm;
	char szBuf[32];
//	TTime tTime;
	uint8 signal,netMode,link;
	
//	GetTime(&tTime);
	
	memset(szTitle,0,sizeof(szTitle));	

	if(link_getData(MDW2(PORT_SERIAL,MW(0,12)),2,(HPARA)&signal,sizeof(uint8)))
	{//信号强度
		strcat(szTitle,"\1q");
		if(signal <= 8)
			strcat(szTitle,"\\|\1q");
		else if(signal <= 11)
			strcat(szTitle,"\\|\1r");
		else if(signal <= 14)
			strcat(szTitle,"\\|\1s");
		else if(signal <= 17)
			strcat(szTitle,"\\|\1t");
		else if (signal <= 31)
			strcat(szTitle,"\\|\1u");
		else
			strcat(szTitle,"\\|\1q");
	}
	else
		strcat(szTitle,"  ");

	//4G在线状态
	if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),0,(HPARA)&link,sizeof(uint8)))
		link = e_dist_chl_offline;
	//网络制式
	if(link_getData(MDW2(PORT_SERIAL,MW(0,12)),1,(HPARA)&netMode,sizeof(uint8)))
	{
		if((netMode >= e_dist_net_nul)&&(netMode <= e_dist_net_5g))
		{
			if((link == e_dist_chl_online)||((count%2)))
				strcat(szTitle,szNet[netMode-e_dist_net_nul]);
			else
				strcat(szTitle,"  ");
		}
		else
			strcat(szTitle," G");
	}
	else
		strcat(szTitle,"  ");
	//以太网在线状态
	if(!link_getData(MDW2(PORT_SERIAL,MW(0,11)),0,(HPARA)&link,sizeof(uint8)))
		link = e_dist_chl_offline;
	if((link == e_dist_chl_online) || (count%2))					//网线已连接但未登录主站，“L”闪烁
		strcat(szTitle,"\5d");											//若已登录“L”常亮
	else
		strcat(szTitle,"  ");


	if(gVars.appWait == 1)
	{	
		pCsgAlm = pGetDispLastAlmInfo(0xFFFF);
		if (pCsgAlm)
		{
			if(count%2)
				strcat(szTitle,"\2x");
			else
			{			
				memset(szBuf,0,sizeof(szBuf));
				DF_sprintf(szBuf,"%02X",pCsgAlm->Head.byAlmNo);					//告警
				strcat(szTitle,szBuf);		
			}
		}
		else
			strcat(szTitle,"  ");
	}
	else
		strcat(szTitle,"  ");

	if (pSysData->Program.byStatus == 0x5A)									//编程键
		strcat(szTitle,"\2i");
	else
		strcat(szTitle,"  ");

	memset(szBuf,0,sizeof(szBuf));
	DF_sprintf(szBuf,"%04u",g_LCDMPNo);									//测量点编号
	strcat(szTitle,szBuf);
	
	strcat(szTitle," ");

	if (IsACSupply())
		strcat(szTitle,"\2a");											//交流电
	else
	{
		uint32 batVol;

		if(!sys_ReadAI(1,&batVol))//电池电压
			batVol = 0;
		if (batVol < BAT_V_LOW)
			strcat(szTitle,"\1v");
		else if (batVol < BAT_V_1)
			strcat(szTitle,"\1w");
		else if (batVol < BAT_V_2)
			strcat(szTitle,"\1x");
		else if (batVol < BAT_V_3)
			strcat(szTitle,"\1y");
		else
			strcat(szTitle,"\1z");
	}
	count++;
	SetTitleEx(0,0,szTitle,pWinDeskTop);
}

static void OnKey(HPARA hPara,uint32 dwKey)
{
 	switch(dwKey)
 	{
 	case KEY_ESC:
 		return;
 	default:
 		DefaultOnKey(hPara, dwKey, FALSE);
 		return;
 	}
}

static void OnTimeOut(HPARA hPara)
{
	if(gVars.appWait == 1)
	{
		if(((uint32)(GetMSecs()-dwLastKeyTime) >= 60000)&&((g_LCDAlmFlag&(BIT0|BIT1)) == 0))
			DeskCycleDisp();
	}
	WinOnPaint();
}

BOOL Open_DeskTop(void)
{
TWin *pWin = WinOpen();
TDCCfg *p;
	//标准界面
	if(NULL == pWin)
		return FALSE;
	pWinDeskTop = pWin;
	p=&pWin->iCfg;
	p->fOnKey	= OnKey;
	p->fOnTimeOut = OnTimeOut;
	pWin->ibTitle = TRUE;
	pWin->ipszTitle = szTitle;
	fWinFreshTitle = FreshTitle;
	fWinFreshStaus = FreshStatus;	

	SetWinStruct( p, g_wsODT2, ArraySize(g_wsODT2), 1 );
	WinOnActive(pWin);
	return TRUE;
}

