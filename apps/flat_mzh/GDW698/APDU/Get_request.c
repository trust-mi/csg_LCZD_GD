///////////////////////////////////////////////////////////////
//	文 件 名 :Get_request.c
//	文件功能 :698(读数据,请求部分)
//	作    者 : 蒋剑跃
//	创建时间 : 2017年6月30日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "stdio.h"
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "userdb.h"
#include "gy.h"
#include "../SGDW698/SGDW698.h"
#include "../Class/Class_698.h"
#include "Get.h"
#if(MOS_MSVC)
#include "VLinuxTypes.h"
#endif
typedef struct _TClass_get{
	uint32 class_no;				//类号
	FW_DDHDH func_get;
	FB_DHHH func_get_rec;
}TClass_get;
extern FW_DDHDH F_gdw698Ex_get;
extern FB_DHHH F_gdw698Ex_get_rec;
extern uint32 getTxApduLen(TCommIO *pTx,uint8 byType);
extern void initMSFlag(OOP_MSC_T *ms, uint8 *pFlags,uint8 flagCI);
extern BOOL Class7_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen);
extern BOOL Class9_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen);
extern BOOL Class10_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen);
extern BOOL Class11_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen);
extern BOOL Class24_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen);

const TClass_get  class_func_gets[]={
	{7,		(FW_DDHDH)Class7_Get ,(FB_DHHH)Class7_Get_rec	},
	{9,		(FW_DDHDH)Class9_Get ,(FB_DHHH)Class9_Get_rec	},
	{10,	(FW_DDHDH)Class10_Get,(FB_DHHH)Class10_Get_rec},
	{11,	(FW_DDHDH)Class11_Get,(FB_DHHH)Class11_Get_rec},
//.	{12,	(FW_DDHDH)Class12_Get,NULL			},
	{18,	(FW_DDHDH)Class18_Get,NULL			},
	{20,	(FW_DDHDH)Class20_Get,NULL			},
	{21,	(FW_DDHDH)Class21_Get,NULL			},
	{22,	(FW_DDHDH)Class22_Get,NULL			},
	{23,	(FW_DDHDH)Class23_Get,NULL			},
	{24,	(FW_DDHDH)Class24_Get,(FB_DHHH)Class24_Get_rec	},
	{25,	(FW_DDHDH)Class25_Get,NULL			},
	{26,	(FW_DDHDH)Class26_Get,NULL			}
};

DAR sys_get_oad_data(uint32 oad,uint8 byPrivate,uint32 offset,uint8 *pBuf,uint32 *pdwlen,BOOL *bNext)
{
uint8 i,classno;
uint32 dwMaxBufLen=*pdwlen;

	*bNext	= FALSE;
	*pdwlen	= 0;
	if(oi2class(HIWORD(oad),&classno))
	{
		if(!checkRight(5,oad,byPrivate))
			return dar_password_failure;
		if(F_gdw698Ex_get)
		{
			*pdwlen	= F_gdw698Ex_get(oad,offset,pBuf,dwMaxBufLen,bNext);
			if(*pdwlen)
				return dar_success;
		}
		for(i=0;i<ArraySize(class_func_gets);i++)
		{
			if(class_func_gets[i].class_no == classno)
			{
				if(class_func_gets[i].func_get)
					*pdwlen	= class_func_gets[i].func_get(oad,offset,pBuf,dwMaxBufLen,bNext);
				if(*pdwlen)
					return dar_success;
				if(GetUserType() == MAR_HEI_LONG_JIANG)
					return dar_other_reason;
				else
					return dar_object_unavailable;
			}
		}
	}
	return dar_object_undefined;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_rec_data
//	函数功能 : 读指定测量点的记录数据
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年9月6日
//	返 回 值 : DAR
//	参数说明 : uint32 oad,
//				uint8 byPrivte,
//				uint8 *pPara,
//				uint8 *pBuf,
//				uint32 *pdwlen,
///////////////////////////////////////////////////////////////
DAR get_rec_data(uint32 oad,uint8 byPrivte,HPARA hPara,uint8 *pBuf,uint32 *pdwlen)
{
uint8 i,classno;
DAR ar=dar_object_unavailable;

	if(oi2class(HIWORD(oad),&classno))
	{

		if(F_gdw698Ex_get_rec)
		{
			if(F_gdw698Ex_get_rec(oad, hPara, pBuf, pdwlen))
				return dar_success;
		}

		for(i=0;i<ArraySize(class_func_gets);i++)
		{
			if(class_func_gets[i].class_no == classno)
			{
				ar	= dar_read_write_denied;
				if(class_func_gets[i].func_get_rec)
				{
					if(class_func_gets[i].func_get_rec(oad,hPara,pBuf,pdwlen))
						return dar_success;
				}
				break;
			}
		}
	}
	*pdwlen	= 0;
	return ar;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_Apdu_GET_request_len
//	函数功能 : 获得GET_Request_APDU的总长度
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月30日
//	返 回 值 : uint16
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint32 get_Apdu_GET_request_len(uint8 *pAPDU)
{
uint32 dwRc=0,dwNum,i;
uint8 choice;

	choice	= pAPDU[dwRc++];
	switch(choice)
	{
	case 1: //读取请求的数据类型
		dwRc	+= sizeof(TGetRequestNormal);
		break;
	case 2: //读取若干个请求的数据类型
		dwRc	+= sizeof(TGetRequestNormalList);
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		dwRc	+= dwNum*objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	case 3: //读取记录型对象属性
		dwRc	++;//跳过PIID
		dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_RSD,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_RCSD,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	case 4:
		dwRc	++;//跳过PIID
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_RSD,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_RCSD,&pAPDU[dwRc],MAX_NUM_NEST);
		}
		break;
	case 5:
		dwRc	++;//跳过PIID
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	case 6:
		dwRc	++;//跳过PIID
		dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	}
	return dwRc;
}

