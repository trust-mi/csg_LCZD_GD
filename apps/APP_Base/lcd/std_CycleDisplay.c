///////////////////////////////////////////////////////////////
//	文 件 名 : std_CycleDisplay.c
//	文件功能 : 循显
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
//////////////////////////////////////////////////////////////////////////
extern uint16 GetJCMPNo(void);
extern BOOL JC_GetDD(uint8 byType,uint32 *pDD);
extern BOOL JC_GetYC(uint8 byType,int32 *pYC);
extern BOOL JC_GetXL(uint8 byType,TXLDBase *pXL);
BOOL SetCycleDispStatus(uint8 byPage,BOOL bShow);
//////////////////////////////////////////////////////////////////////////
static void DispLoop(uint32 dwPara);
//////////////////////////////////////////////////////////////////////////
static BOOL s_bInitCycleStatus = FALSE;
//////////////////////////////////////////////////////////////////////////
typedef struct _TLcdCycleDisplay{
	char Buf[WS_TXT_SIZE][31];
	int nSeconds;
	int nIndex;
}TLcdCycleDisplay;

typedef struct TDisplayItem{
	BOOL OnOff;
	FV_D fFun;
	uint8 byPageNo;
	char szName[16];
}TDisplayItem;

static TDisplayItem DispItem[]={
	{TRUE,DispLoop,0,	"正向有功"},									//正向有功电能示值
	{TRUE,DispLoop,1,	"反向有功"},									//反向有功电能示值
	{TRUE,DispLoop,2,	"组合无功I"},									//组合无功I电能示值
	{TRUE,DispLoop,3,	"组合无功II"},									//组合无功II电能示值
	{TRUE,DispLoop,4,	"一象限电能"},									//I象限无功电能示值
	{TRUE,DispLoop,5,	"二象限电能"},									//II象限无功电能示值
	{TRUE,DispLoop,6,	"三象限电能"},									//III象限无功电能示值
	{TRUE,DispLoop,7,	"四象限电能"},									//IV象限无功电能示值
	{TRUE,DispLoop,8,	"电压"},										//电压
	{TRUE,DispLoop,9,	"电流"},										//电流
	{TRUE,DispLoop,10,	"有功功率"},									//有功功率
	{TRUE,DispLoop,11,	"无功功率"},									//无功功率
	{TRUE,DispLoop,12,	"功率因数"},									//功率因数
	{TRUE,DispLoop,13,	"视在功率"},									//视在功率
	{TRUE,DispLoop,14,	"正向有功需量"},								//正向有功需量
	{TRUE,DispLoop,15,	"反向有功需量"},								//反向有功需量
	{TRUE,DispLoop,16,	"当前时间"},									//当前时间
	{TRUE,DispLoop,17,	"分相电量"}										//分相电量
};
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

