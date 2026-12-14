///////////////////////////////////////////////////////////////
//	文 件 名 : mpPara.c
//	文件功能 : 基本测量点参数配置
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : APPS
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "md5.h"
#include "../../CSG2019/CSG2019.h"
#include "SdataCenter.h"
#include "usrfunc.h"
extern uint8 sys_CSGxxParaWrite(uint16 mNo,uint32 dataid,uint8 *pData,uint32 wMaxLen);

extern uint8 checkflag;
extern TCsgCfg *pGetCsgCfg(void);
extern void M645_ResetAllLoadGap(void);

#ifdef FUNC_LVTS
FZSta FzStatus={0};
#endif

CSG_METER_T *pGetMeter(uint16 mNo)
{
	TCsgCfg *psys=pGetCsgCfg();
	if(mNo >= CSG_MAX_MP_NUM)
		return NULL;
	return &psys->metCfgs[mNo];
}
///////////////////////////////////////////////////////////////
//	函 数 名 : csg_mp_IsValid
//	函数功能 : 测量点是否有效
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : BOOL
//	参数说明 : mpno 测量点号
///////////////////////////////////////////////////////////////
BOOL csg_mp_IsValid(uint16 mpno)
{
    CSG_METER_T *p_mp = pGetMeter(mpno);

	//if(mpno == 0)
	//	return TRUE;
	CHECKPTR(p_mp,FALSE);
	return (p_mp->cfg.basic.nvalid == 1);
}

BOOL csg_mp_IsValid_Ex(uint16 mpno)
{//测量点有效且非交采
    CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);
	return ((p_mp->cfg.basic.nvalid == 1) && (p_mp->cfg.basic.ncategory != MP_SAMPLE));
}

#ifdef FUNC_LVTS
BOOL csg_mp_NeedTaskReport(uint16 mpno)
{//任务数据主动上报：分支电压感应测量点不上报；分支监测测量点被屏蔽后不上报
	if (mpno >= 1640 && mpno <= 1651)
		return FALSE;
	if (mpno >= 1600 && mpno <= 1611)
	{
		if (FzStatus.Fzmp_Regisvalid & (1 << (mpno - 1600)))
			return FALSE;
	}
	return TRUE;
}
#endif

BOOL csg_GetMPAddr(uint16 mpno,TSA *saa)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);
	if(p_mp->cfg.basic.nvalid)
	{
		// 不在范围内，使用原始地址
		memcpy(saa->addr, p_mp->cfg.basic.addr.szaddr, 6);

#ifdef FUNC_LVTS
		csg_mp_fzAddr(mpno,&saa->addr[0]);
#endif
		saa->len = 5;
		return TRUE;
	}
	return FALSE;
}

uint16 csg_GetMPBaud(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	uint16 baud = 9600;

	if(p_mp)
	{
		if(p_mp->cfg.basic.nvalid)
		{
			baud = p_mp->cfg.basic.compara.byBuadRate * 300;
		}
	}
	return baud;
}

char csg_GetMPParity(uint16 mpno)
{
	CSG_METER_T* p_mp = pGetMeter(mpno);
	char parity = 'E';

	if (p_mp)
	{
		if (p_mp->cfg.basic.nvalid)
		{
			if (p_mp->cfg.basic.compara.byPP == 1)
				parity = 'E';
			else if (p_mp->cfg.basic.compara.byPP == 2)
				parity = 'O';
			else if (p_mp->cfg.basic.compara.byPP == 0)
				parity = 'N';
		}
	}
	return parity;
}

BOOL csg_MPAddr2No(uint8 *pAddr,uint16 *pwNo)
{
	CSG_METER_T *p_mp;
	uint16 i;
	uint8 szaddr[6];

	for(i=0; i<CSG_MAX_MP_NUM; i++)
	{
		p_mp = pGetMeter(i);
		if(p_mp->cfg.basic.nvalid)
		{
			memcpy(szaddr, p_mp->cfg.basic.addr.szaddr, 6);
#ifdef FUNC_LVTS
			csg_mp_fzAddr(i,&szaddr[0]);
#endif
			if(memcmp(szaddr,pAddr,6) == 0)
			{
				*pwNo = i;
				return TRUE;
			}
		}
	}
	return FALSE;
}

BOOL csg_mp_IsAddrValid(uint8 *pAddr)
{
	CSG_METER_T *p_mp;
	uint16 i;

	for(i=0; i<CSG_MAX_MP_NUM; i++)
	{
		p_mp = pGetMeter(i);
		if(p_mp->cfg.basic.nvalid)
		{
			if(memcmp(p_mp->cfg.basic.addr.szaddr,pAddr,6) == 0)
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

BOOL csg_DelMP(uint16 mpno,BOOL bWritedb)
{
    CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);

	p_mp->cfg.basic.nvalid = 0;
	memset(&p_mp->cfg.basic,0,sizeof(p_mp->cfg.basic));
	if(bWritedb)
	{
		DBC_READDATA_T dbDel;
		dbDel.afn    = 0x04;
		dbDel.metid  = mpno;
		dbDel.dataid = 0xE080000F;
		return dataCenter_DeleteNormalData(&dbDel,NULL,0);
	}
	return TRUE;
}

BOOL csg_mp_IsPublic(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);
	
    if(p_mp->nIndex <= MAX_MULTIMETER_NUM)
		return TRUE;
	if (p_mp->cfg.basic.ncategory == 0x05)
		return TRUE;
	else if(p_mp->cfg.basic.nport <= 0x1E)
		return TRUE;
	else
		return FALSE;
}

BOOL csg_mp_IsVIP(uint16 mpno)
{
    CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);

    return (p_mp->cfg.basic.usertype == 1);
}

BOOL csg_mp_IsMulti(uint16 mpno)
{
    CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);

    return (p_mp->cfg.basic.ntype == 2);
}

