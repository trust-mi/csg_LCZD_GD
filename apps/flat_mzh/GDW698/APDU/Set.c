///////////////////////////////////////////////////////////////
//	文 件 名 :set.c
//	文件功能 :698(设置属性)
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
extern FB_DHH F_gdw698Ex_set;
extern uint32 getTxApduLen(TCommIO *pTx,uint8 byType);
extern DAR sys_get_oad_data(uint32 oad,uint8 byPrivte,uint32 offset,uint8 *pBuf,uint32 *pdwlen,BOOL *bNext);
typedef struct _TClass_set{
	uint32 class_no;				//类号
	FB_DHH func_set;
}TClass_set;

const TClass_set  class_func_sets[]={
	{7	,	(FB_DHH)Class7_Set		},
	{9	,	(FB_DHH)Class9_Set		},
	{10	,	(FB_DHH)Class10_Set		},
	{11	,	(FB_DHH)Class11_Set		},
//.	{12	,	(FB_DHH)Class12_Set		},
	{18	,	(FB_DHH)Class18_Set		},
	{20	,	(FB_DHH)Class20_Set		},
	{21	,	(FB_DHH)Class21_Set		},
	{22	,	(FB_DHH)Class22_Set		},
	{23	,	(FB_DHH)Class23_Set		},
	{24	,	(FB_DHH)Class24_Set		},
	{25 ,	(FB_DHH)Class25_Set		},
	{26 ,	(FB_DHH)Class26_Set		}
};

DAR sys_set_oi_para(uint32 oad_index,uint8 byPrivte,uint8 *pApdu)
{
uint8 i,classno;
DAR dr;

	if(oi2class(HIWORD(oad_index),&classno))
	{
		if(!checkRight(6,oad_index,byPrivte))
			return dar_password_failure;
		if(F_gdw698Ex_set)
		{
			if(F_gdw698Ex_set(oad_index,pApdu,&dr))
				return dar_success;
		}
		for(i=0;i<ArraySize(class_func_sets);i++)
		{
			if(class_func_sets[i].class_no == classno)
			{
				if(class_func_sets[i].func_set(oad_index,pApdu,&dr))
					return dar_success;
				return dr;
			}
		}
	}
	return dar_object_undefined;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_Apdu_Set_request_len
//	函数功能 : 获得APDU的总长度
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月16日
//	返 回 值 : uint32
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint32 get_Apdu_Set_request_len(uint8 *pAPDU)
{
uint32 dwRc=0,dwNum,i;
uint8 choice;

	choice	= pAPDU[dwRc++];
	dwRc	++;//PIID
	switch(choice)
	{
	case 1: //操作一个对象的数据类型
		dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);//OAD
		dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
		break;
	case 2: //操作若干对象的数据类型
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);//OAD
			dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
		}
		break;
	case 3: //操作若干对象然后读的数据类型
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);//OAD
			dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
			dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);//OAD
			dwRc	+= objGetDataLen(dt_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);//unsigned
		}
		break;
	}
	return dwRc;
}

uint32 SetResponse(uint8 byType,uint8 byPIID,uint8 *pTxAPDU,uint32 wTxAPDULen,uint8 *pTxBuf)
{
uint32 dwLen,dwAPDULen=0;
uint8 *pAPDU;
uint8 byLogicAddr = 0;
TSA sa={0};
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
	pAPDU[dwAPDULen++]	= SET_Response;
	pAPDU[dwAPDULen++]	= byType;
	pAPDU[dwAPDULen++]	= byPIID; //PIID
	memcpy(&pAPDU[dwAPDULen],pTxAPDU,wTxAPDULen);
	dwAPDULen	+= wTxAPDULen;
	pAPDU[dwAPDULen++]	= 0; //follow
	pAPDU[dwAPDULen++]	= 0; //无时间标签
	return Add698FrameTail(pTxBuf,(uint8)(CTRL_DIR | PRM | 3),(uint32)(dwAPDULen+dwLen-1));
}

