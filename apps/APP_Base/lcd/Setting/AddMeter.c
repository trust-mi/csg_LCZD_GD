///////////////////////////////////////////////////////////////
//	文 件 名 : AddMeter.c
//	文件功能 : 添加电表测量点
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern uint16 g_LCDMPNo;
extern void CheckPass( FV_H fvh ,HPARA hPara);

static void OnCreate(HPARA hPara);
static void OnBtnOk(HPARA hPara);
extern void OnValidSel(HPARA hObj);
extern void OnRuleSel(HPARA hObj);
extern void OnMPPropSel(HPARA hObj);
extern void OnTypeSel(HPARA hObj);
extern void OnPortSel(HPARA hObj);
extern void OnBaudSel(HPARA hObj);
extern void OnChkSel(HPARA hObj);
extern void OnDataSel(HPARA hObj);
extern void OnStopSel(HPARA hObj);
extern void OnMasterSel(HPARA hObj);
extern void OnVIPSel(HPARA hObj);
extern void OnPullSel(HPARA hObj);
extern void OnConnSel(HPARA hObj);
extern void TransMeterAddr(const char *szAddr, uint16 *rAddrEx, uint32 *rAddr);
extern uint8 Baud2Sel(uint16 wBaud);
extern uint16 Sel2Baud(uint8 sel);
extern void MeterSelectMp(HPARA hPara);

typedef struct _TLcdModifyMeter{
	char  BMpNo[5];				//测量点编号
	char  BMeteraddress[13];		//测量点地址
	char  BCLLAddress[13];		//采集器地址
	char  BMpRate[4];			//最大费率数
	char  BCT[5];				//CT变比
	char  BPT[5];				//PT变比
	char  BVol[6];				//额定电压
	char  BCur[8];				//额定电流
	char  szUser[9];			//用户名
	char  szPwd[9];				//密码
	TListCtrl lsVailid;			//0 无效 1 有效
	TListCtrl lsRule;			//00H：DL/T645-1997规约；01H：DL/T645-2007规约；02H：广东97电表规约；03H：广东07电表规约；
									//04H：威胜自定义规约；05H：兰吉尔B表规约；06H：兰吉尔D表规约；07H：EDMI表规约；
									//08H：ABB方表规约；09H：埃托利表规约；0AH：EMAIL表规约；0BH：其他规约
	TListCtrl lsMPProp;			//测量点性质： 01:485表，02:模拟量，03:脉冲量，04:计算值 05 交流采样
	TListCtrl lsMPType;			//电能表类型
	TListCtrl lsPorts;			//00H~1EH表示485端口1~31；1FH表示载波通道；20H表示无线；30H表示其他。
	TListCtrl lsBaud;			//通信波特率/300；缺省为4即1200bps; 300/600/1200/2400/4800/9600/19200
	TListCtrl lsChk;			//0：无校验；1：偶校验；2：奇校验；缺省为偶校验;
	TListCtrl lsStop;			//0：1位；1：1.5位；2：2位；缺省1
	TListCtrl lsData;			//数据位，5,6,7,8；缺省8位；
	TListCtrl lsMaster;			//总分类型：0，用户表；1，总表
	TListCtrl lsVIP;			//重点用户属性：0，普通用户；1，重点用户
	TListCtrl lsPull;			//拉闸1功能：0，不带拉闸；1，带拉闸；
	TListCtrl lsConn;			//测量点接线方式：01单相，03:三相三线；04:三相四线
}TLcdModifyMeter;

static const WIN_STRUCT g_wsMMP[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "测量点状态", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,11,18, NULL,	NULL, OnValidSel, NULL, 0},

	{CT_STATIC, 2|PS_ROW_CENT,0,0, "测量点地址", NULL, NULL, NULL, 0},
#ifdef FUNC_LVTS//显示16进制
	{(CTRL_TYPE)(CT_EDIT|CT_E_HEX),2,11,18, NULL,	NULL, NULL,NULL, 12},
