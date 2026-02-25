///////////////////////////////////////////////////////////////
//	文 件 名 : MenuEngyMonitor.c 
//	文件功能 : 电能质量信息显示
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static void OnPaint(HPARA hPara,int nPage);
static void OnDestroy(HPARA hPara);
static int nType;
static uint16 wMPNo;
/*extern*/ uint8 byLineShow;
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
static char *IsUI[] = {"电压", "电流"};
typedef struct _TLcdEnergyMonitor{
	char Buf[WS_TXT_SIZE][31];
}TLcdEnergyMonitor;
static void ViewHarmonic(int nPage);//查看谐波数据
static void ViewVolMoni(int nPage);	//查看电压监测
static void ViewVolLmt(int nPage);	//查看电压不平衡
static void ViewCurLmt(int nPage);	//查看电流不平衡
static void ViewMonFac(int nPage);	//查看功率因数区段统计

static void ViewHarmomicMonth(int nPage);
static void ViewHarmomicDAY(int nPage);
static void ViewHarmomicI(int nPage);
static void ViewHarmomicU(int nPage);
extern BOOL mpReadDData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dataid,uint32 *pData);
extern BOOL JC_GetStaData(uint8 byType,uint8 byNo,uint8 *pData);

void ViewEnergyMonitor(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TLcdEnergyMonitor *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
uint8 byI;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	nType = (int)(size_t)hUser;
	p->fOnPaint  = OnPaint;
	p->fOnDestroy = OnDestroy;
	pWin->hWinVar = MemAlloc(sizeof(TLcdEnergyMonitor) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
	{
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	}
	SetWinStruct( p, g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}


void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}

void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;

	wMPNo = 0;
	if(wMPNo == 0xFFFF)
	{
		SetPageMax(1);
		SetTxtStyle( 0, 1|PS_WIN_LEFT );
		DF_sprintf( pCfg->Buf[nIndx++], "" );
		DF_sprintf( pCfg->Buf[nIndx++], "" );
        DF_sprintf( pCfg->Buf[nIndx++], "  无交采计量点" );
		DF_sprintf( pCfg->Buf[nIndx++], "" );
        DF_sprintf( pCfg->Buf[nIndx++], "请添加交采计量点!" );
		DF_sprintf( pCfg->Buf[nIndx++], "" );
		DF_sprintf( pCfg->Buf[nIndx++], "" );
	}
	else
	{
		switch(nType)
		{
		default:
		case ENGY_MON_HARMO:	ViewHarmonic( nPage);	break;
		case ENGY_MON_VOLT:		ViewVolMoni( nPage);	break;
		case ENGY_MON_VOL_LMT:	ViewVolLmt( nPage);		break;
		case ENGY_MON_CUR_LMT:	ViewCurLmt( nPage);		break;
		case ENGY_MON_FAC:		ViewMonFac( nPage);		break;
		}
	}
}

void ViewHarmonic(int nPage)
{
	SetPageMax(53);
	SetTxtStyle( 0, 1|PS_WIN_LEFT );
	if ((nPage>=0)&&(nPage<9))
	{
		ViewHarmomicU(nPage);
	}
	else if ((nPage>=9)&&(nPage<18))
	{
		ViewHarmomicI(nPage%9);
	}
	else if (nPage==18)
	{
		ViewHarmomicDAY(nPage);
	}
	else if (nPage==19)
	{
		ViewHarmomicMonth(nPage);
	}
	else if ((nPage>=20)&&(nPage<50))
	{
		ViewHarmomicDAY(nPage);
	}
	else
	{
		ViewHarmomicMonth(nPage);
	}
}

