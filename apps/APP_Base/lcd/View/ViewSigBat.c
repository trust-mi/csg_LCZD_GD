///////////////////////////////////////////////////////////////
//	文 件 名 : ViewSigBat.c
//	文件功能 : 查看信号强度以及电池状态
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
void SigBatMenu(HPARA hPara);
void ViewSigBatMenu(HPARA hUser);
void ViewBackupBat();
void ViewClockBat();
void ViewSignalStr();
void Onpaint(HPARA hPara,int nPage);
static int nFuncType;
static uint8 batCount=0;

typedef struct _TLcdSigBat{
	char Buf[WS_TXT_SIZE][31];
}TLcdSigBat;

const WIN_STRUCT g_wsSigBat[]=
{
	{CT_FIXED_MENU, 0,0,0, "备用电池状态",	NULL, ViewSigBatMenu, NULL, 0},
	{CT_FIXED_MENU, 2,0,0, "时钟电池状态",  NULL, ViewSigBatMenu, NULL, 1},
	{CT_FIXED_MENU, 4,0,0, "信号强度",		NULL, ViewSigBatMenu, NULL, 2},
};
//////////////////////////////////////////////////////////////////////////
//	函 数 名 : SigBatMenu
//	函数功能 : 信号强度及电池状态菜单
//	处理过程 :
//	备    注 : 
//	作    者 : 
//	时    间 : 2021年 3 月 29 日
//	返 回 值 : void
//	参数说明 : HPARA hPara
//////////////////////////////////////////////////////////////////////////
void SigBatMenu(HPARA hPara)
{
TWin *pWin;
TDCCfg *p;
	
	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p=&pWin->iCfg;

	SetWinStruct(p, g_wsSigBat, ArraySize(g_wsSigBat), 1);
	SetLineInfoEx(FONT16, 4, p );
	WinOnActive(pWin);
}

void ViewSigBatMenu(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TLcdSigBat *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	nFuncType = (int)(size_t)hUser;
	p->fOnPaint = Onpaint;
	p->fOnTimeOut = StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TLcdSigBat) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdSigBat *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
	{
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	}
	if(nFuncType == 0)
		batCount = 0;
	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

void Onpaint(HPARA hPara,int nPage)
{
	switch (nFuncType)
	{
	case 0: ViewBackupBat();	
		break;
	case 1: ViewClockBat();		
		break;
	case 2: ViewSignalStr();	
		break;
	default:
		break;
	}
}

void ViewBackupBat()
{
TWin *pWin = GetActiveWin();
TLcdSigBat *pCfg = (TLcdSigBat *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
TCapNow nowInfo;
TCapSta batSta;
	
	SetTxtStyle(0,PS_WIN_LEFT);	
	
	if(module_getData(5,1,(HPARA)&nowInfo))
	{
		batCount=0;
		DF_sprintf(pCfg->Buf[nIndx++],"       备用电池状态");	
		DF_sprintf(pCfg->Buf[nIndx++],"电池容量: %03u mAh",nowInfo.capacity);
		DF_sprintf(pCfg->Buf[nIndx++],"电池电量: %03u %%",nowInfo.power);
		DF_sprintf(pCfg->Buf[nIndx++],"电池电压: %01u.%u V",nowInfo.voltage/10,nowInfo.voltage%10);
		DF_sprintf(pCfg->Buf[nIndx++],"电池电流: %u mA",nowInfo.current);
		DF_sprintf(pCfg->Buf[nIndx++],"电池温度: %02u",nowInfo.temper);
		switch(nowInfo.status)
		{
		case 0: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 待机状态"); 
			break;
		case 1: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 恒流充电"); 
			break;
		case 2: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 恒压充电"); 
			break;
		case 3: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 涓流充电"); 
			break;
		case 4: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 正常供电"); 
			break;
		case 5: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 涓流放点"); 
			break;
		case 6: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 维护放电"); 
			break;
		default: 
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 未知状态"); 
			break;
		}
		memset(&batSta,0,sizeof(batSta));
		module_getData(5,2,(HPARA)&batSta);
		DF_sprintf(pCfg->Buf[nIndx++],"健康状态: %s",batSta.word == 0?"正常":"异常");
	}
	else
	{
		if(++batCount>3)
		{
			ClearWin();
			DF_sprintf(pCfg->Buf[nIndx++],"       备用电池状态");	
			nIndx++;
			
			nIndx ++;
			DF_sprintf(pCfg->Buf[nIndx++],"电池状态: 电池未插入");
		}
	}
}

void ViewClockBat()
{
TWin *pWin = GetActiveWin();
TLcdSigBat *pCfg = (TLcdSigBat *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
uint32 dwTmp;
	
	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndx++],"    时钟电池状态");
	nIndx++;

	if (sys_ReadAI(2,&dwTmp))
	{
		DF_sprintf(pCfg->Buf[nIndx++],"电池电压:%u.%02u V",dwTmp/100,dwTmp%100);
		if ((dwTmp < 300) || ((gVars.bySysStatus & BIT0) && (dwTmp < 330)))
		{
			 DF_sprintf(pCfg->Buf[nIndx++],"电池状态:异常");
		}
		else
		{
			 DF_sprintf(pCfg->Buf[nIndx++],"电池状态:正常");
		}	
	}
	else
		DF_sprintf(pCfg->Buf[nIndx++],"电池异常");		
}

void ViewSignalStr()
{
TWin *pWin = GetActiveWin();
TLcdSigBat *pCfg = (TLcdSigBat *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
uint8 signal;

	SetTxtStyle(0,PS_WIN_LEFT);	
	DF_sprintf(pCfg->Buf[nIndx++],"      信号强度");
	nIndx++;
	if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),2,(HPARA)&signal,sizeof(uint8)))
		signal = 0;
	DF_sprintf(pCfg->Buf[nIndx++],"信号强度: %u asu",signal);
	DF_sprintf(pCfg->Buf[nIndx++],"信号强度: %d dBm",2*signal-113);
}
