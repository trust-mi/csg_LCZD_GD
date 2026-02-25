///////////////////////////////////////////////////////////////
//	文 件 名 :GDW698.c
//	文件功能 :698.45主规约
//	作    者 : wbw，蒋剑跃
//	创建时间 : 2016年3月19日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "SGDW698.h"
#include "userdb.h"
#define	EV_TIMER_S698	100
#define ADDR_BITS		0x0F	//地址掩码
#define MAX_RXDELAY		20000
static void gdw698_LinkBreakHook(void)
{//连接中断
TSGDW698 *pGy=(TSGDW698 *)GethGy();
TProtocol *pPro=(TProtocol*)GethProtocol();
TSlavePara *pCfg=(TSlavePara *)pPro->hPara;

	pGy->byTxCount		= 0;
	pGy->byLinkStatus	= 0;
	if(pCfg->fFreshStatus)
		pCfg->fFreshStatus(pPro->dwPortID,0);
}

#if(VER_2022)
static void gdw698_UpdateNetHook(uint32 dwPara)
{//跟新连接主站
TProtocol *pPro=(TProtocol*)GethProtocol();
TSlavePara *pCfg=(TSlavePara *)pPro->hPara;
OOP_APNGROUP_T cfg;
uint8 byIdx = 0,i;
TEthernetCfg tEthCfg;

	if(DB_Read_Normal(0,0x45000e00,&cfg,sizeof(OOP_APNGROUP_T)))
	{
		for (byIdx=0;byIdx<cfg.nNum;byIdx++)
		{
			if(byIdx+1==HHBYTE(dwPara))
			{
				pCfg->byMasterNum	= cfg.net[byIdx].master.nNum;
				for(i=0;i<min(pCfg->byMasterNum,MAX_MASTER_NUM);i++)
				{
					pCfg->MainIPList[i]	= MDW((uint8)(cfg.net[byIdx].master.master[i].ip[0]),
						(uint8)(cfg.net[byIdx].master.master[i].ip[1]),(uint8)(cfg.net[byIdx].master.master[i].ip[2]),(uint8)(cfg.net[byIdx].master.master[i].ip[3]));
					pCfg->MainPortList[i]	= cfg.net[byIdx].master.master[i].port;
				}
				tEthCfg.dwSideIP = pCfg->MainIPList[0];
				tEthCfg.dwSidePort = pCfg->MainPortList[0];
				CtrlComm(pPro->dwPortID,MCC_ChangeAddr,(size_t)&tEthCfg);
				AfxCloseLink(MDW2(pPro->wPortType,pPro->wPortNo));
				break;
			}
		}
	}
}
#endif

static BOOL gdw698_Init(HPARA hArg)
{//初始化
TSGDW698 *pApp=(TSGDW698 *)GethGy();
TProtocol *pProtocol=(TProtocol *)GethProtocol();
TUsrCfg_6203 cfg={0};

	memset(pApp,0,sizeof(TSGDW698));
	pApp->EventUserNo	= acquire_Event_user((uint32)pProtocol->dwPortID);
	pApp->TaskUserNo	= acquire_UpTask_user((uint32)pProtocol->dwPortID);
	pApp->wAckWaitTime	= 3000;
	if(!DB_Read_Normal(0,0xDFDF6203,&cfg,sizeof(cfg)))
		cfg.byUsrType	= MAR_STANDARD;
	if(cfg.byUsrType == 0)
		cfg.byUsrType	= MAR_STANDARD;
	pApp->byUsrType	= cfg.byUsrType; 
	AddLinkBreakHook(gdw698_LinkBreakHook);
#if(VER_2022)
	AddUpdateNetHook(gdw698_UpdateNetHook);
#endif
	return TRUE;
}

static BOOL gdw698_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 500;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= MAX_RXDELAY;	//最长等待时间
	pCfg->dwAPPSize		= sizeof(TSGDW698);
	return TRUE;
}

