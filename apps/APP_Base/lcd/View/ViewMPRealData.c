///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMPRealData.c
//	文件功能 : 实时数据显示
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include <math.h>
#include "csgFunc.h"
extern uint16 g_LCDMPNo;
extern void OnCycleKey(HPARA hPara,uint32 dwkey);
static uint32 dwMPType;
static const char *UDesc[] = {"Ua", "Ub", "Uc"};
static const char *IDesc[] = {"Ia", "Ib", "Ic"};
static const char *ABCDesc[] = {"总", " A", " B", " C"};
static const char *FVDec[] = {"总","尖","峰","平","谷"};
static void DispU();
static void DispI();
static void DisFrequency();
static void DispImpActive();
static void DispExpActive();
static void DispImpReactive();
static void DispExpReactive();
static void DispActPower();
static void DispReactPower();
static void DispPowerFac();
static void DispQuad1();
static void DispQuad2();
static void DispQuad3();
static void DispQuad4();
static void MonthDemand();
static void MonthDemand1();
static void MonthDemand2();
static void MonthDemand3();
static void DispURect();
static void DispIRect();
extern BOOL mpReadCJTime(uint16 wMPNo,uint32 dwNo,uint32 *pdwTime);
static void OnConDataPaint(HPARA hPara,int nPage);//单相表
//负控
static void OnDestroy(HPARA hPara);
extern uint8 byLineShow;
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
typedef struct _TLcdRealData{
	char Buf[WS_TXT_SIZE][31];
}TLcdRealData;
///////////////////////////////////////////////////////////////
void MeterRealData(void)
{
TWin *pWin=WinOpenOnDesk();
TLcdRealData *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;
CSG_METER_T *p_mp=pGetMeter(g_LCDMPNo);

	dwMPType = 0;
	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	if(g_LCDMPNo == 0)
		dwMPType = 2;
	else if(csg_mp_IsValid(g_LCDMPNo))
		dwMPType = p_mp->cfg.basic.usertype;
	p->fOnPaint  = OnConDataPaint;
// 	p->fOnPaint  = OnLCTRealPaint;
	pWin->hWinVar = MemAlloc(sizeof(TLcdRealData) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
	{
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	}
//	p->hObj = (HPARA)g_LCDMPNo;
	p->fOnDestroy = OnDestroy;
//	p->fOnKey = OnCycleKey;
//	p->fOnTimeOut	= StdTimeOut;

	SetWinStruct(p, g_wsTxt, WS_TXT_SIZE, 1/*16|MASK_PAGE_SHOW*/);
	WinOnActive(pWin);
}

void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}