static void DispLoop(uint32 dwPara)
{
TWin *pWin = GetActiveWin();
TLcdCycleDisplay *pLcdCfg = (TLcdCycleDisplay *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
BOOL bhave;
TXLDBase XLData[5];
int szLen;
uint32 dwTmp;
int32 nTmp;
uint32 CI[5];
int32 YC[4];
uint8 byInd;
uint8 byRow;
uint8 byPage;

	byPage = LLBYTE(dwPara);
	if(byPage < 8)														//电能示值
	{
		char *fv[5] = {"总: ","尖: ","峰: ","平: ","谷: "};
		char *datatype[8]={"正向有功(kWh)","反向有功(kWh)","组合无功I(kvarh)","组合无功II(kvarh)","I象限无功(kvarh)","II象限无功(kvarh)","III象限无功(kvarh)","IV象限无功(kvarh)"};
		memset(CI,0,sizeof(CI));
		bhave = JC_GetDD((uint8)(byPage%8),CI);
		DF_sprintf(pLcdCfg->Buf[0],"   %s",datatype[byPage%8]);
		for(byInd=0;byInd<5;byInd++)
		{
			byRow = (uint8)(byInd+1);
			DF_sprintf(pLcdCfg->Buf[byRow]," ");
			strcat(pLcdCfg->Buf[byRow],fv[byInd]);
			
			dwTmp = CI[byInd];
			if((byPage == 2)||(byPage == 3))
			{	
				nTmp = (int32)CI[byInd];
				if(nTmp < 0)
				{
					dwTmp = (uint32)(0-nTmp);
					strcat(pLcdCfg->Buf[byRow],"-");
				}
			}
			szLen = strlen(pLcdCfg->Buf[byRow]);
			if (bhave)
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"%06u.%02u",dwTmp/100,dwTmp%100);
			else
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"----.--");			
		}
	}
 	else if((byPage==8) || (byPage==9))									//电压 电流
	{
		char *VA[2]={"电  压(V)","电  流(A)"};
		DF_sprintf(pLcdCfg->Buf[0],"  %s",VA[byPage%8]);
		memset(YC,0,sizeof(YC));
		bhave = JC_GetYC((uint8)(byPage%8),YC);
		for(byInd=0;byInd<3;byInd++)
		{
			byRow = (uint8)(byInd+2);
			DF_sprintf(pLcdCfg->Buf[byRow],"  %c:",'A'+byInd);

			dwTmp = (uint32)YC[byInd];
			if(YC[byInd] < 0)
			{
				dwTmp = (uint32)(0-YC[byInd]);
				strcat(pLcdCfg->Buf[byRow],"-");
			}
			szLen = strlen(pLcdCfg->Buf[byRow]);
			if (bhave)
			{
				if (byPage == 8)
					DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"%03u.%01u",dwTmp/10,dwTmp%10);
				else
					DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"%03u.%03u",dwTmp/1000,dwTmp%1000);				
			}
			else
			{
				if (byPage == 8)
					DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"---.-");
				else
					DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"---.---");
			}
		}
	}
	else if((byPage==10) || (byPage==11))									//有功功率 无功功率
	{
		char *phase[4]={"总"," A"," B"," C"};
		char *name[2]={"有功功率(Kw)","无功功率(KVar)"};
		memset(YC,0,sizeof(YC));
		bhave = JC_GetYC((uint8)(byPage%8),YC);
		DF_sprintf(pLcdCfg->Buf[0],"  %s",name[byPage%10]);
		for(byInd=0;byInd<4;byInd++)
		{
			byRow = (uint8)(byInd+1);
			DF_sprintf(pLcdCfg->Buf[byRow],"  %s:",phase[byInd]);

			dwTmp = (uint32)YC[byInd];
			if(YC[byInd] < 0)
			{
				dwTmp = (uint32)(0-YC[byInd]);
				strcat(pLcdCfg->Buf[byRow],"-");
			}

			szLen = strlen(pLcdCfg->Buf[byRow]);
			if (bhave)
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"%02u.%04u",dwTmp/10000,dwTmp%10000);
			else
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"--.----");
		}
	}
	else if (byPage == 12)
	{
		char *phase[4]={"总"," A"," B"," C"};
		memset(YC,0,sizeof(YC));
		bhave = JC_GetYC(4,YC);
		DF_sprintf(pLcdCfg->Buf[0],"  功率因数");
		for(byInd=0;byInd<4;byInd++)
		{
			byRow = (uint8)(byInd+1);
			DF_sprintf(pLcdCfg->Buf[byRow],"  %s:",phase[byInd]);

			dwTmp = (uint32)YC[byInd];
			if(YC[byInd] < 0)
			{
				dwTmp = (uint32)(0-YC[byInd]);
				strcat(pLcdCfg->Buf[byRow],"-");
			}
			
			szLen = strlen(pLcdCfg->Buf[byRow]);
			if (bhave)
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"%01u.%03u",dwTmp/1000,dwTmp%1000);
			else
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"-.---");
		}
	}
	else if (byPage == 13)
	{
		char *phase[4]={"总"," A"," B"," C"};
		memset(YC,0,sizeof(YC));
		bhave = JC_GetYC(6,YC);
		DF_sprintf(pLcdCfg->Buf[0],"  视在功率(KVA)");
		for(byInd=0;byInd<4;byInd++)
		{
			byRow = (uint8)(byInd+1);
			DF_sprintf(pLcdCfg->Buf[byRow],"  %s:",phase[byInd]);
			dwTmp = (uint32)YC[byInd];
			if(YC[byInd] < 0)
			{
				dwTmp = (uint32)(0-YC[byInd]);
				strcat(pLcdCfg->Buf[byRow],"-");
			}
			szLen = strlen(pLcdCfg->Buf[byRow]);
			if (bhave)
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"%02u.%04u",dwTmp/10000,dwTmp%10000);
			else
				DF_sprintf(&pLcdCfg->Buf[byRow][szLen],"-.---");
		}
	}
	else if((byPage==14) || (byPage==15))										//需量
	{
		char *xl[2]={"正向有功需量","反向有功需量"};
		memset(XLData,0,sizeof(XLData));
		bhave = JC_GetXL((uint8)(byPage%14),XLData);
		DF_sprintf(pLcdCfg->Buf[0],"%s",xl[byPage%14]);
		if(bhave)
		{
			DF_sprintf(pLcdCfg->Buf[1],"发生时间:");
			DF_sprintf(pLcdCfg->Buf[2],"%02d-%02d-%02d %02d:%02d:%02d",XLData[0].hTime.Buf[5],XLData[0].hTime.Buf[4],XLData[0].hTime.Buf[3],XLData[0].hTime.Buf[2],XLData[0].hTime.Buf[1],XLData[0].hTime.Buf[0]);
			DF_sprintf(pLcdCfg->Buf[3],"总:");
			DF_sprintf(pLcdCfg->Buf[4],"%02u.%04u",XLData[0].dwVal/10000,XLData[0].dwVal%10000);
		}
		else
		{
			DF_sprintf(pLcdCfg->Buf[1],"发生时间:");
			strcpy(pLcdCfg->Buf[2],"--.--.-- --.--.--");
			DF_sprintf(pLcdCfg->Buf[3],"总:");
			strcpy(pLcdCfg->Buf[4],"--.----");
		}
	}
	else if(byPage==16)										//时间
	{
		TTime tTime;
		GetTime(&tTime);
		DF_sprintf(pLcdCfg->Buf[0],"   %s","当前时间");
		DF_sprintf(pLcdCfg->Buf[2],"%02d-%02d-%02d %02d:%02d:%02d",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
	}
	else if(byPage==17)										//分相电量
	{
		char *phase[3]={" A"," B"," C"};
		DF_sprintf(pLcdCfg->Buf[0],"   %s","分相电量");
		for(byInd=0;byInd<3;byInd++)
		{
			memset(CI,0,sizeof(CI));
			bhave = JC_GetDD((uint8)(9+byInd),CI);
			if(bhave)
			{
				DF_sprintf(pLcdCfg->Buf[1+byInd],"%s相电能 %06u.%02u",phase[byInd],CI[0]/100,CI[0]%100);
			}
			else
			{
				DF_sprintf(pLcdCfg->Buf[1+byInd],"%s相电能 --.--",phase[byInd]);
			}
		}
	}
 	SetLineInfo(FONT16, 4);
}

