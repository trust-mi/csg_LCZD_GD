///////////////////////////////////////////////////////////////
//	文 件 名 : ViewEvent.c 
//	文件功能 : 事件记录
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "SdataCenter.h"
static int	EventType;
static void OnPaint(HPARA hPara,int nPage);
static void OnCreate(HPARA hPara);
static void ViewXlERC(int nPage);
static void ViewProgERC(int nPage);
static void ViewERD3(int nPage);
//static void ViewLosVolERC(int nPhrase,int nPage);
//static void ViewLosCurERC(int nPage);
//static void ViewOutPhrERC(int nPage);
static void ViewPowerCutERC(int nPage);
static void ViewTimingERC(int nPage);
static void ViewAuthErrERC(int nPage);
static void VieNOERC(int nPage);
static void ViewERD13(int nPage);
static void ViewERD18(int nPage);
static uint16 ErcNum = 0;
static char pBuf[2048] = {0};
extern WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint16 csgReadEvent(uint16 wMPNo,uint32 dwDI,TTime *pSTime,TTime *pETime,uint8 *pBuf,uint16 wMaxLen,uint8 *next);
extern uint32 GetEventSize(TCsgEvent *pEvent);
typedef struct _TLcdEventRecord{
	char Buf[WS_TXT_SIZE][31];
	uint16 wNo;
	uint32 dwDI;
	TTime tFTime;
	TTime tTTime;
}TLcdEventRecord;
TCsgEvent tmpEvent;

