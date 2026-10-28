///////////////////////////////////////////////////////////////
//	文 件 名 : SetPdSetPort.c 
//	文件功能 : 端口设置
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
extern BOOL set_videoCfg(char *status,char *dev,char *ipType,char *ip,char *mask,char *gateway);
extern BOOL load_videoCfg(char *status,char *dev,char *ipType,char *ip,char *mask,char *gateway);
extern BOOL set_portCfg(char *port,char *data);
extern BOOL check_portCfg(char *port,uint8 *data);
extern BOOL get_serCfg(uint8 *ssh,uint8 *mqtt);
extern BOOL set_serCfg(char *ssh,char *mqtt);
extern void CheckPass( FV_H fvh ,HPARA hPara);
extern int _switch_iptype(char *iptype, int32 *nselect, bool b12);
extern int _switch_channel(char *channel, int32 *nselect, bool b12);
extern void OnChannelSel(HPARA hObj);
extern void OnIptypeSel(HPARA hObj);
extern BOOL isIPLegal(char *szIP);
extern BOOL del_portCfg(char *port);

static void OnSerOk(HPARA hObj);

static void OnBtnCheck(HPARA hPara);
static void OnBtnDel(HPARA hPara);
static void OnBtnOKSer(HPARA hPara);

static void OnCtrlSel(HPARA hObj);

static void OnBtnOkVideo(HPARA hPara);
BOOL isQry = FALSE;

typedef struct _TSetPdSec{
	char sshtime[4];
	char mqtttime[4];
}TSetPdSec;

//服务
static const WIN_STRUCT g_wsSec[] = 
{
	{CT_STATIC,   0|PS_ROW_CENT,0,0, "SSHServer:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   3|PS_ROW_CENT,0,0, "MQTTPort:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   6|PS_ROW_CENT,0,0, "0:关闭 255:永久开启",  NULL,  NULL,  NULL, 0},

	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	0,10,4,NULL,	 NULL,	NULL,	NULL, 3},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	3,10,4,NULL,	 NULL,	NULL,	NULL, 3},

	{CT_BTN,	9,PS_WIN_LEFT|6,6, "确定", NULL, OnSerOk, NULL, 0},
	{CT_BTN_CANCEL,	9,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

static int _switch_status(char *status, int32 *nselect, bool b12)
{
    if (status == NULL || nselect == NULL)
        return -1;
    if (b12)
    {
        if (strcmp(status, "disable") == 0)
            *nselect = 0;
        else if (strcmp(status, "enable") == 0)
            *nselect = 1;
        else
            return -1;
    }
    else
    {
        switch (*nselect)
        {
		case 0:memcpy(status, "disable", 7);break;
		case 1:memcpy(status, "enable", 6);break;
		default:return -1;
        }
    }
    return 0;
}

static void OnSerOk(HPARA hPara)
{
	TWin *pWin = GetActiveWin();
	TSetPdSec *pCfg;

	pCfg = (TSetPdSec *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSec)*sizeof(PARA_WIN_STRUCT));

	if((atoi(pCfg->sshtime) > 255)||(atoi(pCfg->mqtttime) > 255)
		||(strlen(pCfg->sshtime)==0)||((strlen(pCfg->mqtttime) == 0)))
	{
		MsgBoxAutoClose("提示","设置值错误!",2);
		return;
	}

	if(!set_serCfg(pCfg->sshtime,pCfg->mqtttime))
	{
		MsgBoxAutoClose("提示","设置失败!",2);
	}
	else
	{
		add_safeMonitor(SER_MONITOR_SSH,0,(uint8)atoi(pCfg->sshtime),GetSec(),FALSE);
		add_safeMonitor(SER_MONITOR_MQTT,0,(uint8)atoi(pCfg->mqtttime),GetSec(),FALSE);
		MsgBoxAutoClose("提示","设置成功!",2);
	}
}

static void OnCreateSer(HPARA hObj)
{	
	TWin *pWin = GetActiveWin();
	TSetPdSec *pCfg = (TSetPdSec *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSec)*sizeof(PARA_WIN_STRUCT));
	uint8 mqtt=255,ssh=255;

	get_serCfg(&ssh,&mqtt);
	snprintf(pCfg->sshtime,sizeof(pCfg->sshtime),"%u",ssh);
	snprintf(pCfg->mqtttime,sizeof(pCfg->mqtttime),"%u",mqtt);
	SetLineInfo(FONT16,4);
}

void _SetSerCfg(HPARA hUser)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;
	TSetPdSec *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TSetPdSec) + ArraySize(g_wsSec)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TSetPdSec *)(((size_t)pWin->hWinVar) + ArraySize(g_wsSec)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[3].adwPara[2]	= (size_t)pLcdCfg->sshtime;
	pWinPara[4].adwPara[2]	= (size_t)pLcdCfg->mqtttime;
	
	p->fOnCreate = OnCreateSer;
	SetWinStruct(p, g_wsSec, ArraySize(g_wsSec),1);
	WinOnActive(pWin);
}

