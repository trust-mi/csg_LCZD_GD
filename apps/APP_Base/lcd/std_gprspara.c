///////////////////////////////////////////////////////////////
//	文 件 名 : std_gprspara.c
//	文件功能 : 远程本地参数设置
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "../sys/CSG2019/CSG2019.h"
static uint8 getTypeID(int iSel);
static int getIDbyType(uint8 byPara);
static BOOL IPGetDW(char *szIP,uint32 *IpAddr);
static BOOL ChkPort(char *szPort, uint32 *dwPort);
static void OnChannelType(HPARA hObj);
static void OnTcpUdp(HPARA hObj);
static void OnWorkMode(HPARA hObj);
static void OnGetIP(HPARA hObj);
static void OnCompression(HPARA hObj);
static void OnBtnOk(HPARA hObj);
static void OnCreate(HPARA hPara);
static void OnBtnOkEx(HPARA hObj);
static void OnCreateEx(HPARA hPara);
static void FreshOperatorPara(void);

typedef struct _TLcdCommPara{
	TListCtrl lsModeMIP;
	TListCtrl lsModeBIP1;
	TListCtrl lsModeBIP2;
	TListCtrl lsTcpUdp;
	TListCtrl lsWorkMode;
	TListCtrl lsGetIP;
	TListCtrl lsCompression;
	char IPMGroup[16];
	char IPPortM[6];
	char IPBGroup1[16];
	char IPPortB1[6];
	char IPBGroup2[16];
	char IPPortB2[6];
	char SrvGroup[16];
	char SrvPort[6];
	char szApn[17];
	char szUser[33];
	char szPass[33];
	char BHostTick[4];
	char LocalIP[16];
	char LocalMask[16];
	char LocalGate[16];
	char ListenPort[6];
}TLcdCommPara;

const WIN_STRUCT g_wsSComm[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "主通道类型",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "主站IP地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "主站端口号",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "备用一类型",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "主站IP地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "主站端口号",  NULL,  NULL,  NULL, 0},

	{CT_LISTCTRL,0,10,19,  NULL,	NULL, OnChannelType,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	2,10,19,  NULL,	 NULL,  NULL, NULL, 15},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	4,10,19,  NULL,	 NULL,  NULL, NULL, 5},
	{CT_LISTCTRL,6,10,19,  NULL,	NULL, OnChannelType,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	8,10,19,  NULL,	 NULL,  NULL, NULL, 15},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,10,19,  NULL,	 NULL,  NULL, NULL, 5},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},//12

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "备用二类型",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "主站IP地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "主站端口号",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "网关或服务器",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "IP  地  址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "端  口  号",  NULL,  NULL,  NULL, 0},

	{CT_LISTCTRL,0,10,19,  NULL,	NULL, OnChannelType,  NULL, 0},//19
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	2,10,19,  NULL,	 NULL,  NULL, NULL, 15},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	4,10,19,  NULL,	 NULL,  NULL, NULL, 5},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	8,10,19,  NULL,	 NULL,  NULL, NULL, 15},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,10,19,  NULL, NULL,  NULL, NULL, 5},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},//24

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "A  P  N ",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "用 户 名",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "密    码",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "心跳周期",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,27,0, "分",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "连接模式",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "工作模式",  NULL,  NULL,  NULL, 0},
	{CT_EDIT,	0,8,21,  NULL,	 NULL,  NULL, NULL, 16},//32
	{CT_EDIT,	2,8,21,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	4,8,21,  NULL,	 NULL,  NULL, NULL, 32},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),6,8,19,  NULL,	 NULL,  NULL, NULL, 3},
	{CT_LISTCTRL,8,8,21,  NULL,	NULL, OnTcpUdp,  NULL, 0},
	{CT_LISTCTRL,10,8,21,  NULL, NULL, OnWorkMode,  NULL, 0},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},//38

	{CT_STATIC, 0|PS_ROW_CENT,1,0, "终端 I P:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,1,0, "子网掩码:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,1,0, "网关地址:",  NULL,  NULL,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),2,1,28,  NULL,	 NULL,  NULL, NULL, 15},//42
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),6,1,28,  NULL,	 NULL,  NULL, NULL, 15},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),10,1,28,  NULL,	 NULL,  NULL, NULL, 15},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},//45

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "本地  端口",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "IP获取方式",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "压缩  方式",  NULL,  NULL,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	0,10,19,  NULL,	 NULL,  NULL, NULL, 5},//49
	{CT_LISTCTRL,2,10,19,  NULL,	NULL, OnGetIP,  NULL, 0},
	{CT_LISTCTRL,4,10,19,  NULL,	NULL, OnCompression,  NULL, 0},

	{CT_BTN_OK,	9,PS_WIN_LEFT|6,6, "设置",  NULL, OnBtnOk,  NULL, 0},
	{CT_BTN_CANCEL,	9,PS_WIN_RIGT|6,6, "取消", NULL,  NULL,  NULL, 0},
};

