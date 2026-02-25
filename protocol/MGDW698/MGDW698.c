///////////////////////////////////////////////////////////////
//	文 件 名 :MGDW698.c
//	文件功能 :698客户端(整包下发(发送缓冲区小于对方的最大接收缓冲区)和分帧下发)
//	作    者 : 蒋剑跃
//	创建时间 : 2017年6月27日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 : 采集一个测量点的所有任务数据,任务的最小判断时间为1分钟,当前未实现链路层分帧
//  曲线采集按时间段，一次４个点（对２次采集之间小于４个点的按实际点来采，补采按冻结时间点来采）
//	历史记录： :
// 2021.10.9 马玉可 扩充江苏点名上报
// 2021.10.16 马玉可 采用甘肃实时转冻结规约不抄
// 2022.10.31 马玉可 对量测开关（698规约、用户类型71~73）不验证MAC
///////////////////////////////////////////////////////////////
#include "MGDW698.h"
#ifdef MD_MGDW698
#include "Esam.h"
extern uint32 objGetFrameSize( TFrame698_FULL_BASE *pAfnBase );
extern void BrostTimeCheck(uint16 wMPNo,uint32 dwSecs);
extern void set_mp_safemode(uint16 wMPNo,BOOL bUse);
extern void write_mp_meterno(uint16 wMPNo,uint8 *meterno);
extern BOOL SafeModeIsInit(uint16 wMPNo);
extern void getRandom(uint8 *Rand);
extern BOOL IsUseSafeMode(uint16 wMPNo);
extern BOOL get_mp_meterno(uint16 wMPNo,uint8 *meterno);
extern void GetRelateExtendAddr(TSA *pSoutsa,TSA *pDesTsa);
extern uint32 Meter_auth(uint8 *pDataBuf,uint16 wDataLen,uint8 *rand,uint16 randNum,uint8 *RxSecBuf);
extern uint16 TESAM_BroadCastData(uint8 *pAddr,uint8 *pbyRand,uint32 dwBoradNum,uint8 *pSend,uint16 wDataLen,uint8 *pSecData);
extern uint16 TESAM_BroadCastMac(uint8 *pAddr,uint8 *pbyRand,uint8 *pSend,uint16 wDataLen,uint8 *pSecData);
extern void write_mp_startUpdateData(uint16 wMPNo,OOP_OCTETVAR64_T *pData);
extern BOOL gdw698_write_recordEx(uint16 wMPNo,uint32 dwBeginTime,uint32 dwSuccessTime, uint32 dwSaveTime,uint32 mainOAD,uint32 *psubOAD,uint32 dwOadNum,HPARA hPARA,uint32 dwLen);
extern uint32  data2db_chanager(uint32 oad,uint8 *pData,uint32 wDataLen);

static uint32 _get_OAD_data_len(uint8 *pOut)
{
uint32 dwRealLen=0;
uint8 choice;

	dwRealLen+= objGetDataLen(dt_OAD,&pOut[dwRealLen],MAX_NUM_NEST);
	choice	= pOut[dwRealLen++];
	if(choice == 0)
		dwRealLen+= objGetDataLen(dt_DAR,&pOut[dwRealLen],MAX_NUM_NEST);
	else if(choice == 1)
		dwRealLen+= objGetDataLen((OBJ_DATA_TYPE)pOut[dwRealLen],&pOut[dwRealLen+1],MAX_NUM_NEST)+1;
	else
		dwRealLen= NOVALID_LEN;
	return dwRealLen;
}

static uint32 _get_REC_data_len(uint8 *pOut)
{
uint32 dwRealLen=0,i,num,j,dwCSDNum;
uint8 choice;

	dwRealLen	+= objGetDataLen(dt_OAD,&pOut[dwRealLen],MAX_NUM_NEST);
	dwCSDNum	= get_csd_num_of_RCSD(&pOut[dwRealLen]);
	dwRealLen	+= objGetDataLen(dt_RCSD,&pOut[dwRealLen],MAX_NUM_NEST);
	choice		= pOut[dwRealLen++];
	if(choice == 0)
		dwRealLen+= objGetDataLen(dt_DAR,&pOut[dwRealLen],MAX_NUM_NEST);
	else if(choice == 1)
	{
		dwRealLen	+= gdw698Buf_Num(&pOut[dwRealLen],&num,TD12);
		if(num>100) num =100;
		for(i=0;i<num;i++)
		{
			for(j=0;j<dwCSDNum;j++)
				dwRealLen+= objGetDataLen((OBJ_DATA_TYPE)pOut[dwRealLen],&pOut[dwRealLen+1],MAX_NUM_NEST)+1;
		}
	}
	else
		dwRealLen= NOVALID_LEN;
	return dwRealLen;
}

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
uint16 TxFm698Read(TSA *sa,TGetPara *pPara,BOOL bAddFix,uint8 *pOutBuf)
{
uint8 *pBuf;
uint8 *pOut;
uint32 dwAPDULen=0;
uint16 wLen,wOffset=0,wI;
uint8 Head[10];
#define LEN_0xFE	4

	if(bAddFix)
	{
		memset(pOutBuf,0xFE,LEN_0xFE);
		pBuf= &pOutBuf[LEN_0xFE];
	}
	else
		pBuf= &pOutBuf[0];
#if(VER_2022)
	wLen	= Make698FrameHead(sa,pBuf,sa->vxd,0);
#else		
	wLen	= Make698FrameHead(sa,pBuf,0,0);
#endif	
	pOut	= &pBuf[wLen];
	pOut[dwAPDULen++]	= GET_Request;
	pOut[dwAPDULen++]	= pPara->byType;
	pOut[dwAPDULen++]	= 0; //PIID
	switch(pPara->byType)
	{
	case 2://请求多个OAD
	case 4://请求多个REC
		pOut[dwAPDULen++]	= (uint8)pPara->wNum;
		break;
	}
	memcpy(&pOut[dwAPDULen],pPara->pTxBuff,pPara->wBufLen);
	dwAPDULen	+= pPara->wBufLen;
	pOut[dwAPDULen++]	= 0; //无时间标签
	if(pPara->bUseSafeMode)
	{//明文+随机数
		Head[wOffset++] = Security_Request;
		Head[wOffset++] = 0;
		wOffset	+= gdw698Buf_Num(&Head[wOffset],&dwAPDULen,TD21);
		//调整APDU插入安全报文
		for(wI=0;wI<dwAPDULen;wI++)
			pOut[dwAPDULen-1-wI+wOffset]	= pOut[dwAPDULen-1-wI];
		memcpy(pOut,Head,wOffset);
		dwAPDULen	+= wOffset;
		pOut[dwAPDULen++]	= 1;//随机数
		pOut[dwAPDULen++]	= 16;//随机数长度
		memcpy(&pOut[dwAPDULen],pPara->Rand,16);
		dwAPDULen	+= 16;
	}
	wLen = (uint16)Add698FrameTail(pBuf,(uint8)(PRM | 3),(uint16)(dwAPDULen+wLen-1));
	if(bAddFix)
		wLen	+= LEN_0xFE;
	return wLen;
}

uint16 TxFm698Action(TSA *sa,TGetPara *pPara,uint8 *pOutBuf)
{
uint8 *pBuf;
uint8 *pOut;
uint32 dwAPDULen=0;
uint16 wLen;

	pBuf = &pOutBuf[0];
	wLen = Make698FrameHead(sa,pBuf,sa->vxd,0);
	pOut = &pBuf[wLen];
	pOut[dwAPDULen++] = ACTION_Request;
	pOut[dwAPDULen++] = pPara->byType;
	memcpy(&pOut[dwAPDULen],pPara->pTxBuff,pPara->wBufLen);
	dwAPDULen += pPara->wBufLen;
	pOut[dwAPDULen++] = 0; //无时间标签

	wLen = (uint16)Add698FrameTail(pBuf,(uint8)(PRM | 3),(uint16)(dwAPDULen+wLen-1));
	return wLen;
}

uint16 TxFm698Session(TSA *sa,TGetPara *pPara,uint8 *pOutBuf)
{
uint8 *pBuf;
uint8 *pOut;
uint32 dwAPDULen=0,tmp2=1800;
uint16 wLen,tmp=2075;

	pBuf = &pOutBuf[0];
	wLen = Make698FrameHead(sa,pBuf,sa->vxd,0);
	pOut = &pBuf[wLen];
	pOut[dwAPDULen++] = 2; //应用连接
	pOut[dwAPDULen++] = 0; //pid
	pOut[dwAPDULen++] = 0;
	pOut[dwAPDULen++] = 1;
	memset(&pOut[dwAPDULen],0,24);
	dwAPDULen += 24;
	dwAPDULen	+= gdw698Buf_long_unsigned(&pOut[dwAPDULen],&tmp,TD21);
	dwAPDULen	+= gdw698Buf_long_unsigned(&pOut[dwAPDULen],&tmp,TD21);
	pOut[dwAPDULen++] = 1;
	dwAPDULen	+= gdw698Buf_long_unsigned(&pOut[dwAPDULen],&tmp,TD21);
	dwAPDULen	+= gdw698Buf_double_long_unsigned(&pOut[dwAPDULen],&tmp2,TD21);
	pOut[dwAPDULen++] = 2;
	memcpy(&pOut[dwAPDULen],pPara->pTxBuff,pPara->wBufLen);
	dwAPDULen += pPara->wBufLen;
	pOut[dwAPDULen++] = 0;
	wLen = (uint16)Add698FrameTail(pBuf,(uint8)(PRM | 3),(uint16)(dwAPDULen+wLen-1));
	return wLen;
}

uint16 TxFm698Secuity(TSA *sa,TGetPara *pPara,uint8 *pOutBuf)
{
uint8 *pBuf;
uint8 *pOut;
uint32 dwAPDULen=0;
uint16 wLen;

	pBuf = &pOutBuf[0];
	wLen = Make698FrameHead(sa,pBuf,sa->vxd,0);
	pOut = &pBuf[wLen];
	pOut[dwAPDULen++] = Security_Request;
	pOut[dwAPDULen++] = pPara->byType;
	memcpy(&pOut[dwAPDULen],pPara->pTxBuff,pPara->wBufLen);
	dwAPDULen += pPara->wBufLen;

	wLen = (uint16)Add698FrameTail(pBuf,(uint8)(PRM | 3),(uint16)(dwAPDULen+wLen-1));
	return wLen;
}

uint16 TxFm698BufSecuity(TSA *sa,uint8 *pPara,uint16 wBufLen,uint8 *pOutBuf)
{
uint8 *pBuf;
uint8 *pOut;
uint32 dwAPDULen=0;
uint16 wLen;

	pBuf = &pOutBuf[0];
	wLen = Make698FrameHead(sa,pBuf,sa->vxd,0);
	pOut = &pBuf[wLen];
	pOut[dwAPDULen++] = Security_Request;
	pOut[dwAPDULen++] = 1;
	memcpy(&pOut[dwAPDULen],pPara,wBufLen);
	dwAPDULen += wBufLen;

	wLen = (uint16)Add698FrameTail(pBuf,(uint8)(PRM | 3),(uint16)(dwAPDULen+wLen-1));
	return wLen;
}

uint16 TxFm698BroadSec(TSA *sa,uint8 bySafeFlag,uint8 *pTxBuff,uint16 wDataLen,uint8 *pOutBuf)
{
uint8 *pBuf;
uint8 *pOut;
uint32 dwAPDULen=0;
uint16 wTmpLen=0,wLen=0;
uint8 tmpOut[512];

	pBuf = &pOutBuf[0];
	wLen = Make698FrameHead(sa,pBuf,sa->vxd,0);
	pOut = &pBuf[wLen];
	tmpOut[wTmpLen++] = ACTION_Request;
	tmpOut[wTmpLen++] = 1;
	tmpOut[wTmpLen++] =  0;
	memcpy(&tmpOut[wTmpLen],pTxBuff,wDataLen);
	wTmpLen += wDataLen;
	tmpOut[wTmpLen++] = 0; //无时间标签

	if(bySafeFlag)
	{
		uint32 dwBoradNum = 200;
		uint16 macLen=0;
		uint8 pbyRand[16],secData[256],mac[8];
		TSysPara *pSyspara=pGetSysCfgPara();
		pOut[dwAPDULen++] = Security_Request;
		pOut[dwAPDULen++] = 1;
		wDataLen = TESAM_BroadCastData( pSyspara->sysAddr.addr,pbyRand,dwBoradNum,tmpOut,wTmpLen,secData);
		macLen = TESAM_BroadCastMac(pSyspara->sysAddr.addr,pbyRand,secData,wDataLen,mac);
		if(macLen!=4)
            return 0;
		pOut[dwAPDULen++]	= (uint8)wDataLen; //长度20
		memcpy(&pOut[dwAPDULen],&secData[0],wDataLen);
		dwAPDULen += wDataLen;
		pOut[dwAPDULen++] = 0;//SID
		pOut[dwAPDULen++] = 0x80;
		pOut[dwAPDULen++] = 0x1E;
		pOut[dwAPDULen++] = 0x40;
		pOut[dwAPDULen++] = 0x0A;
		pOut[dwAPDULen++] = 19;//13 00 XX
		pOut[dwAPDULen++] = (wDataLen+16+1+4)/256;
		pOut[dwAPDULen++] = (wDataLen+16+1+4)%256;
		memcpy(&pOut[dwAPDULen],pbyRand,16);
		dwAPDULen += 16;
		pOut[dwAPDULen++] = 1;
		pOut[dwAPDULen++] = 4;
		memcpy(&pOut[dwAPDULen],mac,4);
		dwAPDULen += 4;
	}
	else
	{
		memcpy(pOut,tmpOut,wTmpLen);
		dwAPDULen = wTmpLen;
	}
	wLen = (uint16)Add698FrameTail(pBuf,(uint8)(PRM | 3),(uint16)(dwAPDULen+wLen-1));
	return wLen;
}