void OnConDataPaint(HPARA hPara,int nPage)
{
	TWin *pWin = GetActiveWin();
	TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nInd = 0;
	uint32 dwValue=0;
	char szLAddr[17]={0};
	uint32 dwCityCode=0,dwFKAddr=0;

	memset(szLAddr,0,sizeof(szLAddr));
	if(csg_mp_IsValid(g_LCDMPNo))
		dwValue = 1;
	else if((g_LCDMPNo == 0)
#if(APP_SEL != APP_FK)
		||(g_LCDMPNo == 2000)
#endif
		)
		dwValue = 1;
	if(dwValue == 0)
	{
		SetPageMax(1);
		DF_sprintf( pCfg->Buf[nInd++], " " );
		DF_sprintf( pCfg->Buf[nInd++], " " );
        DF_sprintf( pCfg->Buf[nInd++], "   实时数据 " );
		DF_sprintf( pCfg->Buf[nInd++], " " );
        DF_sprintf( pCfg->Buf[nInd++], "该计量点无效!" );
		DF_sprintf( pCfg->Buf[nInd++], " " );
		DF_sprintf( pCfg->Buf[nInd++], " " );
		return;
	}
	sys_TerminalAddrRead(&dwCityCode,&dwFKAddr);
	byLineShow = 0;
	DF_sprintf( szLAddr, "%06x-%06x" ,dwCityCode,dwFKAddr);
	if (dwMPType == 0)
	{
		SetPageMax(14);
		switch(nPage)
		{
		case 0:	DispImpActive();	break;
		case 1:	DispExpActive();	break;
		case 2:	DispU();			break;
		case 3:	DispI();			break;
		case 4:	DispActPower();		break;
		case 5:	DispReactPower();	break;
		case 6:	DispPowerFac();		break;
		case 7:	DisFrequency();     break;
		case 8: DispURect();        break;
		case 9: DispIRect();        break;
		case 10: MonthDemand();     break;
		case 11: MonthDemand1();    break;
		case 12: MonthDemand2();    break;
		case 13: MonthDemand3();    break;
		default:	return;			break;
		}
	}
	else if (dwMPType == 1)
	{
		SetPageMax(20);
		switch(nPage)
		{
		case 0:    DispImpActive();    break;
		case 1:    DispImpReactive();  break;
		case 2:    DispExpActive();    break;
		case 3:    DispExpReactive();  break;
		case 4:    MonthDemand();      break;
		case 5:    MonthDemand1();     break;
		case 6:    MonthDemand2();     break;
		case 7:    MonthDemand3();     break;
		case 8:    DispQuad1();        break;
		case 9:    DispQuad2();        break;
		case 10:   DispQuad3();        break;
		case 11:   DispQuad4();        break;
		case 12:   DispU();            break;
		case 13:   DispI();            break;
		case 14:   DispActPower();     break;
		case 15:   DispReactPower();   break;
		case 16:   DispPowerFac();     break;
		case 17:   DisFrequency();     break;
		case 18:   DispURect();        break;
		case 19:   DispIRect();        break;
		}
	}
	else
	{
		SetPageMax(16);
		switch(nPage)
		{
		case 0:	DispImpActive();	break;
		case 1:	DispImpReactive();	break;
		case 2:	DispExpActive();	break;
		case 3:	DispExpReactive();	break;
		case 4:	DispU();			break;
		case 5:	DispI();			break;
		case 6:	DispActPower();		break;
		case 7:	DispReactPower();	break;
		case 8:	DispPowerFac();		break;
		case 9: DisFrequency();		break;
		case 10: DispURect();		break;
		case 11: DispIRect();		break;
		case 12: MonthDemand();     break;
		case 13: MonthDemand1();    break;
		case 14: MonthDemand2();    break;
		case 15: MonthDemand3();    break;
		}
	}
}