/************************************************************************/
/*				    	端口配置分界线                                  */
/************************************************************************/
typedef struct _TSetPdPort{
	char port[6];
	char time[4];
}TSetPdPort;
//端口
static const WIN_STRUCT g_wsPort[] = 
{
	{CT_STATIC,   0|PS_ROW_CENT,0,0, "端口:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   3|PS_ROW_CENT,0,0, "时长:",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   6|PS_ROW_CENT,0,0, "0:关闭 255:永久开启",  NULL,  NULL,  NULL, 0},
	
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	0,10,6,NULL,	 NULL,	NULL,	NULL,5},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	3,10,4,NULL,	 NULL,	NULL,	NULL, 3},

	{CT_BTN,   9,PS_WIN_LEFT|6,6, "查询",  NULL,  OnBtnCheck,  NULL, 0},
	{CT_BTN,   9,PS_WIN_RIGT|6,6, "禁止",  NULL,  OnBtnDel,  NULL, 0},
	{CT_BTN,	12,PS_WIN_LEFT|6,6, "启用", NULL, OnBtnOKSer, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void OnBtnCheck(HPARA hPara)
{	
	TWin *pWin = GetActiveWin();
	TSetPdPort *pCfg = (TSetPdPort *)(((size_t)pWin->hWinVar) + ArraySize(g_wsPort)*sizeof(PARA_WIN_STRUCT));
	uint8 data=0;

	check_portCfg(pCfg->port,&data);
	snprintf(pCfg->time,sizeof(pCfg->time),"%d",data);
	isQry = TRUE;
}

static void OnBtnDel(HPARA hPara)
{	
	TWin *pWin = GetActiveWin();
	TSetPdPort *pCfg = (TSetPdPort *)(((size_t)pWin->hWinVar) + ArraySize(g_wsPort)*sizeof(PARA_WIN_STRUCT));
	
	if (!isQry)
		MsgBoxAutoClose("提示","请先查询!",2);
	else
	{
		isQry = FALSE;
		if(del_portCfg(pCfg->port))
			MsgBoxAutoClose("提示","删除成功!",2);
		else
			MsgBoxAutoClose("提示","删除失败!",2);
	}
}

static void OnBtnOKSer(HPARA hPara)
{	
	TWin *pWin = GetActiveWin();
	TSetPdPort *pCfg = (TSetPdPort *)(((size_t)pWin->hWinVar) + ArraySize(g_wsPort)*sizeof(PARA_WIN_STRUCT));
	
	if (!isQry)
		MsgBoxAutoClose("提示","请先查询!",2);
	else
	{
		isQry = FALSE;
		
		if((strlen(pCfg->time) == 0)||(atoi(pCfg->time) > 0xFF)
			||(strlen(pCfg->port) == 0)||(atoi(pCfg->port) == 0) || (atoi(pCfg->port) > 0xFFFF))
		{
			MsgBoxAutoClose("提示","格式错误!",2);
			return;
		}
		if(!set_portCfg(pCfg->port, pCfg->time))
			MsgBoxAutoClose("提示","设置失败!",2);
		else
		{
			add_safeMonitor(SER_MONITOR_MAX,(uint8)atoi(pCfg->port), (uint8)atoi(pCfg->time),GetSec(),FALSE);
			MsgBoxAutoClose("提示","设置成功!",2);
		}
	}	
}

void _SetPortCfg(HPARA hUser)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;
	TSetPdPort *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TSetPdPort) + ArraySize(g_wsPort)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TSetPdPort *)(((size_t)pWin->hWinVar) + ArraySize(g_wsPort)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[3].adwPara[2]	= (size_t)pLcdCfg->port;
	pWinPara[4].adwPara[2]	= (size_t)pLcdCfg->time;
	
	DF_sprintf(pLcdCfg->port,"0000");
	DF_sprintf(pLcdCfg->time,"000");
	isQry = FALSE;
	//p->fOnCreate = OnCreate;
	SetWinStruct(p, g_wsPort, ArraySize(g_wsPort),1);
	WinOnActive(pWin);
}

/************************************************************************/
/*				    	视频配置分界线                                  */
/************************************************************************/
typedef struct _TSetPdVideo{
	TListCtrl ctrl;
	TListCtrl port;
	TListCtrl iptype;
	char ip[46];
	char masklen[4];
	char gateway[46];
}TSetPdVideo;
static const WIN_STRUCT g_wsvideo[] = 
{
	{CT_STATIC,   0|PS_ROW_CENT,0,0, "视频转发控制",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   2|PS_ROW_CENT,0,0, "通道端口",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   4|PS_ROW_CENT,0,0, "IP类型",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   6|PS_ROW_CENT,0,0, "视频云平台IP",  NULL,  NULL,  NULL, 0},
	{CT_STATIC,   10|PS_ROW_CENT,0,0, "掩码长度",  NULL,  NULL,  NULL, 0},

	{(CTRL_TYPE)(CT_LISTCTRL),	0,13,5,NULL,	 NULL,	OnCtrlSel,	NULL,4},
	{(CTRL_TYPE)(CT_LISTCTRL),	2,13,5,NULL,	 NULL,	OnChannelSel,	NULL, 4},
	{(CTRL_TYPE)(CT_LISTCTRL),	4,13,5,NULL,	 NULL,	OnIptypeSel,	NULL, 4},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IPS),	8,0,28,NULL,	 NULL,	NULL,	NULL, 45},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,13,4,NULL,	 NULL,	NULL,	NULL, 3},

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},
	{CT_STATIC,   0|PS_ROW_CENT,0,0, "网关",  NULL,  NULL,  NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_IPS),	2,0,28,NULL,	 NULL,	NULL,	NULL, 45},

	{CT_BTN,	8,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnOkVideo, NULL, 0},
	{CT_BTN_CANCEL,	8,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void OnCtrlSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "关闭";	break;
	case 1:	p->pszMsg = "开启";	break;
	}
}