#else
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),2,11,18, NULL,	NULL, NULL,NULL, 12},
#endif
	{CT_STATIC, 4|PS_ROW_CENT,0,0, "通讯  规约", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,11,18, NULL,	NULL, OnRuleSel, NULL, 0},

	{CT_STATIC, 6|PS_ROW_CENT,0,0, "测量点性质", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,11,18, NULL,	NULL, OnMPPropSel, NULL, 0},

	{CT_STATIC,  8|PS_ROW_CENT,0,0, "电能表类型", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,11,18, NULL,	NULL, OnTypeSel, NULL, 0},

	{CT_STATIC, 10|PS_ROW_CENT,0,0, "采集器地址", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_HEX),10,11,18, NULL,	NULL,NULL,  NULL, 12},

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "通讯端口", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,20, NULL,	NULL, OnPortSel, NULL, 0},

	{CT_STATIC,2|PS_ROW_CENT,0,0, "通讯速率", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,2,9,20, NULL, NULL, OnBaudSel, NULL, 0},

	{CT_STATIC,4|PS_ROW_CENT,0,0, "校 验 位", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,9,20, NULL, NULL, OnChkSel, NULL, 0},

	{CT_STATIC,6|PS_ROW_CENT,0,0, "数 据 位", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,9,20, NULL, NULL, OnDataSel, NULL, 0},

	{CT_STATIC,8|PS_ROW_CENT,0,0, "停 止 位", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,9,20, NULL, NULL, OnStopSel, NULL, 0},

	{CT_STATIC, 10|PS_ROW_CENT,0,0, "接线方式", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,10,9,20, NULL,	NULL, OnConnSel, NULL, 0},

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},

	{CT_STATIC, 0|PS_ROW_CENT,0,0, "总分类型", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,20, NULL,	NULL, OnMasterSel, NULL, 0},

	{CT_STATIC,2|PS_ROW_CENT,0,0, "用户属性", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,2,9,20, NULL, NULL, OnVIPSel, NULL, 0},

	{CT_STATIC,4|PS_ROW_CENT,0,0, "拉闸功能", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,9,20, NULL, NULL, OnPullSel, NULL, 0},

	{CT_STATIC,6|PS_ROW_CENT,0,0, "费 率 数", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),6,9,20, NULL, NULL, NULL, NULL, 3},

	{CT_STATIC,8|PS_ROW_CENT,0,0, "CT 变 比", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),8,9,20, NULL, NULL, NULL, NULL, 4},

	{CT_STATIC, 10|PS_ROW_CENT,0,0, "PT 变 比", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),10,9,20, NULL,NULL,NULL,  NULL, 4},

	{CT_PAGE,0,0,0,NULL,NULL,NULL,NULL,0},


	{CT_STATIC,0|PS_ROW_CENT,0,0, "额定电压", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DIT,0,9,19, NULL, NULL, NULL, NULL, 5},
	{CT_STATIC,0|PS_ROW_CENT,29,0, "V", NULL, NULL, NULL, 0},

	{CT_STATIC,2|PS_ROW_CENT,0,0, "额定电流", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DIT,2,9,19, NULL, NULL, NULL, NULL, 7},
	{CT_STATIC,2|PS_ROW_CENT,29,0, "A", NULL, NULL, NULL, 0},

	{CT_STATIC,4|PS_ROW_CENT,0,0, "用 户 名", NULL, NULL, NULL, 0},
	{CT_EDIT,4,9,20, NULL, NULL, NULL, NULL, 8},

	{CT_STATIC,6|PS_ROW_CENT,0,0, "密    码", NULL, NULL, NULL, 0},
	{CT_EDIT,6,9,20, NULL, NULL, NULL, NULL, 8},

	{CT_BTN_OK,	10,PS_WIN_LEFT|6,6, "设置",  NULL, OnBtnOk,  NULL, 0},
	{CT_BTN_CANCEL,	10,PS_WIN_RIGT|6,6, "取消", NULL,  NULL,  NULL, 0},
};

