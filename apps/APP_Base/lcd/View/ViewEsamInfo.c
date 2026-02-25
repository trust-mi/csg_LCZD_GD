///////////////////////////////////////////////////////////////
//	文 件 名 : ViewEsamInfo.c
//	文件功能 : 查看esam信息
//	作    者 : 终端软件
//	创建时间 : 2025年10月28日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern WIN_STRUCT g_hplc_wsTxt[WS_TXT_SIZE];
extern BOOL TESAM_GetEsamInfoAll(uint8 *pInfo);
static void OnPaint(HPARA hPara,int nPage);
static void OnCreate(HPARA hPara);
typedef	struct _esaminfo{
	uint8   esamSn[8];
	uint8   esamVer[4];
	uint8   keyVer[16];
	uint8   certVer[2];
	uint8   reportCounter[4];
	uint8   remain[4];
	uint8   offlineCounter[4];
	uint8   terSn[16];
	uint8   masSn[16];
}PACK EsamInfo;
uint8 data[75];	

void ViewEsamInfo(HPARA hPara)
{
TWin *pWin = NULL;
TDCCfg *p;

	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnTimeOut	= StdTimeOut;
	p->fOnCreate  = OnCreate;
	p->fOnPaint = OnPaint;
	SetWinStruct(p,g_hplc_wsTxt,ArraySize(g_hplc_wsTxt),1);
	SetLineInfoEx(FONT16,2,p);
	WinOnActive(pWin);
}

void OnCreate(HPARA hPara)
{
	memset(data,0,sizeof(data));
	if (TESAM_GetEsamInfoAll(data))
	{
		SetPageMax(2);
	}
	else
	{
		MsgBoxAutoClose("提示","获取失败!",2);
		SetPageMax(1);
	}
}

static void OnPaint(HPARA hPara,int nPage)
{
	int nIndx = 0;
	uint8 *bytmp;
	EsamInfo *pCSG_E0010181 = (EsamInfo *)data;
	SetTxtStyle(0,PS_WIN_CENT);
	SetLineInfo(FONT16,1);
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"安全信息");
	if (nPage == 0)
	{
		bytmp = pCSG_E0010181->esamSn;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"esam序列号:%02X%02X%02X%02X%02X%02X%02X%02X",bytmp[0],bytmp[1],bytmp[2],bytmp[3],bytmp[4],bytmp[5],bytmp[6],bytmp[7]);
		bytmp = pCSG_E0010181->esamVer;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"esam版本号:%02X%02X%02X%02X%",bytmp[0],bytmp[1],bytmp[2],bytmp[3]);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"对称密钥版本");
		bytmp = pCSG_E0010181->keyVer;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%02X%02X%02X%02X%02X%02X%02X%02X",bytmp[0],bytmp[1],bytmp[2],bytmp[3],bytmp[4],bytmp[5],bytmp[6],bytmp[7]);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%02X%02X%02X%02X%02X%02X%02X%02X",bytmp[8],bytmp[9],bytmp[10],bytmp[11],bytmp[12],bytmp[13],bytmp[14],bytmp[15]);
	}
	else if (nPage == 1)
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"终端证书序列号");
		bytmp = pCSG_E0010181->terSn;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%02X%02X%02X%02X%02X%02X%02X%02X",bytmp[0],bytmp[1],bytmp[2],bytmp[3],bytmp[4],bytmp[5],bytmp[6],bytmp[7]);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%02X%02X%02X%02X%02X%02X%02X%02X",bytmp[8],bytmp[9],bytmp[10],bytmp[11],bytmp[12],bytmp[13],bytmp[14],bytmp[15]);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"主站证书序列号");
		bytmp = pCSG_E0010181->masSn;
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%02X%02X%02X%02X%02X%02X%02X%02X",bytmp[0],bytmp[1],bytmp[2],bytmp[3],bytmp[4],bytmp[5],bytmp[6],bytmp[7]);
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%02X%02X%02X%02X%02X%02X%02X%02X",bytmp[8],bytmp[9],bytmp[10],bytmp[11],bytmp[12],bytmp[13],bytmp[14],bytmp[15]);
	}
}