BOOL csg_mp_IsSingle(uint16 mpno)
{
    CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);

    return (p_mp->cfg.basic.usertype == 0);
}

BOOL csg_mp_IsZBPort(uint16 mpno)
{
    CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);

    if(p_mp->cfg.basic.nport==0x1F || p_mp->cfg.basic.nport==0x20)
		return TRUE;
	return FALSE;
}

BOOL csg_mp_IsRS485Port(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);

    if((p_mp->cfg.basic.nport >=0) && (p_mp->cfg.basic.nport <= 0x1E))
		return TRUE;
	return FALSE;
}

BOOL csg_mp_info(uint16 mpno,uint8 *addr,uint8 *protocol,uint8 *port)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);
	if(p_mp->cfg.basic.nvalid == 0)
		return FALSE;
	if(addr)
		memcpy(addr,p_mp->cfg.basic.addr.szaddr,6);
	if(protocol)
		*protocol = (uint8)p_mp->cfg.basic.protocol;
	if(port)
		*port = (uint8)p_mp->cfg.basic.nport;
	return TRUE;
}

//测点类型是否为双控设备
BOOL csg_mp_checkAttr(uint16 mpno,uint8 attr)
{
	CSG_METER_T *p;
	
	p = pGetMeter(mpno);
	if(NULL == p)
		return FALSE;
	if(p->cfg.basic.nvalid != 1)
		return FALSE;
	if(Bcd2Bin(p->cfg.basic.ntype) != attr)
		return FALSE;
	return TRUE;
}

BOOL csg_mp_checkCategory(uint16 mpno,uint8 ncategory)
{
	CSG_METER_T *p;
	
	p = pGetMeter(mpno);
	if(NULL == p)
		return FALSE;
	if(p->cfg.basic.nvalid != 1)
		return FALSE;
	if(p->cfg.basic.ncategory != ncategory)
		return FALSE;
	return TRUE;
}

BOOL csg_mp_IsGy07(uint16 mpno)
{
	CSG_METER_T* p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp, FALSE);
	if (p_mp->cfg.basic.protocol == 1)
		return TRUE;
	else if (p_mp->cfg.basic.protocol == 3)
		return TRUE;
	else
		return FALSE;
}

BOOL csg_mp_IsGy97(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,FALSE);
	if (p_mp->cfg.basic.protocol == 0)
		return TRUE;
	else if (p_mp->cfg.basic.protocol == 2)
		return TRUE;
	else
	return FALSE;
}

uint16 csg_mp_GetRatedVol(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);

	CHECKPTR(p_mp,0);

	return (WBcd2Bin(p_mp->cfg.extend.ratedvol));
}

uint32 csg_mp_GetRatedCurrent(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	uint32 rated_cur = 0;

	if(p_mp)
	{
		rated_cur = MDW(0,p_mp->cfg.extend.ratedcurrent.databuf[2],p_mp->cfg.extend.ratedcurrent.databuf[1], \
			p_mp->cfg.extend.ratedcurrent.databuf[0]);
		rated_cur = DWBcd2Bin(rated_cur);
	}
	return rated_cur;
}

BOOL csg_mp_ctpt(uint16 mpno,uint16 *ct,uint16 *pt)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	
	if(p_mp)
	{
		if(ct)
			*ct = WBcd2Bin((uint16)p_mp->cfg.basic.TA);
		if(pt)
			*pt = WBcd2Bin((uint16)p_mp->cfg.basic.TV);
		return TRUE;
	}
	return FALSE;
}

uint16 csg_mp_GetJCNo(void)
{
	return 0;
}

BOOL csg_mp_IsJCValid(void)
{
	uint16 jcno = csg_mp_GetJCNo();
    CSG_METER_T *p_mp = pGetMeter(jcno);

	if(p_mp->cfg.basic.nvalid)
	{
		if(p_mp->cfg.basic.ncategory == MP_SAMPLE)
			return TRUE;
	}
	return FALSE;
}

BOOL csg_mp_IsPulse(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);

	if(csg_mp_IsValid(mpno))
	{
		return (p_mp->cfg.basic.ncategory == 3);
	}
	return FALSE;
}