void _ModifyMeterPara(HPARA hPara)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;
TLcdModifyMeter *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;

	pWin->hWinVar = MemAlloc(sizeof(TLcdModifyMeter) + ArraySize(g_wsMMP)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg		= (TLcdModifyMeter *)(((size_t)pWin->hWinVar) + ArraySize(g_wsMMP)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->lsVailid);
	pWinPara[3].adwPara[2] = (size_t)(pLcdCfg->BMeteraddress);
	pWinPara[5].adwPara[1] = (size_t)&(pLcdCfg->lsRule);
	pWinPara[7].adwPara[1] = (size_t)&(pLcdCfg->lsMPProp);
	pWinPara[9].adwPara[1] = (size_t)&(pLcdCfg->lsMPType);
	pWinPara[11].adwPara[2] = (size_t)(pLcdCfg->BCLLAddress);

	pWinPara[14].adwPara[1] = (size_t)&(pLcdCfg->lsPorts);
	pWinPara[16].adwPara[1] = (size_t)&(pLcdCfg->lsBaud);
	pWinPara[18].adwPara[1] = (size_t)&(pLcdCfg->lsChk);
	pWinPara[20].adwPara[1] = (size_t)&(pLcdCfg->lsData);
	pWinPara[22].adwPara[1] = (size_t)&(pLcdCfg->lsStop);
	pWinPara[24].adwPara[1] = (size_t)&(pLcdCfg->lsConn);

	pWinPara[27].adwPara[1] = (size_t)&(pLcdCfg->lsMaster);
	pWinPara[29].adwPara[1] = (size_t)&(pLcdCfg->lsVIP);
	pWinPara[31].adwPara[1] = (size_t)&(pLcdCfg->lsPull);
	pWinPara[33].adwPara[2] = (size_t)(pLcdCfg->BMpRate);
	pWinPara[35].adwPara[2] = (size_t)(pLcdCfg->BCT);
	pWinPara[37].adwPara[2] = (size_t)(pLcdCfg->BPT);

	pWinPara[40].adwPara[2] = (size_t)(pLcdCfg->BVol);
	pWinPara[43].adwPara[2] = (size_t)(pLcdCfg->BCur);
	pWinPara[46].adwPara[2] = (size_t)(pLcdCfg->szUser);
	pWinPara[48].adwPara[2] = (size_t)(pLcdCfg->szPwd);

	pLcdCfg->lsVailid.nSelectID = 0;	//0 无效 1 有效
	pLcdCfg->lsVailid.nMaxNum = 2;
	pLcdCfg->lsRule.nSelectID = 0;
	pLcdCfg->lsRule.nMaxNum = 14;
	//08H：ABB方表规约；09H：埃托利表规约；0AH：EMAIL表规约；0BH：其他规约
	//测量点性质
	pLcdCfg->lsMPProp.nSelectID = 0;
	pLcdCfg->lsMPProp.nMaxNum = 16;	

	pLcdCfg->lsMPType.nSelectID = 0;
#ifdef FUNC_VPP
	pLcdCfg->lsMPType.nMaxNum = 21;
#else
	pLcdCfg->lsMPType.nMaxNum = 14;
#endif

	pLcdCfg->lsPorts.nSelectID = 0;
	pLcdCfg->lsPorts.nMaxNum = 14;

	pLcdCfg->lsBaud.nSelectID = 0;
	pLcdCfg->lsBaud.nMaxNum = 7;

	pLcdCfg->lsChk.nSelectID = 0;
	pLcdCfg->lsChk.nMaxNum = 3;

	pLcdCfg->lsStop.nSelectID = 0;
	pLcdCfg->lsStop.nMaxNum = 3;

	pLcdCfg->lsData.nSelectID = 0;
	pLcdCfg->lsData.nMaxNum = 4;

	pLcdCfg->lsMaster.nSelectID = 0;
#ifdef FUNC_VPP
	pLcdCfg->lsMaster.nMaxNum = 5;
#else
	pLcdCfg->lsMaster.nMaxNum = 2;
#endif

	pLcdCfg->lsVIP.nSelectID = 0;
	pLcdCfg->lsVIP.nMaxNum = 4;
	
	pLcdCfg->lsPull.nSelectID = 0;
	pLcdCfg->lsPull.nMaxNum = 2;

	pLcdCfg->lsConn.nSelectID = 0;
	pLcdCfg->lsConn.nMaxNum = 3;

	OnCreate(pLcdCfg);

	SetWinStruct(p,g_wsMMP, ArraySize(g_wsMMP), 4|MASK_PAGE_SHOW);
	SetLineInfoEx(FONT16, 4, p );
	WinOnActive(pWin);
}

