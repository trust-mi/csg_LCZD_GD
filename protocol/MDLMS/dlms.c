///////////////////////////////////////////////////////////////
//	文 件 名 :dlms.c
//	文件功能 :兰吉尔DLMS
//	作    者 : 马玉可
//	创建时间 : 2022年3月30日
//	项目名称 ：ECU
//	操作系统 :
//	备    注 : 通讯参数9600-8-1-无校验,地址后4位(倒数第四位加1),
//  如94054512,则DLMS地址为5512
///////////////////////////////////////////////////////////////
#include "dlms.h"
#ifdef MD_MDLMS
extern BOOL GetMPCfg(TSA *psa,OOP_METER_BASIC_T *pBasicCfg);
const uint32 dwLNArray[]={//0-19:正反向有无功电量
			0x010800FF,0x010801FF,0x010802FF,0x010803FF,0x010804FF,
			0x020800FF,0x020801FF,0x020802FF,0x020803FF,0x020804FF,
			0x030800FF,0x030801FF,0x030802FF,0x030803FF,0x030804FF,
			0x040800FF,0x040801FF,0x040802FF,0x040803FF,0x040804FF,
			//20－39:四象限无功电量
			0x050800FF,0x050801FF,0x050802FF,0x050803FF,0x050804FF,
			0x060800FF,0x060801FF,0x060802FF,0x060803FF,0x060804FF,
			0x070800FF,0x070801FF,0x070802FF,0x070803FF,0x070804FF,
			0x080800FF,0x080801FF,0x080802FF,0x080803FF,0x080804FF,
			//40－42:三相电压　
			0x200700FF,0x340700FF,0x480700FF,
			//43－45:三相电流
			0x1F0700FF,0x330700FF,0x470700FF,
			//46－48:有功功率 无功功率 功率因数
			0x100700FF,0x830700FF,0x0D0700FF,
			//49－50:正向有功需量/时间  51-52:反向有功需量/时间  53－54:正向无功需量/时间  55-56:反向无功需量/时间
			0x010600FF,0x00000000,0x020600FF,0x00000000,0x030600FF,0x00000000,0x040600FF,0x00000000
};
const TOad_OBj_Tab OBj_Enegy[]={
	{0x00100400,0x010800FF},
	{0x00100401,0x010801FF},
	{0x00100402,0x010802FF},
	{0x00100403,0x010803FF},
	{0x00100404,0x010804FF},
	{0x00200400,0x020800FF},
	{0x00200401,0x020801FF},
	{0x00200402,0x020802FF},
	{0x00200403,0x020803FF},
	{0x00200404,0x020804FF},
	{0x00300400,0x030800FF},
	{0x00300401,0x030801FF},
	{0x00300402,0x030802FF},
	{0x00300403,0x030803FF},
	{0x00300404,0x030804FF},
	{0x00400400,0x040800FF},
	{0x00400401,0x040801FF},
	{0x00400402,0x040802FF},
	{0x00400403,0x040803FF},
	{0x00400404,0x040804FF},
	{0x00500400,0x050800FF},
	{0x00500401,0x050801FF},
	{0x00500402,0x050802FF},
	{0x00500403,0x050803FF},
	{0x00500404,0x050804FF},
	{0x00600400,0x060800FF},
	{0x00600401,0x060801FF},
	{0x00600402,0x060802FF},
	{0x00600403,0x060803FF},
	{0x00600404,0x060804FF},
	{0x00700400,0x070800FF},
	{0x00700401,0x070801FF},
	{0x00700402,0x070802FF},
	{0x00700403,0x070803FF},
	{0x00700404,0x070804FF},
	{0x00800400,0x080800FF},
	{0x00800401,0x080801FF},
	{0x00800402,0x080802FF},
	{0x00800403,0x080803FF},
	{0x00800404,0x080804FF},
	{0x20000200,0x200700FF},
	{0x20000201,0x200700FF},
	{0x20000202,0x340700FF},
	{0x20000203,0x480700FF},
	{0x20010200,0x1F0700FF},
	{0x20010201,0x1F0700FF},
	{0x20010202,0x330700FF},
	{0x20010203,0x470700FF},
	{0x20040200,0x100700FF},
	{0x20050200,0x830700FF},
	{0x200A0200,0x0D0700FF},
	{0x10100200,0x010600FF},
	{0x10200200,0x020600FF},
	{0x10300200,0x030600FF},
	{0x10400200,0x040600FF}
};

static TDataCfg gDataCfg[8]={0};