void SetCommPara(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
TLcdCommPara *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;

	pWin->hWinVar = MemAlloc(sizeof(TLcdCommPara) + ArraySize(g_wsSComm)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdCommPara *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSComm)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[6].adwPara[1]	= (size_t)&pLcdCfg->lsModeMIP;
	pWinPara[9].adwPara[1]	= (size_t)&pLcdCfg->lsModeBIP1;
	pWinPara[19].adwPara[1]	= (size_t)&pLcdCfg->lsModeBIP2;
	pWinPara[36].adwPara[1]	= (size_t)&pLcdCfg->lsTcpUdp;
	pWinPara[37].adwPara[1]	= (size_t)&pLcdCfg->lsWorkMode;
	pWinPara[50].adwPara[1]	= (size_t)&pLcdCfg->lsGetIP;
	pWinPara[51].adwPara[1]	= (size_t)&pLcdCfg->lsCompression;

	pWinPara[7].adwPara[2]	= (size_t)(pLcdCfg->IPMGroup);
	pWinPara[8].adwPara[2]	= (size_t)(pLcdCfg->IPPortM);
	pWinPara[10].adwPara[2]	= (size_t)(pLcdCfg->IPBGroup1);
	pWinPara[11].adwPara[2]	= (size_t)(pLcdCfg->IPPortB1);
	pWinPara[20].adwPara[2]	= (size_t)(pLcdCfg->IPBGroup2);
	pWinPara[21].adwPara[2]	= (size_t)(pLcdCfg->IPPortB2);
	pWinPara[22].adwPara[2]	= (size_t)(pLcdCfg->SrvGroup);
	pWinPara[23].adwPara[2]	= (size_t)(pLcdCfg->SrvPort);
	pWinPara[32].adwPara[2]	= (size_t)(pLcdCfg->szApn);
	pWinPara[33].adwPara[2]	= (size_t)(pLcdCfg->szUser);
	pWinPara[34].adwPara[2]	= (size_t)(pLcdCfg->szPass);
	pWinPara[35].adwPara[2]	= (size_t)(pLcdCfg->BHostTick);
	pWinPara[42].adwPara[2]	= (size_t)(pLcdCfg->LocalIP);
	pWinPara[43].adwPara[2]	= (size_t)(pLcdCfg->LocalMask);
	pWinPara[44].adwPara[2]	= (size_t)(pLcdCfg->LocalGate);
	pWinPara[49].adwPara[2]	= (size_t)(pLcdCfg->ListenPort);

	p=&pWin->iCfg;
	p->fOnCreate = OnCreate;
	SetLineInfoEx(FONT16, 4, p);
	SetWinStruct( p, g_wsSComm, ArraySize(g_wsSComm), 5|MASK_PAGE_SHOW );
	WinOnActive(pWin);
}

