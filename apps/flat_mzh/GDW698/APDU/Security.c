#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "../SGDW698/SGDW698.h"

///////////////////////////////////////////////////////////////
//	函 数 名 : get_C_Apdu_Security_len
//	函数功能 : 获得APDU的总长度
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月16日
//	返 回 值 : uint32
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint32 get_C_Apdu_Security_len(uint8 *pAPDU)
{
uint32 dwRc=1,dwNum,i;

	switch(pAPDU[0])
	{
	case 0: //明文应用数据单元   [0]  octet-string，
		dwRc	+= objGetDataLen(dt_octet_str,&pAPDU[dwRc],MAX_NUM_NEST);//OMD
		switch(pAPDU[dwRc])
		{
		case 0:
			dwRc	++;
			dwRc	+= objGetDataLen(dt_SID_MAC,&pAPDU[dwRc],MAX_NUM_NEST);//OMD
			break;
		case 1:
			dwRc	++;
			dwRc	+= objGetDataLen(dt_Rand,&pAPDU[dwRc],MAX_NUM_NEST);//OMD
			break;
		case 2:
			dwRc	++;
			dwRc	+= objGetDataLen(dt_Rand,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_MAC,&pAPDU[dwRc],MAX_NUM_NEST);
		case 3:
			dwRc	++;
			dwRc	+= objGetDataLen(dt_ESAM_SID,&pAPDU[dwRc],MAX_NUM_NEST);
			break;
		}
		dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
		break;
	case 1: //密文应用数据单元   [1]  octet-string
		dwRc	++;//PIID
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);		
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_OMD,&pAPDU[dwRc],MAX_NUM_NEST);//OAD
			dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;	//DATA
		}
		break;
	}
	return dwRc;
}

BOOL rq_Security(TRxAPDU *pRxApdu)
{
uint8 *pBuf=(uint8*)pRxApdu->hMem;
uint8 *pSafeBuf;
uint8 byReqType=pBuf[1],safetype=0;
uint32 dwOffset=2,dwCmdLen,dwOffset2,dwTmp,i,dwMacLen,dwTmp2,dwOldDataLen,dwOffset3=0,dwRadLen=0;
uint32 dwRc=0;
BOOL bRc=FALSE;
	
	//应用数据单元octet-string
	dwOffset		+= gdw698Buf_Num(&pBuf[dwOffset],&dwOldDataLen,TD12);	
	pSafeBuf	= &pBuf[dwOffset];
	dwOffset		+= dwOldDataLen;
	safetype	= pBuf[dwOffset];
	if(byReqType == 1)
		pRxApdu->byPrivate = eSECRET_TEXT; 
	else
		pRxApdu->byPrivate = eSECURITY_RN;  
	switch(safetype)
	{
	case 0: //SID_MAC
		if(byReqType == 0)
			pRxApdu->byPrivate = eEXPRESS_MAC;
		else
			pRxApdu->byPrivate = eSECRET_MAC;
	case 3: //SID
		//SID 标识      double-long-unsigned，+  附加数据   octet-string
		dwOffset++;
		dwOffset2= dwOffset;//cmd 区&pBuf[dwOffset2]
		dwTmp2	= objGetDataLen(dt_double_long_unsigned,&pBuf[dwOffset],MAX_NUM_NEST);
		dwOffset	+= dwTmp2;
		dwTmp	= gdw698Buf_Num(&pBuf[dwOffset],&dwCmdLen,TD12);	
		dwOffset3	= dwOffset+dwCmdLen+dwTmp;
		for(i=0;i<dwCmdLen;i++)
			pBuf[dwOffset+i]	= pBuf[dwOffset+i+dwTmp];
		//移动整合cmd区
		if(safetype == 0)
		{
			dwOffset3	+= gdw698Buf_Num(&pBuf[dwOffset3],&dwMacLen,TD12);						
		}	
		else
			dwMacLen	= 0;
		dwRc	= TESAM_MACVerify(&pBuf[dwOffset2],(uint16)(dwCmdLen+dwTmp2),pSafeBuf,(uint16)dwOldDataLen,&pBuf[dwOffset3],(uint16)dwMacLen,pRxApdu->hMem);				
		if(dwRc)
		{
			bRc	= TRUE;			
			pRxApdu->dwApduWptr	= dwRc;							
		}		
		break;
	case 1: //随机数          [1]  RN，
		dwOffset++;
		dwOffset2 = dwOffset;				
		dwOffset	+= gdw698Buf_Num(&pBuf[dwOffset2],&dwRadLen,TD12);
		pRxApdu->byPrivate = eEXPRESS_RN_MAC;
		memcpy(pRxApdu->abyRound,&pBuf[dwOffset],min(dwRadLen,32));
		dwOffset += dwRadLen;
		for(i=0;i<dwOldDataLen;i++)
			pBuf[i]	= pSafeBuf[i];
		pRxApdu->dwApduWptr	= dwOldDataLen;
		bRc = TRUE;
		break;
	case 2: //随机数+数据MAC  [2]  RN_MAC，
		//对终端来说，此条不存在
		break;
	}
	return bRc;
}

void rs_Security(uint8 byChoice,uint8 byPrivate,uint8 *pRand,uint8 *pdata,uint16 wDataLen)
{
uint32 dwAPDULen=0,dwTmp=0;
uint8 byCtrl=(uint8)(CTRL_DIR | PRM | 3);
uint8 *pBuf;
uint8 byLogicAddr = get_logic_addr();	

	switch(byChoice)
	{
	case 0:
	case 1://
		pBuf	= gdw698_malloc(wDataLen+100);
		if(pBuf != NULL)
		{
			pBuf[dwAPDULen++]	= Security_Response;	
			if (byPrivate==eEXPRESS_RN_MAC ) //自己算MAC
				dwTmp = TESAM_GetStationcMAC(pRand,pdata,wDataLen); 
			else if( byPrivate==eSECRET_TEXT )
				dwTmp = TESAM_GetRtuMAC(3,pdata,wDataLen); 
			else
				dwTmp = TESAM_GetRtuMAC(byPrivate,pdata,wDataLen);
			if(dwTmp > 4)
			{	
				dwTmp	-= 4;//-mac
				pBuf[dwAPDULen++]	= byChoice;	
				dwAPDULen	+= gdw698Buf_Num(&pBuf[dwAPDULen],&dwTmp,TD21);		
				memcpy(&pBuf[dwAPDULen],pdata,dwTmp);
				dwAPDULen	+= dwTmp;
				//数据验证信息  CHOICE   OPTIONAL
				pBuf[dwAPDULen++]	= 1;	
				//数据MAC         [0]  MAC
				pBuf[dwAPDULen++]	= 0;	
				pBuf[dwAPDULen++]	= 4;	//MAC长度
				memcpy(&pBuf[dwAPDULen],&pdata[dwTmp],4);
				dwAPDULen	+= 4;		
			}
			else
			{
				pBuf[dwAPDULen++]	= 2;	
				pBuf[dwAPDULen++]	= dar_esam_failure;
			}			
			MakeServerFrame(byCtrl,byLogicAddr,pBuf,dwAPDULen);
			gdw698_free(pBuf);
		}
		break;
	case 2: //异常错误
		{
			uint8 Buf[5]={0};
			Buf[dwAPDULen++]	= Security_Response;
			Buf[dwAPDULen++]	= 2;
			dwAPDULen	+= gdw698buf_DAR(&Buf[dwAPDULen],(DAR*)pdata,TD21);
			Buf[dwAPDULen++]	= 0;
			MakeServerFrame(byCtrl,byLogicAddr,Buf,dwAPDULen);
		}
		break;
	}
}