void ViewEventRecord(uint16 mpno,uint32 di,TTime ftime,TTime ttime)
{
TWin *pWin = WinOpenOnDesk();
TLcdEventRecord *pCfg;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnPaint = OnPaint;
	p->fOnCreate = OnCreate;
	pWin->hWinVar	= MemAlloc(sizeof(TLcdEventRecord)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfg	= (TLcdEventRecord *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara= (PARA_WIN_STRUCT *)pWin->hWinVar;
	pCfg->wNo = mpno;
	pCfg->dwDI = di;
	pCfg->tFTime = ftime;
	pCfg->tTTime = ttime;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfg->Buf[byI];
	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );//1
	WinOnActive(pWin);
}

void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdEventRecord *pCfg = (TLcdEventRecord *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
TCsgEvent *pCsgEvent = (TCsgEvent *)pBuf;

	SetLineInfo(FONT16,0);

	if(ErcNum == 0)
	{
		SetPageMax( 1 );
		VieNOERC(0);
	}
	else
	{
		memset(&tmpEvent,0,sizeof(TCsgEvent));
		if((LLBYTE(pCfg->dwDI) == ERC_PROG) || (LLBYTE(pCfg->dwDI) == ERC_GF_CTL))
		{
			memcpy(&tmpEvent,pBuf+(GetEventSize(pCsgEvent)*(nPage/2)),sizeof(TCsgEvent));
		}
		else
		{
			memcpy(&tmpEvent,pBuf+(GetEventSize(pCsgEvent)*nPage),sizeof(TCsgEvent));
		}
		
		switch(LLBYTE(pCfg->dwDI))
		{
		case ERC_XL_Auto	:	
		case ERC_XL_Man		: ViewXlERC(nPage+1);				break;//03
		case ERC_PROG		: ViewProgERC(nPage+1);				break;//01
		case ERC_POWER_CUT	: ViewPowerCutERC(nPage+1);			break;//0a
		case ERC_TIMING		: ViewTimingERC(nPage+1);				break;//10
		case ERC_AUTH_ERR	: ViewAuthErrERC(nPage+1);				break;//13
		case ERC_LOS_VOL_A	:
		case ERC_LOS_VOL_B	:
		case ERC_LOS_VOL_C	: 
		case ERC_LOS_CUR_A	: 
		case ERC_LOS_CUR_B	: 
		case ERC_LOS_CUR_C	: 
		case ERC_OUT_PHR_A	:
		case ERC_OUT_PHR_B	:
		case ERC_OUT_PHR_C	: 
		case ERC_CLEAR		: 
		case ERC_MP_ON		: 
		case ERC_MP_OPEN	: 
		case ERC_DOOR_CLOSE	: ViewERD3(nPage+1);	break;
		case ERC_GB_TIME    : ViewERD13(nPage+1);	break;
		case ERC_GF_CTL     : ViewERD18(nPage+1);	break;
		default				: SetPageMax(1);VieNOERC(EventType);		break;
		}
	}
}

uint16 readErc()
{
	TWin *pWin = GetActiveWin();
	TLcdEventRecord *pCfg = (TLcdEventRecord *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	TCsgEvent *pCsgEvent;
	uint8 next = 0;
	uint16 wNum = 0, wI = 0, Num = 0;
	uint16 remain = 2048;
	uint8 *Buf = (uint8 *)pBuf;
	//最多读取2048
	while((wNum = csgReadEvent(pCfg->wNo,pCfg->dwDI,&pCfg->tFTime,&pCfg->tTTime,Buf,remain,&next)))
	{
		for (wI=0;wI<wNum;wI++)
		{
			pCsgEvent = (TCsgEvent *)Buf;
			Buf += GetEventSize(pCsgEvent);
			remain -= GetEventSize(pCsgEvent);
		}
		Num += wNum;
		if(next == 0)
			break;
	}
	return Num;
}

void OnCreate(HPARA hPara)
{
TWin *pWin = GetActiveWin();
TLcdEventRecord *pCfg = (TLcdEventRecord *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));

	ErcNum = readErc();
	
	if (ErcNum)
	{
		if ((LLBYTE(pCfg->dwDI) == ERC_PROG) || (LLBYTE(pCfg->dwDI) == ERC_GF_CTL))
		{
			SetPageMax(2*ErcNum);
		}
		else
		{
			SetPageMax(ErcNum);
		}
	}
}

/************************************************************************/
/* 无事件提示信息					                                    */
/************************************************************************/
void VieNOERC(int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;

	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++]," ");
	DF_sprintf(pCfg->Buf[nIndex++]," ");
	DF_sprintf(pCfg->Buf[nIndex++]," ");
	if(nPage == 0)
		DF_sprintf(pCfg->Buf[nIndex++],"    无此事件产生!");
	else
		DF_sprintf(pCfg->Buf[nIndex++],"  无E20100%X事件!",(uint8)nPage);
}

/************************************************************************/
/* 查看最近10次最大需量清零事件信息                                     */
/************************************************************************/
void ViewXlERC(int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
TTime time;

	SetTxtStyle(0,PS_WIN_LEFT);
	Sec2Time(tmpEvent.dwTime,&time);
	DF_sprintf(pCfg->Buf[nIndex++],"  需量清零记录列表");
	//DF_sprintf(pCfg->Buf[nIndex++],"  手动需量清零事件");
	DF_sprintf(pCfg->Buf[nIndex++],"  ");
	DF_sprintf(pCfg->Buf[nIndex++],"序号:  %02d/%02d",nPage,ErcNum);
	DF_sprintf(pCfg->Buf[nIndex++],"MP  :  %04d",tmpEvent.wMPNo);
	DF_sprintf(pCfg->Buf[nIndex++],"发生时间:");
	DF_sprintf(pCfg->Buf[nIndex++],"%04d-%02d-%02d  %02d:%02d:%02d",time.wYear,time.Mon,time.Day,time.Hour,time.Min,time.Sec);	
}

