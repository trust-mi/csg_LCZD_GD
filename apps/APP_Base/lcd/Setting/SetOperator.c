///////////////////////////////////////////////////////////////
//	文 件 名 : setoperator
//	文件功能 : 运营商参数设置
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include <stdlib.h>
#include "ttuBase.h"
#include "../sys/CSG2019/CSG2019.h"
static void SetOperator(HPARA hPara);
static void OnCreate(HPARA hPara);
static void OnBtnOk(HPARA hObj);
static void OnChannelType(HPARA hObj);

static const WIN_STRUCT g_operList[] =
{
	{CT_FIXED_MENU, 0, PS_WIN_LEFT, 0, "移动通信参数", NULL, SetOperator, NULL, 0},
	{CT_FIXED_MENU, 0, PS_WIN_LEFT, 0, "联通通信参数", NULL, SetOperator, NULL, 1},
	{CT_FIXED_MENU, 0, PS_WIN_LEFT, 0, "电信通信参数", NULL, SetOperator, NULL, 2},
};

void setOperatorParam(HPARA hPara)
{
	TWin *pWin;
	TDCCfg *p;

	pWin	= WinOpenOnDesk();
	if(NULL == pWin)
		return;
	p=&pWin->iCfg;
	SetWinStruct( p, g_operList, ArraySize(g_operList), 1 );
	SetLineInfoEx( FONT16, 4, p );
	WinOnActive(pWin);
}

/************************************************************************/
/*                             多网参数设置                             */
/************************************************************************/
typedef struct
{
	char		ip[16];		//主站IP
	char		port[6];	//主站PORT
	TListCtrl	type;		//通信通道类型
}TOperParam;

typedef struct{
	char		apn[33];	//apn
	char		name[33];	//用户名
	char		password[33];//密码
}ToperApn;

typedef struct {
	uint8		selType;
	TOperParam	mainAddr;	//主站通讯地址
	TOperParam	bakAddr1;	//备用通讯地址1
	TOperParam	bakAddr2;	//备用通讯地址2
	TOperParam	proxy;		//代理服务器地址

	ToperApn	apn1st;		//第一套apn
	ToperApn	apn2nd;		//第二套apn
	ToperApn	apn3rd;		//第三套apn
	ToperApn	apn4th;		//第四套apn
}TLCPOperParam;


