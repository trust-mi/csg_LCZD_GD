///////////////////////////////////////////////////////////////
//	文 件 名 :MLcMonitor.c
//	文件功能 :回路巡检状态采集
//	作    者 : 蒋剑跃
//	创建时间 : 2021年9月27日
//	项目名称 ：Protocol
//	操作系统 :
//	备    注 : 该规约用到私有空间，上层不要清除私有空间数据，一个端口只启一个规约!!!!
//	历史记录： :
///////////////////////////////////////////////////////////////
#include <stdarg.h>
#include <stdio.h>
#include "hal.h"
#include "MLcMonitor.h"
#ifdef MD_MLCMONITOR
extern void String_Decrypt(uint8 *pBuffer, uint16 BufferLength);
///////////////////////////////////////////////////////////////
//	函 数 名 : TxFm698Read
//	函数功能 : 以698格式抄读数据
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月16日
//	返 回 值 : uint16
//	参数说明 : TSA *sa,
//				TGetPara *pPara,
///////////////////////////////////////////////////////////////
static uint16 _TxFmRead(uint16 oi,uint8 byShemeNo,uint8 *pOutBuf)
{
uint8 *pBuf=pOutBuf;
uint16 wLen=0,wTmp = 0;

	pBuf[wLen++] = 	OBJ_START_FLAG;
	wLen	+= 2;//跳过长度域
	pBuf[wLen++] =  BIT6|2;         //控制域
	pBuf[wLen++] =  byShemeNo++;
	pBuf[wLen++]	= 2; 	//读取请求
	pBuf[wLen++]	= HIBYTE(oi);
	pBuf[wLen++]	= LLBYTE(oi);

	pBuf[1]	= 3;
	pBuf[2]	= 0;
	//整包校验
	wTmp	= fcs16(&pBuf[1],(uint16)(wLen-1));
	pBuf[wLen++]	= LOBYTE(wTmp);
	pBuf[wLen++]	= HIBYTE(wTmp);
	pBuf[wLen++]	= 0x16;
	return wLen;
}

static BOOL _MLcMonitor_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 500;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 3000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMLcmonitor);
	return TRUE;
}

static uint32 _MLcMonitor_SearchOneFrame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{//搜索有效帧
uint32 dwRc = 0;
uint16 wAddLen = 0,wCheck=0;
uint8 *pbuf,*pAddCS;

	if(NULL != pdwOffset)
		*pdwOffset	= 0;
	if(dwLen < 20)
		return FM_LESS;
	//1、检验起始标识
	dwRc	= SearchHead1(hBuf,dwLen,0,OBJ_START_FLAG);
	if(dwRc)
		return FM_ERR | dwRc;
	//2、检验长度
	pbuf = (uint8*)hBuf;
	wAddLen = MW(pbuf[2],pbuf[1]);
	if((uint32)(wAddLen+8) > dwLen)
		return FM_LESS;
	wCheck = fcs16( (uint8*)(&pbuf[1]), (uint16)(wAddLen+4) ) ;
	pAddCS = &pbuf[wAddLen+5];
	if(wCheck != MW(pAddCS[1],pAddCS[0]) )
		return FM_ERR | (wAddLen+5);
	return FM_OK|(wAddLen+8);
}

static uint8 *_DataAlign_4(uint8 *inbuf, uint8 OneDataLen, uint8 num, uint32 *outbuf)
{
uint8 i;

	for (i=0; i<num; i++)
	{
		memcpy(&outbuf[i], inbuf, OneDataLen);
		inbuf += 5;
	}
	return inbuf;
}

