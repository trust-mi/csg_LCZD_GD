///////////////////////////////////////////////////////////////
//	文 件 名 :Report.c
//	文件功能 :698( 上报数据 )
//	作    者 : 蒋剑跃
//	创建时间 : 2017年6月16日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 :
//	历史记录 :2021.11.27 马玉可 增加_methodswitch()函数,用于分钟冻结主动上报时,方法10变成
//  方法7读数据中心,防止两个有交集的方案中，数据项多的那个数据读不出来(数据中心的问题)
//  2022.1.18 马玉可 增加上报json文件功能函数
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "userdb.h"
#include "gy.h"
#include "../SGDW698/SGDW698.h"
#include "Report.h"
#include "jsonex.h"
extern uint32 getTxApduLen(TCommIO *pTx,uint8 byType);
extern DAR sys_get_oad_data(uint32 oad,uint8 byPrivte,uint32 offset,uint8 *pBuf,uint32 *pdwlen,BOOL *bNext);
extern DAR sys_get_rec_data(uint32 oad,uint8 byPrivte,uint8 *pPara,uint32 offset,uint8 *pBuf,uint32 *pdwlen,BOOL *bNext,uint32 *dwRealOffset);
extern void InitUpRecInfo(uint32 dwMainOAD,uint32 dwStartS,uint32 dwEndSecs,TRecRead *pRecRead,uint8 *pFlags);
extern DAR get_rec_data(uint32 oad,uint8 byPrivte,HPARA hPara,uint8 *pBuf,uint32 *pdwlen);
extern int Encrypt_ByteData(unsigned char* pKey,int nKeyLen,unsigned char* pIV,int nIVLen,unsigned char* pHDR,int nHdrLen,unsigned char* pPlaintext,int nPtextLen,unsigned char* pOutCiphertext,unsigned char* pOutTag);
extern BOOL Checkwhether_SGCMTest(void);

