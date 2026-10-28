///////////////////////////////////////////////////////////////
//	文 件 名 : 虚拟电厂规约.c
//	文件功能 : 
//	作    者 : crazy
//	创建时间 : 2026年07月30日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
///////////////////////////////////////////////////////////////
#include "../../APP_Base/include/app_base.h"
#include "VPP645.h"
#include "SdataCenter.h"
extern void mpComResume(uint16 wMPNo);
extern void fresh_task_fail(uint16 wMPNo,uint16 wTaskNo,uint32 dwTaskTime,uint32 dwID);

typedef struct {
	uint16	flag;	//flag
	uint32	id;		//数据标识
	uint8	unit;	//分块采集
}TVPP645Flag;

const TVPP645Flag _VPP645FTable[] =
{
	{0,0x02250100,0},
	{1,0x02250101,0},
	{2,0x02250102,0},
	{3,0x02250103,0},
	{4,0x02250104,0},
	{5,0x02250105,0},
	{6,0x02250106,0},
	{7,0x02250107,0},
	{8,0x02250108,0},
	{9,0x02250109,0},
	{10,0x0225010a,0},
	{11,0x0225010b,0},
	{12,0x0225010c,0},
	{13,0x0225010d,0},
	{14,0x0225010e,0},
	{15,0x0225010f,0},
	{16,0x02250110,0},
	{17,0x02250111,0},
	{18,0x02250112,0},
	{19,0x02250113,0},
	{20,0x02250114,0},
	{21,0x02250115,0},
	{22,0x02250116,0},
	{23,0x02250117,0},
	{24,0x02250118,0},
	{25,0x02250119,0},
	{26,0x0225011A,0},
	{27,0x0225011B,0},
	{28,0x0225011C,0},
	{29,0x02250201,1},
	{30,0x02250301,1},
	{31,0x022504FF,0},
	{32,0x022505FF,0},
	{33,0x022506FF,0},
	{34,0x02250701,1},
};

static BOOL _vpp_id2flag(uint32 *pId,uint16 *pflag,TRANS_DIR td)
{
	uint16 i;

	switch(td)
	{
	case TD12:
		for(i=0; i<ArraySize(_VPP645FTable); i++)
		{
			if(*pId == _VPP645FTable[i].id)
			{
				*pflag = _VPP645FTable[i].flag;
				return TRUE;
			}
		}
		break;
	case TD21:
		for(i=0; i<ArraySize(_VPP645FTable); i++)
		{
			if(*pflag == _VPP645FTable[i].flag)
			{
				*pId = _VPP645FTable[i].id;
				return TRUE;
			}
		}
		break;
	}
	return FALSE;
}