void ViewVolMoni(int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
char *szU[] = {"","A相","B相","C相"};
uint8 Buf[128];

	SetPageMax(4);
	SetTxtStyle( 0, 1|PS_WIN_LEFT );
	if (mpCSGReadHg(0,(uint32)nPage,Buf))
	{
		DF_sprintf(pCfg->Buf[nIndx++]," %s电压合格率",szU[nPage]);
		DF_sprintf(pCfg->Buf[nIndx++],"监测时间: %02X%02X%02X 分",Buf[2],Buf[1],Buf[0]);
		DF_sprintf(pCfg->Buf[nIndx++],"合 格 率: %02X%02X.%02X%%",Buf[5],Buf[4],Buf[3]);
		DF_sprintf(pCfg->Buf[nIndx++],"超 限 率: %02X%02X.%02X%%",Buf[8],Buf[7],Buf[6]);		
		DF_sprintf(pCfg->Buf[nIndx++],"超 上 限: %02X%02X%02X 分",Buf[11],Buf[10],Buf[9]);
		DF_sprintf(pCfg->Buf[nIndx++],"超 下 限: %02X%02X%02X 分",Buf[14],Buf[13],Buf[12]);
	}
	else
	{
		DF_sprintf(pCfg->Buf[nIndx++]," %s电压合格率",szU[nPage]);
		DF_sprintf(pCfg->Buf[nIndx++],"监测时间: XXXXXX");
		DF_sprintf(pCfg->Buf[nIndx++],"合 格 率: XXXX.XX");
		DF_sprintf(pCfg->Buf[nIndx++],"超 限 率: XXXX.XX");		
		DF_sprintf(pCfg->Buf[nIndx++],"超 上 限: XXXXXX");
		DF_sprintf(pCfg->Buf[nIndx++],"超 下 限: XXXXXX");
	}
}

