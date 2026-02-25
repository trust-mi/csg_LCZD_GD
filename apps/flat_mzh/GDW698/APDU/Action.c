///////////////////////////////////////////////////////////////
//	文 件 名 :Action.c
//	文件功能 :698( 操作 )
//	作    者 : 蒋剑跃
//	创建时间 : 2017年6月16日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "userdb.h"
#include "gy.h"
#include "../SGDW698/SGDW698.h"
#include "../Class/Class_698.h"
extern FB_DHHH F_gdw698Ex_action;	
extern uint32 getTxApduLen(TCommIO *pTx,uint8 byType);
extern DAR sys_get_oad_data(uint32 oad,uint8 byPrivate,uint32 offset,uint8 *pBuf,uint32 *pdwlen,BOOL *bNext);

typedef struct _TClass_action{
	uint32 class_no;				//类号
	FB_DHHH func_action;
}TClass_action;

const TClass_action  class_func_actions[]={
	{7	,	(FB_DHHH)Class7_action },	
	{9	,	(FB_DHHH)Class9_action },
	{10	,	(FB_DHHH)Class10_action },
	{11	,	(FB_DHHH)Class11_action},
//.	{12	,	(FB_DHHH)Class12_action},
	{18	,	(FB_DHHH)Class18_action},
	{21	,	(FB_DHHH)Class21_action},
	{22	,	(FB_DHHH)Class22_action},
	{23	,	(FB_DHHH)Class23_action},
	{24	,	(FB_DHHH)Class24_action}
};

DAR action_obj(OMD omd,uint8 byPrivte,uint8 *pPara,uint8 *pOutData,uint32 *pdwout_len)
{
uint8 i,classno;

	*pdwout_len	= 0;
	if(oi2class(HIWORD(omd.value),&classno))
	{
		if(!checkRight(7,omd.value,byPrivte))
			return dar_read_write_denied;
		if(F_gdw698Ex_action)
		{
			if(F_gdw698Ex_action(omd.value,pPara,pOutData,pdwout_len))
				return dar_success;
		}
		for(i=0;i<ArraySize(class_func_actions);i++)	
		{
			if(class_func_actions[i].class_no == classno)	
			{				
				if(class_func_actions[i].func_action(omd.value,pPara,pOutData,pdwout_len))
					return dar_success;
				return dar_temporary_failure;
			}
		}
	}
	return dar_temporary_failure;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_Apdu_ACTION_request_len
//	函数功能 : 获得APDU的总长度
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月16日
//	返 回 值 : uint16
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint32 get_Apdu_ACTION_request_len(uint8 *pAPDU)
{
uint32 dwRc=0,dwNum,i;
uint8 choice;

	choice	= pAPDU[dwRc++];
	dwRc	++;//PIID
	switch(choice)
	{
	case 1: //操作一个对象的数据类型		
		dwRc	+= objGetDataLen(dt_OMD,&pAPDU[dwRc],MAX_NUM_NEST);//OMD
		dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
		break;
	case 2: //操作若干对象的数据类型
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);		
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_OMD,&pAPDU[dwRc],MAX_NUM_NEST);//OAD
			dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
		}
		break;
	case 3: //操作若干对象然后读的数据类型
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);				
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_OMD,&pAPDU[dwRc],10);//OAD
			dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
			dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);//OAD
			dwRc	+= objGetDataLen(dt_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);//unsigned
		}
		break;
	}
	return dwRc;
}

