///////////////////////////////////////////////////////////////
//	文 件 名 : SetJLPara.c
//	文件功能 : 设置级联参数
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
//extern BOOL sys_CSGJLCfgRead(uint32 dwFlag,uint32 *pPara);
extern uint32 Ascii2Hex(char *str, int nLen);
static void OnBtnOk(HPARA hObj);
static void OnCreate(HPARA hPara);
//static char JLWait[3],JLCtrl[3],JLCT[5],JLPT[5],JLMaster[13],JLSlave[13],JLAddr[4][13];

typedef struct _TLcdJLPara{
	char JLWait[3];
	char JLCtrl[3];
	char JLCT[5];
	char JLPT[5];
	char JLMaster[13];
	char JLSlave[13];
	char JLAddr[4][13];
}TLcdJLPara;

static const WIN_STRUCT g_wsSJL[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "从终端1", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX|CT_E_FIX,0,8,21, NULL,	NULL, NULL, NULL, 12},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "从终端2", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX|CT_E_FIX,2,8,21, NULL,	NULL, NULL, NULL, 12},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "从终端3", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX|CT_E_FIX,4,8,21, NULL,	NULL, NULL, NULL, 12},	
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "从终端4", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX|CT_E_FIX,6,8,21, NULL,	NULL, NULL, NULL, 12},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "主终端:", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX|CT_E_FIX,8,8,21, NULL,	NULL, NULL, NULL, 12},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "被  抄:", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX|CT_E_FIX,10,8,21, NULL,	NULL, NULL, NULL, 12},
	
	{CT_PAGE,	0,0,0,  NULL,	NULL, NULL, NULL, 0},
	
	{CT_STATIC, 0|PS_ROW_CENT,1,0, "等待超时", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),0,10,16, NULL,	NULL, NULL, NULL, 2},
	{CT_STATIC, 0|PS_ROW_CENT,27,3, "秒", NULL, NULL, NULL, 0},
	
	{CT_STATIC, 2|PS_ROW_CENT,1,0, "控制超时", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),2,10,16, NULL,	NULL, NULL, NULL, 2},
	{CT_STATIC, 2|PS_ROW_CENT,27,3, "秒", NULL, NULL, NULL, 0},
	
	{CT_STATIC, 4|PS_ROW_CENT,1,0, "C T 倍率", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),4,10,16, NULL,	NULL, NULL, NULL, 4},

	{CT_STATIC, 6|PS_ROW_CENT,1,0, "P T 倍率", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),6,10,16, NULL,	NULL, NULL, NULL, 4},
	
	{CT_BTN_OK,	9,PS_WIN_LEFT|6,6, "设置", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	9,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void _SetJLPara(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
TLcdJLPara *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdJLPara) + ArraySize(g_wsSJL)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdJLPara *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSJL)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[1].adwPara[2] = (size_t)(pLcdCfg->JLAddr[0]);
	pWinPara[3].adwPara[2] = (size_t)(pLcdCfg->JLAddr[1]);
	pWinPara[5].adwPara[2] = (size_t)(pLcdCfg->JLAddr[2]);
	pWinPara[7].adwPara[2] = (size_t)(pLcdCfg->JLAddr[3]);
	pWinPara[9].adwPara[2] = (size_t)(pLcdCfg->JLMaster);
	pWinPara[11].adwPara[2] = (size_t)(pLcdCfg->JLSlave);

	pWinPara[14].adwPara[2] = (size_t)(pLcdCfg->JLWait);
	pWinPara[17].adwPara[2] = (size_t)(pLcdCfg->JLCtrl);
	pWinPara[20].adwPara[2] = (size_t)(pLcdCfg->JLCT);
	pWinPara[22].adwPara[2] = (size_t)(pLcdCfg->JLPT);
	
	p=&pWin->iCfg;

	OnCreate(pLcdCfg);

	SetLineInfoEx(FONT16, 4, p );
	SetWinStruct( p, g_wsSJL, ArraySize(g_wsSJL), 3|MASK_PAGE_SHOW );
	WinOnActive(pWin);
}

