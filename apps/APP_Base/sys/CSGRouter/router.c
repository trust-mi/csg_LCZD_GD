//////////////////////////////////////////////////////////////////////////
//	文件功能 : 路由模块功能相关处理
//////////////////////////////////////////////////////////////////////////
#include "app_base.h"
#include "router.h"
#include "../Module/moduleDevice.h"
#include "Sdnlink.h"
#include "Smeter.h"
#include "SdataCenter.h"
#include "../../protocol/MDLT645/MCSG645.h"
//-------------------------------------------------------------------------
extern void check_unknown_meter(void);
extern void _Save_MinCurv_Stats(uint32 dwTime,CycleData_t *pData);
extern void WriteMPUpStatus(uint16 wMPNo, uint8* pBuf, uint8 byRxLen);
extern BOOL _proxyevent_UpDaemon(void);
//-------------------------------------------------------------------------
static uint8 router_tx_seq = 0;
static TPhaseInfoCtrl PhaseDataCtrl;  //节点相位信息
static TNodeAsset NodeInfoCtrl;       //节点资产信息
static IdaResult_T _IdaResultInfo;    //台区识别信息
static PWROFF_EVT_T _PwrEventInfo;    //停电上报信息
MINUTE_BLOCK_T minuteData[MAX_MINUTE_DATA_NUM]={0};  //分钟数据
//-------------------------------------------------------------------------

void MDByte2DWW(uint8* pBuf, uint32* pdwAddr, uint16* pwAddrEx)
{
	*pdwAddr  = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
	*pwAddrEx = MW(pBuf[5],pBuf[4]);
}

uint16 MakeRouterFrame(uint8 byAfn, uint32 dwDI, uint8 *pBuf, uint16 wLen,uint8 *pSrc,uint8 *pDes,uint8 *pOutBuf)
{
	TRxFm_Head_CSG *pHead = NULL;
	TRxFm_Data_CSG *pData = NULL;
	TRxFm_Tail_CSG *pTail = NULL;
	Data_Addr_CSG *pAddr = NULL;
	uint8 *pPtr = NULL;
	uint32 dwAddr;
	uint16 wAddr;
	
	CHECKPTR(pOutBuf,0);
	
	pHead = (TRxFm_Head_CSG *)pOutBuf;
	pHead->byS68  = 0x68;
	pHead->byCtrl = 0;
	
	pHead->byCtrl |= BIT6; //启动站
	
	if ((byAfn==AFN02) && (dwDI==0xE8020201))
		pHead->byCtrl |= BIT5;
	
	pHead->wLen = sizeof(TRxFm_Head_CSG) + sizeof(TRxFm_Data_CSG);
	
	if (pHead->byCtrl&BIT5)
	{
		CHECKPTR(pSrc,0);
		CHECKPTR(pDes,0);
		pAddr = (Data_Addr_CSG *)(pHead+1);
		MDByte2DWW(pSrc,&dwAddr,&wAddr);
		pAddr->dwAddr_SRC = dwAddr;
		pAddr->wAddr_SRC = wAddr;
		MDByte2DWW(pDes,&dwAddr,&wAddr);
		pAddr->dwAddr_DST = dwAddr;
		pAddr->wAddr_DST = wAddr;
		pData = (TRxFm_Data_CSG *)(pAddr+1);
		pHead->wLen += sizeof(Data_Addr_CSG);
	}
	else
		pData = (TRxFm_Data_CSG *)(pHead+1);
	
	if (pBuf)
	{
		pPtr = (uint8 *)(pData+1);
		memcpy(pPtr,pBuf,wLen);
		pHead->wLen += wLen;
	}
	pData->byAFN = byAfn;
	if (pHead->byCtrl&BIT6)
	{
		pData->bySEQ = router_tx_seq++;
	}
	
	pData->dwDI = dwDI;
	pTail = (TRxFm_Tail_CSG *)(pOutBuf+pHead->wLen);
	pTail->byCS = CheckSum(&pHead->byCtrl,(uint32)(pHead->wLen-sizeof(uint8)-sizeof(uint16)));
	pTail->byE16 = 0x16;
	pHead->wLen += sizeof(TRxFm_Tail_CSG);
	return pHead->wLen;
}

TNodeAsset *pGetNodeInfoCtrl(void)
{
	return &NodeInfoCtrl;
}

TPhaseInfoCtrl *pGetPhaseInfoCtrl(void)
{
	return &PhaseDataCtrl;
}
uint16 GetNodePhaseAllNum(void)
{
	return PhaseDataCtrl.nodeNum;
}

IdaResult_T *pGetIdaResult(void)
{
    return &_IdaResultInfo;
}

void ccoInfoSave(void)
{//保存深化应用信息
	TFileWrite FW;
	char iszName[120]={0};
	uint32 dwFileLen = sizeof(TNodeAsset);
	TNodeAsset *pAsset = pGetNodeInfoCtrl();
	
	GetFileFullName(FILE_ASSET,iszName);
	pAsset->datacrc= CRC16_1021(0x6203,(uint8*)pAsset,sizeof(TNodeAsset)-4);
	FW.iszName	= iszName;
	FW.idwOffset= 0;
	FW.ipvBuf	= pAsset;
	FW.idwBufLen= dwFileLen;
	FileWrite(&FW);
}

void ccoInfoInit(void)
{//加载深化应用信息
	char iszName[120]={0};
	TFileInfo FI;
	TFileRead FR;
	TNodeAsset *pAsset = pGetNodeInfoCtrl();
	uint32 dwFileLen=sizeof(TNodeAsset);
	uint32 dataCrc;
	
	dwFileLen = (dwFileLen/(128*1024) + 1)*(128*1024); //128K倍数
	GetFileFullName(FILE_ASSET,iszName);
	if(!FileGetInfo(iszName,&FI))
		FI.FileLen	= 0;
	if(FI.FileLen != dwFileLen)
		CreateFixed(iszName,dwFileLen);
	
	FR.iszName	= iszName;
	FR.idwOffset= 0;
	FR.ipvBuf	= pAsset;
	FR.idwBufLen= sizeof(TNodeAsset);
	FileRead(&FR);
	dataCrc = CRC16_1021(0x6203,(uint8*)pAsset,sizeof(TNodeAsset)-4);
    if(pAsset->datacrc != dataCrc)
	{
		memset(pAsset,0,sizeof(TNodeAsset));
		Trace("---asset file crc fail---");
	}
}

BOOL GetSearchResult(uint8 byType,void *pData)
{//获取搜表结果
	TMPSData *p=gMPSData;
	uint16 wIndex,wMPNo,wNum=0,wTmp=0,woffset=0;
	uint8 *pTemp = (uint8 *)pData;

	CHECKPTR(pData,FALSE);
	if(byType==1)
	{//多余节点搜表识别结果
		for (wIndex=0;wIndex<p->newMeterNum;wIndex++)
		{
			if(p->newMeters[wIndex].byDelFlag&BIT1)
				wNum++;
		}
		memcpy(pTemp,&wNum,sizeof(uint16));
		if(wNum)
		{
			pTemp+=2;
			for(wIndex=0;wIndex<p->newMeterNum;wIndex++)
			{
				if(p->newMeters[wIndex].byDelFlag&BIT1)
				{
					if(wTmp++ > 64)
						return TRUE;
					memcpy(&pTemp[woffset],&p->newMeters[wIndex].byAddress,6);
					woffset += 6;
					pTemp[woffset] = p->newMeters[wIndex].byAreaSta;
					woffset += 1;
					memcpy(&pTemp[woffset],&p->newMeters[wIndex].byMainAddr,6);
					woffset += 6;
				}
			}
		}
		return TRUE;
	}
	else
	{//搜表结果
		for (wIndex=0;wIndex<p->newMeterNum;wIndex++)
		{
			if(p->newMeters[wIndex].byDelFlag&BIT0)
			{
				if(csg_MPAddr2No(p->newMeters[wIndex].byAddress,&wMPNo))
					wNum++;
			}
		}
		memcpy(pTemp,&wNum,sizeof(uint16));
		memcpy(&pTemp[2],&wNum,sizeof(uint16));
		pTemp[4] = 0x01;
		pTemp[5] = 0;
		pTemp += 6;
		for(wIndex=0;wIndex<p->newMeterNum;wIndex++)
		{
			if(p->newMeters[wIndex].byDelFlag&BIT0)
			{
				if(wTmp++ > 64)
					return TRUE;
				if(csg_MPAddr2No(p->newMeters[wIndex].byAddress,&wMPNo))
				{
					memcpy(&pTemp[woffset],&p->newMeters[wIndex].byAddress,6);
					woffset += 6;
					pTemp[woffset] = p->newMeters[wIndex].byAreaSta;
					woffset += 1;
					memcpy(&pTemp[woffset],&p->newMeters[wIndex].byMainAddr,6);
					woffset += 6;
				}
			}
		}
		return TRUE;
	}
}

void clear_search_meter_info(void)
{//清除搜表信息
	TMPSData *p=gMPSData;
    uint16 i;

	p->newMeterNum = 0;
	for(i=0; i<CSG_MAX_MP_NUM; i++)
		p->newMeters[i].byDelFlag = 0;
}

void WriteSearchMeter(uint8 *pAddr,uint8 byFlag)
{//写搜表节点信息
	TMPSData *p=gMPSData;
	uint16 wIndex;

	for (wIndex=0;wIndex<p->newMeterNum;wIndex++)
	{
		if(p->newMeters[wIndex].byDelFlag)
		{
			if (memcmp(pAddr,p->newMeters[wIndex].byAddress,6) == 0)
			{
				p->newMeters[wIndex].byDelFlag |= byFlag;
				return;
			}
		}
	}
	for (wIndex=0;wIndex<CSG_MAX_MP_NUM;wIndex++)
	{
		if (p->newMeters[wIndex].byDelFlag == 0)
		{
			p->newMeters[wIndex].byDelFlag |= byFlag;
			memcpy(p->newMeters[wIndex].byAddress,pAddr,sizeof(p->newMeters[wIndex].byAddress));
			p->newMeterNum ++;
			return;
		}
	}
}