void OnCreate(HPARA hPara)
{
TWin *pWin=GetActiveWin();
uint32	dwIPPara[3]={0};
TCSG_E000010F xPara;
TCSG_E000012F xPara2;
TLcdCommPara *pLcdCfg=(TLcdCommPara *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSComm)*sizeof(PARA_WIN_STRUCT));

    memset((uint8*)&xPara,0,sizeof(xPara));
	memset((uint8*)&xPara2,0,sizeof(xPara2));
	sys_CSGxxParaRead(0,0xE000010F,(uint8*)&xPara,sizeof(xPara));
	sys_CSGxxParaRead(0,0xE000012F,(uint8*)&xPara2,sizeof(xPara2));
	pLcdCfg->lsModeMIP.nMaxNum = 6;
	pLcdCfg->lsModeBIP1.nMaxNum = 6;
	pLcdCfg->lsModeBIP2.nMaxNum = 6;
	pLcdCfg->lsModeMIP.nSelectID = getIDbyType(xPara.masteraddr.comtype);
	pLcdCfg->lsModeBIP1.nSelectID = getIDbyType(xPara.masteraddr_1bak.comtype);
	pLcdCfg->lsModeBIP2.nSelectID = getIDbyType(xPara.masteraddr_2bak.comtype);

	pLcdCfg->lsCompression.nMaxNum	 = 2;
	pLcdCfg->lsCompression.nSelectID = xPara.compresstype;
	//主
	dwIPPara[0] = xPara.masteraddr.mAddr.IpPort.dwIP;
	dwIPPara[1] = xPara.masteraddr.mAddr.IpPort.wPort;
	DF_sprintf(pLcdCfg->IPMGroup,"%03d.%03d.%03d.%03d",HHBYTE(dwIPPara[0]),HLBYTE(dwIPPara[0]),LHBYTE(dwIPPara[0]),LLBYTE(dwIPPara[0]) );
	DF_sprintf(pLcdCfg->IPPortM,"%d",dwIPPara[1]);
	//备1
	dwIPPara[0] = xPara.masteraddr_1bak.mAddr.IpPort.dwIP;
	dwIPPara[1] = xPara.masteraddr_1bak.mAddr.IpPort.wPort;
	DF_sprintf(pLcdCfg->IPBGroup1,"%03d.%03d.%03d.%03d",HHBYTE(dwIPPara[0]),HLBYTE(dwIPPara[0]),LHBYTE(dwIPPara[0]),LLBYTE(dwIPPara[0]) );
	DF_sprintf(pLcdCfg->IPPortB1,"%d",dwIPPara[1]);
	//备2
	dwIPPara[0] = xPara.masteraddr_2bak.mAddr.IpPort.dwIP;
	dwIPPara[1] = xPara.masteraddr_2bak.mAddr.IpPort.wPort;
	DF_sprintf(pLcdCfg->IPBGroup2,"%03d.%03d.%03d.%03d",HHBYTE(dwIPPara[0]),HLBYTE(dwIPPara[0]),LHBYTE(dwIPPara[0]),LLBYTE(dwIPPara[0]));
	DF_sprintf(pLcdCfg->IPPortB2,"%d",dwIPPara[1]);
	//服务器
	dwIPPara[0] = xPara.serveraddr.dwIP;
	dwIPPara[1] = xPara.serveraddr.wPort;
	DF_sprintf(pLcdCfg->SrvGroup,"%03d.%03d.%03d.%03d",HHBYTE(dwIPPara[0]),HLBYTE(dwIPPara[0]),LHBYTE(dwIPPara[0]),LLBYTE(dwIPPara[0]));
	DF_sprintf(pLcdCfg->SrvPort,"%d",dwIPPara[1]);
	//本地IP
	DF_sprintf(pLcdCfg->LocalIP,"%03d.%03d.%03d.%03d",HHBYTE(xPara2.localip),HLBYTE(xPara2.localip),LHBYTE(xPara2.localip),LLBYTE(xPara2.localip));
	//子网掩码
	DF_sprintf(pLcdCfg->LocalMask,"%03d.%03d.%03d.%03d",HHBYTE(xPara2.mask),HLBYTE(xPara2.mask),LHBYTE(xPara2.mask),LLBYTE(xPara2.mask));
	//网关
	DF_sprintf(pLcdCfg->LocalGate,"%03d.%03d.%03d.%03d",HHBYTE(xPara2.gate),HLBYTE(xPara2.gate),LHBYTE(xPara2.gate),LLBYTE(xPara2.gate));
	//监听端口
	DF_sprintf(pLcdCfg->ListenPort,"%d",xPara2.listenport);
	//APN
	if(xPara.apn.szapn[0]==0)
		DF_sprintf(pLcdCfg->szApn,"");
	else
		memcpy(pLcdCfg->szApn,xPara.apn.szapn,sizeof(pLcdCfg->szApn)-1);
	pLcdCfg->szApn[16] = '\0';
	//USER
	if(xPara.apnname.usrname[0]==0)
		DF_sprintf(pLcdCfg->szUser,"");
	else
		memcpy(pLcdCfg->szUser,xPara.apnname.usrname,sizeof(pLcdCfg->szUser)-1);
	pLcdCfg->szUser[32] = '\0';
	//Password
	if(xPara.apnpwd.usrpwd[0]==0)
		DF_sprintf(pLcdCfg->szPass,"");
	else
		memcpy(pLcdCfg->szPass,xPara.apnpwd.usrpwd,sizeof(pLcdCfg->szPass)-1);
	pLcdCfg->szPass[32] = '\0';

	DF_sprintf(pLcdCfg->BHostTick,"%x",xPara.heart_cycle);

	pLcdCfg->lsTcpUdp.nMaxNum		= 2;
	pLcdCfg->lsTcpUdp.nSelectID		= (int)xPara.isudp;
	pLcdCfg->lsWorkMode.nMaxNum		= 3;
	pLcdCfg->lsWorkMode.nSelectID	= (int)xPara2.workmode;
	pLcdCfg->lsGetIP.nMaxNum		= 2;
	pLcdCfg->lsGetIP.nSelectID		= (int)xPara2.isautoip;
}