static void OnCreate(HPARA hPara)
{
uint8 byDefault = 0;
uint32 dwFlag = 0;
TLcdModifyMeter *pLcdCfg = (TLcdModifyMeter *)hPara;
CSG_METER_T *p_mp=pGetMeter(g_LCDMPNo);
uint8 addr[6] = {0};

	DF_sprintf(pLcdCfg->BMpNo,"%d",g_LCDMPNo);

	if((p_mp->cfg.basic.ncategory == 0)
		&& (p_mp->cfg.basic.nvalid == 0)
		&& (p_mp->cfg.basic.TA == 0)
		&& (p_mp->cfg.basic.TV == 0)
		&& (p_mp->cfg.extend.ratedvol == 0))
	{
		byDefault = 0;
	}
	else
		byDefault = 1;
	if (byDefault)//修改过的计量点
	{
		//测量点状态 1有效
		if (p_mp->cfg.basic.nvalid)//该计量点有效，初始化保存的值
			pLcdCfg->lsVailid.nSelectID	=	1;
		else
			pLcdCfg->lsVailid.nSelectID	=	0;
		//性质
		if(p_mp->cfg.basic.ncategory <= 5)
			pLcdCfg->lsMPProp.nSelectID = (uint8)(p_mp->cfg.basic.ncategory-1);
		else if(p_mp->cfg.basic.ncategory == 0x10) //15版表
			pLcdCfg->lsMPProp.nSelectID = 5;
#if(MUSER != MAR_GUI_ZHOU)
		else if(p_mp->cfg.basic.ncategory == 0x11) //21版表
			pLcdCfg->lsMPProp.nSelectID = 6;
#else
		else if(p_mp->cfg.basic.ncategory == 0x15) //21版表
			pLcdCfg->lsMPProp.nSelectID = 6;
#endif
		else if(p_mp->cfg.basic.ncategory == 0x12) //24版表
			pLcdCfg->lsMPProp.nSelectID = 7;
		else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x14)) //15高精度
			pLcdCfg->lsMPProp.nSelectID = 8;
		else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x21)) //光伏逆变器
			pLcdCfg->lsMPProp.nSelectID = 9;
		else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x22)) //充电桩
			pLcdCfg->lsMPProp.nSelectID = 10;
		else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x23)) //空调
			pLcdCfg->lsMPProp.nSelectID = 11;
		else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x25)) //基站
			pLcdCfg->lsMPProp.nSelectID = 12;
		else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x30))
			pLcdCfg->lsMPProp.nSelectID = 13;
		else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x28)) //光伏协议转换器
            pLcdCfg->lsMPProp.nSelectID = 14;
        else if(p_mp->cfg.basic.ncategory == Bin2Bcd(0x29)) //光伏智能断路器
            pLcdCfg->lsMPProp.nSelectID = 15;
		if(pLcdCfg->lsMPProp.nSelectID >= pLcdCfg->lsMPProp.nMaxNum)
			pLcdCfg->lsMPProp.nSelectID = 0;

		//表计地址
		memcpy(addr,p_mp->cfg.basic.addr.szaddr,6);
		DF_sprintf(pLcdCfg->BMeteraddress,"%02X%02X%02X%02X%02X%02X",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
		//规约
		pLcdCfg->lsRule.nSelectID	=	p_mp->cfg.basic.protocol;
		if(pLcdCfg->lsRule.nSelectID >= pLcdCfg->lsRule.nMaxNum)
			pLcdCfg->lsRule.nSelectID = 0;
		//电能表类型
		if(p_mp->cfg.basic.ntype <= 6)
			pLcdCfg->lsMPType.nSelectID	=	(uint8)(p_mp->cfg.basic.ntype-1);
#if (MUSER == MAR_YUN_NAN)
		else if((p_mp->cfg.basic.ntype == 0x30) || (p_mp->cfg.basic.ntype == 30)) //云南2.0计量主站下发的是十进制30，规范写的是0x30，所以两者都兼顾
			pLcdCfg->lsMPType.nSelectID = 6;
#else
		else if(p_mp->cfg.basic.ntype == 0x30) 
			pLcdCfg->lsMPType.nSelectID = 6;
#endif
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x21)) //光伏逆变器
			pLcdCfg->lsMPType.nSelectID = 7;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x22)) //充电桩
			pLcdCfg->lsMPType.nSelectID = 8;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x23)) //空调
			pLcdCfg->lsMPType.nSelectID = 9;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x25)) //基站
			pLcdCfg->lsMPType.nSelectID = 10;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x31)) //光伏协议转换单元//云南光伏
			pLcdCfg->lsMPType.nSelectID = 11;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x14)) //分支数据监测单元
			pLcdCfg->lsMPType.nSelectID = 12;
#ifdef FUNC_VPP
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x30)) //负荷类日前响应型
			pLcdCfg->lsMPType.nSelectID = 13;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x31)) //负荷类小时响应型
			pLcdCfg->lsMPType.nSelectID = 14;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x32)) //负荷类直控型
			pLcdCfg->lsMPType.nSelectID = 15;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x33)) //发电类
			pLcdCfg->lsMPType.nSelectID = 16;
#endif
		else if(p_mp->cfg.basic.ntype == 0x09) //分支监测模块
			pLcdCfg->lsMPType.nSelectID = 17;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x13)) //分支电压感应模块
			pLcdCfg->lsMPType.nSelectID = 18;
		else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x28)) //光伏协议转换器
            pLcdCfg->lsMPType.nSelectID = 19;
        else if(p_mp->cfg.basic.ntype == Bin2Bcd(0x29)) //光伏智能断路器
            pLcdCfg->lsMPType.nSelectID = 20;
		if(pLcdCfg->lsMPType.nSelectID >= pLcdCfg->lsMPType.nMaxNum)
			pLcdCfg->lsMPType.nSelectID = 0;
		//总分
		if(p_mp->cfg.basic.istotal <= 1)
			pLcdCfg->lsMaster.nSelectID	= p_mp->cfg.basic.istotal;
