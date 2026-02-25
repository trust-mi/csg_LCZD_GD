///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMPDirData.c
//	文件功能 : 查看计量点立即抄表数据
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static BOOL bDirectRead = FALSE;
static void OnPaint(HPARA hPara,int nPage);
static void OnDestroy(HPARA hPara);
static void OnCreate(HPARA hPara);
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint8 byLineShow;
extern uint16 g_LCDMPNo;
//extern uint32 DWSub33(uint32 dwData);
extern void _app_lcd_screen_refresh(void);
extern BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 byDINum,uint8 *pOutBuf);
extern uint8 Make645CtrlFrame(uint16 wMPNo,uint8 byCtrl,uint8 *pBuf,uint32 dwDI,TTime *tTime);
BOOL TransparentDI(uint16 wMPNo,uint32 dwDI,uint8 **pRxBuf,uint8 *pRxLen);
typedef struct TLcdDirectData{
	char Buf[WS_TXT_SIZE][31];
	uint16 wNo;
}TLcdDirectData;
///////////////////////////////////////////////////////////////
void MeterDirectData(HPARA hPara)
{
TWin *pWin=WinOpenOnDesk();
TLcdDirectData *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;
uint32 dwTemp = (uint32)(size_t)hPara;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	bDirectRead = TRUE;
	p->fOnPaint  = OnPaint;
	p->fOnDestroy = OnDestroy;
	p->fOnCreate = OnCreate;
	pWin->hWinVar = MemAlloc(sizeof(TLcdDirectData) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdDirectData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	p->hObj = &pCfgPara->wNo;
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	pCfgPara->wNo = (uint16)dwTemp;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	SetWinStruct(p, g_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}

void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}

void OnCreate(HPARA hPara)
{
	SetPageMax(1);
}

void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdDirectData *pCfg=(TLcdDirectData *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd;
uint32 dwValue;
uint32 dwDI;
uint16 wMPNo;
uint8 Data[64];

	nInd = 0;
	DF_sprintf( pCfg->Buf[nInd++], "  立即抄表  " );
	if (bDirectRead)
	{
		wMPNo = g_LCDMPNo;
		byLineShow = 0;

		if(!csg_mp_IsValid(wMPNo))
		{
			nInd += 2;
			DF_sprintf( pCfg->Buf[nInd++], "计量点无效" );
		}
		else
		{
			if(csg_mp_IsGy97(wMPNo))
				dwDI = 0x9010;
			else
				dwDI = 0x00010000;
			MsgBox(NULL,"正在抄表，请等待...");
#if (MOS_LINUX)
			_app_lcd_screen_refresh();
#endif
			memset(Data,0,sizeof(Data));
			bDirectRead = FALSE;
			nInd ++;
			if(wMPNo == 0)
			{
				WinClose();
				if(mpReadCI(0,0,&dwValue))
				{
					DF_sprintf( pCfg->Buf[nInd++], "总电能:%u.%02u",dwValue/100,dwValue%100);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "总电能:------.--");
				}
			}
			else if(bDirectGetData(wMPNo,&dwDI,1,Data))
			{
				WinClose();
				if(csg_mp_IsGy97(wMPNo))
				{
					dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
					DF_sprintf( pCfg->Buf[nInd++], "总电能:%u.%02u",dwValue/100,dwValue%100);

				}
				else
				{
					dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
					DF_sprintf( pCfg->Buf[nInd++], "总电能:%u.%02u",dwValue/100,dwValue%100);
				}
			}
			else
			{
				WinClose();
				DF_sprintf( pCfg->Buf[nInd++], "总电能:------.--");
			}
		}
	}
}