//是否分块采集
static BOOL _vpp_isBlock(uint32 dataId)
{
	uint16 i;
	
	for(i=0; i<ArraySize(_VPP645FTable); i++)
	{
		if(dataId == _VPP645FTable[i].id)
		{
			return _VPP645FTable[i].unit != 0;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _vppId2Dlt645Id
//	函数功能 : 计量自动化规约上行标识 -> vpp645下行标识
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : BOOL
//	参数说明 : dataid 数据id
///////////////////////////////////////////////////////////////
static uint32 _vppId2Dlt645Id(uint32 dwID,TRANS_DIR td)
{
	uint32 dltid = dwID;

	if(td == TD12)
	{//CSG->645
		if(dwID == 0x022502FF)
			dltid = 0x02250201;
		else if(dwID == 0x022503FF)
			dltid = 0x02250301;
		else if(dwID == 0x022507FF)
			dltid = 0x02250701;
	}
	else
	{//645->CSG
		if(dwID == 0x02250201)
			dltid = 0x022502FF;
		else if(dwID == 0x02250301)
			dltid = 0x022503FF;
		else if(dwID == 0x02250701)
			dltid = 0x022507FF;
	}
    return dltid;
}

static void _vpp645_init_flag(uint8 num,uint32 *pDI,uint8 *pOutFlag,uint8 initType)
{//根据传入数据项设置采集标识(initType:0-增加 1-删除)
	uint16 i,flag;
	uint32 dltid;

	CHECKPTR0(pOutFlag);
	for(i=0; i<num; i++)
	{
		dltid = _vppId2Dlt645Id(pDI[i],TD12);
		if(_vpp_id2flag(&dltid,&flag,TD12))
		{
			if(initType == 0)
				SetFlagEx((uint32)flag,pOutFlag);
			else
				ClearFlagEx((uint32)flag,pOutFlag);
		}
	}
}

static BOOL _vpp645_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 200;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 5000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TVPP645);
	return TRUE;
}

//组织虚拟电厂规约
static uint16 _make_vppFrame(uint32 dwDI,uint8 *pData,uint16 wDataLen,uint8 *pAddr,uint8 *pOutBuf)
{
	TVPP645Fm *pTxFm;
	uint8 *pBuf;
	uint16 i,len=0;
	uint8 baseLen=11;
	
	pTxFm=(TVPP645Fm *)&pOutBuf[0];
	pBuf=(uint8 *)(pTxFm+1);
	pTxFm->byS68	= 0x68;
	memcpy(pTxFm->Addr,pAddr,6);
	pTxFm->byE68	= 0x68;
#ifdef VPP_DEBUG
	pTxFm->byCtrl	= 0x11;
	pTxFm->wDataLen= (uint8)(0x04+wDataLen);
	baseLen = 10;
#else
	pTxFm->byCtrl	= 0x1F;
	pTxFm->wDataLen= (0x04+wDataLen);
#endif
	pBuf[0]			= (uint8)(LLBYTE(dwDI)+0x33);
	pBuf[1]			= (uint8)(LHBYTE(dwDI)+0x33);
	pBuf[2]			= (uint8)(HLBYTE(dwDI)+0x33);
	pBuf[3]			= (uint8)(HHBYTE(dwDI)+0x33);
	if(wDataLen)
	{
		for(i=0;i<len;i++)
			pBuf[4+i]	= (uint8)(pData[i]+0x33);
	}
	pBuf[4+wDataLen]= CheckSum(&pTxFm->byS68,baseLen+4+wDataLen);
	pBuf[5+wDataLen]= 0x16;
	len	= (uint8)(baseLen+4+2+wDataLen);
	Trace("tx data id %08X",dwDI);
	return len;
}

//检查块信息是否发生变化
static uint8 _get_blockIndex(HPARA pPara,uint32 dataId)
{
	TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
	TVPP645 *pApp=(TVPP645 *)pFramePara->App;
	uint8 index=0;

	if(_vpp_isBlock(dataId))
	{
		if((pApp->blockInfo.dataId != dataId)||(pApp->blockInfo.valid == 0))
		{
			pApp->blockInfo.index = 0;
			pApp->blockInfo.usrDataNum = 0;
		}
		pApp->blockInfo.dataId = dataId;
		pApp->blockInfo.valid = 1;
		index = pApp->blockInfo.index++;
	}
	else
	{
		pApp->blockInfo.valid = 0;
	}
	return index;
}

//重新设置标志
static void _reset_blockFlag(HPARA pPara)
{
	TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
	TVPP645 *pApp=(TVPP645 *)pFramePara->App;
	uint16 flag;

	if(pApp->blockInfo.valid)
	{//数据有效重新设置标志
		if(_vpp_id2flag(&pApp->blockInfo.dataId,&flag,TD12))
		{
			SetFlagEx((uint32)flag,pFramePara->cj_Flags);
		}
	}
}

static BOOL _vpp645_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
	TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
	TVPP645 *pApp=(TVPP645 *)pFramePara->App;
	uint16 iflag;
	uint32 dataid;

	pFramePara->dwDataReqTime = GetSec();
	pApp->lastDataId = 0xFFFFFFFF; //赋无效值
	for(iflag=0; iflag<ArraySize(_VPP645FTable); iflag++)
	{
		if(CheckClearFlagEx(iflag,pFramePara->cj_Flags))
		{
			if(_vpp_id2flag(&dataid,&iflag,TD21))
			{
				pApp->lastDataId = dataid;
				dataid += _get_blockIndex(pPara,dataid);
				*pwFrameLen = (uint16)_make_vppFrame((uint32)dataid,NULL,0,pSa->addr,pBuf);
				return TRUE;
			}
		}
	}
	//当前轮次采集完成，数据初始化为0
	memset(&pApp->blockInfo,0,sizeof(pApp->blockInfo));
	return FALSE;
}