void OnBtnOk(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TLcdCommPara *pLcdCfg=(TLcdCommPara *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSComm)*sizeof(PARA_WIN_STRUCT));
TCSG_E000010F xPara;
TCSG_E000012F xPara2;
uint32 dwIPPara[13]={0};

	memset((uint8*)&xPara,0,sizeof(xPara));
	memset((uint8*)&xPara2,0,sizeof(xPara2));
	sys_CSGxxParaRead(0,0xE000010F,(uint8*)&xPara,sizeof(xPara));
	sys_CSGxxParaRead(0,0xE000012F,(uint8*)&xPara2,sizeof(xPara2));

	if (!IPGetDW(pLcdCfg->IPMGroup,&dwIPPara[0]))
		return;
	if (!IPGetDW(pLcdCfg->IPBGroup1,&dwIPPara[2]))
		return;
	if (!IPGetDW(pLcdCfg->LocalGate,&dwIPPara[4]))
		return;
	if (!IPGetDW(pLcdCfg->SrvGroup,&dwIPPara[5]))
		return;
	//主通道端口                              备用1端口                             服务器端口
	if ((!ChkPort(pLcdCfg->IPPortM,&dwIPPara[1])) || (!ChkPort(pLcdCfg->IPPortB1,&dwIPPara[3])) || (!ChkPort(pLcdCfg->SrvPort,&dwIPPara[6]))
		//    备用2端口                            监听端口
		|| (!ChkPort(pLcdCfg->IPPortB2,&dwIPPara[8])) || (!ChkPort(pLcdCfg->ListenPort,&dwIPPara[10])))
		return;
	if (!IPGetDW(pLcdCfg->IPBGroup2,&dwIPPara[7]))
		return;
	if (!IPGetDW(pLcdCfg->LocalIP,&dwIPPara[9]))
		return;
	if (!IPGetDW(pLcdCfg->LocalMask,&dwIPPara[11]))
		return;
	xPara.masteraddr.comtype = getTypeID(pLcdCfg->lsModeMIP.nSelectID);
	xPara.masteraddr_1bak.comtype = getTypeID(pLcdCfg->lsModeBIP1.nSelectID);
	xPara.masteraddr_2bak.comtype = getTypeID(pLcdCfg->lsModeBIP2.nSelectID);
	xPara.masteraddr.mAddr.IpPort.dwIP  = dwIPPara[0];
	xPara.masteraddr.mAddr.IpPort.wPort = dwIPPara[1];
	xPara.masteraddr_1bak.mAddr.IpPort.dwIP = dwIPPara[2];
	xPara.masteraddr_1bak.mAddr.IpPort.wPort= dwIPPara[3];
	xPara.masteraddr_2bak.mAddr.IpPort.dwIP = dwIPPara[7];
	xPara.masteraddr_2bak.mAddr.IpPort.wPort= dwIPPara[8];
	xPara.serveraddr.dwIP  = dwIPPara[5];
	xPara.serveraddr.wPort = dwIPPara[6];
	//apn
	if(pLcdCfg->szApn[0]==0)
	{
		memset(xPara.apn.szapn,0,sizeof(xPara.apn.szapn));
	}
	else
		strcpy((char*)xPara.apn.szapn,pLcdCfg->szApn);
	//user
	if (pLcdCfg->szUser[0]==0)
	{
		memset(xPara.apnname.usrname,0,sizeof(xPara.apnname.usrname));
	}
	else
		strcpy((char*)xPara.apnname.usrname,pLcdCfg->szUser);
	//pwd
	if (pLcdCfg->szPass[0]==0)
	{
		memset(xPara.apnpwd.usrpwd,0,sizeof(xPara.apnpwd.usrpwd));
	}
	else
		strcpy((char*)xPara.apnpwd.usrpwd,pLcdCfg->szPass);
	//心跳
	xPara.heart_cycle = a2i(pLcdCfg->BHostTick,strlen(pLcdCfg->BHostTick));
	xPara.heart_cycle = Bin2Bcd(xPara.heart_cycle);
	if (xPara.heart_cycle == 0)
		xPara.heart_cycle = 0x15;
	xPara.isudp = (uint8)(pLcdCfg->lsTcpUdp.nSelectID);

	xPara2.workmode = (uint8)(pLcdCfg->lsWorkMode.nSelectID);
	xPara2.listenport = dwIPPara[10];
	xPara2.localip  = dwIPPara[9];
	xPara2.mask     = dwIPPara[11];
	xPara2.gate     = dwIPPara[4];
	xPara2.isautoip = (uint8)(pLcdCfg->lsGetIP.nSelectID);

	sys_CSGxxParaWrite(0,0xE000010F,(uint8*)&xPara,sizeof(xPara));
	sys_CSGxxParaWrite(0,0xE000012F,(uint8*)&xPara2,sizeof(xPara2));
}


/**********************************************************/
/*有线网络IP地址获取方式    			       	          */
/*FF无效； 02：GPRS/CDMA；03：PSTN；04：Ethernet；		  */
/* 06：RS232/RS485；07：CSD； 08：Radio；	  	          */
/**********************************************************/
void OnChannelType(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	default :
	case 0:	p->pszMsg = "无效";		break;
	case 1:	p->pszMsg = "GPRS";		break;
	case 2:	p->pszMsg = "PSTN";		break;
	case 3:	p->pszMsg = "Ethernet";	break;
	case 4:	p->pszMsg = "RS232";	break;
	case 5:	p->pszMsg = "CSD";		break;
	case 6:	p->pszMsg = "Radio";	break;
//	default : p->pszMsg = "";   break;
	}
}

/**********************************************************/
/*TCPDP模式					  			       	          */
/*0：TCP									        	  */
/*1：UDP									  	          */
/**********************************************************/
void OnTcpUdp(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	if(p->nSelectID)
		p->pszMsg = "UDP";
	else
		p->pszMsg = "TCP";
}

