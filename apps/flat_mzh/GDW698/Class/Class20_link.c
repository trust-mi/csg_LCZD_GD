///////////////////////////////////////////////////////////////
//	文 件 名 :Class20_link.c
//	文件功能 :7.3.20　应用连接接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月17日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"
extern uint8 get_client_addr(void);
uint16 Class20_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://1．逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2:
		pData[wLen++]	= dt_array;
		pData[wLen++]	= 0;
		break;
	case 3:
		{
			uint16 i,Tmp[]={0x115,1024,1024,2048};
			uint32 dwTmp=0,dwTmp2;
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 7;
			for(i=0;i<4;i++)
			{
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&Tmp[i],TD21);
			}
			pData[wLen++]	= dt_bit_string;
			dwTmp2	= 64;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwTmp2,TD21);	
			memset(&pData[wLen],0xFF,8);
			wLen	+=8;
			pData[wLen++]	= dt_bit_string;
			dwTmp2	= 128;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwTmp2,TD21);
			memset(&pData[wLen],0xFF,16);
			wLen	+= 16;
			pData[wLen++]	= dt_double_long_unsigned;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&dwTmp,TD21);
		}
		break;
	case 4:
		pData[wLen++]	= dt_unsigned;
		pData[wLen++]	= get_client_addr();
		break;
	case 5:
		{			
			pData[wLen++]	= dt_enum;
			DB_Read_Normal(0,oadd,&pData[wLen],1);
			wLen++;			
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

BOOL Class20_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint16 wLen=0;

	*rc	= dar_type_unmatched;
	if((LHBYTE(oadd) == 0) 
		&& ((LHBYTE(oadd) > 5))
		)	
		*rc	= dar_object_class_inconsistent;
	else if(LHBYTE(oadd) == 5)
	{//连接认证机制		
		if(pData[wLen++] != dt_enum)
			return FALSE;
		if(pData[wLen] > 3)
			return FALSE;
		DB_Write_Normal(0,oadd,&pData[wLen],1);		
		*rc	= dar_success;
		return TRUE;
	}
	else
		*rc	= dar_read_write_denied;
	return FALSE;
}