#if(VER_2022)
static BOOL _SwitchTo698CAddr(TSA *ssa,uint8 *pOutAddrType)
{
TSUp698Para *pSys=pGetSUp698Para();
TSysPara* pSysPara=pGetSysCfgPara();
uint8 i,j,mask,byAddrType=(uint8)((ssa->af&0xC0)>>6);
BOOL bRc=FALSE;

	switch(byAddrType)
	{
	case AF_Broadcast	: //广播地址
		for(i=0;i<(uint8)((ssa->af&ADDR_BITS)+1);i++)
		{
			if(ssa->addr[i] != 0xAA)
				break;
		}
		if(i >= (uint8)((ssa->af&ADDR_BITS)+1))
			bRc	= TRUE;
		break;
	case AF_Group		: //组地址
		{
			for(j=0;(j<pSys->grpAddr.nNum)&&(j<OOP_MAX_GROUPADD);j++)
			{
				if(pSys->grpAddr.sa[j].len != ((ssa->af&ADDR_BITS)+1))
					continue;
				for(i=0;i<(uint8)((ssa->af&ADDR_BITS)+1);i++)
				{
					if(pSys->grpAddr.sa[j].add[i] != ssa->addr[i])
					{
						if((i == (uint8)(ssa->af&ADDR_BITS))
							&&((ssa->addr[i] & 0x0F) == 0x0F)
							&&((ssa->addr[i] & 0xF0) == pSys->grpAddr.sa[j].add[i]))
						{
							continue;
						}
						break;
					}
				}
				if(i >= (uint8)((ssa->af&ADDR_BITS)+1))
				{
					bRc	= TRUE;
					break;
				}
			}
			break;
		}
	case AF_Adapter		: //通配地址
		{
			for(i=0;i<(uint8)((ssa->af&ADDR_BITS)+1);i++)
			{
				if(ssa->addr[i] != 0xAA)
					break;
			}
			if(i < (uint8)((ssa->af&ADDR_BITS)+1))
			{
				if((pSysPara->sysAddr.af&ADDR_BITS) == (ssa->af&ADDR_BITS))
				{
					for(i=0;(i<(uint8)((ssa->af&ADDR_BITS)+1));i++)
					{
						mask	= 0;
						if((ssa->addr[i] & 0x0F) != 0x0A)
							mask	|= 0x0F;
						if((ssa->addr[i] & 0xF0) != 0xA0)
							mask	|= 0xF0;
						if((pSysPara->sysAddr.addr[i]&mask) != (ssa->addr[i]&mask))
						{
							if((i == (uint8)(ssa->af&ADDR_BITS))
								&&((ssa->addr[i] & 0x0F) == 0x0F)
								&&((ssa->addr[i] & 0xF0) == pSysPara->sysAddr.addr[i]))
							{
								continue;
							}
							break;
						}
					}
					if(i >= (uint8)((ssa->af&ADDR_BITS)+1))
						bRc	= TRUE;
				}
			}
			else
				bRc	= TRUE;
			break;
		}
	default				: //单地址
		{
			if( ((ssa->af&BIT5) != BIT5 )
				&& ((pSysPara->sysAddr.af&0x0F) == (ssa->af&0x0F)) )
			{//判断逻辑地址
				for(i=0;i<(uint8)((ssa->af&ADDR_BITS)+1);i++)
				{
					if(pSysPara->sysAddr.addr[i] != ssa->addr[i])
					{
						if((i == (uint8)(ssa->af&ADDR_BITS))
							&&((ssa->addr[i] & 0x0F) == 0x0F)
							&&((ssa->addr[i] & 0xF0) == pSysPara->sysAddr.addr[i]))
						{
							continue;
						}
						break;
					}
				}
				if(i >= (uint8)((ssa->af&ADDR_BITS)+1))
					bRc	= TRUE;
			}
			else if(ssa->af&BIT5)
			{
				for(i=0;i<(uint8)((ssa->af&ADDR_BITS)-1);i++)
				{
// 					if( pSysPara->sysAddr.len != ssa->len )
// 						break;
// 					if( pSysPara->sysAddr.flag != ssa->flag )
// 						break;
// 					if( pSysPara->sysAddr.vxd != ssa->vxd )
// 						break;
					if( pSysPara->sysAddr.addr[i] != ssa->addr[i] )
					{
// 						if((i == (uint8)(ssa->af&ADDR_BITS))
// 							&&((ssa->addr[i] & 0x0F) == 0x0F)
// 							&&((ssa->addr[i] & 0xF0) == pSysPara->sysAddr.addr[i]))
// 						{
// 							continue;
// 						}
						break;
					}
				}
				if(i >= (uint8)((ssa->af&ADDR_BITS)-1))
					bRc	= TRUE;
			}
			break;
		}
	}
	if(bRc)
		*pOutAddrType	= byAddrType;
	return bRc;
}
#else
static BOOL _SwitchTo698CAddr(TSA *ssa,uint8 *pOutAddrType)
{
TSUp698Para *pSys=pGetSUp698Para();
TSysPara* pSysPara=pGetSysCfgPara();
uint8 i,j,mask,byAddrType=(uint8)((ssa->AF&0xC0)>>6);
BOOL bRc=FALSE;

	switch(byAddrType)
	{
	case AF_Broadcast	: //广播地址
		for(i=0;i<(uint8)((ssa->AF&ADDR_BITS)+1);i++)
		{
			if(ssa->addr[i] != 0xAA)
				break;
		}
		if(i >= (uint8)((ssa->AF&ADDR_BITS)+1))
			bRc	= TRUE;
		break;
	case AF_Group		: //组地址
		{
			for(j=0;(j<pSys->grpAddr.nNum)&&(j<OOP_MAX_GROUPADD);j++)
			{
				if(pSys->grpAddr.sa[j].len != ((ssa->AF&ADDR_BITS)+1))
					continue;
				for(i=0;i<(uint8)((ssa->AF&ADDR_BITS)+1);i++)
				{
					if(pSys->grpAddr.sa[j].add[i] != ssa->addr[i])
					{
						if((i == (uint8)(ssa->AF&ADDR_BITS))
							&&((ssa->addr[i] & 0x0F) == 0x0F)
							&&((ssa->addr[i] & 0xF0) == pSys->grpAddr.sa[j].add[i]))
						{
							continue;
						}
						break;
					}
				}
				if(i >= (uint8)((ssa->AF&ADDR_BITS)+1))
				{
					bRc	= TRUE;
					break;
				}
			}
			break;
		}
	case AF_Adapter		: //通配地址
		{
			for(i=0;i<(uint8)((ssa->AF&ADDR_BITS)+1);i++)
			{
				if(ssa->addr[i] != 0xAA)
					break;
			}
			if(i < (uint8)((ssa->AF&ADDR_BITS)+1))
			{
				if((pSysPara->sysAddr.AF&ADDR_BITS) == (ssa->AF&ADDR_BITS))
				{
					for(i=0;(i<(uint8)((ssa->AF&ADDR_BITS)+1));i++)
					{
						mask	= 0;
						if((ssa->addr[i] & 0x0F) != 0x0A)
							mask	|= 0x0F;
						if((ssa->addr[i] & 0xF0) != 0xA0)
							mask	|= 0xF0;
						if((pSysPara->sysAddr.addr[i]&mask) != (ssa->addr[i]&mask))
						{
							if((i == (uint8)(ssa->AF&ADDR_BITS))
								&&((ssa->addr[i] & 0x0F) == 0x0F)
								&&((ssa->addr[i] & 0xF0) == pSysPara->sysAddr.addr[i]))
							{
								continue;
							}
							break;
						}
					}
					if(i >= (uint8)((ssa->AF&ADDR_BITS)+1))
						bRc	= TRUE;
				}
			}
			else
				bRc	= TRUE;
			break;
		}
	default				: //单地址
		{
			if( ((ssa->AF&BIT5) != BIT5 )
				&& ((pSysPara->sysAddr.AF&0x0F) == (ssa->AF&0x0F)) )
			{//判断逻辑地址
				for(i=0;i<(uint8)((ssa->AF&ADDR_BITS)+1);i++)
				{
					if(pSysPara->sysAddr.addr[i] != ssa->addr[i])
					{
						if((i == (uint8)(ssa->AF&ADDR_BITS))
							&&((ssa->addr[i] & 0x0F) == 0x0F)
							&&((ssa->addr[i] & 0xF0) == pSysPara->sysAddr.addr[i]))
						{
							continue;
						}
						break;
					}
				}
				if(i >= (uint8)((ssa->AF&ADDR_BITS)+1))
					bRc	= TRUE;
			}
			else if(ssa->AF&BIT5)
			{
				for(i=0;i<(uint8)((ssa->AF&ADDR_BITS));i++)
				{
					if( pSysPara->sysAddr.len!=ssa->len-1 )
						break;
					if( pSysPara->sysAddr.addr[i] != ssa->addr[i+1] )
					{
						if((i == (uint8)(ssa->AF&ADDR_BITS))
							&&((ssa->addr[i] & 0x0F) == 0x0F)
							&&((ssa->addr[i] & 0xF0) == pSysPara->sysAddr.addr[i]))
						{
							continue;
						}
						break;
					}
				}
				if(i >= (uint8)((ssa->AF&ADDR_BITS)))
					bRc	= TRUE;
			}
			break;
		}
	}
	if(bRc)
		*pOutAddrType	= byAddrType;
	return bRc;
}
#endif