/**********************************************************/
/*连接模式					  			       	          */
/*0：混合模式								        	  */
/*1：客户机模式								  	          */
/*2：服务器模式								  	          */
/**********************************************************/
void OnWorkMode(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "混合模式";break;
	case 1: p->pszMsg = "客户机模式";break;
	case 2: p->pszMsg = "服务器模式";break;
	}
}

/**********************************************************/
/*IP获取模式				  			       	          */
/*0：手动设置IP地址							        	  */
/*1：自动设置IP地址							  	          */
/**********************************************************/
void OnGetIP(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	if (p->nSelectID)
	{
		p->pszMsg = "自动设置";
	}
	else
	{
		p->pszMsg = "手动设置";
	}
}

void OnCompression(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;
	if (p->nSelectID)
	{
		p->pszMsg = "压缩";
	}
	else
	{
		p->pszMsg = "非压缩";
	}
}
//根据选择顺序获取方式定义
uint8 getTypeID(int iSel)
{
	uint8 byType = 0;
	switch(iSel)
	{
	case 1:		byType=0x02;		break;
	case 2:		byType=0x03;		break;
	case 3:		byType=0x04;		break;
	case 4:		byType=0x06;		break;
	case 5:		byType=0x07;		break;
	case 6:		byType=0x08;		break;
	case 0:
	default:	byType=0xFF;		break;
	}
	return byType;
}

int getIDbyType(uint8 byPara)
{////根据定义方式获取顺序
	int iRet = 0;
	switch(byPara)
	{
	case 2:		iRet = 1;	break;
	case 3:		iRet = 2;	break;
	case 4:		iRet = 3;	break;
	case 6:		iRet = 4;	break;
	case 7:		iRet = 5;	break;
	case 8:		iRet = 6;	break;
	case 0xFF:	iRet = 0;	break;
	default:	iRet = 0;	break;
	}
	return iRet;
}
/************************************************************************/
/* IP转换成Dword,并判断合法性                                           */
/************************************************************************/
BOOL IPGetDW(char *szIP,uint32 *IpAddr)
{
int i=0;
uint32 dwIP = 0;
uint16  wIPTmp = 0;
	for( i=0;i<4;i++)
	{
		dwIP <<= 8;
		wIPTmp = a2i(&szIP[i*4], 3);
		if( wIPTmp>= 0x100 )//检查IP每字段是否合法,如果>=256则为非法
		{
			MsgBox("提示","IP非法");
			os_Sleep(1500);
			return FALSE;
		}
		else
		{
			dwIP |= wIPTmp;
		}
	}
	*IpAddr = dwIP;
	return TRUE;
}

/************************************************************************/
/* 端口转换成Dword，并检测合法性							            */
/************************************************************************/
BOOL ChkPort(char *szPort, uint32 *dwPort)
{
uint32 dwTmp = 0;

	dwTmp = a2i(szPort,strlen(szPort));
	if((dwTmp>65535) || (dwTmp<0))
	{
		MsgBox("提示","端口非法");
		os_Sleep(1500);
		return FALSE;
	}
	*dwPort = dwTmp;
	return TRUE;
}

/**********************************************************/
// 南网扩展参数界面处理 -BEGIN
/**********************************************************/
static TListCtrl /*lsAutoApn={0,2},*/lsOperator={0,3};
static uint8 lastSelectID = 0;
/*
static char szApn_1[33],szUser_1[33],szPass_1[33];
static char szApn_2[33],szUser_2[33],szPass_2[33];
static char szApn_3[33],szUser_3[33],szPass_3[33];
static char szApn_4[33],szUser_4[33],szPass_4[33];
*/

static void OnAutoApnSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "开启";break;
	case 1: p->pszMsg = "关闭";break;
	}
}

static void OnOperatorSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "中国移动";break;
	case 1: p->pszMsg = "中国联通";break;
	case 2: p->pszMsg = "中国电信";break;
	}
	if(lastSelectID != p->nSelectID)
	{//运营商选择发生变更
		lastSelectID = p->nSelectID;
		FreshOperatorPara();
	}
}

typedef struct _TLcdCommParaEx{
	TListCtrl lsAutoApn;
	TListCtrl lsOperator;
	char IPMGroup[16];
	char IPPortM[6];
	char IPBGroup1[16];
	char IPPortB1[6];
	char IPBGroup2[16];
	char IPPortB2[6];
	char szApn_1[33];
	char szUser_1[33];
	char szPass_1[33];
	char szApn_2[33];
	char szUser_2[33];
	char szPass_2[33];
	char szApn_3[33];
	char szUser_3[33];
	char szPass_3[33];
	char szApn_4[33];
	char szUser_4[33];
	char szPass_4[33];
}TLcdCommParaEx;