static void OnCreateVideo(HPARA hObj)
{
	TWin *pWin = GetActiveWin();
	TSetPdVideo *pCfg;
	char status[10],dev[6],ipType[6];
	
	SetLineInfo(FONT16,4);
	pCfg = (TSetPdVideo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsvideo)*sizeof(PARA_WIN_STRUCT));
	
	memset(status,0,sizeof(status));
	memset(dev,0,sizeof(dev));
	memset(ipType,0,sizeof(ipType));

	if(!load_videoCfg(status,dev,ipType,pCfg->ip,pCfg->masklen,pCfg->gateway))
	{
		snprintf(dev,sizeof(dev),"ppp0");
		snprintf(ipType,sizeof(ipType),"ipv4");
		snprintf(status,sizeof(status),"disable");
		snprintf(pCfg->ip,sizeof(pCfg->ip),"000.000.000.000");
		snprintf(pCfg->masklen,sizeof(pCfg->masklen),"32");
		snprintf(pCfg->gateway,sizeof(pCfg->gateway),"000.000.000.000");
	}
	_switch_status(status,&pCfg->ctrl.nSelectID,TRUE);
	_switch_channel(dev,&pCfg->port.nSelectID,TRUE);
	_switch_iptype(ipType,&pCfg->iptype.nSelectID,TRUE);
}

void _SetPDVideo(HPARA hUser)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;
	TSetPdVideo *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TSetPdVideo) + ArraySize(g_wsvideo)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TSetPdVideo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsvideo)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[5].adwPara[1]	= (size_t)&pLcdCfg->ctrl;
	pWinPara[6].adwPara[1]	= (size_t)&pLcdCfg->port;
	pWinPara[7].adwPara[1]	= (size_t)&pLcdCfg->iptype;
	pWinPara[8].adwPara[2]	= (size_t)pLcdCfg->ip;
	pWinPara[9].adwPara[2]	= (size_t)pLcdCfg->masklen;
	pWinPara[12].adwPara[2]	= (size_t)pLcdCfg->gateway;
	
	pLcdCfg->ctrl.nMaxNum = 2;
	pLcdCfg->ctrl.nSelectID = 0;

	pLcdCfg->port.nMaxNum = 4;
	pLcdCfg->port.nSelectID = 0;
	
	pLcdCfg->iptype.nMaxNum = 2;
	pLcdCfg->iptype.nSelectID = 0;

	p->fOnCreate = OnCreateVideo;
	SetWinStruct(p, g_wsvideo, ArraySize(g_wsvideo),2);
	WinOnActive(pWin);
}

static void OnBtnOkVideo(HPARA hPara)
{	
	TWin *pWin = GetActiveWin();
	TSetPdVideo *pCfg = (TSetPdVideo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsvideo)*sizeof(PARA_WIN_STRUCT));
	char status[10],dev[6],ipType[6];

	if(pCfg->iptype.nSelectID == 0)
	{//ipv4
		if((atoi(pCfg->masklen) > 32)||(strlen(pCfg->masklen) == 0)||(check_ip_format(pCfg->ip) != 4)||(check_ip_format(pCfg->gateway) != 4))
		{
			MsgBoxAutoClose("提示","格式错误 !",2);
			return;
		}
	}
	else
	{
		if((atoi(pCfg->masklen) > 128)||(strlen(pCfg->masklen) == 0) || (check_ip_format(pCfg->ip) != 6)||(check_ip_format(pCfg->gateway) != 6))
		{
			MsgBoxAutoClose("提示","格式错误 !",2);
			return;
		}
	}
	_switch_status(status,&pCfg->ctrl.nSelectID,FALSE);
	_switch_channel(dev,&pCfg->port.nSelectID,FALSE);

	_switch_iptype(ipType,&pCfg->iptype.nSelectID,FALSE);
	if(!set_videoCfg(status,dev,ipType,pCfg->ip,pCfg->masklen,pCfg->gateway))
	{
		MsgBoxAutoClose("提示","设置失败!",2);
	}
	else
	{
		MsgBoxAutoClose("提示","设置成功!",2);
	}
}

void SetPDVideo(HPARA hUser)
{
	CheckPass(_SetPDVideo,hUser);
}

void SetPortCfg(HPARA hUser)
{
	CheckPass(_SetPortCfg,hUser);
}

void SetSerCfg(HPARA hUser)
{
	CheckPass(_SetSerCfg,hUser);
}
#endif
#endif