/************************************************************************/
/* 查看最近10次编程事件信息                                             */
/************************************************************************/
void ViewProgERC(int nPage)
{//结构体未明确
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
uint8 byI;
TTime Time ={0};
uint32 dwCode;

	//todo 读取数据
	SetTxtStyle(0,PS_WIN_LEFT);
	Sec2Time(tmpEvent.ERD.ERD1.dwTime,&Time);
	if(nPage%2 == 1)
	{
		DF_sprintf(pCfg->Buf[nIndex++]," 发生时间:");
		DF_sprintf(pCfg->Buf[nIndex++]," %04d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);	
		DF_sprintf(pCfg->Buf[nIndex++]," 序号: %02d/%02d MP:%04d",(nPage+1)/2,ErcNum,tmpEvent.wMPNo);
		for(byI=0;byI<(tmpEvent.ERD.ERD1.byDINum>=4?4:tmpEvent.ERD.ERD1.byDINum);byI++)
		{	
			dwCode = tmpEvent.ERD.ERD1.dwDI[byI];
			if(dwCode)
			{
				DF_sprintf(pCfg->Buf[nIndex++],"  %d. %08x",byI+1,dwCode);
			}
			else
				DF_sprintf(pCfg->Buf[nIndex++],"  %d. --------",byI+1);
		}
		for(;byI<4;byI++)
		{
			DF_sprintf(pCfg->Buf[nIndex++],"  %d. --------",byI+1);
		}
	}
	if(nPage%2 == 0)
	{
		for(byI=4;byI<(tmpEvent.ERD.ERD1.byDINum>=10?10:tmpEvent.ERD.ERD1.byDINum);byI++)
		{
			dwCode = tmpEvent.ERD.ERD1.dwDI[byI];
			if(dwCode)
			{
				DF_sprintf(pCfg->Buf[nIndex++],"  %d. %08x",byI+1,dwCode);
			}
			else
				DF_sprintf(pCfg->Buf[nIndex++],"  %d. --------",byI+1);

		}
		for(;byI<10;byI++)
		{
			DF_sprintf(pCfg->Buf[nIndex++],"  %d. --------",byI+1);
		}
	}
}

/************************************************************************/
/* 查看最近10次失压、失流、断流事件信息                                             */
/************************************************************************/
void ViewERD3(int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
TTime Time;

	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++],"序号: %02d/%02d MP:%04d",nPage,ErcNum,tmpEvent.wMPNo);
	Sec2Time(tmpEvent.ERD.ERD3.dwSTime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++],"起:%02d-%02d-%02d %02d:%02d:%02d",Time.wYear%2000,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	if(/*(tmpEvent.ERD.ERD3.dwETime != 0xFFFFFFFF)&&*/(tmpEvent.ERD.ERD3.dwETime != 0))
	{
		if ((tmpEvent.ERD.ERD3.dwETime != 0xFFFFFFFF))
			Sec2Time(tmpEvent.ERD.ERD3.dwETime,&Time);
		else
			Sec2Time(0,&Time);
		DF_sprintf(pCfg->Buf[nIndex++],"止:%02d-%02d-%02d %02d:%02d:%02d",Time.wYear%2000,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
		DF_sprintf(pCfg->Buf[nIndex++],"正有增 : %6d.%02d",tmpEvent.ERD.ERD3.DD[0]/100,tmpEvent.ERD.ERD3.DD[0]%100);
		DF_sprintf(pCfg->Buf[nIndex++],"反有增 : %6d.%02d",tmpEvent.ERD.ERD3.DD[1]/100,tmpEvent.ERD.ERD3.DD[1]%100);
		DF_sprintf(pCfg->Buf[nIndex++],"组合1增: %6d.%02d",tmpEvent.ERD.ERD3.DD[2]/100,tmpEvent.ERD.ERD3.DD[2]%100);
		DF_sprintf(pCfg->Buf[nIndex++],"组合2增: %6d.%02d",tmpEvent.ERD.ERD3.DD[3]/100,tmpEvent.ERD.ERD3.DD[3]%100);
	}
	else
	{
		DF_sprintf(pCfg->Buf[nIndex++],"止:xx-xx-xx xx:xx:xx");
		DF_sprintf(pCfg->Buf[nIndex++],"正有增 : ------.--");
		DF_sprintf(pCfg->Buf[nIndex++],"反有增 : ------.--");
		DF_sprintf(pCfg->Buf[nIndex++],"组合1增: ------.--");
		DF_sprintf(pCfg->Buf[nIndex++],"组合2增: ------.--");
	}
}