/************************************************************************/
/* 负荷管理终端                                                         */
/************************************************************************/
//计量点参数
void DispPara(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex=0;
const char *MPValid[] = {"无效","有效"};
const char *MPProp[] = {"485表","模拟量","脉冲量","计算值","交流采样"};
const char *MPRule[] = {"97规约","07规约","广东97规约","广东07规约","威胜规约","兰吉尔B表","兰吉尔D表","EDMI表规约"};
const char *MPChk[] = {"1位","1.5位","2位"};
uint16 wMPNo = g_LCDMPNo;
uint32 dwValue[7]={0};
CSG_METER_T *p_mp=pGetMeter(wMPNo);
uint8 addr[6]={0};

	SetLineInfo( FONT16, 0 );
	SetTxtStyle( 0, PS_WIN_LEFT );
    if(p_mp->cfg.basic.nvalid)
		dwValue[0] = 1;
	else
		dwValue[0] = 0;
	DF_sprintf(pCfg->Buf[nIndex++], "状  态: %s",MPValid[dwValue[0]]);
	dwValue[1] = p_mp->cfg.basic.ncategory ? p_mp->cfg.basic.ncategory : 1;
	memcpy(addr,p_mp->cfg.basic.addr.szaddr,6);
	DF_sprintf(pCfg->Buf[nIndex++], "性  质: %s",MPProp[dwValue[1]-1]);
	DF_sprintf(pCfg->Buf[nIndex++], "表地址: %02x%02x%02x%02x%02x%02x",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
	if((dwValue[1] == 5)
		||(dwValue[1] == 6))
	{//交采
		DF_sprintf(pCfg->Buf[nIndex++], "规约号: ");
		DF_sprintf(pCfg->Buf[nIndex++], "端口号: ");
		DF_sprintf(pCfg->Buf[nIndex++], "波特率: ");
		DF_sprintf(pCfg->Buf[nIndex++], "校验位: ");
	}
	else
	{
		dwValue[4] = p_mp->cfg.basic.protocol;
		dwValue[5] = p_mp->cfg.basic.nport;
		dwValue[6] = p_mp->cfg.basic.compara.byBuadRate;
		DF_sprintf(pCfg->Buf[nIndex++], "规约号: %s",MPRule[dwValue[4]]);
		DF_sprintf(pCfg->Buf[nIndex++], "端口号: RS485_%d",dwValue[5]+1);
		DF_sprintf(pCfg->Buf[nIndex++], "波特率: %d",dwValue[6]*300);
		DF_sprintf(pCfg->Buf[nIndex++], "校验位: %s",MPChk[p_mp->cfg.basic.compara.bySS]);
	}
}
//显示电压
void DispU(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 AI;
	SetLineInfo(FONT16,6);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "      电压 (V)" );
	for ( w=0; w<3; ++w )
	{
		if(mpReadAI(wMPNo,w ,&AI))
		{
			//if (!IsACSupply())
				//AI = 0;
			DF_sprintf(pCfg->Buf[nInd++],"    %s:   %3d.%d", UDesc[w], AI/10,AI%10);
		}
		else
			DF_sprintf( pCfg->Buf[nInd++],"    %s:   ---.-", UDesc[w] );
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//显示电流
void DispI(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 AI;
	SetLineInfo(FONT16,6);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "      电流 (A)" );
	for ( w=0; w<3; ++w )
	{
		if(mpReadAI(wMPNo,w+3 ,&AI))
		{
			//if (!IsACSupply())
				//AI = 0;
			if(AI < 0)
			{
				AI	= 0-AI;
				DF_sprintf(pCfg->Buf[nInd++],"    %s: -%3d.%03d",IDesc[w],AI/1000,AI%1000);
			}
			else
			{
				if(AI > 800000)
					AI	= AI-800000;
				DF_sprintf(pCfg->Buf[nInd++],"    %s:  %3d.%03d",IDesc[w],AI/1000,AI%1000);
			}
		}
		else
			DF_sprintf( pCfg->Buf[nInd++],"    %s:  ---.---",IDesc[w] );
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
void DisFrequency(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 AI;
	SetLineInfo(FONT16,6);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "      频率 (Hz)" );
	DF_sprintf( pCfg->Buf[nInd++], " " );
	if(mpReadAI(wMPNo,29 ,&AI))
	{
		//if (!IsACSupply())
			//AI = 0;
		DF_sprintf(pCfg->Buf[nInd++],"       %2d.%02d",AI/100,AI%100);
	}
	else
		DF_sprintf( pCfg->Buf[nInd++],"       ---.---" );
	DF_sprintf( pCfg->Buf[nInd++], " " );
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}


//正向有功
void DispImpActive(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
char szTmp[10];
BOOL bRc = FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "正向有功电能示值 kWh" );
	for(w=0;w<5;w++)
	{
		snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		bRc = mpReadCI(wMPNo,w,&dwValue);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
	}

	if (mpReadCJTime(wMPNo,0,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//反向有功
void DispExpActive(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
char szTmp[10];
BOOL bRc = FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "反向有功电能示值 kWh" );
	for(w=0;w<5;w++)
	{
		snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		bRc = mpReadCI(wMPNo,w+5,&dwValue);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
	}
	if (mpReadCJTime(wMPNo,1,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}

//正向无功
void DispImpReactive(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 lData;
char szTmp[10];
BOOL bRc = FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "正向无功电能示值kvarh" );
	for(w=0;w<5;w++)
	{
		bRc = mpReadCI(wMPNo,w+10,&dwValue);
		lData = (int32)dwValue;
		if (lData < 0)
		{
			snprintf(szTmp,sizeof(szTmp),"    %s: -",FVDec[w]);
			lData = (int32)(0-lData);
		}
		else
			snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)lData,2,LCD_DD_POINT,bRc);
	}
	if (mpReadCJTime(wMPNo,2,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}

//反向无功
void DispExpReactive(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 lData;
char szTmp[10];
BOOL bRc = FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++],"反向无功电能示值kvarh");
	for(w=0;w<5;w++)
	{
		bRc = mpReadCI(wMPNo,w+15,&dwValue);
		lData = (int32)dwValue;
		if (lData < 0)
		{
			snprintf(szTmp,sizeof(szTmp),"    %s: -",FVDec[w]);
			lData = (int32)(0-lData);
		}
		else
			snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)lData,2,LCD_DD_POINT,bRc);
	}
	if (mpReadCJTime(wMPNo,3,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//有功功率
void DispActPower(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 AI;
	SetLineInfo(FONT16,3);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "    有功功率 (kW)" );
	for ( w=0; w<4; ++w )
	{
		if(mpReadAI(wMPNo,w+6 ,&AI))
		{
			//if (!IsACSupply())
				//AI = 0;
			if(AI < 0)
			{
				AI = 0-AI;
				DF_sprintf(pCfg->Buf[nInd++],"    %s:-%2d.%04d", ABCDesc[w], AI/10000,AI%10000);
			}
			else
			{
				if(AI > 800000)
					AI	= AI-800000;
				DF_sprintf(pCfg->Buf[nInd++],"    %s: %2d.%04d", ABCDesc[w], AI/10000,AI%10000);
			}
		}
		else
			DF_sprintf(pCfg->Buf[nInd++],"    %s: --.----", ABCDesc[w]);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );

}

//无功功率
void DispReactPower(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 AI;
	SetLineInfo(FONT16,3);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "    无功功率 (kvar)" );
	for ( w=0; w<4; ++w )
	{
		if(mpReadAI(wMPNo,w+10 ,&AI))
		{
			//if (!IsACSupply())
				//AI = 0;
			if(AI < 0)
			{
				AI = 0-AI;
				DF_sprintf(pCfg->Buf[nInd++],"    %s:-%2d.%04d", ABCDesc[w],AI/10000,AI%10000);
			}
			else
			{
				if(AI > 800000)
					AI	= AI-800000;
				DF_sprintf(pCfg->Buf[nInd++],"    %s: %2d.%04d", ABCDesc[w],AI/10000,AI%10000);
			}
		}
	else
		DF_sprintf(pCfg->Buf[nInd++],"    %s: --.----", ABCDesc[w]);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}

//功率因数
void DispPowerFac(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
int32 AI;
	SetLineInfo(FONT16,3);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "      功率因数" );
	for ( w=0; w<4; ++w )
	{
		if(mpReadAI(wMPNo,w+14 ,&AI))
		{
			//if (!IsACSupply())
				//AI = 0;
			if(AI < 0)
			{
				AI = 0-AI;
				DF_sprintf(pCfg->Buf[nInd++],"    %s: -%d.%03d",ABCDesc[w], (AI)/1000,(AI)%1000);
			}
			else
				DF_sprintf(pCfg->Buf[nInd++],"    %s:  %d.%03d",ABCDesc[w], (AI)/1000,(AI)%1000);
		}
		else
			DF_sprintf(pCfg->Buf[nInd++],"    %s:  ---.---", ABCDesc[w]);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//一象限无功
void DispQuad1(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
char szTmp[10];
BOOL bRc=FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++],"  一象限无功 kvarh");
	for(w=0;w<5;w++)
	{
		snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		bRc = mpReadCI(wMPNo,w+20,&dwValue);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//二象限无功
void DispQuad2(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
char szTmp[10];
BOOL bRc=FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++],"  二象限无功 kvarh");
	for(w=0;w<5;w++)
	{
		snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		bRc = mpReadCI(wMPNo,w+25,&dwValue);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//三象限无功
void DispQuad3(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
char szTmp[10];
BOOL bRc=FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++],"  三象限无功 kvarh");
	for(w=0;w<5;w++)
	{
		snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		bRc = mpReadCI(wMPNo,w+30,&dwValue);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//四象限无功
void DispQuad4(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwValue=0,dwTime=0;
uint16 wMPNo = g_LCDMPNo;
TTime time;
char szTmp[10];
BOOL bRc=FALSE;

	SetLineInfo(FONT16,1);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++],"  四象限无功 kvarh");
	for(w=0;w<5;w++)
	{
		snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
		bRc = mpReadCI(wMPNo,w+35,&dwValue);
		show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}

void MonthDemand(void)
{
	TWin *pWin = GetActiveWin();
	TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nInd=0,w;
	uint32 dwTime=0;
	TTime time;
	uint16 wMPNo = g_LCDMPNo;
	TXL xl={0};
	char szTmp[10];
	BOOL bRc=FALSE;

	SetLineInfo(FONT16,1);
	DF_sprintf( pCfg->Buf[nInd++], "月正有最大需量 (kW)" );
	for ( w=0; w<5; ++w )
	{
		snprintf(szTmp,sizeof(szTmp),"%s:",FVDec[w]);
		bRc = mpReadXL(wMPNo,w,&xl);
		show_xlInfo(pCfg->Buf[nInd++],31,szTmp,xl.dwValue,xl.Time,bRc);
	}
	if (mpReadCJTime(wMPNo,4,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}

void MonthDemand1(void)
{
	TWin *pWin = GetActiveWin();
	TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nInd=0,w;
	uint32 dwTime=0;
	TTime time;
	uint16 wMPNo = g_LCDMPNo;
	TXL xl={0};
	char szTmp[10];
	BOOL bRc=FALSE;
	
	SetLineInfo(FONT16,1);
	DF_sprintf( pCfg->Buf[nInd++], "月反有最大需量 (kW)" );
	for ( w=5; w<10; ++w )
	{
		snprintf(szTmp,sizeof(szTmp),"%s:",FVDec[w-5]);
		bRc = mpReadXL(wMPNo,w,&xl);
		show_xlInfo(pCfg->Buf[nInd++],31,szTmp,xl.dwValue,xl.Time,bRc);;
	}
	if (mpReadCJTime(wMPNo,5,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}

void MonthDemand2(void)
{
	TWin *pWin = GetActiveWin();
	TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nInd=0,w;
	uint32 dwTime=0;
	TTime time;
	uint16 wMPNo = g_LCDMPNo;
	TXL xl={0};
	char szTmp[10];
	BOOL bRc=FALSE;

	SetLineInfo(FONT16,1);
	DF_sprintf( pCfg->Buf[nInd++], "月无功1最大需量 (kW)" );
	for ( w=10; w<11; ++w )
	{
		snprintf(szTmp,sizeof(szTmp),"%s:","总");
		bRc = mpReadXL(wMPNo,w,&xl);
		show_xlInfo(pCfg->Buf[nInd++],31,szTmp,xl.dwValue,xl.Time,bRc);;
	}
	if (mpReadCJTime(wMPNo,6,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}

void MonthDemand3(void)
{
	TWin *pWin = GetActiveWin();
	TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nInd=0,w;
	uint32 dwTime=0;
	TTime time;
	uint16 wMPNo = g_LCDMPNo;
	TXL xl={0};
	char szTmp[10];
	BOOL bRc=FALSE;

	SetLineInfo(FONT16,1);
	DF_sprintf( pCfg->Buf[nInd++], "月无功2最大需量 (kW)" );
	for ( w=15; w<16; ++w )
	{
		snprintf(szTmp,sizeof(szTmp),"%s:","总");
		bRc = mpReadXL(wMPNo,w,&xl);
		show_xlInfo(pCfg->Buf[nInd++],31,szTmp,xl.dwValue,xl.Time,bRc);
	}
	if (mpReadCJTime(wMPNo,7,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//电压相位角
void DispURect(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
int32 AI;
TTime time;
	SetLineInfo(FONT16,6);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "    电压相位角" );
	for ( w=1; w<4; ++w )
	{
		if(mpReadAI(wMPNo,w+18 ,&AI))
		{
			//if (!IsACSupply())
				//AI = 0;
			if(AI < 0)
			{
				AI = 0-AI;
				DF_sprintf(pCfg->Buf[nInd++],"    %s:-%3d.%d", ABCDesc[w], AI/10,AI%10);
			}
			else
			{
				if(AI > 800000)
					AI	= AI-800000;
				DF_sprintf(pCfg->Buf[nInd++],"    %s: %3d.%d", ABCDesc[w], AI/10,AI%10);
			}
		}
		else
			DF_sprintf(pCfg->Buf[nInd++],"    %s: ---.-", ABCDesc[w]);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
//电流相位角
void DispIRect(void)
{
TWin *pWin = GetActiveWin();
TLcdRealData *pCfg = (TLcdRealData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0,w;
uint32 dwTime=0;
uint16 wMPNo = g_LCDMPNo;
int32 AI;
TTime time;
	SetLineInfo(FONT16,6);
	SetTxtStyle( 0, PS_WIN_LEFT );
	DF_sprintf( pCfg->Buf[nInd++], "    电流相位角" );
	for ( w=1; w<4; ++w )
	{
		if(mpReadAI(wMPNo,w+21 ,&AI))
		{
			//if (!IsACSupply())
				//AI = 0;
			if(AI < 0)
			{
				AI = 0-AI;
				DF_sprintf(pCfg->Buf[nInd++],"    %s:-%3d.%d", ABCDesc[w],AI/10,AI%10);
			}
			else
			{
				if(AI > 800000)
					AI	= AI-800000;
				DF_sprintf(pCfg->Buf[nInd++],"    %s: %3d.%d", ABCDesc[w],AI/10,AI%10);
			}
		}
		else
			DF_sprintf(pCfg->Buf[nInd++],"    %s: ---.-", ABCDesc[w]);
	}
	if (mpReadCJTime(wMPNo,8,&dwTime))
	{
		Sec2Time(dwTime,&time);
		if(dwTime == 0)
			DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
		else
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else
		DF_sprintf( pCfg->Buf[nInd++], "时间xx/xx/xx xx:xx" );
}