static TUpTaskInfo2 *_pGetUpTaskInfo(TSGDW698 *pSGDW698)
{//获得当前执行上报任务信息,当前任务发生调整作特殊处理
	if(pSGDW698->upTask.byRPtr != pSGDW698->upTask.byWPtr)
	{
		return &pSGDW698->upTask.UpTaskList[pSGDW698->upTask.byRPtr%MAX_UPTASK_NUM];
	}
	return NULL;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_Apdu_REPORT_response_len
//	函数功能 : 获得APDU的总长度
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月16日
//	返 回 值 : uint16
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint32 get_Apdu_REPORT_response_len(uint8 *pAPDU)
{
uint32 dwRc=0,dwNum,i;
uint8 choice;

	choice	= pAPDU[dwRc++];
	dwRc++;//PIID
	switch(choice)
	{
	case 1: //上报若干个对象属性的响应
	case 2: //上报若干个记录型对象属性的响应
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
			dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	}
	return dwRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _Encry_AES128
//	函数功能 : AES128加密接口
//	处理过程 :
//	备    注 : 采用固定长度的加密,加密前后报文长度相等
//	作    者 : myk
//	时    间 : 2022年10月11日
//	返 回 值 : void
//	参数说明 : 
///////////////////////////////////////////////////////////////
static void _Encry_AES128(uint8 *pIn,uint8 *pOut,uint32 dwLenth)
{
uint32 key_len=16,IV_len=12,hDD_len=0;
uint8 key[16]={'W','L','J','Z','L','X','S','W','W','S','X','L','Z','J','L','W'};
uint8 IV[12]={'W','S','X','L','Z','J','L','W',0,0,0,1};
uint8 tag[20]={0};
uint8 hDR[10]={0};

	Encrypt_ByteData(key,key_len,IV,IV_len,hDR,hDD_len,pIn,dwLenth,pOut,tag);
}

uint32 report_Notification(TSGDW698 *pSGy,uint8 byType,TReportPara *para,uint8 *pBuf)
{
TSUp698Para *psys=pGetSUp698Para();
uint32 dwLen,dwAPDULen=0,dwOffset=0,i,tmp;
uint8 *pAPDU;
uint8 Buf[16];
uint8 tmpBuf[1024];
TSA	sa;

	GetSysCfgTSA(&sa);
	if(para->dwEventOAD==0x31200200)
	{
		sa.len = sa.len +1;
		dwLen	= Make698FrameHead(&sa,pBuf,2,0);//get_client_addr()
	}
//	else if((para->dwEventOAD==0x31400200) || (para->dwEventOAD==0x36000200) || (para->dwEventOAD==0x36010200) || (para->dwEventOAD==0x36020200))
//		dwLen	= Make698FrameHead(&sa,pBuf,0,0);
	else
		dwLen	= Make698FrameHead(&sa,pBuf,0,0);//get_client_addr()
	if(psys->safeMode_ctrl & BIT0)
		dwOffset	= 5;
	pAPDU	= &pBuf[dwLen+dwOffset];
	pAPDU[dwAPDULen++]	= REPORT_Notification;
	pAPDU[dwAPDULen++]	= byType;
	if(para->bGiven)
		pAPDU[dwAPDULen++]	= para->byPIID;
	else
		pAPDU[dwAPDULen++]	= 9; //PIID
	switch(byType)
	{
	case 1:
	case 2:
	case 4:
		tmp	= para->dwNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&tmp,TD21);
		break;
	case 3:
		break;
	}
	memcpy(&pAPDU[dwAPDULen],para->pTxBuff,para->dwBufLen);
	dwAPDULen	+= para->dwBufLen;
	pAPDU[dwAPDULen++] = 0; //跟随上报
	pAPDU[dwAPDULen++] = 0; //安全标签
	if(dwOffset)
	{//安全模式上报
		pBuf[dwLen++]= Security_Request;
		if(pSGy->SDTTuEn==0x12345678)
		{
			pBuf[dwLen++]= 1; //AES128 密文
			memset(tmpBuf,0,sizeof(tmpBuf));
			_Encry_AES128(&pAPDU[0],tmpBuf,dwAPDULen);
		}
		else
			pBuf[dwLen++]= 0; //明文应用数据单元
		TESAM_AutoReport((uint16)dwAPDULen,pAPDU);
		memcpy(Buf,&pAPDU[dwAPDULen],16);
		dwLen	+= gdw698Buf_Num(&pBuf[dwLen],&dwAPDULen,TD21);
		if(pSGy->SDTTuEn!=0x12345678)
		{//非山东推送TTU的时候,用ESAM加密
			if((uint32)(&pBuf[dwLen]) != (uint32)(pAPDU))
			{
				for(i=0;i<dwAPDULen;i++)
					pBuf[dwLen+i]	= pAPDU[i];
			}
		}
		else
		{
			for(i=0;i<dwAPDULen;i++)
				pBuf[dwLen+i]	= tmpBuf[i];
		}
		dwLen	+= dwAPDULen;
		pBuf[dwLen++]= 2;
		pBuf[dwLen++]= 12;
		memcpy(&pBuf[dwLen],Buf,12);//RN
		dwLen	+= 12;
		pBuf[dwLen++]= 4;
		memcpy(&pBuf[dwLen],&Buf[12],4);//MAC
		dwLen	+= 4;
	}
	else
		dwLen	+= dwAPDULen;
	return Add698FrameTail(pBuf,(uint8)(CTRL_DIR | 3),(uint16)(dwLen-1));
}

static void _incEventRPtr(TSGDW698 *pGy)
{
	pGy->UpEventCount	= 0;
	IncEventPtr(pGy->EventUserNo);
}

static uint32 _getPortOAD(TSGDW698 *pGy)
{
TProtocol *pPro=GethProtocol();
uint32 portOAD=0xFFFFFFFF;

	if(pPro->wPortType == PORT_PPP1)
		portOAD	= 0x45000200;
	if(pPro->wPortType == PORT_PPP2)
		portOAD	= 0x45010200;
	else if(pPro->wPortType == PORT_ETNERNETA)
		portOAD	= 0x45100200;
	else if(pPro->wPortType == PORT_ETNERNETB)
		portOAD	= 0x45110200;
	else if(pPro->wPortType == PORT_SERIAL)
		portOAD	= 0xF2010201+pPro->wPortNo;
	return portOAD;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _powerEventReport
//	函数功能 : 根据上报标识判断上电事件是否主动上报
//	处理过程 : 停电事件不判,直接上报;33090206内容的BIT7,如果置位则不判断上报标识,立即报
//	备    注 : 浙江要求
//	作    者 : myk
//	时    间 : 2023年2月21日
//	返 回 值 : BOOL
//	参数说明 : 
///////////////////////////////////////////////////////////////
static BOOL _powerEventReport(uint8 *pData,uint16 wLenth)
{
uint8 *pRCSD;
uint8 *pBuf=NULL;
uint8 byI,byJ,csdNum;
uint8 choice,byFlag=0;
uint16 dataLen,wLen=0;
uint32 dwMaxLen=0;
uint32 oadd,dwRecNum;
BOOL bEnd=FALSE;
BOOL bRc=FALSE,bOnEvent=TRUE;
CSD csdd;

	dwMaxLen = max(wLenth,512);
	pBuf = gdw698_malloc(dwMaxLen);
	if(NULL!=pBuf)
	{
		memcpy(pBuf,pData,wLenth);
		wLen	+= gdw698buf_OAD(&pBuf[wLen],&oadd,TD12);
		pRCSD	= &pBuf[wLen];
		wLen	+= objGetDataLen(dt_RCSD,&pBuf[wLen],MAX_NUM_NEST);
		csdNum	= get_csd_num_of_RCSD(pRCSD);
		choice	= pBuf[wLen++];
		if(choice)
		{
			wLen += gdw698Buf_Num(&pBuf[wLen],&dwRecNum,TD12);
			for(byI=0;byI<dwRecNum;byI++)
			{
				bOnEvent=TRUE;
				for( byJ=0; byJ<csdNum; byJ++)
				{
					get_no_csd_of_RCSD(pRCSD,byJ,&csdd);
					dataLen = objGetDataLen((OBJ_DATA_TYPE)pBuf[wLen],&pBuf[wLen+1],MAX_NUM_NEST)+1;
					if(csdd.oad.value==0x20240200)
					{
						if((pBuf[wLen]==dt_enum)&&(pBuf[wLen+1]==0))//停电事件上报
						{
							bRc = TRUE;
							bOnEvent = FALSE;
						}
					}
					if((csdd.oad.value==0x33090206)&&bOnEvent)
					{
						if((pBuf[wLen]==dt_bit_string)&&(pBuf[wLen+1]==8))
						{
							gdw698buf_Bit8Str(&pBuf[wLen+2],&byFlag,TD12);
							if(byFlag&BIT7)
							{
								bRc = TRUE;
								byFlag &= ~BIT7;
								gdw698buf_Bit8Str(&pBuf[wLen+2],&byFlag,TD21);
							}
							else if((byFlag&0x3)==0x3)
							{
								bRc = TRUE;
							}
							else
								bRc = FALSE;
						}
					}
					wLen += dataLen;
					if(wLen>=wLenth)
					{
						bEnd = TRUE;
						break;
					}
				}
				if(bEnd)
					break;
			}
			memcpy(pData,pBuf,wLenth);
		}
		gdw698_free(pBuf);
	}
	return bRc;
}

static BOOL _event_UpDaemon(TSGDW698 *pGy)
{//事件主动上报
uint16 i,wLen,j,wEventNum;
TCommIO *pTx=GetTx();
BOOL bRc=FALSE;
TReportPara para={0};
uint8 Buf[1536],byMax=1;
TSUp698Para *pSUp698Para=pGetSUp698Para();
TProtocol *pPro=(TProtocol*)GethProtocol();
TSlavePara *pCfg=(TSlavePara *)pPro->hPara;
uint32 portOAD,dwEventOAD;
uint16 wOffset=0,wOffset2=0;

	if(pGy->UpEventCount < pCfg->byRetryNum)
	{//避免发送但主站一直无应答的情形
		if(pGy->UpEventNum && pGy->wUpEventLen 
			&&(pGy->wUpEventLen < (uint16)(pTx->BufSize-MAX_HEAD_TAIL_LEN)))
		{			
			pGy->UpEventCount++;
			para.pTxBuff	= pGy->UpEventBuf;
			para.dwBufLen	= pGy->wUpEventLen;
			para.dwEventOAD	= pGy->dwEventOAD;
			para.dwNum		= 1;			
			pTx->ReadPtr	= 0;
			if( (para.dwEventOAD>>16)==0xFF10 )
				pTx->WritePtr	= report_Notification(pGy,3, &para,pTx->Buf);
			else
				pTx->WritePtr	= report_Notification(pGy,2, &para,pTx->Buf);
			pGy->dwUpCtrl	= UP_EVENT;
			pGy->dwOldUpTime= GetMSecs();
			return TRUE;
		}		
	}
	pGy->wUpEventLen	= 0;
	pGy->UpEventNum		= 0;
	//1、事件上报第一步，判断是否有新发生事件
	wEventNum	= GetEventNum(pGy->EventUserNo);
	if(wEventNum == 0)
		return FALSE;
	portOAD	= _getPortOAD(pGy);
	if(pSUp698Para->upPortOADs.nNum)
	{//当前通道是否允许上报
		for(j=0;(j<(int)pSUp698Para->upPortOADs.nNum)&&(j<OOP_MAX_OADS);j++)
		{//上报通道是否允许
			if(HIWORD(pSUp698Para->upPortOADs.oad[j].value) == HIWORD(portOAD))
			{
				if( (HIWORD(portOAD) != 0xF201)
					||(LLBYTE(pSUp698Para->upPortOADs.oad[j].value) == LLBYTE(portOAD)) )
					break;
			}
		}
		if((j >= (int)pSUp698Para->upPortOADs.nNum)||(j>=OOP_MAX_OADS))
		{
			for(i=0;i<wEventNum;i++)
				_incEventRPtr(pGy);
			return FALSE;
		}
	}	
	for(i=0;i<wEventNum;i++)
	{
		wLen	= sizeof(Buf);
		
		if(ReadNewEvent(pGy->EventUserNo,(uint8)(pGy->SDTTuEn == 0x12345678),Buf,&wLen,&dwEventOAD))
		{//事件		
			if(pGy->SDTTuEn == 0x12345678)
			{//TTU上传口只传电能表停电事件
				if(HIWORD(dwEventOAD) != 0x3011)
				{
					_incEventRPtr(pGy);
					continue;
				}				
			}
			if((dwEventOAD==0x31060200)&&(pSUp698Para->dwMaskFunc&BIT0))
			{
				if(!_powerEventReport(Buf,wLen))
				{
					_incEventRPtr(pGy);
					continue;
				}
			}
			if(((wLen-wOffset2+wOffset) < sizeof(pGy->UpEventBuf))&&(wLen > wOffset2))
			{	
				memcpy(&pGy->UpEventBuf[wOffset],&Buf[wOffset2],wLen-wOffset2);				
				wOffset	+= (uint16)(wLen-wOffset2);
				//事件数据太大(超过缓冲区),丢弃				
				if(wOffset <= (pTx->BufSize-MAX_HEAD_TAIL_LEN))
				{				
					if(pGy->UpEventNum)
					{
						if(dwEventOAD != para.dwEventOAD)
							break;
					}
					else
					{
						para.dwEventOAD	= dwEventOAD;
						//找到记录个数位置
						wOffset2	= objGetDataLen(dt_OAD,Buf,MAX_NUM_NEST);
						if( (para.dwEventOAD>>16)!=0xFF10 )
						{
							wOffset2	+= (uint16)objGetDataLen(dt_RCSD,&Buf[wOffset2],MAX_NUM_NEST);
							wOffset2	+= 2;//[0x01 (dt_array)] [个数]
						}	
						if((HIWORD(dwEventOAD) == 0x3011)||(HIWORD(dwEventOAD) == 0x3105))
							byMax	= 10;
					}	
					_incEventRPtr(pGy);					
					pGy->wUpEventLen	= wOffset;
					pGy->UpEventNum++;
					if( (para.dwEventOAD>>16)!=0xFF10 )
						pGy->UpEventBuf[wOffset2-1]	= pGy->UpEventNum;
					if(pGy->UpEventNum >= byMax)	
						break;
				}
				else if(pGy->UpEventNum)
					break;
			}
			else if(pGy->UpEventNum)
				break;
			else//太大,跳过
				_incEventRPtr(pGy);
		}
		else
		{
			_incEventRPtr(pGy);
			break;
		}
	}
	pGy->UpEventCount	= 0;
	if(pGy->UpEventNum)
	{
		para.pTxBuff	= pGy->UpEventBuf;
		para.dwBufLen	= pGy->wUpEventLen;
		para.dwNum		= 1;
		pGy->dwEventOAD	= para.dwEventOAD;
		pTx->ReadPtr	= 0;
		if( (para.dwEventOAD>>16)==0xFF10 )
			pTx->WritePtr	= report_Notification(pGy,3, &para,pTx->Buf);
		else
			pTx->WritePtr	= report_Notification(pGy,2, &para,pTx->Buf);
		if(pTx->WritePtr)
		{					
			//.TraceHex("t2",pTx->Buf,pTx->WritePtr);
			pGy->dwUpCtrl	= UP_EVENT;
			pGy->dwOldUpTime= GetMSecs();	
			bRc	= TRUE;
		}
	}
	return bRc;
}

static void _addUpTaskToExeQueue(TSGDW698 *pSGDW698,TUpTaskInfo2 *pUpTaskInfo)
{
uint8 byI,byJ,byNum;
uint32 dwPrio1,dwPrio2,dwTime;
TUpTaskInfo2 UpTaskInfo2;

	memcpy(&pSGDW698->upTask.UpTaskList[pSGDW698->upTask.byWPtr%MAX_UPTASK_NUM],pUpTaskInfo,sizeof(TUpTaskInfo2));
	pSGDW698->upTask.byWPtr++;
	byNum	= (uint8)(pSGDW698->upTask.byWPtr-pSGDW698->upTask.byRPtr);	
	dwTime	= GetSec();
	if(byNum >= 2)
	{
		for(byI=0;byI<(uint8)(byNum-1);byI++)
		{
			for(byJ=(uint8)(byI+1);byJ<byNum;byJ++)
			{
				//1、每抄读一轮，优先级下降2000（用于保证新任务能执行）
				dwPrio1	= pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM].dwPrio;
				if(pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM].dwInterval)
				{
					dwPrio1	+= ((dwTime-pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM].dwSTime)/pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM].dwInterval)*2000*16;
				}
				dwPrio1	+= pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM].byUpCount*2000;
				//2、其他任务每超过一个采集采集周期,任务优先级提高16*2000
				dwPrio2	= pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwPrio;
				if(pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwInterval)
				{
					dwPrio2	+= ((dwTime-pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwSTime)/pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwInterval)*2000*16;
				}
				dwPrio2	+= pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM].byUpCount*2000;
				
				if(dwPrio1 > dwPrio2)
				{//交换
					memcpy(&UpTaskInfo2,&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
					memcpy(&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM],&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
					memcpy(&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM],&UpTaskInfo2,sizeof(TUpTaskInfo2));
				}
				else if(dwPrio1 == dwPrio2)
				{
					if(pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM].dwSTime > pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwSTime)
					{//交换
						memcpy(&UpTaskInfo2,&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
						memcpy(&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM],&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
						memcpy(&pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byJ)%MAX_UPTASK_NUM],&UpTaskInfo2,sizeof(TUpTaskInfo2));
					}
				}
			}
		}
	}
	if((byNum+4) > MAX_UPTASK_NUM)
	{
		byI		= pSGDW698->upTask.byWPtr-4;
		for(;byI != pSGDW698->upTask.byWPtr;byI++)
		{
			pSGDW698->upTask.UpTaskList[(pSGDW698->upTask.byRPtr+byI)%MAX_UPTASK_NUM].byTaskNo	= 0;
		}
		pSGDW698->upTask.byWPtr	-= 4;
	}	
}

