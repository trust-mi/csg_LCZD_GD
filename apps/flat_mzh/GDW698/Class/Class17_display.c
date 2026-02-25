///////////////////////////////////////////////////////////////
//	文 件 名 :Class17_display.c
//	文件功能 :7.3.17　显示接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月17日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :当前只用显示时间控制巡显
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"

uint16 Class17_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://1．逻辑名
		pData[wLen++]	= dt_octet_str;
		pData[wLen++]	= 2;
		wLen	+= gdw698buf_WORD(&pData[wLen],&oi,TD21);
		break;
	case 3:
		{		
			uint16 wSecs=0;			
			DB_Read_Normal(0,oadd&0xFFFFFF00,&wSecs,2);
			pData[wLen++] = dt_long_unsigned;					
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wSecs,TD21);			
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

BOOL Class17_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint16 wLen=0;

	*rc	= dar_object_unavailable;
	if(LLBYTE(oadd) && (LHBYTE(oadd) != 2))
		return FALSE;	
	switch(LHBYTE(oadd))
	{
	case 1:
		break;
	case 2:		
	case 4:
		*rc	= dar_read_write_denied;
		return FALSE;
	case 3://显示时间
		{			
			uint16 wSecs;
			*rc	= dar_type_unmatched;
			if(pData[wLen++] != dt_long_unsigned)
				return FALSE;
			gdw698Buf_long_unsigned(&pData[wLen],&wSecs,TD12);
			DB_Write_Normal(0,oadd&0xFFFFFF00,&wSecs,2);			
		}
		break;
	default:		
		return FALSE;
	}
	return TRUE;
}