void WriteSearchRedundantMeter(uint8 *pAddr,uint8 *pMainAddr,uint8 idaflag,uint8 byFlag)
{//写多余从节点信息
	TMPSData *p=gMPSData;
	uint16 wIndex;

	if( !bIsBcdBuf(pAddr,6) )
		return;
	for (wIndex=0;wIndex<p->newMeterNum;wIndex++)
	{
		if(p->newMeters[wIndex].byDelFlag)
		{
			if (memcmp(pAddr,p->newMeters[wIndex].byAddress,6) == 0)
			{
				p->newMeters[wIndex].byDelFlag |= byFlag;
				return;
			}
		}
	}
	for (wIndex=0;wIndex<CSG_MAX_MP_NUM;wIndex++)
	{
		if (p->newMeters[wIndex].byDelFlag == 0)
		{
			p->newMeters[wIndex].byDelFlag |= byFlag;
			memcpy(p->newMeters[wIndex].byAddress,pAddr,sizeof(p->newMeters[wIndex].byAddress));
			memcpy(p->newMeters[wIndex].byMainAddr,pMainAddr,sizeof(p->newMeters[wIndex].byMainAddr));
			p->newMeters[wIndex].byAreaSta = idaflag;
			p->newMeterNum ++;
			return;
		}
	}
}

void clear_AreaIda_info(void)
{//清除台区识别信息
	_IdaResultInfo.ida_state = 0;
	_IdaResultInfo.ida_state_valid = 0;
	_IdaResultInfo.remain_time = 0;
    _IdaResultInfo.ida_result_n.wAreaNum = 0;
	_IdaResultInfo.ida_result_l.wAreaNum = 0;
}

uint16 GetAreaResultNum_L(void)
{//本台区识别结果数量
	return _IdaResultInfo.ida_result_l.wAreaNum;
}

uint16 GetAreaResultNum_N(void)
{//非本台区识别结果数量
	return _IdaResultInfo.ida_result_n.wAreaNum;
}

BOOL bGetMPAreaBelone(uint16 wNo,uint8 *pData)
{//应属台区主节点MAC地址
    IdaResult_T *pIda = pGetIdaResult();
    uint16 i,mpno;
	
	for(i=0; i<pIda->ida_result_n.wAreaNum; i++)
	{
		if( csg_MPAddr2No(pIda->ida_result_n.AreaResult[i].CommAddr,&mpno) )
		{
			if(mpno == wNo)
			{
				memcpy(pData,pIda->ida_result_n.AreaResult[i].AreaAddr.MainAddr,6);
				return TRUE;
			}
		}
	}
    sys_TerminalAddrReadEx(pData,TRUE); //默认返回终端地址
	return TRUE;
}

BOOL bGetMPAreaSta(uint16 wNo,uint8 *pData)
{//测量点台区信息
	IdaResult_T *pIda = pGetIdaResult();
    uint16 i,mpno;
	
	if(wNo == 0)
	{
		pData[0] = 0;
		return TRUE;
	}
	for(i=0; i<pIda->ida_result_l.wAreaNum; i++)
	{
		if( csg_MPAddr2No(pIda->ida_result_l.AreaResult[i].CommAddr,&mpno) )
		{
			if(mpno == wNo)
			{
				pData[0] = pIda->ida_result_l.AreaResult[i].byResult;
				return TRUE;
			}
		}
	}
	for(i=0; i<pIda->ida_result_n.wAreaNum; i++)
	{
		if( csg_MPAddr2No(pIda->ida_result_n.AreaResult[i].CommAddr,&mpno) )
		{
			if(mpno == wNo)
			{
				pData[0] = 1; //该测量点不属于终端所在台区
				return TRUE;
			}
		}
	}
    pData[0] = 3; //无法判断测量点所属台区
	return TRUE;
}

BOOL getAreaDiscernSta(uint8 *pData)
{//读取台区识别状态
	IdaResult_T *pIda = pGetIdaResult();
	uint16 remain_time;
	
	clldnlink_GetIdaState(NULL,0);
	if(pIda->remain_time==0xFFFF)
		remain_time = 0;
	else
		remain_time = WBin2Bcd(pIda->remain_time);
	pData[0] = pIda->ida_state;
    pData[1] = LOBYTE(remain_time);
	pData[2] = HIBYTE(remain_time);
	return TRUE;
}

void UpdateIdaStatus(uint8 status,uint16 remaintime,uint8 validflag)
{//更新台区识别状态
	IdaResult_T *pIda = pGetIdaResult();
	
	pIda->ida_state_valid = validflag;
	pIda->ida_state = status;
	pIda->remain_time = remaintime;
}

void UpdateIdaResult(uint8 byType,DNC_GETIDARESULT_RESP_T *presp)
{//更新台区识别结果
	IdaResult_T *pIda = pGetIdaResult();
	uint16 i,j;

    if(byType == 0)
	{
		for(i=0;i<presp->node_num;i++)
		{
			if(pIda->ida_result_l.wAreaNum >= CSG_MAX_MP_NUM)
				break;
            for(j=0; j<pIda->ida_result_l.wAreaNum; j++)
			{
				if(memcmp(&pIda->ida_result_l.AreaResult[j].CommAddr,presp->ida_result[i].addr,6) == 0)
				{
					pIda->ida_result_l.AreaResult[j].byResult = presp->ida_result[i].result;
					break;
				}
			}
			if(j < pIda->ida_result_l.wAreaNum) //节点已存在，跳过
				continue;
			pIda->ida_result_l.AreaResult[ pIda->ida_result_l.wAreaNum ].byResult = presp->ida_result[i].result;
			memcpy(&pIda->ida_result_l.AreaResult[ pIda->ida_result_l.wAreaNum ].CommAddr,presp->ida_result[i].addr,6);
			pIda->ida_result_l.wAreaNum++;
		}
	}
	else
	{
		for(i=0;i<presp->node_num;i++)
		{
			if(pIda->ida_result_n.wAreaNum >= CSG_MAX_MP_NUM)
				break;
			for(j=0; j<pIda->ida_result_n.wAreaNum; j++)
			{
				if(memcmp(&pIda->ida_result_n.AreaResult[j].CommAddr,presp->ida_result[i].addr,6) == 0)
				{
					memcpy(&pIda->ida_result_n.AreaResult[j].AreaAddr.MainAddr,presp->ida_result[i].main_addr,6);
					break;
				}
			}
			if(j < pIda->ida_result_n.wAreaNum) //节点已存在，跳过
				continue;
			memcpy(&pIda->ida_result_n.AreaResult[ pIda->ida_result_n.wAreaNum ].CommAddr,presp->ida_result[i].addr,6);
			memcpy(&pIda->ida_result_n.AreaResult[ pIda->ida_result_n.wAreaNum ].AreaAddr.MainAddr,presp->ida_result[i].main_addr,6);
			pIda->ida_result_n.wAreaNum++;
		}
	}
}

void UpdatePhaseInfo(uint8 *pAddr,uint16 info)
{//更新相位识别信息
	TMPSData *p=gMPSData;
	TPhaseInfoCtrl *pPhaseInfo = pGetPhaseInfoCtrl();
	uint16 i,wMPNo;
	uint8 status;
    uint8 TmpAddr[6];

	CHECKPTR0(pAddr);
	if(pPhaseInfo->nodeNum > CSG_MAX_MP_NUM)
		pPhaseInfo->nodeNum = CSG_MAX_MP_NUM;
	for(i=0;i<pPhaseInfo->nodeNum;i++)
	{
		if (memcmp(pAddr,pPhaseInfo->phaseArray[i].nodeAddr,6) == 0)
		{
			pPhaseInfo->phaseArray[i].nodePhase[0] = HIBYTE(info);
			pPhaseInfo->phaseArray[i].nodePhase[1] = LOBYTE(info);
			return;
		}
	}
	if(pPhaseInfo->nodeNum < CSG_MAX_MP_NUM)
	{
		i = pPhaseInfo->nodeNum;
		pPhaseInfo->phaseArray[i].nodePhase[0] = HIBYTE(info);
		pPhaseInfo->phaseArray[i].nodePhase[1] = LOBYTE(info);
		memcpy(&pPhaseInfo->phaseArray[i].nodeAddr,pAddr,6);
		pPhaseInfo->nodeNum++;
		memcpy(TmpAddr,pAddr,6);
		InvertBuf(6,TmpAddr);
		if(csg_MPAddr2No(TmpAddr,&wMPNo))
		{
			status = (uint8)(pPhaseInfo->phaseArray[i].nodePhase[0]&0xE0);
			if((status >= 0x20) && (status <= 0xC0))
			{
				if ((p->abyPhaseErr[wMPNo/8]&(1<<(wMPNo&0x07)))==0)
				{
					pPhaseInfo->changflag[wMPNo/8] |= (1<<(wMPNo&0x07));
					p->abyPhaseErr[wMPNo/8] |= (1<<(wMPNo&0x07));
				}
			}
			else
			{
				if (p->abyPhaseErr[wMPNo/8]&(1<<(wMPNo&0x07)))
				{
					pPhaseInfo->changflag[wMPNo/8] |= (1<<(wMPNo&0x07));
					p->abyPhaseErr[wMPNo/8] &= ~(1<<(wMPNo&0x07));
				}
			}
		}
	}
}

void clear_asset_info(BOOL bClearAll)
{//清除资产信息
	TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
	uint16 i;

	for(i=0; i<CSG_MAX_MP_NUM; i++)
	{
		if(bClearAll == FALSE)
		{
			if( csg_mp_IsValid(i) ) //有效测量点，暂不清除，保留上次内容
				continue;
		}
		pNodeInfo->vaildflag[i] = 0;
	}
	memset(pNodeInfo->changflag,0,sizeof(pNodeInfo->changflag));
}

