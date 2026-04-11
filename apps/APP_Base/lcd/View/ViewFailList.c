///////////////////////////////////////////////////////////////
//	文 件 名 : ViewFailList.c 
//	文件功能 : 失败列表
//	作    者 : 终端软件
//	创建时间 : 2025年10月27日
//	项目名称 ：南网基础应用
//	操作系统 : 
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#define MAX_PAGE_NUM	6		//每屏显示的最大条数
extern uint32 g_dwLcdMins;
extern WIN_STRUCT g_hplc_wsTxt[WS_TXT_SIZE];
extern BOOL csg_GetMPAddr(uint16 mpno,TSA *saa);
static void OnPaint(HPARA hPara,int nPage);
TDCCfg *p;

void FailListView(HPARA hPara)
{
	TWin *pWin = NULL;
	
	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnTimeOut	= StdTimeOut;
	p->fOnPaint = OnPaint;
	SetWinStruct(p,g_hplc_wsTxt,ArraySize(g_hplc_wsTxt),1);
	SetLineInfoEx(FONT16,1,p);
	WinOnActive(pWin);
}

static void OnPaint(HPARA hPara,int nPage)
{
	TSA sa;
	uint16 failNum;
	uint16 mpList[6];
	uint8 i,listNum,index=0;

	failNum = getFailNum(0,FALSE);
	if(failNum)
	{
		SetPageMax((failNum+5)/6);
		listNum = (uint8)getFailList((uint16)(nPage*6),mpList,6);

		DF_sprintf(g_hplc_wsTxt[index++].szBuf,"失败节点数量(%d)",failNum);
		for (i=0;i<listNum;i++)
		{
			csg_GetMPAddr(mpList[i],&sa);
			DF_sprintf(g_hplc_wsTxt[index++].szBuf,"%03u-%02X%02X%02X%02X%02X%02X",mpList[i],sa.addr[5],sa.addr[4],sa.addr[3],sa.addr[2],sa.addr[1],sa.addr[0]);
		}
	}
	else
	{
		SetPageMax(1);
		DF_sprintf(g_hplc_wsTxt[2].szBuf, "无失败电能表" );
	}
}