uint32 GetResponse(uint8 byType,TGetResponsePara *para,uint8 *pBuf)
{
TSA	sa={0};
uint32 dwLen,dwAPDULen=0,dwNum;
uint8 *pAPDU;
bool blast=FALSE;
uint8 byLogicAddr = 0;
TProtocol *pPro=GethProtocol();
TSysPara *pSyspara=pGetSysCfgPara();

	GetSysCfgTSA(&sa);
	byLogicAddr = get_logic_addr();
	if(byLogicAddr>=2)
		sa.len = sa.len + 1;
	if( pPro 
		&& (pPro->wPortType == PORT_SERIAL)
		&&(pPro->wPortNo == pSyspara->wPort_WEIHU))
	{//维护口的地址根据收到地址回应(终端地址/电表(交采)地址)
		memcpy(&sa,&pSyspara->WEIHUAddr,sizeof(OOP_TSA_T));
	}
	dwLen	= Make698FrameHead(&sa,pBuf,byLogicAddr,get_client_addr());
	pAPDU	= &pBuf[dwLen];
	pAPDU[dwAPDULen++]	= GET_Response;
	pAPDU[dwAPDULen++]	= byType;
	pAPDU[dwAPDULen++]	= para->piid; //PIID
	switch(byType)
	{
	case 2:
	case 4:
		dwNum	= para->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwNum,TD21);
		break;
	case 5:
		if((para->ctrl & BIT3) == 0)
			blast	= TRUE;
		dwAPDULen	+= gdw698Buf_boolean(&pAPDU[dwAPDULen],&blast,TD21);
		dwAPDULen	+= gdw698Buf_long_unsigned(&pAPDU[dwAPDULen],&para->seq_ok_no,TD21);
		if(para->ctrl & BIT7)
		{//oad
			pAPDU[dwAPDULen++]	= 1;
		}
		else
		{//rec
			pAPDU[dwAPDULen++]	= 2;
		}
		dwNum	= para->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwNum,TD21);
		break;
	}
	memcpy(&pAPDU[dwAPDULen],para->pTxBuff,para->wBufLen);
	dwAPDULen	+= para->wBufLen;
	pAPDU[dwAPDULen++]	= 0; //跟随上报
	if(para->ctrl & BIT4)
	{
		pAPDU[dwAPDULen++]	= 1; //时间标签
		dwAPDULen	+= gdw698buf_TimeTag(&pAPDU[dwAPDULen],&para->time_tag,TD21);
	}
	else
		pAPDU[dwAPDULen++]	= 0; //时间标签
	return Add698FrameTail(pBuf,(uint8)(CTRL_DIR | PRM | 3),(uint32)(dwAPDULen+dwLen-1));
}

void Rx_GetRequestNormal(uint8 *pData,TRxAPDU *pRxApdu)
{
//.TSGDW698 *p=(TSGDW698*)GethGy();
TCommIO *pTx=GetTx();
uint32 oadd;
uint32 dwTxLen=0,tmp_len,max_data_len=getTxApduLen(pTx,0);
TGetResponsePara para={0};
uint8 *pTxData;
DAR ar;
BOOL bNext=FALSE;
	//兼容分包和ESAM长包
	if(max_data_len<4096) 
		pTxData	= gdw698_malloc(4096);
	else
		pTxData	= gdw698_malloc(max_data_len);
	if(NULL == pTxData)
		return;
	gdw698buf_OAD(&pData[1],&oadd,TD12);//pData[0]--PIID
	dwTxLen	+= gdw698buf_OAD(&pTxData[dwTxLen],&oadd,TD21);
	if(pRxApdu->wOffset == 0)
		pRxApdu->tx_seq_no	= 0;
	else
		pRxApdu->tx_seq_no++;
	if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
		||((pRxApdu->byCtrl&BIT4) == 0))
	{//时间标签有效
		tmp_len	= max_data_len-100;
		ar	= sys_get_oad_data(oadd,pRxApdu->byPrivate,pRxApdu->wOffset,&pTxData[dwTxLen+1],&tmp_len,&bNext);
		if(dar_success == ar)
		{
			if(pRxApdu->wOffset || bNext)
				para.ctrl |= BIT1 | BIT2;
			if(bNext)
			{//有后续帧
				para.ctrl |= BIT3;
				pRxApdu->byCtrl	|= BIT3;
				if(pTxData[dwTxLen+2])	//本次发送个数	(类型后面pTxData[dwTxLen+1])
				{
					pRxApdu->wOffset	+= pTxData[dwTxLen+2];  //暂时不动 1024个测量点测试
					pTxData[dwTxLen++]	= 1;	//数据有效
					dwTxLen	+= tmp_len;
				}
				else
				{
					para.ctrl &= ~(BIT1 | BIT2 | BIT3);
					bNext	= FALSE;
					pTxData[dwTxLen++]	= 0;	//数据无效
					ar	= dar_scope_of_access_violated;
					dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
				}
			}
			else
			{
				pTxData[dwTxLen++]	= 1;	//数据有效
				dwTxLen	+= tmp_len;
			}
		}
		else
		{
			bNext	= FALSE;
			pTxData[dwTxLen++]	= 0;	//数据无效
			dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
		}
		if(pRxApdu->byCtrl & BIT4)
		{
			para.ctrl	|= BIT4;
			memcpy(&para.time_tag,&pRxApdu->time_tag,sizeof(TimeTag));
		}
	}
	else
	{//时间标签无效
		pTxData[dwTxLen++]	= 0;//错误信息
		ar	= dar_timeflag_invalid;
		dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
	}
	para.pTxBuff= pTxData;
	para.wBufLen= (uint16)dwTxLen;
	para.piid	= pRxApdu->byPIID;
	pTx->ReadPtr= 0;
	if(para.ctrl&0x0F)
	{//分帧
		para.ctrl	|= BIT7;
		para.wNum	= 1;
		para.seq_ok_no	= pRxApdu->tx_seq_no;
		if(para.seq_ok_no)
			para.piid	= pRxApdu->byPIID;
		pTx->WritePtr	= GetResponse(5,&para,pTx->Buf);
	}
	else
		pTx->WritePtr	= GetResponse(1,&para,pTx->Buf);
	gdw698_free(pTxData);
}