static BOOL gdw698M_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 500;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 1000;	//字符最大间隔
	pCfg->dwRxDelayMax	= 5000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMGDW698);
	return TRUE;
}

static BOOL _decryp_Frame(uint16 wMPNo,TSA *ptsa,HPARA hPara,uint8 *pDataAPDU)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)hPara;
TMGDW698 *p=(TMGDW698 *)pFramePara->App;
uint32 dwNum;
uint16 wOffset=1,wI;
uint8 byChoice;
BOOL bRc=FALSE;
uint8 meter_num[10]={0};
#if(!MOS_MSVC)
TDataCjPara *pDataCjPara;
#endif

	byChoice	= pDataAPDU[wOffset++];
	switch(byChoice)
	{
	case 0://明文+MAC
		wOffset	+= (uint16)gdw698Buf_Num(&pDataAPDU[wOffset],&dwNum,TD12);
		if(dwNum < 2048)
		{//485采表数据的最长
		#if(!MOS_MSVC)
			if(pDataAPDU[wOffset+dwNum] 
				&& ((pFramePara->byUsrType<71) || (pFramePara->byUsrType>73))
				&& (pFramePara->dwMainOad != 0xDF620302))//事件上报抄读时不验证MAC
			{//有mac 类型71—73是量测开关,没有ESAM故不验证
				for(wI=0;wI<4;wI++)
					pDataAPDU[wOffset+dwNum+wI]	= pDataAPDU[wOffset+dwNum+wI+3];
				get_mp_meterno(wMPNo,meter_num);

				bRc	= TRUE;	
				pDataCjPara	= pGetDataCjPara();				
				if(pDataCjPara->byMacCheck)
				{				
					if(!TESAM_VerifyMeterMAC(meter_num,p->Rand,&pDataAPDU[wOffset],(uint16)(dwNum+4)))
					{
						bRc = FALSE;
						if(pFramePara->byExtFunc&BIT4)
						{
							meter_num[2] = 0;
						}
						else
						{
							uint8 addLen= ptsa->len+1;
							if(addLen>=8)
								addLen = 8;
							for(wI=0;wI<addLen;wI++)
								meter_num[8-addLen+wI] = ptsa->addr[wI];
						}
						if(TESAM_VerifyMeterMAC(meter_num,p->Rand,&pDataAPDU[wOffset],(uint16)(dwNum+4)))
						{
							bRc = TRUE;
							write_mp_meterno(wMPNo,meter_num);
						}
					}
				}
			}
			else
		#endif
				bRc	= TRUE;
		}
		if(bRc)
		{
			for(wI=0;(wI<dwNum);wI++)
				pDataAPDU[wI]	= pDataAPDU[wOffset+wI];
		}
		break;
	case 1://密文+MAC
		wOffset	+= (uint16)gdw698Buf_Num(&pDataAPDU[wOffset],&dwNum,TD12);
		if(dwNum < 512)
		{//485采表数据的最长
		#if(!MOS_MSVC)
			if(pDataAPDU[wOffset+dwNum])
			{//有mac
				for(wI=0;wI<4;wI++)
					pDataAPDU[wOffset+dwNum+wI]	= pDataAPDU[wOffset+dwNum+wI+3];
				dwNum = Meter_DataResult(p->tMeterPara.secMeterKey.value,p->tMeterPara.secMeterKey.nNum,&pDataAPDU[wOffset],(uint16)(dwNum+4),3,&pDataAPDU[wOffset]);
			}
			else
			{
				
				dwNum	= Meter_DataResult(p->tMeterPara.secMeterKey.value,p->tMeterPara.secMeterKey.nNum,&pDataAPDU[wOffset],(uint16)(dwNum),2,&pDataAPDU[wOffset]);
			}
			if(dwNum>8)
				bRc = TRUE;
		#endif
		}
		if(bRc)
		{
			for(wI=0;(wI<dwNum);wI++)
				pDataAPDU[wI]	= pDataAPDU[wOffset+wI];
		}
		break;
	case 2:
		Trace("Dar = %d ",pDataAPDU[wOffset]);
		bRc	= FALSE;
		break;
	}
	return bRc;
}

uint16 rx_OAD_Reponse(uint16 wMPNo,uint8 byType,HPARA *pPara,uint8 *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *p=(TMGDW698 *)pFramePara->App;
uint32 oadd,Num,dataLen,Len=0;
uint16 wLen=0,wRc=_get_OAD_data_len(pData);
uint8 choice,MeterNo[8]={0};
uint8 OldValue[512]={0},byI,TmpBuf[512];
DATETIME_S dt_time;
TTime tTime;

	wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
	choice	= pData[wLen++];
	if(choice == 0)
	{
		if(p->SafeModeStep == 0x5a)
		{//安全模式应答错误的情况
			//.if(oadd == 0xF1010200)
			{//是否启用安全模式
				set_mp_safemode(wMPNo,FALSE);
			}
		}
		else if(pData[wLen++]==0xFF) //应答其他错误 按成功处理
			pFramePara->rxValid	= 1;
	}
	else
	{
		if((p->SafeModeStep == 0x5A)&&(oadd == 0xF1010200))
		{//安全模式是否启用
			if(pData[wLen+1])
				set_mp_safemode(wMPNo,TRUE);
			else
				set_mp_safemode(wMPNo,FALSE);
			return wRc;
		}
		else if((p->SafeModeStep == 0x5A)&&(oadd == 0x40020200))
		{
			if(pData[wLen++] == dt_octet_str)
			{
				wLen	+= gdw698Buf_Num(&pData[wLen],&Num,TD12);
				if(Num > 8)
					Num	= 8;
				memcpy(&MeterNo[8-Num],&pData[wLen],Num);
				write_mp_meterno(wMPNo,MeterNo);
				set_mp_safemode(wMPNo,TRUE); //698默认开启加密
			}
			return wRc;
		}
		dataLen = objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
		if(pFramePara->dwMainOad == 0)
		{
			if(oadd == 0x40000200)
			{
				TTime tMeterTime;
				DATETIME_S dTime;
				gdw698buf_DATETIME_S(&pData[wLen+1],&dTime,TD12);
				DATETIME_S_Time(&dTime,&tMeterTime,TD12);
				BrostTimeCheck(wMPNo,Time2Sec(&tMeterTime));
			}
			pFramePara->rxValid	= 1;
		#if(VER_2022)
			if(byType)
			{//由上层统一写
				p->OadList[p->byOadNum++]	= oadd;
				p->DataBuf[0]++;				
				memcpy(TmpBuf,&pData[wLen], dataLen);
				dataLen	= data2db_chanager(oadd,TmpBuf,dataLen);
				p->wDataWPtr	+= gdw698Buf_Num(&p->DataBuf[p->wDataWPtr],&dataLen,TD21);
				memcpy(&p->DataBuf[p->wDataWPtr],TmpBuf,dataLen);
				p->wDataWPtr	+= dataLen;
			}else
		#endif
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, oadd, &pData[wLen], dataLen);		
		}
		else if(pFramePara->byReal_Frz && ((pFramePara->dwMainOad == 0x50020200)
			||(pFramePara->dwMainOad == 0x50030200)
			||(pFramePara->dwMainOad == 0x50040200)
			||(pFramePara->dwMainOad == 0x50050200)))
		{//对实时转分钟冻结
			//写冻结时标
			pFramePara->rxValid	= 1;
			if(p->byFreshFrzTime == 0)
			{//一轮接收只写一次
				Len	 = 0;
				p->byFreshFrzTime	= 1;
				if(pFramePara->dwMainOad == 0x50040200)
				{
					Num = abs(pFramePara->dwDataReqTime-pFramePara->dwDataSaveTime);
					if(Num==60)//上日23:59
						Num = pFramePara->dwDataSaveTime + 60;
					else if(Num==86400)//上日00:00
						Num = pFramePara->dwDataSaveTime + 86400;
					else
						Num = pFramePara->dwDataSaveTime;
				}
				else
					Num = pFramePara->dwDataSaveTime;
				Sec2Time(Num,&tTime);
				OldValue[Len++] = dt_datetime_s;
				dt_time.year  = tTime.wYear;
				dt_time.month = tTime.Mon;
				dt_time.day   = tTime.Day;
				dt_time.hour  = tTime.Hour;
				dt_time.minute = tTime.Min;
				dt_time.second = tTime.Sec;
				Len	+= gdw698buf_DATETIME_S(&OldValue[Len],&dt_time,TD21);
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,OldValue,Len);
			}
			if((oadd==0x20010400) || (oadd==0x20010800) || (oadd==0x20010600))
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,&pData[wLen],dataLen);
			else if(pData[wLen]==dt_array && pData[wLen+1])
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,&pData[wLen],dataLen);
			else if(LLBYTE(oadd))
			{//转换成数据
				OldValue[0] = dt_array;
				OldValue[1] = 1;
				memcpy(&OldValue[2],&pData[wLen],dataLen);
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,(oadd&0xFFFFFF00),OldValue,(dataLen+2));
			}
			else
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oadd,&pData[wLen],dataLen);
		}
		else if(0xDF620302 == pFramePara->dwMainOad)
		{//新增事件采集
			if(pFramePara->wReqType == 0)
			{
				if(oadd == 0x33200200)
				{
					if(pData[wLen++] == dt_array)
					{
						wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&Num,TD12);
						pFramePara->byIncEventNum	= 0;
						for(byI=0;(byI<Num)&&(byI<6);byI++)
						{
							if( pData[wLen++] == dt_OAD )
								wLen	+= gdw698buf_OAD(&pData[wLen],&pFramePara->incOadds[byI],TD12);
							else
								break;
						}
						pFramePara->byIncEventNum	= byI;
					}
				}
			}
			else if(pFramePara->wReqType == 1)
			{//单点校时
				if(oadd == 0x40000200)
				{
					TTime tMeterTime;
					DATETIME_S dTime;
					gdw698buf_DATETIME_S(&pData[wLen+1],&dTime,TD12);
					DATETIME_S_Time(&dTime,&tMeterTime,TD12);
					BrostTimeCheck(wMPNo,Time2Sec(&tMeterTime));
				}
			}
		}
		else if(0xDF620305 == pFramePara->dwMainOad)
		{
			if(oadd == 0x40020200)
			{
				if(pData[wLen++] == dt_octet_str)
				{
					wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&Num,TD12);
					if(Num > 8)	Num	= 8;
					memcpy(&p->tMeterPara.meterNo[8-Num],&pData[wLen],Num);
					wLen += Num;
				}
			}
			else if(oadd == 0xf1000200)
			{
				if(pData[wLen++] == dt_octet_str)
				{
					wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&Num,TD12);
					memcpy(&p->tMeterPara.esamNo,&pData[wLen],Num);
					wLen += Num;
				}
			}
			else if( oadd == 0xf1001300)
			{
				if(pData[wLen++] == dt_double_long_unsigned)
				{
					wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&p->tMeterPara.dwBroadNum,TD12);
				}
			}
			else if( oadd == 0xf1001400 )
			{
				if(pData[wLen++] == dt_double_long_unsigned)
				{
					wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&p->tMeterPara.dwSessionNum,TD12);
				//	printf("p->tMeterPara.dwSessionNum = %d \n",p->tMeterPara.dwSessionNum);
				}
			}
		}
	}
	return wRc;
}