uint32 ActionResponse(uint8 byType,uint8 *pTxAPDU,uint32 dwTxAPDULen,uint8 *pTxBuf,TRxAPDU *pRxApdu)
{
uint32 dwLen,dwAPDULen=0,i;
uint8 *pAPDU;
uint8 byLogicAddr = 0;
TSA	sa;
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
	dwLen	= Make698FrameHead(&sa,pTxBuf,byLogicAddr,get_client_addr());
	pAPDU	= &pTxBuf[dwLen];
	pAPDU[dwAPDULen++]	= ACTION_Response;
	pAPDU[dwAPDULen++]	= byType;
	pAPDU[dwAPDULen++]	= pRxApdu->byPIID; //PIID
	for(i=0;i<dwTxAPDULen;i++)
	{
		pAPDU[dwAPDULen+i]	= pTxAPDU[i];
	}
	dwAPDULen	+= dwTxAPDULen;
	pAPDU[dwAPDULen++]	= 0; //follow	
	if((pRxApdu->byCtrl & BIT4)&&(pRxApdu->byCtrl & BIT0))
	{
		pAPDU[dwAPDULen++]	= 1; //时间标签
		dwAPDULen	+= gdw698buf_TimeTag(&pAPDU[dwAPDULen],&pRxApdu->time_tag,TD21);	
	}
	else
		pAPDU[dwAPDULen++]	= 0; //时间标签
	return Add698FrameTail(pTxBuf,(uint8)(CTRL_DIR | PRM | 3),(uint32)(dwAPDULen+dwLen-1));	
}

void rx_ActionRequest(uint8 *pApdu,TRxAPDU *pRxApdu)
{
TCommIO *pTx=GetTx();
OMD omd;
uint32 dwLen=0,tx_data_len=0,data_len=0;
uint8 *pTxData=&pTx->Buf[100];//pApdu;pApdu 是在接收时分配的,读文件时要求的数据缓冲很大会导致异常
DAR ar;

	dwLen++;	//跳过PIID	
	dwLen	+= gdw698buf_OMD(&pApdu[dwLen],&omd,TD12);
	tx_data_len	+= gdw698buf_OMD(&pTxData[tx_data_len],&omd,TD21);
	if(((pRxApdu->byCtrl & BIT4) == 0)
		||(pRxApdu->byCtrl & BIT0))
	{
		if(((pRxApdu->byCtrl & BIT4) == 0)
			&&((HIWORD(omd.value) == 0x8001)||(HIWORD(omd.value) == 0x8000)))
			ar	= dar_timeflag_invalid;
		else
			ar	= action_obj(omd,pRxApdu->byPrivate,&pApdu[dwLen],&pTxData[tx_data_len+objGetDataLen(dt_DAR,NULL,MAX_NUM_NEST)+1],&data_len);
	}	
	else
		ar	= dar_timeflag_invalid;
	tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
	if(data_len)
	{
		pTxData[tx_data_len++]	= 1;
		tx_data_len	+= data_len;
	}
	else
		pTxData[tx_data_len++]	= 0;		
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= ActionResponse(1,pTxData,tx_data_len,pTx->Buf,pRxApdu);
}

void rx_ActionRequestList(uint8 *pApdu,TRxAPDU *pRxApdu)
{
TCommIO *pTx=GetTx();
OMD omdd;
uint32 dwLen=0,tx_data_len=0,dwNum,i,dwMaxTxApdu,data_len=0;
uint8 *pTxData=pApdu;
DAR ar;

	dwMaxTxApdu	= getTxApduLen(pTx,0)*2;
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL == pTxData)
		return;	
	dwLen++;	//跳过PIID	
	dwLen	+= gdw698Buf_Num(&pApdu[dwLen],&dwNum,TD12);
	tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&dwNum,TD21);
	for(i=0;i<dwNum;i++)
	{
		dwLen	+= gdw698buf_OMD(&pApdu[dwLen],&omdd,TD12);
		tx_data_len	+= gdw698buf_OMD(&pTxData[tx_data_len],&omdd,TD21);
		if(((pRxApdu->byCtrl & BIT4) == 0)
			||(pRxApdu->byCtrl & BIT0))
		{
			if(((pRxApdu->byCtrl & BIT4) == 0)
				&&((HIWORD(omdd.value) == 0x8001)||(HIWORD(omdd.value) == 0x8000)))
				ar	= dar_timeflag_invalid;
			else
				ar	= action_obj(omdd,pRxApdu->byPrivate,&pApdu[dwLen],&pTxData[tx_data_len+objGetDataLen(dt_DAR,NULL,MAX_NUM_NEST)+1],&data_len);						
		}	
		else
			ar	= dar_timeflag_invalid;
		dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pApdu[dwLen],&pApdu[dwLen+1],MAX_NUM_NEST)+1;
		tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		if(data_len)
		{			
			pTxData[tx_data_len++]	= 1;			
			tx_data_len	+= data_len;
		}
		else
			pTxData[tx_data_len++]	= 0;		
	}	
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= ActionResponse(2,pTxData,tx_data_len,pTx->Buf,pRxApdu);
	gdw698_free(pTxData);
}