void rx_SetRequestNormal(uint8 *pApdu,TRxAPDU *pRxApdu)
{
TCommIO *pTx=GetTx();
uint32 oad_index;
uint16 wLen=0,tx_data_len=0;
uint8 *pTxData=pApdu;
DAR ar;
uint8 byIdx=0;
OOP_EVENT_T Event698={0};

	wLen++;	//跳过PIID
	wLen	+= gdw698buf_OAD(&pApdu[wLen],&oad_index,TD12);
	if(((pRxApdu->byCtrl & BIT4) == 0)
		||(pRxApdu->byCtrl & BIT0))
		ar	= sys_set_oi_para(oad_index,pRxApdu->byPrivate,&pApdu[wLen]);
	else
		ar	= dar_timeflag_invalid;
	if((ar == dar_success)&&alm_IsEn(0x31180200)&&(oad_index != 0x40000200))
	{//生成参数变更事件
		TTime time1;
		GetTime(&time1);
		DATETIME_S_Time(&Event698.tmStart, &time1, TD21);
		DATETIME_S_Time(&Event698.tmEnd, &time1, TD21);
		Event698.data.cols.nNum = 1;
		Event698.data.cols.oad[0].value = 0x33020206;
		Event698.data.buf[byIdx++] = dt_array;
		Event698.data.buf[byIdx++] = 1;
		Event698.data.buf[byIdx++] = dt_OAD;
		byIdx += gdw698buf_OAD(&Event698.data.buf[byIdx],&oad_index,TD21);
		Event698.data.idLen[0] = byIdx;
		Event698.data.len      = byIdx;		
		WriteEvent(0,0x31180200,&Event698);
	}
	tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oad_index,TD21);
	tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= SetResponse(1,pRxApdu->byPIID,pTxData,tx_data_len,pTx->Buf);
}

void rx_SetRequestNormalList(uint8 *pApdu,TRxAPDU *pRxApdu)
{
TCommIO *pTx=GetTx();
uint32 oad_index;
uint32 wLen=0,tx_data_len=0,wNum,i;
uint8 wIdx=0;
uint8 *pTxData=pApdu;
DAR ar;
OOP_EVENT_T Event698={0};

	wLen++;	//跳过PIID
	wLen	+= gdw698Buf_Num(&pApdu[wLen],&wNum,TD12);
	tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&wNum,TD21);
	Event698.data.cols.nNum = 1;
	Event698.data.cols.oad[0].value = 0x33020206;
	Event698.data.buf[wIdx++] = dt_array;
	Event698.data.buf[wIdx++] = 0;
	for(i=0;i<wNum;i++)
	{
		wLen	+= gdw698buf_OAD(&pApdu[wLen],&oad_index,TD12);
		if(((pRxApdu->byCtrl & BIT4) == 0)
			||(pRxApdu->byCtrl & BIT0))
			ar	= sys_set_oi_para(oad_index,pRxApdu->byPrivate,&pApdu[wLen]);
		else
			ar	= dar_timeflag_invalid;
		if(ar == dar_success)
		{//对象列表
			if(wIdx < MAX_REVENT_NUM-6)
			{
				Event698.data.buf[1] ++;
				Event698.data.buf[wIdx++] = dt_OAD;
				wIdx	+= gdw698buf_OAD(&Event698.data.buf[wIdx],&oad_index,TD21);
			}
		}
		tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oad_index,TD21);
		tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		wLen	+= objGetDataLen((OBJ_DATA_TYPE)pApdu[wLen],&pApdu[wLen+1],MAX_NUM_NEST)+1;
	}
	if(alm_IsEn(0x31180200))
	{
	    TTime time1;
		GetTime(&time1);
		DATETIME_S_Time(&Event698.tmStart, &time1, TD21);
		DATETIME_S_Time(&Event698.tmEnd, &time1, TD21);
		Event698.data.idLen[0] = wIdx;
		Event698.data.len	   = wIdx;
		WriteEvent(0,0x31180200,&Event698); //生成参数变更事件
	}
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= SetResponse(2,pRxApdu->byPIID,pTxData,tx_data_len,pTx->Buf);
}