uint16 rx_OADS_Reponse(uint16 wMPNo,HPARA *pPara,uint8 *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *p=(TMGDW698 *)pFramePara->App;
uint32 num,i;
uint16 wLen=0;
	
	p->byOadNum		= 0;
	p->wDataWPtr	= 1;
	p->DataBuf[0]	= 0;
	wLen	+= gdw698Buf_Num(&pData[wLen],&num,TD12);	
	for(i=0;i<num;i++)
	{
		wLen	+= rx_OAD_Reponse(wMPNo,1,pPara,&pData[wLen]);		
	#if(VER_2022)
		if(pFramePara->dwMainOad == 0)
		{
			if(p->byOadNum == 10)
			{
				gdw698_write_recordEx(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, p->OadList,p->byOadNum, p->DataBuf, p->wDataWPtr);	
				p->byOadNum		= 0;
				p->wDataWPtr	= 1;
				p->DataBuf[0]	= 0;
			}
		}
	#endif
	}
#if(VER_2022)
	if(pFramePara->dwMainOad == 0)
	{
		if(p->byOadNum)
			gdw698_write_recordEx(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, p->OadList,p->byOadNum, p->DataBuf, p->wDataWPtr);	
	}
#endif
	return wLen;
}

static void _Rx_Event_SaveEx(uint16 wMPNo,uint8 *pData)
{
uint32 oadd,num;
uint16 wLen=0,wIdx = 2,i;
uint8 choice = 0;
uint8 data[600];
OOP_TOUPUINFO_T oop;
OOP_METER_T cfg;

	memset(&oop,0,sizeof(OOP_TOUPUINFO_T));
	oop.type = 3;//电表（3）
	memcpy(&oop.parentAddr,&cfg.basic.tsa,sizeof(TSA));
	wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
	choice	= pData[wLen++];
	if(choice)
	{
		data[wIdx++] = 1;
		data[wIdx++] = 1;
		data[wIdx++] = 0x55;
		data[wIdx++] = 7;
		oop.type = 3;//电表（3）
		wIdx	+= gdw698buf_TSA(&data[wIdx],&cfg.basic.tsa,TD21,FALSE);
		wLen++;
		gdw698Buf_Num(&pData[wLen++],&num,TD12);

		data[wIdx++] = dt_array;
		data[wIdx++] = (uint8)num;
		for(i=0;i<num;i++)
		{
			wLen += 3;
			oop.selAddr.len = 5;
			wLen += gdw698buf_TSA(&pData[wLen],&oop.selAddr,TD12,TRUE);
			wLen += 2;
			if(TSA2MPSeqNo(&oop.selAddr,0,&wMPNo))
				DB_Write_Normal(wMPNo,0x6ef10200,&oop,sizeof(OOP_TOUPUINFO_T));
		}
	}
}

static void _Rx_IncEvent(uint16 wMPNo,uint8 *pData)
{
uint32 oadd,num;
uint16 wLen=0,i,wCSDNum,wRcsdLen,wEventLen,wTmp;
uint8 *pRCSD;
uint8 choice,j;
CSD csdd;
OOP_EVENT_T Event698={0};

	wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
	pRCSD	= &pData[wLen];
	wRcsdLen= objGetDataLen(dt_RCSD,&pData[wLen],MAX_NUM_NEST);
	wLen	+= wRcsdLen;
	wCSDNum	= get_csd_num_of_RCSD(pRCSD);
	choice	= pData[wLen++];
	if(choice)
	{
		wLen	+= gdw698Buf_Num(&pData[wLen],&num,TD12);
		if(num<16)
		{
			for(j=0;j<min(num,16);j++)
			{
				wEventLen	= wRcsdLen;
				for(i=0;i<wCSDNum;i++)
				{
					get_no_csd_of_RCSD(pRCSD,i,&csdd);
					wTmp	= objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
					switch(csdd.oad.value)
					{
					case 0x20220200:	Event698.nIndex = MDW(pData[wLen+1],pData[wLen+2],pData[wLen+3],pData[wLen+4]);		break;
					case 0x201E0200:	gdw698buf_DATETIME_S(&pData[wLen+1],&Event698.tmStart,TD12);							break;
					case 0x20200200:	gdw698buf_DATETIME_S(&pData[wLen+1],&Event698.tmEnd,TD12);							    break;
					case 0x20240200:	Event698.source.choice = pData[wLen+1];												break;
					default:		    break;
					}
					wEventLen+= wTmp;
					wLen	+= wTmp;
				}
				if (wLen > 512)
					break;
				WriteEvent(wMPNo,oadd,&Event698);
			}
		}
	}
}

uint16 rx_REC_Reponse(uint16 wMPNo,HPARA pPara,uint8 *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint32 oadd,num;
uint16 wLen=0,i,wCSDNum,wRc=_get_REC_data_len(pData),dateLen=0,wInterval=0;
uint16 wTempLen1=0,wTempLen2;
uint8 *pRCSD;
uint8 choice,j;
CSD csdd;
TTime tTime;
uint8 recNum;
uint32 saveTime,rxtime;

	if(pFramePara->dwMainOad == 0xDF620302)
	{//事件读第3步
		if(pFramePara->wReqType == 0)
		{
			wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
			if(oadd == 0x6EF30200)
				_Rx_Event_SaveEx(wMPNo,pData);
			else
				_Rx_IncEvent(wMPNo,pData);
		}
		return wRc;
	}
	wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
	pRCSD	= &pData[wLen];
	wLen	+= objGetDataLen(dt_RCSD,&pData[wLen],MAX_NUM_NEST);
	wCSDNum	= get_csd_num_of_RCSD(pRCSD);
	choice	= pData[wLen++];
	if(choice)
	{//有数据
		wLen		+= gdw698Buf_Num(&pData[wLen],&num,TD12);
		if((oadd == 0x50020200) || (oadd == 0x50030200))
			wInterval	= TI2Mins(&pFramePara->recdRow.ti);
		if((HIWORD(oadd) >= 0x5000)&&(HIWORD(oadd) <= 0x500B))
		{
			if(num)
				pFramePara->rxValid	= 1;
		}
		else
			pFramePara->rxValid	= 1;
		recNum = (uint8)min(num,pFramePara->wTMNum);
		for(j=0;j<recNum;j++)
		{
			rxtime = 0xFFFFFFFF;
			//获取存储时间
			if( HHBYTE(pFramePara->dwMainOad)==0x50 )
			{
				uint16 wTmp=wLen;
				for(i=0;i<wCSDNum;i++)
				{
					get_no_csd_of_RCSD(pRCSD,i,&csdd);
					dateLen = objGetDataLen((OBJ_DATA_TYPE)pData[wTmp],&pData[wTmp+1],MAX_NUM_NEST)+1;
					if(csdd.choice == 0)
					{
						if((csdd.oad.value == 0x20210200) && (pData[wTmp] == dt_datetime_s))
						{//解析时间
							DATETIME_S dtime;
							gdw698buf_DATETIME_S(&pData[wTmp+1],&dtime,TD12);
							DATETIME_S_Time(&dtime,&tTime,TD12);
							if(tTime.Sec == 0xFF)
							{
								tTime.Sec = 0;
								DATETIME_S_Time(&dtime,&tTime,TD21);
								gdw698buf_DATETIME_S(&pData[wTmp+1],&dtime,TD21);//dbCenter 写0
							}
							rxtime = Time2Sec(&tTime);
							break;
						}
					}
					wTmp	+= dateLen;
				}
			}

			for(i=0;i<wCSDNum;i++)
			{
				get_no_csd_of_RCSD(pRCSD,i,&csdd);
				dateLen = objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
				if((oadd == 0x50020200) || (oadd == 0x50030200))
				{//只有曲线数据,1个周期抄读多个时间点数据
					if(rxtime == 0xFFFFFFFF)//未获取到时间，直接采用存储时标
						saveTime = pFramePara->dwDataSaveTime+j*wInterval*60;
					else
						saveTime = rxtime;	
				}
				else
					saveTime = pFramePara->dwDataSaveTime;
				if( csdd.oad.value == 0x20210200 )
				{//解析时间
					uint8 Buf[512]={0};
					uint16 wMaxLen = sizeof(Buf)-1;
					if(gdw698_read_record(0,wMPNo,saveTime,saveTime,oadd,csdd.oad.value,Buf,&wMaxLen))
					{
						wLen	+= dateLen;
						continue;				
					}
				}
				if(csdd.choice == 0)
				{
					if(	((oadd==0x50020200) || (oadd==0x50030200)) && (csdd.oad.value&0x000000FF) )
					{
						uint8 Data[256]={0};
						csdd.oad.value = (csdd.oad.value&0xFFFFFF00);
						if((pData[wLen]==dt_array) && pData[wLen+1])
						{
							gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,saveTime,oadd, csdd.oad.value, &pData[wLen], dateLen);
						}
						else if(pData[wLen])
						{
							Data[0] = dt_array;
							Data[1] = 1;
							memcpy(&Data[2],&pData[wLen], dateLen);
							gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,saveTime,oadd, csdd.oad.value, Data, dateLen+2);
						}
					}
					else  if(0xDF620301 == pFramePara->dwMainOad)
					{
						TMeterEvtInfo *pEvtInfo=pGetEvtInfo(wMPNo);
						uint16 wOI=HIWORD(oadd);
						uint8 byNo;
						uint32 dwNum = 0;
						if(NULL == pEvtInfo)
							return wRc;
						if(OI_EventNo(&wOI,&byNo,TD12) )
						{
							if((byNo<64) && (pData[wLen]==dt_double_long_unsigned) && (csdd.oad.value==0x20220200))
							{	
								dwNum = MDW(pData[wLen+1],pData[wLen+2],pData[wLen+3],pData[wLen+4]);
								if( (pEvtInfo->ValidFlag[byNo>>3] & (1<<(byNo&0x07))) == 0 )
									DB_Read_Normal(wMPNo,0xDF300200+byNo,pEvtInfo,sizeof(TMeterEvtInfo));									
								if( (pEvtInfo->EventNum[byNo] == dwNum) && dwNum )
								{
								//	Trace("error:wMPNo_%d 0x%x num is same %d",wMPNo,oadd,dwNum);
									return wRc;	
								}
								if( dwNum==0 && (pEvtInfo->ValidFlag[byNo>>3] & (1<<(byNo&0x07))) )
								{
								//	Trace("error :wMPNo = %d ValidFlag = %d %d",wMPNo,pEvtInfo->ValidFlag[byNo>>3],byNo);
									return wRc;	
								}
								pEvtInfo->EventNum[byNo] = dwNum;
								pEvtInfo->ValidFlag[byNo>>3] |= (1<<(byNo&0x07));
								DB_Write_Normal(wMPNo,0xDF300200+byNo,pEvtInfo,sizeof(TMeterEvtInfo));
								if((recNum>1) && j)
								{
									os_Sleep(2000);//延迟配合上报,只能在此,否则影响台体719项
									pFramePara->dwTimeSuc += 2;
								}
							}
						}
						gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwTimeSuc,oadd, csdd.oad.value, &pData[wLen], dateLen);
					}	
					else					
					{
						wTempLen1 = wLen;
						wTempLen2 = dateLen;
						if((csdd.oad.value==0x20010400)||(csdd.oad.value==0x20010600)||(csdd.oad.value==0x20010800))
						{
							if((pData[wLen]==dt_array) && (pData[wLen+1]==1))
							{//有厂家表在回上述数据时,格式不对,不应该是数组结构
								wTempLen1 = (uint16)(wLen +2);
								if(dateLen>=2)
									wTempLen2= (uint16)(dateLen-2);
								else
									wTempLen2 = 0;
							}
						}
						gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,saveTime,oadd, csdd.oad.value, &pData[wTempLen1], wTempLen2);
					}
				}
				else
				{
					if(	(oadd == 0x50020200||oadd == 0x50030200) && (csdd.road.oadCols.oad[i].value&0x000000FF) )
					{
						uint8 byData[256]={0};
						csdd.road.oadCols.oad[i].value = (csdd.road.oadCols.oad[i].value&0xFFFFFF00);
						if(pData[wLen]==dt_array && pData[wLen+1])
						{
							gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,saveTime,oadd, csdd.road.oadCols.oad[i].value, &pData[wLen], dateLen);
						}
						else
						{
							byData[0] = dt_array;
							byData[1] = 1;
							memcpy(&byData[2],&pData[wLen], dateLen);
							gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,saveTime,oadd, csdd.road.oadCols.oad[i].value, byData, dateLen+2);
						}
					}
					else  if(0xDF620301 == pFramePara->dwMainOad)
					{
						gdw698_write_record(wMPNo, pFramePara->dwDataReqTime,pFramePara->dwDataReqTime,pFramePara->dwDataReqTime,oadd, csdd.road.oadCols.oad[i].value, &pData[wLen], dateLen);
					}
					else
					{
						gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,saveTime,oadd, csdd.road.oadCols.oad[i].value, &pData[wLen], dateLen);
					}
				}
				wLen	+= dateLen;
			}
		}
	}
	else
		pFramePara->rxValid	= 1;
	return wRc;
}

