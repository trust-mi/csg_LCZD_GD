///////////////////////////////////////////////////////////////
//	文 件 名 : std_meterFunc.c
//	文件功能 : 计量点操作函数
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
void OnValidSel(HPARA hObj);
void OnRuleSel(HPARA hObj);
void OnMPPropSel(HPARA hObj);
void OnTypeSel(HPARA hObj);
void OnPortSel(HPARA hObj);
void OnBaudSel(HPARA hObj);
void OnChkSel(HPARA hObj);
void OnDataSel(HPARA hObj);
void OnStopSel(HPARA hObj);
void OnMasterSel(HPARA hObj);
void OnVIPSel(HPARA hObj);
void OnPullSel(HPARA hObj);
void OnConnSel(HPARA hObj);
void TransMeterAddr(const char *szAddr, uint16 *rAddrEx, uint32 *rAddr);
void TransCLLAddr( const char *szAddr, uint8 *rCLLAddr, uint32 dwCLLSize);
void TransCLLAddrHex(const char *szAddr, uint16 *rAddrEx, uint32 *rAddr);
/*---------------------------------------------------------------------*/
/* 将字符串表地址转换为WORDDWORD BCD码								   */
/*---------------------------------------------------------------------*/
void TransMeterAddr(const char *szAddr, uint16 *rAddrEx, uint32 *rAddr)
{
int nLen, i;
uint16 wAddrEx = 0;
uint32 dwAddr =0;
	
	CHECKPTR0(rAddrEx);
	CHECKPTR0(rAddr);
	CHECKPTR0(szAddr);
	
	nLen = strlen(szAddr);
	for(i=0;i<min(nLen,8);i++)
	{
		dwAddr += ((szAddr[nLen-i-1]-'0')<<(4*i));
	}
	for(i=8;i<nLen;i++)
	{
		wAddrEx += ((szAddr[nLen-i-1]-'0')<<(4*(i-8)));
	}
	*rAddrEx = wAddrEx;
	*rAddr = dwAddr;
}


/*---------------------------------------------------------------------*/
/* 将字符串表地址转换为WORDDWORD HEX码								   */
/*---------------------------------------------------------------------*/
void TransCLLAddrHex(const char *szAddr, uint16 *rAddrEx, uint32 *rAddr)
{
char Hex[16]={'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
int nLen, i ,iHex;
uint16 wAddrEx = 0;
uint32 dwAddr =0;
char Ch;
	
	CHECKPTR0(rAddrEx);
	CHECKPTR0(rAddr);
	CHECKPTR0(szAddr);

	nLen = strlen(szAddr);
	for(i=0;i<min(nLen,8);i++)
	{
		Ch = szAddr[nLen-i-1];
		for(iHex = 0;iHex<16;iHex++)
		{
			if (Hex[iHex] == Ch)
			{
				dwAddr += (iHex<<(4*i));
				break;
			}
		}
		if (iHex>16)
		{
			dwAddr = 0;
		}
	}

	for(i=8;i<nLen;i++)
	{
		Ch = szAddr[nLen-i-1];
		for(iHex = 0;iHex<16;iHex++)
		{
			if (Hex[iHex] == Ch)
			{
				wAddrEx += (iHex<<(4*(i-8)));
				break;
			}
		}
		if (iHex>16)
		{
			wAddrEx = 0;
		}
	}
	*rAddrEx = wAddrEx;
	*rAddr = dwAddr;
}


/*---------------------------------------------------------------------*/
/* 将字符串表地址转换集中器 BCD码									   */
/*---------------------------------------------------------------------*/
void TransCLLAddr( const char *szAddr, uint8 *rCLLAddr, uint32 dwCLLSize )
{
int nLen, i;
	
	CHECKPTR0(szAddr);
	CHECKPTR0(rCLLAddr);
	memset( rCLLAddr, 0, dwCLLSize );
	nLen=strlen(szAddr);
	for(i=0;i<nLen;i++)
	{
		if (i%2)
		{
			rCLLAddr[i/2] |= (szAddr[nLen-i-1]-'0')<<4;
		}
		else
			rCLLAddr[i/2] = szAddr[nLen-i-1]-'0';
	}
}


/*---------------------------------------------------------------------*/
/* 计量点有效属性													   */
/*---------------------------------------------------------------------*/
void OnValidSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	if (p->nSelectID)
	{
		p->pszMsg = "有效";
	}
	else
	{
		p->pszMsg = "无效";
	}
}