void rx_SetThenGetRequestNormalList(uint8 *pApdu,TRxAPDU *pRxApdu)
{
TCommIO *pTx=GetTx();
uint32 oad_index;
uint32 dwOffset,dwLen=0,tx_data_len=0,dwNum,i,dwMaxTxApdu=getTxApduLen(pTx,0);
uint32 tx_data_old_len;
uint8 *pTxData;
uint8 wIdx=0,delay,wTmpIdx = 0;
DAR ar;
BOOL bNext=FALSE;
OOP_EVENT_T Event698={0};
TTime time1;

	GetTime(&time1);
	DATETIME_S_Time(&Event698.tmStart, &time1, TD21);
	DATETIME_S_Time(&Event698.tmEnd, &time1, TD21);
	Event698.data.cols.nNum = 0;
	Event698.data.cols.oad[0].value = 0x33020206;
	pTxData=gdw698_malloc(dwMaxTxApdu);
	if(NULL == pTxData)
		return;
	dwLen++;	//跳过PIID
	dwLen	+= gdw698Buf_Num(&pApdu[dwLen],&dwNum,TD12);
	tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&dwNum,TD21);

	Event698.data.buf[wIdx++] = dt_array;
	wTmpIdx = wIdx;
	Event698.data.buf[wIdx++] = 0;
	for(i=0;i<dwNum;i++)
	{
		dwLen	+= gdw698buf_OAD(&pApdu[dwLen],&oad_index,TD12);
		if(((pRxApdu->byCtrl & BIT4) == 0)
			||(pRxApdu->byCtrl & BIT0))
			ar	= sys_set_oi_para(oad_index,pRxApdu->byPrivate,&pApdu[dwLen]);
		else
			ar	= dar_timeflag_invalid;
		if(ar == dar_success)
		{//对象列表
			if(wIdx < MAX_REVENT_NUM-6)
			{
				Event698.data.buf[wTmpIdx]++;
				Event698.data.buf[wIdx++] = dt_OAD;
				wIdx	+= gdw698buf_OAD(&Event698.data.buf[wIdx],&oad_index,TD21);
			}
		}
		tx_data_old_len	= tx_data_len;
		tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oad_index,TD21);
		tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		//跳过数据长度
		dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pApdu[dwLen],&pApdu[dwLen+1],MAX_NUM_NEST)+1;	//DATA

		dwLen	+= gdw698buf_OAD(&pApdu[dwLen],&oad_index,TD12);
		dwLen	+= gdw698Buf_unsigned(&pApdu[dwLen],&delay,TD12);
		tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oad_index,TD21);
		dwOffset	= dwMaxTxApdu-dwLen;
		ar = sys_get_oad_data(oad_index,pRxApdu->byPrivate,0,&pTxData[tx_data_len+1],&dwOffset,&bNext);
		if(ar == dar_success)
		{
			pTxData[tx_data_len++]	= 1;
			tx_data_len	+= dwOffset;
		}
		else
		{
			pTxData[tx_data_len++]	= 0;
			tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		}
		if(tx_data_len >= dwMaxTxApdu)
		{//防止超
			tx_data_len	= tx_data_old_len;
		}
	}
	Event698.data.idLen[0] = wIdx;
	Event698.data.len      = wIdx;
	if(alm_IsEn(0x31180200))
		WriteEvent(0,0x31180200,&Event698); //生成参数变更事件
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= SetResponse(3,pRxApdu->byPIID,pTxData,tx_data_len,pTx->Buf);
	gdw698_free(pTxData);
}

void rx_Set_request(TRxAPDU *pRxApdu)
{
uint8 *pBuf=(uint8*)pRxApdu->hMem;

	pRxApdu->byPIID	= pBuf[2];
	switch(pBuf[1])
	{
	case 1: rx_SetRequestNormal(&pBuf[2],pRxApdu);			break;
	case 2: rx_SetRequestNormalList(&pBuf[2],pRxApdu);		break;
	case 3: rx_SetThenGetRequestNormalList(&pBuf[2],pRxApdu);break;
	default:
		break;
	}
}