const WIN_STRUCT g_wsSCommEx[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "自适应APN",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "运营商",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "通道类型(GPRS)",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "主通道地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "IP",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "端口",  NULL,  NULL,  NULL, 0},
	{CT_LISTCTRL,0,10,9,  NULL,	NULL, OnAutoApnSel,  NULL, 0},//6
	{CT_LISTCTRL,2|PS_ROW_CENT,7,12,  NULL,	NULL, OnOperatorSel,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	8,3,16,  NULL,	 NULL,  NULL, NULL, 15},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,8,11,  NULL,	 NULL,  NULL, NULL, 5},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "备用通道地址一",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "IP",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "端口",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "备用通道地址二",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "IP",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "端口",  NULL,  NULL,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	2,3,16,  NULL,	 NULL,  NULL, NULL, 15},//17
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	4,8,11,  NULL,	 NULL,  NULL, NULL, 5},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	8,3,16,  NULL,	 NULL,  NULL, NULL, 15},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,8,11,  NULL,	 NULL,  NULL, NULL, 5},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0}, //21

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "APN1",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "用户",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "密码",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "APN2",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "用户",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "密码",  NULL,  NULL,  NULL, 0},
	{CT_EDIT,	0,4,15,  NULL,	 NULL,  NULL, NULL, 32},//28
	{CT_EDIT,	2,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	4,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	6,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	8,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	10,4,15,  NULL,	 NULL,  NULL, NULL, 32},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0}, //34

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "APN3",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "用户",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "密码",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "APN4",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "用户",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "密码",  NULL,  NULL,  NULL, 0},
	{CT_EDIT,	0,4,15,  NULL,	 NULL,  NULL, NULL, 32},//41
	{CT_EDIT,	2,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	4,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	6,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	8,4,15,  NULL,	 NULL,  NULL, NULL, 32},
	{CT_EDIT,	10,4,15,  NULL,	 NULL,  NULL, NULL, 32},

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},

	{CT_BTN_OK,	4,PS_WIN_LEFT|6,6, "设置",  NULL, OnBtnOkEx,  NULL, 0},
	{CT_BTN_CANCEL,	4,PS_WIN_CENT|6,6, "取消", NULL,  NULL,  NULL, 0},
};