static uint32 gdw698S_SearchOneFrame(HPARA hBuf,uint32 dwLen,BOOL bForce)
{//搜索有效帧
TSGDW698 *p=(TSGDW698*)GethGy();
TProtocol *pProtocol=(TProtocol *)GethProtocol();
TSysPara *pSyspara=pGetSysCfgPara();
TFrame698_FULL_BASE afnBase;
uint32 dwRc;
TSA sa;
uint32 dwOffset;
uint8 *pBuf = NULL;
	dwRc	=  gdw698_SearchOneFrame(CTRL_DIR,bForce,hBuf,dwLen,&dwOffset);
	if((dwRc&FM_SHIELD) == FM_OK)
	{
		if(dwOffset)
			return FM_ERR | dwOffset;
		objSmockRead( &afnBase, (uint8*)hBuf );
		pBuf=(uint8*)&afnBase.pFrame->byAddrF;
		if( (pBuf[0]&0x30) == 0x30 )
		{//BIT5有逻辑地址 BIT4备用 特殊处理
			TSysPara* pSysPara = pGetSysCfgPara();
			uint8 i=0;
			if( pBuf[1]<2 ) //扩展逻辑地址取值范围2…255
				return (FM_ERR | (dwRc&(~FM_SHIELD)));
			if( (pBuf[0]&0x0F) != pSysPara->sysAddr.len+1 )
				return (FM_ERR | (dwRc&(~FM_SHIELD)));	
			for( i=0;i<pSysPara->sysAddr.len+1;i++)
			{
				if( pBuf[2+i] != pSysPara->sysAddr.addr[pSysPara->sysAddr.len-i] )
					return (FM_ERR | (dwRc&(~FM_SHIELD)));
			}
		}
		memset(&sa,0,sizeof(TSA));
		gdw698bufLink_TSA(&afnBase.pFrame->byAddrF,&sa,0,TD12);

	//	if((pProtocol->wPortType==PORT_SERIAL) && (pProtocol->wPortNo==pSyspara->wPort_WEIHU))
		{//浙江通过485检测时采用的是4个字节需要通过高位补0才能适应,对已经是6字节地址(和pSyspara->sysAddr.len+1长度一致)的,函数saSwitch没有影响
			saSwitch(&sa,&pSyspara->sysAddr,TRUE);
		}

		if(!_SwitchTo698CAddr(&sa,&p->byRxAddrType))
		{
			if((pProtocol->wPortType != PORT_SERIAL)||(pProtocol->wPortNo != pSyspara->wPort_WEIHU))
				return (FM_ERR | (dwRc&(~FM_SHIELD)));
			if(comp_TSA_addr(&sa,&pSyspara->MeterAddr))
				return (FM_ERR | (dwRc&(~FM_SHIELD)));
		}		
		{
			uint32 dwI,dwAPDUSize=objGetAPDUSize(&afnBase);
			uint8 *pDataAPDU=afnBase.pDataAPDU;
			if(afnBase.pFrame->byCtrl & CTRL_SC)
			{//扰码格式
				for(dwI=0;dwI<dwAPDUSize;dwI++)
					pDataAPDU[dwI]	= (uint8)(pDataAPDU[dwI]-0x33);
			}
			{
				pBuf=(uint8*)&afnBase.pFrame->byAddrF;
				if( (pBuf[0]&0x30)==0x20 )
					p->byRxLogicAddr = pBuf[1];
				else if((pBuf[0]&0x10)==0x10)
					p->byRxLogicAddr = 1;
				else
					p->byRxLogicAddr = 0;
			#if(VER_2022)
				pBuf	+= (sa.af&0x0f)+1+1;	
			#else	
				pBuf	+= (sa.AF&0x0f)+1+1;
			#endif
				p->CAddr	= pBuf[0];
			}
			if((pProtocol->wPortType==PORT_SERIAL) && (pProtocol->wPortNo==pSyspara->wPort_WEIHU))
			{
				if((sa.vxd==0)&& Addr_IsAll_XX(&sa,6,0x11))
					p->bSameAddr_WeiHu = TRUE;
				else
					p->bSameAddr_WeiHu = FALSE;
			}
			if(afnBase.pFrame->byCtrl & PRM)
			{//方向位控制
				if((afnBase.pFrame->byCtrl&0x07) == 1)
				{
					if((pDataAPDU[0] != 1)&&(pDataAPDU[0] != 129))
						return (FM_ERR | (dwRc&(~FM_SHIELD)));
				}
				else if((afnBase.pFrame->byCtrl&0x07) != 3)
					return (FM_ERR | (dwRc&(~FM_SHIELD)));
				else if((pDataAPDU[0] == 1)&&(pDataAPDU[0] == 129))
					return (FM_ERR | (dwRc&(~FM_SHIELD)));
			}
		}
	}
	return dwRc;
}

uint8 get_client_addr(void)
{
TSGDW698 *p=(TSGDW698*)GethGy();

	if(NULL != p)
		return p->CAddr;
	return 0;
}