const WIN_STRUCT g_wsOper[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "主通道类型",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "主站IP地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "主站端口号",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "备用一类型",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "主站IP地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "主站端口号",  NULL,  NULL,  NULL, 0},

	{CT_LISTCTRL,0,10,19,  NULL,	NULL, OnChannelType,  NULL, 0},				//6
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	2,10,19,  NULL,	 NULL,  NULL, NULL, 15},//7
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	4,10,19,  NULL,	 NULL,  NULL, NULL, 5},	//8
	{CT_LISTCTRL,6,10,19,  NULL,	NULL, OnChannelType,  NULL, 0},				//9
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	8,10,19,  NULL,	 NULL,  NULL, NULL, 15},//10
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,10,19,  NULL,	 NULL,  NULL, NULL, 5},	//11

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},//12

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "备用二类型",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "主站IP地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "主站端口号",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "代理服务器",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "主站IP地址",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "主站端口号",  NULL,  NULL,  NULL, 0},
	{CT_LISTCTRL,0,10,19,  NULL,	NULL, OnChannelType,  NULL, 0},				//19
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	2,10,19,  NULL,	 NULL,  NULL, NULL, 15},//20
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	4,10,19,  NULL,	 NULL,  NULL, NULL, 5},	//21
	{CT_LISTCTRL,6,10,19,  NULL,	NULL, OnChannelType,  NULL, 0},				//22
	{(CTRL_TYPE)(CT_EDIT|CT_E_IP),	8,10,19,  NULL,	 NULL,  NULL, NULL, 15},//23
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	10,10,19,  NULL,	 NULL,  NULL, NULL, 5},	//24

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},					//25

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "第1套APN",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "A  P  N ",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "用 户 名",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "密    码",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "第2套APN",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "A  P  N ",  NULL,  NULL,  NULL, 0},
	{CT_EDIT,	2,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//32
	{CT_EDIT,	4,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//33
	{CT_EDIT,	6,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//34
	{CT_EDIT,	10,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//35

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},					//36

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "用 户 名",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "密    码",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "第3套APN",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "A  P  N ",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "用 户 名",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 10|PS_ROW_CENT,0,0, "密    码",  NULL,  NULL,  NULL, 0},
	{CT_EDIT,	0,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//43
	{CT_EDIT,	2,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//44
	{CT_EDIT,	6,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//45
	{CT_EDIT,	8,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//46
	{CT_EDIT,	10,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//47

	{CT_PAGE,	0,0,0,   NULL,	 NULL,  NULL,  NULL, 0},					//48

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "第4套APN",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 2|PS_ROW_CENT,0,0, "A  P  N ",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "用 户 名",  NULL,  NULL,  NULL, 0},
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "密    码",  NULL,  NULL,  NULL, 0},
	{CT_EDIT,	2,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//53
	{CT_EDIT,	4,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//54
	{CT_EDIT,	6,8,21,  NULL,	 NULL,  NULL, NULL, 32},					//55

	{CT_BTN_OK,	10,PS_WIN_LEFT|6,6, "设置",  NULL, OnBtnOk,  NULL, 0},
	{CT_BTN_CANCEL,	10,PS_WIN_RIGT|6,6, "取消", NULL,  NULL,  NULL, 0},
};

void SetOperator(HPARA hPara)
{
TWin *pWin;
TDCCfg *p;
TLCPOperParam *pOper;
PARA_WIN_STRUCT *pWinPara;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;

	pWin->hWinVar = MemAlloc(sizeof(TLCPOperParam) + ArraySize(g_wsOper)*sizeof(PARA_WIN_STRUCT));
	pOper	= (TLCPOperParam *)(((size_t)pWin->hWinVar) + ArraySize(g_wsOper)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pOper->selType = (uint8)(size_t)hPara;
	//选择框
	pWinPara[6].adwPara[1]	= (size_t)&pOper->mainAddr.type;
	pWinPara[9].adwPara[1]  = (size_t)&pOper->bakAddr1.type;
	pWinPara[19].adwPara[1] = (size_t)&pOper->bakAddr2.type;
	pWinPara[22].adwPara[1] = (size_t)&pOper->proxy.type;

	//书写框
	pWinPara[7].adwPara[2]	= (size_t)&pOper->mainAddr.ip;
	pWinPara[8].adwPara[2]	= (size_t)&pOper->mainAddr.port;

	pWinPara[10].adwPara[2]	= (size_t)&pOper->bakAddr1.ip;
	pWinPara[11].adwPara[2]	= (size_t)&pOper->bakAddr1.port;

	pWinPara[20].adwPara[2]	= (size_t)&pOper->bakAddr2.ip;
	pWinPara[21].adwPara[2]	= (size_t)&pOper->bakAddr2.port;

	pWinPara[23].adwPara[2]	= (size_t)&pOper->proxy.ip;
	pWinPara[24].adwPara[2]	= (size_t)&pOper->proxy.port;

	pWinPara[32].adwPara[2]	= (size_t)&pOper->apn1st.apn;
	pWinPara[33].adwPara[2]	= (size_t)&pOper->apn1st.name;
	pWinPara[34].adwPara[2]	= (size_t)&pOper->apn1st.password;

	pWinPara[35].adwPara[2]	= (size_t)&pOper->apn2nd.apn;
	pWinPara[43].adwPara[2]	= (size_t)&pOper->apn2nd.name;
	pWinPara[44].adwPara[2]	= (size_t)&pOper->apn2nd.password;

	pWinPara[45].adwPara[2]	= (size_t)&pOper->apn3rd.apn;
	pWinPara[46].adwPara[2]	= (size_t)&pOper->apn3rd.name;
	pWinPara[47].adwPara[2]	= (size_t)&pOper->apn3rd.password;

	pWinPara[53].adwPara[2]	= (size_t)&pOper->apn4th.apn;
	pWinPara[54].adwPara[2]	= (size_t)&pOper->apn4th.name;
	pWinPara[55].adwPara[2]	= (size_t)&pOper->apn4th.password;

	p=&pWin->iCfg;
	p->fOnCreate = OnCreate;
	SetLineInfoEx(FONT16, 4, p);
	SetWinStruct( p, g_wsOper, ArraySize(g_wsOper), 5|MASK_PAGE_SHOW );
	WinOnActive(pWin);
}

static void _switchSelType(int *iSel,uint8 *type,BOOL b12)
{
	if((NULL == iSel)||(NULL == type))
		return;
	if(b12)
	{
		switch(*iSel)
		{
		case 1:		*type=0x02;		break;
		case 2:		*type=0x03;		break;
		case 3:		*type=0x04;		break;
		case 4:		*type=0x06;		break;
		case 5:		*type=0x07;		break;
		case 6:		*type=0x08;		break;
		case 0:
		default:	*type=0xFF;		break;
		}
	}
	else
	{
		switch(*type)
		{
		case 2:		*iSel = 1;	break;
		case 3:		*iSel = 2;	break;
		case 4:		*iSel = 3;	break;
		case 6:		*iSel = 4;	break;
		case 7:		*iSel = 5;	break;
		case 8:		*iSel = 6;	break;
		case 0xFF:	*iSel = 0;	break;
		default:	*iSel = 0;	break;
		}
	}
}

static void _switchIp(char *str,uint32 len,uint32 *hex,BOOL b12)
{
	if(b12)
	{
//		uint8 ip[4] = {0};

		cJson_get_ip(str,hex);
	}
	else
	{
		uint32 ip = *hex;
#if(MOS_MSVC)
		DF_sprintf(str,"%03d.%03d.%03d.%03d",HHBYTE(ip),HLBYTE(ip),LHBYTE(ip),LLBYTE(ip));
#else
		snprintf(str,len,"%03d.%03d.%03d.%03d",HHBYTE(ip),HLBYTE(ip),LHBYTE(ip),LLBYTE(ip));
#endif
	}
}

static void _switchPort(char *str,uint32 len,uint16 *hex,BOOL b12)
{
	if(b12)
	{
		*hex = (uint16)atoi(str);
	}
	else
	{
#if(MOS_MSVC)
		DF_sprintf(str,"%d",*hex);
#else
		snprintf(str,len,"%d",*hex);
#endif
	}
}

static void _switchApnInfo(ToperApn *apnInfo,char *apn,char *name,char *password,BOOL b12)
{
	if((NULL == apnInfo)||(NULL == apn)||(NULL == name)||(NULL == password))
		return;
	if(b12)
	{
		memcpy(apn,apnInfo->apn,32);
		memcpy(name,apnInfo->name,32);
		memcpy(password,apnInfo->password,32);
	}
	else
	{
		if((strlen(apn)) == 0)
			memset(apnInfo->apn,0,sizeof(apnInfo->apn));
		else
			memcpy(apnInfo->apn,apn,32);

		if(strlen(name) == 0)
			memset(apnInfo->name,0,sizeof(apnInfo->name));//CARD
		else
			memcpy(apnInfo->name,name,32);

		if(strlen(password) == 0)
			memset(apnInfo->password,0,sizeof(apnInfo->password));//CARD
		else
			memcpy(apnInfo->password,password,32);
	}
}

static void _switch_param(TLCPOperParam *pOper,TCSG_E0000111 *param,BOOL b12)
{
	uint32 temp_dwIP;
	uint16 temp_wPort;
	temp_dwIP = param->CommPara.mAddr.IpPort.dwIP;
	temp_wPort = param->CommPara.mAddr.IpPort.wPort;
	_switchSelType(&pOper->mainAddr.type.nSelectID,&param->CommPara.comtype,b12);
	_switchIp(pOper->mainAddr.ip, sizeof(pOper->mainAddr.ip), &temp_dwIP, b12);
	_switchPort(pOper->mainAddr.port, sizeof(pOper->mainAddr.port), &temp_wPort, b12);
	param->CommPara.mAddr.IpPort.dwIP = temp_dwIP;
	param->CommPara.mAddr.IpPort.wPort = temp_wPort;

	temp_dwIP = param->CommPara1.mAddr.IpPort.dwIP;
	temp_wPort = param->CommPara1.mAddr.IpPort.wPort;
	_switchSelType(&pOper->bakAddr1.type.nSelectID,&param->CommPara1.comtype,b12);
	_switchIp(pOper->bakAddr1.ip, sizeof(pOper->bakAddr1.ip), &temp_dwIP, b12);
	_switchPort(pOper->bakAddr1.port, sizeof(pOper->bakAddr1.port), &temp_wPort, b12);
	param->CommPara1.mAddr.IpPort.dwIP = temp_dwIP;
	param->CommPara1.mAddr.IpPort.wPort = temp_wPort;

	temp_dwIP = param->CommPara2.mAddr.IpPort.dwIP;
	temp_wPort = param->CommPara2.mAddr.IpPort.wPort;
	_switchSelType(&pOper->bakAddr2.type.nSelectID,&param->CommPara2.comtype,b12);
	_switchIp(pOper->bakAddr2.ip, sizeof(pOper->bakAddr2.ip), &temp_dwIP, b12);
	_switchPort(pOper->bakAddr2.port, sizeof(pOper->bakAddr2.port), &temp_wPort, b12);
	param->CommPara2.mAddr.IpPort.dwIP = temp_dwIP;
	param->CommPara2.mAddr.IpPort.wPort = temp_wPort;

	temp_dwIP = param->CommPara3.mAddr.IpPort.dwIP;
	temp_wPort = param->CommPara3.mAddr.IpPort.wPort;
	_switchSelType(&pOper->proxy.type.nSelectID,&param->CommPara3.comtype,b12);
	_switchIp(pOper->proxy.ip, sizeof(pOper->proxy.ip), &temp_dwIP, b12);
	_switchPort(pOper->proxy.port, sizeof(pOper->proxy.port), &temp_wPort, b12);
	param->CommPara3.mAddr.IpPort.dwIP = temp_dwIP;
	param->CommPara3.mAddr.IpPort.wPort = temp_wPort;

	//APN
	_switchApnInfo(&pOper->apn1st,(char*)param->szAPN,(char*)param->szUser,(char*)param->szPass,b12);
	_switchApnInfo(&pOper->apn2nd,(char*)param->szAPN1,(char*)param->szUser1,(char*)param->szPass1,b12);
	_switchApnInfo(&pOper->apn3rd,(char*)param->szAPN2,(char*)param->szUser2,(char*)param->szPass2,b12);
	_switchApnInfo(&pOper->apn4th,(char*)param->szAPN3,(char*)param->szUser3,(char*)param->szPass3,b12);
}

void OnCreate(HPARA hPara)
{
TWin *pWin=GetActiveWin();
TLCPOperParam *pOper=(TLCPOperParam *)(((size_t)pWin->hWinVar) + ArraySize(g_wsOper)*sizeof(PARA_WIN_STRUCT));
TCSG_E0000111 operParam;
uint32 dataId = 0xE0000111+pOper->selType;

    memset((uint8*)&operParam,0,sizeof(operParam));
	//初始化最大值
	pOper->mainAddr.type.nMaxNum = 6;
	pOper->bakAddr1.type.nMaxNum = 6;
	pOper->bakAddr2.type.nMaxNum = 6;
	sys_CSGxxParaRead(0,dataId,(uint8*)&operParam,sizeof(operParam));
	_switch_param(pOper,&operParam,FALSE);
}

void OnBtnOk(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TLCPOperParam *pOper=(TLCPOperParam *)(((size_t)pWin->hWinVar) + ArraySize(g_wsOper)*sizeof(PARA_WIN_STRUCT));
TCSG_E0000111 operParam;
uint32 dataId = 0xE0000111+pOper->selType;

	memset((uint8*)&operParam,0,sizeof(operParam));
	_switch_param(pOper,&operParam,TRUE);
	sys_CSGxxParaWrite(0,dataId,(uint8*)&operParam,sizeof(operParam));
}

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