/*---------------------------------------------------------------------*/
/* 规约																   */
/*---------------------------------------------------------------------*/
void OnRuleSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "DLT645-97";	break;
	case 1: p->pszMsg = "DLT645-07";	break;
	case 2: p->pszMsg = "广东97";	break;
	case 3: p->pszMsg = "广东07";	break;
	case 4: p->pszMsg = "威胜";		break;
	case 5: p->pszMsg = "兰吉尔B";	break;
	case 6: p->pszMsg = "兰吉尔D";	break;
	case 7: p->pszMsg = "EDMI";		break;
	case 8: p->pszMsg = "ABB";		break;
	case 9: p->pszMsg = "埃托利";	break;
	case 10: p->pszMsg = "EMAIL";	break;
	case 11: p->pszMsg = "CJ/T188"; break;
	case 13: p->pszMsg = "量测开关";break;
	default: p->pszMsg = "其他";	break;
	}
}

/*---------------------------------------------------------------------*/
/* 测量点性质规约													   */
/*---------------------------------------------------------------------*/
void OnMPPropSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "485表";	break;
	case 1: p->pszMsg = "模拟量";	break;
	case 2: p->pszMsg = "脉冲量";	break;
	case 3: p->pszMsg = "计算值";	break;
	case 4: p->pszMsg = "交流采样";	break;
	case 5: p->pszMsg = "15版表";   break;
	case 6: p->pszMsg = "21版表";	break;
	case 7: p->pszMsg = "24版表";	break;
#if(MUSER == MAR_GUANG_ZHOU)
	case 8: p->pszMsg = "分支数据监测单元";	break;
#else
	case 8: p->pszMsg = "15高精度";break;
#endif
	case 9: p->pszMsg = "光伏逆变器";break;
	case 10: p->pszMsg = "充电桩";	break;
	case 11: p->pszMsg = "空调";	break;
	case 12: p->pszMsg = "基站";	break;
	case 13: p->pszMsg = "虚拟电厂交易单元";	break;
	case 14: p->pszMsg = "光伏协议转换器";    break;
    case 15: p->pszMsg = "光伏智能断路器";    break;
	}
}

/*---------------------------------------------------------------------*/
/* 电能表类型														   */
/*---------------------------------------------------------------------*/
void OnTypeSel(HPARA hObj)
{//电能表类型：	01，单相电子表；02，多功能表；03，其他类型
//4-6:故障指示器

TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "单相表";		break;
	case 1: p->pszMsg = "多功能表";		break;
	case 2: p->pszMsg = "三相电子表";	break;
#if ((MUSER == MAR_YUN_NAN) && (APP_SEL == APP_FK))
    case 3:  p->pszMsg = "其他类型";	break;
#else
    case 3: p->pszMsg = "分支装置";		break;
	case 5: p->pszMsg = "网关表管理单元";	break;
#endif
	case 4: p->pszMsg = "智能量测";		break;
	case 6:	p->pszMsg = "高精度表";		break;
	case 7: p->pszMsg = "光伏逆变器";	break;
	case 8: p->pszMsg = "充电桩";		break;
	case 9: p->pszMsg = "空调";			break;
	case 10: p->pszMsg = "基站";		break;
	case 11: p->pszMsg = "协议转换单元"; break;
	case 12: p->pszMsg = "分支数据监测单元";  break;
#ifdef FUNC_VPP
	case 13: p->pszMsg = "负荷类日前响应型";  break;
	case 14: p->pszMsg = "负荷类小时响应型";  break;
	case 15: p->pszMsg = "负荷类直控型";  break;
	case 16: p->pszMsg = "发电类";  break;
#endif
	case 17: p->pszMsg = "分支监测模块";  break;
	case 18: p->pszMsg = "分支电压感应模块";  break;
	case 19: p->pszMsg = "光伏协议转换器";    break;
    case 20: p->pszMsg = "光伏智能断路器";    break;
	default: p->pszMsg = "未知类型";	break;
	}
}

/*---------------------------------------------------------------------*/
/* 端口选择															   */
/*---------------------------------------------------------------------*/
void OnPortSel(HPARA hObj)
{//00H~1EH表示485端口1~31；1FH表示载波通道；20H表示无线；30H表示其他。
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "RS485-01";	break;
	case 1: p->pszMsg = "RS485-02";	break;
	case 2: p->pszMsg = "RS485-04";	break;
	case 3: p->pszMsg = "RS485-05";	break;
	case 4: p->pszMsg = "RS485-06";	break;
	case 5: p->pszMsg = "RS485-07";	break;
	case 6: p->pszMsg = "载波";		break;
	case 7: p->pszMsg = "无线";		break;
	case 8: p->pszMsg = "光纤";     break;
	case 9: p->pszMsg = "混合";     break;
	case 10: p->pszMsg = "本体分支";	break;
	case 11: p->pszMsg = "扩展槽位1分支";	break;
	case 12: p->pszMsg = "扩展槽位2分支";	break;
	case 13: p->pszMsg = "其他";	break;
	}
}