static uint16 _vpp645_RxDeal(uint8 *pBuf,uint32 *pdwRxDI,uint8 *pbyErr)
{
	TVPP645Fm *pRxFm=(TVPP645Fm *)pBuf;
	uint8 *pRxData=(uint8 *)&pRxFm[1];
	uint8 *pRead;
	uint16 i,len;
	
	//无所请求的数据
	if(pRxFm->byCtrl & NODATA)
	{
		*pbyErr	= 1;
		return 0;
	}
	*pbyErr	= 0;
	if(pRxFm->wDataLen)
	{//恢复数据类型
		*pdwRxDI= MDW((uint8)(pRxData[3]-0x33),(uint8)(pRxData[2]-0x33),(uint8)(pRxData[1]-0x33),(uint8)(pRxData[0]-0x33));
		pRead	= &pRxData[4];
		len	= (uint16)(pRxFm->wDataLen-4);
		for(i=0;i<len;i++)
		{
			pRead[i]	-= 0x33;
		}
	}
	else 
		len	= 0;//设置成功应答 对时和跳闸测试.....
	return len;
}

//更新数据个数
static void _deal_userDataNum(TMasterFramePara *pPara,uint16 wMPNo,uint32 dataId,uint8 size)
{
	TVPP645 *pApp=(TVPP645 *)pPara->App;
	uint32 len=0,dataLen=2;
	uint8 data[10] = {0};
	uint32 dataBlock = (dataId&0xFFFFFF00);
	
	pApp->blockInfo.usrDataNum += size;
	data[len++] = dt_octet_str;
	len += gdw698Buf_Num(&data[len],&dataLen,TD21);
	data[len++] = LOBYTE(pApp->blockInfo.usrDataNum);
	data[len++] = HIBYTE(pApp->blockInfo.usrDataNum);
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,dataBlock,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,dataBlock,data,(uint16)len);
	Trace("dataid %08X num %d now %d",dataId,pApp->blockInfo.usrDataNum,size);
}

static BOOL _rx_userData(TMasterFramePara *pPara,uint16 wMPNo,uint32 dataId,uint8 *pBuf,uint16 wLen,uint8 unitLen,uint8 maxUnit)
{
	uint32 len=0,dataLen;
	uint8 data[1500] = {0};
	uint8 size;
	
	size = wLen/unitLen;
	dataLen = (uint32)wLen;
	data[len++] = dt_octet_str;
	len += gdw698Buf_Num(&data[len],&dataLen,TD21);
	memcpy(&data[len],pBuf,wLen);
	len += wLen;
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,dataId,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,dataId,data,(uint16)len);
	_deal_userDataNum(pPara,wMPNo,dataId,size);
	return size == maxUnit;
}