static void _addUpTaskToReUpQueue(TSGDW698 *pSGDW698,TUpTaskInfo2 *pUpTaskInfo)
{
uint8 byI,byJ,byNum;
uint32 dwPrio1,dwPrio2,dwTime,dwNo;
TUpTaskInfo2 UpTaskInfo2;

	dwTime	= GetSec();
	if(pUpTaskInfo->dwInterval == 0)
		return;

	if (GetUserType() == MAR_JI_LIN)
	{
		if (pUpTaskInfo->dwInterval == 900)
			dwNo = 24;
		else
			dwNo = 3;
	}
	else
		dwNo = 3;

	if((uint32)((uint32)(dwTime-pUpTaskInfo->dwSTime)/pUpTaskInfo->dwInterval) > dwNo)//默认超过3个周期的不在补报
		return;	
	memcpy(&pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byWPtr%MAX_UPTASK_NUM],pUpTaskInfo,sizeof(TUpTaskInfo2));
	pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byWPtr%MAX_UPTASK_NUM].byUpCount++;
	pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byWPtr%MAX_UPTASK_NUM].dwLastUpTime	= GetSec();
	pSGDW698->reUpTask.byWPtr++;
	byNum	= (uint8)(pSGDW698->reUpTask.byWPtr-pSGDW698->reUpTask.byRPtr);
	if(byNum >= 2)
	{
		for(byI=0;byI<(uint8)(byNum-1);byI++)
		{
			for(byJ=(uint8)(byI+1);byJ<byNum;byJ++)
			{
				//1、每抄读一轮，优先级下降2000（用于保证新任务能执行）
				dwPrio1	= pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM].dwPrio;
				if(pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM].dwInterval)
				{
					dwPrio1	+= ((dwTime-pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM].dwSTime)/pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM].dwInterval)*2000*4;
				}
				dwPrio1	+= pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM].byUpCount*2000;
				//2、其他任务每超过一个采集采集周期,任务优先级提高16*2000
				dwPrio2	= pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwPrio;
				if(pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwInterval)
				{
					dwPrio2	+= ((dwTime-pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwSTime)/pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwInterval)*2000*4;
				}
				dwPrio2	+= pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM].byUpCount*2000;
				
				if(dwPrio1 > dwPrio2)
				{//交换
					memcpy(&UpTaskInfo2,&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
					memcpy(&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM],&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
					memcpy(&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM],&UpTaskInfo2,sizeof(TUpTaskInfo2));
				}
				else if(dwPrio1 == dwPrio2)
				{
					if(pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM].dwSTime > pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM].dwSTime)
					{//交换
						memcpy(&UpTaskInfo2,&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
						memcpy(&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM],&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
						memcpy(&pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byJ)%MAX_UPTASK_NUM],&UpTaskInfo2,sizeof(TUpTaskInfo2));
					}
				}
			}
		}
	}
	if((byNum+4) > MAX_UPTASK_NUM)
	{
		byI		= (uint8)(pSGDW698->reUpTask.byWPtr-4);
		for(;byI != pSGDW698->reUpTask.byWPtr;byI++)
		{
			pSGDW698->reUpTask.UpTaskList[(pSGDW698->reUpTask.byRPtr+byI)%MAX_UPTASK_NUM].byTaskNo	= 0;
		}
		pSGDW698->reUpTask.byWPtr	-= 4;
	}	
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _methodswitch
//	函数功能 : 方法10-->方法7
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2021年11月27日
//	返 回 值 : void
//	参数说明 : OOP_RSD_T *pRSD,TI *pTi
///////////////////////////////////////////////////////////////
static void _methodswitch(OOP_RSD_T *pRSD,TI *pTi)
{
	if(pTi==NULL) return;
	switch(pRSD->choice)
	{
	default:break;
	case 10:
		if(pRSD->sel10.nTimes==1)
		{
			pRSD->choice = 7;
			memcpy(&pRSD->sel7.ms,&pRSD->sel10.ms,sizeof(OOP_MSP_T));
			pRSD->sel7.ti.unit = pTi->unit;
			pRSD->sel7.ti.value = pTi->value;
		}
		break;
	}
}

