///////////////////////////////////////////////////////////////
//	文 件 名 : ViewModule.c 
//	文件功能 : 模块信息显示
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "Sdistributor.h"
#include "module.h"
#include "appm.h"
#include "csgFunc.h"

void ViewPowerStatis(void);
void ViewProgramStatus(void);
void ViewYXstat();
static void ViewTerminalStatusWord(int nPage);
static void ViewNetStatus(int nPage);
static void ViewSysInfo(int nPage);
static void ViewLocalModuleInfo(void);
static void OnPaint(HPARA hPara,int nPage);

extern uint8 sys_CSGxxParaRead(uint16 mNo,uint32 dataid,uint8 *pData,uint32 size);
extern BOOL sys_ReadAI(uint32 dwNo,uint32 *pdwVal);
extern BOOL GetCardType(uint8 *pbyCardType);
extern BOOL JC_GetVersion(char *version,char *hardVer,char *softver);

extern TVars gVars;
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

static char *szNetMode[] = {" "," ","2G","3G","4G"};
static char *szIsp[] = {" ","中国移动","中国联通","中国电信"};
static int nFuncType;

char *szComType[6] = 
{
	"其     他",
	"窄     带",
	"宽     带",
	"无     线",
	"窄带+无线",
	"宽带+无线"
};
typedef struct TLcdViewInfo{
	char Buf[WS_TXT_SIZE][31];
}TLcdViewInfo;
//////////////////////////////////////////////////////////////
void ViewModule(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TLcdViewInfo *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	nFuncType = (int)(size_t)hUser;
	p->fOnPaint = OnPaint;
	p->fOnTimeOut	= StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TLcdViewInfo) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdViewInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

void OnPaint(HPARA hPara,int nPage)
{
	switch (nFuncType)
	{
	case LCD_VS_NET:		ViewNetStatus(nPage);			break;
	case LCD_VS_SYS:		ViewSysInfo(nPage);				break;
	case LCD_VS_STST:		ViewTerminalStatusWord(nPage);	break;
	case LCD_VS_PC:			ViewPowerStatis();				break;
	case LCD_VS_MODUINFO:	ViewLocalModuleInfo();			break;
	case LCD_VS_PROG_STA:	ViewProgramStatus();			break;
	}
}