/*---------------------------------------------------------------------*/
/* 波特率选择														   */
/*---------------------------------------------------------------------*/
void OnBaudSel(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0:	p->pszMsg = "300";	break;
	case 1:	p->pszMsg = "600";	break;
	case 2:	p->pszMsg = "1200";	break;
	case 3:	p->pszMsg = "2400";	break;
	case 4:	p->pszMsg = "4800";	break;
	case 5:	p->pszMsg = "7200";	break;
	case 6:	p->pszMsg = "9600";	break;
	case 7:	p->pszMsg = "19200";break;
	case 8: p->pszMsg = "38400";break;
	case 9: p->pszMsg = "57600";break;
	case 10: p->pszMsg ="115200";break;
		
	case 11: p->pszMsg = "10k";break;
	case 12: p->pszMsg = "25k";break;
	case 13: p->pszMsg = "50k";break;
	case 14: p->pszMsg = "125k";break;
	case 15: p->pszMsg = "250k";break;
	case 16: p->pszMsg = "500k";break;
	case 17: p->pszMsg = "1M";break;
	default: p->pszMsg = "自适应";break;
	}
}

uint8 Baud2Sel(uint16 wBaud)
{
	switch(wBaud)
	{
	default:
	case 300:  return 0;
	case 600:  return 1;
	case 1200: return 2;
	case 2400: return 3;
	case 4800: return 4;
	case 7200: return 5;
	case 9600: return 6;
	case 19200:return 7;
	}
}
uint16 Sel2Baud(uint8 sel)
{
	uint16 baud[] = {300,600,1200,2400,4800,7200,9600,19200};
	if(sel < ArraySize(baud))
		return baud[sel];
	return 2400;
}

/*---------------------------------------------------------------------*/
/* 校验位选择														   */
/*---------------------------------------------------------------------*/
void OnChkSel(HPARA hObj)
{//0：无校验；1：偶校验；2：奇校验；缺省为偶校验;
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "无校验";	break;
	case 1: p->pszMsg = "偶校验";	break;
	case 2: p->pszMsg = "奇校验";	break;
	}
}

/*---------------------------------------------------------------------*/
/* 数据位选择														   */
/*---------------------------------------------------------------------*/
void OnDataSel(HPARA hObj)
{//5,6,7,8；缺省8位；
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID+5)
	{
	case 5: p->pszMsg = "5";	break;
	case 6: p->pszMsg = "6";	break;
	case 7: p->pszMsg = "7";	break;
	case 8: p->pszMsg = "8";	break;
	}
}

/*---------------------------------------------------------------------*/
/* 停止位选择														   */
/*---------------------------------------------------------------------*/
void OnStopSel(HPARA hObj)
{//0：1位；1：1.5位；2：2位；缺省1
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "1位";	break;
	case 1: p->pszMsg = "1.5位";	break;
	case 2: p->pszMsg = "2位";	break;
	}

}

/*---------------------------------------------------------------------*/
/* 是否总表															   */
/*---------------------------------------------------------------------*/
void OnMasterSel(HPARA hObj)
{///总分类型：0，用户表；1，总表
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "用户表";		break;
	case 1: p->pszMsg = "总表";			break;
#ifdef FUNC_VPP
	case 2: p->pszMsg = "参加需求响应";	break;
	case 3: p->pszMsg = "参与电能量";	break;
	case 4: p->pszMsg = "参与辅助服务";	break;
#endif
	default: p->pszMsg = " ";			break;
	}
}

/*---------------------------------------------------------------------*/
/* 是否重点用户														   */
/*---------------------------------------------------------------------*/
void OnVIPSel(HPARA hObj)
{//重点用户属性：0，普通用户；1，重点用户 2，分布式光伏发电用户；3，充电桩用户 
	TListInfo *p=(TListInfo *)hObj;
	
	if (p->nSelectID == 0)
	{
		p->pszMsg = "普通用户";
	}
	else if (p->nSelectID == 1)
	{
		p->pszMsg = "重点用户";
	}
	else if (p->nSelectID == 2)
	{
		p->pszMsg = "光伏发电用户";
	}
	else if(p->nSelectID == 3)
	{
#if(MUSER == MAR_YUN_NAN)
		p->pszMsg = "充电桩用户";
#else
		p->pszMsg = "现货交易用户";
#endif
	}
}

/*---------------------------------------------------------------------*/
/* 是否具备拉闸功能													   */
/*---------------------------------------------------------------------*/
void OnPullSel(HPARA hObj)
{//拉闸功能：0，不带拉闸；1，带拉闸；
TListInfo *p=(TListInfo *)hObj;

	if (p->nSelectID)
	{
		p->pszMsg = "带拉闸";
	}
	else
	{
		p->pszMsg = "不带拉闸";
	}
}

/*---------------------------------------------------------------------*/
/* 连接方式															   */
/*---------------------------------------------------------------------*/
void OnConnSel(HPARA hObj)
{//测量点接线方式：01单相，03:三相三线；04:三相四线
TListInfo *p=(TListInfo *)hObj;

	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "单相";	break;
	case 1: p->pszMsg = "三相三线";	break;
	case 2: p->pszMsg = "三相四线";	break;
	}
}