/**************************************************************
 *	函 数 名 : GetMetIdleNo
 *	函数功能 : 取一个未占用的电表/交采排序号
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月8日
 *	返 回 值 : uint16
 *	参数说明 : void
**************************************************************/
uint16 csg_mp_getIdleNo(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	uint16 wNo;

	CHECKPTR(p_mp,0xFFFF);

	//测量点号已经存在 LCD
	if(p_mp->cfg.basic.nvalid)
		return mpno;

	//找到一个空闲的
	for(wNo=mpno+1;wNo<CSG_MAX_MP_NUM;wNo++)
	{
		p_mp = pGetMeter(wNo);
		if(p_mp->cfg.basic.nvalid == 0)
			return wNo;
	}
	return 0xFFFF;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetMPNum
//	函数功能 : 获取测量点统计数量
//  参数说明 : [IN]byType,0-所有测量点，1、普通用户表 ,2、多功能表,3、重点用户表总数
//           : 10、全部RS485测量点，11~17、第1路485~第7路485测量点，18、全部载波测量点
///////////////////////////////////////////////////////////////
uint16 GetMPNum(uint8 byType,uint8 *pOutFlag)
{//系统中有效测量点个数
	uint16 i;
    uint16 num = 0;
	
	if(byType >= 11 && byType <= 17)
	{
		return csg_mp_GetNumInPort((uint8)(byType-11),pOutFlag);
	}
	
	for(i=1; i<CSG_MAX_MP_NUM; i++)
	{
		if(!csg_mp_IsValid(i))
			continue;
		if(byType == 0)
		{
			num++;
			if(NULL != pOutFlag)
				SetDot(pOutFlag,i,CSG_MAX_MP_NUM);
		}
		else if(byType == 1)
		{
			if(csg_mp_IsSingle(i))
				num++;
		}
		else if(byType == 2)
		{
			if(csg_mp_IsMulti(i))
				num++;
		}
		else if(byType == 3)
		{
			if(csg_mp_IsVIP(i))
				num++;
		}
		else if(byType == 10)
		{
			if(csg_mp_IsRS485Port(i))
			{
				num++;
				if(NULL != pOutFlag)
					SetDot(pOutFlag,i,CSG_MAX_MP_NUM);
			}
		}
		else if(byType == 18)
		{
			if(csg_mp_IsZBPort(i))
			{
				num++;
				if(NULL != pOutFlag)
					SetDot(pOutFlag,i,CSG_MAX_MP_NUM);
			}
		}
	}
	return num;
}

void csg_mp_GetVipList(uint16 *plist, uint16 wMaxNum)
{
	uint16 i;
    uint16 num = 0;

	for(i=1; i<CSG_MAX_MP_NUM; i++)
	{
        if(csg_mp_IsValid(i))
		{
			if(csg_mp_IsVIP(i))
			{
				if(num < wMaxNum)
					plist[num++] = i;
			}
		}
	}
}

void csg_mp_GetMD5(uint16 mpno,uint8 *pHash, uint8 len)
{
	MD5_CTX md5;
	uint8 buf[29];

	MD5Init(&md5);				//初始化

	if(sys_CSGxxParaRead(mpno,0xE080000F,buf,29) == CSG_PARAM_SUCCESS)
	{
		if(buf[0])
		{
			MD5Update(&md5,buf,29);	//进行初步分组加
		}
	}
	MD5Final(&md5,pHash);		//进行后序的补足，并加密
}

//清除所有测点
void csg_mp_clearAll(void)
{
	TCsgCfg *psys=pGetCsgCfg();

	memset(psys->metCfgs,0,sizeof(psys->metCfgs));
	M645_ResetAllLoadGap();
}
///////////////////////////////////////////////////////////////
//	698协议电表
///////////////////////////////////////////////////////////////
void set_mp_safemode(uint16 wMPSeqNo,BOOL bUse)
{
//	TCsgCfg *pSys=pGetCsgCfg();
	
	if(wMPSeqNo >= MAX_MP_NUM)
		return;
// 	if(bUse)
// 		pSys->safmodeValid[wMPSeqNo>>3]	|= 1<<(wMPSeqNo&0x07);
// 	else
// 		pSys->safmodeValid[wMPSeqNo>>3]	&= ~(1<<(wMPSeqNo&0x07));
}

BOOL SafeModeIsInit(uint16 wMPSeqNo)
{
//	TCsgCfg *pSys=pGetCsgCfg();
	
	if(wMPSeqNo >= MAX_MP_NUM)
		return FALSE;
	return TRUE;
//	return	((pSys->safmodeInit[wMPSeqNo>>3] & (1<<(wMPSeqNo&0x07))) != 0);
}

BOOL IsUseSafeMode(uint16 wMPSeqNo)
{
//	TCsgCfg *pSys=pGetCsgCfg();
	
	if(wMPSeqNo >= MAX_MP_NUM)
		return FALSE;
	return FALSE;
//	return	((pSys->safmodeValid[wMPSeqNo>>3] & (1<<(wMPSeqNo&0x07))) != 0);
}

void write_mp_meterno(WORD wMPSeqNo,BYTE *meterno)
{

}

BOOL TSA2MPSeqNo(TSA *sa,uint8 byType,uint16 *pwMPSeqNo)
{
	CSG_METER_T *p_mp;
	uint16 i;
	
	for(i=0; i<CSG_MAX_MP_NUM; i++)
	{
		p_mp = pGetMeter(i);
		if(p_mp->cfg.basic.nvalid)
		{
			if(memcmp(p_mp->cfg.basic.addr.szaddr,sa->addr,6) == 0)
			{
				*pwMPSeqNo = i;
				return TRUE;
			}
		}
	}	
	*pwMPSeqNo	= 0;
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	配电信息
///////////////////////////////////////////////////////////////
#ifdef FUNC_DATASHARE
BOOL csg_mp_SetGuid(uint8 *addr,char *guid,uint8 len,BOOL isJC)
{
	CSG_METER_T *p_mp;
	uint16 i;

	if (isJC)
	{
		p_mp = pGetMeter(0);
		memcpy(p_mp->cfg.pdinfo.guid,guid,strlen(guid));
		p_mp->cfg.pdinfo.flag |= BIT1;
		return TRUE;
	}
	for(i=1; i<CSG_MAX_MP_NUM; i++)
	{
		p_mp = pGetMeter(i);
		if(p_mp->cfg.basic.nvalid)
		{
			if(memcmp(p_mp->cfg.basic.addr.szaddr,addr,6) == 0)
			{
				memcpy(p_mp->cfg.pdinfo.guid,guid,strlen(guid));
				p_mp->cfg.pdinfo.flag |= BIT1;
				return TRUE;
			}
		}
	}
	return FALSE;
}

BOOL csg_mp_SetStaGuid(uint8 *addr,char *guid,uint8 len,BOOL iscco)
{
	CSG_METER_T *p_mp;
	uint16 i;

	if (iscco)
	{
		p_mp = pGetMeter(0);
		memcpy(p_mp->cfg.pdinfo.staguid,guid,strlen(guid));
		p_mp->cfg.pdinfo.flag |= BIT3;
		p_mp->cfg.pdinfo.flag |= BIT7;
		return TRUE;
	}
	for(i=1; i<CSG_MAX_MP_NUM; i++)
	{
		p_mp = pGetMeter(i);
		if(p_mp->cfg.basic.nvalid)
		{
			if(memcmp(p_mp->cfg.basic.addr.szaddr,addr,6) == 0)
			{
				memcpy(p_mp->cfg.pdinfo.staguid,guid,strlen(guid));
				p_mp->cfg.pdinfo.flag |= BIT3;
				return TRUE;
			}
		}
	}
	return FALSE;
}

BOOL csg_mp_GetGuid(uint16 mpno,char *addr,char *guid)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
//	uint8 *pBuff = NULL;
	uint8 paddr[6];

	CHECKPTR(guid,FALSE);
	if(csg_mp_IsValid(mpno))
	{
		if(p_mp->cfg.pdinfo.flag&BIT1)
			memcpy(guid,p_mp->cfg.pdinfo.guid,strlen(p_mp->cfg.pdinfo.guid)+1);
		else
			return FALSE;
		if (addr)
		{
			memcpy(paddr,p_mp->cfg.basic.addr.szaddr,6);
			InvertBuf(6,paddr);
			Oct2Str(paddr,6,addr,13);
		}
		return TRUE;
	}
	return FALSE;
}

BOOL csg_mp_GetStaGuid(uint16 mpno,char *addr,char *guid)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
//	uint8 *pBuff = NULL;
	uint8 paddr[6];
	
	CHECKPTR(guid,FALSE);
	if(csg_mp_IsValid(mpno))
	{
		if(p_mp->cfg.pdinfo.flag&BIT3)
			memcpy(guid,p_mp->cfg.pdinfo.staguid,strlen(p_mp->cfg.pdinfo.staguid)+1);
		else
			return FALSE;
		if (addr)
		{
			memcpy(paddr,p_mp->cfg.basic.addr.szaddr,6);
			InvertBuf(6,paddr);
			Oct2Str(paddr,6,addr,13);
		}
		return TRUE;
	}
	return FALSE;
}