#ifdef FUNC_VPP
		else if(p_mp->cfg.basic.istotal == Bin2Bcd(0x10))
			pLcdCfg->lsMaster.nSelectID = 2;
		else if(p_mp->cfg.basic.istotal == Bin2Bcd(0x11))
			pLcdCfg->lsMaster.nSelectID = 3;
		else if(p_mp->cfg.basic.istotal == Bin2Bcd(0x12))
			pLcdCfg->lsMaster.nSelectID = 4;
#endif
		//重点
		pLcdCfg->lsVIP.nSelectID	=	p_mp->cfg.basic.usertype;
		
		//拉闸
		pLcdCfg->lsPull.nSelectID	=	p_mp->cfg.basic.fun_lazha ? 1: 0;
		//最大费率数
		DF_sprintf(pLcdCfg->BMpRate,"%02d",p_mp->cfg.basic.rateNum);
		//采集器地址
        memcpy(addr,p_mp->cfg.basic.clladdr.szaddr,6);
		DF_sprintf(pLcdCfg->BCLLAddress,"%02x%02x%02x%02x%02x%02x",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
		//端口号
		switch(p_mp->cfg.basic.nport)
		{
		case 0x00: pLcdCfg->lsPorts.nSelectID = 0; break;
		case 0x01: pLcdCfg->lsPorts.nSelectID = 1; break;
		case 0x03: pLcdCfg->lsPorts.nSelectID = 2; break;
		case 0x04: pLcdCfg->lsPorts.nSelectID = 3; break;
		case 0x05: pLcdCfg->lsPorts.nSelectID = 4; break;
		case 0x06: pLcdCfg->lsPorts.nSelectID = 5; break;
		case 0x1F: pLcdCfg->lsPorts.nSelectID = 6; break;
		case 0x20: pLcdCfg->lsPorts.nSelectID = 7; break;
		case 0x21: pLcdCfg->lsPorts.nSelectID = 8; break;
		case 0x22: pLcdCfg->lsPorts.nSelectID = 9; break;
		case 0x34: pLcdCfg->lsPorts.nSelectID = 10; break;
		case 0x36: pLcdCfg->lsPorts.nSelectID = 11; break;
		case 0x37: pLcdCfg->lsPorts.nSelectID = 12; break;
		default: pLcdCfg->lsPorts.nSelectID = 13; break;
		}
		//波特率 校验位  数据位 停止位
		pLcdCfg->lsBaud.nSelectID = (uint32)Baud2Sel((uint16)(p_mp->cfg.basic.compara.byBuadRate*300));
		pLcdCfg->lsChk.nSelectID	=	p_mp->cfg.basic.compara.byPP;
		pLcdCfg->lsData.nSelectID	=	(uint8)(p_mp->cfg.basic.compara.byDD-5);
		if(pLcdCfg->lsData.nSelectID >= pLcdCfg->lsData.nMaxNum)
			pLcdCfg->lsData.nSelectID = 3;
		pLcdCfg->lsStop.nSelectID	=	p_mp->cfg.basic.compara.bySS;
		dwFlag = csg_mp_GetRatedVol(g_LCDMPNo);
		DF_sprintf(pLcdCfg->BVol,"%03d.%d",dwFlag/10,dwFlag%10);
		dwFlag = csg_mp_GetRatedCurrent(g_LCDMPNo);
		DF_sprintf(pLcdCfg->BCur,"%03d.%03d",(dwFlag/1000),(dwFlag%1000));
		switch(p_mp->cfg.extend.linetype)
		{
		case 3:	pLcdCfg->lsConn.nSelectID = 1;	break;
		case 4:	pLcdCfg->lsConn.nSelectID = 2;	break;
		default:
		case 1:	pLcdCfg->lsConn.nSelectID = 0;	break;
		}
		DF_sprintf(pLcdCfg->BPT,"%04X",p_mp->cfg.basic.TV);
		DF_sprintf(pLcdCfg->BCT,"%04X",p_mp->cfg.basic.TA);
		memcpy(pLcdCfg->szPwd,p_mp->cfg.userpwd.szUser,sizeof(p_mp->cfg.userpwd.szPwd));
		memcpy(pLcdCfg->szUser,p_mp->cfg.userpwd.szPwd,sizeof(p_mp->cfg.userpwd.szUser));
	}
	else//未修改的计量点，采用默认参数
	{
		pLcdCfg->lsVailid.nSelectID	=	0;  //默认无效
		pLcdCfg->lsRule.nSelectID	=	1;  //
		pLcdCfg->lsMPProp.nSelectID	=	0;  //
		pLcdCfg->lsVIP.nSelectID	=	1;  //
		pLcdCfg->lsBaud.nSelectID	=	2;  //
		pLcdCfg->lsChk.nSelectID	=	1;  //
		pLcdCfg->lsStop.nSelectID	=	0;  //
		pLcdCfg->lsData.nSelectID	=	3;  //
		DF_sprintf(pLcdCfg->BCLLAddress,"0");   //
		DF_sprintf(pLcdCfg->BMeteraddress,"0"); //
		DF_sprintf(pLcdCfg->BVol,"220.0");	   //
		DF_sprintf(pLcdCfg->BCur,"005.000");    //
		DF_sprintf(pLcdCfg->BPT,"0001");		   //
		DF_sprintf(pLcdCfg->BCT,"0001");		   //
		memset(pLcdCfg->szUser,0,sizeof(pLcdCfg->szUser));  //
		memset(pLcdCfg->szPwd,0,sizeof(pLcdCfg->szPwd));    //

		if (g_LCDMPNo<9)//多功能表默认参数
		{
			pLcdCfg->lsMPType.nSelectID	=	1;
			pLcdCfg->lsMaster.nSelectID	=	1;
			pLcdCfg->lsPull.nSelectID	=	0;
			pLcdCfg->lsPorts.nSelectID	=	0;
			pLcdCfg->lsConn.nSelectID	=	2;
			DF_sprintf(pLcdCfg->BMpRate,"4");
		}
		else//单相表默认参数
		{
			pLcdCfg->lsMPType.nSelectID	=	0;
			pLcdCfg->lsMaster.nSelectID	=	0;
			pLcdCfg->lsPull.nSelectID	=	1;
			pLcdCfg->lsPorts.nSelectID	=	3;
			pLcdCfg->lsConn.nSelectID	=	0;
			DF_sprintf(pLcdCfg->BMpRate,"1");
		}
	}
}