void getOOP_TARUNMODE_T(uint8 *pDataBuf,OOP_TARUNMODE_T *pcfg)
{
uint8 *p = pDataBuf;
uint32 tmp32buf[3]; // 字节对齐
int i;

	// 属性3 工况信息（只读）::= array structure
	p += 2;//跳过控制域
	p += 1;

	// 电流回路状态（只读）::= enum
	pcfg->loopstat.nNum = *p++;
	for (i=0; i<3; i++)
	{
		p += 2;
		pcfg->loopstat.loopstat[i] = *p;
		p += 1;
	}
	p += 2; // 跳过	 待标量
	// 温度（只读）::= double-long-unsigned
	p += 1;
	pcfg->temperature.nNum = *p;

	p += 2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i<3; i++)
	{
		pcfg->temperature.temp[i] = tmp32buf[i];
	}

	// 频率最大值（只读）::= double-long-unsigned
	pcfg->freq_max.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->freq_max.freq[i] = tmp32buf[i];
	}
	// 频率最小值（只读）::= double-long-unsigned
	pcfg->freq_min.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->freq_min.freq[i] = tmp32buf[i];
	}
	// 工频电流有效值（只读）::= double-long-unsigned
	pcfg->workcur_valid.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->workcur_valid.curval[i] = tmp32buf[i];
	}
	// 第一组阻抗频率（只读）::= array double-long-unsigned
	pcfg->impe_freq_1.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_freq_1.impefreq[i] = tmp32buf[i];
	}
	// 第一组阻抗模值（只读）::= array double-long-unsigned
	pcfg->impe_val_1.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_val_1.impeval[i] = tmp32buf[i];
	}
	// 第一组阻抗角度（只读）::= array double-long-unsigned
	pcfg->impe_ang_1.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_ang_1.impeang[i] = tmp32buf[i];
	}
	 // 第二组阻抗频率（只读）::= array double-long-unsigned
	pcfg->impe_freq_2.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_freq_2.impefreq[i] = tmp32buf[i];
	}

	// 第二组阻抗模值（只读）::= array double-long-unsigned
	pcfg->impe_val_2.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_val_2.impeval[i] = tmp32buf[i];
	}
	// 第二组阻抗角度（只读）::= array double-long-unsigned
	pcfg->impe_ang_2.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_ang_2.impeang[i] = tmp32buf[i];
	}
	 // 第三组阻抗频率（只读）::= array double-long-unsigned
	pcfg->impe_freq_3.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_freq_3.impefreq[i] = tmp32buf[i];
	}
	// 第三组阻抗模值（只读）::= array double-long-unsigned
	pcfg->impe_val_3.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_val_3.impeval[i] = tmp32buf[i];
	}
	// 第三组阻抗角度（只读）::= array double-long-unsigned
	pcfg->impe_ang_3.nNum = *p;
	p +=2;
	p = _DataAlign_4(p, 4, 3, tmp32buf);
	for (i=0; i< 3; i++)
	{
		pcfg->impe_ang_3.impeang[i] = tmp32buf[i];
	}
}