void ViewERD13(int nPage)
{
	TWin *pWin=GetActiveWin();
	TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nIndex = 0;
	TTime Time;
	
	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++],"序号: %02d/%02d MP:%04d",nPage,ErcNum,tmpEvent.wMPNo);
	Sec2Time(tmpEvent.ERD.ERD13.dwTime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++],"发生时间");
	DF_sprintf(pCfg->Buf[nIndex++],"%02d-%02d-%02d %02d:%02d:%02d",Time.wYear%2000,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
}

void ViewERD18(int nPage)
{
	TWin *pWin=GetActiveWin();
	TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nIndex = 0;
	TTime Time;
	uint8 mode,result,i;
	uint32 di;
	uint16 pct1,pct2;
	
	memset(pCfg->Buf,0,sizeof(pCfg->Buf));
	SetTxtStyle(0,PS_WIN_LEFT);
	if(nPage%2 == 1)
	{
		DF_sprintf(pCfg->Buf[nIndex++],"序号: %02d/%02d MP:%04d",(nPage+1)/2,ErcNum,tmpEvent.wMPNo);
		Sec2Time(tmpEvent.ERD.ERD18.dwTime,&Time);
		DF_sprintf(pCfg->Buf[nIndex++],"时间: %02d-%02d-%02d %02d:%02d:%02d",Time.wYear%100,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);

		mode = tmpEvent.ERD.ERD18.mode;
		if(mode == 1)
			DF_sprintf(pCfg->Buf[nIndex++],"调控方式: 本地调控");
		else
			DF_sprintf(pCfg->Buf[nIndex++],"调控方式: %02d",mode);

		di = tmpEvent.ERD.ERD18.di;
		DF_sprintf(pCfg->Buf[nIndex++],"调控标识: %02X %02X %02X %02X",(uint8)(di>>24),(uint8)(di>>16),(uint8)(di>>8),(uint8)di);

		result = tmpEvent.ERD.ERD18.result;
		if(result == 1)
			DF_sprintf(pCfg->Buf[nIndex++],"调控结果: 成功");
		else if(result == 2)
			DF_sprintf(pCfg->Buf[nIndex++],"调控结果: 失败");
		else
			DF_sprintf(pCfg->Buf[nIndex++],"调控结果: %02d",result);

		DF_sprintf(pCfg->Buf[nIndex++],"有功功率百分比:");
		pct1 = WBcd2Bin(tmpEvent.ERD.ERD18.actPwrPct[0]);
		pct2 = WBcd2Bin(tmpEvent.ERD.ERD18.actPwrPct[1]);
		DF_sprintf(pCfg->Buf[nIndex++],"01:%03u.%u%%  02:%03u.%u%%",pct1/10,pct1%10,pct2/10,pct2%10);
	}
	else
	{
		DF_sprintf(pCfg->Buf[nIndex++],"序号: %02d/%02d MP:%04d",nPage/2,ErcNum,tmpEvent.wMPNo);
		DF_sprintf(pCfg->Buf[nIndex++],"有功功率百分比:");
		for(i=2; i<12 && nIndex<WS_TXT_SIZE; i+=2)
		{
			pct1 = WBcd2Bin(tmpEvent.ERD.ERD18.actPwrPct[i]);
			pct2 = WBcd2Bin(tmpEvent.ERD.ERD18.actPwrPct[i+1]);
			DF_sprintf(pCfg->Buf[nIndex++],"%02u:%03u.%u%%  %02u:%03u.%u%%",i+1,pct1/10,pct1%10,i+2,pct2/10,pct2%10);
		}
	}
}