static BOOL _task_Up(TSGDW698 *pGy)
{//任务上报处理
TCommIO *pTx=GetTx();
uint32 max_data_len,tmp,dwTxLen=0;
uint8 *pTxData;
TUpTaskInfo2 *pUpTaskInfo=_pGetUpTaskInfo(pGy);
TSUp698Para *pSUp698Para=pGetSUp698Para();
OOP_TASK_T *ptaskCfg;
OOP_PLAN_REPORT_T *pSch;
TReportPara para={0};
uint16 wOffset2;
uint32 oadd,dwNum=0,dwI,tmp_len,dwStart,dwInterval;
BOOL bNext=FALSE;
DAR ar;
BOOL bRc=FALSE;
TRecRead recRead={0};
uint8 Buf[32],byMaxNum;
TTime tTime,tTime2;

	if(NULL == pUpTaskInfo)
	{
		return FALSE;
	}
	ptaskCfg	= pGet698NoTaskCfg(pUpTaskInfo->byTaskNo);
	if(NULL == ptaskCfg)
	{
		memset(pUpTaskInfo->MPFlags,0,sizeof(pUpTaskInfo->MPFlags));
		return FALSE;
	}
	pSch	= pGetReportSch(ptaskCfg->planID);
	if(NULL == pSch)
	{
		memset(pUpTaskInfo->MPFlags,0,sizeof(pUpTaskInfo->MPFlags));
		return FALSE;
	}
	max_data_len = getTxApduLen(pTx,0);
	if(pGy->SDTTuEn==0x12345678)
	{
		uint32 dwPort = _getPortOAD(pGy);
		if(dwPort==0xF2010202)
		{
			if(max_data_len>900)//TTU的接收不能大于1024
				max_data_len = 900;
		}
	}
	byMaxNum	= (uint8)(((pSch->retry)&0x0F));	
	if(pUpTaskInfo->byCount < byMaxNum)//重发3次
	{//1、重发控制
		pUpTaskInfo->upOffset.xReqPtr	= pUpTaskInfo->upOffset.xOldReqPtr;
		pUpTaskInfo->upOffset.yReqPtr	= pUpTaskInfo->upOffset.yOldReqPtr;
		pUpTaskInfo->upOffset.zReqPtr	= pUpTaskInfo->upOffset.zOldReqPtr;
		if(pUpTaskInfo->byCount)
		{//只有在无应答补报时,才置0,确保全部测量点重发
			memset(pUpTaskInfo->OldDataFlags,0,sizeof(pUpTaskInfo->OldDataFlags));
		}
	}
	else
	{
		if((pUpTaskInfo->byCount >= byMaxNum)&&(pUpTaskInfo->byCount!=0xFF))
		{
			for(dwI=0;dwI<=MAX_DEVS_NUM;dwI++)
			{
				if(pUpTaskInfo->MPFlags[dwI>>3] & (1<<(dwI&0x07)))
					pUpTaskInfo->OldDataFlags[dwI>>3] &= ~(1<<(dwI&0x07));
				//	pUpTaskInfo->MPFlags[dwI>>3] &= ~((1<<(dwI&0x07)));//两次无应答后,不应该清MPFlag,否则任务不会加到补报队列
			}
		}
		else
		{
			for(dwI=0;dwI<pGy->wUpOKMPNum;dwI++)
			{
				if(pGy->upOKMps[dwI] < (sizeof(pUpTaskInfo->MPFlags)*8))
					pUpTaskInfo->MPFlags[pGy->upOKMps[dwI]>>3] &= ~(1<<(pGy->upOKMps[dwI]&0x07));
			}
		}
		pUpTaskInfo->byCount	= 0;
		pUpTaskInfo->upOffset.xOldReqPtr= pUpTaskInfo->upOffset.xReqPtr;
		pUpTaskInfo->upOffset.yOldReqPtr= pUpTaskInfo->upOffset.yReqPtr;
		pUpTaskInfo->upOffset.zOldReqPtr= pUpTaskInfo->upOffset.zReqPtr;
		if(!pGy->taskNextRead)
		{//上一包是最后一包
			return FALSE;
		}
	}
	pTxData	= gdw698_malloc(max_data_len);
	if(NULL == pTxData)
		return FALSE;
	pGy->wUpOKMPNum	= 0;
	//2、数据上报
	if(pSch->data.choice == 0)
	{//2.1 OAD数据
		memset(pUpTaskInfo->MPFlags,0,sizeof(pUpTaskInfo->MPFlags));
		oadd	= pSch->data.oad.value;
		dwTxLen	+= gdw698buf_OAD(&pTxData[dwTxLen],&oadd,TD21);
		bNext	= FALSE;
		tmp		= (uint32)(max_data_len-dwTxLen-1);
		ar		= sys_get_oad_data(oadd,eEXPRESS_RN_MAC,pUpTaskInfo->upOffset.xReqPtr,&pTxData[dwTxLen+1],&tmp,&bNext);
		if(dar_success == ar)
		{
			bRc	= TRUE;
			if(bNext)
			{//有后续帧
				if(pTxData[dwTxLen+2])
					pUpTaskInfo->upOffset.xReqPtr	+= pTxData[dwTxLen+2];
				else
					pUpTaskInfo->upOffset.xReqPtr++;
			}
			pTxData[dwTxLen++]	= 1;
			dwTxLen	+= tmp;
			pGy->taskNextRead	= bNext;
		}
		else
		{
			pGy->taskNextRead	= FALSE;
			pTxData[dwTxLen++]	= 0;
			dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
		}
		if(bRc)
		{
			para.dwNum++;
			para.pTxBuff	= pTxData;
			para.dwBufLen	= dwTxLen;
			pTx->ReadPtr	= 0;
			pTx->WritePtr	= report_Notification(pGy,1,&para,pTx->Buf);
			if(pTx->WritePtr)
				pUpTaskInfo->byCount++;
		}
	}
	else if(pSch->data.choice == 1)
	{//2.2 记录数据上报
		oadd	= pSch->data.record.oad.value;
		dwTxLen	+= gdw698buf_OAD(&pTxData[dwTxLen],&oadd,TD21);
		memcpy(&recRead.rsdd,&pSch->data.record.tRSD,sizeof(OOP_PRSD_T));
		memcpy(&recRead.rcsdd,&pSch->data.record.tRCSD,sizeof(OOP_PCSD_T));
		dwTxLen	+= (uint16)gdw698buf_PCSD(&pTxData[dwTxLen], &recRead.rcsdd, TD21);	//RCSD
		recRead.offset		= pUpTaskInfo->upOffset.yReqPtr;
		dwInterval	= TI2Secs(&ptaskCfg->acqFreq);
		recRead.byFrzType	= get_frztype_rcsd((uint8*)&recRead.rcsdd);
		if((dwInterval == 0xFFFFFFFF)&&(recRead.byFrzType != REQ_MFRZ))
			dwInterval	= 0;
		if(recRead.byFrzType == REQ_MFRZ)
		{
			Sec2Time(pUpTaskInfo->dwSTime,&tTime);
			tTime.Day	= 1;
			tTime.Hour	= 0;
			tTime.Min	= 0;
			tTime.Sec	= 0;
			if(tTime.Mon == 12)
			{
				tTime2.wYear	= tTime.wYear+1;
				tTime2.Mon		= 1;
			}
			else
			{
				tTime2.wYear	= tTime.wYear;
				tTime2.Mon		= tTime.Mon+1;
			}
			tTime2.Day = 1;
			tTime2.Hour = 0;
			tTime2.Min = 5; 	//..包含上月
			tTime2.Sec = 0;
		}
		else if(recRead.byFrzType == REQ_DFRZ)
		{
			dwStart	= (pUpTaskInfo->dwSTime/60/1440)*1440;//包含上日
			Min2Time(dwStart,&tTime);
			GetTime(&tTime2);
			if(Time2Min(&tTime2) > (dwStart+1440))
				Min2Time(dwStart+1440,&tTime2);
		}
		else if(recRead.byFrzType == REQ_CURV)
		{
			_methodswitch(&recRead.rsdd,&ptaskCfg->acqFreq);
			dwStart	= pUpTaskInfo->dwSTime;
			if(dwInterval <= 3600)
			{
				uint32 dwStart2=dwStart;
				BOOL bRcCur = TRUE;//..默认不判断
				if((recRead.rsdd.choice==10)&&(recRead.rsdd.sel10.nTimes!=1)&&dwInterval)/*****上N次时,要报N条记录*/
				{
					if(pGy->byUsrType==MAR_SHAN_XI)
					{
						if(dwInterval<=300)
						{/**山西1分钟冻结上报任务频率5分钟,延迟3分钟.上8次**/
							dwInterval = 60;
							recRead.rsdd.sel7.ti.value = 1;
						}
						else
						{
							recRead.rsdd.sel7.ti.value = (uint16)(dwInterval/60);
						}
						dwStart -= dwInterval*recRead.rsdd.sel10.nTimes;
						dwStart2 -= dwInterval;//兼容下面的if里面的Sec2Time(dwStart2+dwInterval,&tTime2);
						recRead.rsdd.choice = 7;
						recRead.rsdd.sel7.ti.unit = 1;
						memcpy(&recRead.rsdd.sel7.ms,&recRead.rsdd.sel10.ms,sizeof(OOP_MSP_T));
					}
				}
				if(pGy->byUsrType==MAR_CHONG_QING)//..重庆 A:1分钟采集间隔曲线，5分钟上报一次，延迟2分钟上报，上报上周期5个点；B:5分钟采集间隔曲线，5分钟上报一次，延迟2分钟上报当前周期1个点
				{//..1分钟曲线特殊处理
					if(dwInterval<=300)//..上报周期5分钟内
					{
						if((recRead.rsdd.choice == 7)&&(recRead.rsdd.sel7.ti.unit == 1)&&(recRead.rsdd.sel7.ti.value == 1))//..数据间隔1分钟，则采用上一周期
						{
							bRcCur = FALSE;
						}
					}
				}
				if((pSUp698Para->UpOffset[(dwInterval/60)>>3]&(1<<((dwInterval/60)&0x07)))&&(!Checkwhether_SGCMTest())&&bRcCur)
				{//采用当前周期
					Sec2Time(dwStart,&tTime);
					Sec2Time(dwStart2+dwInterval,&tTime2);
				}
				else
				{
					Sec2Time((dwStart-dwInterval),&tTime);
					Sec2Time(dwStart2,&tTime2);
				}
			}
			else
			{
				Sec2Time((dwStart-dwInterval),&tTime);
				Sec2Time(dwStart,&tTime2);
			}
		}
		else if(recRead.byFrzType == REQ_REAL)
		{
			_methodswitch(&recRead.rsdd,&ptaskCfg->acqFreq);
			dwStart	= pUpTaskInfo->dwSTime;
			if(ptaskCfg->acqFreq.unit)
			{//非秒级任务用
				Sec2Time(dwStart,&tTime);
				Sec2Time(dwStart+dwInterval,&tTime2);
			}
			else
			{
				recRead.rsdd.sel7.ti.unit = ptaskCfg->acqFreq.unit;
				recRead.rsdd.sel7.ti.value= ptaskCfg->acqFreq.value;
				Sec2Time((dwStart-ptaskCfg->acqFreq.value),&tTime);
				Sec2Time(dwStart,&tTime2);
			}
		}
		if(recRead.rsdd.choice == 0)
		{
			recRead.rsdd.choice	= 4;
			recRead.rsdd.sel4.ms.choice	= 1;
			recRead.rsdd.sel4.ms.size	= 1;
		}
		if((recRead.rsdd.choice == 4)||(recRead.rsdd.choice == 5))
			DATETIME_S_Time(&recRead.rsdd.sel4.time,&tTime,TD21);
		else if((recRead.rsdd.choice >= 6)&&(recRead.rsdd.choice < 9))
		{
			DATETIME_S_Time(&recRead.rsdd.sel6.start,&tTime,TD21);
			DATETIME_S_Time(&recRead.rsdd.sel6.end,&tTime2,TD21);
		}
		InitUpRecInfo(oadd,Time2Sec(&tTime),Time2Sec(&tTime2),&recRead,NULL);//使用NULL是因为不能每次都初始化,标志报完清除,只补报没有数据测量点
		pTxData[dwTxLen++]	= 1;//后面紧随M条记录
		wOffset2	= (uint16)(dwTxLen++);
		for(dwI=pUpTaskInfo->upOffset.xReqPtr;dwI<=MAX_DEVS_NUM;dwI++)
		{
			if(pUpTaskInfo->MPFlags[dwI>>3] & (1<<(dwI&0x07)))
			{
				tmp_len	= max_data_len-dwTxLen;
				if((recRead.rsdd.choice == 0)||(recRead.rsdd.choice == 4))//只取最近一条
					recRead.byReqNum	= 1;
				else
					recRead.byReqNum	= 0xFF;
				recRead.byRealNum	= 0;
				recRead.wMPNo		= (uint16)dwI;				
				//上次数据是否缺数
				if(pUpTaskInfo->OldDataFlags[dwI>>3] & (1<<(dwI&0x07)))
					recRead.byOldDataFlag	= 1;
				recRead.byDataFlag	= 0; //初始化数据不缺数
				if(get_rec_data(oadd,eEXPRESS_RN_MAC,&recRead,&pTxData[dwTxLen],&tmp_len) == dar_success)
				{			
					if((recRead.byOldDataFlag == 0) 
						|| (recRead.byOldDataFlag != recRead.byDataFlag))
					{//本次数据有效或者是首次部分数据有效部分数据无效
						if(recRead.byRealNum)
						{
							bRc	= TRUE;
							dwNum	+= recRead.byRealNum;
							dwTxLen	+= tmp_len;
						}
						pUpTaskInfo->upOffset.xReqPtr	= (uint16)dwI;
						pUpTaskInfo->upOffset.yReqPtr	=  (uint16)(recRead.offset+recRead.byRealNum);
						if(recRead.bNext)
						{
							bNext				= TRUE;
							break;
						}
						else if(recRead.offset+recRead.byRealNum)//说明该测量点已经上报成功
						{
							if(pGy->wUpOKMPNum >= ArraySize(pGy->upOKMps))
							{
								break;	
							}
							else if(recRead.byDataFlag == 0)
							{//该表数据已抄全
								pGy->upOKMps[pGy->wUpOKMPNum++]	= (uint16)dwI;
							}	
							else
								pUpTaskInfo->OldDataFlags[dwI>>3] |= (1<<(dwI&0x07));	
						}
					}
				}
			}
			recRead.offset	= 0;
		}
		if(bRc)
		{
			pGy->taskNextRead	= bNext;
			if(dwNum <= 127)
				pTxData[wOffset2]	= (uint8)dwNum;
			else
			{
				tmp_len	= gdw698Buf_Num(Buf,&dwNum,TD21);
				for(dwI=0;dwI<(uint32)(dwTxLen-wOffset2);dwI++)
					pTxData[dwTxLen-dwI+tmp_len-1]	= pTxData[dwTxLen-dwI];
				for(dwI=0;dwI<tmp_len;dwI++)
					pTxData[wOffset2+dwI]	= Buf[dwI];
				dwTxLen	+= (uint16)(tmp_len-1);
			}
			para.pTxBuff	= pTxData;
			para.dwBufLen	= dwTxLen;
			para.dwNum		= 1;
			pTx->ReadPtr	= 0;
			pTx->WritePtr	= report_Notification(pGy,2,&para,pTx->Buf);
			if(pTx->WritePtr)
				pUpTaskInfo->byCount++;
		}
		else
			pGy->taskNextRead	= FALSE;
	}
	gdw698_free(pTxData);
	return bRc;
}