static void _rx_commFrame(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint16 wLen)
{
	uint32 len=0,dataLen;
	uint8 data[1500] = {0};
	
	dataLen = (uint32)wLen;
	data[len++] = dt_octet_str;
	len += gdw698Buf_Num(&data[len],&dataLen,TD21);
	memcpy(&data[len],pBuf,wLen);
	len += wLen;
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

static void _vpp645_2007_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
	TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
	TVPP645 *pApp=(TVPP645 *)pFramePara->App;
	TVPP645Fm *pRxFm=(TVPP645Fm *)pBuf;
	uint8 *pRxData=(uint8 *)&pRxFm[1];
	uint8 *pRead=&pRxData[4];
	uint32 dwDI;
	uint16 len,wMPNo;
	uint8 byErr;
	BOOL bRest = FALSE;

	pFramePara->rxValid	= 1;
	len	= _vpp645_RxDeal(pBuf,&dwDI,&byErr);
	if(!csg_MPAddr2No(pRxFm->Addr,&wMPNo))
		return;
	mpComResume(wMPNo);
	if (byErr != 0)
	{
		if(byErr != 1)
			Trace("645 recv length[%d]err DI[%x]!!!",pBuf[9],dwDI);
		else if(byErr == 1)
			fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwDataSaveTime,pApp->lastDataId);
		else
			fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwDataSaveTime,pApp->lastDataId);
		return;
	}
	Trace("rx data id %08X",dwDI);
	pFramePara->dwMainOad = _vppId2Dlt645Id(dwDI,TD21);
	fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwDataSaveTime,pFramePara->dwMainOad);
	switch(dwDI&0xFFFFFF00)
	{
	//
	case 0x02250200: bRest = _rx_userData(pFramePara,wMPNo,dwDI,pRead,len,16,40);	break;
	case 0x02250300: bRest = _rx_userData(pFramePara,wMPNo,dwDI,pRead,len,27,40);	break;
	case 0x02250700: bRest = _rx_userData(pFramePara,wMPNo,dwDI,pRead,len,145,10);	break;
	default:		 _rx_commFrame(pFramePara,wMPNo,pRead,len);			break;
	}
	if(bRest)
		_reset_blockFlag(pPara);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : searchVpp645Frame
//	函数功能 : 
//	处理过程 :
//	备    注 :
//	作    者 : crazy
//	时    间 : 2021年6月11日
//	返 回 值 : uint32
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint32 searchVpp645Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
	TVPP645Fm *pRxFm;
	uint8 *pBuf=(uint8 *)hBuf;
	uint32 dwFmLen,dwRc,dwOffset=0,dwDataLen=dwLen;
	uint8 baseLen = LEN_VPPFM_HEAD;

#ifdef VPP_DEBUG
	baseLen = 10;
#endif
	
	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < 13)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		dwRc = SearchHead2(&pBuf[dwOffset],dwDataLen,0,0x68,7,0x68);
		if(dwRc)
		{
			dwOffset	+= dwRc;
			continue;
		}
		pRxFm	= (TVPP645Fm *)&pBuf[dwOffset];
		//检验帧长度是否合格
		dwFmLen = pRxFm->wDataLen + baseLen + LEN_VPPFM_TAIL;
		if(dwFmLen > dwDataLen)
		{
			if(bForce)
			{
				dwOffset++;
				continue;
			}
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		//判断传送方向
		if(byDirect)
		{//发送
			if(pRxFm->byCtrl&0x80)
			{
				dwOffset++;
				continue;
			}
		}
		else if(((pRxFm->byCtrl&0x80) == 0) && (pRxFm->byCtrl != 0x14))
		{
			dwOffset++;
			continue;
		}
		//检验校验是否合格
		if(pBuf[pRxFm->wDataLen+dwOffset+baseLen] != CheckSum(&pBuf[dwOffset],pRxFm->wDataLen + baseLen))
		{
			dwOffset++;
			continue;
		}
		if(pBuf[dwOffset+pRxFm->wDataLen+1+baseLen] != 0x16 )
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

void gy_VPP645(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)_vpp645_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)_vpp645_2007_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)searchVpp645Frame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)_vpp645_TxMonitor;
    pGyInfo->fInitCJFlag = (FV_BHHB)_vpp645_init_flag;
}