void ViewVolLmt(int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
TMM Unbal_MM={0};
uint32 dwData = 0;
DATA_SET_UNION dsu;

	SetPageMax(4);
	SetTxtStyle( 0, 1|PS_WIN_LEFT );

	if (nPage == 0)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当日电压不平衡统计");
		JC_GetStaData(0,0xC,(uint8*)&dsu);
		Unbal_MM.dwValue = dsu.dunsta.unbal_vale;
		Sec2Time(dsu.dunsta.starttime,&Unbal_MM.tTime);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
		//TODO
		Unbal_MM.dwValue = 0;
		memset((uint8*)&Unbal_MM.tTime,0,sizeof(Unbal_MM.tTime));

		DF_sprintf(pCfg->Buf[nIndx++],"最小值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最小值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
	}
	else if (nPage ==1)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当日电压不平衡统计");
		DF_sprintf(pCfg->Buf[nIndx++],"  ");
		JC_GetStaData(0,0xC,(uint8*)&dsu);
		DF_sprintf(pCfg->Buf[nIndx++],"平均值:    %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"95%%概率值: %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"越限累计时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"        %d 分",dsu.dunsta.totaltime);
	}
	else if (nPage == 2)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当月电压不平衡统计");
	    JC_GetStaData(1,0xC,(uint8*)&dsu);
		Unbal_MM.dwValue = dsu.dunsta.unbal_vale;
		Sec2Time(dsu.dunsta.starttime,&Unbal_MM.tTime);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
        //TODO
		Unbal_MM.dwValue = 0;
		memset((uint8*)&Unbal_MM.tTime,0,sizeof(Unbal_MM.tTime));
		DF_sprintf(pCfg->Buf[nIndx++],"最小值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最小值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
	}
	else if (nPage ==3)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当月电压不平衡统计");
		DF_sprintf(pCfg->Buf[nIndx++],"  ");
		JC_GetStaData(1,0xC,(uint8*)&dsu);
		DF_sprintf(pCfg->Buf[nIndx++],"平均值:    %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"95%%概率值: %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"越限累计时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"        %d 分",dsu.dunsta.totaltime);
	}
}
void ViewCurLmt(int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
TMM Unbal_MM = {0};
uint32 dwData = 0;
DATA_SET_UNION dsu;
	
	SetPageMax(4);
	SetTxtStyle( 0, 1|PS_WIN_LEFT );

	if (nPage == 0)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当日电流不平衡统计");
		JC_GetStaData(0,0xB,(uint8*)&dsu);
		Unbal_MM.dwValue = dsu.dunsta.unbal_vale;
		Sec2Time(dsu.dunsta.starttime,&Unbal_MM.tTime);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
		//TODO
		Unbal_MM.dwValue = 0;
		memset((uint8*)&Unbal_MM.tTime,0,sizeof(Unbal_MM.tTime));

		DF_sprintf(pCfg->Buf[nIndx++],"最小值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最小值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
	}
	else if (nPage ==1)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当日电流不平衡统计");
		DF_sprintf(pCfg->Buf[nIndx++],"  ");
		JC_GetStaData(0,0xB,(uint8*)&dsu);
		DF_sprintf(pCfg->Buf[nIndx++],"平均值:    %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"95%%概率值: %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"越限累计时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"        %d 分",dsu.dunsta.totaltime);
	}
	else if (nPage == 2)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当月电流不平衡统计");
		JC_GetStaData(1,0xB,(uint8*)&dsu);
		Unbal_MM.dwValue = dsu.dunsta.unbal_vale;
		Sec2Time(dsu.dunsta.starttime,&Unbal_MM.tTime);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最大值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
		//TODO
		Unbal_MM.dwValue = 0;
		memset((uint8*)&Unbal_MM.tTime,0,sizeof(Unbal_MM.tTime));

		DF_sprintf(pCfg->Buf[nIndx++],"最小值:    %d.%02d%%",Unbal_MM.dwValue/100,Unbal_MM.dwValue%100);
		DF_sprintf(pCfg->Buf[nIndx++],"最小值发生时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"   %04d-%02d-%02d %02d:%02d",Unbal_MM.tTime.wYear,Unbal_MM.tTime.Mon,Unbal_MM.tTime.Day
											,Unbal_MM.tTime.Hour,Unbal_MM.tTime.Min);
	}
	else if (nPage ==3)
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 当月电流不平衡统计");
		DF_sprintf(pCfg->Buf[nIndx++],"  ");
		JC_GetStaData(1,0xB,(uint8*)&dsu);
		DF_sprintf(pCfg->Buf[nIndx++],"平均值:    %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"95%%概率值: %d.%02d%%",dwData/100,dwData%100);
		DF_sprintf(pCfg->Buf[nIndx++],"越限累计时间:");
		DF_sprintf(pCfg->Buf[nIndx++],"        %d 分",dsu.dunsta.totaltime);
	}
}
void ViewMonFac(int nPage)
{
    TWin *pWin = GetActiveWin();
    TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt) * sizeof(PARA_WIN_STRUCT));
    
    int nIndx = 0,start,end;
    uint8 byI,statType;
    uint32 dwTime, dwTotal = 0;
    uint8 byTime[33] = {0};
	char *title;
	
    SetPageMax(4);
    SetTxtStyle(0, 1 | PS_WIN_LEFT);
	
    statType = (nPage >= 2) ? 1 : 0; 
    mpCSGReadPF(statType, 0, byTime);
	
    title = (statType == 1) ? "功率因数月区段统计" : "功率因数日区段统计";
    DF_sprintf(pCfg->Buf[nIndx++], title);
	
    if (statType == 1) // 月统计
    {
        dwTotal = (uint32)(Bcd2Bin(byTime[0]) + 
			Bcd2Bin(byTime[1]) * 100 + 
			Bcd2Bin(byTime[2]) * 10000);
    }
    else // 日统计
    {
        dwTotal = (uint32)(Bcd2Bin(byTime[0]) + 
			Bcd2Bin(byTime[1]) * 100);
    }
    DF_sprintf(pCfg->Buf[nIndx++], "检测时间  :%5d分", dwTotal);

    start = (nPage % 2 == 0) ? 0 : 5; 
    end = start + 5;
	
    for (byI = start; byI < end; byI++)
    {
        int timeOffset = (byI + 1) * 3; 
        if (statType == 1) 
        {
            dwTime = (uint32)(Bcd2Bin(byTime[timeOffset]) + 
				Bcd2Bin(byTime[timeOffset + 1]) * 100 + 
				Bcd2Bin(byTime[timeOffset + 2]) * 10000);
        }
        else 
        {
            dwTime = (uint32)(Bcd2Bin(byTime[timeOffset]) + 
				Bcd2Bin(byTime[timeOffset + 1]) * 100);
        }
        DF_sprintf(pCfg->Buf[nIndx++], "区段%02d时间:%5d分", byI + 1, dwTime);
    }
}