static BOOL _initUpTaskMPFlag(TSGDW698 *pSGDW698,uint8 byTaskNo,uint8 *pMPFlags)
{//只对记录型数据电表测量点进行登记，便于补报，交采、脉冲、总加组不在列
OOP_TASK_T *pCfg;
TRecRead recRead={0};
OOP_PLAN_REPORT_T *pSch;

	pCfg=pGet698NoTaskCfg(byTaskNo);
	if(NULL == pCfg)
		return FALSE;
	pSch	= pGetReportSch(pCfg->planID);
	if(NULL == pSch)
		return FALSE;
	memcpy(&recRead.rsdd,&pSch->data.record.tRSD,sizeof(OOP_PRSD_T));
	memcpy(&recRead.rcsdd,&pSch->data.record.tRCSD,sizeof(OOP_PCSD_T));
	InitUpRecInfo(0x60120300,0,0,&recRead,pMPFlags);
	return TRUE;
}

static void _ReUpDaemon(TSGDW698 *pSGDW698)
{//补报监控
uint32 dwTime,dwTimeOut;
uint8 i,j,k,byNum;
TTime tTime;
TUpTaskInfo2 UpTaskInfo2;

	GetTime(&tTime);
	dwTime	= Time2Sec(&tTime);
	byNum	= (uint8)(pSGDW698->reUpTask.byWPtr-pSGDW698->reUpTask.byRPtr);

	if (byNum)
		dwTimeOut = (uint32)(((byNum+9)/10)*60);
	else
		dwTimeOut = 60;
	if (dwTimeOut > 600)
		dwTimeOut = 600;
	
	for(i=0;(i<byNum)&&(pSGDW698->reUpTask.byRPtr != pSGDW698->reUpTask.byWPtr);i++)
	{		
		if(pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byRPtr%MAX_UPTASK_NUM].byTaskNo)
		{
			if((uint32)(dwTime-pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byRPtr%MAX_UPTASK_NUM].dwSTime) <= 86400)
			{
				for(j=pSGDW698->reUpTask.byRPtr;j!=pSGDW698->reUpTask.byWPtr;j++)
				{					
					if((uint32)(dwTime-pSGDW698->reUpTask.UpTaskList[j%MAX_UPTASK_NUM].dwLastUpTime) >= dwTimeOut)
					{
						if(j != pSGDW698->reUpTask.byRPtr)
						{//不是第一个
							k	= j;
							memcpy(&UpTaskInfo2,&pSGDW698->reUpTask.UpTaskList[k%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));
							while(k!=pSGDW698->reUpTask.byRPtr)
							{
								memcpy(&pSGDW698->reUpTask.UpTaskList[k%MAX_UPTASK_NUM],&pSGDW698->reUpTask.UpTaskList[(uint8)(k-1)%MAX_UPTASK_NUM],sizeof(TUpTaskInfo2));								
								k--;
							}							
							memcpy(&pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byRPtr%MAX_UPTASK_NUM],&UpTaskInfo2,sizeof(TUpTaskInfo2));
						}
						break;
					}	
				}
				if(j==pSGDW698->reUpTask.byWPtr)//每个任务都执行不到1分钟
					break;
				memset(&pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byRPtr%MAX_UPTASK_NUM].upOffset,0,sizeof(TUpOffset));
				pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byRPtr%MAX_UPTASK_NUM].byCount	= 0;
				_addUpTaskToExeQueue(pSGDW698,&pSGDW698->reUpTask.UpTaskList[pSGDW698->reUpTask.byRPtr%MAX_UPTASK_NUM]);
				pSGDW698->reUpTask.byRPtr++;
				break;
			}	
			else
				pSGDW698->reUpTask.byRPtr++;		
		}
		else
			pSGDW698->reUpTask.byRPtr++;
	}
}