BOOL csg_mp_SetDevSta(uint16 mpno,uint8 online)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	
	if(csg_mp_IsValid(mpno))
	{
		if(online)
			p_mp->cfg.pdinfo.flag |= BIT7;
		else
			p_mp->cfg.pdinfo.flag &= ~BIT7;
		if ( ((p_mp->cfg.pdinfo.flag & BIT7) ? 1 : 0) != online )
		{
			checkflag &= ~(BIT0|BIT2);
			p_mp->cfg.pdinfo.flag |= BIT6;
		}
		return TRUE;
	}
	return FALSE;
}

uint8 csg_mp_GetDevSta(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	
	if(csg_mp_IsValid(mpno))
	{
		if(p_mp->cfg.pdinfo.flag&BIT7)
			return 1;
	}
	return 0;
}

BOOL csg_mp_ClearPdFlag(uint16 mpno)
{
	CSG_METER_T *p_mp = pGetMeter(mpno);
	
	if(csg_mp_IsValid(mpno))
	{
		p_mp->cfg.pdinfo.flag = 0;
	}
	return TRUE;
}

static uint32 _csg_mp_GetPdDevOnline(HPARA hDev)
{
	CSG_METER_T *p_mp;
	uint16 i;
	
	for(i=0; i<CSG_MAX_MP_NUM; i++)
	{
		p_mp = pGetMeter(i);
		if(p_mp->cfg.basic.nvalid)
		{
			if((strstr((char *)hDev,p_mp->cfg.pdinfo.guid)&&(strlen(p_mp->cfg.pdinfo.guid))) 
				|| (strstr((char *)hDev,p_mp->cfg.pdinfo.staguid)&&(strlen(p_mp->cfg.pdinfo.staguid))))
			{
				if (p_mp->cfg.pdinfo.flag&BIT7)
					return 1;
				else
					return 0;
			}
		}
	}
	//找不到默认为0
	return 0;
}

uint32 request_devStatus(HPARA hDev,HPARA hName)
{
	if(strcmp((char *)hName,"online") == 0)
		return _csg_mp_GetPdDevOnline(hDev);
	return 0xFF;
}

#endif
///////////////////////////////////////////////////////////////
//	函 数 名 : csg_mp_GetNumInPort
//	函数功能 : 获取指定端口下的测量点数量
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : BOOL
//	参数说明 : mpno 测量点号
///////////////////////////////////////////////////////////////
uint16 csg_mp_GetNumInPort(uint8 portno,uint8 *poutflag)
{
CSG_METER_T *p_mp;
uint16 i;
uint16 num;

	num = 0;
	for(i=0; i<CSG_MAX_MP_NUM; i++)
	{
		p_mp = pGetMeter(i);
		if (p_mp)
		{
			if (p_mp->cfg.basic.nvalid == 1)
			{
				if (p_mp->cfg.basic.nport == portno)
				{
					num ++;
					if(NULL != poutflag)
						SetDot(poutflag,i,CSG_MAX_MP_NUM);
				}
			}
		}
	}
	return num;
}

uint8 csg_mp_getPort(uint16 mpno)
{
	CSG_METER_T *p;
	
	if(mpno == 0)
		return 0;
	if(mpno != 0xFFFF)
	{
		p = pGetMeter(mpno);
		if(NULL == p)
			return 0;
		if(p->cfg.basic.nvalid == 0)
			return 0;
		return p->cfg.basic.nport;
	}
	return 0xFF;
}

uint32 csg_mp_getPortFlag(uint16 mpno)
{
	CSG_METER_T *p;
	uint32 port = 0;
	uint16 i;

	if(mpno == 0)
		return 0;
	if(mpno != 0xFFFF)
	{
		p = pGetMeter(mpno);
		if(NULL == p)
			return 0;
		if(p->cfg.basic.nvalid == 0)
			return 0;
		Trace("csg_mp_getPortFlag %d",p->cfg.basic.nport);
		if(p->cfg.basic.nport < 32)
			port |= (1<<p->cfg.basic.nport);
	}
	else
	{
		for(i=0; i<CSG_MAX_MP_NUM; i++)
		{
			p = pGetMeter(i);
			if (p)
			{
				if (p->cfg.basic.nvalid == 1)
				{
					if(p->cfg.basic.nport < 32)
						port |= (1<<p->cfg.basic.nport);
				}
			}
		}
	}
	return port;
}