uint16 rx_RECS_Reponse(uint16 wMPNo,HPARA pPara,uint8 *pData)
{
uint32 num,i;
uint16 wLen=0;
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;

	wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
	if(pFramePara->dwMainOad==0xDF620301)
	{//防护事件个数异常
		if(num>16) num = 0;
		num = min(num,16);
	}
	for(i=0;i<num;i++)
	{
		wLen	+= rx_REC_Reponse(wMPNo,pPara,&pData[wLen]);
	}
	return wLen;
}

static void _rx_Session(uint16 wMPNo,HPARA pPara,uint8  *pDataAPDU)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *p=(TMGDW698 *)pFramePara->App;
uint16 wOffset=1+32+2+8+16+2+2+1+2+4;
	//TraceHex("_rx_Session ",pDataAPDU,wOffset+0x40+4+2);
	//printf("\n %02x %02x %02x \n",pDataAPDU[wOffset],pDataAPDU[wOffset+1],pDataAPDU[wOffset+2]);
	if( pDataAPDU[wOffset]==0 && pDataAPDU[wOffset+1]==1)
	{
		uint8 *sec = &pDataAPDU[wOffset+2];
		uint8 *mac = &pDataAPDU[wOffset+2]+(pDataAPDU[wOffset+2]+1);
		//printf("sec = %02x %02x %d mac =%02x %02x [%d]\n",sec[1],sec[2],sec[0],mac[1],mac[0],pFramePara->secKey.nNum);
		p->tMeterPara.secMeterKey.nNum = Meter_SessionSetResult(&p->tMeterPara.secMeterKey,&sec[1],sec[0],&mac[1],mac[0],p->tMeterPara.meterType,&p->tMeterPara.secMeterKey.value[1]);
	//	printf("p->tMeterPara.secMeterKey.nNum = %d \n",p->tMeterPara.secMeterKey.nNum);
		p->tMeterPara.secMeterKey.value[0] = p->tMeterPara.secMeterKey.nNum/32;
		//.TraceHex("session key ",&p->tMeterPara.secMeterKey.value[0],p->tMeterPara.secMeterKey.nNum);
		p->tMeterPara.secMeterKey.nNum++;
		p->tMeterPara.bySessionStatus = 1;
	}
}

static void _rs_Get(uint16 wMPNo,HPARA pPara,uint8  *pDataAPDU)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *p=(TMGDW698 *)pFramePara->App;
uint16 wOffset=2;

	p->byReqNext	= 0;
	switch(pDataAPDU[0])
	{
	case 1: wOffset	+= rx_OAD_Reponse(wMPNo,0,pPara,&pDataAPDU[2]);	break;	//获得响应
	case 2: wOffset	+= rx_OADS_Reponse(wMPNo,pPara,&pDataAPDU[2]);	break;	//获得若干对象的响应
	case 3:	wOffset	+= rx_REC_Reponse(wMPNo,pPara,&pDataAPDU[2]);	break;
	case 4:	wOffset	+= rx_RECS_Reponse(wMPNo,pPara,&pDataAPDU[2]);	break;
	case 5: //分帧响应一个数据块
		if(pDataAPDU[2] == 0)
		{//还有后续帧
			p->byReqNext	= 1;
		}
		wOffset	= 3;
		//获得当前正确接收的分帧序号
		wOffset	+= gdw698Buf_long_unsigned(&pDataAPDU[wOffset],&p->wRxOKSeq,TD12);
		switch(pDataAPDU[wOffset])
		{
		case 0:	wOffset	+= 2;	break;	//DAR
		case 1:	//sequence of A ResutNormal
			wOffset	+= rx_OADS_Reponse(wMPNo,pPara,&pDataAPDU[wOffset+1])+1;
			break;
		case 2:	//sequence of A ResutRecord
			wOffset	+= rx_RECS_Reponse(wMPNo,pPara,&pDataAPDU[wOffset+1])+1;
			break;
		}
		break;	
	}	
	if(p->SafeModeStep == 0x5A)
	{//考虑F101不回的情形
		if(!SafeModeIsInit(wMPNo))
		{
			set_mp_safemode(wMPNo,FALSE);
		}
	}
	p->SafeModeStep = 0xA5;
}