static BOOL _task_UpDaemon(TSGDW698 *pGy)
{
OOP_TASK_T *ptaskCfg;
TUpTaskInfo info;
TUpTaskInfo2 info2;
uint8 byTaskNum,byTaskNo,byNum;
uint16 i,j;
uint32 portOAD,dwI;
OOP_PLAN_REPORT_T *pSch;
TSUp698Para *pSUp698Para=pGetSUp698Para();

	//1、当前任务是否已经上报完毕
	for(;pGy->upTask.byRPtr != pGy->upTask.byWPtr;pGy->upTask.byRPtr++)
	{
		byTaskNo	= pGy->upTask.UpTaskList[pGy->upTask.byRPtr%MAX_UPTASK_NUM].byTaskNo;
		ptaskCfg	= pGet698NoTaskCfg(byTaskNo);
		if(NULL == ptaskCfg)
			continue;
		pSch	= pGetReportSch(ptaskCfg->planID);
		if(pSch->timeout.unit == 0)
			pGy->wMaxUpTimeout	= pSch->timeout.value;
		else
			pGy->wMaxUpTimeout	= (uint16)(TI2Mins(&pSch->timeout)*60);
		if(pGy->wMaxUpTimeout > 120)
			pGy->wMaxUpTimeout	= 120;
		else if((pGy->wMaxUpTimeout < 20)&&(pGy->SDTTuEn != 0x12345678))
			pGy->wMaxUpTimeout	= 20;//台体配置的超时时间20S,不能再大了,台体等待时间有限,否则不合格
		if(_task_Up(pGy))
		{
			pGy->wUpNoAckCount++;
			pGy->dwOldUpTime= GetMSecs();
			pGy->dwUpCtrl	= UP_TASK;
			return TRUE;
		}
		//
		pGy->upTask.UpTaskList[pGy->upTask.byRPtr%MAX_UPTASK_NUM].MPFlags[0] &= ~BIT0;
		for(dwI=MAX_MP_NUM+1;dwI<=MAX_DEVS_NUM;dwI++)
		{
			pGy->upTask.UpTaskList[pGy->upTask.byRPtr%MAX_UPTASK_NUM].MPFlags[dwI>>3] &= ~(1<<(dwI&0x07));
		}
		//任务已经上报结束
		if(GetDot_1_Num(pGy->upTask.UpTaskList[pGy->upTask.byRPtr%MAX_UPTASK_NUM].MPFlags,MAX_MP_NUM))
		{//检查有无测量点没有数据考虑补报
			_addUpTaskToReUpQueue(pGy,&pGy->upTask.UpTaskList[pGy->upTask.byRPtr%MAX_UPTASK_NUM]);
		}
	}
	//2、将新上报任务添加到上报任务队列中
	byTaskNum	= GetUpTaskNum(pGy->TaskUserNo);
	if(byTaskNum)
	{
		portOAD	= _getPortOAD(pGy);
		//当前通道是否允许上报
		if(pSUp698Para->upPortOADs.nNum)
		{
			for(j=0;(j<(int)pSUp698Para->upPortOADs.nNum)&&(j<OOP_MAX_OADS);j++)
			{//上报通道是否允许
				if(HIWORD(pSUp698Para->upPortOADs.oad[j].value) == HIWORD(portOAD))
				{
					if((HIWORD(portOAD) != 0xF201)
						||( LLBYTE(pSUp698Para->upPortOADs.oad[j].value) == LLBYTE(portOAD) ) )
						break;
				}
			}
			if((j >= (int)pSUp698Para->upPortOADs.nNum)||(j>=OOP_MAX_OADS))
			{
				for(i=0;i<byTaskNum;i++)
					IncTaskPtr(pGy->TaskUserNo);
				byTaskNum	= 0;
			}
		}
	}
	//计算最大可填充任务个数
	byNum	= (uint8)(pGy->upTask.byWPtr-pGy->upTask.byRPtr);
	if(byNum < MAX_UPTASK_NUM)
		byNum	= MAX_UPTASK_NUM-byNum;
	else
		byNum	= 0;
	if(byTaskNum > byNum)
		byTaskNum = byNum;
	for(i=0;(i<byTaskNum);i++)
	{
		if(ReadNewUpTask(pGy->TaskUserNo,&info))
		{
			IncTaskPtr(pGy->TaskUserNo);
			ptaskCfg	= pGet698NoTaskCfg(info.taskNo);
			if(NULL == ptaskCfg)
				continue;
			if(ptaskCfg->planType == TT_REPORT)
			{
				pSch	= pGetReportSch(ptaskCfg->planID);
				if(pSch->channel.nNum || (pGy->SDTTuEn == 0x12345678))//0x12345678山东传送配网数据
				{//指定上报通道
					for(j=0;j<(int)pSch->channel.nNum;j++)
					{//是否是指定上报通道
						if(HIWORD(pSch->channel.oad[j].value) == HIWORD(portOAD))
						{
							if((HIWORD(portOAD) != 0xF201)
								||(LLBYTE(pSch->channel.oad[j].value) == LLBYTE(portOAD)))
								break;
						}
					}
					if(j >= (int)pSch->channel.nNum)
						continue;
				}
				memset(&info2,0,sizeof(TUpTaskInfo2));
				info2.byTaskNo	= info.taskNo;
				info2.dwSTime	= info.dwTime;
				info2.dwPrio	= info.dwPrio;
				info2.dwInterval= info.dwInterval;	
				//是不是有测量点需要上报
				_initUpTaskMPFlag(pGy,info2.byTaskNo,info2.MPFlags);
				_addUpTaskToExeQueue(pGy,&info2);
				break;
			}
		}
		else break;
	}
	//3、在所有队列中任务已经报完的情况下，检查并上报补报队列
	if((pGy->upTask.byRPtr == pGy->upTask.byWPtr)
		&&((uint32)(GetMSecs()-pGy->dwLastReUpTime) > 6000))//300000
	{//当前上报任务已结束，考虑补报
		pGy->dwLastReUpTime	= GetMSecs();
		_ReUpDaemon(pGy);
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _json_UpDaemon
//	函数功能 : 主动上报json数据文件(江苏要求)
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年1月18日
//	返 回 值 : BOOL
//	参数说明 : 
///////////////////////////////////////////////////////////////
static BOOL _json_UpDaemon(TSGDW698 *pGy)
{
TSUp698Para *pSUp698Para=pGetSUp698Para();
TJSONUPInfo *pUPInfo=pGetJSonUPInfo();
TCommIO *pTx=GetTx();
TGetFileLen FileLen;
TFileRead FR;
TReportPara para;
uint8 *pTxData;
BOOL bRc = FALSE;
uint32 dwOAD,max_data_len,dwSize;
uint16 wCrc,wTxLen=0;

	if(pSUp698Para->jsonCmd.byCmdType != 2)
		return FALSE;
	if(pUPInfo==NULL)
		return FALSE;
	if(pUPInfo->byStatus != 0x5A)
		return FALSE;
	max_data_len	= getTxApduLen(pTx,0);
	pTxData	= gdw698_malloc(max_data_len);
	if(NULL == pTxData)
	{
		return FALSE;
	}
	memset(&para,0,sizeof(TReportPara));
	para.bGiven = TRUE;
	switch(pUPInfo->byStep)
	{
	case 0:
		pUPInfo->wPackSize = 1024;	//数据包长度为1024
		pUPInfo->wUpPack = 0;
		pUPInfo->dwUpSize = 0;
		pUPInfo->byPIID = 0;
		FileLen.iszName = pUPInfo->szFullFileName;
		if(GetFileLen(&FileLen))
		{
			pUPInfo->dwFileSize = FileLen.odwLen;
			pUPInfo->wSumPack = (uint16)(pUPInfo->dwFileSize/pUPInfo->wPackSize);//计算数据包总数
			if(pUPInfo->dwFileSize%pUPInfo->wPackSize)
				pUPInfo->wSumPack += 1;
			
			dwOAD = 0xF0010700;
			pTxData[wTxLen++] = 0x07;
			pTxData[wTxLen++] = 0x01;
			pTxData[wTxLen++] = (uint8)(pUPInfo->byPIID%64);
			wTxLen += gdw698buf_OAD(&pTxData[wTxLen],&dwOAD,TD21);
			pTxData[wTxLen++] = dt_structure;
			pTxData[wTxLen++] = 3;
			
			pTxData[wTxLen++] = dt_structure;
			pTxData[wTxLen++] = 6;
			pTxData[wTxLen++] = dt_visible_string;
			pTxData[wTxLen++] = (uint8)strlen(pUPInfo->szFileName);
			strcpy((char*)&pTxData[wTxLen],pUPInfo->szFileName);
			wTxLen += (uint8)strlen(pUPInfo->szFileName);
			pTxData[wTxLen++] = dt_visible_string;
			pTxData[wTxLen++] = (uint8)strlen(pUPInfo->szFileName);
			strcpy((char*)&pTxData[wTxLen],pUPInfo->szFileName);
			wTxLen += (uint8)strlen(pUPInfo->szFileName);
			pTxData[wTxLen++] = dt_double_long_unsigned;
			wTxLen  += gdw698Buf_double_long_unsigned(&pTxData[wTxLen],&pUPInfo->dwFileSize,TD21);
			pTxData[wTxLen++] = dt_bit_string;
			pTxData[wTxLen++] = 0x08;
			pTxData[wTxLen++] = 0x80;
			pTxData[wTxLen++] = dt_visible_string;
			pTxData[wTxLen++] = 8;
			strcpy((char*)&pTxData[wTxLen],"20220112");//Version
			wTxLen += 8;
			pTxData[wTxLen++] = dt_enum;
			pTxData[wTxLen++] = 0;
			
			pTxData[wTxLen++] = dt_long_unsigned;
			wTxLen += gdw698Buf_long_unsigned(&pTxData[wTxLen],&pUPInfo->wPackSize,TD21);
			
			pTxData[wTxLen++] = dt_structure;
			pTxData[wTxLen++] = 2;
			pTxData[wTxLen++] = dt_enum;
			pTxData[wTxLen++] = 0;
			pTxData[wTxLen++] = dt_octet_str;
			pTxData[wTxLen++] = 2;
			wCrc = MakeFileCrc16(pUPInfo->szFullFileName);
			pTxData[wTxLen++] = HIBYTE(wCrc);
			pTxData[wTxLen++] = LOBYTE(wCrc);
			pTxData[wTxLen++] = 0;
			para.dwNum = wTxLen;
			para.pTxBuff	= pTxData;
			para.dwBufLen	= wTxLen;
			para.byPIID = (pUPInfo->byPIID%64);
			report_Notification(pGy,4,&para,pTx->Buf);
			bRc = TRUE;
			pUPInfo->byStep++;
			pUPInfo->byPIID++;
			//	Trace("dwFileSize:%u wSumPack:%u",pUPInfo->dwFileSize,pUPInfo->wSumPack);
		}
		else
		{
			pUPInfo->byStep = 2;
			Trace("Read json file fail");
		}
		break;
	case 1:
		if(pUPInfo->wUpPack < pUPInfo->wSumPack)
		{
			dwOAD = 0xF0010800;
			pTxData[wTxLen++] = 0x07;
			pTxData[wTxLen++] = 0x01;
			pTxData[wTxLen++] = (uint8)(pUPInfo->byPIID%64);
			wTxLen += gdw698buf_OAD(&pTxData[wTxLen],&dwOAD,TD21);
			pTxData[wTxLen++] = dt_structure;
			pTxData[wTxLen++] = 2;
			pTxData[wTxLen++] = dt_long_unsigned;
			wTxLen += gdw698Buf_long_unsigned(&pTxData[wTxLen],&pUPInfo->wUpPack,TD21);
			if((pUPInfo->dwFileSize-pUPInfo->dwUpSize) >= pUPInfo->wPackSize)
				dwSize = pUPInfo->wPackSize;
			else
				dwSize = (pUPInfo->dwFileSize-pUPInfo->dwUpSize);
			pTxData[wTxLen++] = dt_octet_str;
			wTxLen += (uint16)gdw698Buf_Num(&pTxData[wTxLen],&dwSize,TD21);
			
			FR.iszName = pUPInfo->szFullFileName;
			FR.idwOffset = pUPInfo->dwUpSize;
			FR.idwBufLen = dwSize;
			FR.ipvBuf = &pTxData[wTxLen];
			if(FileRead(&FR) == 0)
			{
				pUPInfo->wUpPack ++;
				pUPInfo->dwUpSize += dwSize;
				wTxLen += (uint16)dwSize;
				pTxData[wTxLen++] = 0;
				para.dwNum = wTxLen;
				para.pTxBuff	= pTxData;
				para.dwBufLen	= wTxLen;
				para.byPIID = (pUPInfo->byPIID%64);
				report_Notification(pGy,4,&para,pTx->Buf);
				pUPInfo->byPIID++;
				bRc = TRUE;
				//	Trace("dwUpSize:%u wUpPack:%u",pUPInfo->dwUpSize,pUPInfo->wUpPack);
			}
			else
				pUPInfo->byStep = 2;
		}
		else
		{
			pUPInfo->byStep = 2;
			Trace("wUpPack=%d  wSumPack=%d",pUPInfo->wUpPack,pUPInfo->wSumPack);
		}
		break;
	case 2:
		pUPInfo->byStatus = 0x00;
		pUPInfo->byStep = 0xFF;
		//	Trace("End report json file");
		break;
	default:
		break;
	}
	gdw698_free(pTxData);
	return bRc;
}

BOOL UpDaemon(HPARA hProtocol)
{
TSGDW698 *p=(TSGDW698*)GethGy();
TProtocol *pPro=(TProtocol*)GethProtocol();
TSlavePara *pCfg=(TSlavePara *)pPro->hPara;
TSUp698Para *pSUp698Para=pGetSUp698Para();
BOOL bRc=FALSE;
uint16 i,wEventNum;
uint8 byTaskNum;

	if(p->dwUpCtrl == UP_TASK)
	{
		if((uint32)(GetMSecs()-p->dwOldUpTime) < (uint32)(min(p->wMaxUpTimeout,120)*1000))
		{
			return FALSE;
		}
		p->dwUpCtrl = UP_NULL;
	}
	else if(p->dwUpCtrl == UP_EVENT)
	{//1、超时处理(上次发送是否结束)
		if((uint32)(GetMSecs()-p->dwOldUpTime) < (uint32)(min(pCfg->wDrvTimeout,120)*1000))
		{
			return FALSE;
		}
		p->dwUpCtrl = UP_NULL;
	}
	if(pSUp698Para->EnUp)
	{//允许终端主动上报
		bRc	= _event_UpDaemon(p);
		if(!bRc)
			bRc	= _task_UpDaemon(p);
		if(!bRc)
			bRc = _json_UpDaemon(p);
	}
	else
	{
		wEventNum	= GetEventNum(p->EventUserNo);
		if(wEventNum)
		{
			for(i=0;i<wEventNum;i++)
				_incEventRPtr(p);
		}
		byTaskNum	= GetUpTaskNum(p->TaskUserNo);
		if(byTaskNum)
		{
			for(i=0;i<byTaskNum;i++)
				IncTaskPtr(p->TaskUserNo);
		}
	}
	return bRc;
}

void rx_rs_Reponse(TRxAPDU *pRxApdu)
{
TSGDW698 *p=(TSGDW698*)GethGy();
TUpTaskInfo2 *pUpTaskInfo=_pGetUpTaskInfo(p);

	if(p->dwUpCtrl == UP_EVENT)
	{//事件
		p->UpEventCount	= 0xFF;		
		//.Trace("ack UpEventCount");
		p->dwUpCtrl = UP_NULL;
	}
	else if(p->dwUpCtrl == UP_TASK)
	{//任务
		p->wUpNoAckCount	= 0;
		if(NULL != pUpTaskInfo)
			pUpTaskInfo->byCount	= 0xFF;
		p->dwUpCtrl = UP_NULL;
	}
}