static void OnBtnOk(HPARA hObj)
{
uint32 dwParaEx[5]={0};
TWin *pWin=GetActiveWin();
TLcdModifyMeter *pLcdCfg = (TLcdModifyMeter *)(((size_t)pWin->hWinVar) + ArraySize(g_wsMMP)*sizeof(PARA_WIN_STRUCT));
CSG_METER_T mpcfg;
uint8 byIndex;
uint8 Addr[12],len;

	if (pLcdCfg->lsVailid.nSelectID == 0)
	{
	//	return;
	}
    memset(&mpcfg,0,sizeof(mpcfg));
	sys_CSGxxParaRead(g_LCDMPNo,0xE080000F,(uint8*)&mpcfg.cfg.basic,sizeof(mpcfg.cfg.basic));
    sys_CSGxxParaRead(g_LCDMPNo,0xE080001F,(uint8*)&mpcfg.cfg.extend,sizeof(mpcfg.cfg.extend));
	sys_CSGxxParaRead(g_LCDMPNo,0xE080002F,(uint8*)&mpcfg.cfg.userpwd,sizeof(mpcfg.cfg.userpwd));
    if( pLcdCfg->lsMPProp.nSelectID == 4 )
	{
		if( (g_LCDMPNo!=csg_mp_GetJCNo()) && (csg_mp_GetJCNo()<=CSG_MAX_MP_NUM) )
		{
			MsgBox( "提示","交采已存在!" );
			os_Sleep(2000);
			WinClose();
			return;
		}
	}
	//add
    mpcfg.cfg.basic.nvalid	=	pLcdCfg->lsVailid.nSelectID;
	//测量点性质
	if(pLcdCfg->lsMPProp.nSelectID < 5)
		mpcfg.cfg.basic.ncategory	=	(uint8)(pLcdCfg->lsMPProp.nSelectID+1);
	else if(pLcdCfg->lsMPProp.nSelectID == 5) //光伏逆变器
		mpcfg.cfg.basic.ncategory = 0x10;
	else if(pLcdCfg->lsMPProp.nSelectID == 6) //21版电表
#if(MUSER != MAR_GUI_ZHOU)
		mpcfg.cfg.basic.ncategory = 0x11;
#else
		mpcfg.cfg.basic.ncategory = 0x15;
#endif 
	else if(pLcdCfg->lsMPProp.nSelectID == 7) //24版电表
		mpcfg.cfg.basic.ncategory = 0x12;
	else if(pLcdCfg->lsMPProp.nSelectID == 8) //15高精度
		mpcfg.cfg.basic.ncategory = Bin2Bcd(0x14);
	else if(pLcdCfg->lsMPProp.nSelectID == 9) //光伏逆变器
		mpcfg.cfg.basic.ncategory = Bin2Bcd(0x21);
	else if(pLcdCfg->lsMPProp.nSelectID == 10) //充电桩
		mpcfg.cfg.basic.ncategory = Bin2Bcd(0x22);
	else if(pLcdCfg->lsMPProp.nSelectID == 11) //空调
		mpcfg.cfg.basic.ncategory = Bin2Bcd(0x23);
	else if(pLcdCfg->lsMPProp.nSelectID == 12) //基站
		mpcfg.cfg.basic.ncategory = Bin2Bcd(0x25);
	else if(pLcdCfg->lsMPProp.nSelectID == 13) //虚拟电厂交易单元
		mpcfg.cfg.basic.ncategory = Bin2Bcd(0x30);
	else if(pLcdCfg->lsMPProp.nSelectID == 14) //光伏协议转换器
        mpcfg.cfg.basic.ncategory = Bin2Bcd(0x28);
    else if(pLcdCfg->lsMPProp.nSelectID == 15) //光伏智能断路器
        mpcfg.cfg.basic.ncategory = Bin2Bcd(0x29);

	//地址
	memset(Addr,0,sizeof(Addr));
	len = min(strlen(pLcdCfg->BMeteraddress),12);
	memcpy(&Addr[12-len],pLcdCfg->BMeteraddress,len);
	for (byIndex=0;byIndex<6;byIndex++)
	{
		mpcfg.cfg.basic.addr.szaddr[6-byIndex-1] = (Bcd2Dec(Addr[2*byIndex])<<4)+Bcd2Dec(Addr[2*byIndex+1]);
	}
	//规约
	mpcfg.cfg.basic.protocol	=	(uint8)pLcdCfg->lsRule.nSelectID;
	//表类型
	if(pLcdCfg->lsMPType.nSelectID < 6)
		mpcfg.cfg.basic.ntype	=	(uint8)(pLcdCfg->lsMPType.nSelectID+1);
	else if(pLcdCfg->lsMPType.nSelectID == 6) //高精度表
		mpcfg.cfg.basic.ntype = 0x30;
	else if(pLcdCfg->lsMPType.nSelectID == 7) //光伏逆变器
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x21);
	else if(pLcdCfg->lsMPType.nSelectID == 8) //充电桩
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x22);
	else if(pLcdCfg->lsMPType.nSelectID == 9) //空调
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x23);
	else if(pLcdCfg->lsMPType.nSelectID == 10) //基站
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x25);
	else if(pLcdCfg->lsMPType.nSelectID == 11) //光伏协议转换单元
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x31);
	else if(pLcdCfg->lsMPType.nSelectID == 12) //分支数据监测单元
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x14);
#ifdef FUNC_VPP
	else if(pLcdCfg->lsMPType.nSelectID == 13) //负荷类日前响应型
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x30);
	else if(pLcdCfg->lsMPType.nSelectID == 14) //负荷类小时响应型
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x31);
	else if(pLcdCfg->lsMPType.nSelectID == 15) //负荷类直控型
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x32);
	else if(pLcdCfg->lsMPType.nSelectID == 16) //发电类
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x33);
#endif
	else if(pLcdCfg->lsMPType.nSelectID == 17) //分支监测模块
		mpcfg.cfg.basic.ntype = 0x09;
	else if(pLcdCfg->lsMPType.nSelectID == 18) //分支电压感应模块
		mpcfg.cfg.basic.ntype = Bin2Bcd(0x13);
	else if(pLcdCfg->lsMPType.nSelectID == 19) //光伏协议转换器
        mpcfg.cfg.basic.ntype = Bin2Bcd(0x28);
    else if(pLcdCfg->lsMPType.nSelectID == 20) //光伏智能断路器
        mpcfg.cfg.basic.ntype = Bin2Bcd(0x29);
	//总分表
	if(pLcdCfg->lsMaster.nSelectID <= 1) //总分表
		mpcfg.cfg.basic.istotal	= (uint8)pLcdCfg->lsMaster.nSelectID;