//检查之前与之前的测点是否存在相同的配置
static BOOL _mp_selectSameParam(uint16 endmp)
{
	CSG_METER_T *p,*pNow;
	uint16 i;

	pNow = pGetMeter(endmp);
	for(i=1;i<endmp;i++)
	{
		p = pGetMeter(i);
		if(NULL == p)
			continue;
		if(p->cfg.basic.nvalid != 1)
			continue;
		if((pNow->cfg.basic.protocol == p->cfg.basic.protocol)
			&&(pNow->cfg.basic.nport == p->cfg.basic.nport))
		{
			if((pNow->cfg.basic.nport == 0x20)||(pNow->cfg.basic.nport == 0x1F))
				return TRUE;//载波不判断通讯参数
			else if(memcmp(&pNow->cfg.basic.compara,&p->cfg.basic.compara,sizeof(p->cfg.basic.compara)) == 0)
				return TRUE;//之前测点有相同的配置测量点
		}
	}
	return FALSE;
}

//查找下一个之前没有出现过此类配置的测点
uint16 csg_mp_getDiffmp(uint16 start)
{
	CSG_METER_T *p;
	uint16 i;
	
	if(start == 0)
		start = 1;
	for(i=start;i<CSG_MAX_MP_NUM;i++)
	{
		p = pGetMeter(i);
		if(NULL == p)
			continue;
		if(p->cfg.basic.nvalid != 1)
			continue;
		if(!_mp_selectSameParam(i))
			return i;
	}
	return 0xFFFF;
}

static BOOL _mp_checkPortNcategory(uint16 endmp,uint8 ncategory)
{
	CSG_METER_T *p,*pNow;
	uint16 i;

	pNow = pGetMeter(endmp);
	for(i=1;i<endmp;i++)
	{
		p = pGetMeter(i);
		if(NULL == p)
			continue;
		if(p->cfg.basic.nvalid != 1)
			continue;
		if(p->cfg.basic.ncategory != ncategory)
			continue;
		if((pNow->cfg.basic.protocol == p->cfg.basic.protocol)
			&&(pNow->cfg.basic.nport == p->cfg.basic.nport))
		{
			if((pNow->cfg.basic.nport == 0x20)||(pNow->cfg.basic.nport == 0x1F))
				return TRUE;//载波不判断通讯参数
			else if(memcmp(&pNow->cfg.basic.compara,&p->cfg.basic.compara,sizeof(p->cfg.basic.compara)) == 0)
				return TRUE;//之前测点有相同的配置测量点
		}
	}
	return FALSE;
}

uint16 csg_mp_getDiffNcategory(uint16 start,uint8 ncategory)
{
	CSG_METER_T *p;
	uint16 i;
	
	if(start == 0)
		start = 1;
	for(i=start;i<CSG_MAX_MP_NUM;i++)
	{
		p = pGetMeter(i);
		if(NULL == p)
			continue;
		if(p->cfg.basic.nvalid != 1)
			continue;
		if(p->cfg.basic.ncategory != ncategory)
			continue;
		if(!_mp_checkPortNcategory(i,ncategory))
			return i;
	}
	return 0xFFFF;
}

BOOL csg_mp_Cmp(uint16 mpno,uint8 ncategory,uint8 ntype,uint8 istotal,uint8 flag)
{
	CSG_METER_T *p;
	
	p = pGetMeter(mpno);
	if(NULL == p)
		return FALSE;
	if(p->cfg.basic.nvalid != 1)
		return FALSE;
	if((flag&BIT0)&&(p->cfg.basic.ncategory != ncategory))
		return FALSE;
	if((flag&BIT1)&&(p->cfg.basic.ntype != ntype))
		return FALSE;
	if((flag&BIT2)&&(p->cfg.basic.istotal != istotal))
		return FALSE;
	return TRUE;
}

BOOL csg_mp_isHave(uint8 ncategory,uint8 ntype,uint8 istotal,uint8 flag)
{
	CSG_METER_T *p;
	uint16 i;

	for(i=1;i<CSG_MAX_MP_NUM;i++)
	{
		p = pGetMeter(i);
		if(NULL == p)
			continue;
		if(p->cfg.basic.nvalid != 1)
			continue;
		if((flag&BIT0)&&(p->cfg.basic.ncategory != ncategory))
			continue;
		if((flag&BIT1)&&(p->cfg.basic.ntype != ntype))
			continue;
		if((flag&BIT2)&&(p->cfg.basic.istotal != istotal))
			continue;
		return TRUE;
	}
	return FALSE;
}

BOOL csg_mp_fzAddr(uint16 wmpNo,uint8 *addr)
{
	if(NULL == addr)
		return FALSE;
	if (wmpNo >= 1600 && wmpNo <= 1604)			// 本体分支：1600~1604 -> 地址末尾 0x00~0x04
		*addr = (uint8)(wmpNo - 1600);   		// 0,1,2,3,4
	else if (wmpNo >= 1605 && wmpNo <= 1606)	// 扩展槽位1：1605~1606 -> 地址末尾 0x00~0x01	
		*addr = (uint8)(wmpNo - 1605);   		// 0,1
	else if (wmpNo >= 1607 && wmpNo <= 1611)	// 扩展槽位2：1607~1611 -> 地址末尾 0x00~0x04
		*addr = (uint8)(wmpNo - 1607);   		// 0,1,2,3,4
	else
		return FALSE;
	return TRUE;
}