BOOL IsAssetValid(uint16 mp_no)
{//资产信息是否有效
	TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
	
	if(mp_no < CSG_MAX_MP_NUM)
		return (pNodeInfo->vaildflag[mp_no] > 0);
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : UpdateAssetInfo
//	函数功能 : 更新节点资产管理信息
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年9月18日
//	返 回 值 : void
//	参数说明 : [IN] mp_no 测量点
//           : [IN] flag 数据有效标识位（对应本地通讯协议）
//           : [IN] presp 接收数据
///////////////////////////////////////////////////////////////
void UpdateAssetInfo(uint16 mp_no,uint32 flag, DNC_GETASSET_RESP_T *presp)
{//更新资产信息
	TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
	uint16 i;
	for(i=0; i<32; i++)
	{
        if(flag & (1<<i))
		{
			switch(i)
			{
			case 0x00:
				memcpy(pNodeInfo->tNodeArry[mp_no].szFac,(uint8*)&presp->factory,2);
				pNodeInfo->vaildflag[mp_no] |= BIT2; //对应上行规约E08004FF中的具体子项，以下同
				break;
			case 0x01:
				memcpy(pNodeInfo->tNodeArry[mp_no].byVer,(uint8*)&presp->module_soft_ver,2);
				InvertBuf(2,pNodeInfo->tNodeArry[mp_no].byVer);
				pNodeInfo->vaildflag[mp_no] |= BIT3;
				break;
			case 0x02:
				pNodeInfo->tNodeArry[mp_no].bybootVer = presp->bootversion;
				pNodeInfo->vaildflag[mp_no] |= BIT4;
				break;
			case 0x05:
				memcpy(pNodeInfo->tNodeArry[mp_no].szChip,(uint8*)&presp->chipfactory,2);
				pNodeInfo->vaildflag[mp_no] |= BIT5;
				break;
			case 0x06:
				pNodeInfo->tNodeArry[mp_no].bySVerTime_M[2] = LLBYTE(presp->module_fireware_time);
				pNodeInfo->tNodeArry[mp_no].bySVerTime_M[1] = LHBYTE(presp->module_fireware_time);
				pNodeInfo->tNodeArry[mp_no].bySVerTime_M[0] = HLBYTE(presp->module_fireware_time);
				pNodeInfo->vaildflag[mp_no] |= BIT6;
				break;
			case 0x08:
				memcpy(pNodeInfo->tNodeArry[mp_no].byMainAddr_M,presp->module_init_addr,6);
				pNodeInfo->vaildflag[mp_no] |= BIT7;
				break;
			case 0x09:
				memcpy(pNodeInfo->tNodeArry[mp_no].byHVer_M,(uint8*)&presp->module_hard_ver,2);
				InvertBuf(2,pNodeInfo->tNodeArry[mp_no].byHVer_M);
				pNodeInfo->vaildflag[mp_no] |= BIT8;
				break;
			case 0x0A:
                pNodeInfo->tNodeArry[mp_no].byHVerTime_M[2] = LLBYTE(presp->module_hard_time);
				pNodeInfo->tNodeArry[mp_no].byHVerTime_M[1] = LHBYTE(presp->module_hard_time);
				pNodeInfo->tNodeArry[mp_no].byHVerTime_M[0] = HLBYTE(presp->module_hard_time);
				pNodeInfo->vaildflag[mp_no] |= BIT9;
				break;
			case 0x0B:
				memcpy(pNodeInfo->tNodeArry[mp_no].bySVer_C,(uint8*)&presp->chip_soft_ver,2);
				InvertBuf(2,pNodeInfo->tNodeArry[mp_no].bySVer_C);
				pNodeInfo->vaildflag[mp_no] |= BIT10;
				break;
			case 0x0C:
                pNodeInfo->tNodeArry[mp_no].bySVerTime_C[2] = LLBYTE(presp->chip_soft_time);
				pNodeInfo->tNodeArry[mp_no].bySVerTime_C[1] = LHBYTE(presp->chip_soft_time);
				pNodeInfo->tNodeArry[mp_no].bySVerTime_C[0] = HLBYTE(presp->chip_soft_time);
				pNodeInfo->vaildflag[mp_no] |= BIT11;
				break;
			case 0x0D:
				memcpy(pNodeInfo->tNodeArry[mp_no].byHVer_C,(uint8*)&presp->chip_hard_ver,2);
				InvertBuf(2,pNodeInfo->tNodeArry[mp_no].byHVer_C);
				pNodeInfo->vaildflag[mp_no] |= BIT12;
				break;
			case 0x0E:
                pNodeInfo->tNodeArry[mp_no].byHVerTime_C[2] = LLBYTE(presp->chip_hard_time);
				pNodeInfo->tNodeArry[mp_no].byHVerTime_C[1] = LHBYTE(presp->chip_hard_time);
				pNodeInfo->tNodeArry[mp_no].byHVerTime_C[0] = HLBYTE(presp->chip_hard_time);
				pNodeInfo->vaildflag[mp_no] |= BIT13;
				break;
			case 0x0F:
				memcpy(pNodeInfo->tNodeArry[mp_no].byYVer,(uint8*)&presp->app_ver,2);
				InvertBuf(2,pNodeInfo->tNodeArry[mp_no].byYVer);
				pNodeInfo->vaildflag[mp_no] |= BIT14;
				break;
			case 0x10:
				InvertBuf(32,(uint8*)presp->asset_no);
				if(pNodeInfo->vaildflag[mp_no] & BIT1)
				{
					if( memcmp(pNodeInfo->tNodeArry[mp_no].szAssetCode,presp->asset_no,32) != 0 )
					{
						pNodeInfo->changflag[mp_no>>3] |= (1<<(mp_no&0x07));
					}
				}
				memcpy(pNodeInfo->tNodeArry[mp_no].szAssetCode,presp->asset_no,32);
				pNodeInfo->vaildflag[mp_no] |= BIT1;
				break;
			default:
				break;
			}
		}
	}
}

BOOL bGetNodePhaseInfo(uint16 wNo,uint8 *pData)
{//获取相位信息
	TPhaseInfoCtrl *pPhaseInfo = pGetPhaseInfoCtrl();
	uint8 TmpAddr[6]={0};
	uint16 i;
	
	CHECKPTR(pPhaseInfo,FALSE);
	csg_mp_info(wNo,&TmpAddr[0],NULL,NULL);
	InvertBuf(6,TmpAddr);
	if (wNo == 0)
	{
		pData[0] = 0x07;
		pData[1] = 0x80;
		pData[2] = 0;
		pData[3] = 0;
		return TRUE;
	}
	for(i=0;i<pPhaseInfo->nodeNum;i++)
	{
		if(memcmp(TmpAddr,pPhaseInfo->phaseArray[i].nodeAddr,6) == 0)
		{
			pData[0] = pPhaseInfo->phaseArray[i].nodePhase[0];
			pData[1] = pPhaseInfo->phaseArray[i].nodePhase[1];
			pData[2] = 0;
			pData[3] = 0;
			return TRUE;
		}
	}
	return FALSE;
}

void UpdatePwrInfo(PWROFF_T *pPwr,FRAME_UP_T *pFrm)
{//更新停电上报信息
	uint8 max_size;
	uint8 wptr;

	if(NULL != pPwr)
	{
		max_size = ArraySize(_PwrEventInfo.pwr_array);
		wptr = _PwrEventInfo.pwr_wptr;
		memcpy(&_PwrEventInfo.pwr_array[wptr%max_size],pPwr,sizeof(PWROFF_T));
		_PwrEventInfo.pwr_wptr++;
	}
	if(NULL != pFrm)
	{
		max_size = ArraySize(_PwrEventInfo.frm_array);
		wptr = _PwrEventInfo.frm_wptr;
		memcpy(&_PwrEventInfo.frm_array[wptr%max_size],pFrm,sizeof(FRAME_UP_T));
		_PwrEventInfo.frm_wptr++;
	}
}

static void _check_PwrInfo(void)
{//定时检索，生成事件
	uint8 wptr = _PwrEventInfo.pwr_wptr;
	uint8 rptr;
	uint8 max_size = ArraySize(_PwrEventInfo.pwr_array);
	PWROFF_T *pwr=NULL;
	
    if( !sys_IsMeterPwrRptEnable() )
	{
		_PwrEventInfo.pwr_rptr = _PwrEventInfo.pwr_wptr = 0;
		_PwrEventInfo.frm_rptr = _PwrEventInfo.frm_wptr = 0;
		return ;
	}
	while(_PwrEventInfo.pwr_rptr != wptr)
	{
		rptr = _PwrEventInfo.pwr_rptr%max_size;
		pwr = &_PwrEventInfo.pwr_array[rptr];
		mpCSGWriteAlmARD2(pwr->meter_no,pwr->event_type,pwr->occur_time,1);
		_PwrEventInfo.pwr_rptr++;
	}
}

static void _check_PhaseInfo(void)
{//生成逆相序事件
	TMPSData *p=gMPSData;
	TPhaseInfoCtrl *pPhaseInfo = pGetPhaseInfoCtrl();
	uint16 mpno=0;
	uint16 i,j,size=sizeof(pPhaseInfo->changflag);

	for(i=0; i<size; i++)
	{
		if(pPhaseInfo->changflag[i] == 0)
			continue;
		for(j=0; j<8; j++)
		{
			if(pPhaseInfo->changflag[i] & (1<<j))
			{
				pPhaseInfo->changflag[i] &= ~(1<<j);
				mpno = (uint16)(i*8 + j);

				if(p->abyPhaseErr[mpno/8] |= (1<<(mpno&0x07)))
					mpCSGWriteAlmARD2(mpno,3,GetSec(),1);			//逆相序发生
				else
					mpCSGWriteAlmARD2(mpno,3,GetSec(),0);			//逆相序恢复
			}
		}
	}
}

static void _check_AssetInfo(void)
{//在资产编码变化时产生模块更换事件
	TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
	uint16 mpno=0;
	uint16 i,j,size=sizeof(pNodeInfo->changflag);

	for(i=0; i<size; i++)
	{
		if(pNodeInfo->changflag[i] == 0)
			continue;
		for(j=0; j<8; j++)
		{
			if(pNodeInfo->changflag[i] & (1<<j))
			{
				pNodeInfo->changflag[i] &= ~(1<<j);
				mpno = (uint16)(i*8 + j);
				mpCSGWriteAlmARD36(mpno,0x58,pNodeInfo->tNodeArry[mpno].byMainAddr_M);
			}
		}
	}
}

void InitCCOInfo(void)
{//清除深化应用相关信息（待完善）
	clear_search_meter_info();
	clear_asset_info(TRUE);
	clear_AreaIda_info();
	
	PhaseDataCtrl.nodeNum = 0;
	memset(PhaseDataCtrl.changflag,0,sizeof(PhaseDataCtrl.changflag));
}

///////////////////////////////////////////////////////////////
//	参数说明 : [IN] psaddr 源地址
//             [IN] pdaddr 目的地址
//             [IN] pdata  数据
//             [IN] datalen 数据长度
///////////////////////////////////////////////////////////////
static BOOL _router_e8020201_add_task(uint8 *psaddr,uint8 *pdaddr,uint8 *pdata,uint16 datalen)
{//添加任务（透传方式）
	uint8 frame_buff[80] = {0};
	uint16 frame_len = 0;
	CLL_PROXYFRAME_T proxy;

	frame_len = MakeRouterFrame(0x02,0xE8020201,pdata,datalen,psaddr,pdaddr,frame_buff);
	SET_CLL_ProxyFrame_T(&proxy,0,0x1F,3,frame_len,frame_buff);
	SET_CLL_AddPortParam_T(&proxy,9600,8,'E',1,500,3000);
	return cllMeter_ProxyFrame(&proxy,NULL,NULL,0);
}

static BOOL _router_e8020208_start_task(void)
{//启动任务（透传方式）
	uint16 frame_len = 0;
	uint8 frame_buff[80] = {0};
	CLL_PROXYFRAME_T proxy;

	frame_len = MakeRouterFrame(0x02,0xE8020208,NULL,0,NULL,NULL,frame_buff);
	SET_CLL_ProxyFrame_T(&proxy,0,0x1F,3,frame_len,frame_buff);
	SET_CLL_AddPortParam_T(&proxy,9600,8,'E',1,500,3000);
	return cllMeter_ProxyFrame(&proxy,NULL,NULL,0);
}

static BOOL _router_e8020209_stop_task(void)
{//暂停任务（透传方式）
	uint16 frame_len = 0;
	uint8 frame_buff[80] = {0};
	CLL_PROXYFRAME_T proxy;
	
	frame_len = MakeRouterFrame(0x02,0xE8020209,NULL,0,NULL,NULL,frame_buff);
	SET_CLL_ProxyFrame_T(&proxy,0,0x1F,3,frame_len,frame_buff);
	SET_CLL_AddPortParam_T(&proxy,9600,8,'E',1,500,3000);
	return cllMeter_ProxyFrame(&proxy,NULL,NULL,0);
}

BOOL router_setParam(uint8 afn,uint32 dataId,uint8 *buf,uint8 len)
{//设置路由参数，收到确认应答才返回成功
	uint16 frame_len = 0,rx_len = 0;
	uint8 frame_buff[256] = {0};
	uint8 rx_buff[256] = {0};
	uint8 *pFrame;
	CLL_PROXYFRAME_T proxy;
	CLL_PROXYFRAME_RESP_T *pResp = (CLL_PROXYFRAME_RESP_T *)rx_buff;
	TRxFm_Head_CSG *pHead;
	TRxFm_Data_CSG *pData;

	frame_len = MakeRouterFrame(afn,dataId,buf,len,NULL,NULL,frame_buff);
	SET_CLL_ProxyFrame_T(&proxy,0,0x1F,3,frame_len,frame_buff);
	SET_CLL_AddPortParam_T(&proxy,9600,8,'E',1,500,3000);
	if(!cllMeter_ProxyFrame(&proxy,rx_buff,&rx_len,sizeof(rx_buff)))
		return FALSE;

	pFrame = pResp->databuff;
	frame_len = pResp->datalen;
	if((module_CheckFrame(pFrame,frame_len,sizeof(rx_buff)-(uint16)(pFrame-rx_buff)+1)&FM_SHIELD) != FM_OK)
		return FALSE;
	pHead = (TRxFm_Head_CSG *)pFrame;
	pData = (TRxFm_Data_CSG *)(pHead+1);
	if(pHead->byCtrl&BIT5)
		pData = (TRxFm_Data_CSG *)((uint8 *)pData+sizeof(Data_Addr_CSG));

	return pData->byAFN == AFN00 && pData->dwDI == 0xE8010001;
}

BOOL router_readParam(uint8 afn,uint32 dataId,uint8 *buf,uint16 len)
{//读取路由参数
	uint8 frame_buff[32] = {0};
	uint8 rx_buff[256] = {0};
	uint8 *pFrame;
	uint16 frame_len = 0,rx_len = 0,data_len;
	CLL_PROXYFRAME_T proxy;
	CLL_PROXYFRAME_RESP_T *pResp = (CLL_PROXYFRAME_RESP_T *)rx_buff;
	TRxFm_Head_CSG *pHead;
	TRxFm_Data_CSG *pData;

	//透传方式组帧读取路由参数
	frame_len = MakeRouterFrame(afn,dataId,NULL,0,NULL,NULL,frame_buff);
	SET_CLL_ProxyFrame_T(&proxy,0,0x1F,3,frame_len,frame_buff);
	SET_CLL_AddPortParam_T(&proxy,9600,8,'E',1,500,3000);
	if(!cllMeter_ProxyFrame(&proxy,rx_buff,&rx_len,sizeof(rx_buff)))
		return FALSE;

	//判断帧格式
	frame_len = pResp->datalen;
	pFrame = pResp->databuff;
	if((module_CheckFrame(pFrame,frame_len,sizeof(rx_buff)-(uint16)(pFrame-rx_buff)+1)&FM_SHIELD) != FM_OK)
		return FALSE;
	pHead = (TRxFm_Head_CSG *)pFrame;
	frame_len = pHead->wLen;

	pData = (TRxFm_Data_CSG *)(pHead+1);
	if(pHead->byCtrl&BIT5)
    	pData = (TRxFm_Data_CSG *)((uint8 *)pData+sizeof(Data_Addr_CSG));
	//计算数据长度
	if((pData->byAFN != afn)||(pData->dwDI != dataId))
		return FALSE;
	data_len = frame_len-(uint16)((uint8 *)(pData+1)-pFrame)-sizeof(TRxFm_Tail_CSG);
	if(data_len < len)
		return FALSE;
	memcpy(buf,(uint8 *)(pData+1),len);
	return TRUE;
}

BOOL cco_loaddata_enable(void)
{//使能模块负荷曲线采集
	uint8 dest_addr[6] = {0x99,0x99,0x99,0x99,0x99,0x99};
	uint8 conf_buff[9] = {0x07,0x00,0x40,0x10,0x00,0x03,0x02,0x01,0x0F};
	uint8 souc_addr[6] = {0};

	sys_TerminalAddrReadEx(souc_addr,TRUE);
	_router_e8020201_add_task(souc_addr,dest_addr,conf_buff,sizeof(conf_buff));
	os_Sleep(200);
	_router_e8020208_start_task();
	return TRUE;
}

BOOL cco_precisetime_enable(uint8 *pFrame,uint16 datalen,TTime *tTime)
{//开启精准校时
	uint8 souc_addr[6] = {0};
	uint8 dest_addr[6] = {0x99,0x99,0x99,0x99,0x99,0x99};
	uint8 conf_buff[256] = {0};
	if(datalen > 200)
		return FALSE;
	_router_e8020209_stop_task();
	os_Sleep(100);
	conf_buff[0] = 0x01;//任务ID
	conf_buff[1] = 0x00;
	conf_buff[2] = 0x40;//任务模式字
	conf_buff[3] = 0x3C;
	conf_buff[4] = 0x00;
	conf_buff[5] = (uint8)(datalen+1);
	conf_buff[6] = 0x01;//精确对时业务代码
	memcpy(&conf_buff[7],pFrame,datalen);
	sys_TerminalAddrReadEx(souc_addr,TRUE);
	_router_e8020201_add_task(souc_addr,dest_addr,conf_buff,(uint16)(datalen+7));
	os_Sleep(100);
	_router_e8020208_start_task();
	{
		//TODO
		mpCSGWriteERD13(0x19,0,Time2Sec(tTime));
	}
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : ondeal_CSGRouterCtrl
//	函数功能 : 路由功能控制处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年3月15日
//	返 回 值 :
//	参数说明 : mNo-测量点 dataid -数据标识 pData-规约数据
///////////////////////////////////////////////////////////////
BOOL ondeal_CSGRouterCtrl(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
uint8 llid = LLBYTE(dataid);
TVars *pVar = &gVars;
TTime tTime;

    switch(llid)
	{
	case 0: //户变关系识别
        if(pData[0] == 0)
		{//关闭
			if(pVar->deepenapp.ida_sta)
			{
				pVar->deepenapp.ida_sta = 0;
				clldnlink_ActIda(0,0,NULL,0);
				UpdateIdaStatus(0,0,1);
			}
		}
		else
		{//开启
			if(pVar->deepenapp.ida_sta == 0)
			{
				pVar->deepenapp.ida_paraset = 1;
				pVar->deepenapp.ida_lasttime= 0;
			}
			clear_AreaIda_info();
		}
		break;
	case 1: //相位识别
		if(pData[0])
		{//开启
			if(pVar->deepenapp.phase_sta == 0)
			{
				pVar->deepenapp.phase_paraset = 1;
				pVar->deepenapp.phase_lasttime= 0;
			}
		}
		break;
	case 2: //定时搜表

		break;
	case 3: //手动搜表
		if(pData[0])
		{
			if(pVar->deepenapp.search_sta == 0)
			{
				GetTime(&tTime);
				pVar->deepenapp.search_sta = 1;
				pVar->deepenapp.search_duration = pData[1];
				pVar->deepenapp.search_stime = (uint32)(tTime.Hour*60 + tTime.Min);
				clldnlink_SearchMeter(1,NULL,0);
				clear_search_meter_info();
			}
		}
		else
		{
			pVar->deepenapp.search_sta = 0;
			clldnlink_SearchMeter(0,NULL,0);
			os_Sleep(200);
			clldnlink_RedundantNode(NULL,0);//为了通过广东WS互换性台体
		}
		break;
	case 4: //拓扑识别

		break;
	case 7: //终端采集模块负荷曲线
		if(pData[0])
		{
			cco_loaddata_enable();
		}
		break;
	case 0x0A: //资产管理
		if(pData[0])
		{
			pVar->deepenapp.asset_paraset = 1;
			pVar->deepenapp.asset_lasttime= 0;
		}
		break;
	}
	return TRUE;
}

void ondeal_cco_event(uint16 datalen,uint8 *pBuf)
{//处理CCO上报事件
	uint16 i,mp_no;
	uint8 mp_type,mp_num;
	uint8 pwr_type;
	uint8 *pdata = NULL;
	uint8 mp_addr[6] = {0};
	uint8 byDataLen = 0, byErr = 0;
	uint32 dwRc, dwOffset,dwDI;
	PWROFF_T pwr_t;

	if(datalen < 8)
		return;
    if((pBuf[0] == 0x81)||(pBuf[0] == 0x82))
	{//停复电处理
		pwr_type = 0x33 + (pBuf[0] - 0x81);

		mp_num = (datalen - 1) / 7;
		pdata = &pBuf[1];
		for (i = 0; i < mp_num; i++)
		{
			mp_type = pdata[0];
			memcpy(mp_addr, &pdata[1], 6);
			if (mp_type == 0)
			{//电表
				if (csg_MPAddr2No(mp_addr, &mp_no))
				{
					pwr_t.event_type = pwr_type;
					pwr_t.meter_type = mp_type;
					pwr_t.occur_time = GetSec();
					pwr_t.meter_no = mp_no;
					UpdatePwrInfo(&pwr_t, NULL);
				}
			}
			pdata += 7;
		}
	}
	else
	{//04001501处理
		dwRc = Search645_07Frame(FALSE, TRUE, pBuf, (uint32)datalen, &dwOffset);
		if ((dwRc & FM_SHIELD) == FM_OK)
		{
			pBuf += dwOffset;

			memcpy(mp_addr, &pBuf[1], 6);

			byDataLen = MDlt645_07_RxDeal(pBuf, &dwDI, &byErr);
			if ((byErr == 0) && (dwDI == 0x04001501))
			{
#ifdef FUNC_TWOWAY_INTERACTION
				if (csg_MPAddr2No(mp_addr, &mp_no))
				{
					WriteMPUpStatus(mp_no, &pBuf[14], byDataLen);
				}
#endif
			}
		}
	}
}

void ondeal_search_finish(void)
{//从节点注册结束
    TVars *pVar=&gVars;

	if(pVar->deepenapp.search_sta)
		pVar->deepenapp.search_finish = 1;
}

void ondeal_deepen_application(uint32 funId,uint32 arg1,HPARA hData)
{//处理深化应用数据
	switch(funId)
	{
	case DNC_FID_RPT_IDA_RES: //台区识别结果
	case DNC_FID_RPT_IDA_UNRES:
		{
			DNC_GETIDARESULT_RESP_T *p = (DNC_GETIDARESULT_RESP_T*)hData;
			UpdateIdaResult((uint8)arg1,p);
		}
		break;
	case DNC_FID_GET_IDA_STA: //台区识别状态
		{
			DNC_IDASTA_T *p = (DNC_IDASTA_T*)hData;
			UpdateIdaStatus(p->state,p->remain_time,1);
		}
		break;
	case DNC_FID_RPT_REDUNDANT: //上报多余从节点信息
		{
			DNC_IDARESULT_T *p = (DNC_IDARESULT_T*)hData;
			InvertBuf(6,p->addr);
			InvertBuf(6,p->main_addr);
			WriteSearchRedundantMeter(&p->addr[0],&p->main_addr[0],p->result,(uint8)arg1);
		}
		break;
	case DNC_FID_RPT_ALLNODELINE: //上报相位信息
		{
			DNC_LINEINFO_T *p = (DNC_LINEINFO_T*)hData;
			UpdatePhaseInfo(&p->addr[0],p->line);
		}
		break;
	case DNC_FID_GET_ASSET: //资产信息
		{
			DNC_GETASSET_RESP_T *p = (DNC_GETASSET_RESP_T*)hData;
			uint16 mp_no = 0;
			if(csg_MPAddr2No(p->addr,&mp_no))
				UpdateAssetInfo(mp_no,arg1,p);
			else
			{
				uint8 term_addr[6] = {0};
				sys_TerminalAddrReadEx(term_addr,TRUE);
				if(memcmp(term_addr,p->addr,6) == 0)
					UpdateAssetInfo(0,arg1,p);
			}
		}
		break;
	default:
		break;
	}
}

#ifdef FUNC_MINUTE_CJ

BOOL IsMinuteDataInCache(uint16 mpno,uint32 frztime,uint32 dataId)
{//在内存中是否存在对应的0612分钟曲线数据
	MINUTE_BLOCK_T *pblock = NULL;
	uint16 i;
	
	if(HIWORD(dataId) != 0x0612)
		return FALSE;
	for(i=0; i<MAX_MINUTE_DATA_NUM; i++)
	{
		pblock = &minuteData[i];
		if((pblock->frztime == frztime) && (pblock->mpno == mpno))
			return TRUE;
	}
	return FALSE;
}
uint16 _GetMinuteNumofFrztime(uint32 frztime)
{//在内存中查询指定冻结时标数据数量
	MINUTE_BLOCK_T *pblock = NULL;
	uint16 i,j=0;

	for(i=0; i<MAX_MINUTE_DATA_NUM; i++)
	{
		pblock = &minuteData[i];
		if(pblock->frztime == frztime)
			j++;
	}
	return j;
}
//简易锁
static uint16 _pv_minute_saveindex = MAX_MINUTE_DATA_NUM;

static void _lock_minute_save(uint16 saveIndex)
{
	uint32 tickout = 0;
	
	while( _pv_minute_saveindex == saveIndex )
	{
		os_Sleep(10);
		if(++tickout > 100)
		{
			app_Trace("_lock_minute err %d !!!",saveIndex);
			break;
		}
	}
	_pv_minute_saveindex = saveIndex;
}

static void _unlock_minute_save()
{
	_pv_minute_saveindex = MAX_MINUTE_DATA_NUM;
}

static uint16 _GetMinuteSaveIndex(uint16 mpno,uint32 frztime)
{//获取存储位置
	MINUTE_BLOCK_T *pblock = NULL;
	uint16 first_null_index = 0xFFFF;
	uint16 first_idle_index = 0xFFFF;
    uint16 first_old__index = 0xFFFF;
    uint16 i;
	
	for(i=0; i<MAX_MINUTE_DATA_NUM; i++)
	{
		pblock = &minuteData[i];
		if((pblock->frztime == frztime) && (pblock->mpno == mpno))
			return i;
		if((pblock->frztime == 0) && (pblock->mpno == 0))
		{//空
			if(first_null_index > MAX_MINUTE_DATA_NUM)
				first_null_index = i;
		}
		else if(pblock->saveflag == 0)
		{//数据已写入数据库
			if(first_idle_index > MAX_MINUTE_DATA_NUM)
				first_idle_index = i;
			else
			{
				if(pblock->frztime < minuteData[first_idle_index].frztime)
					first_idle_index = i;
			}
		}
		else
		{
			if(first_old__index > MAX_MINUTE_DATA_NUM)
				first_old__index = i;
			else
			{
				if(pblock->frztime < minuteData[first_old__index].frztime)
					first_old__index = i;
			}
		}
	}
	if(first_null_index < MAX_MINUTE_DATA_NUM)
	{
		return first_null_index;
	}
	if(first_idle_index < MAX_MINUTE_DATA_NUM)
	{
		return first_idle_index;
	}
	if(first_old__index < MAX_MINUTE_DATA_NUM)
	{
		return first_old__index;
	}
	return 0;
}

///////////////////////////////////////////////////////////////
//	函数功能 : 写测量点分钟数据
//	参数说明 : [IN] mp_no 测量点
//           : [IN] frztime 数据冻结时间
//           : [IN] curvetype 01-08
//           : [IN] datano 数据下标
///////////////////////////////////////////////////////////////
static void _WriteMinuteData(uint16 mpno,uint32 frztime,uint8 curvetype,uint8 datano,uint32 dwdata)
{
	MINUTE_BLOCK_T *pblock = NULL;
	uint16 index = _GetMinuteSaveIndex(mpno,frztime);

	 _lock_minute_save(index);

	pblock = &minuteData[index];

	if((pblock->frztime != frztime) || (pblock->mpno != mpno))
	{
		memset((uint8*)pblock,0,sizeof(MINUTE_BLOCK_T));
	}
	pblock->frztime = frztime;
	pblock->mpno = mpno;
	switch(curvetype)
	{
	case 1:
		if(datano < 3)
		{
			pblock->voldata_01[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	case 2:
		if(datano < 3)
		{
			pblock->curdata_02[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	case 3:
		if(datano < 4)
		{
			pblock->pwrdata_03[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	case 4:
		if(datano < 4)
		{
			pblock->pwrdata_04[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	case 5:
		if(datano < 4)
		{
			pblock->facdata_05[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	case 6:
		if(datano < 4)
		{
			pblock->enydata_06[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	case 7:
		if(datano < 4)
		{
			pblock->phydata_07[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	case 8:
		if(datano < 2)
		{
			pblock->xlldata_08[datano] = dwdata;
			pblock->validflag[curvetype] |= (1<<datano);
			pblock->saveflag |= (1<<curvetype);
		}
		break;
	}
	_unlock_minute_save();
}

uint16 getMinuteData(uint16 mpno,uint32 frztime,uint8 curvetype,uint8 *pOutBuf)
{//读取分钟数据（输出为698自描述格式）
	MINUTE_BLOCK_T *pblock = NULL;
	uint16 index = _GetMinuteSaveIndex(mpno,frztime);
	uint8 *pData = pOutBuf;
	uint8 i;
	uint16 dataLen = 0;
	
	if(mpno >= CSG_MAX_MP_NUM)
		return 0;
	pblock = &minuteData[index];
    if((pblock->frztime != frztime) || (pblock->mpno != mpno))
	{
		return 0;
	}
	switch(curvetype)
	{
	case 1:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 3;
		for(i=0;i<3;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				pData[dataLen++] = dt_long_unsigned;
				dataLen	+= gdw698Buf_long_unsigned(&pData[dataLen],(uint16*)&pblock->voldata_01[i],TD21);
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	case 2:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 3;
		for(i=0;i<3;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				pData[dataLen++] = dt_double_long;
				dataLen	+= gdw698Buf_double_long(&pData[dataLen],(int32*)&pblock->curdata_02[i],TD21);
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	case 3:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 4;
		for(i=0;i<4;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				pData[dataLen++] = dt_double_long;
				dataLen	+= gdw698Buf_double_long(&pData[dataLen],(int32*)&pblock->pwrdata_03[i],TD21);
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	case 4:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 4;
		for(i=0;i<4;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				pData[dataLen++] = dt_double_long;
				dataLen	+= gdw698Buf_double_long(&pData[dataLen],(int32*)&pblock->pwrdata_04[i],TD21);
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	case 5:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 4;
		for(i=0;i<4;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				pData[dataLen++] = dt_long;
				dataLen	+= gdw698Buf_long(&pData[dataLen],(short*)&pblock->facdata_05[i],TD21);
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	case 6:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 4;
		for(i=0;i<4;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				if(i < 2)
				{
					pData[dataLen++] = dt_double_long_unsigned;
					dataLen	+= gdw698Buf_double_long_unsigned(&pData[dataLen],&pblock->enydata_06[i],TD21);
				}
				else
				{
					pData[dataLen++] = dt_double_long;
					dataLen	+= gdw698Buf_double_long(&pData[dataLen],(int32*)&pblock->enydata_06[i],TD21);
				}
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	case 7:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 4;
		for(i=0;i<4;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				pData[dataLen++] = dt_double_long_unsigned;
				dataLen	+= gdw698Buf_double_long_unsigned(&pData[dataLen],&pblock->phydata_07[i],TD21);
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	case 8:
		pData[dataLen++] = dt_array;
		pData[dataLen++] = 2;
		for(i=0;i<2;i++)
		{
			if(pblock->validflag[curvetype] & (1<<i))
			{
				pData[dataLen++] = dt_double_long;
				dataLen	+= gdw698Buf_double_long(&pData[dataLen],(int32*)&pblock->xlldata_08[i],TD21);
			}
			else
				pData[dataLen++] = dt_null;
		}
		break;
	}
	return dataLen;
}

static void _check_minutedata(void)
{//检查分钟数据，写入数据库
	MINUTE_BLOCK_T *pblock = NULL;
	CSG_METER_T *p_mp = NULL;
	DBC_INSERTRECORD_T dbIns[48];
	uint8 Buff[1024]={0};
	uint8 i,num=0,WrNum=0;
	uint16 len=0,tmp_len=0;
	uint16 no;
	uint32 dataId;
	static uint16 last_minute_no = 0;

	for(no=last_minute_no; no<MAX_MINUTE_DATA_NUM; no++)
	{
		pblock = &minuteData[no];
		if(pblock->frztime == 0)
			continue;
		if(pblock->mpno >= CSG_MAX_MP_NUM)
			continue;
		if(pblock->saveflag == 0)
			continue;
		_lock_minute_save(no);
		p_mp = pGetMeter(pblock->mpno);
		for(i=1; i<=8; i++)
		{//8个数据项
			if(pblock->saveflag & (1<<i))
			{
				pblock->saveflag &= ~(1<<i);
				if(pblock->validflag[i] == 0)
					continue;
				dataId  = (uint32)(0x061200FF + i*0x100);
				tmp_len = getMinuteData(pblock->mpno,pblock->frztime,i,&Buff[len]);
				SET_DBC_InsertRecord_T(&dbIns[num],pblock->mpno,0x0D,dataId,pblock->frztime*60,p_mp->cfg.basic.addr.szaddr,tmp_len,&Buff[len]);
				len += tmp_len;
				num ++;
				
				if((len > 950) || (num >= 48))
				{//触发，写一次数据库
					dataCenter_mult_InsertRecord(&dbIns[0],num,NULL,0);
					len = 0;
					num = 0;
					memset(Buff,0,sizeof(Buff));
					WrNum++;
					if(WrNum >= 8)
					{//写8次后退出，等待下次		
						last_minute_no = no;
						_unlock_minute_save();
						//app_Trace("-----------chk minute data no %d ------------",last_minute_no);
						return;
					}
				}
			}
		}
		_unlock_minute_save();
	}
	if(len && num)
	{
		dataCenter_mult_InsertRecord(&dbIns[0],num,NULL,0);
	}
	last_minute_no = no;
	if(last_minute_no >= MAX_MINUTE_DATA_NUM)
	{
		last_minute_no = 0;
	}
}

void ondeal_cco_minutedata(uint16 InLen,uint8 *pBuf)
{//处理CCO上报分钟数据
	uint16 i,j,mp_no;
	uint8 num,tmp_num;
	uint8 *pdata = pBuf;
	uint8 mp_addr[6] = {0};
	TTime ttime;
	uint8 item_num[8] = {3,3,4,4,4,4,4,2};
	uint8 item_len[8] = {2,3,3,3,2,4,4,3};
	uint8 tmp_len=0;
	uint8 idx=0,datano=0;
	uint32 dataId,frztime;
	uint16 wTmp;
	uint32 dwTmp;
	int32 nTmp;
	short sTmp;

	memcpy(mp_addr,pdata,6);
	if(!csg_MPAddr2No(mp_addr,&mp_no))
	{
		TraceHex("---minute data mp err",mp_addr,6);
		return;
	}
	pdata += 6;
	pdata += 1; //表类型
    ttime.Sec = 0;
	ttime.Min = Bcd2Bin(pdata[0]);
	ttime.Hour= Bcd2Bin(pdata[1]);
	ttime.Day = Bcd2Bin(pdata[2]);
	ttime.Mon = Bcd2Bin(pdata[3]);
	ttime.wYear= Bcd2Bin(pdata[4])+2000;
	if(!TimeIsValid(&ttime))
		return;
	pdata += 5;
	frztime = Time2Min(&ttime);
	pdata ++; //采集点数量
	pdata ++; //采集时间间隔
	num = pdata[0]; //数据项数量
	pdata ++;
	for(i=0; i<num; i++)
	{
		dataId = MDW(pdata[3],pdata[2],pdata[1],pdata[0]);
		if((dataId < 0x06120101) || (dataId > 0x061208FF))
			return;
		pdata += 4;
		idx = (uint8)(LHBYTE(dataId) - 1);
		if(LLBYTE(dataId) == 0xFF)
			tmp_len = item_num[idx] * item_len[idx];
		else
			tmp_len = item_len[idx];

		switch(LHBYTE(dataId))
		{
		case 1: //电压
			tmp_num = tmp_len/item_len[idx];
			for(j=0;j<tmp_num;j++)
			{
				wTmp	= MW(pdata[j*2+1],pdata[j*2]);
				if(IsBCD(wTmp))
				{
					wTmp	= (WBcd2Bin(wTmp));
					datano  = (LLBYTE(dataId) == 0xFF) ? j : (LLBYTE(dataId)-1);
					_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)wTmp);
				}
			}
			pdata += tmp_len;
			break;
		case 2: //电流
			tmp_num = tmp_len/item_len[idx];
			for(j=0;j<tmp_num;j++)
			{
				dwTmp	= MDW(0,(uint8)(pdata[j*3+2]&0x7f),pdata[j*3+1],pdata[j*3]);
				if(IsBCD(dwTmp))
				{
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pdata[j*3+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					datano  = (LLBYTE(dataId) == 0xFF) ? j : (LLBYTE(dataId)-1);
					_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)nTmp);
				}
			}
			pdata += tmp_len;
			break;
		case 3: //有功功率
		case 4: //无功功率
			tmp_num = tmp_len/item_len[idx];
			for(j=0;j<tmp_num;j++)
			{
				dwTmp	= MDW(0,(uint8)(pdata[3*j+2]&0x7f),pdata[3*j+1],pdata[3*j]);
				if(IsBCD(dwTmp))
				{
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pdata[3*j+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					datano  = (LLBYTE(dataId) == 0xFF) ? j : (LLBYTE(dataId));
					_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)nTmp);
				}
			}
			pdata += tmp_len;
			break;
		case 5: //功率因数
			tmp_num = tmp_len/item_len[idx];
			for(j=0;j<tmp_num;j++)
			{
				wTmp = MW((uint8)(pdata[2*j+1]&0x7f),pdata[2*j]);
				if(IsBCD(wTmp))
				{
					sTmp = (short)WBcd2Bin(wTmp);
					if((pdata[2*j+1]&0x80)==0x80)
					{
						sTmp = 0-sTmp;
					}
					datano  = (LLBYTE(dataId) == 0xFF) ? j : (LLBYTE(dataId));
					_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)sTmp);
				}
			}
			pdata += tmp_len;
			break;
		case 6: //电能
			tmp_num = tmp_len/item_len[idx];
			if(LLBYTE(dataId) == 0xFF)
			{
				for(j=0;j<tmp_num;j++)
				{
					if(j < 2)
						dwTmp	= MDW(pdata[4*j+3],pdata[4*j+2],pdata[4*j+1],pdata[4*j]);
					else
						dwTmp	= MDW(pdata[4*j+3]&0x7f,pdata[4*j+2],pdata[4*j+1],pdata[4*j]);
					if(IsBCD(dwTmp))
					{
						if(j < 2)
						{
							dwTmp = DWBcd2Bin(dwTmp);
							datano = (uint8)j;
							_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)dwTmp);
						}
						else
						{
							nTmp = (int32)DWBcd2Bin(dwTmp);
							if((pdata[4*j+3]&0x80)==0x80)
							{
								nTmp = 0-nTmp;
							}
							datano = (uint8)j;
							_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)nTmp);
						}
					}
				}
			}
			else
			{
				if(LLBYTE(dataId) <= 2)
					dwTmp	= MDW(pdata[3],pdata[2],pdata[1],pdata[0]);
				else
					dwTmp	= MDW(pdata[3]&0x7f,pdata[2],pdata[1],pdata[0]);
				if(IsBCD(dwTmp))
				{
					if(LLBYTE(dataId) <= 2)
					{
						dwTmp = DWBcd2Bin(dwTmp);
						datano = (uint8)(LLBYTE(dataId)-1);
						_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)dwTmp);
					}
					else
					{
						nTmp = (int32)DWBcd2Bin(dwTmp);
						if((pdata[3]&0x80)==0x80)
						{
							nTmp = 0-nTmp;
						}
						datano = (uint8)(LLBYTE(dataId)-1);
						_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)nTmp);
					}
				}
			}
			pdata += tmp_len;
			break;
		case 7: //象限电能
			tmp_num = tmp_len/item_len[idx];
			for(j=0;j<tmp_num;j++)
			{
				dwTmp	= MDW(pdata[4*j+3],pdata[4*j+2],pdata[4*j+1],pdata[4*j]);
				if(IsBCD(dwTmp))
				{
					dwTmp = DWBcd2Bin(dwTmp);
					datano  = (LLBYTE(dataId) == 0xFF) ? j : (LLBYTE(dataId)-1);
					_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)dwTmp);
				}
			}
			pdata += tmp_len;
			break;
		case 8: //需量
			tmp_num = tmp_len/item_len[idx];
			for(j=0;j<tmp_num;j++)
			{
				dwTmp	= MDW(0,(uint8)(pdata[3*j+2]&0x7f),pdata[3*j+1],pdata[3*j]);
				if(IsBCD(dwTmp))
				{
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pdata[3*j+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					datano  = (LLBYTE(dataId) == 0xFF) ? j : (LLBYTE(dataId)-1);
					_WriteMinuteData(mp_no,frztime,LHBYTE(dataId),datano,(uint32)dwTmp);
				}
			}
			pdata += tmp_len;
			break;
		}
	}
}

void ondeal_cco_minutefinish(void) 
{//本周期主动上报结束
	CycleData_t last_data;
	TTime tTime;
	uint32 dwEndTime,dwFrzTime;
	uint16 valid_points,total_points;
	uint16 cycle_duration_sec,avg_time_sec;
	uint8 type = 1;//任务周期类型

	GetTime(&tTime);
	dwFrzTime = Time2Min(&tTime);
	dwEndTime = Time2Sec(&tTime);
	total_points = GetMPNum(0,NULL);
	valid_points = _GetMinuteNumofFrztime(dwFrzTime);
	if (valid_points == 0)
		return;
	cycle_duration_sec = (uint16)(dwEndTime%(60*type));
	avg_time_sec = (uint16)cycle_duration_sec*10/valid_points;

    last_data.timestamp = dwFrzTime*60;
    last_data.cycle_duration = cycle_duration_sec;
    last_data.avg_point_time = avg_time_sec;//x10传入
    last_data.total_points = total_points;
    last_data.valid_points = valid_points;

	_Save_MinCurv_Stats(dwFrzTime,&last_data);
}

static void _router_MinuteDataDaemon(void)
{//分钟数据
	TVars *pVar=&gVars;
	uint8 Buff[16]={0};
	uint32 dwTime = GetMin();
	
	if( sys_IsMinuteDataEnable() )
	{//开启了分钟数据功能
		if(pVar->deepenapp.minute_CCO == 0)
		{
			if((uint32)(dwTime - pVar->deepenapp.minute_lasttime) >= 1)
			{//每分钟检查一次
				if(pVar->deepenapp.minute_askcount < 30)
				{
					pVar->deepenapp.minute_askcount++;
					pVar->deepenapp.minute_lasttime = dwTime;
					if(clldnlink_GetMinColl(Buff,1))
					{
						if(Buff[0])
						{
							clldnlink_SetRepInterv(1,NULL,0);
							clldnlink_SetRepSwitch(1,NULL,0);
							pVar->deepenapp.minute_CCO = 1;
						}
						clldnlink_GetRepInterv(NULL,0);
						clldnlink_GetRepSwitch(NULL,0);		
					}
				}
				else
				{
					if((uint32)(dwTime - pVar->deepenapp.minute_lasttime) >= 600)
					{//超过10个小时，再次检查
						pVar->deepenapp.minute_askcount = 0;
						pVar->deepenapp.minute_lasttime = dwTime;
					}
				}
			}
		}
		else 
			_check_minutedata();
	}
	else
	{//关闭分钟数据
		if(pVar->deepenapp.minute_CCO == 1)
		{
			clldnlink_SetRepSwitch(0,NULL,0);
			clldnlink_GetRepSwitch(NULL,0);
			pVar->deepenapp.minute_CCO = 0;
		}
	}
}

#endif //FUNC_MINUTE_CJ

static void _router_SearchDaemon(void)
{//搜表
	TVars *pVar=&gVars;
	uint8 fun_valid = 0;
	uint8 fun_day,fun_hour,fun_min,fun_duration;
	uint32 dwtime,rdcycle;
	TTime ttime;

	GetTime(&ttime);
	if(pVar->deepenapp.search_sta == 0)
	{
		if(sys_CSGGetSearchPara(&fun_valid,&fun_day,&fun_hour,&fun_min,&fun_duration))
		{
			if(fun_valid)
			{
				if(((fun_day==0) || (fun_day==ttime.Day))
					&& (fun_hour==ttime.Hour)
					&& (fun_min==ttime.Min))
				{
					clldnlink_SearchMeter(1,NULL,0);
					pVar->deepenapp.search_stime = (uint32)(ttime.Hour*60 + ttime.Min);
					pVar->deepenapp.search_freshtime = pVar->deepenapp.search_stime;
					pVar->deepenapp.search_duration = fun_duration;
					pVar->deepenapp.search_sta = 1;
					pVar->deepenapp.search_finish = 0;
					clear_search_meter_info();
				}
			}
		}
	}
	else
	{
		dwtime = (uint32)(ttime.Hour*60 + ttime.Min);
		rdcycle = (GetMPNum(0,NULL) <= 2) ? 1 : 10;
		if((uint32)(dwtime - pVar->deepenapp.search_stime) > (uint32)(pVar->deepenapp.search_duration*60))
		{//超时后停止
			clldnlink_SearchMeter(0,NULL,0);
			pVar->deepenapp.search_sta = 0;
			check_unknown_meter();
		}
		else if((uint32)(dwtime - pVar->deepenapp.search_freshtime) >= rdcycle)
		{//按周期读取一下
			pVar->deepenapp.search_freshtime = dwtime;
			clldnlink_RedundantNode(NULL,0);
		}
		else if(pVar->deepenapp.search_finish == 1)
		{//注册结束-1
			pVar->deepenapp.search_freshtime = dwtime;
			clldnlink_RedundantNode(NULL,0); //结束前多读取一次，防止先收到注册结束，后收到上报的表地址
			pVar->deepenapp.search_finish++;
		}
		else if(pVar->deepenapp.search_finish > 1)
		{//注册结束-2
			clldnlink_SearchMeter(0,NULL,0);
			pVar->deepenapp.search_sta = 0;
			check_unknown_meter();
		}
	}
}

static void _router_IdaDaemon(void)
{//台区识别
TVars *pVar=&gVars;
uint8 fun_valid = 0;
uint8 fun_day,fun_hour,fun_min,fun_duration;
uint32 dwtime,rdcycle;
BOOL bFlag = FALSE;
TTime ttime;

	if(pVar->deepenapp.ida_sta == 0)
	{
		if(sys_CSGGetIdaPara(&fun_valid,&fun_day,&fun_hour,&fun_min,&fun_duration))
		{
			if(fun_valid)
			{
				bFlag  = FALSE;
				dwtime = GetMin();
				if(pVar->deepenapp.ida_lasttime == 0)
				{
					uint8 cycle = max(fun_day,1);
					GetTime(&ttime);
					ttime.Hour = fun_hour;
					ttime.Min  = fun_min;
					pVar->deepenapp.ida_lasttime = (uint32)(Time2Min(&ttime) - cycle*1440); //规整到上一周期
				}
				if(fun_day == 0)
				{//单次执行
					if(pVar->deepenapp.ida_paraset)
					{
						if((uint32)(dwtime - pVar->deepenapp.ida_lasttime) >= 1440)
						{
							pVar->deepenapp.ida_paraset = 0;
							bFlag = TRUE;
						}
					}
				}
				else
				{//周期查询
					if((uint32)(dwtime - pVar->deepenapp.ida_lasttime) >= (uint32)(fun_day*1440))
						bFlag = TRUE;
				}
				if(bFlag)
				{
					GetTime(&ttime);
					ttime.Hour = fun_hour;
					ttime.Min  = fun_min;
					clldnlink_ActIda(1,(uint16)(fun_duration*60),NULL,0);
					pVar->deepenapp.ida_lasttime  = Time2Min(&ttime);
					pVar->deepenapp.ida_stime	  = dwtime;
					pVar->deepenapp.ida_freshtime = dwtime;
					pVar->deepenapp.ida_duration  = fun_duration;
					pVar->deepenapp.ida_sta       = 1;
					pVar->deepenapp.ida_step	  = 0;
					UpdateIdaStatus(0,0,0);
				}
			}
		}
	}
	else
	{
		dwtime = GetMin();
		rdcycle = (GetMPNum(0,NULL) <= 2) ? 1 : 20;
		if((uint32)(dwtime - pVar->deepenapp.ida_stime) > (uint32)(pVar->deepenapp.ida_duration*60))
		{//超时后停止
			clldnlink_ActIda(0,0,NULL,0);
			pVar->deepenapp.ida_sta = 0;
			UpdateIdaStatus(0,0,1);
		}
		else if((uint32)(dwtime - pVar->deepenapp.ida_freshtime) >= rdcycle)
		{//按周期读取一下
			switch(pVar->deepenapp.ida_step)
			{
			case 0: //台区识别状态
                clldnlink_GetIdaState(NULL,0); //为了通过广东WS互换性台体
                pVar->deepenapp.ida_step++;
				break;
			case 1: //台区识别结果
				clldnlink_GetIdaResult(NULL,0);
				pVar->deepenapp.ida_step++;
				break;
			case 2: //非台区识别结果
				clldnlink_GetIdaUnResult(NULL,0);
				pVar->deepenapp.ida_step++;
				break;
			case 3: //停止台区识别（根据获取的台区状态处理）
				{
					IdaResult_T *pIda = pGetIdaResult();
					if(pIda->ida_state_valid && (pIda->ida_state == 0))
					{
						clldnlink_ActIda(0,0,NULL,0);
						pVar->deepenapp.ida_sta = 0;
						UpdateIdaStatus(0,0,1);
					}
				}
				pVar->deepenapp.ida_step++;
				break;
			default:
				pVar->deepenapp.ida_step = 0;
				pVar->deepenapp.ida_freshtime = dwtime;
				break;
			}
		}
	}
}

static void _router_PhaseDaemon(void)
{//相位识别
TVars *pVar=&gVars;
uint8 fun_valid = 0;
uint8 fun_day,fun_hour,fun_min,fun_duration;
uint32 dwtime;
BOOL bFlag = FALSE;
TTime ttime;

	if(pVar->deepenapp.phase_sta == 0)
	{
		if(sys_CSGGetPhasePara(&fun_valid,&fun_day,&fun_hour,&fun_min,&fun_duration))
		{
			if(fun_valid)
			{
				bFlag  = FALSE;
				dwtime = GetMin();
				if(pVar->deepenapp.phase_lasttime == 0)
				{
					uint8 cycle = max(fun_day,1);
					GetTime(&ttime);
					ttime.Hour = fun_hour;
					ttime.Min  = fun_min;
					pVar->deepenapp.phase_lasttime = (uint32)(Time2Min(&ttime) - cycle*1440); //规整到上一周期
				}
				if(fun_day == 0)
				{//单次执行
					if(pVar->deepenapp.phase_paraset)
					{
						if((uint32)(dwtime - pVar->deepenapp.phase_lasttime) >= 1440)
						{
							pVar->deepenapp.phase_paraset = 0;
							bFlag = TRUE;
						}
					}
				}
				else
				{//周期查询
					if((uint32)(dwtime - pVar->deepenapp.phase_lasttime) >= (uint32)(fun_day*1440))
						bFlag = TRUE;
				}
				if(bFlag)
				{
					GetTime(&ttime);
					ttime.Hour = fun_hour;
					ttime.Min  = fun_min;
					clldnlink_GetNodeLine(NULL,0);
					pVar->deepenapp.phase_lasttime = Time2Min(&ttime);
					pVar->deepenapp.phase_stime    = dwtime;
					pVar->deepenapp.phase_sta = 1;
				}
			}
		}
	}
	else
	{
		dwtime = GetMin();
		if((uint32)(dwtime - pVar->deepenapp.phase_stime) >= 1)
		{
			pVar->deepenapp.phase_sta = 0;
		}
	}
    //.
	_check_PhaseInfo();
}

static void _router_AssetDaemon(void)
{//资产管理
TVars *pVar=&gVars;
uint8 fun_valid = 0;
uint8 fun_day,fun_hour,fun_min;
uint32 dwtime;
BOOL bFlag = FALSE;
TTime ttime;
	
	if(pVar->deepenapp.asset_sta == 0)
	{
		if(sys_CSGGetAssetPara(&fun_valid,&fun_day,&fun_hour,&fun_min))
		{
			if(fun_valid)
			{
				bFlag  = FALSE;
				dwtime = GetMin();
				if(pVar->deepenapp.asset_lasttime == 0)
				{
					uint8 cycle = max(fun_day,1);
					GetTime(&ttime);
					ttime.Hour = fun_hour;
					ttime.Min  = fun_min;
					pVar->deepenapp.asset_lasttime = (uint32)(Time2Min(&ttime) - cycle*1440); //规整到上一周期
				}
				if(fun_day == 0)
				{//单次执行
					if(pVar->deepenapp.asset_paraset)
					{
						if((uint32)(dwtime - pVar->deepenapp.asset_lasttime) >= 1440)
						{
							pVar->deepenapp.asset_paraset = 0;
							bFlag = TRUE;
						}
					}
				}
				else
				{//周期查询
					if((uint32)(dwtime - pVar->deepenapp.asset_lasttime) >= (uint32)(fun_day*1440))
						bFlag = TRUE;
				}
				if(bFlag)
				{
					GetTime(&ttime);
					ttime.Hour = fun_hour;
					ttime.Min  = fun_min;
					pVar->deepenapp.asset_lasttime  = Time2Min(&ttime);
					pVar->deepenapp.asset_stime = dwtime;
					pVar->deepenapp.asset_sta   = 1;
					pVar->deepenapp.asset_index = 0;
					pVar->deepenapp.asset_bucai = 0;
					clear_asset_info(FALSE);
				}
				else
				{//补采检查
                    if(pVar->deepenapp.asset_lasttime/1440 == dwtime/1440)
					{//当前周期已执行
						if((uint32)(dwtime - pVar->deepenapp.asset_stime) > 60)
						{
							if(pVar->deepenapp.asset_bucai == 0)
							{
								pVar->deepenapp.asset_sta   = 1;
								pVar->deepenapp.asset_index = 0;
								pVar->deepenapp.asset_bucai = 1;
								pVar->deepenapp.asset_stime = dwtime;
							}
						}
					}
				}
			}
		}
	}
	else
	{
		uint8 num = 0;
		uint16 i;
		uint8 node_addr[6]={0};
		
		for(i=pVar->deepenapp.asset_index; i<CSG_MAX_MP_NUM; i++)
		{
			if(num >= 3)
				break;
            if( (i == 0) || (csg_mp_IsValid_Ex(i) && csg_mp_IsZBPort(i)))
			{
				CSG_METER_T *p_mp = pGetMeter(i);
				
				if(pVar->deepenapp.asset_bucai)
				{
                    if(IsAssetValid(i))
					{
						continue;
					}
				}
				if(i == 0) //CCO
				{
					sys_TerminalAddrReadEx(node_addr,FALSE);
				}
				else
				{
					memcpy(node_addr,p_mp->cfg.basic.addr.szaddr,6);
					InvertBuf(6,node_addr);
				}
                clldnlink_GetAsset(node_addr,0x0001FF67,NULL,0);
				num++;
			}
		}
		pVar->deepenapp.asset_index = i;
		if(pVar->deepenapp.asset_index >= CSG_MAX_MP_NUM)
		{
			if(GetMin() != pVar->deepenapp.asset_stime)
			{
				pVar->deepenapp.asset_sta = 0;
				if(pVar->deepenapp.asset_bucai)
				{//补采结束后，检查是否还需继续补采
					for(i=0; i<CSG_MAX_MP_NUM; i++)
					{
						if( (i == 0) || (csg_mp_IsValid_Ex(i) && csg_mp_IsZBPort(i)))
						{
							if(!IsAssetValid(i))
							{
								app_Trace("---asset needs to bucai---");
								pVar->deepenapp.asset_bucai = 0;
								break;
							}
						}
					}
				}
			}
		}
	}
    //.
	_check_AssetInfo();
}

static void _router_CurveDaemon(void)
{//负荷曲线采集
TVars *pVar=&gVars;
uint8 fun_valid = 0;

	if(pVar->deepenapp.curve_sta == 0)
	{
		fun_valid = 0;
		sys_CSGxxParaRead(0,0xE0001207,&fun_valid,1);
        if(fun_valid)
			cco_loaddata_enable();
		pVar->deepenapp.curve_sta = 1;
	}
}

static void _router_OtherDaemon(void)
{//其他监测
	
	_check_PwrInfo();	//停电上报
}

void RouterDaemon(void)
{//定时监测深化应用流程
	
	//1、搜表
	_router_SearchDaemon();
	
	//2、台区识别
	_router_IdaDaemon();
	
	//3、相位识别
	_router_PhaseDaemon();
	
	//4、资产管理
	_router_AssetDaemon();
	
	//5、采集模块负荷曲线
	_router_CurveDaemon();
	
	//6、其他监测
	_router_OtherDaemon();

#ifdef FUNC_MINUTE_CJ
	//7、分钟数据
	_router_MinuteDataDaemon();
	
#endif	
#ifdef FUNC_TWOWAY_INTERACTION
	//8、上报04001501事件
	_proxyevent_UpDaemon();
#endif
}