/************************************************************************/
/* 查看最近10次失压事件信息                                             */
/************************************************************************/
/*void ViewLosVolERC(int nPhrase,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((uint32)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
TTime Time;

	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++],"序号: %02d   个数:%03d",nPage,byEventNo);
	Sec2Time(tmpEvent.ERD.ERD3.dwSTime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++],"开:%02d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	Sec2Time(tmpEvent.ERD.ERD3.dwETime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++],"结:%02d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	DF_sprintf(pCfg->Buf[nIndex++],"正有增 : %05d",tmpEvent.ERD.ERD3.DD[0]);
	DF_sprintf(pCfg->Buf[nIndex++],"反有增 : %05d",tmpEvent.ERD.ERD3.DD[1]);
	DF_sprintf(pCfg->Buf[nIndex++],"组合1增: %05d",tmpEvent.ERD.ERD3.DD[2]);
	DF_sprintf(pCfg->Buf[nIndex++],"组合2增: %05d",tmpEvent.ERD.ERD3.DD[3]);
}*/

/************************************************************************/
/* 查看最近10次失流事件信息                                             */
/************************************************************************/
/*void ViewLosCurERC(int nPhrase,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((uint32)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
TTime Time;

	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++],"序号: %02d   个数:%03d",nPage,byEventNo);
	Sec2Time(tmpEvent.ERD.ERD3.dwSTime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++],"开:%02d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	Sec2Time(tmpEvent.ERD.ERD3.dwETime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++],"结:%02d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	DF_sprintf(pCfg->Buf[nIndex++],"正有增 : %05d-%d",tmpEvent.ERD.ERD3.DD[0],tmpEvent.ERD.ERD3.DD[0]%10);
	DF_sprintf(pCfg->Buf[nIndex++],"反有增 : %05d-%d",tmpEvent.ERD.ERD3.DD[1],tmpEvent.ERD.ERD3.DD[1]%10);
	DF_sprintf(pCfg->Buf[nIndex++],"组合1增: %05d-%d",tmpEvent.ERD.ERD3.DD[2],tmpEvent.ERD.ERD3.DD[2]%10);
	DF_sprintf(pCfg->Buf[nIndex++],"组合2增: %05d-%d",tmpEvent.ERD.ERD3.DD[3],tmpEvent.ERD.ERD3.DD[3]%10);
}*/


/************************************************************************/
/* 查看最近10次断相事件信息                                             */
/************************************************************************/
/*void ViewOutPhrERC(int nPhrase,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((uint32)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
	//todo 读取数据
	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++],"序号: %02d   个数:%03d",nPage,nPage);
	DF_sprintf(pCfg->Buf[nIndex++],"开:%02d-%02d-%02d %02d:%02d:%02d",nPage,nPage);
	DF_sprintf(pCfg->Buf[nIndex++],"结:%02d-%02d-%02d %02d:%02d:%02d",nPage,nPage);
	DF_sprintf(pCfg->Buf[nIndex++],"正有增 : %05d-%d",nPage,nPage%10);
	DF_sprintf(pCfg->Buf[nIndex++],"反有增 : %05d-%d",nPage,nPage%10);
	DF_sprintf(pCfg->Buf[nIndex++],"组合1增: %05d-%d",nPage,nPage%10);
	DF_sprintf(pCfg->Buf[nIndex++],"组合2增: %05d-%d",nPage,nPage%10);
}*/