static TDataCfg *pGetDataCfg(void)
{
	return &gDataCfg[0];//&gDataCfg[GetMP()-1]
}
///////////////////////////////////////////////////////////////
//	函 数 名 : object2OAD
//	函数功能 : 长名到698的OAD转换
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint32 object2OAD(uint32 dwObj,BOOL bDirect)
{
uint32 dwTmp=0xFFFFFFFF;
uint8 byDI,byInx;

	if(bDirect)
	{
		switch(HIWORD(dwObj))
		{
		case 0x0100: dwTmp = 0x20210200;break;
		case 0x0108: dwTmp = 0x00100400;break;
		case 0x0208: dwTmp = 0x00200400;break;
		case 0x0308: dwTmp = 0x00300400;break;
		case 0x0408: dwTmp = 0x00400400;break;
		case 0x0508: dwTmp = 0x00500400;break;
		case 0x0608: dwTmp = 0x00600400;break;
		case 0x0708: dwTmp = 0x00700400;break;
		case 0x0808: dwTmp = 0x00800400;break;
		case 0x2007:
		case 0x3407:
		case 0x4807: dwTmp = 0x20000200;break;
		case 0x1F07:
		case 0x3307:
		case 0x4707: dwTmp = 0x20010200;break;
		case 0x1007: dwTmp = 0x20040200;break;
		case 0x8307: dwTmp = 0x20050200;break;
		case 0x0D07: dwTmp = 0x200A0200;break;
		case 0x0E07: dwTmp = 0x200F0200;break;
		default:break;
		}
	}
	else
	{
		byInx = LLBYTE(dwObj);
		byDI  = HLBYTE(dwObj);
		switch(HIWORD(dwObj))
		{
		case 0x2021: dwTmp = 0x010000FF; break;
		case 0x0010:
		case 0x0020:
		case 0x0030:
		case 0x0040:
		case 0x0050:
		case 0x0060:
		case 0x0070:
		case 0x0080:
			dwTmp = ((byDI<<20) + 0x00080000 + (byInx<<8) + 0xFF);
			break;
		default:break;
		}
	}
	return dwTmp;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : getDLMSAddr
//	函数功能 : 普通地址到DLMS地址
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 getDLMSAddr(uint8 *paddres)
{
uint32 dwAddres;
uint8 byTemp;
uint16 wAddr=0;

#if(!VER_2022)
	dwAddres = MDW(0,paddres[2],paddres[1],paddres[0]);
#else
	dwAddres = MDW(0,paddres[3],paddres[4],paddres[5]);
#endif
	dwAddres = DWBcd2Bin(dwAddres)&0x3FFFF;
	byTemp   = (uint8)(dwAddres>>7)&0x7F;
	wAddr    = (byTemp<<1);
	byTemp	 = (uint8)((dwAddres<<1)|0x1);
	wAddr    = (wAddr<<8) | byTemp;
	return wAddr;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : MakeLinkAPPFrame
//	函数功能 : 组Link_app命令
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 MakeLinkAPPFrame(TSA *psa,BYTE *pOutBuf)
{
uint8 psw_array[10]={0};
uint8 AARQ_PDU_1[]={0xA1,0x09,0x06,0x07,0x60,0x85,0x74,0x05,0x08,0x01,0x02,0x8A,0x02,0x07,0x80,0x8B,0x07,0x60,0x85,0x74,0x05,0x08,0x02,0x01};
uint8 AARQ_PDU_2[]={0xBE,0x0F,0x04,0x0D,0x01,0x00,0x00,0x00,0x06,0x5F,0x04,0x00,0x18,0x02,0x20,0x00,0x00};
uint16 wLen=0;
OOP_METER_BASIC_T pBCfg;

	if(GetMPCfg(psa,&pBCfg))
	{
		if(pBCfg.password[0])
			memcpy(psw_array,&pBCfg.password[0],8);
		else
			memset(psw_array,'0',8);
	}
	else
		memset(psw_array,'0',8);
	psw_array[8]	= '\0';
	pOutBuf[wLen++] = 0x60;
	pOutBuf[wLen++] = sizeof(AARQ_PDU_1)+sizeof(AARQ_PDU_2)+strlen((char*)psw_array)+4;
	memcpy(&pOutBuf[wLen],AARQ_PDU_1,sizeof(AARQ_PDU_1));
	wLen += sizeof(AARQ_PDU_1);
	pOutBuf[wLen++] = 0xAC;
	pOutBuf[wLen++] = strlen((char*)psw_array)+2;
	pOutBuf[wLen++] = 0x80;
	pOutBuf[wLen++] = strlen((char*)psw_array);
	memcpy(&pOutBuf[wLen],psw_array,strlen((char*)psw_array));
	wLen += strlen((char*)psw_array);
	memcpy(&pOutBuf[wLen],AARQ_PDU_2,sizeof(AARQ_PDU_2));
	wLen += sizeof(AARQ_PDU_2);
	return wLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Make_FrameI
//	函数功能 : 组I帧
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 Make_FrameI(TMDLMS *pApp,TFramApp *pPara,uint16 wSN)
{
uint16 wFmLen=0;

	pPara->byCtrl = 0x10;
	pPara->byCtrl |= (pApp->by_RRR_Seq << 5);
	pPara->byCtrl |= ((pApp->by_SSS_Seq << 1) & 0x0F);

	wSN	+= 0x08;
	//ASE
	pPara->pTxBuff[wFmLen++]	= 0x05;
	pPara->pTxBuff[wFmLen++]	= 0x01;
	pPara->pTxBuff[wFmLen++]	= 0x02;
	pPara->pTxBuff[wFmLen++]	= HIBYTE(wSN);
	pPara->pTxBuff[wFmLen++]	= LOBYTE(wSN);
	return wFmLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Make_FrameRR
//	函数功能 : 组RR帧
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 Make_FrameRR(TMDLMS *pApp,TFramApp *pPara)
{
uint16 wFmLen=0;

	pPara->byCtrl = 0x11;
	pPara->byCtrl |= (pApp->by_RRR_Seq << 5);
	return wFmLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Make_FrameProfile
//	函数功能 : 选择性访问曲线、日冻结、月冻结
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 Make_FrameProfile(TMDLMS *pApp,TFramApp *pPara,uint16 wSN,TTime *pStartTime,TTime *pEndTime)
{
uint16 wFmLen=0;
uint8 byInfo1[]={0x01,0x02,0x04,0x02,0x04,0x12,0x00,0x08,0x09,0x06,0x00,0x00,0x01,0x00,0x00,0xFF,0x0F,0x02,0x12,0x00,0x00,0x09,0x0C};
uint8 byInfo2[]={0x00,0x00,0x80,0x00,0x00,0x09,0x0C};
uint8 byInfo3[]={0x00,0x00,0x80,0x00,0x00,0x01,0x00};

	pPara->byCtrl = 0x10;
	pPara->byCtrl |= (pApp->by_RRR_Seq << 5);
	pPara->byCtrl |= ((pApp->by_SSS_Seq << 1) & 0x0F);

	wSN	+= 0x08;
	//ASE
	pPara->pTxBuff[wFmLen++] = 0x05;
	pPara->pTxBuff[wFmLen++] = 0x01;
	pPara->pTxBuff[wFmLen++] = 0x04;
	pPara->pTxBuff[wFmLen++] = HIBYTE(wSN);
	pPara->pTxBuff[wFmLen++] = LOBYTE(wSN);
	memcpy(&pPara->pTxBuff[wFmLen],byInfo1,sizeof(byInfo1));
	wFmLen += sizeof(byInfo1);
	pPara->pTxBuff[wFmLen++] = HIBYTE(pStartTime->wYear);
	pPara->pTxBuff[wFmLen++] = LOBYTE(pStartTime->wYear);
	pPara->pTxBuff[wFmLen++] = pStartTime->Mon;
	pPara->pTxBuff[wFmLen++] = pStartTime->Day;
	pPara->pTxBuff[wFmLen++] = 0x00;
	pPara->pTxBuff[wFmLen++] = pStartTime->Hour;
	pPara->pTxBuff[wFmLen++] = pStartTime->Min;
	memcpy(&pPara->pTxBuff[wFmLen],byInfo2,sizeof(byInfo2));
	wFmLen += sizeof(byInfo2);
	pPara->pTxBuff[wFmLen++] = HIBYTE(pEndTime->wYear);
	pPara->pTxBuff[wFmLen++] = LOBYTE(pEndTime->wYear);
	pPara->pTxBuff[wFmLen++] = pEndTime->Mon;
	pPara->pTxBuff[wFmLen++] = pEndTime->Day;
	pPara->pTxBuff[wFmLen++] = 0x00;
	pPara->pTxBuff[wFmLen++] = pEndTime->Hour;
	pPara->pTxBuff[wFmLen++] = pEndTime->Min;
	memcpy(&pPara->pTxBuff[wFmLen],byInfo3,sizeof(byInfo3));
	wFmLen += sizeof(byInfo3);
	return wFmLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : MakeHDLCFrame
//	函数功能 : 发送电表命令
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 MakeHDLCFrame(TMDLMS *pDLMS,TSA *psa,TFramApp *pFrameApp,BYTE *pOutBuf)
{
uint16 wLen=0,wTmp=0;
uint16 wfs=0;
uint16 wAddres;

	wAddres = getDLMSAddr(psa->addr);
	pOutBuf[wLen++] = COSEM_FLAG;
	wTmp		= (uint16)(((10+pFrameApp->wBufLen)&0x07ff) | 0xa000);
	if(pFrameApp->wBufLen)
	{
		wTmp += 2;
		if((pFrameApp->byCtrl & BIT0) == 0)
			wTmp += 3;//0xE6 0xE6 0
	}
	pOutBuf[wLen++]	= HIBYTE(wTmp);
	pOutBuf[wLen++]	= LOBYTE(wTmp);
	pOutBuf[wLen++]	= 0x00;
	pOutBuf[wLen++]	= 0x02;	//逻辑地址1
	pOutBuf[wLen++] = HIBYTE(wAddres);
	pOutBuf[wLen++]	= LOBYTE(wAddres);
	pOutBuf[wLen++] = 0x41;//源地址
	pOutBuf[wLen++]	= pFrameApp->byCtrl;
	wfs = fcs16(&pOutBuf[1],(uint32)(wLen-1));
	pOutBuf[wLen++]	= LOBYTE(wfs);
	pOutBuf[wLen++]	= HIBYTE(wfs);
	if(pFrameApp->wBufLen)
	{
		if((pFrameApp->byCtrl & BIT0) == 0)
		{//应用层数据
			pOutBuf[wLen++]	= 0xE6;
			pOutBuf[wLen++]	= 0xE6;
			pOutBuf[wLen++]	= 0;
		}
		memcpy(&pOutBuf[wLen],pFrameApp->pTxBuff,pFrameApp->wBufLen);
		wLen	+= pFrameApp->wBufLen;
		wfs	= fcs16(&pOutBuf[1], (uint32)(wLen-1));
		pOutBuf[wLen++]	= LOBYTE(wfs);
		pOutBuf[wLen++]	= HIBYTE(wfs);
	}
	pOutBuf[wLen++]	= COSEM_FLAG;
	if((pFrameApp->byCtrl & BIT0) == 0)
		pDLMS->by_SSS_Seq++;
	return wLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : get_sn
//	函数功能 : 取短名
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 	byDataType: 数据类型, *preg:短名
///////////////////////////////////////////////////////////////
BOOL get_sn(uint8 byDataType,uint16 *preg)
{
TDataCfg *pDataCfg=pGetDataCfg();
uint8 byType=0;
BOOL bRc = FALSE;

	if(byDataType==MSF_UNIT_CI)
		byType = MSF_AP0;
	else if(byDataType==MSF_UNIT_U)
		byType = MSF_VA;
	else if(byDataType==MSF_UNIT_I)
		byType = MSF_CA;
	else if(byDataType==MSF_UNIT_P)
		byType = MSF_PA;
	else if(byDataType==MSF_UNIT_Q)
		byType = MSF_PR;
	else if(byDataType==MSF_UNIT_F)
		byType = MSF_PE;
	else if(byDataType==MSF_UNIT_XL)
		byType = MSF_AP0XL;
	else
		byType = byDataType;
	if(pDataCfg->RegCfg[byType-MSF_BASE].byInUse)
	{
		*preg = pDataCfg->RegCfg[byType-MSF_BASE].wSN;
		bRc = TRUE;
	}
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : real_OAD2SN
//	函数功能 : 由OAD取对应的短名
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 	*pDataType: 数据类型
///////////////////////////////////////////////////////////////
BOOL real_OAD2SN(TMDLMS *pDLMS,uint32 dwOAD,uint16 *pSN,uint8 *pDataType)
{
uint8 byI;
uint32 dwLN=0;
uint32 oadd = dwOAD;

	if((HIWORD(oadd)==0x2004) || (HIWORD(oadd)==0x2005) || (HIWORD(oadd)==0x200A))
		oadd &= 0xFFFFFF00;
	for(byI=0;byI<ArraySize(OBj_Enegy);byI++)
	{
		if(oadd==OBj_Enegy[byI].oadd)
		{
			dwLN = OBj_Enegy[byI].object;
			break;
		}
	}
	for(byI=0;byI<ArraySize(dwLNArray);byI++)
	{
		if(dwLNArray[byI]==dwLN)
			break;
	}
	if(byI<ArraySize(dwLNArray))
	{
		*pDataType = (byI+MSF_BASE);
		if( get_sn((uint8)(byI+MSF_BASE),pSN) )
		{
			if((*pDataType>=MSF_AP0)&&(*pDataType<=MSF_RR4))
				pDLMS->byExpectNum = 5;
			else if((*pDataType>=MSF_VA)&&(*pDataType<=MSF_CC))
				pDLMS->byExpectNum = 3;
			else if((*pDataType>=MSF_PA)&&(*pDataType<=MSF_PE))
				pDLMS->byExpectNum = 1;
			else
				pDLMS->byExpectNum = 1;
			pDLMS->byRealNum = 0;
			return TRUE;
		}
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : getScale
//	函数功能 : 取比例因子
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 	byType: 数据类型
///////////////////////////////////////////////////////////////
int getScale(uint8 byType)
{
TDataCfg *pDataCfg=pGetDataCfg();
uint8 byTemp,byunit;
int scale=1;

	if((byType>=MSF_AP0)&&(byType<=MSF_R44))
		byTemp = MSF_UNIT_CI;
	else if((byType>=MSF_VA)&&(byType<=MSF_VC))
		byTemp = MSF_UNIT_U;
	else if((byType>=MSF_CA)&&(byType<=MSF_CC))
		byTemp = MSF_UNIT_I;
	else if(byType == MSF_PA)
		byTemp = MSF_UNIT_P;
	else if(byType==MSF_PR)
		byTemp = MSF_UNIT_Q;
	else if(byType==MSF_PE)
		byTemp = MSF_UNIT_F;
	else
		byTemp = MSF_UNIT_XL;
	if(pDataCfg->byUnitValid[byTemp-MSF_UNIT_CI] ==0)
		return 0;
	byunit = pDataCfg->byUnit[byTemp-MSF_UNIT_CI];

	switch(byTemp)
	{
	case MSF_UNIT_CI://电量
		if (byunit == 0xfd)
			scale = -100;
		else if (byunit == 0xfe)
			scale = -10;
		else if (byunit == 0xff)
			scale = 1;
		else if (byunit == 0)
			scale = 10;
		else if (byunit == 1)
			scale = 100;
		else if (byunit == 2)
			scale = 1000;
		else if (byunit == 3)
			scale = 10000;
		break;
	case MSF_UNIT_U://电压
	case MSF_UNIT_I://电流
	case MSF_UNIT_F://功率因数
		if (byunit == 0xfb)
			scale = -10;
		else if (byunit == 0xfc)
			scale = 1;
		else if (byunit == 0xfd)
			scale = 10;
		else if (byunit == 0xfe)
			scale = 100;
		else if (byunit == 0xff)
			scale = 1000;
		else if (byunit == 0)
			scale = 10000;
		else if (byunit == 1)
			scale = 100000;
		else if (byunit == 2)
			scale = 1000000;
		else if (byunit == 3)
			scale = 10000000;
		break;
	case MSF_UNIT_P://有功功率
	case MSF_UNIT_Q://无功功率
	case MSF_UNIT_XL://需量
		if (byunit == 0xfb)
			scale = -10000;
		else if (byunit == 0xfc)
			scale = -1000;
		else if (byunit == 0xfd)
			scale = -100;
		else if (byunit == 0xfe)
			scale = -10;
		else if (byunit == 0xff)
			scale = 1;
		else if (byunit == 0)
			scale = 10;
		else if (byunit == 1)
			scale = 100;
		else if (byunit == 2)
			scale = 1000;
		else if (byunit == 3)
			scale = 10000;
		break;
	default:
		break;
	}
	return scale;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetRecNum
//	函数功能 : 取配置的个数
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 GetRecNum(TMDLMS *pApp,uint8 **pData)
{
uint8 *pApdu=&pApp->AppRxBuf[0];
uint8 byRecNum=0;

	if(pApp->byFirst)//首帧偏移量
	{
		if(pApdu[2] != 0x00)	//读数据失败
			return 0;
		if(pApdu[3]	!= 0x01)	//非数组不处理
			return 0;
		pApp->wRecCounter = 0;	//计数器清零
		if(pApdu[4]&0x80)	//数组扩展表示法
		{
			switch(pApdu[4]&0x7F)
			{
			case 1:		//后1字节表示长度
				pApp->wRecTotal = pApdu[5];
				byRecNum	= (pApp->wRxAppPtr-6)/18;
				*pData		= &pApp->AppRxBuf[6];
				pApp->wRxAppRPtr = 6+byRecNum*18;
				break;
			case 2:		//后2字节表示长度
				pApp->wRecTotal = MW(pApdu[5],pApdu[6]);
				if(pApp->wRecTotal < 1000)
				{
					byRecNum= (pApp->wRxAppPtr-7)/18;
					*pData	= &pApp->AppRxBuf[7];
					pApp->wRxAppRPtr	= 7+((pApp->wRxAppPtr-7)/18)*18;
				}
				else
					pApp->wRecTotal	= 0;
				break;
			default:
				pApp->wRecTotal	= 0;
				pApp->wRxAppRPtr	= pApp->wRxAppPtr;
				break;
			}
		}
		else
		{
			pApp->wRecTotal = pApdu[4];
			if((pApp->ReqDataType==MSF_STOREDAY)&&(pApp->byProfileStep==1))//读日冻结记录
			{
				byRecNum= (pApp->wRxAppPtr-5-2-1)/18;//0c 01 00 01 01 02 24 09
				*pData	= &pApp->AppRxBuf[5];
				pApp->wRxAppRPtr = 5+byRecNum*18+2+1;
			}
			else if(pApp->ReqDataType==MSF_Record)
			{//曲线记录为了拼接直接赋值即可
				pApp->wRxAppRPtr = pApp->wRxAppPtr;
			}
			else
			{
				byRecNum= (pApp->wRxAppPtr-5)/18;
				*pData	= &pApp->AppRxBuf[5];
				pApp->wRxAppRPtr = 5+byRecNum*18;
			}
		}
	}
	else
	{//后续帧偏移量
		if(pApp->ReqDataType==MSF_Record)
			pApp->wRxAppRPtr = pApp->wRxAppPtr;
		else
		{
			byRecNum = pApp->wRxAppPtr/18;
			*pData	= &pApp->AppRxBuf[0];
			pApp->wRxAppRPtr = byRecNum*18;
		}
	}
	return byRecNum;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : rec_CurveCfg
//	函数功能 : 负荷记录通道配置
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : byNum: 本帧个数
///////////////////////////////////////////////////////////////
void rec_CurveCfg(TMDLMS *pAPP,uint8 byNum,uint8 *pBuf)
{
uint32 dwOAD;
uint8 i;
uint8 *pAPDU=pBuf;
TDataCfg *pDataCfg=pGetDataCfg();

	for(i=0;i<byNum;i++,pAPP->wRecCounter++)
	{
		dwOAD = MDW(pAPDU[9],pAPDU[10],pAPDU[11],pAPDU[12]);
		pDataCfg->curvetab[pAPP->byCurveNum] = dwOAD;
		pAPP->byCurveNum++;
		pAPDU += 18;
	}
	if((pAPP->wRecCounter>=pAPP->wRecTotal) && pAPP->wRecTotal)
	{
		pAPP->byProfileStep = 1;
		pAPP->byStep = 0xFF;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : rx_DayCfg
//	函数功能 : 日冻结通道配置
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : byNum: 本帧个数
///////////////////////////////////////////////////////////////
void rx_DayCfg(TMDLMS *pAPP,uint8 byNum,uint8 *pBuf)
{
uint32 dwOAD;
uint8 i;
uint8 *pAPDU=pBuf;

	for(i=0;i<byNum;i++,pAPP->wRecCounter++)
	{
		if(pAPP->byDayNum>=50)
		{
			pAPP->byStep = 0xFF;
			pAPP->byProfileStep = 1;
			break;
		}
		dwOAD = MDW(pAPDU[9],pAPDU[10],pAPDU[11],pAPDU[12]);
		pAPP->DayDITab[pAPP->byDayNum] = dwOAD;
		pAPP->byDayNum++;
		pAPDU += 18;
	}
	if((pAPP->wRecCounter>=pAPP->wRecTotal) && pAPP->wRecTotal)
	{
		pAPP->byProfileStep = 1;//开始读日冻结记录
		pAPP->byStep = 0xFF;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : rec_LnSnMap
//	函数功能 : 长名映射到短名
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : byNum: 本帧个数
///////////////////////////////////////////////////////////////
void rec_LnSnMap(TMDLMS *pAPP,uint8 byNum,uint8 *pBuf)
{
uint16 wSN;
uint32 dwOBIS;
uint8 i,j;
uint8 *pAPDU=pBuf;
TDataCfg *pDataCfg=pGetDataCfg();

	for(i=0;i<byNum;i++,pAPP->wRecCounter++)
	{
		//判断OBIS_A、OBIS_B
		if(pAPDU[12]!=1 || pAPDU[13]!=1)
		{
			//事项记录数
		/*	if((MW(pAPDU[12],pAPDU[13])==0x0000) && (MDW(pAPDU[14],pAPDU[15],pAPDU[16],pAPDU[17])==0x60F00CFF))
			{
				pDataCfg->RegCfg[MSF_EVENT_NUM-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_EVENT_NUM-MSF_BASE].wSN = MW(pAPDU[3],pAPDU[4]);
			}
			//事项
			if((MW(pAPDU[12],pAPDU[13])==0x0100) && (MDW(pAPDU[14],pAPDU[15],pAPDU[16],pAPDU[17])==0x636200FF))
			{
				pDataCfg->RegCfg[MSF_EVENT-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_EVENT-MSF_BASE].wSN = MW(pAPDU[3],pAPDU[4]);
			}*/
			//负荷曲线
			if((MW(pAPDU[12],pAPDU[13])==0x0100) && (MDW(pAPDU[14],pAPDU[15],pAPDU[16],pAPDU[17])==0x630100FF))
			{
				pDataCfg->RegCfg[MSF_LOAD-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_LOAD-MSF_BASE].wSN = MW(pAPDU[3],pAPDU[4]);
			}
			//存储值
			if((MW(pAPDU[12],pAPDU[13])==0x0000) && (MDW(pAPDU[14],pAPDU[15],pAPDU[16],pAPDU[17])==0x6201007E))
			{
				pDataCfg->RegCfg[MSF_STOREDAY-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_STOREDAY-MSF_BASE].wSN = MW(pAPDU[3],pAPDU[4]);
			}
			//时钟 75
			if((MW(pAPDU[12],pAPDU[13])==0x0000) && (MDW(pAPDU[14],pAPDU[15],pAPDU[16],pAPDU[17])==0x010000FF))
			{
				pDataCfg->RegCfg[MSF_TIME-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_TIME-MSF_BASE].wSN = MW(pAPDU[3],pAPDU[4]);
			}
			//正向有功总谐波电量
		/*	if((MW(pPDU[12],pPDU[13])==0x0100) && (MDW(pPDU[14],pPDU[15],pPDU[16],pPDU[17])==0x01087EFF))
			{
				pDataCfg->RegCfg[MSF_THD_1-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_THD_1-MSF_BASE].wSN = MW(pPDU[3],pPDU[4]);
			}
			//反向有功总谐波电量
			if((MW(pPDU[12],pPDU[13])==0x0100) && (MDW(pPDU[14],pPDU[15],pPDU[16],pPDU[17])==0x02087EFF))
			{
				pDataCfg->RegCfg[MSF_THD_2-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_THD_2-MSF_BASE].wSN = MW(pPDU[3],pPDU[4]);
			}
			//总有功谐波电量失真率
			if((MW(pPDU[12],pPDU[13])==0x0100) && (MDW(pPDU[14],pPDU[15],pPDU[16],pPDU[17])==0x0F077FFF))
			{
				pDataCfg->RegCfg[MSF_THD_3-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_THD_3-MSF_BASE].wSN = MW(pPDU[3],pPDU[4]);
			}
			//总电压谐波失真
			if((MW(pPDU[12],pPDU[13])==0x0100) && (MDW(pPDU[14],pPDU[15],pPDU[16],pPDU[17])==0x0C077FFF))
			{
				pDataCfg->RegCfg[MSF_THD_4-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_THD_4-MSF_BASE].wSN = MW(pPDU[3],pPDU[4]);
			}
			//总电流谐波失真
			if((MW(pPDU[12],pPDU[13])==0x0100) && (MDW(pPDU[14],pPDU[15],pPDU[16],pPDU[17])==0x0B077FFF))
			{
				pDataCfg->RegCfg[MSF_THD_5-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_THD_5-MSF_BASE].wSN = MW(pPDU[3],pPDU[4]);
			}*/
			if((MW(pAPDU[12],pAPDU[13])==0x0000) && (MDW(pAPDU[14],pAPDU[15],pAPDU[16],pAPDU[17])==0x6202007E))
			{
				pDataCfg->RegCfg[MSF_STOREDMON-MSF_BASE].byInUse = TRUE;
				pDataCfg->RegCfg[MSF_STOREDMON-MSF_BASE].wSN = MW(pAPDU[3],pAPDU[4]);
			}
			pAPDU += 18;
			continue;
		}
		//符合(1-1:1.8.0.FF)格式
		wSN = MW(pAPDU[3],pAPDU[4]);
		dwOBIS = MDW(pAPDU[14],pAPDU[15],pAPDU[16],pAPDU[17]);
		for(j=0;j<(sizeof(dwLNArray)/4);j++)
		{
			if(dwOBIS == dwLNArray[j])
			{
				pDataCfg->RegCfg[j].byInUse = TRUE;
				pDataCfg->RegCfg[j].wSN = wSN;
			//	Trace("oad=%x  sn=%x  j=%d",dwOBIS,wSN,j);
				//需量时间
				if(j==49 || j==51 || j==53 || j==55 )
				{
					pDataCfg->RegCfg[j+1].byInUse = TRUE;
					pDataCfg->RegCfg[j+1].wSN = wSN + 0x18;
				}
				break;
			}
		}
		pAPDU += 18;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : DealFollow
//	函数功能 : 后续帧处理
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void DealFollow(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
TMDlmsFmRx *pRx = (TMDlmsFmRx *)pBuf;
uint8 byRecNum;
uint8 *pPDU=NULL;
BOOL bNext=FALSE;

	if(pRx->byLen[0]&0x08)
	{
		pApp->byStep = MSF_CONTINUE;
		bNext = TRUE;
	}
	byRecNum = GetRecNum(pApp,&pPDU);
	if(pApp->ReqDataType==0xFF)
		rec_LnSnMap(pApp,byRecNum,pPDU);
	else if(pApp->ReqDataType==MSF_CURVECFG)
		rec_CurveCfg(pApp,byRecNum,pPDU);
	else if(pApp->ReqDataType==MSF_STOREDAY)
	{
		if(pApp->byProfileStep)
			rx_DayRecord(pFramePara,wMPNo,bNext);
		else
			rx_DayCfg(pApp,byRecNum,pPDU);
	}
	else if(pApp->ReqDataType==MSF_Record)
		rx_Curve(pFramePara,wMPNo,bNext);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _energycalcu
//	函数功能 : 计算电能
//	处理过程 : 根据原始数据和比例因子计算实际电能
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : dwDataH:高位,dwDataL:低位,byType:数据类型
///////////////////////////////////////////////////////////////
BOOL _energycalcu(uint32 dwDataH,uint32 dwDataL,uint8 byType,uint64 *pout)
{
int byscale;
uint64 Val=dwDataH;

	byscale = getScale(byType);
	if(byscale==0)
		return FALSE;
	Val <<= 32;
	Val += dwDataL;
	if(byscale < 0)
	{
		byscale	= -byscale;
		*pout	= (Val/byscale);
	}
	else
	{
		*pout	= (Val*byscale);
	}
	return TRUE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _yccalcu
//	函数功能 : 计算遥测量
//	处理过程 : 根据原始数据和比例因子计算
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : dwData,byType:数据类型
///////////////////////////////////////////////////////////////
BOOL _yccalcu(uint32 dwData,uint8 byType,uint32 *pout)
{
int byscale;

	byscale = getScale(byType);
	if(byscale==0)
		return FALSE;
	if(byscale < 0)
	{
		byscale	= -byscale;
		*pout	= (uint32)(dwData/byscale);
	}
	else
	{
		*pout	= (uint32)(dwData*byscale);
	}
	return TRUE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _WriteToDataBase
//	函数功能 : 写数据中心
//	处理过程 : 将各费率组合后写数据中心
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void writeToDataBase(HPARA pPara,uint16 wMPNo)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
uint8 byNo,len=0;
uint8 data[100];
uint16 wTemp;
uint32 dwOAD;
int32 tlong;
short shtemp;

	pFramePara->rxValid=1;
	memset(data,0,sizeof(data));
	data[len++] = dt_array;
	data[len++] = pApp->byRealNum;
	dwOAD = (pApp->txOAD&0xFFFFFF00);
	for(byNo=0;byNo<pApp->byRealNum;byNo++)
	{
		if((pApp->ReqDataType>=MSF_RP0)&&(pApp->ReqDataType<=MSF_RR4))
		{//正无、反无
			dwOAD &= 0xFFFF00FF;
			dwOAD |= (0x04<<8);
			data[len++] = dt_long64;
			len	+= gdw698Buf_long64(&data[len],(DLONG*)&pApp->tempData[byNo],TD21);
		}
		else if(((pApp->ReqDataType>=MSF_AP0)&&(pApp->ReqDataType<=MSF_AR4))||((pApp->ReqDataType>=MSF_R10)&&(pApp->ReqDataType<=MSF_R44)))
		{//正有、反有、1-4象限
			dwOAD &= 0xFFFF00FF;
			dwOAD |= (0x04<<8);
			data[len++] = dt_long64_unsigned;
			len	+= gdw698Buf_long64_unsigned(&data[len],&pApp->tempData[byNo],TD21);
		}
		else if((pApp->ReqDataType>=MSF_CA)&&(pApp->ReqDataType<=MSF_PR))
		{//电流、有无功率
			tlong = (int32)pApp->tempData[byNo];
			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],&tlong,TD21);
		}
		else if((pApp->ReqDataType>=MSF_VA) &&  (pApp->ReqDataType<=MSF_VC))
		{//电压
			wTemp = (uint16)pApp->tempData[byNo];
			data[len++] = dt_long_unsigned;
			len	+= gdw698Buf_long_unsigned(&data[len],&wTemp,TD21);
		}
		else if(pApp->ReqDataType==MSF_PE)
		{
			shtemp = (short)pApp->tempData[byNo];
			data[len++] = dt_long;
			len	+= gdw698Buf_long(&data[len],&shtemp,TD21);
		}
	}
	gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,dwOAD,data,len);
}

void writeDD(HPARA pPara,uint16 wMPNo,uint32 dwValH,uint32 dwValL)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
uint64 dwData;

	if(!_energycalcu(dwValH,dwValL,pApp->ReqDataType,&dwData))
		return;
	pApp->tempData[pApp->byRealNum%5] = dwData;
	pApp->byRealNum++;
	if(pApp->byExpectNum == pApp->byRealNum)
		writeToDataBase(pFramePara,wMPNo);
}

void writeYC(HPARA pPara,uint16 wMPNo,uint32 dwValue)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
uint32 dwData;

	if(!_yccalcu(dwValue,pApp->ReqDataType,&dwData))
		return;
	if((pApp->ReqDataType>=MSF_VA) && (pApp->ReqDataType<=MSF_VC))
		dwData /= 1000;
	else if((pApp->ReqDataType>=MSF_CA) && (pApp->ReqDataType<=MSF_CC))
		dwData /= 10;
//	else if((pApp->ReqDataType==MSF_PA) || (pApp->ReqDataType==MSF_PR))
//		dwData /= 10000;
	else if(pApp->ReqDataType==MSF_PE)
		dwData /= 10;
	pApp->tempData[pApp->byRealNum%5] = dwData;
	pApp->byRealNum++;
	if(pApp->byExpectNum == pApp->byRealNum)
		writeToDataBase(pFramePara,wMPNo);
}

void writeXL(HPARA pPara,uint16 wMPNo)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
uint32 dwData;
int inScale=0;
uint16 len = 0;
uint8 data[100] = {0};
DATETIME_S dtime;

	inScale = getScale(MSF_AP0XL);
	if(inScale == 0)
		return;
	if(inScale < 0)
	{
		inScale	= -inScale;
		dwData = (pApp->XL.xlValue/inScale);
	}
	else
		dwData = (pApp->XL.xlValue*inScale);

	data[len++] = dt_array;
	data[len++] = 1;
	data[len++] = dt_structure;
	data[len++] = 2;
	if((HIWORD(pApp->txOAD)==0x1010)||(HIWORD(pApp->txOAD)==0x1020))
	{
		data[len++] = dt_double_long_unsigned;
		len	+= gdw698Buf_double_long_unsigned(&data[len],&dwData,TD21);
	}
	else
	{
		data[len++] = dt_double_long;
		len	+= gdw698Buf_double_long(&data[len],(int32 *)&dwData,TD21);
	}
	data[len++] = dt_datetime_s;
	dtime.year  = pApp->XL.xlTime.wYear;
	dtime.month = pApp->XL.xlTime.Mon;
	dtime.day   = pApp->XL.xlTime.Day;
	dtime.hour  = pApp->XL.xlTime.Hour;
	dtime.minute =pApp->XL.xlTime.Min;
	dtime.second =pApp->XL.xlTime.Sec;
	len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
	gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,pApp->txOAD&0xFFFFFF00,data,len);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : rx_Curve
//	函数功能 : 负荷记录解析
//	处理过程 :
//	备    注 : 需要将多条分帧组成完整后再解析
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void rx_Curve(HPARA pPara,uint16 wMPNo,BOOL bFollow)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
TDataCfg *pDataCfg=pGetDataCfg();
uint8 *pApdu=(uint8 *)pApp->AppRxBuf;
static uint8  byBuf[500]={0};
static uint16 wBufWpt=0;
uint8 byI,byCurveNum,byPos;
uint8  data[100],data2[100];
uint8  tmpdata[20],len,len2=0;
uint16 wLen=0,wFrmeLen = pApp->wRxAppPtr;
uint32 dwData1,dwData2;
uint32 dwOAD,dwOBIS,dwValue32;
uint64 dwValue64;
TTime tTime;
DATETIME_S dtime;
BOOL bRc = FALSE;

	if(pApp->byFirst)
	{
		if(pApdu[3]!=0x01)//array
			return;
		if(pApdu[4]&0x80)
			wLen = pApdu[4]&0x0F;
		wFrmeLen -= (7+wLen);//0xc0 0x01 0x00 0x01 0x01 0x02 0x21
		byCurveNum = min(pApp->byCurveNum,pApdu[6]);//数据项个数
		memcpy(byBuf,&pApdu[7+wLen],wFrmeLen);
	}
	else
	{
		memcpy(&byBuf[wBufWpt],pApdu,wFrmeLen);
	}
	wBufWpt += wFrmeLen;

	if(bFollow)
		return;
	pFramePara->rxValid	= 1;
	for( byI=0; byI<byCurveNum; byI++ )
	{
		bRc = FALSE;
		len = 0;
		len2 = 0;
		dwOBIS = pDataCfg->curvetab[byI];
		dwOAD = object2OAD(dwOBIS,TRUE);
		byPos = getObjPosition(dwOBIS,pApp,MSF_Record);
		if(!getOBISData(byBuf,tmpdata,byPos,wBufWpt))
			continue;
		switch(HIWORD(dwOBIS))
		{
		case 0x0100:
			memset(&tTime,0,sizeof(TTime));
			tTime.wYear = MW(tmpdata[1],tmpdata[2]);
			tTime.Mon = tmpdata[3];
			tTime.Day = tmpdata[4];
			tTime.Hour= tmpdata[6];
			tTime.Min = tmpdata[7];
			dwData1 = Time2Sec(&tTime);
			if(dwData1 != pFramePara->dwDataSaveTime)
				return;
			data[len++] = dt_datetime_s;
			dtime.year  = tTime.wYear;
			dtime.month = tTime.Mon;
			dtime.day   = tTime.Day;
			dtime.hour  = tTime.Hour;
			dtime.minute = tTime.Min;
			dtime.second = 0;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
			bRc = TRUE;
			break;
		case 0x0108:
		case 0x0208:
		case 0x0508:
		case 0x0608:
		case 0x0708:
		case 0x0808:
			dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
			dwData2 = MDW(tmpdata[4],tmpdata[5],tmpdata[6],tmpdata[7]);
			if(!_energycalcu(dwData1,dwData2,MSF_AP0,&dwValue64))
				break;
			data[len++] = dt_array;
			data[len++] = 1;
			data[len++] = dt_long64_unsigned;
			len	+= gdw698Buf_long64_unsigned(&data[len],&dwValue64,TD21);
			//低精度
			data2[len2++] = dt_array;
			data2[len2++] = 1;
			data2[len2++] = dt_double_long_unsigned;
			dwValue32 = (uint32)(dwValue64/100);
			len2 += gdw698Buf_double_long_unsigned(&data2[len2],&dwValue32,TD21);
			bRc = TRUE;
			break;
		case 0x0308:
		case 0x0408:
			dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
			dwData2 = MDW(tmpdata[4],tmpdata[5],tmpdata[6],tmpdata[7]);
			if(!_energycalcu(dwData1,dwData2,MSF_AP0,&dwValue64))
				break;
			data[len++] = dt_array;
			data[len++] = 1;
			data[len++] = dt_long64;
			len	+= gdw698Buf_long64(&data[len],(DLONG*)&dwValue64,TD21);
			//低精度
			{
				int32 lvalue;
				data2[len2++] = dt_array;
				data2[len2++] = 1;
				data2[len2++] = dt_double_long;
				lvalue = (int32)(dwValue64/100);
				len2 += gdw698Buf_double_long(&data2[len2],&lvalue,TD21);
			}
			bRc = TRUE;
			break;
		case 0x2007://电压
		case 0x3407:
		case 0x4807:
			dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
			if(_yccalcu(dwData1,MSF_VA,&dwData2))
			{
				uint16 wTmp=(uint16)(dwData2/1000);
				if(dwOBIS==0x200700FF)
				{
					data[len++] = dt_array;
					data[len++] = 3;
				}
				else if(dwOBIS==0x340700FF)
					len += 5;
				else if(dwOBIS==0x480700FF)
				{
					len += 8;
					bRc = TRUE;
				}
				data[len++] = dt_long_unsigned;
				len	+= gdw698Buf_long_unsigned(&data[len],&wTmp,TD21);
			}
			break;
		case 0x1F07:
		case 0x3307:
		case 0x4707:
			dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
			if(_yccalcu(dwData1,MSF_CA,&dwData2))
			{
				int32 lTmp = (int32)(dwData2/10);
				if(dwOBIS==0x1F0700FF)
				{
					data[len++] = dt_array;
					data[len++] = 3;
				}
				else if(dwOBIS==0x330700FF)
					len += 7;
				else if(dwOBIS==0x470700FF)
				{
					len += 12;
					bRc = TRUE;
				}
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],&lTmp,TD21);
			}
			break;
		case 0x1007:
		case 0x8307:
			dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
			if(_yccalcu(dwData1,(MSF_PA),&dwData2))
			{
				int32 lTmp = (int32)dwData2;
				data[len++] = dt_array;
				data[len++] = 1;
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],&lTmp,TD21);
				bRc = TRUE;
			}
			break;
		case 0x0D07:
			dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
			if(_yccalcu(dwData1,MSF_PE,&dwData2))
			{
				short stmp = (short)(dwData2/10);
				data[len++] = dt_array;
				data[len++] = 1;
				data[len++] = dt_long;
				len	+= gdw698Buf_long(&data[len],&stmp,TD21);
				bRc = TRUE;
			}
			break;
		case 0x0E07:
			{
				uint16 wTmp;
				dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
				wTmp=(uint16)dwData1;
				data[len++] = dt_array;
				data[len++] = 1;
				data[len++] = dt_long_unsigned;
				len	+= gdw698Buf_long_unsigned(&data[len],&wTmp,TD21);
				bRc = TRUE;
			}
			break;
		default:break;
		}
		if(bRc)
		{
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, dwOAD, data, len);
			if(len2)
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, (dwOAD&0xFFFF00FF)+0x0200, data2, len2);
		}
	}
	memset(byBuf,0,sizeof(byBuf));
	wBufWpt = 0;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : getObjPosition
//	函数功能 : 取对象在数组里的位置
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 :
//	返 回 值 :  数组下标
//	参数说明 : 	dwOBJ
///////////////////////////////////////////////////////////////
uint8 getObjPosition(uint32 dwOBJ,TMDLMS *pAPP,uint8 dataType)
{
uint8 byI=0,byNum=0;
TDataCfg *pDataCfg=pGetDataCfg();
uint32 *pObj;

	if(dataType==MSF_STOREDAY)
	{
		byNum = pAPP->byDayNum;
		pObj = &pAPP->DayDITab[0];
	}
	else if(dataType==MSF_Record)
	{
		byNum = pAPP->byCurveNum;
		pObj = pDataCfg->curvetab;
	}
	
	for( byI=0; byI<byNum; byI++)
	{
		if(dwOBJ==pObj[byI])
			break;
	}
	if(byI >= byNum)
		byI = 0xFF;
	return byI;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : getOBISData
//	函数功能 : 取对象在缓冲区的数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :  BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL getOBISData(uint8 *pInBuf,uint8 *pOutBuf,uint8 byPosition,uint16 wLenth)
{
int16 wFrmLen= (int16)wLenth;
uint32 dwLen;
uint8 byNum=0;
uint8 *pBuf = pInBuf;
BOOL bRes = FALSE;

	while(wFrmLen>0)
	{
		dwLen = objGetDataLen((OBJ_DATA_TYPE)pBuf[0],&pBuf[1],5);
		if(byPosition==byNum)
		{
			bRes = TRUE;
			memcpy(pOutBuf,&pBuf[1],dwLen);
			break;
		}
		byNum++;
		wFrmLen -= (int16)(dwLen+1);
		pBuf += (dwLen+1);
	}
	return bRes;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : rx_DayRecord
//	函数功能 : 日冻结记录
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 	bFollow: TRUE,还有后续帧
///////////////////////////////////////////////////////////////
void rx_DayRecord(HPARA pPara,uint16 wMPNo,BOOL bFollow)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
uint8 *pApdu=(uint8 *)pApp->AppRxBuf;
uint32 dwData1,dwData2;
uint64 dwValue64;
static uint8  byBuf[500]={0};
static uint16 wBufWpt=0;
uint8  data[100];
uint8  tmpdata[20],len;
uint8  byI,byK,byPos;
uint8 byArrayNum,byFvNum=0;
uint32 dwOAD,dwOBIS;
uint16 wLen=0,wFrmeLen = pApp->wRxAppPtr;
TTime tTime;
DATETIME_S dtime;
BOOL bRc = FALSE;
uint32 dwOADArray[]={0x20210200,0x00100400,0x00200400,0x00300400,0x00400400,0x00500400,0x00600400,0x00700400,0x00800400};

	if(pApp->byFirst)
	{
		if(pApdu[3]!=0x01)//array
			return;
		if(pApdu[4]&0x80)
			wLen = pApdu[4]&0x0F;
	//	byArrayNum = pApdu[4]&0x7F;
		wFrmeLen -= (7+wLen);//0xc0 0x01 0x00 0x01 0x01 0x02 0x21
		pApp->byDayNum = min(pApp->byDayNum,pApdu[6]);//数据项个数
		memcpy(byBuf,&pApdu[7+wLen],wFrmeLen);
	}
	else
	{
		memcpy(&byBuf[wBufWpt],pApdu,wFrmeLen);
	}
	wBufWpt += wFrmeLen;

	if(bFollow)
		return;
	pFramePara->rxValid	= 1;
	byArrayNum = ArraySize(dwOADArray);
	for( byI=0; byI<byArrayNum; byI++ )
	{
		bRc = FALSE;
		len = 0;
		byFvNum = 0;
		dwOAD = dwOADArray[byI];
		for( byK=0; byK<5; byK++ )//默认5个费率
		{
			dwOBIS = object2OAD((dwOAD+byK),FALSE);
			byPos = getObjPosition(dwOBIS,pApp,MSF_STOREDAY);
			if(!getOBISData(byBuf,tmpdata,byPos,wBufWpt))
				continue;
			byFvNum++;
			switch(HIWORD(dwOBIS))
			{
			case 0x0100:
				memset(&tTime,0,sizeof(TTime));
				tTime.wYear = MW(tmpdata[1],tmpdata[2]);
				tTime.Mon = tmpdata[3];
				tTime.Day = tmpdata[4];
				tTime.Hour= tmpdata[6];
				tTime.Min = tmpdata[7];
				dwData1 = Time2Sec(&tTime);
				data[len++] = dt_datetime_s;
				dtime.year  = tTime.wYear;
				dtime.month = tTime.Mon;
				dtime.day   = tTime.Day;
				dtime.hour  = tTime.Hour;
				dtime.minute = tTime.Min;
				dtime.second = 0;
				len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, dwOAD, data, len);
				break;
			case 0x0108:
			case 0x0208:
			case 0x0508:
			case 0x0608:
			case 0x0708:
			case 0x0808:
				dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
				dwData2 = MDW(tmpdata[4],tmpdata[5],tmpdata[6],tmpdata[7]);
				if(!_energycalcu(dwData1,dwData2,MSF_AP0,&dwValue64))
					break;
				if(byFvNum==1)
				{
					data[len++] = dt_array;
					data[len++] = 0;
				}
				data[len++] = dt_long64_unsigned;
				len	+= gdw698Buf_long64_unsigned(&data[len],&dwValue64,TD21);
				bRc = TRUE;
				break;
			case 0x0308:
			case 0x0408:
				dwData1 = MDW(tmpdata[0],tmpdata[1],tmpdata[2],tmpdata[3]);
				dwData2 = MDW(tmpdata[4],tmpdata[5],tmpdata[6],tmpdata[7]);
				if(!_energycalcu(dwData1,dwData2,MSF_AP0,&dwValue64))
					break;
				if(byFvNum==1)
				{
					data[len++] = dt_array;
					data[len++] = 0;
				}
				data[len++] = dt_long64;
				len	+= gdw698Buf_long64(&data[len],(DLONG*)&dwValue64,TD21);
				bRc = TRUE;
				break;
			default:break;
			}
			if(dwOAD==0x20210200)
				break;
		}
		if(bRc)
		{
			data[1] = byFvNum;
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, dwOAD, data, len);
		}
	}
	memset(byBuf,0,sizeof(byBuf));
	wBufWpt = 0;
}

void Rx_ReadReponse(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
//.TMDlmsFmRx *pRx = (TMDlmsFmRx *)pBuf;
uint8 *pApdu = pApp->AppRxBuf;
uint32 dwValH,dwValL;

	if(pApdu[2])//0-Data 1-data-access-error 当前只用这2种
		return;
	if((pApp->ReqDataType==0xFF)||(pApp->ReqDataType==MSF_CURVECFG)||(pApp->ReqDataType==MSF_STOREDAY)||(pApp->ReqDataType==MSF_Record))
	{//读长名短名映射表
		DealFollow(pFramePara,wMPNo,pBuf);
	}
	else if((pApp->ReqDataType >= MSF_UNIT_CI)&&(pApp->ReqDataType<=MSF_UNIT_XL))
	{
		TDataCfg *pDataCfg=pGetDataCfg();
		pDataCfg->byUnitValid[pApp->ReqDataType-MSF_UNIT_CI]=0;
		if(pApdu[3] == 0x02)
		{
			pDataCfg->byUnitValid[pApp->ReqDataType-MSF_UNIT_CI] = 1;//置量程标志有效
			pDataCfg->byUnit[pApp->ReqDataType-MSF_UNIT_CI] = pApdu[6];//单位是固定的,只读量程即可
		//	Trace("wType=%d  unit=%0x",pApp->ReqDataType,pApdu[6]);
		}
		if(pApp->ReqDataType==MSF_UNIT_XL)
		{//读取完毕
			pDataCfg->havecfg = TRUE;
		}
	}
	else if(pApp->ReqDataType == MSF_LOAD)
	{
		TDataCfg *pDataCfg=pGetDataCfg();
		if(pApdu[3]==0x06)
		{
			dwValL = MDW(pApdu[4],pApdu[5],pApdu[6],pApdu[7]);
			pDataCfg->byCurveGap = dwValL/60;
		}
		pApp->ReqDataType = MSF_CURVECFG;
	}
	else if((pApp->ReqDataType>=MSF_AP0)&&(pApp->ReqDataType<=MSF_R44))
	{//电度
		if(pApdu[3] == 0x14)
		{
			dwValH=MDW(pApdu[4],pApdu[5],pApdu[6],pApdu[7]);
			dwValL=MDW(pApdu[8],pApdu[9],pApdu[10],pApdu[11]);
		    writeDD(pFramePara,wMPNo,dwValH,dwValL);
		}
	}
	else if((pApp->ReqDataType>=MSF_VA)&&(pApp->ReqDataType<=MSF_PE))
	{//瞬时量
		if(pApdu[3] == 0x05)
		{
			dwValL = MDW(pApdu[4],pApdu[5],pApdu[6],pApdu[7]);
			writeYC(pFramePara,wMPNo,dwValL);
		}
	}
	else if((pApp->ReqDataType>=MSF_AP0XL)&&(pApp->ReqDataType<=MSF_RR0XLTM))
	{
		if(pApdu[3] ==0x05)
		{//需量
			pApp->XL.xlValue = MDW(pApdu[4],pApdu[5],pApdu[6],pApdu[7]);
		}
		else if(pApdu[3] == 0x09)
		{//需量时间
			pApp->XL.xlTime.wYear = MW(pApdu[5],pApdu[6]);
			pApp->XL.xlTime.Mon   = pApdu[7];
			pApp->XL.xlTime.Day   = pApdu[8];
			pApp->XL.xlTime.Hour  = pApdu[10];
			pApp->XL.xlTime.Min   = pApdu[11];
			pApp->XL.xlTime.Sec   = pApdu[12];
			pApp->XL.xlTime.wMSec = 0;
			writeXL(pPara,wMPNo);
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : SearchFrameDLMS
//	函数功能 : 判断帧合理性
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : HPARA hBuf
///////////////////////////////////////////////////////////////
uint32 SearchFrameDLMS(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMDlmsFmRx *pRxFm;
uint8 *pBuf=(uint8 *)hBuf;
uint16 wFmLen,wfs,wfsTmp;
uint32 dwRc,dwOffset=0,dwDataLen=dwLen;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_RX_SIZE)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		dwRc = SearchHead1(&pBuf[dwOffset],dwDataLen,0,COSEM_FLAG);
		if(dwRc)
		{
			dwOffset	+= dwRc;
			continue;
		}
		pRxFm	= (TMDlmsFmRx *)&pBuf[dwOffset];
		//检验帧长度是否合格
		wFmLen = MW(pRxFm->byLen[0],pRxFm->byLen[1]);
		wFmLen = (wFmLen&0x07FF) +2;
		if(wFmLen >= MAX_RX_SIZE)
		{
			dwOffset++;
			continue;
		}
		if(wFmLen > dwDataLen)
		{
			if(bForce)
			{
				dwOffset++;
				continue;
			}
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		if(pBuf[wFmLen-1] != COSEM_FLAG )
		{
			dwOffset++;
			continue;
		}
		//检验校验是否合格
		wfs = MW(pRxFm->byHCS[1],pRxFm->byHCS[0]);
		wfsTmp = fcs16(&pRxFm->byLen[0],8);
		if(wfsTmp != wfs)
		{
			dwOffset++;
			continue;
		}
		wfs = MW(pBuf[dwOffset+wFmLen-2],pBuf[dwOffset+wFmLen-3]);
		wfsTmp = fcs16(&pRxFm->byLen[0],wFmLen-4);
		if(wfs != wfsTmp)
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return (FM_OK | wFmLen);
	}
}

void DLMS_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
TMDlmsFmRx *pRx = (TMDlmsFmRx *)pBuf;
TSA tsa;
uint8 *pDataBuf=&pRx->byData[0];
uint16 wLen,wFrmType;
uint16 wI,wJ;
uint16 wAddr,wNo;

	wLen = MW(pRx->byLen[0],pRx->byLen[1]);
	wLen &= 0x07FF;
	wAddr = getDLMSAddr(pAddr);
	if(wAddr != MW(pRx->bySrcAddr[2],pRx->bySrcAddr[3]))
		return;
	memset(&tsa,0,sizeof(TSA));
	tsa.len = 5;
	memcpy(tsa.addr,pAddr,6);
	if(!TSA2MPSeqNo(&tsa,0,&wNo))
		return;
	if((pRx->byCtrl&BIT0)==0)
	{
		pApp->by_RRR_Seq++;
		if((pDataBuf[0] == 0xE6) && (pDataBuf[1] == 0xE7) && (pDataBuf[2] == 0))
		{
			pApp->wRxAppPtr	= (uint16)(wLen-10-3);//10:帧格式固定长度(不包括头尾),3:0xE6 0xE7 0x0的长度
			pApp->wRxAppRPtr = 0;
			memcpy(pApp->AppRxBuf,&pDataBuf[3],pApp->wRxAppPtr);
			pApp->byFirst = 1;
			wFrmType = MW(pDataBuf[3],pDataBuf[4]);
		}
		else
		{
			if(pApp->wRxAppRPtr)
			{
				for(wI=pApp->wRxAppRPtr,wJ=0;wI<pApp->wRxAppPtr;wI++,wJ++)
				{
					pApp->AppRxBuf[wJ]	= pApp->AppRxBuf[wI];
				}
				pApp->wRxAppPtr	= wJ;
			}
			else
				pApp->wRxAppPtr= 0;
			memcpy(&pApp->AppRxBuf[pApp->wRxAppPtr],&pDataBuf[0],(wLen-10));
			pApp->wRxAppPtr	+= (wLen-10);
			pApp->byFirst = 0;
		}
		if(pApp->wRxAppPtr > 3)
			pApp->wRxAppPtr	-= 2;//2字节数据校验
		else
			pApp->wRxAppPtr	= 0;//无数据
		if(pRx->byCtrl==0x30)
		{
			if(pBuf[31]==0x01 || pBuf[31]==0x02) //访问被拒绝
			{
				pApp->byStep = MSF_DISLINK;
				return;
			}
			if(pApp->byStep == MSF_APP)
			{
				pApp->wBaseAddr =MW(pBuf[wLen-3],pBuf[wLen-2]);//基地址
				if(!pApp->bLoadCfg)
				{
					pApp->bLoadCfg = TRUE;
					pApp->byStep = MSF_LOADCFG;
				}
			//	Trace("wBaseAddr=%x",pApp->wBaseAddr);
				return;
			}
		}
	}
	else
	{
		if(pRx->byCtrl==0x73)
			pApp->byStep = MSF_APP;
		else if((pRx->byCtrl&0x0F)==0x0F)
		{
		}
		else if((pRx->byCtrl&0x0F)==0x07)
		{
			pApp->byStep = MSF_DISLINK;
		}
		else if((pRx->byCtrl&0x0F)==0x01)
		{
			if(pApp->ReqDataType==0xFF)
				pApp->byStep = MSF_UNIT_CI;
			else
				pApp->byStep = 0xFF;
		}
		return;
	}

	if(pApp->byFirst)
	{
		switch(wFrmType)
		{
		case 0x0C01:Rx_ReadReponse(pPara,wNo,pBuf);break;
		case 0xC401:break;
		}
	}
	else
	{
		DealFollow(pFramePara,wNo,pBuf);
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : DLMS_TxNext
//	函数功能 : 读后续数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL DLMS_TxNext(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
TDataCfg *pDataCfg = pGetDataCfg();
TFramApp Para={0};
uint8 Buf[256]={0};
uint8 byI;
uint16 wSN1 = 0;
BOOL bRc = FALSE;

	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	*fNext	= 0;
	*pwFrameLen	= 0;
	Para.pTxBuff= Buf;
	if(pDataCfg->havecfg)
	{//配置成功后读数据
		for(byI=pApp->byRealNum;byI<pApp->byExpectNum;byI++)
		{
			pApp->ReqDataType += 1;
			if(get_sn(pApp->ReqDataType,&wSN1))
			{
				Para.wBufLen = Make_FrameI(pApp,&Para,wSN1);
				*fNext	= (uint32)DLMS_TxNext;
				bRc = TRUE;
				break;
			}
			else
			{
				if((pApp->byExpectNum-byI)==1)//最后一个费率没有,前面抄回的数据入库
				{
					uint16 wNo;
					if(TSA2MPSeqNo(pSa,0,&wNo))
						writeToDataBase(pFramePara,wNo);
				}
			}
		}
		if((pApp->ReqDataType==MSF_STOREDAY)||(pApp->ReqDataType==MSF_Record))
		{
			if(pApp->byStep==MSF_CONTINUE)
			{
				Para.wBufLen = Make_FrameRR(pApp,&Para);
				*fNext	= (uint32)DLMS_TxNext;
				bRc = TRUE;
			}
		}
		else if(pApp->ReqDataType==MSF_CURVECFG)
		{
			if(pApp->byStep==MSF_CONTINUE)
			{
				Para.wBufLen = Make_FrameRR(pApp,&Para);
				*fNext	= (uint32)DLMS_TxNext;
				bRc = TRUE;
			}
			else if(pApp->byStep==0xFF)
			{
				*fNext = 0;
			}
			else if(get_sn(MSF_LOAD,&wSN1))
			{
				Para.wBufLen = Make_FrameI(pApp,&Para,(uint16)(wSN1+0x08));
				*fNext	= (uint32)DLMS_TxNext;
				bRc = TRUE;
			}
		}
	}
	else
	{//建立链接后读取配置
		switch(pApp->byStep)
		{
		case MSF_LOADCFG:
			pApp->ReqDataType = 0xFF;
			Para.wBufLen = Make_FrameI(pApp,&Para,pApp->wBaseAddr);
			bRc = TRUE;
			break;
		case MSF_CONTINUE:
			Para.wBufLen = Make_FrameRR(pApp,&Para);
			bRc = TRUE;
			break;
		case MSF_UNIT_CI:
		case MSF_UNIT_U:
		case MSF_UNIT_I:
		case MSF_UNIT_P:
		case MSF_UNIT_Q:
		case MSF_UNIT_F:
		case MSF_UNIT_XL:
			{
				uint8 byCycNum;
				byCycNum = MSF_UNIT_XL - pApp->byStep +1;
				for(byI=0;byI<byCycNum;byI++)//循环的目的是因为有的项，可能不支持
				{
					if(pApp->byStep==MSF_UNIT_XL)//防止没用该配置,在此表示配置完成
						pDataCfg->havecfg = TRUE;
					if(get_sn(pApp->byStep,&wSN1))
					{
						pApp->ReqDataType = pApp->byStep;
						Para.wBufLen = Make_FrameI(pApp,&Para,(uint16)(wSN1+0x08));
						bRc = TRUE;
						pApp->byStep++;
						break;
					}
					else
						pApp->byStep++;
				}	
			}
			break;
		case MSF_DISLINK:
			Para.byCtrl = 0x53;
			bRc = TRUE;
		//	Trace("Disconnect in next");
			break;
		default:
			*fNext = 0;
			return FALSE;
		}
		*fNext = (uint32)DLMS_TxNext;
	}
	if(bRc)
		*pwFrameLen	= MakeHDLCFrame(pApp,pSa,&Para,pBuf);
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : DLMS_TxMonitor
//	函数功能 :
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL DLMS_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLMS *pApp=(TMDLMS *)pFramePara->App;
//.TDataCfg *pDataCfg = pGetDataCfg();
BOOL bRes=FALSE;
uint8 byI;
uint8 byType=0;
TFramApp Para={0};
uint8 Buf[256]={0};
uint16 wSN = 0;
uint32 dwOffset=0;
TTime tTime1,tTime2;

	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	*fNext	= 0;
	*pwFrameLen	= 0;
	Para.pTxBuff= Buf;
	switch(pApp->byStep)
	{
	case MSF_LINK:
		Para.byCtrl = 0x93;
		bRes = TRUE; break;
	case MSF_APP:
		Para.byCtrl = 0x10;
		Para.wBufLen = MakeLinkAPPFrame(pSa,Buf);
		if(!pApp->bLoadCfg)
			*fNext = (uint32)DLMS_TxNext;
		bRes = TRUE; break;
	case MSF_DISLINK:
		Para.byCtrl = 0x53;
	//	Trace("Disconnect");
		bRes = TRUE; break;
	default:break;
	}
	if(bRes)
	{
		*pwFrameLen	= MakeHDLCFrame(pApp,pSa,&Para,pBuf);
		return bRes;
	}
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if(pFramePara->dwMainOad == 0)
		{
			if(real_OAD2SN(pApp,pFramePara->txOads[byI],&wSN,&byType))
			{
				Para.wBufLen = Make_FrameI(pApp,&Para,wSN);
				dwOffset	= MakeHDLCFrame(pApp,pSa,&Para,pBuf);
				pApp->ReqDataType = byType;
				pApp->txOAD = pFramePara->txOads[byI];
				*fNext	= (uint32)DLMS_TxNext;
				pFramePara->realTxOadNum++;
			//	Trace("wsn=%x type=%d oad=%x",wSN,byType,pApp->txOAD);
				break;//只能读单个数据项
			}
			else//该OAD没有对应的DI
			{
				pFramePara->realTxOadNum++;
			}
		}
		else if((pFramePara->dwMainOad == 0x50020200)||(pFramePara->dwMainOad == 0x50030200))
		{//分钟冻结、小时冻结
			Sec2Time(pFramePara->dwDataSaveTime,&tTime1);
			Sec2Time((pFramePara->dwDataSaveTime+60),&tTime2);
			pFramePara->realTxOadNum++;
			if(get_sn(MSF_LOAD,&wSN))
			{
				pApp->ReqDataType = MSF_LOAD;
				if(pApp->byProfileStep==0)
				{
					pApp->byCurveNum = 0;
					Para.wBufLen = Make_FrameI(pApp,&Para,(uint16)(wSN+0x10));
					dwOffset	= MakeHDLCFrame(pApp,pSa,&Para,pBuf);
				}
				else if(pApp->byProfileStep == 1)
				{
					pApp->ReqDataType = MSF_Record;
					Para.wBufLen = Make_FrameProfile(pApp,&Para,wSN,&tTime1,&tTime2);
					dwOffset	= MakeHDLCFrame(pApp,pSa,&Para,pBuf);
					pFramePara->realTxOadNum = pFramePara->oadNum;
				}
				*fNext	= (uint32)DLMS_TxNext;
				break;
			}
		}
		else if(pFramePara->dwMainOad == 0x50040200)
		{//日冻结
			pFramePara->realTxOadNum++;
			if(get_sn(MSF_STOREDAY,&wSN))
			{
				pApp->ReqDataType = MSF_STOREDAY;
				if(pApp->byProfileStep==0)//读配置
				{
					pApp->byDayNum = 0;
					Para.wBufLen = Make_FrameI(pApp,&Para,(uint16)(wSN+0x08));
					dwOffset	 = MakeHDLCFrame(pApp,pSa,&Para,pBuf);
				}
				else if(pApp->byProfileStep==1)//读记录
				{
					GetTime(&tTime1);
					memcpy(&tTime2,&tTime1,sizeof(TTime));
					dwOffset = (Time2Min(&tTime1)/1440*1440 - 1);//23:59
					Min2Time(dwOffset,&tTime1);
					Para.wBufLen = Make_FrameProfile(pApp,&Para,wSN,&tTime1,&tTime2);
					dwOffset	 = MakeHDLCFrame(pApp,pSa,&Para,pBuf);
					pFramePara->realTxOadNum = pFramePara->oadNum;
				}
				*fNext	= (uint32)DLMS_TxNext;
				break;
			}
		}
	}
	*pwFrameLen	= (uint16)dwOffset;
	return (pFramePara->realTxOadNum != 0);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : DLMS_GetGyCfg
//	函数功能 : 兰吉尔DLMS规约初始化
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
///////////////////////////////////////////////////////////////
BOOL DLMS_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 1500;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 1500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 3000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMDLMS);
	return TRUE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : gy_DLMS
//	函数功能 : 兰吉尔DLMS
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年3月30日
//	返 回 值 : void
//	参数说明 : HPARA hPara
///////////////////////////////////////////////////////////////
void gy_DLMS(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)DLMS_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)DLMS_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)SearchFrameDLMS;
	pGyInfo->fTxMonitor	= (FB_HHHHH)DLMS_TxMonitor;
}
#endif