/*---------------------------------------------------------------------*/
/* 查看终端无线状态		        									   */
/*---------------------------------------------------------------------*/
void ViewNetStatus(int nPage)
{
TWin *pWin=GetActiveWin();
TLcdViewInfo *pCfg=(TLcdViewInfo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
uint32 ipAddr;
uint8 signal,status,netMode,ispInfo;

	SetPageMax(2);
	SetTxtStyle( 0, PS_WIN_LEFT|0 );
	SetLineInfo( FONT16, 1 );
	
	if (nPage == 0)
	{
		strcpy(pCfg->Buf[nIndx++],"        拨号信息");

		if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),0,(HPARA)&status,sizeof(uint8)))
			status = e_dist_chl_null;
		if(status == e_dist_chl_online)
			DF_sprintf(pCfg->Buf[nIndx++],"拨号状态:在线");
		else if(status == e_dist_chl_ready)
			DF_sprintf(pCfg->Buf[nIndx++],"拨号状态:就绪");
		else
			DF_sprintf(pCfg->Buf[nIndx++],"拨号状态:离线");

		if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),3,(HPARA)&ipAddr,sizeof(uint32)))
			ipAddr = 0;
		DF_sprintf(pCfg->Buf[nIndx++],"IP  地址:%d.%d.%d.%d",HHBYTE(ipAddr),HLBYTE(ipAddr),LHBYTE(ipAddr),LLBYTE(ipAddr));

		if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),2,(HPARA)&signal,sizeof(uint8)))
			signal = 0;
		DF_sprintf(pCfg->Buf[nIndx++],"信号强度:%u",signal);

		if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),1,(HPARA)&netMode,sizeof(uint8)))
			netMode = e_dist_net_nul;
		if((netMode<e_dist_net_nul)||(netMode>e_dist_net_5g))
			netMode = e_dist_net_nul;
		DF_sprintf(pCfg->Buf[nIndx++],"注册网络:%s",szNetMode[netMode]);

		if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),4,(HPARA)&ispInfo,sizeof(uint8)))
			ispInfo = e_dist_isp_other;
		if((ispInfo<e_dist_isp_other)||(ispInfo > e_dist_isp_chinaTelecom))
			ispInfo = e_dist_isp_other;
		DF_sprintf(pCfg->Buf[nIndx++],"运 营 商:%s",szIsp[ispInfo]);
	}
	else if (nPage == 1)
	{
		char szTmp[33];

		strcpy(pCfg->Buf[nIndx++],"        网络信息");
		memset(szTmp,0,sizeof(szTmp));
		link_getData(MDW2(PORT_SERIAL,MW(0,12)),5,szTmp,sizeof(szTmp)-1);
		DF_sprintf(pCfg->Buf[nIndx++],"IMSI :%s",szTmp);

		memset(szTmp,0,sizeof(szTmp));
		link_getData(MDW2(PORT_SERIAL,MW(0,12)),6,szTmp,sizeof(szTmp)-1);
		DF_sprintf(pCfg->Buf[nIndx++],"ICCID:%s",szTmp);

		memset(szTmp,0,sizeof(szTmp));
		link_getData(MDW2(PORT_SERIAL,MW(0,12)),7,szTmp,sizeof(szTmp)-1);
		DF_sprintf(pCfg->Buf[nIndx++],"IMEI :%s",szTmp);

		memset(szTmp,0,sizeof(szTmp));
		link_getData(MDW2(PORT_SERIAL,MW(0,12)),8,szTmp,sizeof(szTmp)-1);
		DF_sprintf(pCfg->Buf[nIndx++],"Phone:%s",szTmp);
	}
}