static BOOL _IsACSupply(void)
{//查询电源状态
	static struct tag_POWER_DEVICE * powerfd = NULL;
	int status = 0,rec=-1;
 #if MOS_LINUX
	SM_P(MPV_BSP);
	if(powerfd == NULL)
		powerfd = (struct tag_POWER_DEVICE *)hal_device_get(HW_DEVICE_ID_POWER);
	if(NULL != powerfd)
	{
		rec = powerfd->power_power_state_get(powerfd,POWER_MAIN,&status);
		if(rec<0)
		{
			hal_device_release((struct tag_HW_DEVICE*)powerfd);
			powerfd = NULL;
		}
	}
	SM_V(MPV_BSP);
 #else
	status	= 1;
 #endif
	return (status != 0);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _MLcMonitor_RxMonitor
//	函数功能 : 接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月13日
//	返 回 值 : void
//	参数说明 : HPARA pPara
///////////////////////////////////////////////////////////////
static void _MLcMonitor_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMLcmonitor *pApp=(TMLcmonitor *)pFramePara->App;
uint8 *pDataAPDU = &pBuf[5]; // 跳过帧头1长度2控制2
uint16 WOI = MW((uint8)pDataAPDU[1],(uint8)pDataAPDU[2]);
uint16 MsgLen = MW((uint8)pBuf[2],(uint8)pBuf[1]);
uint8 *pDataBuf,byNum=0;
uint16 i,byLen = 0;
OOP_CT_INFO CT_info={0};
OOP_TARUNMODE_T pcfg={0};

	if(pBuf[0]!=0x68)
		return;
	if(pDataAPDU[0]!=0x82)
		return;
	if( pDataAPDU[3] !=1 )
		return;
	if(MsgLen<32)
		return;

#if MOS_LINUX
	String_Decrypt(&pDataAPDU[4],MsgLen-3);
#endif
	switch(WOI)
	{
	case 0x9000://回路状态巡检模块工况信息
		pDataBuf = &pDataAPDU[4];
		if(pDataBuf[byLen++]==2 )
		{
			OOP_LOOPSTAT_T lcStatus;
			uint32 impeval,curval[3];
			getOOP_TARUNMODE_T(pDataBuf,&pcfg);
			byLen++;
			byLen++; //array
			byNum = pDataBuf[byLen++];
			lcStatus.nNum = byNum;			
			// 处理电流回路状态量
			for (i=0;i<min(3,byNum);i++)
			{
				byLen++; //09
				byLen++; //01
				pApp->Status[i] = pDataBuf[byLen++];
				//printf("_IsACSupply() = %d \n",_IsACSupply());
				if(pApp->Status[i] == 0 && (_IsACSupply()) )
				{//正常
					impeval	= SwapDWord(pcfg.impe_val_3.impeval[i]);
					curval[0]= SwapDWord(pcfg.workcur_valid.curval[0]);
					curval[1]= SwapDWord(pcfg.workcur_valid.curval[1]);
					curval[2]= SwapDWord(pcfg.workcur_valid.curval[2]);
					//printf("impeval:= %d %d %d %d [%d] %d \n",impeval,curval[0],curval[1],curval[2],pApp->Status[i],pFramePara->wReqType);
					if((impeval < 50)
						&&(curval[0] < 25)&&(curval[1] < 25)&&(curval[2] < 25))
					{
						if ( !(pFramePara->wReqType==100 && i==1) )
							pApp->Status[i]	= 2;
						//printf("change !!!!!! %d \n\n",pApp->Status[i]);
					}
				}
				if( pApp->Status[i] == 6 )
					pApp->Status[i] = 3;
                if ( pApp->Status[i] > 3 )
				{
					pApp->Status[i] = 0;
				}
				lcStatus.loopstat[i] = pApp->Status[i];
				if(pApp->Status[i] != (pApp->Status[i+5]))
				{
					pApp->bSave = TRUE;
					pApp->Status[i+5] = (pApp->Status[i]);
					//byStaticNum = 0;
					pApp->tmpRecordNum = 0;
				}
				else
					pApp->tmpRecordNum++;
			}
			//三相相同 算稳定一次
			if(pApp->bSave && pApp->tmpRecordNum>=6) //2020.12.30 日 	if(bSave && tmpNum>=3)
			{
				//._RxMonitor_TAs(pDataBuf);
				DB_Write_Normal(0, 0x40400300, &pcfg, sizeof(OOP_TARUNMODE_T));
				DB_Write_Normal(0,0x20500200, &lcStatus, sizeof(OOP_LOOPSTAT_T));
				pApp->bSave = FALSE;
				pApp->tmpRecordNum = 0;
			}
		}
		break;
	case 0x9001://回路状态巡检模块事件发生时工况信息
	    break;
	case 0x9002://回路状态巡检模块运行信息
	    break;
	case 0x9003://回路状态巡检模块运行信息
		byLen = 4;
		if (pDataAPDU[byLen++] != dt_array)
			return;
		CT_info.nNum = pDataAPDU[byLen++];
        for(i=0; i < min(4,CT_info.nNum); i++)
		{//02 08
		    if (pDataAPDU[byLen++] != dt_structure)
				return;
			if (pDataAPDU[byLen++] != 0x08)
				return;
            //24 型号
			if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			CT_info.ctINFO[i].CTId.nNum = pDataAPDU[byLen++];
			byLen += CT_info.ctINFO[i].CTId.nNum;
			//6 互感器ID
			if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			CT_info.ctINFO[i].CTId.nNum = pDataAPDU[byLen++];
     		memcpy(CT_info.ctINFO[i].CTId.value,&pDataAPDU[byLen], min(CT_info.ctINFO[i].CTId.nNum,48));
			byLen += CT_info.ctINFO[i].CTId.nNum;
            //4 厂商代码
            if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			CT_info.ctINFO[i].manuf.nNum = pDataAPDU[byLen++];
     		memcpy(CT_info.ctINFO[i].manuf.value,&pDataAPDU[byLen], min(CT_info.ctINFO[i].manuf.nNum,32));
			byLen += CT_info.ctINFO[i].manuf.nNum;
            //4  软件版本号
    		if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			byNum = pDataAPDU[byLen++];
			CT_info.ctINFO[i].nSoftVer.nNum = byNum;
			memcpy(CT_info.ctINFO[i].nSoftVer.value,&pDataAPDU[byLen], min(CT_info.ctINFO[i].nSoftVer.nNum,32));
			//CT_info.ctINFO[i].nSoftVer = MDW(pDataAPDU[byLen]-0x30,pDataAPDU[byLen+1]-0x30,pDataAPDU[byLen+2]-0x30,pDataAPDU[byLen+3]-0x30);
			byLen += byNum;
            //6 软件版本日期
            if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			CT_info.ctINFO[i].softDate.nNum = pDataAPDU[byLen++];
     		memcpy(CT_info.ctINFO[i].softDate.value,&pDataAPDU[byLen], min(CT_info.ctINFO[i].softDate.nNum,32));
			byLen += CT_info.ctINFO[i].softDate.nNum;
            //4 硬件版本号
            if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			byNum = pDataAPDU[byLen++];
			CT_info.ctINFO[i].nHardVer.nNum = byNum;
			memcpy(CT_info.ctINFO[i].nHardVer.value,&pDataAPDU[byLen], min(CT_info.ctINFO[i].nHardVer.nNum,32));
			//CT_info.ctINFO[i].nHardVer = MDW(pDataAPDU[byLen]-0x30,pDataAPDU[byLen+1]-0x30,pDataAPDU[byLen+2]-0x30,pDataAPDU[byLen+3]-0x30);
			byLen += byNum;
			//6 硬件版本日期
            if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			CT_info.ctINFO[i].hardDate.nNum = pDataAPDU[byLen++];
     		memcpy(CT_info.ctINFO[i].hardDate.value,&pDataAPDU[byLen], min(CT_info.ctINFO[i].hardDate.nNum,32));
			byLen += CT_info.ctINFO[i].hardDate.nNum;
	        //8 厂商扩展信息
            if (pDataAPDU[byLen++] != dt_visible_string )
                 return;
			byNum = pDataAPDU[byLen++];
			byLen += byNum;
		}
		if(memcmp(&pApp->CT_info,&CT_info,sizeof(OOP_CT_INFO))!=0)
		{
			memcpy(&pApp->CT_info,&CT_info,sizeof(OOP_CT_INFO));
			DB_Write_Normal(0,0x40400500, &CT_info, sizeof(OOP_CT_INFO));
		}
	    break;
	default:
	    break;
	}
}

static BOOL _MLcMonitor_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMLcmonitor *pApp=(TMLcmonitor *)pFramePara->App;
uint32 dwOffset=0;
uint8 byI;

	if(NULL != fNext)
		*fNext	= 0;
	pFramePara->realTxOadNum	= 0;
	if(pFramePara->dwMainOad == 0)
	{
		for(byI=0;(byI<pFramePara->byMaxFrame)&&(byI<pFramePara->oadNum);byI++)
		{
			dwOffset	+= _TxFmRead((uint16)pFramePara->txOads[byI],pApp->byShemeNo,&pBuf[dwOffset]);
			pApp->byShemeNo++;
		}
		pFramePara->realTxOadNum	= byI;
	}
	*pwFrameLen	= dwOffset;
	return (dwOffset != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : gy_MLcMonitor
//	函数功能 : 回路巡检模块客户端接口
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : void
//	参数说明 : HPARA hPara
///////////////////////////////////////////////////////////////
void gy_MLcMonitor(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)_MLcMonitor_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)_MLcMonitor_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)_MLcMonitor_SearchOneFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)_MLcMonitor_TxMonitor;
}
#endif