BOOL csg_mp_CSGGetCtrlPara(uint16 wMPNo,uint32 *pdwCtrlPass,uint32 *pdwOpCode,uint8 *pbyValidMin)
{
	if(wMPNo >= CSG_MAX_MP_NUM)
		return FALSE;
	*pdwCtrlPass	= gMPSData->CtrlPass[wMPNo];
	*pdwOpCode		= gMPSData->OpCode[wMPNo];
	*pbyValidMin	= gMPSData->CsgCtrlMins[wMPNo];
	return TRUE;
}

#if(MUSER == MAR_SHEN_ZHEN)
static void _init_meterParam_shenzhen(void)
{
	TCSG_E080000F tCSG_E080000F;
	uint32 IRate;
	uint16 mpno=110;
	uint16 volt;
	uint8 i,buf[3];

	memset(&tCSG_E080000F,0,sizeof(TCSG_E080000F));
	tCSG_E080000F.ncategory = 1; //485表
	tCSG_E080000F.ntype = 4;	//分支
	tCSG_E080000F.compara.byBuadRate = 32;
	tCSG_E080000F.compara.byPP = 0x01;
	tCSG_E080000F.compara.byDD = 0x08;
	tCSG_E080000F.compara.bySS = 0x00;
	tCSG_E080000F.protocol = 1;
	tCSG_E080000F.istotal = 0x01;
	tCSG_E080000F.rateNum = 0x04;
	
	if(gVars.ACSCfg.wStdVolt == 2200)
		tCSG_E080000F.TV = 0x01;
	else
		tCSG_E080000F.TV = MW(0x01,0x00);
	tCSG_E080000F.TA = 0x01;

	volt = gVars.ACSCfg.wStdVolt;
	volt = WBin2Bcd(volt);

	IRate = gVars.ACSCfg.wRate_I*1000;
	IRate = DWBin2Bcd(IRate);
	buf[0] = HLBYTE(IRate);
	buf[1] = LHBYTE(IRate);
	buf[2] = LLBYTE(IRate);
	for (i=0;i<12;i++)
	{
		mpno = 110+10*i;
		sys_CSGxxParaWrite(mpno,0xE080000F,(uint8 *)&tCSG_E080000F,sizeof(TCSG_E080000F));
		sys_CSGxxParaWrite(mpno,0xE0800011,(uint8 *)&volt,sizeof(TCSG_E0800011));
		sys_CSGxxParaWrite(mpno,0xE0800012,buf,sizeof(TCSG_E0800012));
	}
}
#elif((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
static void _init_meterParam_guangdong(void)
{
	TCSG_E080000F tCSG_E080000F;

	tCSG_E080000F.nvalid = 1;
	tCSG_E080000F.ncategory = 1;
	memset(tCSG_E080000F.addr.szaddr,0,sizeof(tCSG_E080000F.addr.szaddr));
	tCSG_E080000F.protocol = 0x01;
	tCSG_E080000F.ntype = 0x02;
	tCSG_E080000F.istotal = 0x01;
	tCSG_E080000F.usertype = 0x00;
	tCSG_E080000F.fun_lazha = 0x00;
	tCSG_E080000F.rateNum = 0x04;
	memset(tCSG_E080000F.clladdr.szaddr,0,sizeof(tCSG_E080000F.clladdr.szaddr));
	tCSG_E080000F.nport = 0xFF;
	
	tCSG_E080000F.compara.byBuadRate = 0x08;
	tCSG_E080000F.compara.byPP = 0x01;
	tCSG_E080000F.compara.byDD = 0x08;
	tCSG_E080000F.compara.bySS = 0x00;
	
	tCSG_E080000F.TA = 0x01;
	tCSG_E080000F.TV = 0x01;
	
	sys_CSGxxParaWrite(1,0xE080000F,(uint8 *)&tCSG_E080000F,sizeof(TCSG_E080000F));
} 
#endif

#if(APP_SEL == APP_FK)
static void _init_meterParam(void)
{
#if(MUSER == MAR_SHEN_ZHEN)
	_init_meterParam_shenzhen();
#elif((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
	_init_meterParam_guangdong();
#endif
}
#endif