/*---------------------------------------------------------------------*/
/* 查看终端版本信息													   */
/*---------------------------------------------------------------------*/
void ViewSysInfo(int nPage)
{
TWin *pWin=GetActiveWin();
TLcdViewInfo *pCfg=(TLcdViewInfo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx=0;
TTime tTime;
uint8 SN[6];
uint32 dwVersion;
static uint8 byOne = 0;
char data[75];

#ifdef FUNC_LVTS
uint8 modulenPage=11;//多三个分支模组
uint8 pageSize = 12;
#else
uint8 modulenPage=8;
uint8 pageSize = 9;
#endif

	SetTxtStyle( 0, 1|PS_WIN_LEFT );
	pageSize += appInfo_getNum();//app数量
	SetPageMax(pageSize);
	SetLineInfo( FONT16, 1 );
	if(nPage == 0)
	{
		DF_sprintf(pCfg->Buf[nIndx++],"    终端版本信息");
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
		{
			uint16 code = FACTORY_CODE;

			if(0xDF00 == FACTORY_CODE)
				DF_sprintf(pCfg->Buf[nIndx++],"厂商编码:DF00");
			else
				DF_sprintf(pCfg->Buf[nIndx++],"厂商编码:%04X(%c%c)",code,HIBYTE(code),LOBYTE(code));
		}
#else
		nIndx ++;
#endif
		
		if (byOne == 0)
		{
			if (JC_GetVersion(gVars.MeterVer.ver,gVars.MeterVer.hardVer,gVars.MeterVer.softver))
			{
				byOne = 1;
			}
		}
		get_terminalVer(&dwVersion,&tTime);

		DF_sprintf(pCfg->Buf[nIndx++],"应用版本:V%u.%u.%u",HHBYTE(dwVersion),HLBYTE(dwVersion),LHBYTE(dwVersion));
		
		DF_sprintf(pCfg->Buf[nIndx++],"硬件版本:%s",gVars.MeterVer.hardVer);

		DF_sprintf(pCfg->Buf[nIndx++],"计量版本:%s",gVars.MeterVer.softver);

		DF_sprintf(pCfg->Buf[nIndx++],"发布日期:%04u-%02u-%02u %02u:%02u",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min);
		
		if(MUSER == MAR_GUANG_DONG)
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:YGD ");
		else if(MUSER == MAR_SHEN_ZHEN)
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:SSZ ");
		else if(MUSER == MAR_GUI_ZHOU)
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:QGZ ");
		else if(MUSER == MAR_GUANG_XI)
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:GGX ");
		else if(MUSER == MAR_YUN_NAN)
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:YYN ");
		else if(MUSER == MAR_GUANG_ZHOU)
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:SGZ ");
		else if(MUSER == MAR_HAI_NAN)
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:QHN ");
		else
			DF_sprintf(pCfg->Buf[nIndx++],"用户类型:NFDW ");
	}
	else if(nPage == 1)
	{
		int32 nVol;
		uint8 buf[13];
		DF_sprintf(pCfg->Buf[nIndx++],"        系统信息");
		nIndx ++;

		sysCSGGetMac(buf,sizeof(buf));
		if(buf[0] >= 1)
			DF_sprintf(pCfg->Buf[nIndx++],"eth0 MAC:%02X:%02X:%02X:%02X:%02X:%02X",buf[6],buf[5],buf[4],buf[3],buf[2],buf[1]);
		else
			DF_sprintf(pCfg->Buf[nIndx++],"eth0 MAC:");
		if(buf[0]>=2)
			DF_sprintf(pCfg->Buf[nIndx++],"eth1 MAC:%02X:%02X:%02X:%02X:%02X:%02X",buf[12],buf[11],buf[10],buf[9],buf[8],buf[7]);
		else
			DF_sprintf(pCfg->Buf[nIndx++],"eth1 MAC:");
		Sec2Time(gVars.dwStartUpTime, &tTime);
		DF_sprintf(pCfg->Buf[nIndx++],"启动时间:%04d-%02d-%02d %02d:%02d",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min);

		if (sys_CSGxxParaRead(0,0xE0800050,SN,sizeof(SN)) == CSG_PARAM_SUCCESS)
			DF_sprintf(pCfg->Buf[nIndx++],"表    号:%02u%02u%02u%02u%02u%02u",SN[5],SN[4],SN[3],SN[2],SN[1],SN[0]);
		else
			DF_sprintf(pCfg->Buf[nIndx++],"表    号:000000000000");

		if (mpReadAI(2000,0,&nVol))
			DF_sprintf(pCfg->Buf[nIndx++],"辅助电源:%u.%u V",nVol/10,nVol%10);
		else
			DF_sprintf(pCfg->Buf[nIndx++],"辅助电源:xxx.x V");		
	}
	else if(nPage == 2)
	{
		DF_sprintf(pCfg->Buf[nIndx++],"        协议版本");
		nIndx ++;
		
		if (MTP_PRO_VER == CSG_PROTOCOL_1901)
			DF_sprintf(pCfg->Buf[nIndx++],"上行通信协议版本:Q/CSG-2019");
		else
			DF_sprintf(pCfg->Buf[nIndx++],"上行通信规约版本:Q/CSG-2024");		
		DF_sprintf(pCfg->Buf[nIndx++],"远程通信协议版本:Q/CSG-2019");		
		DF_sprintf(pCfg->Buf[nIndx++],"本地通信协议版本:Q/CSG-2019");
		DF_sprintf(pCfg->Buf[nIndx++],"额定电压:%u.%u",gVars.ACSCfg.wStdVolt/10,gVars.ACSCfg.wStdVolt%10);
		DF_sprintf(pCfg->Buf[nIndx++],"脉冲常数:%u",gVars.ACSCfg.wConst);
	}
	else if((nPage >= 3)&&(nPage <= modulenPage))
	{ 
		uint8 index = nPage-3;
		uint8 func = module_getType(index);
		uint8 status = module_getStatus(index);

		DF_sprintf(pCfg->Buf[nIndx++],"    第%d模块信息",index+1);
		if(status)
		{
			if(func == MODULE_TYPE_LOCAL)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","本地通信");
			else if(func == MODULE_TYPE_RS485)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","RS-485通信");
			else if(func == MODULE_TYPE_YX)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","遥信脉冲");
			else if(func == MODULE_TYPE_CAN)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","CAN通信");
			else if(func == MODULE_TYPE_MBUS)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","M-Bus通信");
			else if(func == MODULE_TYPE_CTRL)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","控制");
			else if(func == MODULE_TYPE_MNL)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","模拟量采集");
			else if(func == MODULE_TYPE_RS232)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","RS-232通信");
			else if((func == MODULE_TYPE_RMCTRL)||(func == MODULE_TYPE_RMDATA))
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","远程通信");
			else if(func == MODULE_TYPE_FZ)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","分支监测");
			else if(func == MODULE_TYPE_BAT)
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","后备电池");
			else
				DF_sprintf(pCfg->Buf[nIndx++],"模块类型:未知%d模块",func);
		}
		else
			DF_sprintf(pCfg->Buf[nIndx++],"模块类型:%s","未插入");
		
		memset(data,0,sizeof(data));
		module_getIndexInfo(index,0,data,3);
		DF_sprintf(pCfg->Buf[nIndx++],"厂商代码:%s",data);	

		if(status == 0)
			DF_sprintf(pCfg->Buf[nIndx++],"版    本:");
		else
		{
			memset(data,0,sizeof(data));
			module_getIndexInfo(index,1,data,2);
			DF_sprintf(pCfg->Buf[nIndx++],"版    本:%02X%02X",data[0],data[1]);
		}		

		if(status == 0)
			DF_sprintf(pCfg->Buf[nIndx++],"版本日期:");
		else
		{
			memset(data,0,sizeof(data));
			module_getIndexInfo(index,2,data,3);
			DF_sprintf(pCfg->Buf[nIndx++],"版本日期:%02X%02X%02X",data[0],data[1],data[2]);
		}
		
		memset(data,0,sizeof(data));
		module_getIndexInfo(index,3,data,25);
		DF_sprintf(pCfg->Buf[nIndx++],"模块型号:%s",data);
		
		memset(data,0,sizeof(data));
		module_getIndexInfo(index,4,data,3);
		DF_sprintf(pCfg->Buf[nIndx++],"模块芯片:%s",data);
		
		memset(data,0,sizeof(data));
		module_getIndexInfo(index,5,data,25);
		DF_sprintf(pCfg->Buf[nIndx++],"模块ID:%s",data);		
	}
	else
	{//app版本
#ifdef FUNC_LVTS
		uint8 index = nPage - 12;
#else
		uint8 index = nPage - 9;
#endif
		char szTmp[32];
		uint32 mem;
		uint16 cpu;
		uint8 status;

		if(appInfo_getInfo(index,0,szTmp,sizeof(szTmp)))
			DF_sprintf(pCfg->Buf[nIndx++],"名 称: %s",szTmp);
		if(appInfo_getInfo(index,2,szTmp,sizeof(szTmp)))
			DF_sprintf(pCfg->Buf[nIndx++],"版 本: %s",szTmp);
		if(appInfo_getInfo(index,3,szTmp,sizeof(szTmp)))
			DF_sprintf(pCfg->Buf[nIndx++],"日 期: %s",szTmp);
		if(appInfo_getInfo(index,4,(HPARA)&status,sizeof(status)))
			DF_sprintf(pCfg->Buf[nIndx++],"状 态: %s",status?"run":"stop");
		if(appInfo_getInfo(index,6,(HPARA)&mem,sizeof(mem)))
			DF_sprintf(pCfg->Buf[nIndx++],"内 存: %d KB",mem);
		if(appInfo_getInfo(index,5,(HPARA)&cpu,sizeof(cpu)))
			DF_sprintf(pCfg->Buf[nIndx++],"C P U: %d.%02d %%",cpu/100,cpu%100);
		if(appInfo_getInfo(index,1,szTmp,sizeof(szTmp)))
		{
			DF_sprintf(pCfg->Buf[nIndx++],"APPID:");
			DF_sprintf(pCfg->Buf[nIndx++],"%s",szTmp);
		}
	}
}
/*---------------------------------------------------------------------*/
/* 查看遥信状态   													   */
/*---------------------------------------------------------------------*/
void ViewYXstat(void)
{
TWin *pWin=GetActiveWin();
TLcdViewInfo *pCfg=(TLcdViewInfo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
uint8 byInd=0;
char szTitle[32],szStat[32];
uint32 valid,data;
uint8 num,i,j;
char szTmp[4];


	SetStatus(0,PS_WIN_CENT,"开关状态");
	SetTxtStyle(0, 0|PS_WIN_LEFT);
	memset(szTitle,0,sizeof(szTitle));
	memset(szStat,0,sizeof(szStat));

	valid = yx_sysStatus(&data);
	num=0;
	for (i=0;i<32;i++)
	{
		if(valid&(1<<i))
			num++;
	}
	for (i=0;i<3;i++)
	{
		memset(szTitle,0,sizeof(szTitle));
		memset(szStat,0,sizeof(szStat));
		for (j=i*10;j<min(10*(i+1),num);j++)
		{
			if (j==0)
			{
				strcat(szTitle,"门 ");
			}
			else
			{
				DF_sprintf(szTmp,"%02d ",j);
				strcat(szTitle,szTmp);
			}
			if(data&(1<<j))
				strcat(szStat,"\1p ");									//分		
			else
				strcat(szStat,"\1o ");									//合
		}
		DF_sprintf(pCfg->Buf[byInd++],szTitle);
		DF_sprintf(pCfg->Buf[byInd++],szStat);
	}
}

void ViewTerminalStatusWord(int nPage)
{
	TWin *pWin=GetActiveWin();
	TLcdViewInfo *pCfg=(TLcdViewInfo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint8 status = 0;
	uint8 nIndx = 0;
	
	SetPageMax(3);
	SetTxtStyle(0,PS_WIN_LEFT);
	if (nPage == 0)
	{
		ViewYXstat();
	}
	else if (nPage == 1)
	{
		SetStatus(0,PS_WIN_CENT,"遥信状态");
		status = LOBYTE(sysTerStatus());
		DF_sprintf(pCfg->Buf[nIndx++], "计量    柜: %s", status&BIT0?"门开":"门闭" );
		DF_sprintf(pCfg->Buf[nIndx++], "端子    盖: %s", status&BIT1?"门开":"门闭" );
		DF_sprintf(pCfg->Buf[nIndx++], "本      体: %s", status&BIT2?"门开":"门闭" );
		DF_sprintf(pCfg->Buf[nIndx++], "第一轮开关: %s", status&BIT3?"合":"分" );
		DF_sprintf(pCfg->Buf[nIndx++], "第二轮开关: %s", status&BIT4?"合":"分" );
		DF_sprintf(pCfg->Buf[nIndx++], "第三轮开关: %s", status&BIT5?"合":"分" );
		DF_sprintf(pCfg->Buf[nIndx++], "第四轮开关: %s", status&BIT6?"合":"分" );
	}
	else if(nPage == 2)
	{
		SetStatus(0,PS_WIN_CENT,"遥控状态");
		status = HIBYTE(sysTerStatus());
		DF_sprintf(pCfg->Buf[nIndx++], "电控  状态: %s", status&BIT0?"投入":"解除" );
		DF_sprintf(pCfg->Buf[nIndx++], "功控  状态: %s", status&BIT1?"投入":"解除" );
		DF_sprintf(pCfg->Buf[nIndx++], "遥控  状态: %s", status&BIT2?"投入":"解除" );
		DF_sprintf(pCfg->Buf[nIndx++], "第一轮开关: %s", status&BIT3?"合":"分" );
		DF_sprintf(pCfg->Buf[nIndx++], "第二轮开关: %s", status&BIT4?"合":"分" );
		DF_sprintf(pCfg->Buf[nIndx++], "第三轮开关: %s", status&BIT5?"合":"分" );
		DF_sprintf(pCfg->Buf[nIndx++], "第四轮开关: %s", status&BIT6?"合":"分" );
		DF_sprintf(pCfg->Buf[nIndx++], "保电  状态: %s", status&BIT7?"投入":"解除" );
	}
}

void ViewPowerStatis(void)
{
TWin *pWin=GetActiveWin();
TLcdViewInfo *pCfg=(TLcdViewInfo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
uint32 dwData=0;
	
	SetTxtStyle( 0, 0|PS_WIN_LEFT );
	sys_ReadRSta(7,0,&dwData);
	DF_sprintf(pCfg->Buf[nIndex++],"  当日当月停电统计");
	DF_sprintf(pCfg->Buf[nIndex++],"    ");
	DF_sprintf(pCfg->Buf[nIndex++],"当日停电次数:%05d次",dwData);
	sys_ReadRSta(6,0,&dwData);
	DF_sprintf(pCfg->Buf[nIndex++],"累计时间:    %05d分",dwData);
	DF_sprintf(pCfg->Buf[nIndex++],"    ");
	sys_ReadRSta(7,1,&dwData);
	DF_sprintf(pCfg->Buf[nIndex++],"当月停电次数:%05d次",dwData);
	sys_ReadRSta(6,1,&dwData);
	DF_sprintf(pCfg->Buf[nIndex++],"累计时间:    %05d分",dwData);
}

void ViewLocalModuleInfo(void)
{
TWin *pWin=GetActiveWin();
TLcdViewInfo *pCfg=(TLcdViewInfo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd=0;
uint8 data[25];
uint8 index = module_getFunIndex(MODULE_TYPE_LOCAL,1);
uint16 nodeNum=0;
	
	SetTxtStyle(0, 0|PS_WIN_LEFT);
	SetLineInfo( FONT16, 2 );

	memset(data,0,sizeof(data));
	module_getIndexInfo(index,0,data,3);
	DF_sprintf(pCfg->Buf[nInd++],"厂商代码:%s",data);	
	
	memset(data,0,sizeof(data));
	module_getIndexInfo(index,1,data,2);
	DF_sprintf(pCfg->Buf[nInd++],"版    本:%02X%02X",data[0],data[1]);
	
	memset(data,0,sizeof(data));
	module_getIndexInfo(index,2,data,3);
	DF_sprintf(pCfg->Buf[nInd++],"版本日期:%02X%02X%02X",data[0],data[1],data[2]);
	
	nodeNum = csg_mp_GetNumInPort(0x1F,NULL);
	nodeNum += csg_mp_GetNumInPort(0x20,NULL);
	DF_sprintf(pCfg->Buf[nInd++],"节点数量:%d",nodeNum);
	DF_sprintf(pCfg->Buf[nInd++],"通信方式:%s","宽带");
}

void ViewProgramStatus(void)
{
TWin *pWin=GetActiveWin();
TLcdViewInfo *pCfg=(TLcdViewInfo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
TSysData *pSysData = pGetSysData();
int nIndex = 0;
	
	SetTxtStyle( 0, 0|PS_WIN_LEFT );
	DF_sprintf(pCfg->Buf[nIndex++],"          编程状态");
	nIndex +=2;
	
	if (pSysData->Program.byStatus == 0x5A)
		DF_sprintf(pCfg->Buf[nIndex++],"           开 启");
	else
		DF_sprintf(pCfg->Buf[nIndex++],"           关 闭");
	
}