static void _rx_Actinon(uint16 wMPNo,HPARA pPara,uint8  *pDataAPDU)
{
uint16 wOffset=0,wNum =0;
uint32 dwOAD = 0;
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *p=(TMGDW698 *)pFramePara->App;

	wOffset += 2;
	wOffset += gdw698buf_OAD(&pDataAPDU[wOffset],&dwOAD,TD12);
	if(pFramePara->dwMainOad == 0xDF620305)
	{
		if(pDataAPDU[wOffset]==0)
		{
// 			OOP_ENCRYPTRES_T statusInfo;
// 			OOP_METER_T meterCfg;
// 			if(!GetMP698Para(wMPNo,&meterCfg))
// 				return;
// 			if( DB_Read_Normal(pFramePara->planID,0x60200200,&statusInfo,sizeof(OOP_ENCRYPTRES_T)) )
// 			{		
// 				memcpy(statusInfo.ms.addr[statusInfo.ms.nNum++].nValue,&meterCfg.basic.tsa.addr[0],6);
// 				if(statusInfo.ms.nNum<statusInfo.nMetTotal)
// 					DB_Write_Normal(pFramePara->planID,0x60200200,&statusInfo,sizeof(OOP_ENCRYPTRES_T));
// 			}
		}
	}
	if(pDataAPDU[wOffset++]==0)
	{
		if(pDataAPDU[wOffset++]==1)
		{
			if(dwOAD==0xF1000B00 && pDataAPDU[wOffset]==dt_structure && pDataAPDU[wOffset+1]==4)
			{
				wOffset += 2;
				if(pDataAPDU[wOffset++]==dt_octet_str)
				{
					wNum = pDataAPDU[wOffset++];
					memcpy(p->tMeterPara.meterNo,&pDataAPDU[wOffset],min(8,wNum));
					wOffset += wNum;
				}
				if(pDataAPDU[wOffset++]==dt_octet_str)
				{
					wNum = pDataAPDU[wOffset++];
					memcpy(p->tMeterPara.esamNo,&pDataAPDU[wOffset],min(8,wNum));
					wOffset += wNum;
				}
				if(pDataAPDU[wOffset++]==dt_octet_str)
				{
					wNum = pDataAPDU[wOffset++];
					memcpy(p->tMeterPara.rand1,&pDataAPDU[wOffset],min(32,wNum));
					wOffset += wNum;
				}
				if(pDataAPDU[wOffset++]==dt_Rand)
				{
					wNum = pDataAPDU[wOffset++];
					memcpy(p->tMeterPara.rand2,&pDataAPDU[wOffset],min(32,wNum));
				//	TraceHex("dt_Rand ",p->tMeterPara.rand2,wNum);
					wOffset += wNum;
				}
			}			
		}
	}
}
static void _rx_Set(uint16 wMPNo,HPARA pPara,uint8  *pDataAPDU)
{
uint16 wOffset=0;
uint32 dwOAD = 0;
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *p=(TMGDW698 *)pFramePara->App;

	wOffset += 2;
	wOffset += gdw698buf_OAD(&pDataAPDU[wOffset],&dwOAD,TD12);
	//.printf("_rx_Set %d %d \n",wMPNo,pDataAPDU[wOffset]);
	if(pFramePara->dwMainOad == 0xDF620305)
	{
		if(pDataAPDU[wOffset]==0)
		{
// 			OOP_ENCRYPTRES_T statusInfo;
// 			OOP_METER_T meterCfg;
// 			if(!GetMP698Para(wMPNo,&meterCfg))
// 				return;
// 			if( DB_Read_Normal(pFramePara->planID,0x60200200,&statusInfo,sizeof(OOP_ENCRYPTRES_T)) )
// 			{		
// 				memcpy(statusInfo.ms.addr[statusInfo.ms.nNum++].nValue,&meterCfg.basic.tsa.addr[0],6);
// 				if(statusInfo.ms.nNum<statusInfo.nMetTotal)
// 					DB_Write_Normal(pFramePara->planID,0x60200200,&statusInfo,sizeof(OOP_ENCRYPTRES_T));
// 			}
		}
	}
	if(pDataAPDU[wOffset++]==0)
	{
		OOP_OCTETVAR64_T updateData;
		uint16 wJ,wI;
		OOP_PLAN_ENCRYPT_T cfg;
		for (wI=1;wI<255;wI++)
		{
			if(!DB_Read_Normal(wI,0x601E0200,&cfg,sizeof(OOP_PLAN_ENCRYPT_T)))
				continue;	
			if(cfg.planType!=3)
				continue;
			for (wJ=0;wJ<cfg.config.nNum;wJ++)
			{
				if( cfg.config.meter[wJ].metid != wMPNo )
					continue;
				p->tMeterPara.secMeterData.nNum = Meter_EnSec_Data(cfg.endata.apdu.value,cfg.endata.apdu.nNum,p->tMeterPara.secMeterData.value);
				updateData.nNum = Meter_SecPara0(&p->tMeterPara.secMeterKey,&p->tMeterPara.secMeterData,updateData.value);
				write_mp_startUpdateData(wMPNo,&updateData);
				break;
			}
			if(wJ<cfg.config.nNum)
				break;
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : put_X_to_Buf
//	函数功能 : 将索引组成数组结构
//	处理过程 : 每次进来的是同一个OAD的索引及其数值
//	备    注 :
//	作    者 : myk
//	时    间 : 2021年5月17日
//	返 回 值 : OAD的总长度
//	参数说明 :
///////////////////////////////////////////////////////////////
uint32 put_X_to_Buf(uint32 oadd,uint8 byType,uint8 *pout,uint8 *pin,uint32 dwLen)
{
uint8 bytmp;
uint8 byInx = LLBYTE(oadd);
uint32 Len = 0;

	switch(byInx)
	{
	case 1:
		pout[Len++] = dt_array;
		pout[Len++] = 1;
		pout[Len++] = byType;
		memcpy(&pout[Len],pin,dwLen);
		Len += dwLen;
		break;
	case 2:
	case 3:
	case 4:
	case 5:
		bytmp = pout[1];
		pout[1] += 1;
		Len = 2+bytmp*(1+dwLen);
		pout[Len++] = byType;
		memcpy(&pout[Len],pin,dwLen);
		Len += dwLen;
		break;
	default:break;
	}
	return Len;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : WriteMin2DBCenter
//	函数功能 : 采集器上报数据写数据中心
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2021年4月12日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 WriteMin2DBCenter(uint16 wMPNo,uint32 startTime,uint32 sucTime,uint32 saveTime,ROAD *pRoad,uint8 *pType,uint8 *pData)
{
uint8 byI;
uint8 data[128] = {0};
uint32 dwTimes,len = 0;
uint32 oad,dwOldOAD=0;
uint16 wOffset=0;
uint32 dwDataLen=0;
DATETIME_S dt_times;
TTime tmptime;

	if(pData==NULL || pRoad==NULL)
		return 0;
	for( byI=0; byI<pRoad->oadCols.nNum; byI++)
	{
		dwDataLen = objGetDataLen((OBJ_DATA_TYPE)pType[byI],&pData[wOffset],MAX_NUM_NEST);
		oad  = pRoad->oadCols.oad[byI].value;
		switch(HIWORD(oad))
		{
		case 0x2021:
			len = 0;
			data[len++] = pType[byI];
			memcpy(&data[len],&pData[wOffset],dwDataLen);
			len += dwDataLen;
			if((pRoad->oadMain.value==0x50040200) || (pRoad->oadMain.value==0x50060200))
			{
				gdw698buf_DATETIME_S(&pData[wOffset],&dt_times,TD12);
				DATETIME_S_Time(&dt_times,&tmptime,TD12);
				dwTimes = Time2Min(&tmptime)/1440*1440 - 1;//江苏默认存储上日23:59
				dwTimes *= 60;
			}
			else
				dwTimes = saveTime;
			gdw698_write_record(wMPNo,startTime,sucTime,dwTimes,pRoad->oadMain.value,oad,data,len);
			break;
		default:
			if(dwOldOAD==0)
			{
				len = 0;
				dwOldOAD = oad;
			}
			if(dwOldOAD && (HIWORD(dwOldOAD)!=HIWORD(oad)))
			{
				gdw698_write_record(wMPNo,startTime,sucTime,dwTimes,pRoad->oadMain.value,(dwOldOAD&0xFFFFFF00),data,len);
				dwOldOAD = oad;
				len = 0;
			}
			len = put_X_to_Buf(oad,pType[byI],data,&pData[wOffset],dwDataLen);
			break;
		}//end switch
		wOffset += (uint16)dwDataLen;
	}
	if(byI>=pRoad->oadCols.nNum)
	{//最后一个关联的OAD
		gdw698_write_record(wMPNo,startTime,sucTime,dwTimes,pRoad->oadMain.value,(dwOldOAD&0xFFFFFF00),data,len);
	}
	return wOffset;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : WriteDay2DBCenter
//	函数功能 : 采集器上报数据写数据中心
//	处理过程 :
//	备    注 : 日月冻结数据
//	作    者 : myk
//	时    间 : 2021年4月12日
//	返 回 值 : WORD
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 WriteDay2DBCenter(uint16 wMPNo,uint32 dwStartSec,uint32 dwSucSec,CSD *pcsd,uint8 *pData)
{
uint8 byI;
uint8 data[100] = {0};
uint16 wOffset=0,wDataLen=0;
uint32 subOAD;
uint32 dwTime=0;
TTime tTime;
DATETIME_S dt_TimeData;

	if(pData==NULL)
		return 0;
	if(pData[wOffset++] != 1)
		return wOffset;
	if(pData[wOffset++] != pcsd->road.oadCols.nNum)
		return wOffset;
	for( byI=0; byI<pcsd->road.oadCols.nNum; byI++ )
	{
		subOAD = pcsd->road.oadCols.oad[byI].value;
		wDataLen = objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;
		if(subOAD==0x20210200)
		{
			gdw698buf_DATETIME_S(&pData[wOffset+1],&dt_TimeData,TD12);
			DATETIME_S_Time(&dt_TimeData,&tTime,TD12);
			dwTime = Time2Min(&tTime)/1440*1440 - 1;//江苏默认存储上日23:59
			dwTime *= 60;
		}
		memcpy(&data[0],&pData[wOffset],wDataLen);
		wOffset += wDataLen;
		gdw698_write_record(wMPNo,dwStartSec,dwSucSec,dwTime,pcsd->road.oadMain.value,subOAD,data,wDataLen);
	}
	return wOffset;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : rx_NodeUp_DayMon
//	函数功能 : 处理采集器上报日月冻结
//	处理过程 :
//	备    注 : 只包含一只表的数据
//	作    者 : myk
//	时    间 : 2021年4月12日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
void rx_NodeUp_DayMon(uint8 *pBuf,TSA *pTSA,uint32 dwStartTime,uint32 dwSucTime,uint8 *byStatus)
{
uint32 oadd;
uint16 wOffset=0;
uint16 wNo;
uint8 byI,byJ;
uint8 byRecsNum=0,byColsNum;
CSD csd;
TTime timeNow;

	if(pBuf==NULL)
		return;
	if( pBuf[0]==0 )
		return;
	wOffset++;
	wOffset += gdw698buf_OAD(&pBuf[wOffset],&oadd,TD12);
	if(TSA2MPSeqNo(pTSA,0,&wNo))
	{
		if(oadd != 0x60120300)
			return;
		if( pBuf[wOffset]==0)
			return;
		wOffset++;
		wOffset += gdw698buf_CSD(&pBuf[wOffset],&csd,TD12);
		if(csd.choice == 1)
		{
			byRecsNum = pBuf[wOffset++];
			byColsNum = pBuf[wOffset++];//记录数目
			GetTime(&timeNow);
			for( byI=0; byI<byRecsNum; byI++ )
			{
				for( byJ=0; byJ<byColsNum; byJ++)
					wOffset += WriteDay2DBCenter(wNo,dwStartTime,dwSucTime,&csd,&pBuf[wOffset]);
			}
			*byStatus = byColsNum;
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : rx_NodeUp_Mins
//	函数功能 : 处理采集器上报分钟冻结
//	处理过程 :
//	备    注 : 单相表的日冻结上报格式和分钟冻结一样
//	作    者 :
//	时    间 : 2021年4月12日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
void rx_NodeUp_Mins(uint8 *pBuf,uint32 dwStartTmSec,uint32 dwSucTmSec,uint8 *byStatus)
{
uint32 oadd,dwTimeSec;
uint32 mainoad=0;
uint16 wOffset=0;
uint16 wInteral=0,wNo;
uint8 byResult=0,byI,byJ;
uint8 byRecordNum=0;
uint8 byDataType[30]={0};
TTime startTime;
ROAD road;
RSD rsd;
TSA sa;

	wOffset = gdw698buf_OAD(pBuf,&oadd,TD12);
	if(oadd == 0x60120300)
	{
		memset(&rsd,0,sizeof(RSD));
		wOffset += gdw698buf_RSD(&pBuf[wOffset],&rsd,TD12);
		if(rsd.choice == 7)
		{
			wInteral = TI2Mins(&rsd.sel7.ti);
			wOffset += gdw698buf_ROAD(&pBuf[wOffset],&road,TD12);
			mainoad = road.oadMain.value;
			if(mainoad!=0x50060200)
				wInteral *= 60;
			byResult = pBuf[wOffset++];	//1:有后续帧,0xC8:无后续帧
			*byStatus = byResult;
			for( byI=0; byI<min(road.oadCols.nNum,30); byI++ )
				wOffset += gdw698Buf_unsigned(&pBuf[wOffset],&byDataType[byI],TD12);//数据类型
			byRecordNum = pBuf[wOffset++];//记录数目
			if(byRecordNum==0)
				return;
			if((byResult==1) || (byResult==0xC8))
			{
				if(rsd.sel7.ms.choice == 3)//采集器只用3
				{
					if(rsd.sel7.ms.msa.size==0)
						return;
					for( byI=0; byI<rsd.sel7.ms.msa.size; byI++ )//表地址数量
					{
						DATETIME_S_Time(&rsd.sel7.start,&startTime,TD12);
						dwTimeSec = Time2Sec(&startTime);
						memcpy(&sa,&rsd.sel7.ms.msa.add[byI],sizeof(TSA));
						if(TSA2MPSeqNo(&sa,0,&wNo))
						{
							for( byJ=0; byJ<(BYTE)(byRecordNum/rsd.sel7.ms.msa.size); byJ++ )//每个表的记录数
								wOffset += WriteMin2DBCenter(wNo,dwStartTmSec,dwSucTmSec,(dwTimeSec+byJ*wInteral),&road,&byDataType[0],&pBuf[wOffset]);
						}
					}
				}
			}
		}
	}
}

static void rx_NodeUpResponse(HPARA pPara,uint8 *pBuf,TSA *pSA)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *pApp=(TMGDW698 *)pFramePara->App;
uint8 byNext=0;
uint8 bypiid=0;

	bypiid = pBuf[1];
	pApp->byReportType = pBuf[0];
	if(pBuf[0]==2)
	{
		rx_NodeUp_DayMon(&pBuf[2],pSA,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,&byNext);
	}
	else if(pBuf[0]==6)
	{
		rx_NodeUp_Mins(&pBuf[2],pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,&byNext);
	}
	else
	{
		return;
	}
	pApp->byReqNext = byNext;
	pApp->byLastpiid = bypiid;
}

static void rx_Action_response(HPARA pPara,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *pApp=(TMGDW698 *)pFramePara->App;
uint16 wOffset = 0;
uint32 dwOAD = 0;
uint8 byDAR = 0;

	wOffset += 2;
	wOffset += gdw698buf_OAD(&pBuf[wOffset],&dwOAD,TD12);
	byDAR = pBuf[wOffset++];
	if((byDAR==6) || (byDAR==7))
	{
		pApp->byReqNext = 0;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : gdw698M_RxMonitor
//	函数功能 : 接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月13日
//	返 回 值 : void
//	参数说明 : HPARA pPara
///////////////////////////////////////////////////////////////
static void gdw698M_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *pApp=(TMGDW698 *)pFramePara->App;
TFrame698_FULL_BASE afnBase;
uint8 *pDataAPDU;
TSA sa={0};
uint16 wMPNo,wAPDUSize,wI,wRxNo,wMaxBufLen;
uint32 dwFrameSize;

	if ( FR_OK != objSmockRead( &afnBase, pBuf))
	{//格式错误
		return;
	}
	gdw698bufLink_TSA(&afnBase.pFrame->byAddrF,&sa,0,TD12);
	if(pFramePara->dwMainOad == 0xDF620304)
	{
		pDataAPDU = afnBase.pDataAPDU;
		if(pDataAPDU[0]==REPORT_Notification)
			rx_NodeUpResponse(pPara,&pDataAPDU[1],&sa);
		else if(pDataAPDU[0]==ACTION_Response)
			rx_Action_response(pPara,&pDataAPDU[1]);
		pFramePara->rxValid = 1;
		return;
	}
	if(memcmp(pAddr,sa.addr,6) == 0)
	{
		if(!TSA2MPSeqNo(&sa,0,&wMPNo))
		{
			Trace("addr [%02x%02x%02x%02x%02x%02x]package!!!",pAddr[0],pAddr[1],pAddr[2],pAddr[3],pAddr[4],pAddr[5]);
			return;
		}
		if(pFramePara->dwMainOad == 0xDF620303)
		{//透传数据
			pFramePara->rxValid	= 1;
			dwFrameSize = objGetFrameSize( &afnBase );
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataReqTime,0x601B0200+pFramePara->wTMNum,0x60190200+pFramePara->dwTMOffset, pBuf, dwFrameSize);
			return;
		}
		wAPDUSize	= objGetAPDUSize(&afnBase);
		pDataAPDU	= afnBase.pDataAPDU;
		//检查分帧
		if(afnBase.pFrame->byCtrl & BIT5)
		{
			wRxNo	= MW(pDataAPDU[1],pDataAPDU[0]);			
			switch((wRxNo>>14)&0x03)
			{
			case 0://首帧
				pApp->wRxLinkSeq	= (wRxNo&0x3FFF);
				pApp->linkFrameCount= 0;
				pApp->wLinkWPtr	= 0;
				//拷贝
				wAPDUSize	-= 2;
				wMaxBufLen	= sizeof(pApp->LinkBuf)-pApp->wLinkWPtr;
				if(wMaxBufLen < wAPDUSize)
				{					
					pApp->framingType	= 0;
					pApp->wRxLinkSeq	+= 10;
					Trace("Rx1 MGDW698 Next Frame err");
					return;
				}
				memcpy(&pApp->LinkBuf[pApp->wLinkWPtr],&pDataAPDU[2],wAPDUSize);
				pApp->wLinkWPtr	+= wAPDUSize;
				pApp->framingType= FRAMING_LINK;
				pApp->byReqNext	= 1;
				return;
			default:
				pApp->wRxLinkSeq++;
				if((pApp->wRxLinkSeq&0x3FFF) != (wRxNo&0x3FFF))
				{//传输有错
					pApp->wLinkWPtr	= 0;
					pApp->linkFrameCount= 0;
					pApp->framingType	= 0;					
					Trace("Rx framingNo err");
					return;
				}
				wAPDUSize	-= 2;
				wMaxBufLen	= sizeof(pApp->LinkBuf)-pApp->wLinkWPtr;
				if(wMaxBufLen < wAPDUSize)
				{
					pApp->framingType	= 0;					
					pApp->wRxLinkSeq	+= 10;
					Trace("Rx framingNo BufSize err");
					return;
				}
				memcpy(&pApp->LinkBuf[pApp->wLinkWPtr],&pDataAPDU[2],wAPDUSize);
				pApp->wLinkWPtr += wAPDUSize;
				if(((wRxNo>>14)&0x03) != 1)
				{//非末帧		
					pApp->byReqNext	= 1;	
					pApp->framingType= FRAMING_LINK;
					return;
				}
				pApp->byReqNext		= 0;	
				pApp->framingType	= 0;
				afnBase.pDataAPDU	= pApp->LinkBuf;				
				break;
			}
		}
		if(pApp->byReqNext 
			&& (pApp->framingType == FRAMING_LINK))
			return;
		if(afnBase.pFrame->byCtrl & CTRL_SC)
		{//扰码格式
			for(wI=0;wI<wAPDUSize;wI++)
				pDataAPDU[wI]	= (uint8)(pDataAPDU[wI]-0x33);
		}
		pDataAPDU	= afnBase.pDataAPDU;
		if(pDataAPDU[0] == Security_Response)
		{//数据解密
			if(!_decryp_Frame(wMPNo,&sa,pPara,pDataAPDU))
			{
				Trace("decryp MP[%d] fail!!!",wMPNo);
				return;
			}
		}
		if(pDataAPDU[0] == GET_Response)
			_rs_Get(wMPNo,pPara,&pDataAPDU[1]);
		else if(pDataAPDU[0] == ACTION_Response )
			_rx_Actinon(wMPNo,pPara,&pDataAPDU[1]);
		else if(pDataAPDU[0] == SET_Response )
			_rx_Set(wMPNo,pPara,&pDataAPDU[1]);
		else if(pDataAPDU[0] == 0x82)
			_rx_Session(wMPNo,pPara,&pDataAPDU[1]);
		else if(pApp->SafeModeStep == 0x5A)
		{//考虑F101不回的情形
			if(!SafeModeIsInit(wMPNo))
			{
				set_mp_safemode(wMPNo,FALSE);
			}
			pApp->SafeModeStep	= 0xA5;
		}
	}
}


static uint16 _TxFmLinkConfim(TSA *sa,BOOL bAddFix,WORD wRxLinkNo,uint8 *pOutBuf)
{
uint8 *pBuf;
uint8 *pOut;
uint32 dwAPDULen=0;
uint16 wLen,wSeq;
#define LEN_0xFE	4

	if(bAddFix)
	{
		memset(pOutBuf,0xFE,LEN_0xFE);
		pBuf= &pOutBuf[LEN_0xFE];
	}
	else
		pBuf= &pOutBuf[0];
	wLen	= Make698FrameHead(sa,pBuf,0,0);
	pOut	= &pBuf[wLen];
	wSeq	= 0x8000 | wRxLinkNo;
	pOut[dwAPDULen++]	= LOBYTE(wSeq);
	pOut[dwAPDULen++]	= HIBYTE(wSeq);
	wLen = (uint16)Add698FrameTail(pBuf,(uint8)(PRM | 3 |BIT5),(uint16)(dwAPDULen+wLen-1));
	if(bAddFix)
		wLen	+= LEN_0xFE;
	return wLen;
}

static uint16 _txReportConfim(TSA *tsa,uint8 cmdType,uint8 bypiid,uint8 *pout)
{
uint8 *pBuf=&pout[0];
uint8 *pAPDU;
uint16 wLen,wAPDULen=0;
uint32 dwOAD=0x60120300;

	wLen  = Make698FrameHead(tsa,pBuf,1,0);
	pAPDU = &pBuf[wLen];
	pAPDU[wAPDULen++] = REPORT_Response;
	pAPDU[wAPDULen++] = cmdType;
	pAPDU[wAPDULen++] = bypiid;
	if(cmdType==2)
	{
		pAPDU[wAPDULen++] = 1; //1个 OAD
		wAPDULen += gdw698buf_OAD(&pAPDU[wAPDULen],&dwOAD,TD21);
	}
	pAPDU[wAPDULen++] = 0; //无时间标签
	wLen = (uint16)Add698FrameTail(pBuf,(uint8)3,(uint16)(wAPDULen+wLen-1));
	return wLen;
}

static BOOL gdw698M_TxNext(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *pApp=(TMGDW698 *)pFramePara->App;
TGetPara Para={0};
OOP_TSA_T tsa_tmp;
uint8 tmpBuf[50]={0};

	if(pFramePara->dwMainOad==0xDF620304)
	{
		memset(&tsa_tmp,0,sizeof(OOP_TSA_T));
		GetRelateExtendAddr(pSa,&tsa_tmp);
		switch(pApp->byReqNext)
		{
		case 0xc8://结束上报
			Para.pTxBuff = tmpBuf;
			Para.pTxBuff[Para.wBufLen++] = pApp->byLastpiid;
			Para.wBufLen += gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[0],TD21);
			Para.pTxBuff[Para.wBufLen++] = dt_unsigned;
			Para.pTxBuff[Para.wBufLen++] = 0;
			Para.wNum++;
			Para.byType	= 1;
			*pwFrameLen	= TxFm698Action(&tsa_tmp,&Para,pBuf);
			break;
		case 0:
			*fNext	= 0;
			return FALSE;
		default://后续帧,确认
			*pwFrameLen = _txReportConfim(&tsa_tmp,pApp->byReportType,pApp->byLastpiid,pBuf);
			break;
		}
		pApp->byReqNext= 0;
		*fNext	= (uint32)gdw698M_TxNext;
		return TRUE;
	}
	if(pApp->byReqNext)
	{
		pApp->byReqNext= 0;
		if(pApp->framingType == FRAMING_LINK)
		{
			pApp->framingType = 0;
			pApp->linkFrameCount++;
			if((pApp->linkFrameCount < 10)&&(pApp->wLinkWPtr < sizeof(pApp->LinkBuf)))
			{//一次最多10次							
				*pwFrameLen	= _TxFmLinkConfim(pSa,pFramePara->bAddPrefix,pApp->wRxLinkSeq,pBuf);
				*fNext	= (uint32)gdw698M_TxNext;
				return TRUE;
			}
		}
	}
	*fNext	= 0;
	return FALSE;	
}

static BOOL _meterSecrect(TMasterFramePara *pFramePara,TGetPara *pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen)
{
TMGDW698 *pApp=(TMGDW698 *)pFramePara->App;

	switch(pApp->secStep)
	{
	case 0:	//安全准备
		{
			uint8 byI = 0;
			uint16 wMPNo = 0;
			OOP_ENCRYPTRES_T cfgResult={0};
			uint32 _easmOADs[]={0x40020200,0xF1000200,0xF1001300,0xF1001400};
			pApp->tMeterPara.secMeterKey.nNum = Meter_EnSec_Data(pFramePara->secKey.value,
			pFramePara->secKey.nNum,pApp->tMeterPara.secMeterKey.value);
			if( DB_Read_Normal(pFramePara->planID,0x60200200,&cfgResult,sizeof(OOP_ENCRYPTRES_T)) )
			{
				memcpy(cfgResult.ms.addr[cfgResult.ms.nNum++].nValue,pSa->addr,6);
				if(cfgResult.ms.nNum<=cfgResult.nMetTotal)
					DB_Write_Normal(pFramePara->planID,0x60200200,&cfgResult,sizeof(OOP_ENCRYPTRES_T));
			}
			if(TSA2MPSeqNo(pSa,0,&wMPNo) )
			{
				OOP_METER_T tpara;
				if( !GetMeterCfg(pSa,&tpara) )
				{
					pApp->secStep = 0;
					return FALSE;
				}
				for(byI=0;byI<tpara.annex.nNum;byI++)
				{
					if( tpara.annex.annexObj[byI].oad.value==0x40360200  )
					{
						pApp->tMeterPara.meterType = MW(tpara.annex.annexObj[byI].value[1],tpara.annex.annexObj[byI].value[2]);
						break;
					}
				}
			}
			pPara->byType	= 2;
			pPara->bUseSafeMode = FALSE;
			for(byI=0;byI<ArraySize(_easmOADs);byI++)
			{
				pPara->wNum++;
				pPara->wBufLen+= gdw698buf_OAD(&pPara->pTxBuff[pPara->wBufLen],&_easmOADs[byI],TD21);
			}
			*pwFrameLen	= TxFm698Read(pSa,pPara,pFramePara->bAddPrefix,pBuf);
			if(pApp->tMeterPara.meterType<=255)
				pApp->secStep = 3;
			else
				pApp->secStep++;
			return TRUE;
		}
		break;
	case 1: //安全认证请求
		{
			uint8 cRanA[32];
			TESAM_GetRandom(cRanA,8);
			pFramePara->txOads[0] = 0xF1000B00;
			pPara->pTxBuff[pPara->wBufLen++] = 0; //ppid
			pPara->bUseSafeMode = 0;
			pPara->wBufLen += gdw698buf_OAD(&pPara->pTxBuff[pPara->wBufLen],&pFramePara->txOads[0],TD21);
			pPara->pTxBuff[pPara->wBufLen++] = dt_Rand;
			pPara->pTxBuff[pPara->wBufLen++] = 8;
			memcpy(&pPara->pTxBuff[pPara->wBufLen],cRanA,8);
			pPara->wBufLen += 8;
			pPara->wNum = 1;
			pPara->byType	= 1;
			*pwFrameLen	= TxFm698Action(pSa,pPara,pBuf);
			pApp->secStep++;
			return TRUE;
		}
		break;
	case 2: //安全认证
		{
			uint32 wNum = 0,i;
			pFramePara->txOads[0] = 0xF1000C00;
			pPara->pTxBuff[pPara->wBufLen++] = 0; //ppid
			pPara->bUseSafeMode = 0;
			pPara->wBufLen += gdw698buf_OAD(&pPara->pTxBuff[pPara->wBufLen],&pFramePara->txOads[0],TD21);
			pPara->pTxBuff[pPara->wBufLen++] = dt_octet_str;
			//if(pApp->tMeterPara.)
				wNum = Meter_auth(pApp->tMeterPara.meterNo,8,pApp->tMeterPara.rand2,8,&pPara->pTxBuff[pPara->wBufLen+1]);
			//else
				for(i=0;i<wNum/2;i++)
					pPara->pTxBuff[pPara->wBufLen+1+i] ^= pPara->pTxBuff[pPara->wBufLen+1+i+8];
			//	wNum = Meter_auth(pApp->tMeterPara.esamNo,8,pApp->tMeterPara.rand2,8,&pPara->pTxBuff[pPara->wBufLen+1]);
			pPara->pTxBuff[pPara->wBufLen++] = (uint8)wNum/2;
			pPara->wBufLen += (uint8)wNum;
			pPara->wNum = 1;
			pPara->byType	= 1;
			*pwFrameLen	= TxFm698Action(pSa,pPara,pBuf);
			pApp->secStep++;
			return TRUE;
		}
	    break;
	case 3: //会话协商
		{
			uint32 dwNum = 0;
			uint8 RxSecBuf[512];
			dwNum = Meter_SessionSet(&pApp->tMeterPara.secMeterKey,pApp->tMeterPara.dwSessionNum,pApp->tMeterPara.meterType,RxSecBuf);
			//SID+EnData+MAC
			if(dwNum<10)
			{//02 00 00 0c 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 08 1b 08 1b 01 10 00 00 00 07 08 02 20 ab 1e 2b 87 d9 7f 72 41 81 fa 40 c7 80 e3 09 9b 0b b3 04 74 71 78 1f c4 d6 6d f8 69 25 f6 ec e5 04 05 cc 0b 25 00
				Trace(" Meter_SessionSet Failed ");
				pApp->secStep = 0;
				return FALSE;
			}
			//.TraceHex("Meter_SessionSet:",RxSecBuf,dwNum);
			dwNum = dwNum-4;
			pPara->wBufLen	+= (uint16)gdw698Buf_Num(&pPara->pTxBuff[pPara->wBufLen],&dwNum,TD21);
 			memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],dwNum);
			pPara->wBufLen += dwNum;
			pPara->pTxBuff[pPara->wBufLen++] = 4;
			memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[dwNum],4);
			pPara->wBufLen += 4;
			pPara->byType	= 1;
 			*pwFrameLen	= TxFm698Session(pSa,pPara,pBuf);
			pApp->secStep++;
			return TRUE;
		}
	    break;
	case 4: //业务处理
		{
			uint32 dwNum = 0,dwTmp;
			uint8 RxSecBuf[512];
			pPara->wBufLen = 0;
		//	printf("bySessionStatus = %d %d %d \n",pApp->tMeterPara.bySessionStatus,
		//		pApp->tMeterPara.secMeterKey.nNum,pFramePara->bySecType);
			if(!pApp->tMeterPara.bySessionStatus)
			{
				pApp->secStep = 0;
                return FALSE;
			}
			if(pFramePara->bySecType==1) //校时
			{
				//DATETIME_S dtTime;
				TTime ttime;
				uint8 Buf[7],len=0;
				GetTime(&ttime);
				Buf[len++] = ttime.wYear/256;
				Buf[len++] = ttime.wYear%256;
				Buf[len++] = ttime.Mon;
				Buf[len++] = ttime.Day;
				//Buf[len++] = GetWeek(&ttime);
				Buf[len++] = ttime.Hour;
				Buf[len++] = ttime.Min;
				Buf[len++] = ttime.Sec;
				//DATETIME_S_Time(&dtTime,&ttime,TD21);
				pApp->tMeterPara.secMeterData.nNum = Meter_EnSec_Data(pFramePara->encryptData.apdu.value,pFramePara->encryptData.apdu.nNum,pApp->tMeterPara.secMeterData.value);
				dwNum = Meter_JustTimeData(&pApp->tMeterPara.secMeterKey,Buf,&pApp->tMeterPara.secMeterData,RxSecBuf);
						
				if(pApp->tMeterPara.meterType>=0x100)
				{	
					if(dwNum<=10)
					{
						pApp->secStep = 0;
						return FALSE;
					}	
					dwTmp = dwNum-10;
					pPara->wBufLen	+= (uint16)gdw698Buf_Num(&pPara->pTxBuff[pPara->wBufLen],&dwTmp,TD21);
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[6],dwNum-10);
					pPara->wBufLen += dwNum-10;
					pPara->pTxBuff[pPara->wBufLen++] = 0; //SID_MAC
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],4);
					pPara->wBufLen += 4;
					pPara->pTxBuff[pPara->wBufLen++] = 8;
					pPara->pTxBuff[pPara->wBufLen++] = dwNum/256;
					pPara->pTxBuff[pPara->wBufLen++] = dwNum%256;
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],6);
					pPara->wBufLen += 6;
					pPara->pTxBuff[pPara->wBufLen++] = 4;
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[dwNum-4],4);
					pPara->wBufLen += 4;
				}
				else
				{		
					if(dwNum<=6)
					{
						pApp->secStep = 0;
						return FALSE;
					}	
					dwTmp = dwNum-6;
					pPara->wBufLen	+= (uint16)gdw698Buf_Num(&pPara->pTxBuff[pPara->wBufLen],&dwTmp,TD21);
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[6],dwTmp);
					pPara->wBufLen += dwTmp;
					pPara->pTxBuff[pPara->wBufLen++] = 3;
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],4);
					pPara->wBufLen += 4;
					pPara->pTxBuff[pPara->wBufLen++] = 2;
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[4],2);
					pPara->wBufLen += 2;					
				}			
			}
			else if(pFramePara->bySecType==2/*pApp->tMeterPara.meterType<0x100*/)
			{
				pApp->tMeterPara.secMeterData.nNum = Meter_EnSec_Data(pFramePara->encryptData.param.value,pFramePara->encryptData.param.nNum,pApp->tMeterPara.secMeterData.value);
				dwNum = Meter_SecPara1(&pApp->tMeterPara.secMeterKey,&pApp->tMeterPara.secMeterData,RxSecBuf);
				pApp->tMeterPara.secMeterData.nNum = Meter_EnSec_Data(pFramePara->encryptData.apdu.value,pFramePara->encryptData.apdu.nNum,pApp->tMeterPara.secMeterData.value);
				dwNum = Meter_SecPara2(&pApp->tMeterPara.secMeterKey,&pApp->tMeterPara.secMeterData,RxSecBuf,dwNum,RxSecBuf);
				if(dwNum<=10)
				{
					pApp->secStep = 0;
					return FALSE;
				}
				dwTmp = dwNum-10;
				pPara->wBufLen	+= (uint16)gdw698Buf_Num(&pPara->pTxBuff[pPara->wBufLen],&dwTmp,TD21);
				memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[6],dwNum-10);
				pPara->wBufLen += dwNum-10;
				pPara->pTxBuff[pPara->wBufLen++] = 0; //SID_MAC
				memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],4);
				pPara->wBufLen += 4;
				if(pApp->tMeterPara.meterType>=0x100)
				{	
					pPara->pTxBuff[pPara->wBufLen++] = 8;
					pPara->pTxBuff[pPara->wBufLen++] = dwNum/256;
					pPara->pTxBuff[pPara->wBufLen++] = dwNum%256;
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],6);
					pPara->wBufLen += 6;				
				}
				else
				{
					pPara->pTxBuff[pPara->wBufLen++] = 2;
					memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[4],2);
					pPara->wBufLen += 2;					
				}
				pPara->pTxBuff[pPara->wBufLen++] = 4;
				memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[dwNum-4],4);
				pPara->wBufLen += 4;
			}
			else if(pFramePara->bySecType==0) //升级无任务
			{
				pApp->tMeterPara.secMeterData.nNum = Meter_EnSec_Data(pFramePara->encryptData.apdu.value,pFramePara->encryptData.apdu.nNum,pApp->tMeterPara.secMeterData.value);
				dwNum = Meter_SecPara0(&pApp->tMeterPara.secMeterKey,&pApp->tMeterPara.secMeterData,RxSecBuf);
				if(dwNum<=10)
				{
					pApp->secStep = 0;
					return FALSE;
				}
				dwTmp = dwNum-10;
				pPara->wBufLen	+= (uint16)gdw698Buf_Num(&pPara->pTxBuff[pPara->wBufLen],&dwTmp,TD21);
				memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[6],dwNum-10);
				pPara->wBufLen += dwNum-10;
				pPara->pTxBuff[pPara->wBufLen++] = 0; //SID_MAC
				memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],4);
				pPara->wBufLen += 4;
				pPara->pTxBuff[pPara->wBufLen++] = 8;
				pPara->pTxBuff[pPara->wBufLen++] = dwNum/256;
				pPara->pTxBuff[pPara->wBufLen++] = dwNum%256;
				memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[0],6);
				pPara->wBufLen += 6;				
				pPara->pTxBuff[pPara->wBufLen++] = 4;
				memcpy(&pPara->pTxBuff[pPara->wBufLen],&RxSecBuf[dwNum-4],4);
				pPara->wBufLen += 4;
			}
			pPara->byType	= 1;
			*pwFrameLen	= TxFm698Secuity(pSa,pPara,pBuf);
		}
		pApp->secStep++;
		return TRUE;
	default:
		pApp->secStep = 0;
		break;
	}
	pApp->secStep = 0;
	return FALSE;
}