void Std_SetCommParaEx(HPARA hUser)
{
TWin *pWin;
TDCCfg *p;
TLcdCommParaEx *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;

	pWin=WinOpenOnDesk();
	if( NULL==pWin)
		return ;

	pWin->hWinVar = MemAlloc(sizeof(TLcdCommParaEx) + ArraySize(g_wsSCommEx)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdCommParaEx *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSCommEx)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[6].adwPara[1]	= (size_t)&pLcdCfg->lsAutoApn;
	pWinPara[7].adwPara[1]	= (size_t)&pLcdCfg->lsOperator;

	pWinPara[8].adwPara[2]	= (size_t)(pLcdCfg->IPMGroup);
	pWinPara[9].adwPara[2]	= (size_t)(pLcdCfg->IPPortM);
	pWinPara[17].adwPara[2]	= (size_t)(pLcdCfg->IPBGroup1);
	pWinPara[18].adwPara[2]	= (size_t)(pLcdCfg->IPPortB1);
	pWinPara[19].adwPara[2]	= (size_t)(pLcdCfg->IPBGroup2);
	pWinPara[20].adwPara[2]	= (size_t)(pLcdCfg->IPPortB2);
	pWinPara[28].adwPara[2]	= (size_t)(pLcdCfg->szApn_1);
	pWinPara[29].adwPara[2]	= (size_t)(pLcdCfg->szUser_1);
	pWinPara[30].adwPara[2]	= (size_t)(pLcdCfg->szPass_1);
	pWinPara[31].adwPara[2]	= (size_t)(pLcdCfg->szApn_2);
	pWinPara[32].adwPara[2]	= (size_t)(pLcdCfg->szUser_2);
	pWinPara[33].adwPara[2]	= (size_t)(pLcdCfg->szPass_2);
	pWinPara[41].adwPara[2]	= (size_t)(pLcdCfg->szApn_3);
	pWinPara[42].adwPara[2]	= (size_t)(pLcdCfg->szUser_3);
	pWinPara[43].adwPara[2]	= (size_t)(pLcdCfg->szPass_3);
	pWinPara[44].adwPara[2]	= (size_t)(pLcdCfg->szApn_4);
	pWinPara[45].adwPara[2]	= (size_t)(pLcdCfg->szUser_4);
	pWinPara[46].adwPara[2]	= (size_t)(pLcdCfg->szPass_4);

	p=&pWin->iCfg;
	p->fOnCreate = OnCreateEx;
	SetLineInfoEx(FONT16, 4, p );
	SetWinStruct( p, g_wsSCommEx, ArraySize(g_wsSCommEx), 5|MASK_PAGE_SHOW);
	WinOnActive(pWin);
}
/*
* 刷新运营商参数
*/
void FreshOperatorPara(void)
{
TWin *pWin=GetActiveWin();
TCsgCfg *pSys = pGetCsgCfg();
TCSG_E0000111 Para;
TCSG_E0000111 *pCommPara = &Para;
uint32 dwIPPara = 0;
uint16 wPortPara = 0;
TLcdCommParaEx *pLcdCfg=(TLcdCommParaEx *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSCommEx)*sizeof(PARA_WIN_STRUCT));

	pLcdCfg->lsAutoApn.nSelectID = pSys->byAutoAPN?0:1;

	memset((uint8*)&Para,0,sizeof(Para));
    if(pLcdCfg->lsOperator.nSelectID == 0)
		sys_CSGxxParaRead(0,0xE0000111,(uint8*)pCommPara,sizeof(TCSG_E0000111));
	else if(pLcdCfg->lsOperator.nSelectID == 1)
		sys_CSGxxParaRead(0,0xE0000112,(uint8*)pCommPara,sizeof(TCSG_E0000111));
	else
		sys_CSGxxParaRead(0,0xE0000113,(uint8*)pCommPara,sizeof(TCSG_E0000111));
	//主
	dwIPPara = pCommPara->CommPara.mAddr.IpPort.dwIP;
	wPortPara = pCommPara->CommPara.mAddr.IpPort.wPort;
	DF_sprintf(pLcdCfg->IPMGroup,"%03d.%03d.%03d.%03d",HHBYTE(dwIPPara),HLBYTE(dwIPPara),LHBYTE(dwIPPara),LLBYTE(dwIPPara) );
	DF_sprintf(pLcdCfg->IPPortM,"%d",wPortPara);
	//备1
	dwIPPara = pCommPara->CommPara1.mAddr.IpPort.dwIP;
	wPortPara = pCommPara->CommPara1.mAddr.IpPort.wPort;
	DF_sprintf(pLcdCfg->IPBGroup1,"%03d.%03d.%03d.%03d",HHBYTE(dwIPPara),HLBYTE(dwIPPara),LHBYTE(dwIPPara),LLBYTE(dwIPPara) );
	DF_sprintf(pLcdCfg->IPPortB1,"%d",wPortPara);
	//备2
	dwIPPara = pCommPara->CommPara2.mAddr.IpPort.dwIP;
	wPortPara = pCommPara->CommPara2.mAddr.IpPort.wPort;
	DF_sprintf(pLcdCfg->IPBGroup2,"%03d.%03d.%03d.%03d",HHBYTE(dwIPPara),HLBYTE(dwIPPara),LHBYTE(dwIPPara),LLBYTE(dwIPPara));
	DF_sprintf(pLcdCfg->IPPortB2,"%d",wPortPara);
	//APN
	memcpy(pLcdCfg->szApn_1,pCommPara->szAPN,32);
	pLcdCfg->szApn_1[32] = '\0';
	//USER
    memcpy(pLcdCfg->szUser_1,pCommPara->szUser,32);
	pLcdCfg->szUser_1[32] = '\0';
	//Password
    memcpy(pLcdCfg->szPass_1,pCommPara->szPass,32);
	pLcdCfg->szPass_1[32] = '\0';
	//APN2
	memcpy(pLcdCfg->szApn_2,pCommPara->szAPN1,32);
	pLcdCfg->szApn_2[32] = '\0';
	//USER
    memcpy(pLcdCfg->szUser_2,pCommPara->szUser1,32);
	pLcdCfg->szUser_2[32] = '\0';
	//Password
    memcpy(pLcdCfg->szPass_2,pCommPara->szPass1,32);
	pLcdCfg->szPass_2[32] = '\0';
	//APN3
	memcpy(pLcdCfg->szApn_3,pCommPara->szAPN2,32);
	pLcdCfg->szApn_3[32] = '\0';
	//USER
    memcpy(pLcdCfg->szUser_3,pCommPara->szUser2,32);
	pLcdCfg->szUser_3[32] = '\0';
	//Password
    memcpy(pLcdCfg->szPass_3,pCommPara->szPass2,32);
	pLcdCfg->szPass_3[32] = '\0';
	//APN4
	memcpy(pLcdCfg->szApn_4,pCommPara->szAPN3,32);
	pLcdCfg->szApn_4[32] = '\0';
	//USER
    memcpy(pLcdCfg->szUser_4,pCommPara->szUser3,32);
	pLcdCfg->szUser_4[32] = '\0';
	//Password
    memcpy(pLcdCfg->szPass_4,pCommPara->szPass3,32);
	pLcdCfg->szPass_4[32] = '\0';
}

void OnCreateEx(HPARA hPara)
{
    lsOperator.nSelectID = 0;

	lastSelectID = lsOperator.nSelectID;

	FreshOperatorPara();
}