void SetJLPara(HPARA hUser)
{
	CheckPass(_SetJLPara,0);
}
static void OnCreate(HPARA hPara)
{/*
TSysCfg *pSys=&gSysCfg;
int nNum = 0;
uint32 dwFlag=0xFFFF,dwPara[16]={0};
TLcdJLPara *pLcdCfg = (TLcdJLPara*)hPara;
	
	memset(pLcdCfg->JLWait,0,sizeof(pLcdCfg->JLWait));
	memset(pLcdCfg->JLCtrl,0,sizeof(pLcdCfg->JLCtrl));
	memset(pLcdCfg->JLMaster,0,sizeof(pLcdCfg->JLMaster));
	memset(pLcdCfg->JLSlave,0,sizeof(pLcdCfg->JLSlave));
	memset(pLcdCfg->JLCT,0,sizeof(pLcdCfg->JLCT));
	memset(pLcdCfg->JLPT,0,sizeof(pLcdCfg->JLPT));
	memset(pLcdCfg->JLAddr,0,sizeof(pLcdCfg->JLAddr));
	
//	sys_CSGJLCfgRead(dwFlag,dwPara);
	for (nNum=0;nNum<4;nNum++)
	{
		DF_sprintf(pLcdCfg->JLAddr[nNum],"%06X%06X",dwPara[nNum+6],dwPara[nNum]);
	}

	DF_sprintf(pLcdCfg->JLMaster,"%06X%06X",dwPara[10],dwPara[4]);
	DF_sprintf(pLcdCfg->JLSlave ,"%06X%06X",dwPara[11],dwPara[5]);

	DF_sprintf(pLcdCfg->JLWait,"%02d",dwPara[12]);
	DF_sprintf(pLcdCfg->JLCtrl,"%02d",dwPara[13]);

	dwPara[14] = (dwPara[14]<1)? 1:dwPara[14];
	dwPara[15] = (dwPara[15]<1)? 1:dwPara[15];
	DF_sprintf(pLcdCfg->JLCT,"%04d",dwPara[14]);
	DF_sprintf(pLcdCfg->JLPT,"%04d",dwPara[15]);	*/
}

static void OnBtnOk(HPARA hObj)
{/*
TSysCfg *pSys=&gSysCfg;
int i=0,j=0;
uint32 dwFlag=0xFFFF,dwPara[16]={0};
TWin *pWin=GetActiveWin();
TLcdJLPara *pLcdCfg=(TLcdJLPara *)(((size_t)pWin->hWinVar)+ArraySize(g_wsSJL)*sizeof(PARA_WIN_STRUCT));

	for(i=0;i<4;i++)
	{
		dwPara[i+6]	= Ascii2Hex(&(pLcdCfg->JLAddr[i][0]),6);
		dwPara[i]	= Ascii2Hex(&(pLcdCfg->JLAddr[i][6]),6);
	}

	dwPara[10]	=	Ascii2Hex(&(pLcdCfg->JLMaster[0]),6);
	dwPara[4]	=	Ascii2Hex(&(pLcdCfg->JLMaster[6]),6);
		
	dwPara[11]	=	Ascii2Hex(&(pLcdCfg->JLSlave[0]),6);
	dwPara[5]	=	Ascii2Hex(&(pLcdCfg->JLSlave[6]),6);
	
	dwPara[12]  = a2i(pLcdCfg->JLWait,strlen(pLcdCfg->JLWait));
	if ((dwPara[12]<0) || (dwPara[12]>99))
	{
		dwPara[12] = 20;
	}
	dwPara[13]  = a2i(pLcdCfg->JLCtrl,strlen(pLcdCfg->JLCtrl));
	if ((dwPara[13]<0) || (dwPara[13]>255))
	{
		dwPara[13] = 20;
	}
	dwPara[14]  = a2i(pLcdCfg->JLCT,strlen(pLcdCfg->JLCT));
	dwPara[15]  = a2i(pLcdCfg->JLPT,strlen(pLcdCfg->JLPT));
//	sys_CSGJLCfgWrite(dwFlag,dwPara);*/
}