//明文读取的oad   //只有陕西要求明文读取电表时间
static BOOL _UnSafe_Oad(uint32 oad)
{
uint16 oi = HIWORD(oad);
uint8 hoi = HHBYTE(oad);
uint8 hboi = (hoi>>4);

	if(GetUserType() == MAR_HEI_LONG_JIANG)
	{
		if((oi == 0x4000)||(oi == 0x4001)||(oi == 0x4002)||(oi == 0x202C)||(oi==0xF101))
			return TRUE;
		else if(hboi == 0)
			return TRUE;
	}
	if(oi == 0x4000)
		return TRUE;
	return FALSE;
}

static BOOL gdw698M_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMGDW698 *pApp=(TMGDW698 *)pFramePara->App;
uint8 byI,byJ;
TGetPara Para={0};
RSD rsdd={0};
TTime tTime,oldtTime;
uint8 Buf[256];
uint32 dwInterval,_safeOADs[]={0x40020200}, _safeOADS_special[]={0x40020200, 0xF1010200};
uint16 wMPNo,wMaxOADLen = 0;
uint32 dwTmp;
uint8 byclass=1;
uint32 oad;
BOOL bfind2021 = FALSE;

	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	if(pFramePara->wMaxFrameLen<160)
		pFramePara->wMaxFrameLen = 160;
	pFramePara->realTxOadNum	= 0;
	pApp->byReqNext	= 0;
	pApp->framingType	= 0;
	*fNext	= (uint32)gdw698M_TxNext;
	getRandom(pApp->Rand);	
	*pwFrameLen	= 0;
	Para.pTxBuff= Buf;
	Para.wBufLen = 0;
	Para.wNum = 0;
	if(pFramePara->dwMainOad == 0xDF620304)
	{
		Para.pTxBuff[Para.wBufLen++] = 0;//piid
		Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[0],TD21);
		Para.pTxBuff[Para.wBufLen++] = dt_unsigned;
		Para.pTxBuff[Para.wBufLen++] = 1;
		Para.wNum++;
		pFramePara->realTxOadNum++;
		Para.byType	= 1;
		*pwFrameLen	= TxFm698Action(pSa,&Para,pBuf);
		return ((*pwFrameLen) != 0);
	}
	else if(pFramePara->dwMainOad == 0xDF620305)
	{
		return _meterSecrect(pFramePara,&Para,pSa,pBuf,pwFrameLen);
	}

	if(TSA2MPSeqNo(pSa,0,&wMPNo))
	{
		if(IsUseSafeMode(wMPNo))
		{
			Para.bUseSafeMode	= TRUE;
		}
	}
	if(pApp->SafeModeStep != 0xA5)
	{//请求安全模式
		if(TSA2MPSeqNo(pSa,0,&wMPNo) )
		{			
			if((!SafeModeIsInit(wMPNo))
				&&(pFramePara->byPlainText != 0x5A))
			{//快速抄读,不抄表号,适应台体分钟采集(第718项)
				Para.byType	= 2;
				Para.bUseSafeMode	= FALSE;
				if(GetUserType() == MAR_HEI_LONG_JIANG)
				{
					for(byI=0;byI<ArraySize(_safeOADS_special);byI++)
					{
						Para.wNum++;
						Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&_safeOADS_special[byI],TD21);
					}
				}
				else
				{
					for(byI=0;byI<ArraySize(_safeOADs);byI++)
					{
						Para.wNum++;
						Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&_safeOADs[byI],TD21);
					}
				}
				*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
				pApp->SafeModeStep	= 0x5A;
				return TRUE;
			}
		}
	}
	if(0xDF620302 == pFramePara->dwMainOad)
	{//增量事件采集0x33200200、单点对时
		memcpy(Para.Rand,pApp->Rand,16);
		if(pFramePara->wReqType == 0)
		{
			if(pFramePara->byStep == 0)
 			{
 				if(pFramePara->byIncEventCount == pFramePara->byIncEventNum && pFramePara->byIncEventCount==0 )
				{
					dwTmp	= 0x33200200;
					Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
					Para.wNum++;
					Para.byType		= 1;
					Para.bUseSafeMode = TRUE;
					*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
 					pFramePara->byStep++;
					return TRUE;
				}
				pFramePara->realTxOadNum = 0;
 				pFramePara->byStep++;
 			}
			else if(pFramePara->byStep == 0x80)
 			{
				pFramePara->byIncEventCount	= 0;
				pFramePara->byIncEventNum	= 0;	
 				dwTmp	= 0x33200200;
				Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
				Para.wNum++;
				Para.byType		= 1;
				Para.bUseSafeMode = TRUE;
				*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
 				pFramePara->byStep++;
				return TRUE;				
 			}			
			if(pFramePara->byIncEventCount < pFramePara->byIncEventNum)
			{//召唤事件
				Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->incOadds[pFramePara->byIncEventCount],TD21);
				rsdd.choice	= 9;
				rsdd.sel9.nLast	= 1;
				Para.wBufLen	+= gdw698buf_RSD(&Para.pTxBuff[Para.wBufLen],&rsdd,TD21);
				if( HIWORD(pFramePara->incOadds[pFramePara->byIncEventCount]) ==0x3E40 )
					Para.pTxBuff[Para.wBufLen++]= 4;
				else
					Para.pTxBuff[Para.wBufLen++]= 3;
				Para.pTxBuff[Para.wBufLen++]= 0;
				dwTmp = 0x20220200;
				Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
				Para.pTxBuff[Para.wBufLen++]= 0;
				dwTmp = 0x201E0200;
				Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
				Para.pTxBuff[Para.wBufLen++]= 0;
				dwTmp = 0x20200200;
				Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
				if( HIWORD(pFramePara->incOadds[pFramePara->byIncEventCount]) ==0x3E40 )
				{
					Para.pTxBuff[Para.wBufLen++]= 0;
					dwTmp = 0x20240200;
					Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
				}
				Para.byType	= 3;
				Para.wNum	= 1;
				Para.bUseSafeMode = TRUE;
				*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
				pFramePara->realTxOadNum	= 0;
				pFramePara->byIncEventCount++;
				return TRUE;
			}
		}
		else if(pFramePara->wReqType == 1)
		{
			if(pFramePara->byStep == 0)
			{
				dwTmp	= 0x40000200;
				Para.wBufLen= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
				Para.wNum	= 1;
				Para.byType		= 2;
				*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
				pFramePara->byStep++;
				return TRUE;
			}
		}
		return FALSE;
	}
	//.pApp->SafeModeStep = 0xFF;
	if(pFramePara->dwMainOad == 0)
	{//实时数据	(对电能\电压\电流召总不回则召分相)
		BOOL bunsafe = FALSE;
		memcpy(Para.Rand,pApp->Rand,16);
		for(byI=0;byI<pFramePara->oadNum;byI++)
		{
			if(!oi2class(HIWORD(pFramePara->txOads[byI]),&byclass))
				byclass	= 0;
			if(Para.wNum)
			{
				if(_UnSafe_Oad(pFramePara->txOads[byI]))
				{//当前为明文OAD
					if(!bunsafe)
						break;
				}
				else
				{
					if(bunsafe)
						break;
				}
			}
			else
			{//第一个oad
				if(_UnSafe_Oad(pFramePara->txOads[byI]))
				{
					bunsafe = TRUE;
					Para.bUseSafeMode	= FALSE;
				}
			}
			if(LLBYTE(pFramePara->txOads[byI]) && ((uint8)(byclass-1) < 5))//数据库支持转换的5种类型
			{
				oad = pFramePara->txOads[byI]&0xFFFFFF00;
				for(byJ=0;byJ<byI;byJ++)
				{
					if((pFramePara->txOads[byJ]&0xFFFFFF00) == oad)
						break;
				}
				wMaxOADLen += get_max_OAD_reponse_len(oad);
				if(wMaxOADLen > pFramePara->wMaxFrameLen)
					break;
				if(byJ >= byI)
				{
					Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&oad,TD21);
					Para.wNum++;
				}	
			}
			else
			{
				wMaxOADLen += get_max_OAD_reponse_len(pFramePara->txOads[byI]);
				if(wMaxOADLen > pFramePara->wMaxFrameLen)
					break;
				Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[byI],TD21);
				Para.wNum++;
			}				
			pFramePara->realTxOadNum++;
		}
		if(Para.wNum)
		{
			Para.byType		= 2;
			*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
		}
	}
	else if(0xDF620301 == pFramePara->dwMainOad)
	{//事件采集
		memcpy(Para.Rand,pApp->Rand,16);
		if(pFramePara->byExtFunc&BIT5)
		{
			rsdd.choice	= 9;
			rsdd.sel9.nLast	= 1;
		}
		else
		{
			rsdd.choice			= 2;
			rsdd.sel2.oad.value	= 0x201E0200;	//冻结时标
			rsdd.sel2.span.type = dt_TI;
			rsdd.sel2.span.ti.unit = 0;
			rsdd.sel2.span.ti.value = 0;
			dwInterval	= pFramePara->dwTMOffset;
			if(dwInterval == 0)
				return FALSE;
			if(dwInterval == 0xFFFFFFFF)
			{
				Sec2Time(pFramePara->dwDataReqTime,&oldtTime);
				oldtTime.Mon--;
				if(oldtTime.Mon == 0)
				{
					oldtTime.Mon	= 12;
					oldtTime.wYear--;
				}
			}
			else
				Sec2Time(pFramePara->dwDataReqTime-dwInterval,&oldtTime);
			
			Sec2Time(pFramePara->dwDataReqTime,&tTime);
			rsdd.sel2.from.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel2.from.tmVal,&oldtTime,TD21);
			rsdd.sel2.to.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel2.to.tmVal,&tTime,TD21);
		}
		Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->eventRoad.oadMain.value,TD21);
		Para.wBufLen	+= gdw698buf_RSD(&Para.pTxBuff[Para.wBufLen],&rsdd,TD21);
		dwTmp	= pFramePara->eventRoad.oadCols.nNum;
		if(dwTmp > 32)
			dwTmp	= 32;
		Para.wBufLen	+= gdw698Buf_Num(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
		for(byI=0;(byI<pFramePara->eventRoad.oadCols.nNum);byI++)
		{
			Para.pTxBuff[Para.wBufLen++]	= 0;
			dwTmp	= pFramePara->eventRoad.oadCols.oad[byI].value;
			Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dwTmp,TD21);
		}
		Para.wNum	= 1;
		Para.byType	= 3;
		*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
		pFramePara->realTxOadNum	= 1;
	}
	else //.if((pFramePara->dwMainOad == 0x5002)||(pFramePara->dwMainOad == 0x5003))
	{//分钟冻结、小时冻结
		memcpy(Para.Rand,pApp->Rand,16);
		switch(pFramePara->recdRow.choice)
		{
		case 1: //按上x次采集
			rsdd.choice	= 9;
			if((pFramePara->dwMainOad==0x50040200)&&(pFramePara->recdRow.num==1))
			{//针对补抄上x日
				uint32 dwDays;
				GetTime(&tTime);
				dwTmp = Time2Sec(&tTime)/60/1440;
				dwDays = (uint32)(dwTmp - pFramePara->dwDataReqTime/60/1440);
				rsdd.sel9.nLast	= pFramePara->recdRow.num+dwDays;
			}
			else
				rsdd.sel9.nLast	= pFramePara->recdRow.num;
			break;
		case 2: //按冻结时标采集
			rsdd.choice	= 1;
			//.Sec2Time(pFramePara->dwDataReqTime,&tTime);
			if((pFramePara->dwDataSaveTime/60)%1440 == 1439)
				Sec2Time(pFramePara->dwDataSaveTime+60,&tTime);
			else if(((pFramePara->dwDataReqTime/60/1440)*1440-(pFramePara->dwDataSaveTime/60/1440)*1440)==1440 )//针对存储时标为上日0点0分的情形,应该采集当日0点0分
				Min2Time((pFramePara->dwDataReqTime/60),&tTime);
			else	
				Min2Time((pFramePara->dwDataSaveTime/60),&tTime);
			if(pFramePara->dwMainOad==0x50060200)
			{
				tTime.Day = 1;
				tTime.Hour = 0;
			}
				//.Min2Time(((pFramePara->dwDataSaveTime/60)/1440)*1440,&tTime);
			rsdd.sel1.oad.value		= 0x20210200;	//冻结时间
			rsdd.sel1.value.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel1.value.tmVal,&tTime,TD21);
			break;
		case 3: //按区间采集(曲线)
			rsdd.choice	= 2;
			if(pFramePara->wTMNum > 1)
			{
				Sec2Time(pFramePara->dwDataSaveTime,&oldtTime);
				Sec2Time(pFramePara->dwDataSaveTime+(TI2Mins(&pFramePara->recdRow.ti)*(pFramePara->wTMNum-1)+1)*60,&tTime);
			}
			else
			{
				Sec2Time(pFramePara->dwDataSaveTime,&oldtTime);
				Sec2Time(pFramePara->dwDataSaveTime+60,&tTime);
			}
			rsdd.sel2.from.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel2.from.tmVal,&oldtTime,TD21);
			rsdd.sel2.to.type	= dt_datetime_s;
			DATETIME_S_Time(&rsdd.sel2.to.tmVal,&tTime,TD21);
			rsdd.sel2.oad.value	= 0x20210200;	//冻结时标
			rsdd.sel2.span.type	= dt_TI;
			rsdd.sel2.span.ti.unit	= pFramePara->recdRow.ti.unit;
			rsdd.sel2.span.ti.value	= pFramePara->recdRow.ti.value;
			//电表要求曲线分钟冻结的单位只能是分,小时1冻结的单位只能是小时
			if((pFramePara->dwMainOad == 0x50020200)&&(rsdd.sel2.span.ti.unit != 1))
			{
				rsdd.sel2.span.ti.unit	= 1;//分钟的单位
				rsdd.sel2.span.ti.value	= TI2Mins(&pFramePara->recdRow.ti);
			}
			else if((pFramePara->dwMainOad == 0x50030200)&&(rsdd.sel2.span.ti.unit != 2))
			{
				rsdd.sel2.span.ti.unit	= 2;
				rsdd.sel2.span.ti.value	= TI2Mins(&pFramePara->recdRow.ti)/60;
			}
			break;
		case 0://马玉可
			if(pFramePara->byReal_Frz)
				break;
		default:			
			Trace("选择方法[%d]错误!!!",pFramePara->recdRow.choice);
			return FALSE;
		}
		if(pFramePara->byReal_Frz)
		{			
			for(byI=0;byI<pFramePara->oadNum;byI++)
			{
				wMaxOADLen += get_max_OAD_reponse_len(pFramePara->txOads[byI]);
				if( wMaxOADLen > pFramePara->wMaxFrameLen )
					break;
				if(pFramePara->txOads[byI] != 0x20210200)
				{
					Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[byI],TD21);
					Para.wNum++;
				}				
				pFramePara->realTxOadNum++;
			}
			if(Para.wNum)
			{
				Para.byType		= 2;
				*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
			}
			if((pFramePara->dwMainOad==0x50020200) || (pFramePara->dwMainOad==0x50030200))
			{
				if(pFramePara->dwTMOffset != pApp->byOldTMOffset)
				{
					pApp->byOldTMOffset = (uint8)pFramePara->dwTMOffset;
					pApp->byFreshFrzTime = 0;
				}
			}
		}
		else
		{
			uint16 dwNumPos = 0;
			Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->dwMainOad,TD21);
			Para.wBufLen	+= gdw698buf_RSD(&Para.pTxBuff[Para.wBufLen],&rsdd,TD21);
			dwNumPos = Para.wBufLen;
			Para.pTxBuff[Para.wBufLen++]	= 0;
			for(byI=0;byI<pFramePara->oadNum;byI++)
			{
				if(!oi2class(HIWORD(pFramePara->txOads[byI]),&byclass))
					byclass	= 0;
				if(LLBYTE(pFramePara->txOads[byI]) && (((pFramePara->dwMainOad==0x50020200)&&((byclass==3)||(byclass==4)))
					|| (((pFramePara->dwMainOad!=0x50020200)&&(pFramePara->dwMainOad!=0x50030200))&&(byclass==1))))
				{//分钟冻结的遥测量、日月结算日冻结的电能用块去抄读
					oad = pFramePara->txOads[byI]&0xFFFFFF00;
					for(byJ=0;byJ<byI;byJ++)
					{
						if((pFramePara->txOads[byJ]&0xFFFFFF00) == oad)
							break;
					}
					if(byJ >= byI)
					{
						wMaxOADLen += get_max_OAD_reponse_len(oad);
						if(wMaxOADLen>pFramePara->wMaxFrameLen)
							break;
						Para.pTxBuff[dwNumPos]++;
						Para.pTxBuff[Para.wBufLen++] = 0;
						Para.wBufLen+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&oad,TD21);
					}
				}
				else if((byclass==12) || (byclass==23))
				{//脉冲或者总加组剔除
					pFramePara->realTxOadNum++;
					continue;
				}
				else
				{
					wMaxOADLen += get_max_OAD_reponse_len(pFramePara->txOads[byI]);
					if(wMaxOADLen>pFramePara->wMaxFrameLen)
						break;
					Para.pTxBuff[dwNumPos]++;
					Para.pTxBuff[Para.wBufLen++]	= 0;
					Para.wBufLen	+= gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&pFramePara->txOads[byI],TD21);	
				}
				if(pFramePara->txOads[byI]==0x20210200)
					bfind2021 = TRUE;
				pFramePara->realTxOadNum++;
			}
			if((pFramePara->dwMainOad==0x50020200) || (pFramePara->dwMainOad==0x50030200) || (pFramePara->dwMainOad==0x50040200)||
			   (pFramePara->dwMainOad==0x50050200) || (pFramePara->dwMainOad==0x50060200))
			{//默认增加20210200
				if(!bfind2021)
				{
					uint32 dw2021OAD = 0x20210200;
					Para.pTxBuff[dwNumPos]	+= 1;
					Para.pTxBuff[Para.wBufLen++]	= 0;
					Para.wBufLen += gdw698buf_OAD(&Para.pTxBuff[Para.wBufLen],&dw2021OAD,TD21);
				}
			}
			Para.wNum	= 1;
			Para.byType	= 3;
			*pwFrameLen	= TxFm698Read(pSa,&Para,pFramePara->bAddPrefix,pBuf);
		}
	}
	return ((*pwFrameLen) != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : gy_MGDW698
//	函数功能 : 698表客户端接口
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : void
//	参数说明 : HPARA hPara
///////////////////////////////////////////////////////////////
void gy_MGDW698(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)gdw698M_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)gdw698M_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)gdw698_SearchOneFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)gdw698M_TxMonitor;
}

void Tx_Search_698(TCommIO *pTx,uint8 *pAddr)
{
uint32 dwOAD=0x40010200;
TSA sa;
TGetPara para={0};
uint8 TxBuf[100];

	memset(&sa,0,sizeof(TSA));
	sa.len = 5;
	sa.type = 1; //通配地址
	memcpy(sa.addr,pAddr,6);
	para.byType	= 1;
	para.pTxBuff= TxBuf;
	para.wBufLen	+= gdw698buf_OAD(&para.pTxBuff[para.wBufLen],&dwOAD,TD21);
	pTx->WritePtr	= pTx->ReadPtr	= 0;
	pTx->WritePtr	= TxFm698Read(&sa,&para,TRUE,pTx->Buf);
}
#endif
