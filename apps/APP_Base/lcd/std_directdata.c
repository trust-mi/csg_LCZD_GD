///////////////////////////////////////////////////////////////
//	文 件 名 : Std_DirectData.c
//	文件功能 : 点抄
//	作    者 : 
//	创建时间 : 2010年10月13日
//	项目名称 ：VerManage
//	操作系统 : 
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
typedef struct _TLcdDirectData{
	char Buf[WS_TXT_SIZE][31];
	uint8 byType;
	uint16 wMPNo;
}TLcdDirectData;
extern WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
static void OnPaint(HPARA hPara,int nPage);
static void OnKey(HPARA hPara,uint32 dwKey);
extern BOOL MP_IsValid(uint16 wMPNo);

//extern uint16 g_wLcdOldTranMpNo;
void OnPaint(HPARA hPara,int nPage)
{
uint32 dwData=0;
int nInd=0;
uint16 wSeqNo = 0;
OOP_METER_T meter_cfg={0};
TWin *pWin = GetActiveWin();
TLcdDirectData *pStr = (TLcdDirectData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	
	wSeqNo = pStr->wMPNo;
	if(MP_IsValid(wSeqNo))
	{
		uint8 arrBuf[50];
		uint16 wLen=0;
		if( GetMP698Para(wSeqNo,&meter_cfg) )
		{
			if(meter_cfg.basic.protocol == 3)//698.45
			{
				if( mpGetMeterData( wSeqNo,0x00100200,arrBuf,&wLen) )
				{
					if(arrBuf[10]==6)
						dwData = MDW(arrBuf[11],arrBuf[12],arrBuf[13],arrBuf[14]);
				}
				else
					dwData= 0xFFFFFFFF;
			}
			else
			{
				if( mpGetMeterData( wSeqNo,0x0001FF00,arrBuf,&wLen) )
				{
					dwData = DWBcd2Bin(MDW(arrBuf[3],arrBuf[2],arrBuf[1],arrBuf[0]));
				}
				else
					dwData= 0xFFFFFFFF;
			}	
			if(dwData!=0xFFFFFFFF)
			{
				DF_sprintf( pStr->Buf[nInd++], "抄表成功");
				DF_sprintf( pStr->Buf[nInd++], "当前电量: %5d.%02d",dwData/100,dwData%100);
			}
			else
			{
				DF_sprintf( pStr->Buf[nInd++], "抄表失败");
				DF_sprintf( pStr->Buf[nInd++], "当前电量: -----.--");
			}
		}
		else
			DF_sprintf( pStr->Buf[nInd++], "读参数错误");
	}
	else
	{
		DF_sprintf( pStr->Buf[nInd++], "非电能表");
	}
 	DF_sprintf( pStr->Buf[nInd++],"测量点:%03d",wSeqNo );
#if(VER_2022)
	DF_sprintf(pStr->Buf[nInd++],"地址:%02x%02x%02x%02x%02x%02x",
		       meter_cfg.basic.tsa.addr[0],meter_cfg.basic.tsa.addr[1],
		       meter_cfg.basic.tsa.addr[2],meter_cfg.basic.tsa.addr[3],
			   meter_cfg.basic.tsa.addr[4],meter_cfg.basic.tsa.addr[5]);
#else	
	DF_sprintf(pStr->Buf[nInd++],"地址:%02x%02x%02x%02x%02x%02x",
		       meter_cfg.basic.tsa.addr[5],meter_cfg.basic.tsa.addr[4],
		       meter_cfg.basic.tsa.addr[3],meter_cfg.basic.tsa.addr[2],
			   meter_cfg.basic.tsa.addr[1],meter_cfg.basic.tsa.addr[0]);
#endif			   
	DF_sprintf(pStr->Buf[nInd++], "通讯端口 %x",meter_cfg.basic.port.value);
 	if( meter_cfg.basic.protocol == 1)
		DF_sprintf(pStr->Buf[nInd++], "DL/T645_1997");
	else if( meter_cfg.basic.protocol == 2)
		DF_sprintf(pStr->Buf[nInd++], "DL/T645_2007");
	else if( meter_cfg.basic.protocol == 3)
		DF_sprintf(pStr->Buf[nInd++], "DL/T698.45");
	else if( meter_cfg.basic.protocol == 4)
		DF_sprintf(pStr->Buf[nInd++], "CJ/T-188");
	else 
		DF_sprintf(pStr->Buf[nInd++], "规约 未知");
//	g_wLcdOldTranMpNo = 0xFFFF;
}
void OnKey(HPARA hPara,uint32 dwKey)
{//屏蔽方向键
	if ( (dwKey==KEY_ESC) || (dwKey==KEY_ENT) )
		WinClose();
}

void ViewDirectData(HPARA hPara)
{
TWin *pWin = NULL;
TDCCfg *p;
TLcdDirectData *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
uint8 byI;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdDirectData) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara  = (TLcdDirectData *)( ((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT) );
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	p=&pWin->iCfg;
	p->fOnPaint	= OnPaint;
	p->fOnKey	= OnKey;
	pCfgPara->wMPNo = (uint16)(uint32)hPara;
	//byKeyCtl = 0;
	for (byI=0;byI<WS_TXT_SIZE;byI++)
	{
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	}	
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