#ifdef FUNC_LVTS
void init_Fz_meterParam(void)
{
	TCSG_E080000F tCSG_E080000F;
	TCSG_E080002F tCSG_E080002F;
	uint32 IRate;
	uint16 mpno=1600;
	uint16 volt;
	uint8 i,byType,buf[3];
	uint8 addr_last;
	
	memset(&tCSG_E080002F,0,sizeof(TCSG_E080002F));
	memset(&tCSG_E080000F,0,sizeof(TCSG_E080000F));
	tCSG_E080000F.nvalid = 0;
	tCSG_E080000F.ncategory = 1; //485表
	tCSG_E080000F.ntype = 0x09;	//分支监测模块
	tCSG_E080000F.compara.byBuadRate = 32;
	tCSG_E080000F.compara.byPP = 0x01;
	tCSG_E080000F.compara.byDD = 0x08;
	tCSG_E080000F.compara.bySS = 0x00;
	tCSG_E080000F.protocol = 1;
	tCSG_E080000F.rateNum = 0x04;
	
	tCSG_E080000F.TV = 0x01;
	tCSG_E080000F.TA = 0x01;
	
	volt = gVars.ACSCfg.wStdVolt;
	volt = WBin2Bcd(volt);
	
	IRate = gVars.ACSCfg.wRate_I*1000;
	IRate = DWBin2Bcd(IRate);
	buf[0] = HLBYTE(IRate);
	buf[1] = LHBYTE(IRate);
	buf[2] = LLBYTE(IRate);
	
    for (i = 0; i < 12; i++) 
	{//分支监测模块档案
		// 将 i 转为 BCD 码（0~9不变，10->0x10, 11->0x11）
		addr_last = ((i / 10) << 4) | (i % 10);
		// 设置设备地址
		tCSG_E080000F.addr.szaddr[0] = addr_last;
		tCSG_E080000F.addr.szaddr[1] = 0xFE;
		tCSG_E080000F.addr.szaddr[2] = 0xFE;
		tCSG_E080000F.addr.szaddr[3] = 0xFE;
		tCSG_E080000F.addr.szaddr[4] = 0xFE;
		tCSG_E080000F.addr.szaddr[5] = 0xFE;
		
		// ---------- 根据 i 设置 nport ----------
		if (i <= 4) 
		{
			tCSG_E080000F.nport = 0x34;//本体分支
		} 
		else if (i <= 6) 
		{
			tCSG_E080000F.nport = 0x36;//扩展坞分支1
		} 
		else 
		{
			tCSG_E080000F.nport = 0x37;//扩展坞分支2
		}
		mpno = 1600 + i;
		// 写入主参数（含 nvalid）
		sys_CSGxxParaWrite(mpno, 0xE080000F, (uint8 *)&tCSG_E080000F, sizeof(TCSG_E080000F));
		// 写入电压和电流
		byType = 0x04;
		sys_CSGxxParaWrite(mpno, 0xE0800010,(uint8 *)&byType,sizeof(TCSG_E0800010));
		sys_CSGxxParaWrite(mpno, 0xE0800011, (uint8 *)&volt, sizeof(TCSG_E0800011));
        sys_CSGxxParaWrite(mpno, 0xE0800012, buf, sizeof(TCSG_E0800012));
		sys_CSGxxParaWrite(mpno, 0xE080002F, (uint8 *)&tCSG_E080002F, sizeof(TCSG_E080002F));
   }

   memset(&tCSG_E080000F.addr.szaddr,0,sizeof(TCSG_E0800002));
   tCSG_E080000F.nport = 0;
   tCSG_E080000F.ntype = Bin2Bcd(0x13);	//分支电压感应模块
   for (i = 0; i < 12; i++) 
   {//分支电压感应模块测量点		
		mpno = 1640 + i;
		// 写入主参数（含 nvalid）
		sys_CSGxxParaWrite(mpno, 0xE080000F, (uint8 *)&tCSG_E080000F, sizeof(TCSG_E080000F));
		// 写入电压和电流
		byType = 0x04;
		sys_CSGxxParaWrite(mpno, 0xE0800010,(uint8 *)&byType,sizeof(TCSG_E0800010));
		sys_CSGxxParaWrite(mpno, 0xE0800011, (uint8 *)&volt, sizeof(TCSG_E0800011));
        sys_CSGxxParaWrite(mpno, 0xE0800012, buf, sizeof(TCSG_E0800012));
		sys_CSGxxParaWrite(mpno, 0xE080002F, (uint8 *)&tCSG_E080002F, sizeof(TCSG_E080002F));
   }
}
//分支测量点状态变化
void change_Fz_meterParam(void)
{
	TCSG_E080000F tCSG_E080000F;
	TCSG_E080002F tCSG_E080002F;
	uint32 IRate;
	uint16 mpno=1600;
	uint16 volt;
	uint8 i,byType,buf[3];
	uint8 addr_last;

	static uint16 last_valid_mask = 0;      // 初始值设为0
    uint16 cur_mask = FzStatus.Fzmp_valid & 0x0FFF; // 只取低12位
    uint16 changed_mask = cur_mask ^ last_valid_mask; //取插入的分支测量点

	// 如果没有变化，直接返回，不进行任何写入
    if (changed_mask == 0) 
	{
        return;
    }

	memset(&tCSG_E080002F,0,sizeof(TCSG_E080002F));
	memset(&tCSG_E080000F,0,sizeof(TCSG_E080000F));
	tCSG_E080000F.ncategory = 1; //485表
	tCSG_E080000F.ntype = 0x09;	//分支监测模块
	tCSG_E080000F.compara.byBuadRate = 32;
	tCSG_E080000F.compara.byPP = 0x01;
	tCSG_E080000F.compara.byDD = 0x08;
	tCSG_E080000F.compara.bySS = 0x00;
	tCSG_E080000F.protocol = 1;
	tCSG_E080000F.rateNum = 0x04;
	
	tCSG_E080000F.TV = 0x01;
	tCSG_E080000F.TA = 0x01;
	
	volt = gVars.ACSCfg.wStdVolt;
	volt = WBin2Bcd(volt);
	
	IRate = gVars.ACSCfg.wRate_I*1000;
	IRate = DWBin2Bcd(IRate);
	buf[0] = HLBYTE(IRate);
	buf[1] = LHBYTE(IRate);
	buf[2] = LLBYTE(IRate);

	// ---------- 只遍历发生变化的位 ----------
    for (i = 0; i < 12; i++) 
	{
        if (changed_mask & (1 << i)) 
		{
			// 将 i 转为 BCD 码（0~9不变，10->0x10, 11->0x11）
			addr_last = ((i / 10) << 4) | (i % 10);
            // 设置设备地址
            tCSG_E080000F.addr.szaddr[0] = addr_last;
            tCSG_E080000F.addr.szaddr[1] = 0xFE;
            tCSG_E080000F.addr.szaddr[2] = 0xFE;
            tCSG_E080000F.addr.szaddr[3] = 0xFE;
            tCSG_E080000F.addr.szaddr[4] = 0xFE;
            tCSG_E080000F.addr.szaddr[5] = 0xFE;
			
			// ---------- 根据 i 设置 nport ----------
			if (i <= 4) 
			{
				tCSG_E080000F.nport = 0x34;//本体分支
			} 
			else if (i <= 6) 
			{
				tCSG_E080000F.nport = 0x36;//扩展坞分支1
			} 
			else 
			{
				tCSG_E080000F.nport = 0x37;//扩展坞分支2
			}
            // 根据当前掩码决定该点是否有效
            tCSG_E080000F.nvalid = (cur_mask & (1 << i)) ? 1 : 0;
            mpno = 1600 + i;
            // 写入主参数（含 nvalid）
            sys_CSGxxParaWrite(mpno, 0xE080000F, (uint8 *)&tCSG_E080000F, sizeof(TCSG_E080000F));
			// 写入电压和电流
			byType = 0x04;
			sys_CSGxxParaWrite(mpno, 0xE0800010,(uint8 *)&byType,sizeof(TCSG_E0800010));
			sys_CSGxxParaWrite(mpno, 0xE0800011, (uint8 *)&volt, sizeof(TCSG_E0800011));
			sys_CSGxxParaWrite(mpno, 0xE0800012, buf, sizeof(TCSG_E0800012));
			sys_CSGxxParaWrite(mpno, 0xE080002F, (uint8 *)&tCSG_E080002F, sizeof(TCSG_E080002F));
        }
    }
    // 更新上次写入的掩码
    last_valid_mask = cur_mask;
}

