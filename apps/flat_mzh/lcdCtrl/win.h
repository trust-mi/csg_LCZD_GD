#ifndef __WIN_H__
#define __WIN_H__
#define MDC_WIN		 1   //选择全区
#define MDC_TITLE	 2   //选择标题区
#define MDC_USER     3   //选择用户区
#define MDC_STATUS   4   //选择状态区
#define MDC_DESK	 5   //选择桌面区
#include "LcdDrv.h"

extern TWin Win[MAX_WINNUM]; 

extern TDC *pAD; //当前DC
extern TDC *pOldAD; //父窗口
#define ChangeDC(x)  pOldAD=pAD;pAD=x
#define ResetDC() pAD=pOldAD

extern TWin *pOldWin;
#define ChangeWin(w)  pOldWin = pAW; pAW=w
#define ResetWin() pAW=pOldWin

extern BOOL bAutoRedraw; //自动刷屏

HPARA Win_Create(void);

void DC_OnActive(TDCCfg *pDCCfg);
void DC_OnDestroy(TDCCfg *pDCCfg);

BOOL CreateDC(TDCCfg *pDCCfg);
void DeleteDC(void);
BOOL UpdateDC(TDCCfg *p, BOOL bDx );

void SaveWinInfo(void);
void RestoreWinInfo(void);

int GetTop(int  top);
int GetLeft(int left);//获取字符阵型左坐标
int GetBottom(int bottom);
int GetRight(int right);
void SelectDC(uint32 RectID);
void ConvertDC(void);
TWin *DC_WinCreate(TDCCfg *pDCCfg);
TWin *DC_WinCreate2(TDCCfg *pDCCfg);
void DC_WinOnActive(HPARA hWin);
BOOL ToDxRc(TRc *ipRc,TRc *opRc);
void DC_Border(TDCCfg *pDCCfg, BOOL bClear);

void UpdateWin(TRc *pRc);
#endif

