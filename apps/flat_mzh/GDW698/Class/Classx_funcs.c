#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"
//ok
uint16 Classx_1_get(uint16 oi,uint8 *pData)
{
uint16 wLen=0;

	pData[wLen++]	= dt_octet_str;
	pData[wLen++]	= 2;
	wLen	+= gdw698buf_WORD(&pData[wLen],&oi,TD21);
	return wLen;
}

BOOL Class_x_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
	if((LHBYTE(oadd) == 0) 
		&& ((LHBYTE(oadd) > 3))
		)	
		*rc	= dar_object_class_inconsistent;
	else
		*rc	= dar_read_write_denied;
	return FALSE;
}

BOOL Class_x_action(uint32 oadd,uint8 *pData)
{
	if((LHBYTE(oadd) == 0) 
		&& ((LHBYTE(oadd) > 2))
		)	
		return FALSE;
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : set_X_data_of_buf
//	函数功能 : 更新一个结构或数组的第x个元素
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2017年8月11日
//	返 回 值 : BOOL
//	参数说明 : uint8 *pInbuf,
//				uint8 byoffset,
//				uint8 *poutbuf
///////////////////////////////////////////////////////////////
BOOL set_X_data_of_buf(uint8 *pInbuf,uint8 byoffset,uint8 *poutbuf)
{
uint32 num,Length=0,i,tmp,j,total,tmp2;
uint32 len=objGetDataLen((OBJ_DATA_TYPE)pInbuf[0],&pInbuf[1],MAX_NUM_NEST)+1;
BOOL bRc=FALSE;	

	if((byoffset == 0)
		||((poutbuf[0] != dt_structure) && (poutbuf[0] != dt_array)))
		return FALSE;
	total=objGetDataLen((OBJ_DATA_TYPE)poutbuf[0],&poutbuf[1],MAX_NUM_NEST)+1;
	Length++;
	Length	+= gdw698Buf_Num(&poutbuf[Length],&num,TD12);
	for(i=0;i<num;i++)
	{
		if((uint32)(byoffset-1) == i)
		{
			tmp	= objGetDataLen((OBJ_DATA_TYPE)poutbuf[Length],&poutbuf[Length+1],MAX_NUM_NEST)+1;
			if(tmp == len)	
				memcpy(&poutbuf[Length],pInbuf,len);
			else if(tmp > len)
			{//后面数据需前移
				tmp2	= Length+tmp;
				memcpy(&poutbuf[Length],pInbuf,len);
				Length	+= len;
				for(j=tmp2;j<total;j++)
					poutbuf[Length++]	= poutbuf[j];
			}
			else
			{//后面数据需后移
				tmp2	= Length+tmp;																
				for(j=0;j<(total-tmp2);j++)
					poutbuf[total+len-tmp-1-j]	= poutbuf[total-1-j];
				memcpy(&poutbuf[Length],pInbuf,len);
			}
			bRc	= TRUE;
			break;
		}
		else
			Length	+= objGetDataLen((OBJ_DATA_TYPE)poutbuf[Length],&poutbuf[Length+1],MAX_NUM_NEST)+1;
	}	
	if((bRc == FALSE) 
		&& (num == (uint32)(byoffset-1)) 
		&& (pInbuf[0] == dt_array)
		&& (poutbuf[0] == dt_array))
	{
		memcpy(&poutbuf[total],pInbuf,len);
		total	+= len;
		num++;
		gdw698Buf_Num(&poutbuf[1],&num,TD21);
		bRc = TRUE;
	}
	return bRc;
}

void initMSFlag(OOP_MSC_T *ms, uint8 *pFlags,uint8 flagCI)
{
uint16 wI;
OOP_METER_T meterCfg;

	if(NULL == pFlags)
		return;
	memset(pFlags,0,(MAX_MP_NUM+7)/8);
	for(wI=1;wI<=MAX_MP_NUM;wI++)
	{
		if(!MP_IsValid(wI))
			continue;
		if(!GetMP698Para(wI,&meterCfg))
			continue;
		if(flagCI)
		{//安徽用
			if(flagCI != 1 &&  meterCfg.basic.protocol==3 )
				continue;
			if(flagCI != 2 &&  meterCfg.basic.protocol==8 )
				continue;
			if(flagCI == 2 &&  meterCfg.basic.protocol!=8 )
				continue;
		}		
		if(NULL != ms)
		{
			if(AddrIsInMSP(&meterCfg.basic.tsa,(MSP *)ms))
				pFlags[wI>>3]	|= (1<<(wI%8));		
		}
		else
			pFlags[wI>>3]	|= (1<<(wI%8));		
	}			
}
