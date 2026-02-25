///////////////////////////////////////////////////////////////
//	文 件 名 :Class21_esam.c
//	文件功能 :7.3.21　ESAM接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月18日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "Esam.h"
#include "gy.h"
uint16 Class21_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;
uint32 dwTmp;

	*bNext	= FALSE;
	//在Get_request.c已预留了最大4096,但考虑其他OAD分包,dwMaxBufLen比较小
	if(dwMaxBufLen<2048) 
		dwMaxBufLen = 2048;
	switch(LHBYTE(oadd))
	{
	case 1://1．逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2://ESAM序列号
	case 3:
	case 4:
	case 9:
	case 10:
	case 11:
	case 12:			
		dwTmp	= TESAM_CardInfo(LHBYTE(oadd),dwMaxBufLen-50,&pData[wLen+5]);
		if(dwTmp)
		{
			uint16 wOffset=(uint16)(wLen+5),wI;
			pData[wLen++]	= dt_octet_str;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwTmp,TD21);
			for(wI=0;wI<dwTmp;wI++)
				pData[wLen++]	= pData[wOffset++];
		}		
		break;
	case 5:
	case 6:
	case 14:
	case 15:
		dwTmp	= TESAM_CardInfo(LHBYTE(oadd),16,&pData[wLen+1]);
		if(dwTmp == 4)
		{
			pData[wLen++]	= dt_double_long_unsigned;
			wLen	+= (uint16)dwTmp;
		}
		break;
	case 7:
		dwTmp = TESAM_CardInfo(LHBYTE(oadd),16,&pData[wLen]);
		if(dwTmp == 12)
		{
			uint8 Tmp[12] ={0};
			memcpy(Tmp,&pData[wLen],dwTmp);
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 3;
			pData[wLen++]	= dt_double_long_unsigned;
			memcpy(&pData[wLen],Tmp,4);
			wLen	+= 4;
			pData[wLen++]	= dt_double_long_unsigned;
			memcpy(&pData[wLen],&Tmp[4],4);
			wLen	+= 4;
			pData[wLen++]	= dt_double_long_unsigned;
			memcpy(&pData[wLen],&Tmp[8],4);
			wLen	+= 4;
		}				
		break;
	case 8:
		dwTmp = TESAM_CardInfo(LHBYTE(oadd),16,&pData[wLen]);
		if(dwTmp == 2)
		{
			uint8 Tmp[10];
			memcpy(Tmp,&pData[wLen],dwTmp);
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 2;
			pData[wLen++]	= dt_octet_str;
			pData[wLen++]	= 1;
			pData[wLen++]	= Tmp[0];
			pData[wLen++]	= dt_octet_str;//dt_octet_str;
			pData[wLen++]	= 1;
			pData[wLen++]	= Tmp[1];
		}		
		break;
	}
	if(wLen && LLBYTE(oadd))
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

BOOL Class21_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
	*rc	= dar_read_write_denied;
	return FALSE;
}

BOOL Class21_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
	if(NULL != poutLen)
		*poutLen	= 0;
	switch(LHBYTE(oadd))
	{
	case 7: //密钥更新
		{
			uint8 *pDataBuf,*pCmdBuf,*pMacBuf,aMacData[16],aCmdData[30];
			uint16 offset=0,wCmdLen=0,byMacLen;
			uint32 wLen = 0;

			if((pData[offset] != dt_structure)||(pData[offset+1] != 2))
				return FALSE;
			offset	+= 2;
			if(pData[offset++] != dt_octet_str)
				return FALSE;
			offset	+= (uint16)gdw698Buf_Num(&pData[offset],&wLen,TD12);
			pDataBuf= &pData[offset];
			offset	+= (uint16)wLen;
			if(pData[offset++] != dt_SID_MAC)
				return FALSE;
			pCmdBuf	= &pData[offset];
			wCmdLen = pCmdBuf[4]; //cmd 头长度
			if(wCmdLen>28)
				wCmdLen=28;
			if(wCmdLen > 0)
			{
				memcpy(aCmdData,pCmdBuf,4);
				memcpy(&aCmdData[4],&pCmdBuf[5],wCmdLen);
			}
			pMacBuf = pCmdBuf+(wCmdLen+4+1);
			byMacLen = pMacBuf[0]; //mac长度
			if(byMacLen>9)
				byMacLen = 9;
			if(byMacLen>0)
				memcpy(aMacData,&pMacBuf[1],byMacLen);
			if( TESAM_Update(aCmdData,(uint16)(wCmdLen+4),pDataBuf,(uint16)wLen,aMacData,byMacLen) == 0)
				return TRUE;
			return FALSE;
		}
		break;
	case 8: //证书更新
	case 9: //参数设置
		{
			uint8 *pDataBuf,*pSSID;
			uint8 aCmdData[50];
			uint16 wCmdLen,offset=0;
			uint32 wDataLen = 0; 

			if((pData[offset] != dt_structure)||(pData[offset+1] != 2))
				return FALSE;
			offset	+= 2;
			if(pData[offset++] != dt_octet_str)
				return FALSE;
			offset	+= (uint16)gdw698Buf_Num(&pData[offset],&wDataLen,TD12);
			pDataBuf= &pData[offset];
			offset	+= (uint16)wDataLen;
			if(pData[offset++] != dt_ESAM_SID)
				return FALSE;
			pSSID	= &pData[offset];
			wCmdLen = pSSID[4]; //cmd 头长度
			if(wCmdLen>28)
				wCmdLen=28;
			if(wCmdLen > 0)
			{
				memcpy(aCmdData,pSSID,4);
				memcpy(&aCmdData[4],&pSSID[5],wCmdLen);
			}
			if( TESAM_Update(aCmdData,(uint16)(wCmdLen+4),pDataBuf,(uint16)wDataLen,NULL,0)==0 )
				return TRUE;
			return FALSE;
		}
		break;
	default:
		return FALSE;
	}
	return FALSE;
}