static void CycleDisplay(void)
{
TWin *pWin=GetActiveWin();
TLcdCycleDisplay *pLcdCfg=(TLcdCycleDisplay *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
uint32 dwNo;
int i;

	for(i=0;i<ArraySize(DispItem);i++)
	{
		if((DispItem[pLcdCfg->nIndex].OnOff == FALSE)||(DispItem[pLcdCfg->nIndex].fFun == NULL))
		{
			pLcdCfg->nIndex++;
			if(pLcdCfg->nIndex >=ArraySize(DispItem))
			{
				pLcdCfg->nIndex=0;
			}
			continue;
		}
		ClearWin();
		dwNo = DispItem[pLcdCfg->nIndex].byPageNo;
		DispItem[pLcdCfg->nIndex].fFun(dwNo);
		break;
	}
	pLcdCfg->nIndex ++;
	if(pLcdCfg->nIndex >= ArraySize(DispItem))
	{
		pLcdCfg->nIndex = 0;
	}
}

static void OnKey(HPARA hPara,uint32 dwKey)
{
	if (dwKey == KEY_ESC)
		WinClose();	
}

static void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdCycleDisplay *pLcdCfg=(TLcdCycleDisplay *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nCnt;
BOOL bRc;

#if(MOS_LINUX)
	nCnt = 8;
#else
	nCnt = 3;
#endif

	if (pLcdCfg->nSeconds%nCnt)
		bRc = FALSE;
	else
		bRc = TRUE;

	if (bRc)
		CycleDisplay();

	pLcdCfg->nSeconds += 1;
}

void SetInitDispStatus(void)
{
	
#if (MUSER == MAR_SHEN_ZHEN)
	uint8 i = 0, count = 0;
    const uint8 indices_0[] = {1,3,4,5,6,7,10,11,12,13,14,15};
	const uint8 indices_1[] = {0,2,8,9,16,17};
    count = ArraySize(indices_0);
    for(i = 0; i < count; i++)
    {
        DispItem[indices_0[i]].OnOff = FALSE;
    }
	count = ArraySize(indices_1);
    for(i = 0; i < count; i++)
    {
        DispItem[indices_1[i]].OnOff = TRUE;
    }
	SetCycleDispStatus((uint8)indices_0[0],FALSE);
#endif
}

void DeskCycleDisp(void)
{
 TWin *pWin;
 TDCCfg *p;
 TLcdCycleDisplay *pLcdCfg;
 PARA_WIN_STRUCT *pWinPara;
 uint8 byI; 

 	pWin = WinOpenOnDesk();
 	if(NULL==pWin)
 		return;	
 	p=&pWin->iCfg;
 	p->fOnTimeOut = StdTimeOut;
 	p->fOnPaint	= OnPaint;
	p->fOnKey = OnKey;
 	pWin->hWinVar = MemAlloc(sizeof(TLcdCycleDisplay) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
 	pLcdCfg = (TLcdCycleDisplay *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
 	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pLcdCfg->Buf[byI];
	
	//SetInitDispStatus();
	pLcdCfg->nIndex = 0;
	pLcdCfg->nSeconds = 0;
 	SetLineInfoEx( FONT16, 0, p ); 
 	SetWinStruct( p, g_wsTxt, ArraySize(g_wsTxt), 1);
	WinOnActive(pWin);
}

void InitCycleDispStatus(void)
{
char szName[128]={0};
TFileInfo FI = { 0 };
TFileRead FR = { 0 };
uint8* pReadBuf = NULL;
uint32 dwBufSize = 0;
uint8 byArraySize = 0, byI = 0;

	if(s_bInitCycleStatus)
		return;

	pReadBuf = (uint8*)DispItem;
	dwBufSize = sizeof(DispItem);
	byArraySize = ArraySize(DispItem);

	GetFileFullName("CycleDisp.dat",szName);
	if(!FileGetInfo(szName,&FI))
		FI.FileLen	= 0;
	if((FI.FileLen == dwBufSize) && pReadBuf)
	{
		for(byI=0;byI<byArraySize;byI++)
		{
			FR.iszName = szName;
			FR.idwOffset = (uint32)(sizeof(TDisplayItem) * byI);
			FR.ipvBuf = pReadBuf + sizeof(TDisplayItem) * byI;
			FR.idwBufLen = sizeof(BOOL);		//只读标志位
			FileRead(&FR);
		}
	}

	s_bInitCycleStatus = TRUE;
}

uint8 GetCycleDispPage()
{
	return ArraySize(DispItem);
}

BOOL GetCycleDispStatus(uint8 byPage, char** ppPageName,  BOOL* pShow)
{
	CHECKPTR(ppPageName, FALSE);
	CHECKPTR(pShow, FALSE);

	if(byPage >= ArraySize(DispItem))
		return FALSE;
	
	*ppPageName = DispItem[byPage].szName;
	*pShow = DispItem[byPage].OnOff;
	
	return TRUE;
}

BOOL SetCycleDispStatus(uint8 byPage,BOOL bShow)
{
TFileWrite FW = { 0 };
char szName[128]={0};
uint32 dwFileLen = 0;
uint8* pBuf = NULL;
BOOL bRet = FALSE;

	if(byPage >= ArraySize(DispItem))
		return FALSE;

	DispItem[byPage].OnOff = bShow;

	pBuf = (uint8*)DispItem;
	dwFileLen = sizeof(DispItem);
	bRet = TRUE;

	if(pBuf)
	{
		GetFileFullName("CycleDisp.dat",szName);
		FW.iszName = szName;
		FW.idwOffset = 0;
		FW.ipvBuf = pBuf;
		FW.idwBufLen = dwFileLen;
		if (FileWrite(&FW) == 0)
		{
#if(MOS_LINUX)
			sync();
#endif
		}
	}
	return bRet;
}