#endif
///////////////////////////////////////////////////////////////
//	函 数 名 : InitMPParas
//	函数功能 : 初始化测量点参数
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月30日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void InitMPParas(void)
{
	uint8 byType;
	uint8 nI[3];
	uint16 wNo;
	uint16 nVol;
	TCSG_E080000F tCSG_E080000F;
#if ((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
	uint32 dwCity;
	uint32 dwAddr;
#else
	TOTPCfg *pCfg = pGetOTPCfg();
#endif
	uint32 dwTmp;
	BOOL bRc;	
	
	wNo = 0;
	tCSG_E080000F.nvalid = 1;
	tCSG_E080000F.ncategory = 5;
	
#if ((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
	dwCity = 0;
	dwAddr = 0;
	sys_TerminalAddrRead(&dwCity,&dwAddr);
	
	tCSG_E080000F.addr.szaddr[3] = LLBYTE(dwCity);
	tCSG_E080000F.addr.szaddr[4] = LHBYTE(dwCity);
	tCSG_E080000F.addr.szaddr[5] = HLBYTE(dwCity);
	
	tCSG_E080000F.addr.szaddr[0] = LLBYTE(dwAddr);
	tCSG_E080000F.addr.szaddr[1] = LHBYTE(dwAddr);
	tCSG_E080000F.addr.szaddr[2] = HLBYTE(dwAddr);
#else
	memset(tCSG_E080000F.addr.szaddr,0,6);
	Str2Oct((char*)&pCfg->sys_assetnumer[12],tCSG_E080000F.addr.szaddr,6);
	InvertBuf(6,tCSG_E080000F.addr.szaddr);
#endif
	
	tCSG_E080000F.protocol = 0x01;
	tCSG_E080000F.ntype = 0x02;
	tCSG_E080000F.istotal = 0x01;
	tCSG_E080000F.usertype = 0x00;
	tCSG_E080000F.fun_lazha = 0x00;
	tCSG_E080000F.rateNum = 0x04;
	memset(tCSG_E080000F.clladdr.szaddr,0,sizeof(tCSG_E080000F.clladdr.szaddr));
	tCSG_E080000F.nport = 0xFF;
	
	tCSG_E080000F.compara.byBuadRate = 0x08;
	tCSG_E080000F.compara.byPP = 0x01;
	tCSG_E080000F.compara.byDD = 0x08;
	tCSG_E080000F.compara.bySS = 0x00;
	
#if(MUSER == MAR_SHEN_ZHEN)
	if(gVars.ACSCfg.wStdVolt == 2200)
		tCSG_E080000F.TV = 0x01;
	else
		tCSG_E080000F.TV = MW(0x01,0x00);
#else
	tCSG_E080000F.TV = 0x01;
#endif
	tCSG_E080000F.TA = 0x01;
	if (EDC_OK == sys_CSGxxParaWrite(wNo,0xE080000F,(uint8 *)&tCSG_E080000F,sizeof(TCSG_E080000F)))
		bRc = FALSE;
	else
		bRc = TRUE;
	if (bRc)
		Trace("交采测量点基础参数添加 失败");

	if(gVars.ACSCfg.wStdVolt == 1000)
		byType = 0x03;
	else
		byType = 0x04;
	if (EDC_OK == sys_CSGxxParaWrite(wNo,0xE0800010,(uint8 *)&byType,sizeof(TCSG_E0800010)))
		bRc = FALSE;
	else
		bRc = TRUE;
	
	if (bRc)
		Trace("交采测量点接线方式添加 失败");
	
	nVol = gVars.ACSCfg.wStdVolt;
	nVol = WBin2Bcd(nVol);
	if (EDC_OK == sys_CSGxxParaWrite(wNo,0xE0800011,(uint8 *)&nVol,sizeof(TCSG_E0800011)))
		bRc = FALSE;
	else
		bRc = TRUE;
	
	if (bRc)
		Trace("交采测量点额定电压添加 失败");

	dwTmp = gVars.ACSCfg.wRate_I*1000;
	dwTmp = DWBin2Bcd(dwTmp);
	nI[0] = LLBYTE(dwTmp);
	nI[1] = LHBYTE(dwTmp);
	nI[2] = HLBYTE(dwTmp);
	if (EDC_OK == sys_CSGxxParaWrite(wNo,0xE0800012,(uint8 *)nI,sizeof(TCSG_E0800012)))
		bRc = FALSE;
	else
		bRc = TRUE;
	
	if (bRc)
		Trace("交采测量点额定流添加 失败");
#if(APP_SEL == APP_FK)
	_init_meterParam();
#endif
#ifdef FUNC_LVTS
	init_Fz_meterParam();
#endif
}