void ViewHarmomicU(int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0,nCount;
uint16 Harm;
uint32 dwDI[] = {0x020A0100,0x020A0200,0x020A0300};
const char *UDesc[] = {"Ua", "Ub", "Uc"};
const char *NumDesc[] = {" 总 :"," "," 二 :"," 三 :"," 四 :"," 五 :"," 六 :"," 七 :"," 八 :"," 九 :"," 十 :",
						 "十一:","十二:","十三:","十四:","十五:","十六:","十七:","十八:","十九:","二十:","二一:"};

	if((nPage%3) == 0)
	{
		DF_sprintf(pCfg->Buf[nIndx++],"  谐波含有率 %s(%%)",UDesc[nPage/3]);   
		for (nCount=0;nCount<8;nCount++)
		{
			if (nCount == 1)
				continue;
			if (mpReadXB(wMPNo,(uint32)(dwDI[nPage/3]+nCount),&Harm))
				DF_sprintf(pCfg->Buf[nIndx++],"   %s %02u.%02u",NumDesc[nCount],Harm/100,Harm%100);
			else
				DF_sprintf(pCfg->Buf[nIndx++],"   %s XX.XX",NumDesc[nCount]);
		}
	}
	else if ((nPage%3) == 1)
	{
		for (nCount=8;nCount<16;nCount++)
		{
			if (mpReadXB(wMPNo,(uint32)(dwDI[nPage/3]+nCount),&Harm))
				DF_sprintf(pCfg->Buf[nIndx++],"   %s %02u.%02u",NumDesc[nCount],Harm/100,Harm%100);
			else
				DF_sprintf(pCfg->Buf[nIndx++],"   %s XX.XX",NumDesc[nCount]);
		}
	}
	else if((nPage%3) == 2)
	{
		for (nCount=16;nCount<=21;nCount++)
		{
			if (mpReadXB(wMPNo,(uint32)(dwDI[nPage/3]+nCount),&Harm))
				DF_sprintf(pCfg->Buf[nIndx++],"   %s %02u.%02u",NumDesc[nCount],Harm/100,Harm%100);
			else
				DF_sprintf(pCfg->Buf[nIndx++],"   %s XX.XX",NumDesc[nCount],Harm/100,Harm%100);
		}
	}
}