#ifdef FUNC_VPP
	else if(pLcdCfg->lsMaster.nSelectID == 2) //参加需求响应
		mpcfg.cfg.basic.istotal = Bin2Bcd(0x10);
	else if(pLcdCfg->lsMaster.nSelectID == 3) //参与电能量
		mpcfg.cfg.basic.istotal = Bin2Bcd(0x11);
	else if(pLcdCfg->lsMaster.nSelectID == 4) //参与辅助服务
		mpcfg.cfg.basic.istotal = Bin2Bcd(0x12);
#endif

	//重点表
	mpcfg.cfg.basic.usertype	=	(uint8)pLcdCfg->lsVIP.nSelectID;
	//拉合闸
	mpcfg.cfg.basic.fun_lazha	=	(uint8)pLcdCfg->lsPull.nSelectID;
	//最大费率数
	mpcfg.cfg.basic.rateNum	=	(uint8)a2i(pLcdCfg->BMpRate,strlen(pLcdCfg->BMpRate));
	//采集器地址
	memset(Addr,0,sizeof(Addr));
	len = min(strlen(pLcdCfg->BCLLAddress),12);
	memcpy(&Addr[12-len],pLcdCfg->BCLLAddress,len);
	for (byIndex=0;byIndex<6;byIndex++)
	{
		mpcfg.cfg.basic.clladdr.szaddr[6-byIndex-1] = (Bcd2Dec(Addr[2*byIndex])<<4)+Bcd2Dec(Addr[2*byIndex+1]);
	}
	//端口号
	if(pLcdCfg->lsPorts.nSelectID < 2)
		mpcfg.cfg.basic.nport = (uint8)pLcdCfg->lsPorts.nSelectID;
	else if (pLcdCfg->lsPorts.nSelectID < 6)
		mpcfg.cfg.basic.nport = (uint8)(pLcdCfg->lsPorts.nSelectID+1);
	else
		mpcfg.cfg.basic.nport = (uint8)(pLcdCfg->lsPorts.nSelectID-6+0x1F);
	//HH 波特率  HL 校验位   LH数据位  LL停止位
	mpcfg.cfg.basic.compara.byBuadRate = (uint8)(Sel2Baud((uint8)pLcdCfg->lsBaud.nSelectID)/300);
	mpcfg.cfg.basic.compara.byDD = pLcdCfg->lsData.nSelectID+5;
	mpcfg.cfg.basic.compara.byPP = pLcdCfg->lsChk.nSelectID;
	mpcfg.cfg.basic.compara.bySS = pLcdCfg->lsStop.nSelectID;
	//接线方式
	switch(pLcdCfg->lsConn.nSelectID)
	{
	case 0:	mpcfg.cfg.extend.linetype = 1;	break;
	case 1:	mpcfg.cfg.extend.linetype = 3;	break;
	default:
	case 2:	mpcfg.cfg.extend.linetype = 4;	break;
	}
	//电压
	dwParaEx[0]		=(uint32)(a2i(&(pLcdCfg->BVol[0]),3) * 10   + a2i(&(pLcdCfg->BVol[4]),1));
	mpcfg.cfg.extend.ratedvol = WBin2Bcd((uint16)dwParaEx[0]);
	//电流
	dwParaEx[1]		=	(uint32)(a2i(&(pLcdCfg->BCur[0]),3) * 1000 + a2i(&(pLcdCfg->BCur[4]),3));
	dwParaEx[3]		=	(uint32)a2i(pLcdCfg->BPT,strlen(pLcdCfg->BPT));
	dwParaEx[4]		=	(uint32)a2i(pLcdCfg->BCT,strlen(pLcdCfg->BCT));
	dwParaEx[1] = DWBin2Bcd(dwParaEx[1]);
 	memcpy(mpcfg.cfg.extend.ratedcurrent.databuf,(uint8*)&dwParaEx[1],3);
	mpcfg.cfg.basic.TA = WBin2Bcd((uint16)dwParaEx[4]);
	mpcfg.cfg.basic.TV = WBin2Bcd((uint16)dwParaEx[3]);

	memcpy(mpcfg.cfg.userpwd.szUser,pLcdCfg->szUser,8);
	memcpy(mpcfg.cfg.userpwd.szPwd,pLcdCfg->szPwd,8);

	if(sys_CSGxxParaWrite(g_LCDMPNo,0xE080000F,(uint8*)&mpcfg.cfg.basic,sizeof(mpcfg.cfg.basic)))
	{
		MsgBox( "提示","修改失败!" );
		os_Sleep(2000);
		WinClose();
	}
	sys_CSGxxParaWrite(g_LCDMPNo,0xE080001F,(uint8*)&mpcfg.cfg.extend,sizeof(mpcfg.cfg.extend));
	sys_CSGxxParaWrite(g_LCDMPNo,0xE080002F,(uint8*)&mpcfg.cfg.userpwd,sizeof(mpcfg.cfg.userpwd));
}

void ModifyMeterPara(HPARA hPara)
{
	//CheckPass(_ModifyMeterPara);	
	_ModifyMeterPara(hPara);
}

void LCDAddMeter(HPARA hPara)
{
	CheckPass(MeterSelectMp,hPara);
}

