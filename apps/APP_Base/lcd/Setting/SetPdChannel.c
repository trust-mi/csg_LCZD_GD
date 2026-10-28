///////////////////////////////////////////////////////////////
//	文 件 名 : SetPdChannel.c 
//	文件功能 : 配电通道设置
//	作    者 : 终端软件
//	创建时间 : 2025年11月01日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "cJSON.h"
#include "csgFunc.h"
#ifdef SOFTWARE_PLAT_EULER
#if(APP_SEL == APP_STTU)
extern void CheckPass( FV_H fvh ,HPARA hPara);
static void OnBtnOk(HPARA hObj);
static void OnCreate(HPARA hObj);
void OnChannelSel(HPARA hObj);
void OnIptypeSel(HPARA hObj);
extern BOOL get_romateRoute(uint8 type,char *ip,char *maskLen,char *ipType,char *gateway,char *mastPort,char *port);
extern BOOL set_romateRoute(uint8 type,char *ip,char *maskLen,char *ipType,char *gateway,char *mastPort,char *port);

static uint8 routeType = 0;
typedef struct _TSetPdChanel{
	TListCtrl channeltype;
	TListCtrl iptype;
	char ipaddr[46];
	char port[6];
	char prefixLen[4];
	char gateway[46];
}TSetPdChanel;

static const WIN_STRUCT g_wsSTC[] = 
{
	{CT_STATIC,   0|PS_ROW_CENT,0,0, "通道端口:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   2|PS_ROW_CENT,0,0, "IP类型:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   4|PS_ROW_CENT,0,0, "主站IP:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   8|PS_ROW_CENT,0,0, "主站端口:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   10|PS_ROW_CENT,0,0, "子网掩码:",  NULL,  NULL,  NULL, 0},
	
	{(CTRL_TYPE)(CT_LISTCTRL),	0,12,5,NULL,	 NULL,	OnChannelSel,	NULL, 0},
	{(CTRL_TYPE)(CT_LISTCTRL),	2,12,5,NULL,	 NULL,	OnIptypeSel,	NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IPS),	6,0,28,  NULL,	 NULL,  NULL, NULL, 45},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	8,12,6,  NULL,	 NULL,  NULL, NULL, 5},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,12,4,  NULL,	 NULL,  NULL, NULL, 3},

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},

	{CT_STATIC,   0|PS_ROW_CENT,0,0, "网关:",  NULL,  NULL,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IPS),	2,0,28,NULL,	 NULL,	NULL,	NULL, 45},
	{CT_BTN,	8,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	8,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

void _SetPDChannel(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TSetPdChanel *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	routeType = (uint8)(size_t)hUser;
	pWin->hWinVar = MemAlloc(sizeof(TSetPdChanel) + ArraySize(g_wsSTC)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TSetPdChanel *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSTC)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[5].adwPara[1]	= (size_t)&pLcdCfg->channeltype;
	pWinPara[6].adwPara[1]	= (size_t)&pLcdCfg->iptype;
	pWinPara[7].adwPara[2]	= (size_t)pLcdCfg->ipaddr;
	pWinPara[8].adwPara[2]	= (size_t)pLcdCfg->port;
	pWinPara[9].adwPara[2]	= (size_t)pLcdCfg->prefixLen;
	pWinPara[12].adwPara[2]	= (size_t)pLcdCfg->gateway;

	pLcdCfg->channeltype.nMaxNum = 4;
	pLcdCfg->channeltype.nSelectID = 0;

	pLcdCfg->iptype.nMaxNum = 2;
	pLcdCfg->iptype.nSelectID = 0;

	p->fOnCreate = OnCreate;
	SetWinStruct(p, g_wsSTC, ArraySize(g_wsSTC),2);
	WinOnActive(pWin);
}

int _switch_iptype(char *iptype, int32 *nselect, bool b12)
{
    if (iptype == NULL || nselect == NULL)
        return -1;
    if (b12)
    {
        if (strcmp(iptype, "ipv4") == 0)
            *nselect = 0;
        else if (strcmp(iptype, "ipv6") == 0)
            *nselect = 1;
        else
            return -1;
    }
    else
    {
        switch (*nselect)
        {
		case 0:memcpy(iptype, "ipv4", 4);break;
		case 1:memcpy(iptype, "ipv6", 4);break;
		default:return -1;
        }
        iptype[4] = '\0';
    }
    return 0;
}

int _switch_channel(char *channel, int32 *nselect, bool b12)
{
    if (channel == NULL || nselect == NULL)
        return -1;
	
    if (b12)
    {
        if (strcmp(channel, "ppp0") == 0)
            *nselect = 0;
        else if (strcmp(channel, "ppp1") == 0)
            *nselect = 1;
        else if (strcmp(channel, "eth0") == 0)
            *nselect = 2;
        else if (strcmp(channel, "eth1") == 0)
            *nselect = 3;
        else
            return -1;
    }
    else
    {
        switch (*nselect)
        {
		case 0:memcpy(channel, "ppp0", 4);break;
		case 1:memcpy(channel, "ppp1", 4);break;
		case 2:memcpy(channel, "eth0", 4);break;
		case 3:memcpy(channel, "eth1", 4);break;
		default:
			return -1;
        }
        channel[4] = '\0';
    }
    return 0;
}

BOOL isIPLegal(char *szIP)
{
	int i=0;
	uint16  wIPTmp = 0;

	for( i=0;i<4;i++)
	{
		wIPTmp = a2i(&szIP[i*4], 3);
		if( wIPTmp>= 0x100 )
		{
			return FALSE;
		}
	}
	return TRUE;
}

void OnCreate(HPARA hObj)
{
	TWin *pWin = GetActiveWin();
	TSetPdChanel *pCfg;
	char ipType[10],port[10];
	
	SetLineInfo(FONT16,5);
	pCfg = (TSetPdChanel *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSTC)*sizeof(PARA_WIN_STRUCT));

	memset(ipType,0,sizeof(ipType));
	memset(port,0,sizeof(port));
	if(!get_romateRoute(routeType,pCfg->ipaddr,pCfg->prefixLen,ipType,pCfg->gateway,pCfg->port,port))
	{
		DF_sprintf( pCfg->ipaddr, "000.000.000.000");
		DF_sprintf( pCfg->port, "0000");
		DF_sprintf( pCfg->prefixLen, "00");
		DF_sprintf( pCfg->gateway, "000.000.000.000");
	}
	else
	{
		_switch_channel(port,&pCfg->channeltype.nSelectID,TRUE);
		_switch_iptype(ipType,&pCfg->iptype.nSelectID,TRUE);
//		app_Trace("routeType %d type %s %d ip %s ",routeType,port,pCfg->channeltype.nSelectID,pCfg->ipaddr);
	}
}

void OnChannelSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "ppp0";	break;
	case 1:	p->pszMsg = "ppp1";	break;
	case 2:	p->pszMsg = "eth0";	break;
	case 3:	p->pszMsg = "eth1";	break;
	}
}

void OnIptypeSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "ipv4";	break;
	case 1:	p->pszMsg = "ipv6";	break;
	}
}

static void OnBtnOk(HPARA hPara)
{
	TWin *pWin = GetActiveWin();
	TSetPdChanel *pCfg;
	char ipType[10],port[10];

	pCfg = (TSetPdChanel *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSTC)*sizeof(PARA_WIN_STRUCT));
	
	if(pCfg->iptype.nSelectID == 0)
	{//ipv4
		if((atoi(pCfg->prefixLen) > 32)||(strlen(pCfg->prefixLen) == 0)||(check_ip_format(pCfg->ipaddr) != 4)||(check_ip_format(pCfg->gateway) != 4))
		{
			MsgBoxAutoClose("提示","格式错误 !",2);
			return;
		}
	}
	else
	{
		if((atoi(pCfg->prefixLen) > 128)||(strlen(pCfg->prefixLen) == 0)||(check_ip_format(pCfg->ipaddr) != 6)||(check_ip_format(pCfg->gateway) != 6))
		{
			MsgBoxAutoClose("提示","格式错误 !",2);
			return;
		}
	}
	_switch_iptype(ipType,&pCfg->iptype.nSelectID,FALSE);
	_switch_channel(port,&pCfg->channeltype.nSelectID,FALSE);

	if(set_romateRoute(routeType,pCfg->ipaddr,pCfg->prefixLen,ipType,pCfg->gateway,pCfg->port,port))
		MsgBoxAutoClose("提示","设置成功!",2);
	else
		MsgBoxAutoClose("提示","设置失败!",2);
}

void SetPDChannel(HPARA hUser)
{
	CheckPass(_SetPDChannel,hUser);
}
#endif
#endif