void ViewHarmomicI(int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0,nCount;
uint16 Harm;
uint32 dwDI[] = {0x020B0100,0x020B0200,0x020B0300};
const char *IDesc[] = {"Ia", "Ib", "Ic"};
const char *NumDesc[] = {" 总 :"," "," 二 :"," 三 :"," 四 :"," 五 :"," 六 :"," 七 :"," 八 :"," 九 :"," 十 :",
						 "十一:","十二:","十三:","十四:","十五:","十六:","十七:","十八:","十九:","二十:","二一:"};
	
	if((nPage%3) == 0)
	{
		DF_sprintf(pCfg->Buf[nIndx++],"  谐波含有率 %s(%%)",IDesc[nPage/3]);   
		for (nCount=0;nCount<8;nCount++)
		{
			if (nCount == 1)
				continue;

			if (mpReadXB(wMPNo,(uint32)(dwDI[nPage/3]+nCount),&Harm))
				DF_sprintf(pCfg->Buf[nIndx++],"   %s %02u.%02u",NumDesc[nCount],Harm/100,Harm%100);
			else
				DF_sprintf(pCfg->Buf[nIndx++],"   %s XX.XX",NumDesc[nCount]);
		}
	}
	else if ((nPage%3) == 1)
	{
		for (nCount=8;nCount<16;nCount++)
		{
			if (mpReadXB(wMPNo,(uint32)(dwDI[nPage/3]+nCount),&Harm))
				DF_sprintf(pCfg->Buf[nIndx++],"   %s %02u.%02u",NumDesc[nCount],Harm/100,Harm%100);
			else
				DF_sprintf(pCfg->Buf[nIndx++],"   %s XX.XX",NumDesc[nCount]);
		}
	}
	else if((nPage%3) == 2)
	{
		for (nCount=16;nCount<=21;nCount++)
		{
			if (mpReadXB(wMPNo,(uint32)(dwDI[nPage/3]+nCount),&Harm))
				DF_sprintf(pCfg->Buf[nIndx++],"   %s %02u.%02u",NumDesc[nCount],Harm/100,Harm%100);
			else
				DF_sprintf(pCfg->Buf[nIndx++],"   %s XX.XX",NumDesc[nCount]);
		}
	}
}
/************************************************************************/
/* 查看当日谐波统计                                                     */
/************************************************************************/
#define DAYHARINDEX										18
void ViewHarmomicDAY(int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0,w;
//int32 DayXB;
TTime Time;
uint32 dwTime;
//TMM2 DayXBData;

	if (DAYHARINDEX == nPage)
	{
		DF_sprintf(pCfg->Buf[nIndx++],"  当日谐波统计(%%)");
	}
	else
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 上%02d日谐波统计(%%)",nPage-(DAYHARINDEX+1));
	}
	for (w=0;w<6;w++)
	{	
		if(DAYHARINDEX == nPage)
		{
//			if(mpReadDMXB(wMPNo,0,(uint32)w,&DayXB))
//				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:%d.%02d",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]),(DayXB/100),(DayXB%100));//ascii 65 == A
//			else
				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:_.__",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]));
		}
		else
		{
			GetTime(&Time);
			dwTime = Time2Min(&Time)/1440*1440 ;
			Min2Time((uint32)(dwTime- (nPage-(DAYHARINDEX+1))*1440),&Time);
// 			if(mpReadDData(wMPNo,MTP_XBMM,&Time,(uint32)w,&DayXBData))
// 				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:%d.%02d",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]),(DayXBData.dwVal/100),(DayXBData.dwVal%100));
// 			else
// 				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:_.__",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]));
		}
	}
}
#define MONHARINDEX						19
void ViewHarmomicMonth(int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEnergyMonitor *pCfg = (TLcdEnergyMonitor *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0,w,y;
int32 DayXB;
TTime Time;
//TMM2 DayXBData;

	if (nPage == 19)
	{
		DF_sprintf(pCfg->Buf[nIndx++],"  当月谐波统计(%%)");
	}
	else
	{
		DF_sprintf(pCfg->Buf[nIndx++]," 上%02d月谐波统计",nPage-49);
	}
	for (w=0;w<6;w++)
	{	
		if(nPage == 18)
		{
			if(mpReadDMXB(wMPNo,1,(uint32)w,&DayXB))
				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:%d.%02d",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]),(DayXB/100),(DayXB%100));//ascii 65 == A
			else
				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:_.__",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]));
		}
		else
		{
			GetTime(&Time);
			for(y=0;y<(nPage-49);y++)
			{
				if(Time.Mon == 1)
				{
					Time.Mon = 12;
					Time.wYear--;
				}
				else
					Time.Mon --;
			}
// 			if(mpReadMData(wMPNo,MTP_XBMM,&Time,(uint32)w,&DayXBData))
// 				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:%d.%02d",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]),(DayXBData.dwVal/100),(DayXBData.dwVal%100));
// 			else
// 				DF_sprintf(pCfg->Buf[nIndx++],"%c相%s谐波:_.__",(w<3?(65+w):(62+w)),(w<3?IsUI[1]:IsUI[0]));
		}
	}
}