uint32 Rx_GetRequestNormalList(uint8 *pData,TRxAPDU *pRxApdu)
{
//.TSGDW698 *p=(TSGDW698*)GethGy();
TCommIO *pTx=GetTx();
uint32 dwOffset=0,dwNum,i,tmp,j=0,tmp2,max_data_len=getTxApduLen(pTx,0);
uint32 dwTxLen=0,dwoldTxlen;
uint32 oadd;
TGetResponsePara para={0};
uint8 *pTxData;
DAR ar;
BOOL bNext=FALSE;
	//兼容分包和ESAM长包
	if(max_data_len<4096) 
		pTxData	= gdw698_malloc(4096);
	else
		pTxData	= gdw698_malloc(max_data_len);
	if(NULL != pTxData)
	{
		dwOffset++;//跳过PIID
		dwOffset	+= gdw698Buf_Num(&pData[dwOffset],&dwNum,TD12);
		if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
			||((pRxApdu->byCtrl&BIT4) == 0))
		{//时间标签有效且合格/无时间标签
			if(pRxApdu->byFirst == 0)
			{
				pRxApdu->byFirst	= 1;
				pRxApdu->tx_seq_no	= 0;
			}
			else
			{//中间帧
				para.ctrl |= BIT1 | BIT2;
				pRxApdu->tx_seq_no++;
			}
			for(i=0;i<dwNum;i++)
			{
				if(i < pRxApdu->wRPtr)
					dwOffset	+= objGetDataLen(dt_OAD,&pData[dwOffset],MAX_NUM_NEST);
				else
				{
					tmp2= gdw698buf_OAD(&pData[dwOffset],&oadd,TD12);
					dwoldTxlen	= dwTxLen;
					dwTxLen+= gdw698buf_OAD(&pTxData[dwTxLen],&oadd,TD21);
					tmp	= max_data_len-dwTxLen-100;
					bNext	= FALSE;
					ar	= sys_get_oad_data(oadd,pRxApdu->byPrivate,pRxApdu->wOffset,&pTxData[dwTxLen+1],&tmp,&bNext);
					if(dar_success == ar)
					{
						if(pRxApdu->wOffset || bNext)
							para.ctrl |= BIT1 | BIT2;
						if(bNext)
						{//有后续帧
							if(pTxData[dwTxLen+2] == 0)
							{
								if(j == 0)
								{//数据太长一个缓冲区无法包下
									dwOffset	+= tmp2;
									j++;
									pTxData[dwTxLen++]	= 0;
									ar	= dar_scope_of_access_violated;
									dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
									continue;
								}
								else
								{//本轮无效
									pRxApdu->wRPtr	= i;//保留当前已经读到哪个OAD
									dwTxLen	= dwoldTxlen;
									if(i != (dwNum-1))
									{
										para.ctrl |= BIT3;
										pRxApdu->byCtrl	|= BIT3;
									}
									break;
								}
							}
							j++;
							para.ctrl |= BIT3;
							pRxApdu->byCtrl	|= BIT3;
							pRxApdu->wOffset+= pTxData[dwTxLen+2];
							pTxData[dwTxLen++]	= 1;
							dwTxLen	+= tmp;
							pRxApdu->wRPtr	= i;//保留当前已经读到哪个OAD
							break;
						}
						else//本轮OAD已读完，偏移从头开始
							pRxApdu->wOffset	= 0;
						j++;
						pTxData[dwTxLen++]	= 1;
						dwTxLen	+= tmp;
					}
					else
					{//!!!读失败
						j++;
						pTxData[dwTxLen++]	= 0;
						dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
					}
					if(!bNext)
						dwOffset	+= tmp2;
				}
			}
			if((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
			{//时间标签有效
				para.ctrl	|= BIT4;
				memcpy(&para.time_tag,&pRxApdu->time_tag,sizeof(TimeTag));
			}
			para.wNum	= (uint16)j;
		}
		else
		{//时间标签无效
			pRxApdu->tx_seq_no	= 0;
			for(i=0;i<dwNum;i++)
			{
				tmp2	= objGetDataLen(dt_OAD,&pData[dwOffset],MAX_NUM_NEST);
				memcpy(&pTxData[dwTxLen],&pData[dwOffset],tmp2);
				dwTxLen		+= tmp2;
				dwOffset	+= tmp2;
				pTxData[dwTxLen++]	= 0;
				ar	= dar_timeflag_invalid;
				dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
			}
			para.wNum	= (uint16)dwNum;
		}
		para.pTxBuff= pTxData;
		para.wBufLen= dwTxLen;
		para.piid	= pRxApdu->byPIID;
		pTx->ReadPtr= 0;
		if(para.ctrl&0x0F)
		{//分帧
			para.ctrl	|= BIT7;
			para.seq_ok_no	= pRxApdu->tx_seq_no;
			if(para.seq_ok_no)
				para.piid	= pRxApdu->byPIID;
			pTx->WritePtr	= GetResponse(5,&para,pTx->Buf);	//末帧
		}
		else
			pTx->WritePtr	= GetResponse(2,&para,pTx->Buf);
		gdw698_free(pTxData);
	}
	return 0;
}
static BOOL _IsMPOADFlag(uint32 dwMainOAD)
{
	uint8 classno = 0;
	if(dwMainOAD==0x60120300)
		return TRUE;
	if(dwMainOAD==0x60000200) //跟测量点号有关系
		return FALSE;
	if( oi2class(HIWORD(dwMainOAD),&classno) )
	{
		if(classno==8 || classno==9 || classno==11)
			return FALSE;
		return TRUE;
	}
	return FALSE;
}

uint8 _getHigh_CIType(OOP_PCSD_T *pCsd)
{
uint16 wI = 0,wJ;
	
	if(pCsd==NULL) 
		return 0;
	for(wI=0;wI<pCsd->nNum;wI++)
	{
		CSD *pcsdd = &pCsd->cols[wI];
		if(pcsdd->choice)
		{
			for (wJ=0;wJ<pcsdd->road.oadCols.nNum;wJ++)
			{
				if( (pcsdd->road.oadCols.oad[wJ].value&0xFFFFFF00)==0x00100200 || pcsdd->road.oadCols.oad[wJ].value==0x00100201
					|| (pcsdd->road.oadCols.oad[wJ].value&0xFFFFFF00)==0x00200200 || pcsdd->road.oadCols.oad[wJ].value==0x00200201)
					return 1;
				if( (pcsdd->road.oadCols.oad[wJ].value&0xFFFFFF00)==0x00100400 || pcsdd->road.oadCols.oad[wJ].value==0x00100401
					|| (pcsdd->road.oadCols.oad[wJ].value&0xFFFFFF00)==0x00200400 || pcsdd->road.oadCols.oad[wJ].value==0x00200401)
					return 2;
			}
		}
		else
		{
			if(pcsdd->oad.value==0x00100200 || pcsdd->oad.value==0x00100201
				|| pcsdd->oad.value==0x00200200 || pcsdd->oad.value==0x00200201)
				return 1;
			if(pcsdd->oad.value==0x00100400 || pcsdd->oad.value==0x00100401
				|| pcsdd->oad.value==0x00200400 || pcsdd->oad.value==0x00200401)
				return 2;
		}
	}
	return 0;
}

void InitUpRecInfo(uint32 dwMainOAD,uint32 dwStartS,uint32 dwEndSecs,TRecRead *pRecRead,uint8 *pFlags)
{
uint32 dwI;
TTime tTime;
TSGDW698 *p=(TSGDW698*)GethGy();

	switch(pRecRead->rsdd.choice)
	{
	case 1: //按对象标识选择
		pRecRead->dwStartTime	= 0;
		pRecRead->dwEndTime	= 1;
		if(NULL != pFlags)
			pFlags[0]	= BIT0;
		break;
	case 2:		
		if(NULL != pFlags)
			pFlags[0] = BIT0;
		break;
	case 0: //不选择
		if(dwEndSecs == 0)
		{
			GetTime(&tTime);
			pRecRead->dwEndTime	= Time2Sec(&tTime);
		}
		else
		{
			pRecRead->dwEndTime	= dwEndSecs;
			Sec2Time(dwEndSecs,&tTime);
		}
		tTime.Min	= 0;
		tTime.Sec	= 0;
		if(pRecRead->byFrzType == REQ_DFRZ)
			tTime.Hour	= 0;
		else if(pRecRead->byFrzType == REQ_MFRZ)
		{
			tTime.Hour	= 0;
			tTime.Day	= 1;
		}
		if(dwStartS == 0)
			pRecRead->dwStartTime	= Time2Sec(&tTime);
		else
			pRecRead->dwStartTime	= dwStartS;
		if( _IsMPOADFlag(dwMainOAD) )
			initMSFlag(0,pFlags,0);
		if(NULL != pFlags)
			pFlags[0]	|= BIT0;
		break;
	case 3:
		{//分钟、时、日、月(指定时间间隔)
			if(NULL != pFlags)
				pFlags[0] = BIT0;
		}
		break;
	case 4: //按启动时间选择
	case 5: //按存贮时间选择
		DATETIME_S_Time(&pRecRead->rsdd.sel4.time,&tTime,TD12);
		if((!TimeIsValid(&tTime))&&dwStartS)
			Sec2Time(dwStartS,&tTime);
		pRecRead->dwStartTime	= Time2Sec(&tTime);
		pRecRead->dwEndTime		= pRecRead->dwStartTime+1;
		//.initMSFlag(&pRecRead->rsdd.sel4.ms,pFlags,0);
		if(p && p->byUsrType==MAR_AN_HUI)
		{
			initMSFlag(&pRecRead->rsdd.sel4.ms,pFlags,_getHigh_CIType(&pRecRead->rcsdd));
		}
		else
			initMSFlag(&pRecRead->rsdd.sel4.ms,pFlags,0);
		break;
	case 6: //按启动时间区间选择(带间隔)
	case 7: //按存贮时间区间选择(带间隔)
	case 8: //按成功时间区间选择(带间隔)
		DATETIME_S_Time(&pRecRead->rsdd.sel6.start,&tTime,TD12);
		if((!TimeIsValid(&tTime))&&dwStartS)
			Sec2Time(dwStartS,&tTime);
		pRecRead->dwStartTime	= Time2Sec(&tTime);
		DATETIME_S_Time(&pRecRead->rsdd.sel6.end,&tTime,TD12);
		if((!TimeIsValid(&tTime))&&dwEndSecs)
			Sec2Time(dwEndSecs,&tTime);
		pRecRead->dwEndTime	= Time2Sec(&tTime);
		pRecRead->dwInterval	= TI2Mins(&pRecRead->rsdd.sel6.ti)*60;
		if(p && p->byUsrType==MAR_AN_HUI)
		{
			initMSFlag(&pRecRead->rsdd.sel6.ms,pFlags,_getHigh_CIType(&pRecRead->rcsdd));
		}
		else
			initMSFlag(&pRecRead->rsdd.sel6.ms,pFlags,0);
		break;
	case 9:
		if(dwEndSecs == 0)
		{
			GetTime(&tTime);
			pRecRead->dwEndTime	= Time2Sec(&tTime);
		}
		else
		{
			pRecRead->dwEndTime	= dwEndSecs;
			Sec2Time(dwEndSecs,&tTime);
		}
		if(NULL != pFlags)
			pFlags[0]	= BIT0;
		break;
	case 10://选择最近的n条	(采用倒序找n条)
		if(dwEndSecs == 0)
		{
			GetTime(&tTime);
			if(pRecRead->byFrzType == REQ_DFRZ)
			{//台体测试可能向前对时 导致数据已经提前抄表成功(防护提前抄读成功大于当前时间）
				tTime.Hour = 23;
				tTime.Min  = 59;
				tTime.Sec  = 59;
			}
			pRecRead->dwEndTime	= Time2Sec(&tTime);
		}
		else
		{
			pRecRead->dwEndTime	= dwEndSecs;
			Sec2Time(dwEndSecs,&tTime);
		}
		if(pRecRead->byFrzType == REQ_CURV)
		{
			tTime.Min	= 0;
			tTime.Sec	= 0;
			pRecRead->dwStartTime	= Time2Sec(&tTime)-3600*(pRecRead->rsdd.sel10.nTimes-1);
		}
		else if(pRecRead->byFrzType == REQ_DFRZ)
		{
			tTime.Min	= 0;
			tTime.Sec	= 0;
			tTime.Hour	= 0;
			pRecRead->dwStartTime	= Time2Sec(&tTime)-86400*(pRecRead->rsdd.sel10.nTimes-1);
		}
		else if(pRecRead->byFrzType == REQ_MFRZ)
		{
			tTime.Min	= 0;
			tTime.Sec	= 0;
			tTime.Hour	= 0;
			tTime.Day	= 1;
			if(pRecRead->rsdd.sel10.nTimes)
			{
				for(dwI=0;dwI<(uint32)(pRecRead->rsdd.sel10.nTimes-1);dwI++)
				{
					tTime.Mon--;
					if(tTime.Mon == 0)
					{
						tTime.Mon	= 12;
						tTime.wYear--;
					}
				}
			}
			pRecRead->dwStartTime	= Time2Sec(&tTime);
		}
		if(dwStartS)
			pRecRead->dwStartTime	= dwStartS;
		if(p && p->byUsrType==MAR_AN_HUI)
		{
			if( pRecRead->byFrzType == REQ_REAL && pRecRead->rsdd.sel10.ms.choice==2
				&& pRecRead->rsdd.sel10.ms.mst.size==1 &&
				pRecRead->rsdd.sel10.ms.mst.type[0] == 16  )
			{
				if(dwStartS==0) 
					dwStartS = Time2Sec(&tTime);
				pRecRead->dwStartTime	= ((dwStartS-900)/60)/15*15*60;
				pRecRead->dwEndTime	= pRecRead->dwStartTime+60;
			}
			initMSFlag(&pRecRead->rsdd.sel10.ms,pFlags,_getHigh_CIType(&pRecRead->rcsdd));
		}
		else
			initMSFlag(&pRecRead->rsdd.sel10.ms,pFlags,0);
		
		break;
	}
	if(pRecRead->rcsdd.nNum && (NULL != pFlags))
	{//读总加组、脉冲的日月冻结
		uint16  wNo=0;
		uint16 mainOAD,subOAD;
		uint32 dwJ;
		for(dwI=0;dwI<pRecRead->rcsdd.nNum;dwI++)
		{
			mainOAD = HIWORD(pRecRead->rcsdd.cols[dwI].road.oadMain.value);
			if((mainOAD!=0x5004) && (mainOAD!=0x5006))
				continue;
			for(dwJ=0;dwJ<pRecRead->rcsdd.cols[dwI].road.oadCols.nNum;dwJ++)
			{
				subOAD = HIWORD(pRecRead->rcsdd.cols[dwI].road.oadCols.oad[dwJ].value);
				wNo = GetJCMPNo();
				if((subOAD&0xFF00)==0x2300)
				{
					if(wNo==0xFFFF)
						wNo = GRPNO(LOBYTE(subOAD));
				}
				else if((subOAD&0xFF00)==0x2400)
				{
					if(wNo==0xFFFF)
						wNo = PULSENO(LOBYTE(subOAD));
				}
				else
					continue;				
				pFlags[wNo>>3] |= (1<<(wNo%8));
			}
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_GetRequestRecord
//	函数功能 : 收到记录格式数据请求
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月1日
//	返 回 值 : void
//	参数说明 : uint8 *pData
///////////////////////////////////////////////////////////////
void Rx_GetRequestRecord(uint8 *pData,TRxAPDU *pRxApdu)
{
TCommIO *pTx=GetTx();
uint32 max_data_len=getTxApduLen(pTx,3),tmp_len;
OAD oadd;
uint16 wOffset=0,wTxLen=0,wOffset2;
uint8 *pTxData;
TGetResponsePara para={0};
DAR ar = dar_other_reason;
BOOL bNext=FALSE;
uint32  dwTmp,dwI,dwNum=0;
TRecRead recRead={0};
uint8 Buf[700]={0};

	pTxData	= gdw698_malloc(max_data_len);
	if(NULL != pTxData)
	{
		para.pTxBuff	= pTxData;
		if(pRxApdu->byFirst == 0)
			pRxApdu->tx_seq_no	= 0;
		else
			pRxApdu->tx_seq_no++;
		wOffset++;//PIID
		wOffset	+= gdw698buf_OAD(&pData[wOffset],&dwTmp,TD12);
		oadd.value  = dwTmp;
		wTxLen	+= gdw698buf_OAD(&pTxData[wTxLen],&dwTmp,TD21);
		if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
			||((pRxApdu->byCtrl&BIT4) == 0))
		{//时间标签有效
			wOffset	+= (uint16)gdw698buf_RSD(&pData[wOffset],&recRead.rsdd,TD12);
			wOffset	+= (uint16)gdw698buf_PCSD(&pData[wOffset], &recRead.rcsdd, TD12);	//RCSD
			if(recRead.rcsdd.nNum == 0)
			{//特殊情况处理
				recRead.rcsdd.cols[0].choice	= 0;
				if(((0x73000200 == oadd.value) || (0x73010500 == oadd.value)) && (0x01 == recRead.rsdd.choice))
					recRead.rcsdd.cols[0].oad.value	= recRead.rsdd.sel1.oad.value & 0xFFFFFF00;
				else
					recRead.rcsdd.cols[0].oad.value	= oadd.value + 0x10000;
				recRead.rcsdd.nNum	= 1;
			}
			recRead.byFrzType	= get_frztype_rcsd((uint8*)&recRead.rcsdd);
			//初始化recRead
			InitUpRecInfo(oadd.value,0,0,&recRead,Buf);
			if(pRxApdu->byFirst == 0)
			{
				pRxApdu->byFirst	= 1;
				recRead.offset		= 0;
				pRxApdu->dwLastCjTime= recRead.dwStartTime;
				pRxApdu->dwEndTime	= recRead.dwEndTime;
			}
			else
			{
				recRead.dwStartTime	= pRxApdu->dwLastCjTime;
				recRead.wMPNo		= pRxApdu->wMPOffset;
				recRead.offset		= (uint16)(pRxApdu->wOffset);
				recRead.dwEndTime	= pRxApdu->dwEndTime;
			}
			wTxLen	+= (uint16)gdw698buf_PCSD(&pTxData[wTxLen], &recRead.rcsdd, TD21);	//RCSD
			pTxData[wTxLen++]	= 0;
			wOffset2	= wTxLen++;	//保留个数
			for(dwI=recRead.wMPNo;dwI<=MAX_DEVS_NUM;dwI++)
			{
				if(Buf[dwI>>3] & (1<<(dwI&0x07)))
				{
					tmp_len	= max_data_len-wTxLen-100;
					recRead.byReqNum	= 0xFF;
					recRead.byRealNum	= 0;
					recRead.wMPNo		= (uint16)dwI;
					ar	= get_rec_data(oadd.value,pRxApdu->byPrivate,&recRead,&pTxData[wTxLen],&tmp_len);
					if( ar == dar_success )
					{
						pTxData[wOffset2-1]	= 1;
						if(recRead.byRealNum)
						{
							dwNum	+= recRead.byRealNum;
							wTxLen	+= (uint16)tmp_len;
						}
						if(recRead.bNext)
						{
							//拷贝数据
							pRxApdu->wMPOffset	= (uint16)dwI;
							pRxApdu->wOffset	= (uint16)(recRead.offset+recRead.byRealNum);							
							bNext				= TRUE;
							break;
						}
					}
					else if(ar==dar_object_unavailable && pTxData[wOffset2-1]==0 )
					{
						wTxLen = wOffset2;
						wTxLen	+= gdw698buf_DAR(&pTxData[wTxLen],&ar,TD21);
					}
					else if(ar==dar_read_write_denied && pTxData[wOffset2-1]==0 )
					{
						pTxData[wOffset2-1] = 1;
						dwNum	+= recRead.byRealNum;
					}
				}
				recRead.offset	= 0;
			}
			if(ar==dar_other_reason && pTxData[wOffset2-1]==0 && dwI>MAX_DEVS_NUM)
			{
				pTxData[wOffset2-1] = 1;
				dwNum = 0;
			}
			if(pTxData[wOffset2-1])
			{
				if(dwNum <= 127)
				{
					pTxData[wOffset2]	= (uint8)dwNum;
				}
				else
				{
					tmp_len	= gdw698Buf_Num(Buf,&dwNum,TD21);
					for(dwI=0;dwI<(uint32)(wTxLen-wOffset2);dwI++)
						pTxData[wTxLen-dwI+tmp_len-1-1]	= pTxData[wTxLen-dwI-1];
					for(dwI=0;dwI<tmp_len;dwI++)
						pTxData[wOffset2+dwI]	= Buf[dwI];
					wTxLen	+= (uint16)(tmp_len-1);
				}
			}			
			if(pRxApdu->wMPOffset || bNext || pRxApdu->tx_seq_no)
				para.ctrl |= BIT1 | BIT2;
			if(bNext)
			{//有后续帧
				para.ctrl |= BIT3;
				pRxApdu->byCtrl	|= BIT3;
			}
			if(pRxApdu->byCtrl & BIT4)
			{
				para.ctrl	|= BIT4;
				memcpy(&para.time_tag,&pRxApdu->time_tag,sizeof(TimeTag));
			}
		}
		else
		{//时间标签无效
			wOffset	+= (uint16)gdw698buf_RSD(&pData[wOffset],&recRead.rsdd,TD12);
			wOffset2= wOffset;
			wOffset	+= (uint16)gdw698buf_PCSD(&pData[wOffset], &recRead.rcsdd, TD12);	//RCSD
			memcpy(&pTxData[wTxLen],&pData[wOffset2],wOffset-wOffset2);
			wTxLen	+= (uint16)(wOffset-wOffset2);
			pTxData[wTxLen++]	= 0;
			ar	= dar_timeflag_invalid;
			wTxLen	+= gdw698buf_DAR(&pTxData[wTxLen],&ar,TD21);
		}		
		para.wBufLen= wTxLen;
		para.pTxBuff= pTxData;
		para.wBufLen= wTxLen;
		para.piid	= pRxApdu->byPIID;
		pTx->ReadPtr= 0;
		if(para.ctrl&0x0F)
		{//分帧
			para.wNum	= 1;
			para.seq_ok_no	= pRxApdu->tx_seq_no;
			if(para.seq_ok_no)
				para.piid	= pRxApdu->byPIID;
			pTx->WritePtr	= GetResponse(5,&para,pTx->Buf);
		}
		else
			pTx->WritePtr	= GetResponse(3,&para,pTx->Buf);
		gdw698_free(pTxData);
	}
}

uint32 Rx_GetRequestRecordList(uint8 *pData,TRxAPDU *pRxApdu)
{
//.TSGDW698 *p=(TSGDW698*)GethGy();
TCommIO *pTx=GetTx();
uint32 wOffset=0,i,wRc=0,j=0,max_data_len=getTxApduLen(pTx,3);
uint32 tmp_len,dwoldTxlen,dwTxLen=0;
uint8 *pTxData;
uint16 wOffset2=0;
TGetResponsePara para={0};
uint32 oadd,dwI,dwNum=0,dwRealNum=0;
BOOL bNext=FALSE;
DAR ar= (DAR)(0xFF);
TRecRead recRead={0};
uint8 Buf[700]={0};

	pTxData	= gdw698_malloc(max_data_len);
	if(NULL != pTxData)
	{
		wOffset++;//PIID
		wOffset	+= gdw698Buf_Num(&pData[wOffset],&dwNum,TD12);
		if(pRxApdu->byFirst == 0)
		{
			pRxApdu->tx_seq_no	= 0;
		}
		else
			pRxApdu->tx_seq_no++;
		if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
			||((pRxApdu->byCtrl&BIT4) == 0))
		{//时间标签有效
			for(i=0;i<dwNum;i++)
			{
				ar = dar_other_reason;
				if(i < pRxApdu->wRPtr)
				{
					wOffset	+= objGetDataLen(dt_OAD,&pData[wOffset],MAX_NUM_NEST);
					wOffset	+= objGetDataLen(dt_RSD,&pData[wOffset],MAX_NUM_NEST);
					wOffset	+= objGetDataLen(dt_RCSD,&pData[wOffset],MAX_NUM_NEST);
					continue;
				}
				dwRealNum = 0;
				dwoldTxlen	= dwTxLen;
				wOffset	+= gdw698buf_OAD(&pData[wOffset],&oadd,TD12);
				dwTxLen	+= gdw698buf_OAD(&pTxData[dwTxLen],&oadd,TD21);
				bNext	= FALSE;
				wOffset	+= (uint16)gdw698buf_RSD(&pData[wOffset],&recRead.rsdd,TD12);
				wOffset	+= (uint16)gdw698buf_PCSD(&pData[wOffset], &recRead.rcsdd, TD12);	//RCSD
				if(recRead.rcsdd.nNum == 0)
				{//特殊情况处理
					recRead.rcsdd.cols[0].choice	= 0;
					recRead.rcsdd.cols[0].oad.value	= oadd + 0x10000;
					recRead.rcsdd.nNum	= 1;
				}
				recRead.byFrzType	= get_frztype_rcsd((uint8*)&recRead.rcsdd);
				//初始化recRead
				InitUpRecInfo(oadd,0,0,&recRead,Buf);
				if(pRxApdu->byFirst == 0)
				{
					pRxApdu->byFirst	= 1;
					recRead.offset		= 0;
					pRxApdu->dwLastCjTime	= recRead.dwStartTime;
					pRxApdu->dwEndTime	= recRead.dwEndTime;
				}
				else
				{
					recRead.dwStartTime	= pRxApdu->dwLastCjTime;
					recRead.wMPNo		= pRxApdu->wMPOffset;
					recRead.offset		= (uint16)(pRxApdu->wOffset);
					recRead.dwEndTime	= pRxApdu->dwEndTime;
				}
				dwTxLen	+= (uint16)gdw698buf_PCSD(&pTxData[dwTxLen], &recRead.rcsdd, TD21);	//RCSD
				pTxData[dwTxLen++]	= 0;//数据
				wOffset2	= (uint16)(dwTxLen++);	//保留个数
				for(dwI=recRead.wMPNo;dwI<=MAX_DEVS_NUM;dwI++)
				{
					if(Buf[dwI>>3] & (1<<(dwI&0x07)))
					{
						tmp_len	= max_data_len-dwTxLen-100;
						recRead.byReqNum	= 0xFF;
						recRead.byRealNum	= 0;
						recRead.wMPNo		= (uint16)dwI;
						ar	= get_rec_data(oadd,pRxApdu->byPrivate,&recRead,&pTxData[dwTxLen],&tmp_len);
						if( ar == dar_success)
						{
							pTxData[wOffset2-1]	= 1;
							if(recRead.byRealNum)
							{
								dwRealNum	+= recRead.byRealNum;
								dwTxLen	+= tmp_len;
							}
							if(recRead.bNext)
							{//拷贝数据
								pRxApdu->wMPOffset	= (uint16)dwI;
								bNext				= TRUE;
								break;
							}
						}
						else if(ar==dar_object_unavailable && pTxData[wOffset2-1]==0 )
						{
							dwTxLen	= wOffset2;
							dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
						}
						else if(ar==dar_read_write_denied && pTxData[wOffset2-1]==0 )
						{
							pTxData[wOffset2-1] = 1;
							dwNum	+= recRead.byRealNum;
						}
					}
					recRead.offset	= 0;
				}
				if(ar==dar_other_reason && pTxData[wOffset2-1]==0 && dwI>MAX_DEVS_NUM)
				{
					pTxData[wOffset2-1] = 1;
					dwNum = 0;
				}
				if(pTxData[wOffset2-1])
				{
					if(dwRealNum <= 127)
					{
						if((dwRealNum == 0)&&bNext&&(j == 0))
							dwTxLen	= dwoldTxlen;
						else
							pTxData[wOffset2]	= (uint8)dwRealNum;
					}
					else
					{
						tmp_len	= gdw698Buf_Num(Buf,&dwRealNum,TD21);
						for(dwI=0;dwI<(uint32)(dwTxLen-wOffset2);dwI++)
							pTxData[dwTxLen-dwI+tmp_len-1]	= pTxData[dwTxLen-dwI];
						for(dwI=0;dwI<tmp_len;dwI++)
							pTxData[wOffset2+dwI]	= Buf[dwI];
						dwTxLen	+= (uint16)(tmp_len-1);
					}
				}				
				j++;
				if(pRxApdu->wMPOffset || bNext)
					para.ctrl |= BIT1 | BIT2;
				if(bNext)
				{//有后续帧
					para.ctrl |= BIT3;
					pRxApdu->byCtrl	|= BIT3;
					pRxApdu->wRPtr	= i;
					pRxApdu->wOffset= (uint16)(recRead.offset+recRead.byRealNum);
					break;
				}				
				else if(i != (dwNum-1) && pRxApdu->wMPOffset )
				{
					para.ctrl |= BIT1 | BIT2;
					para.ctrl |= BIT3;
					pRxApdu->byCtrl	|= BIT3;
					pRxApdu->wRPtr	= i+1;
					pRxApdu->wOffset= 0;
					pRxApdu->wMPOffset	= 0;
					//.break;
				}				
			}
			if(pRxApdu->byCtrl & BIT4)
			{
				para.ctrl	|= BIT4;
				memcpy(&para.time_tag,&pRxApdu->time_tag,sizeof(TimeTag));
			}
		}
		else
		{//时间标签无效
			ar	= dar_timeflag_invalid;
			for(j=0;j<dwNum;j++)
			{
				wOffset	+= gdw698buf_OAD(&pData[wOffset],&oadd,TD12);
				dwTxLen	+= gdw698buf_OAD(&pTxData[dwTxLen],&oadd,TD21);
				wOffset	+= objGetDataLen(dt_RSD,&pData[wOffset],MAX_NUM_NEST);
				wOffset2= (uint16)wOffset;
				wOffset	+= (uint16)gdw698buf_PCSD(&pData[wOffset], &recRead.rcsdd, TD12);	//RCSD
				memcpy(&pTxData[dwTxLen],&pData[wOffset2],wOffset-wOffset2);
				dwTxLen	+= (uint16)(wOffset-wOffset2);
				pTxData[dwTxLen++]	= 0;
				dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
			}
		}
		para.pTxBuff= pTxData;
		para.wBufLen= dwTxLen;
		para.wNum	= (uint16)j;
		para.piid	= pRxApdu->byPIID;
		pTx->ReadPtr= 0;
		if(para.ctrl&0x0F)
		{//分帧
			para.seq_ok_no	= pRxApdu->tx_seq_no;
			if(para.seq_ok_no)
				para.piid	= pRxApdu->byPIID;
			pTx->WritePtr	= GetResponse(5,&para,pTx->Buf);
		}
		else
			pTx->WritePtr	= GetResponse(4,&para,pTx->Buf);
		gdw698_free(pTxData);
	}
	return wRc;
}

static int md5_read_buffer(uint8 *buf, uint32 buflen,uint8 *outbuf)
{
	MD5_CTX ctx;

	md5_init(&ctx);
	md5_update(&ctx, buf, buflen);
	md5_finish(&ctx, outbuf);

// 	for(i=0;i<16;i++)
// 		printf("%02x ",outbuf[i]);
// 	printf("\n");
	return MD5_DIGEST_SIZE;
}

void Rx_GetRequestMD5(uint8 *pData,TRxAPDU *pRxApdu)
{
//.TSGDW698 *p=(TSGDW698*)GethGy();
TCommIO *pTx=GetTx();
uint32 oadd;
uint32 dwTxLen=0,tmp_len,max_data_len=getTxApduLen(pTx,0);
TGetResponsePara para={0};
uint8 *pTxData;
DAR ar;
BOOL bNext=FALSE;
	//兼容分包和ESAM长包
	if(max_data_len<4096)
		pTxData	= gdw698_malloc(4096);
	else
		pTxData	= gdw698_malloc(max_data_len);
	if(NULL == pTxData)
		return;
	gdw698buf_OAD(&pData[1],&oadd,TD12);//pData[0]--PIID
	dwTxLen	+= gdw698buf_OAD(&pTxData[dwTxLen],&oadd,TD21);
	if(pRxApdu->wOffset == 0)
		pRxApdu->tx_seq_no	= 0;
	else
		pRxApdu->tx_seq_no++;
	if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
		||((pRxApdu->byCtrl&BIT4) == 0))
	{//时间标签有效
		tmp_len	= max_data_len-100;
		ar	= sys_get_oad_data(oadd,pRxApdu->byPrivate,pRxApdu->wOffset,&pTxData[dwTxLen+1],&tmp_len,&bNext);
		if(dar_success == ar)
		{
		    int rec=-1;
				//数据有效
			rec = md5_read_buffer(&pTxData[dwTxLen+1],tmp_len,&pTxData[dwTxLen+3]);
			if(rec<0)
            {
                ar = dar_object_undefined;
                pTxData[dwTxLen++]	= 0;	//数据无效
                dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
            }
            else
            {
                pTxData[dwTxLen++]	= 1;
				pTxData[dwTxLen++]	= dt_octet_str;
				pTxData[dwTxLen++]	= rec;
                dwTxLen	+= rec;
            }
		}
		else
		{
			bNext	= FALSE;
			pTxData[dwTxLen++]	= 0;	//数据无效
			dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
		}
		if(pRxApdu->byCtrl & BIT4)
		{
			para.ctrl	|= BIT4;
			memcpy(&para.time_tag,&pRxApdu->time_tag,sizeof(TimeTag));
		}
	}
	else
	{//时间标签无效
		pTxData[dwTxLen++]	= 0;//错误信息
		ar	= dar_timeflag_invalid;
		dwTxLen	+= gdw698buf_DAR(&pTxData[dwTxLen],&ar,TD21);
	}
	para.pTxBuff= pTxData;
	para.wBufLen= (uint16)dwTxLen;
	para.piid	= pRxApdu->byPIID;
	pTx->ReadPtr= 0;
	pTx->WritePtr	= GetResponse(6,&para,pTx->Buf);
	gdw698_free(pTxData);
}

void rx_Get_request(TRxAPDU *pRxApdu)
{
uint8 *pBuf=(uint8*)pRxApdu->hMem;
uint8 choice=pBuf[1];

	pRxApdu->byPIID	= pBuf[2];
	pRxApdu->byCtrl	&= ~BIT3;
	switch(choice)
	{
	case 1: Rx_GetRequestNormal(&pBuf[2],pRxApdu);		break;
	case 2:	Rx_GetRequestNormalList(&pBuf[2],pRxApdu);	break;
	case 3: Rx_GetRequestRecord(&pBuf[2],pRxApdu);		break;
	case 4:	Rx_GetRequestRecordList(&pBuf[2],pRxApdu);	break;
	case 6: Rx_GetRequestMD5(&pBuf[2],pRxApdu);
		break;
	}
}