/************************************************************************/
/* 查看最近10次掉电/上电事件信息                                        */
/************************************************************************/
void ViewPowerCutERC(int nPage)
{//OK
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
TTime Time;

	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++]," 掉电/上电记录列表");
	DF_sprintf(pCfg->Buf[nIndex++],"   ");
	DF_sprintf(pCfg->Buf[nIndex++]," 序   号: %02d/%02d",nPage,ErcNum);
	DF_sprintf(pCfg->Buf[nIndex++]," 停电时间:");
	Sec2Time(tmpEvent.ERD.ERD4.dwStopTime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++]," %04d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	DF_sprintf(pCfg->Buf[nIndex++]," 上电时间:");
	if((tmpEvent.ERD.ERD4.dwUpTime != 0xFFFFFFFF)&&(tmpEvent.ERD.ERD3.dwETime != 0))
	{
		Sec2Time(tmpEvent.ERD.ERD4.dwUpTime,&Time);
		DF_sprintf(pCfg->Buf[nIndex++]," %04d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	}
	else
		DF_sprintf(pCfg->Buf[nIndex++]," xxxx-xx-xx xx:xx:xx");
}

/************************************************************************/
/* 查看最近10次清零事件信息                                             */
/************************************************************************/

/************************************************************************/
/* 查看最近10次校时事件信息                                             */
/************************************************************************/
void ViewTimingERC(int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
TTime Time;
	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++],"   校时记录列表");
	DF_sprintf(pCfg->Buf[nIndex++],"   ");
	DF_sprintf(pCfg->Buf[nIndex++]," 序号: %02d/%02d MP:%04d",nPage,ErcNum,tmpEvent.wMPNo);
	DF_sprintf(pCfg->Buf[nIndex++]," 时间:");
	Sec2Time(tmpEvent.ERD.ERD9.dwTime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++]," %04d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
	if (tmpEvent.ERD.ERD9.DD[0] == 0xFFFFFFFF)
	{
		DF_sprintf(pCfg->Buf[nIndex++]," 正有:-----.--");
	}
	else
	{
		DF_sprintf(pCfg->Buf[nIndex++]," 正有:%05d.%02d",tmpEvent.ERD.ERD9.DD[0]/100,tmpEvent.ERD.ERD9.DD[0]%100);
	}
	if (tmpEvent.ERD.ERD9.DD[1] == 0xFFFFFFFF)
	{
		DF_sprintf(pCfg->Buf[nIndex++]," 反有:-----.--");
	}
	else
	{
		DF_sprintf(pCfg->Buf[nIndex++]," 反有:%05d.%02d",tmpEvent.ERD.ERD9.DD[1]/100,tmpEvent.ERD.ERD9.DD[1]%100);
	}	
}

/************************************************************************/
/* 查看最近10次表端钮盒开启事件信息                                     */
/************************************************************************/


/************************************************************************/
/* 查看最近10次表盖开启事件信息                                         */
/************************************************************************/

/************************************************************************/
/* 查看最近10次箱门关闭事件信息                                         */
/************************************************************************/

/************************************************************************/
/* 查看最近10次消息认证错误事件信息                                     */
/************************************************************************/
void ViewAuthErrERC(int nPage)
{
TWin *pWin=GetActiveWin();
TLcdEventRecord *pCfg=(TLcdEventRecord *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
TTime Time;
	SetTxtStyle(0,PS_WIN_LEFT);
	DF_sprintf(pCfg->Buf[nIndex++],"消息认证错误记录列表");
	DF_sprintf(pCfg->Buf[nIndex++],"   ");
	DF_sprintf(pCfg->Buf[nIndex++]," 序号: %02d/%02d",nPage,ErcNum);
	DF_sprintf(pCfg->Buf[nIndex++]," 时间:");
	Sec2Time(tmpEvent.dwTime,&Time);
	DF_sprintf(pCfg->Buf[nIndex++]," %04d-%02d-%02d %02d:%02d:%02d",Time.wYear,Time.Min,Time.Day,Time.Hour,Time.Min,Time.Sec);
	DF_sprintf(pCfg->Buf[nIndex++]," PW	 :%s",tmpEvent.ERD.ERD7.pw);
	DF_sprintf(pCfg->Buf[nIndex++]," MSA :%03d",tmpEvent.ERD.ERD7.msa);
}