uint8 get_logic_addr(void)
{
TSGDW698 *p=(TSGDW698*)GethGy();

	if(NULL != p)
		return p->byRxLogicAddr;
	return 0;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Is_Weihu485_logic
//	函数功能 : 逻辑地址0且地址为6字节0x11,应用逻辑地址1读计量参数
//	处理过程 :
//	备    注 : 电科院送检要求
//	作    者 : myk
//	时    间 : 2022年11月9日
//	返 回 值 : BOOL
//	参数说明 : 
///////////////////////////////////////////////////////////////
BOOL Is_Weihu485_logic(void)
{
TSGDW698 *p=(TSGDW698*)GethGy();

	if(p!=NULL)
	{
		return p->bSameAddr_WeiHu;
	}
	return FALSE;
}

uint8 get_addr_type(void)
{
TSGDW698 *p=(TSGDW698*)GethGy();

	if(NULL != p)
		return p->byRxAddrType;
	return 0;
}

BOOL moveRxAPDUCtrl(TSGDW698 *p)
{
uint16 byIndx = 0;
uint8 byRxAPDUNum=(uint8)(p->byNowPrt-p->RxAPDUCtl.byRPtr);
TRxAPDU *pRxAPDU;

	//释放当前apdu
	pRxAPDU=&p->RxAPDUCtl.APDUs[p->byNowPrt%MAX_RX_APDU_NUM];
	gdw698_free(pRxAPDU->hMem);
	pRxAPDU->hMem	= NULL;
	memset(pRxAPDU,0,sizeof(TRxAPDU));
	for(byIndx=0;byIndx<byRxAPDUNum;byIndx++)
	{
		memcpy(&p->RxAPDUCtl.APDUs[((uint8)(p->byNowPrt-byIndx))%MAX_RX_APDU_NUM],
			&p->RxAPDUCtl.APDUs[((uint8)((p->byNowPrt-byIndx-1)))%MAX_RX_APDU_NUM],sizeof(TRxAPDU));
	}
	//释放最前APDU
	pRxAPDU=&p->RxAPDUCtl.APDUs[p->RxAPDUCtl.byRPtr%MAX_RX_APDU_NUM];
	pRxAPDU->hMem = NULL;
	memset(pRxAPDU,0,sizeof(TRxAPDU));

	p->RxAPDUCtl.byRPtr++;
	return TRUE;
}

BOOL _ExistOldAPDU(TSGDW698 *p,uint8 *pbyRxApduNum)
{//是否有APDU未处理完
BOOL bRc=FALSE;
uint8 byRxAPDUNum=(uint8)(p->RxAPDUCtl.byWPtr-p->RxAPDUCtl.byRPtr);
uint8 byRPtr=p->RxAPDUCtl.byRPtr;
uint16 byIndx = 0;
uint8 *pBuf;

	if(byRxAPDUNum)
	{
		TRxAPDU *pRxAPDU;
		for(byIndx=0;byIndx<byRxAPDUNum;byIndx++)
		{
			pRxAPDU=&p->RxAPDUCtl.APDUs[(byIndx+byRPtr)%MAX_RX_APDU_NUM];
			if((pRxAPDU->byCtrl & BIT2) == 0)
			{
				bRc	= FALSE;
				//对分帧传输的判断是否已超时没有收到下一帧，没有则丢弃
				if((uint32)(GetMSecs()-pRxAPDU->dwRxTime) >= 50000)//..50000
				{
					gdw698_free(pRxAPDU->hMem);
					pRxAPDU->hMem	= NULL;
					memset(pRxAPDU,0,sizeof(TRxAPDU));
					//.p->RxAPDUCtl.byRPtr++;
					p->byNowPrt = (uint8)(byIndx+byRPtr);
					moveRxAPDUCtrl(p);
				}
				break;
			}
			else if( (pRxAPDU->byCtrl & BIT3) )
			{
				/*if((p->bySPEPPID == pRxAPDU->byPIID) || byRxAPDUNum==1)
				{//甘肃PIDD 连续多帧发  其他省份有且只有1帧时
					bRc	= TRUE;
					break;
				}*/
				if((uint32)(GetMSecs()-pRxAPDU->dwRxTime) >= 120000)
				{
					p->byNowPrt = (uint8)(byIndx+byRPtr);
					moveRxAPDUCtrl(p);
				}
				else if((p->bySPEPPID!=0xFF) &&(byRxAPDUNum==1)&&(p->bySPEPPID != pRxAPDU->byPIID))
				{
					pBuf	= (uint8*)pRxAPDU->hMem;
					pBuf[2]	= p->bySPEPPID;
					bRc = TRUE;
					break;
				}
			}
			else if(NULL != pRxAPDU->hMem)
			{
				bRc	= TRUE;
				break;
			}
			else
			{
				p->byNowPrt = (uint8)(byIndx+byRPtr);
				moveRxAPDUCtrl(p);
				//.p->RxAPDUCtl.byRPtr++;
			}
		}
	}
	if(bRc)
		p->byNowPrt = (uint8)(byIndx+byRPtr);
	*pbyRxApduNum	= (uint8)(p->RxAPDUCtl.byWPtr-p->RxAPDUCtl.byRPtr);
	return bRc;
}

TRxAPDU  *pGetRxAPDU(TSGDW698 *pApp)
{
	return &pApp->RxAPDUCtl.APDUs[pApp->byNowPrt%MAX_RX_APDU_NUM];
}

BOOL TpIsOk(TimeTag *pTimeTag)
{//时间标签是否有效
long nTimeDiff = 0;
uint32 dwIntelTime=0,dwTime,dwTime2;
TTime tTime,Time;

	DTBinToShortTime(&pTimeTag->tmSend,&tTime,TD12);
	if(TimeIsValid(&tTime))
	{
		GetTime(&Time);
		dwTime	= Time2Sec(&Time);
		dwTime2	= Time2Sec(&tTime);
		if(dwTime >= dwTime2)
			nTimeDiff = (long)(dwTime-dwTime2);
		else
			nTimeDiff = (long)(dwTime2-dwTime);
		switch(pTimeTag->tmDelay.unit)
		{
		case 0: dwIntelTime = pTimeTag->tmDelay.value;			break;	//秒
		case 1: dwIntelTime = pTimeTag->tmDelay.value*60;		break;	//分
		case 2: dwIntelTime = pTimeTag->tmDelay.value*60*60;	break; //时
		case 3: dwIntelTime = pTimeTag->tmDelay.value*1440*60;	break;	//日
		case 4: dwIntelTime	= pTimeTag->tmDelay.value*1440*30*60;break;
		case 5: dwIntelTime	= pTimeTag->tmDelay.value*365*1440*60;break;
		}
		if( ((uint32)nTimeDiff <= dwIntelTime)
			||(dwIntelTime == 0))
			return TRUE;
	}
	return FALSE;
}

uint32 GetClientAPDUDatalen(uint8 *pDataAPDU,uint32 wAPDUSize)
{//获得客户应用协议单元数据长度
	uint32 dwRc=0;
	uint8 choice;

	choice	= pDataAPDU[dwRc++];
	switch(choice)
	{
	case CONNECT_Request: dwRc	+= get_Apdu_CONNECT_request_len(&pDataAPDU[dwRc]);break;	//建立应用连接请求
	case RELEASE_Request: dwRc	+= get_Apdu_RELEASE_request_len(&pDataAPDU[dwRc]);break;  //断开应用连接请求
	case GET_Request	: dwRc	+= get_Apdu_GET_request_len(&pDataAPDU[dwRc]);	break;  //读取请求
	case SET_Request	: dwRc	+= get_Apdu_Set_request_len(&pDataAPDU[dwRc]);	break;  //设置请求
	case ACTION_Request	: dwRc	+= get_Apdu_ACTION_request_len(&pDataAPDU[dwRc]);	break;  //操作请求
	case REPORT_Response: dwRc	+= get_Apdu_REPORT_response_len(&pDataAPDU[dwRc]);	break;  //上报应答
	case PROXY_Request	: dwRc	+= get_Apdu_PROXY_request_len(&pDataAPDU[dwRc]);	break;  //代理请求
	}
	return dwRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _RxAPDUDeal
//	函数功能 : 将接收的数据放入待处理的数据包中(应答确认包直接处理)
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月13日
//	返 回 值 : void
//	参数说明 : TSGDW698 *pApp,
//				HPARA hBuf,
//				uint32 dwAPDUSize
//				uint8 byCtrl BIT1 分帧
///////////////////////////////////////////////////////////////
BOOL _RxAPDUDeal(TSGDW698 *pApp,HPARA hBuf,uint32 dwAPDUSize,uint8 byCtrl,uint8 byRxCtrl)
{
HPARA hMem;
uint8 *pBuf2,*pBuf=(uint8*)hBuf;
TRxAPDU *pRxAPDU;
uint8 byFrameAdd=1;
	//缓冲区是否累计过多
	if((uint8)(pApp->RxAPDUCtl.byWPtr-pApp->RxAPDUCtl.byRPtr) >= MAX_RX_APDU_NUM)
		return FALSE;
	if(byCtrl & BIT1)
	{//是分帧传输,判断是否是第一帧，首帧分配4K空间
		uint16 wApduFrmInfo=MW(pBuf[1],pBuf[0]);
		uint16 tmp=(uint16)((wApduFrmInfo & 0xC000)>>14);
		byFrameAdd	= 0;
		if(tmp == 2)
		{//1、应答分帧上报确认(终端目前不做链路层分帧上报，不应该有此应答)
			return FALSE;
		}
		//2、跳过分帧标识字
		pBuf		+= 2;
		dwAPDUSize	-= 2;
		if(tmp == 0)
		{//起始帧
			if(pApp->RxAPDUCtl.byRPtr != pApp->RxAPDUCtl.byWPtr)
			{
				pRxAPDU	= &pApp->RxAPDUCtl.APDUs[((uint8)(pApp->RxAPDUCtl.byWPtr-1))%MAX_RX_APDU_NUM];
				if((pRxAPDU->byCtrl & BIT2) == 0)
				{//上一接收帧有，但不完整,则上一帧放弃
					gdw698_free(pRxAPDU->hMem);
					pRxAPDU->hMem	= NULL;
					memset(pRxAPDU,0,sizeof(TRxAPDU));
					pApp->RxAPDUCtl.byWPtr--;
				}
			}
			pRxAPDU	= &pApp->RxAPDUCtl.APDUs[pApp->RxAPDUCtl.byWPtr%MAX_RX_APDU_NUM];
			memset(pRxAPDU,0,sizeof(TRxAPDU));
			pRxAPDU->wOldReq	= (uint16)(wApduFrmInfo&0x3FFF);
			pRxAPDU->dwRxTime	= GetMSecs();
			if(dwAPDUSize >= MAX_SAPDU_SIZE)
			{
				return FALSE;
			}
			hMem	= gdw698_malloc(MAX_SAPDU_SIZE);
			if(NULL == hMem)
				return FALSE;
			pApp->RxAPDUCtl.byWPtr++;
			pRxAPDU->byRxCtrl = 0xC0;
			pRxAPDU->hMem	= hMem;
			memcpy(hMem,pBuf,dwAPDUSize);
			pRxAPDU->dwApduWptr += dwAPDUSize;
			pRxAPDU->byRxAddrType	= pApp->byRxAddrType;
			pRxAPDU->wMemSize	= MAX_SAPDU_SIZE;
		}
		else
		{
			if(pApp->RxAPDUCtl.byRPtr == pApp->RxAPDUCtl.byWPtr)
				return FALSE;
			pRxAPDU	= &pApp->RxAPDUCtl.APDUs[((uint8)(pApp->RxAPDUCtl.byWPtr-1))%MAX_RX_APDU_NUM];
			//上帧是个完整帧，本帧缺头
			if(pRxAPDU->byCtrl & BIT2)
				return FALSE;
			if((tmp == 3) && pRxAPDU->wOldReq
				&&(pRxAPDU->wOldReq&0x3FFF) == (wApduFrmInfo&0x3FFF))
			{//收到重发的中间帧
				pRxAPDU->dwRxTime	= GetMSecs();
				return TRUE;
			}
			if(((pRxAPDU->wOldReq+1)&0x3FFF) != (wApduFrmInfo&0x3FFF))
			{
				gdw698_free(pRxAPDU->hMem);
				pRxAPDU->hMem	= NULL;
				memset(pRxAPDU,0,sizeof(TRxAPDU));
				pApp->RxAPDUCtl.byWPtr--;
				return FALSE;
			}
			pRxAPDU->wOldReq	= (uint16)(wApduFrmInfo&0x3FFF);
			if(tmp == 1)
			{//结束帧
				pRxAPDU->byCtrl |= BIT2;
			}
			else
			{
				pRxAPDU->dwRxTime	= GetMSecs();
			}
			pBuf2	= (uint8*)pRxAPDU->hMem;
			hMem	= &pBuf2[pRxAPDU->dwApduWptr];
			if((pRxAPDU->dwApduWptr + dwAPDUSize) > MAX_SAPDU_SIZE)
			{
				gdw698_free(pRxAPDU->hMem);
				pRxAPDU->hMem	= NULL;
				memset(pRxAPDU,0,sizeof(TRxAPDU));
				pApp->RxAPDUCtl.byWPtr--;
				return FALSE;
			}
			else
			{
				memcpy(hMem,pBuf,dwAPDUSize);
				pRxAPDU->byRxCtrl = 0xC0;
				pRxAPDU->dwApduWptr += dwAPDUSize;
			}
		}
	}
	else
	{
		if(pApp->RxAPDUCtl.byRPtr != pApp->RxAPDUCtl.byWPtr)
		{//判断上一帧是否为分帧
			pRxAPDU	= &pApp->RxAPDUCtl.APDUs[((uint8)(pApp->RxAPDUCtl.byWPtr-1))%MAX_RX_APDU_NUM];
			if((pRxAPDU->byCtrl & BIT2) == 0)
			{//上一接收帧有，但不完整,则上一帧放弃
				gdw698_free(pRxAPDU->hMem);
				pRxAPDU->hMem	= NULL;
				memset(pRxAPDU,0,sizeof(TRxAPDU));
				pApp->RxAPDUCtl.byWPtr--;
			}
		}
		hMem	= gdw698_malloc(((dwAPDUSize+128+4095)/4096)*4096);
		if(NULL == hMem)
			return FALSE;
		pRxAPDU	= &pApp->RxAPDUCtl.APDUs[pApp->RxAPDUCtl.byWPtr%MAX_RX_APDU_NUM];
		memset(pRxAPDU,0,sizeof(TRxAPDU));
		pRxAPDU->byCtrl = byCtrl | BIT2;
		pRxAPDU->hMem	= hMem;
		pRxAPDU->wMemSize	= ((dwAPDUSize+128+4095)/4096)*4096;
		memcpy(hMem,pBuf,dwAPDUSize);
		pRxAPDU->byRxAddrType= pApp->byRxAddrType;
		pRxAPDU->dwApduWptr	+= dwAPDUSize;
		pRxAPDU->byRxCtrl	= byRxCtrl;
	}
	if(pRxAPDU->byCtrl & BIT2)
	{//本帧已收全
		uint8 *pDataAPDU=(uint8*)pRxAPDU->hMem;
		uint32 dwTmp;
		uint32 dwClientApduLen;
		pRxAPDU->dwRxTime	= GetMSecs();
		if((pDataAPDU[0] >= 2)
			&& (pDataAPDU[0] <= 9)
			&& (pDataAPDU[0] != 4))
		{//客户机应用层协议数据单元才有TP
			dwClientApduLen	= GetClientAPDUDatalen(pDataAPDU,pRxAPDU->dwApduWptr);
			dwTmp	= pRxAPDU->dwApduWptr-dwClientApduLen;
			//printf("%d",sizeof(TimeTag));
			if( ! ( ((pDataAPDU[dwClientApduLen] == 0)&&(dwTmp == 1)) //存在OPTION 且 = 0
				||((pDataAPDU[dwClientApduLen] == 1)&&(dwTmp == (10/*sizeof(TimeTag)*/+1))) //存在OPTION 且长度正确
				/*||( (gVar.Cfg.bySysCtrlFlag & BIT0)&&(dwTmp == 0))*/ ) )  //
			{//有无时间标签说明
				gdw698_free(pRxAPDU->hMem);
				pRxAPDU->hMem	= NULL;
				if(byCtrl & BIT1)
				{//分帧数据在首包时指针已增加byWPtr，此时应当丢弃
					pApp->RxAPDUCtl.byWPtr--;//上一包数据无效
				}
				return FALSE;
			}
			pRxAPDU->dwApduWptr	-= dwTmp;
			if(dwTmp != 1 && (dwTmp > 0) )
			{//有时间标签(有无标识+时间标签)
				pRxAPDU->byCtrl	|= BIT4;
				gdw698buf_TimeTag(&pDataAPDU[pRxAPDU->dwApduWptr+1],&pRxAPDU->time_tag,TD12);
				if(TpIsOk(&pRxAPDU->time_tag))
					pRxAPDU->byCtrl	|= BIT0;
			}
		}
		else if(pDataAPDU[0] == Security_Request)
		{
			if(!rq_Security(pRxAPDU))
			{//安全校验不合格
				DAR result=dar_esam_failure;
				rs_Security(2,0,NULL,(uint8*)&result,1);
				WriteToComm(0);
				gdw698_free(hMem);
				return FALSE;
			}
			dwClientApduLen	= GetClientAPDUDatalen(pDataAPDU,pRxAPDU->dwApduWptr);
			dwTmp	= pRxAPDU->dwApduWptr-dwClientApduLen;

			if( ! ( ((pDataAPDU[dwClientApduLen] == 0)&&(dwTmp == 1)) //存在OPTION 且 = 0
				||((pDataAPDU[dwClientApduLen] == 1)&&(dwTmp ==10/* sizeof(TimeTag)*/+1)) //存在OPTION 且长度正确
				/*||( (gVar.Cfg.bySysCtrlFlag & BIT0)&&(dwTmp == 0))*/ ) )  //
			{//有无时间标签说明
				DAR result=dar_esam_failure;
				rs_Security(2,0,NULL,(uint8*)&result,1);
				WriteToComm(0);
				gdw698_free(hMem);
				return FALSE;
			}
			pRxAPDU->dwApduWptr	-= dwTmp;
			if(dwTmp != 1 && (dwTmp > 0) )
			{//有时间标签(有无标识+时间标签)
				pRxAPDU->byCtrl	|= BIT4;
				gdw698buf_TimeTag(&pDataAPDU[pRxAPDU->dwApduWptr+1],&pRxAPDU->time_tag,TD12);
				if(TpIsOk(&pRxAPDU->time_tag))
					pRxAPDU->byCtrl	|= BIT0;
			}
		}
		else if(pDataAPDU[0] == Security_Response)
		{
			uint32 dwRc = 2,dwNum=0,dwIdx;
			dwRc	+= gdw698Buf_Num(&pDataAPDU[dwRc],&dwNum,TD12);
			if( (pDataAPDU[dwRc+dwNum] == 1) && (pDataAPDU[dwRc+dwNum+1] == 0) )
			{
				for (dwIdx=0;dwIdx<4;dwIdx++)
				{
					pDataAPDU[dwRc+dwNum+dwIdx] = pDataAPDU[dwRc+dwNum+3+dwIdx];
				}
			}
			//memcpy(hMem,&pDataAPDU[dwRc],dwNum);
			for (dwIdx=0;dwIdx<dwNum;dwIdx++)
			{
				pDataAPDU[dwIdx] = pDataAPDU[dwRc+dwIdx];
			}
		}
		else if(pDataAPDU[0] == LINK_Response)
		{//连接响应
			rx_rs_link(pRxAPDU);
			gdw698_free(hMem);
			return FALSE;
		}
		else if(pDataAPDU[0] == LINK_Request)
		{//来自服务器端的心跳(只有混合模式有)
			rx_rq_link_ex(pRxAPDU);
			gdw698_free(hMem);
			return FALSE;
		}
	}
	if(byFrameAdd)
	{
		TSUp698Para *pSUp698Para=pGetSUp698Para();
		uint8 *pRxBuffer = (uint8*)pRxAPDU->hMem;
		if(pApp->RxAPDUCtl.byRPtr != pApp->RxAPDUCtl.byWPtr)
		{
			uint16 byIdx = 0;
			uint8 byNum = 0;
			byNum = (uint8)(pApp->RxAPDUCtl.byWPtr - pApp->RxAPDUCtl.byRPtr);
			if(byNum < MAX_RX_APDU_NUM)
			{
				for (byIdx=0;byIdx<byNum;byIdx++)
				{
					TRxAPDU *pRxAPDURead=&pApp->RxAPDUCtl.APDUs[(byIdx+pApp->RxAPDUCtl.byRPtr)%MAX_RX_APDU_NUM];
					if(pRxAPDURead->byCtrl & BIT3)
					{//如果上一帧没应答完(只有Get才有应用层分帧)
						pBuf2	= (uint8*)pRxAPDURead->hMem;
						if((pBuf2[0] == pRxBuffer[0])
							&&(pBuf2[0] == GET_Request)
							&&(pRxBuffer[1] == 5) && (pRxAPDURead->byPIID==pRxBuffer[2]) )//GetReqNext
						{
							//.pApp->bySPEPPID = pBuf[2];
							pRxAPDURead->byCtrl &= ~BIT3;
							pRxAPDURead->dwRxTime	= GetMSecs();
							break;
						}
					}
				}
				if((pRxBuffer[0] == GET_Request) && (pRxBuffer[1] == 5))
				{
					pApp->bySPEPPID = pBuf[2];
					gdw698_free(hMem);
					return FALSE;
				}
			}
			else
			{//缓冲区满,丢弃当前报文
				Trace("APDU bud num is not enough!!!");
				gdw698_free(hMem);
				return FALSE;
			}
		}	
		if(pSUp698Para && pSUp698Para->setTimeMode != 1 ) 
			pApp->dwLinkTime = GetMSecs(); //1分钟级数据上报影响心跳校时
		pApp->bySPEPPID = 0xFF;
		pApp->RxAPDUCtl.byWPtr++;
	}
	return TRUE;
}

void _AddSc(uint8 *pBuf)
{//加入扰码
TFrame698_FULL_BASE afnBase;
uint16 wCheck,wAddLen,wI,wAPDUSize;	//校验和
uint8 *pAddCS;

	objSmockRead( &afnBase, (uint8*)pBuf );
	wAddLen = (uint16)( (afnBase.pFrame->byAddrF & ADDR_BITS)+1 );
	afnBase.pFrame->byCtrl	|= CTRL_SC;
	wCheck = fcs16( (uint8*)(&afnBase.pFrame->wFmLen), (uint32)(wAddLen+5) ) ;
	pAddCS = ( &afnBase.pFrame->_byAddrStart+(wAddLen+1) );
	pAddCS[1]	= HIBYTE(wCheck);
	pAddCS[0]	= LOBYTE(wCheck);
	wAPDUSize	= (uint16)((uint32)(afnBase.pTail)-(uint32)(afnBase.pDataAPDU));
	for(wI=0;wI<wAPDUSize;wI++)
		afnBase.pDataAPDU[wI]	+= 0x33;
	wCheck = fcs16((uint8*)(&afnBase.pFrame->wFmLen), (uint16)(objGetFrameLength(&afnBase)-2) );	//判断校验和
	afnBase.pTail->wCheckCS	= wCheck;
}

void DealAPDU(TSGDW698 *p)
{
TRxAPDU *pRxAPDU=pGetRxAPDU(p);
uint8 *pBuf=pRxAPDU->hMem;
TCommIO *pTx=GetTx();
BOOL bReqFrame=TRUE;

//	p->bySPEPPID = pRxAPDU->byPIID;
	//1.清空数据反馈标识
	if(pRxAPDU->byCtrl & BIT3)
	{//由TxMonitor进入
		if((uint32)(GetMSecs()-pRxAPDU->dwRxTime) >= 80000)
		{
			moveRxAPDUCtrl(p);
			return;
		}
	}
	if((p->byUsrType == MAR_SHAN_DONG)
		&&(p->SDTTuEn == 0x12345678))
	{//上传TTU通道
		if(pBuf[0] == PROXY_Request)
		{
			if(!(pBuf[1]==7 || pBuf[1]==9))
			{
				moveRxAPDUCtrl(p);
				return;
			}
		}
		else if(pBuf[0] != REPORT_Response)
		{
			moveRxAPDUCtrl(p);
			return;
		}
	}
	switch(pBuf[0])
	{
	case CONNECT_Request:	rx_rq_Connect(pRxAPDU);	break;
	case RELEASE_Request:	rx_rq_Release(pRxAPDU);	break;
	case GET_Request	:	rx_Get_request(pRxAPDU);break;
	case SET_Request	:	rx_Set_request(pRxAPDU);break;
	case ACTION_Request	:	rx_Action_request(pRxAPDU);	break;
	case PROXY_Request	:	rx_Proxy_request(pRxAPDU);break;
	case REPORT_Response:	
		rx_rs_Reponse(pRxAPDU);	
		bReqFrame	= FALSE; 
		break;
	default:	bReqFrame	= FALSE;
		break;
	}
	if((pTx->ReadPtr < pTx->WritePtr)&&pRxAPDU->byPrivate)
	{//加密应答
		uint32 wAPDUSize;
		switch(pRxAPDU->byPrivate)
		{
		case eEXPRESS_MAC://明文+mac
		case eSECRET_MAC://密文+mac
		case eSECRET_TEXT: //?????????
		case eEXPRESS_RN_MAC:
			{
				TFrame698_FULL_BASE afnBase;
				objSmockRead( &afnBase, pTx->Buf);
				wAPDUSize	= objGetAPDUSize(&afnBase);
				if((pRxAPDU->byPrivate == eEXPRESS_MAC)
					|| (pRxAPDU->byPrivate == eEXPRESS_RN_MAC)) //明文
					rs_Security(0,pRxAPDU->byPrivate,pRxAPDU->abyRound,afnBase.pDataAPDU,(uint16)wAPDUSize);
				else
					rs_Security(1,pRxAPDU->byPrivate,pRxAPDU->abyRound,afnBase.pDataAPDU,(uint16)wAPDUSize); //密文
			}
			break;
		}
	}
	//2、广播地址不要求应答
	if( (pRxAPDU->byRxAddrType == AF_Broadcast) )
	{
		pTx->ReadPtr = pTx->WritePtr	= 0;
		moveRxAPDUCtrl(p);
		return;
	}
	if(bReqFrame)
	{
		p->byDelay	= 1;
		p->dwLastRxDealTime	= GetMSecs();
	}
	//3、扰码处理
	if((pTx->ReadPtr < pTx->WritePtr)&&(pRxAPDU->byRxCtrl & CTRL_SC))
	{
		_AddSc(pTx->Buf);
	}
	//4、只有GET_Request 才会有后续帧处理(后续帧没有写到缓冲区)
	if(((pRxAPDU->byCtrl & BIT3) == 0)
		||(pBuf[0] != GET_Request))
	{//本帧数据处理结束
		if( ((pRxAPDU->byRxCtrl&0xC0) == 0x00 ))
 			pTx->ReadPtr = pTx->WritePtr	= 0;
		moveRxAPDUCtrl(p);
	}
	p->bySPEPPID = 0xFF;
	if(pTx->ReadPtr < pTx->WritePtr)
		WriteToComm(0);
}

BOOL gdw698_TxMonitor(void)
{//!!!底层链路连通才能进此函数
TSGDW698 *p=(TSGDW698*)GethGy();
TProtocol *pPro=(TProtocol*)GethProtocol();
TSlavePara *pCfg=(TSlavePara *)pPro->hPara;
TSysPara *pSyspara=pGetSysCfgPara();
uint32 dwTime,dwTmp;
uint8 tmp=0;
BOOL bHaveData=FALSE;

	if(_ExistOldAPDU(p,&tmp))
	{
		DealAPDU(p);		
		return TRUE;
	}
	else if(p->byDelay)
	{
		//30秒影响台体测试,太小则影响远程升级(主动上报时会和下文件时的等待冲突)
		//物联管理时上报等待时间为20秒,所以延时不能超过20
		if(p->wAckWaitTime > 12000)
			p->wAckWaitTime = 12000;
		else if(p->wAckWaitTime < 3000)
			p->wAckWaitTime = 3000;
		if((uint32)(GetMSecs()-p->dwLastRxDealTime) < p->wAckWaitTime)
			return FALSE;

		p->wAckWaitTime	= 3000;
		p->byDelay	= 0;
	}
	if(tmp)//收到分帧数据，但还不全
		return TRUE;
	if( p->secs_appconnect_timeout < (20*60) )
		p->secs_appconnect_timeout = 1200; // 20分钟
	if(p->bAppLink
		&& ((uint32)(GetMSecs()/1000-p->dwLastRxTime) >= p->secs_appconnect_timeout))
	{//应用连接超时处理
		p->bAppLink	= FALSE;
		tx_rq_Release_Notification();
		return TRUE;
	}
	if(gyIsEnUp(pPro))
	{//规约工作在主动模式
		if(p->byTxCount&BIT7)
		{//重发检查
			dwTime	= (uint32)(GetMSecs() - p->dwLinkTime);
			if(dwTime < MAX_RXDELAY)
				return TRUE;
			dwTmp	= GetRetryCount(pPro);
			if(dwTmp < 3)
			{
				IncRetryCount(pPro);
				TxdRetry(pPro);
				p->dwLinkTime = GetMSecs();
				return TRUE;
			}
			ResetTxdPtr(pPro);
			p->byTxCount	&= ~BIT7;
		}
		if((p->byTxCount&0x7F) < 3)
		{
			if(p->byLinkStatus & BIT1)
			{
				TSUp698Para *pSUp698Para=pGetSUp698Para();
				dwTime	= (uint32)(GetMSecs() - p->dwLinkTime);
				if( (pSUp698Para->setTimeMode == 2) && (pSUp698Para->syncCycyle.norperiod) )
				{
					if( pCfg->dwTickPeriod > pSUp698Para->syncCycyle.norperiod ) //心跳大于更新周期
						pCfg->dwTickPeriod = pSUp698Para->syncCycyle.norperiod;
				}
				if((dwTime >= pCfg->dwTickPeriod*1000)
					||((p->wUpNoAckCount >= 6)&&(dwTime >= 180000)))//上报超过3次无应答(适应台体测试后改为6次),3分钟内没有收到任何数据
				{
					if((p->wUpNoAckCount >= 6)&&(dwTime >= 180000))
					{//心跳确认一下是否链路还在
						p->wUpNoAckCount= 0;							
						p->byLinkStatus &= ~BIT1;						
					}
				//	if(pSUp698Para->sendTrick != 0xEA)
					if((uint32)(GetMSecs()-p->dwOldUpTime) > (uint32)(min(p->wMaxUpTimeout,30)*1000))
					{//未收到主动上报确认帧且大于超时时间时 需要发心跳
						tx_rq_link(1);					
						bHaveData	= TRUE;						
					}
				//	p->dwLinkTime	= GetMSecs();					
				}
				else
					UpDaemon(pPro);
			}
			else
			{			
				p->byLoginCount++;
				if(p->byLoginCount > 3)
				{
					p->byLoginCount	= 0;
					SwitchToNextLink();
				}
				bHaveData	= TRUE;
				tx_rq_link(0);
				if(pCfg->fAddSta)
					pCfg->fAddSta(7,1);
			}
			if(bHaveData)
			{
				ResetRetryCount(pPro);
				p->byTxCount++;
				p->byTxCount	|= BIT7;
				p->dwLinkTime = GetMSecs();
			}
		}
		else
		{//连续心跳间隔超过3次
			p->byTxCount	= 0;
			p->byLinkStatus = 0;
			if(pCfg->fFreshStatus)
				pCfg->fFreshStatus(pPro->dwPortID,0);
		}
	}
	else if((pPro->wPortType == PORT_SERIAL)
		&&(pPro->wPortNo == pSyspara->wPort_WEIHU))
	{//维护串口主从转换
		uint32 dwPortOAD=0xF2010201+pPro->wPortNo;
		uint32 dwNum,dwNums=0;
		dwNum	= GetMetersOfPort(dwPortOAD);
		if(p->byUsrType == MAR_SHAN_DONG)
		{
			dwNums	= GetMetersOfPort_Pro(dwPortOAD,100);			
			dwNum	-= dwNums;
		}
		if(dwNums)
			p->SDTTuEn	= 0x12345678;
		else
			p->SDTTuEn	= 0;
		if(dwNum)
		{//有电表,上行口立即关闭			
			if(p->EnWeiHu)
			{				
				p->EnWeiHu	= 0;				
				CtrlComm(pPro->dwPortID,MCC_INITCOMM,0);
			}	
		}
		else if(p->EnWeiHu == 0)
		{
			p->EnWeiHu	= 1;
			CtrlComm(pPro->dwPortID,MCC_INITCOMM,0);			
		}
		else if(p->SDTTuEn	== 0x12345678)
		{			
			UpDaemon(pPro);					
		}	
	}
	return FALSE;
}

void _MakeFrame(uint8 byCtrl,uint8 byLogic,TSA *sa,uint8 *pAPDU,uint32 dwAPDULen)
{
TCommIO *pTx=GetTx();
uint8 *pBuf=pTx->Buf;
uint32 dwLen=0,i;
uint8 byCA=0;

	pTx->ReadPtr	= 0;
	if((byCtrl&CTRL_DIR)&&((byCtrl&PRM)==0))
		byCA = 0;
	else
		byCA = get_client_addr();
	if(byLogic>=2)
		sa->len = sa->len + 1;
	dwLen	= Make698FrameHead(sa,pBuf,byLogic,byCA);
	if(NULL != pAPDU)
	{
		for(i=0;i<dwAPDULen;i++)
			pBuf[dwLen+i]	= pAPDU[i];
	}
	pTx->WritePtr	= Add698FrameTail(pBuf,byCtrl,(uint32)(dwAPDULen+dwLen-1));
}

void MakeServerFrame(uint8 byCtrl,uint8 byLogic,uint8 *pAPDU,uint32 dwAPDULen)
{
TProtocol *pPro=GethProtocol();
TSysPara *pSyspara=pGetSysCfgPara();
TSA sa;

	GetSysCfgTSA(&sa);
	if( pPro 
		&& (pPro->wPortType == PORT_SERIAL)
		&&(pPro->wPortNo == pSyspara->wPort_WEIHU))
	{
		memcpy(&sa,&pSyspara->WEIHUAddr,sizeof(OOP_TSA_T));
	}
	_MakeFrame(byCtrl,byLogic,&sa,pAPDU,dwAPDULen);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : gdw698_RxMonitor
//	函数功能 : 接收处理
//	处理过程 : 1、判断上次APDU是否处理完，未处理完则只拷贝加入新的APDU,否则除拷贝外，还做应答处理
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月13日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void gdw698_RxMonitor(void)
{
TFrame698_FULL_BASE afnBase;
TSGDW698 *p=(TSGDW698*)GethGy();
TSysPara* pSys=pGetSysCfgPara();
TProtocol *pPro=(TProtocol*)GethProtocol();
TSlavePara *pCfg=(TSlavePara *)pPro->hPara;
uint32 dwAPDUSize;
uint8 byCtrl=0,byTmp;

	if ( FR_OK != objSmockRead( &afnBase, (uint8*)GetRxFm() ) )
	{//格式错误
		return;
	}
	if((pPro->wPortType == PORT_SERIAL)
		&&(pPro->wPortNo == pSys->wPort_WEIHU))
	{//更新维护口地址
		TSA sa={0};
		gdw698bufLink_TSA(&afnBase.pFrame->byAddrF,&sa,0,TD12);
		if(sa.addr[0] != 0xAA)
			memcpy(&pSys->WEIHUAddr,&sa,sizeof(OOP_TSA_T));
		else
			memcpy(&pSys->WEIHUAddr,&pSys->MeterAddr,sizeof(OOP_TSA_T));
	}
	p->byLoginCount	= 0;
	DisableRetry(pPro);
	if(pCfg->fFreshStatus)
		pCfg->fFreshStatus(pPro->dwPortID,1);
	p->byLinkStatus	|= BIT1;	//已登录
	p->byTxCount	= 0;
	//.p->dwLinkTime = GetMSecs();
	p->dwLastRxTime	= GetMSecs()/1000;
	dwAPDUSize	= objGetAPDUSize(&afnBase);
	//是否分帧
	if(afnBase.pFrame->byCtrl & CTRL_SP)
		byCtrl	= BIT1;
	if(_RxAPDUDeal(p,afnBase.pDataAPDU,dwAPDUSize,byCtrl,afnBase.pFrame->byCtrl))
	{
		if(afnBase.pFrame->byCtrl & CTRL_SP)
		{//分帧写入，回确认帧
			uint16 wApduFrmInfo=MW(afnBase.pDataAPDU[1],afnBase.pDataAPDU[0]);
			uint16 tmp=(uint16)((wApduFrmInfo & 0xC000)>>14);
			if(tmp != 1)
			{//非最后一帧回确认
				TRxAPDU *pRxApdu=&p->RxAPDUCtl.APDUs[((uint8)(p->RxAPDUCtl.byWPtr-1))%MAX_RX_APDU_NUM];
				uint8 AckBuf[2]={0};
				AckBuf[0]	= LOBYTE(pRxApdu->wOldReq);
				AckBuf[1]	= HIBYTE(pRxApdu->wOldReq)|0x80;
				_MakeFrame(CTRL_SP|CTRL_DIR | PRM | 3,0,&pSys->sysAddr,AckBuf,2);
				WriteToComm(0);
				return;
			}
		}
	}
	if(_ExistOldAPDU(p,&byTmp))
	{
	//.	if(byTmp == 1)//只有1包
		if((pPro->m_Txd.ReadPtr >= pPro->m_Txd.WritePtr) 
			&& (pPro->m_TxdFrame.WritePtr == 0))
			DealAPDU(p);
	}
}

void gy_SGDW698(HPARA hPara)
{
TSGyInfo *pGyInfo=(TSGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)gdw698_GetGyCfg;
	pGyInfo->fInit		= (FB_H)gdw698_Init;
	pGyInfo->fRxMonitor	= (FV_V)gdw698_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_HDB)gdw698S_SearchOneFrame;
	pGyInfo->fTxMonitor	= (FB_V)gdw698_TxMonitor;
}