void rx_ActionThenGetRequestNormalList(uint8 *pApdu,TRxAPDU *pRxApdu)
{
TCommIO *pTx=GetTx();
OMD omdd;
OAD oadd;
uint32 dwLen=0,tx_data_len=0,dwNum,i,dwMaxTxApdu,data_len=0,tmp_len;
uint32 tx_data_old_len;
uint8 *pTxData=pApdu,*pBuf;
uint8 delay;
DAR ar;
BOOL bNext=FALSE;
uint32 dwTmp;

	dwMaxTxApdu	= getTxApduLen(pTx,0)*2;
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL == pTxData)
		return;
	pBuf	= &pTxData[dwMaxTxApdu/2];
	dwLen++;	//跳过PIID	
	dwLen	+= gdw698Buf_Num(&pApdu[dwLen],&dwNum,TD12);
	tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&dwNum,TD21);
	for(i=0;i<dwNum;i++)
	{
		tx_data_old_len	= tx_data_len;
		dwLen	+= gdw698buf_OMD(&pApdu[dwLen],&omdd,TD12);
		tx_data_len	+= gdw698buf_OMD(&pTxData[tx_data_len],&omdd,TD21);
		if(((pRxApdu->byCtrl & BIT4) == 0)
			||(pRxApdu->byCtrl & BIT0))
			ar	= action_obj(omdd,pRxApdu->byPrivate,&pApdu[dwLen],&pTxData[tx_data_len+objGetDataLen(dt_DAR,NULL,MAX_NUM_NEST)+1],&data_len);			
		else
			ar	= dar_timeflag_invalid;
		dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pApdu[dwLen],&pApdu[dwLen+1],MAX_NUM_NEST)+1;
		tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		if(data_len)
		{
			pTxData[tx_data_len++]	= 1;
			tx_data_len	+= data_len;
		}
		else
			pTxData[tx_data_len++]	= 0;	
		dwLen	+= gdw698buf_OAD(&pApdu[dwLen],&dwTmp,TD12);
                oadd.value      = dwTmp;
		dwLen	+= gdw698Buf_unsigned(&pApdu[dwLen],&delay,TD12);

		tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&dwTmp,TD21);
                oadd.value      = dwTmp;
		tmp_len	= dwMaxTxApdu/2;
		ar	= sys_get_oad_data(oadd.value,pRxApdu->byPrivate,0,&pBuf[0],&tmp_len,&bNext);
		if(dar_success == ar)
		{
			pTxData[tx_data_len++]	= 1;
			memcpy(&pTxData[tx_data_len],pBuf,tmp_len);
			tx_data_len	+= tmp_len;
		}
		else
		{
			pTxData[tx_data_len++]	= 0;
			tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		}
		if(tx_data_len > dwMaxTxApdu)
		{//防止超长
			tx_data_len	= tx_data_old_len;
		}
	}	
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= ActionResponse(3,pTxData,tx_data_len,pTx->Buf,pRxApdu);
	gdw698_free(pTxData);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : rx_Action_request
//	函数功能 : 操作
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月4日
//	返 回 值 : void
//	参数说明 : TRxAPDU *pRxApdu
///////////////////////////////////////////////////////////////
void rx_Action_request(TRxAPDU *pRxApdu)
{
uint8 *pBuf=(uint8*)pRxApdu->hMem;

	pRxApdu->byPIID	= pBuf[2];
	switch(pBuf[1])
	{
	case 1: rx_ActionRequest(&pBuf[2],pRxApdu);			break;
	case 2: rx_ActionRequestList(&pBuf[2],pRxApdu);		break;
	case 3: rx_ActionThenGetRequestNormalList(&pBuf[2],pRxApdu);break;
	default: break;
	}
}