void OnBtnOkEx(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TCsgCfg *pSys = pGetCsgCfg();
TCSG_E0000111 Para;
TCSG_E0000111 *pCommPara = &Para;
uint32	dwIPPara[8]={0};
TLcdCommParaEx *pLcdCfg=(TLcdCommParaEx *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSCommEx)*sizeof(PARA_WIN_STRUCT));

    memset((uint8*)&Para,0,sizeof(Para));
    if(pLcdCfg->lsOperator.nSelectID == 0)
		sys_CSGxxParaRead(0,0xE0000111,(uint8*)pCommPara,sizeof(TCSG_E0000111));
	else if(pLcdCfg->lsOperator.nSelectID == 1)
		sys_CSGxxParaRead(0,0xE0000112,(uint8*)pCommPara,sizeof(TCSG_E0000111));
	else
		sys_CSGxxParaRead(0,0xE0000113,(uint8*)pCommPara,sizeof(TCSG_E0000111));

	if (!IPGetDW(pLcdCfg->IPMGroup,&dwIPPara[0]))
		return;

	if (!IPGetDW(pLcdCfg->IPBGroup1,&dwIPPara[2]))
		return;

	if (!IPGetDW(pLcdCfg->IPBGroup2,&dwIPPara[4]))
		return;

	//主通道端口                              备用1端口                             服务器端口
	if ((!ChkPort(pLcdCfg->IPPortM,&dwIPPara[1])) || (!ChkPort(pLcdCfg->IPPortB1,&dwIPPara[3])) || (!ChkPort(pLcdCfg->IPPortB2,&dwIPPara[5])))
		return;
	pSys->byAutoAPN = pLcdCfg->lsAutoApn.nSelectID?0:1;
	pCommPara->CommPara.mAddr.IpPort.dwIP = dwIPPara[0];
	pCommPara->CommPara.mAddr.IpPort.wPort = (uint16)dwIPPara[1];
	pCommPara->CommPara1.mAddr.IpPort.dwIP = dwIPPara[2];
	pCommPara->CommPara.mAddr.IpPort.wPort = (uint16)dwIPPara[3];
	pCommPara->CommPara2.mAddr.IpPort.dwIP = dwIPPara[4];
	pCommPara->CommPara.mAddr.IpPort.wPort = (uint16)dwIPPara[5];
	//apn1
	if(pLcdCfg->szApn_1[0]==0)
		memset(pCommPara->szAPN,0,sizeof(pCommPara->szAPN));
	else
		memcpy(pCommPara->szAPN,pLcdCfg->szApn_1,32);
	//user
	if (pLcdCfg->szUser_1[0]==0)
		memset(pCommPara->szUser,0,sizeof(pCommPara->szUser));
	else
		memcpy(pCommPara->szUser,pLcdCfg->szUser_1,32);
	//password
	if (pLcdCfg->szPass_1[0]==0)
		memset(pCommPara->szPass,0,sizeof(pCommPara->szPass));
	else
		memcpy(pCommPara->szPass,pLcdCfg->szPass_1,32);

    //apn2
	if(pLcdCfg->szApn_2[0]==0)
		memset(pCommPara->szAPN1,0,sizeof(pCommPara->szAPN));
	else
		memcpy(pCommPara->szAPN1,pLcdCfg->szApn_2,32);
	//user
	if (pLcdCfg->szUser_2[0]==0)
		memset(pCommPara->szUser1,0,sizeof(pCommPara->szUser));
	else
		memcpy(pCommPara->szUser1,pLcdCfg->szUser_2,32);
	//password
	if (pLcdCfg->szPass_2[0]==0)
		memset(pCommPara->szPass1,0,sizeof(pCommPara->szPass));
	else
		memcpy(pCommPara->szPass1,pLcdCfg->szPass_2,32);

	//apn3
	if(pLcdCfg->szApn_3[0]==0)
		memset(pCommPara->szAPN2,0,sizeof(pCommPara->szAPN));
	else
		memcpy(pCommPara->szAPN2,pLcdCfg->szApn_3,32);
	//user
	if (pLcdCfg->szUser_3[0]==0)
		memset(pCommPara->szUser2,0,sizeof(pCommPara->szUser));
	else
		memcpy(pCommPara->szUser2,pLcdCfg->szUser_3,32);
	//password
	if (pLcdCfg->szPass_3[0]==0)
		memset(pCommPara->szPass2,0,sizeof(pCommPara->szPass));
	else
		memcpy(pCommPara->szPass2,pLcdCfg->szPass_3,32);

	//apn4
	if(pLcdCfg->szApn_4[0]==0)
		memset(pCommPara->szAPN3,0,sizeof(pCommPara->szAPN));
	else
		memcpy(pCommPara->szAPN3,pLcdCfg->szApn_4,32);
	//user
	if (pLcdCfg->szUser_4[0]==0)
		memset(pCommPara->szUser3,0,sizeof(pCommPara->szUser));
	else
		memcpy(pCommPara->szUser3,pLcdCfg->szUser_4,32);
	//password
	if (pLcdCfg->szPass_4[0]==0)
		memset(pCommPara->szPass3,0,sizeof(pCommPara->szPass));
	else
		memcpy(pCommPara->szPass3,pLcdCfg->szPass_4,32);
//	FreshPara(FLAG_SYS_CSG);
}
