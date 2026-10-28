#include "__def.h"
#include "usrtime.h"
#include "usrfunc.h"
#include <stdio.h>
#include <string.h>
#include "gdw698base.h"
#include "usrdos.h"
#define ADDR_BITS		0x0F	//地址掩码
TGdw698Cfg Gdw698Cfg={
	OOP_FULL_RATES,32,2,2
};

static const TDATATYPE_LEN data_type_Len[]={
	{dt_null,				0},
	{dt_array,				INVALID_LEN},
	{dt_structure,			INVALID_LEN},
	{dt_boolean,			1},
	{dt_bit_string,			INVALID_LEN},
	{dt_double_long,		4},
	{dt_double_long_unsigned,4},
	{dt_octet_str,			INVALID_LEN},
	{dt_visible_string,		INVALID_LEN},
	{dt_UTF8_string,		INVALID_LEN},
	{dt_bcd,			 	1},
	{dt_Integer,			1},
	{dt_long,				2},
	{dt_unsigned,			1},
	{dt_long_unsigned,	 	2},
	{dt_long64,		     	8},
	{dt_long64_unsigned, 	8},
	{dt_enum,		     	1},
	{dt_float32,		 	4},
	{dt_float64,		 	8},
	{dt_date_time,			10},
	{dt_date,			 	5},
	{dt_time,			 	3},
	{dt_datetime_s,		 	7},
	{dt_OI,				 	2},
	{dt_OAD,			 	4},
	{dt_OMD,		 	 	4},
	{dt_TI,				 	3},
	{dt_TSA,			 	INVALID_LEN},
	{dt_MAC,			 	INVALID_LEN},
	{dt_Rand,				INVALID_LEN},
	{dt_Region,				INVALID_LEN},
	{dt_Scaler_Unit,		2},
	{dt_RSD,				INVALID_LEN},
	{dt_ROAD,				INVALID_LEN},
	{dt_CSD,				INVALID_LEN},
	{dt_MS,					INVALID_LEN},
	{dt_RCSD,				INVALID_LEN},
	{dt_ESAM_SID,			INVALID_LEN},
	{dt_SID_MAC,			INVALID_LEN},
	{dt_COMDCB,				5},
	{dt_PIID,				1}, //PIID数据类型
	{dt_PIID_ACD,			1},
	{dt_DAR,				1},
	{dt_FN,					1}
};

HPARA gdw698_malloc(uint32 dwSize)
{
uint32 dwRealSize=((dwSize+1023)/1024)*1024;

	return MemAlloc(dwRealSize);
}

void gdw698_free(HPARA hMem)
{
	MemFree(hMem);
}

///////////////////////////////////////////////////////////////
//	类    名 : (WORDoi,uint8*pbyclass)
//	基    类 :
//	描    述 : 根据OI找到对应的基类号
//	功    能 :
//	历史记录 :
//	使用说明 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年8月13日
//	备    注 :
///////////////////////////////////////////////////////////////
BOOL oi2class(uint16 oi,uint8 *pbyclass)
{
uint8 classno=(uint8)((HIBYTE(oi)>>4)&0x0F);

	switch(classno)
	{
	case 0: //电量类
		if(((HIBYTE(oi)&0x0F) > 5)
			||(((oi&0xF0)>>4) > 0x0A)||(((HIBYTE(oi)&0x0F) >= 3)&&(oi&0xF0))
			||((oi&0x0F) > 3))
			break;
		*pbyclass	= 1;
		return TRUE;
	case 1://需量类
		if(((HIBYTE(oi)&0x0F) > 1)
			||(((oi&0xF0)>>4) > 0x0A)||((oi&0x0F) > 3))
			break;
		*pbyclass	= 2;
		return TRUE;
	case 2://变量类
		if(((oi >= 0x2000) && (oi < 0x2004))
			||(oi == 0x200B)
			||(oi == 0x200C))
		{//变量类
			*pbyclass	= 3;
			return TRUE;
		}
		else if((oi >= 0x2004) && (oi <= 0x200A))
		{//功率类
			*pbyclass	= 4;
			return TRUE;
		}
		else if((oi == 0x2033) || (oi == 0x2034) || (oi == 0x200D) || (oi == 0x200E))
		{//谐波类
			*pbyclass	= 5;
			return TRUE;
		}
		else if(((oi >= 0x200F) && (oi <= 0x2014))
			||((oi >= 0x2017) && (oi <= 0x201C))
			||((oi >= 0x2026) && (oi <= 0x2060))
			||((oi >= 0x202D) && (oi <= 0x202E))
			||((oi >= 0x2031) && (oi <= 0x2032))
			||((oi >= 0x2040) && (oi <= 0x2041))
			||((oi >= 0x2131) && (oi <= 0x2133))
			||((oi >= 0x2203) && (oi <= 0x2204))
			||((oi >= 0x2500) && (oi <= 0x2506))
			||(oi == 0x2200)
			||(oi == 0x2212)
			)
		{//变量类
			*pbyclass	= 6;
			return TRUE;
		}
		else if((oi == 0x201E)
			|| (oi == 0x202A)
			|| (oi == 0x202C)
			||((oi >= 0x2020) && (oi <= 0x2025)))
		{//变量类
			*pbyclass	= 8;
			return TRUE;
		}
		else if((oi >= 0x2100) && (oi <= 0x2104))
		{//区间统计
			*pbyclass	= 14;
			return TRUE;
		}
		else if((oi >= 0x2110) && (oi <= 0x2114))
		{//平均
			*pbyclass	= 15;
			return TRUE;
		}
		else if((oi >= 0x2120) && (oi <= 0x2124))
		{//极值
			*pbyclass	= 16;
			return TRUE;
		}
		else if((oi >= 0x2140) && (oi <= 0x2141))
		{//需量类
			*pbyclass	= 2;
			return TRUE;
		}
		else if((oi >= 0x2150) & (oi <= 0x2154))
		{//合格率统计类
			*pbyclass	= 35;
			return TRUE;
		}
		else if((oi >= 0x2301) && (oi <= 0x2308))
		{//总加组类
			*pbyclass	= 23;
			return TRUE;
		}
		else if((oi >= 0x2401) && (oi <= 0x2408))
		{//脉冲计量类
			*pbyclass	= 12;
			return TRUE;
		}
		break;
	case 3:
		if(oi <= 0x3008)
		{
			*pbyclass	= 24;
			return TRUE;
		}
		else if((oi <= 0x3034) 
			|| (oi == 0x3036) || (oi == 0x303C) || (oi == 0x3050)
			||((oi >= 0x3100) && (oi <= 0x3103))
			||((oi >= 0x3104) && (oi <= 0x3145))
			||(oi==0x31A0)
			||((oi >= 0x3200) && (oi <= 0x3203))
			||((oi >= 0x3E00) && (oi <= 0x3E99))
			||((oi >= 0x3600) && (oi <= 0x3605))
			||((oi >= 0x3701) && (oi <= 0x3703))
			||(oi==0x304C) ||(oi==0x3500)
			||(oi==0x3119) ||(oi==0x3198)||(oi==0x3199)
			|| (oi==0x3E63) || (oi==0x3E64)
			)
		{
			*pbyclass	= 7;
			return TRUE;
		}
		else if(((oi >= 0x3300) && (oi <= 0x3316))
			||(oi == 0x3320))
		{
			*pbyclass	= 8;
			return TRUE;
		}
		break;
	case 4:
		if((oi <= 0x4021)
			||((oi >= 0x4024) && (oi <= 0x4026))
			||(oi == 0x4030)||(oi == 0x4202)||(oi == 0x4204)||(oi == 0x4038) ||(oi == 0x4040)||(oi == 0x4041)||(oi == 0x4048)
			||((oi >= 0x4100) && (oi <= 0x4117))
			||(oi == 0x4520)
			||(oi == 0x4401) || (oi == 0x4908)
			||(oi == 0x4E10) || (oi == 0x4E11) || (oi == 0x4E12)
			||(oi == 0x4E06) || (oi == 0x4E07)
			)
		{
			*pbyclass	= 8;
			return TRUE;
		}
		else if(oi == 0x4022)
		{
			*pbyclass	= 6;
			return TRUE;
		}
		else if((oi == 0x4300)
			||((oi >= 0x4307) && (oi <= 0x4309))
			)
		{
			*pbyclass	= 19;
			return TRUE;
		}
		else if(oi == 0x4400)
		{
			*pbyclass	= 20;
			return TRUE;
		}
		else if((oi == 0x4500)||(oi == 0x4501))
		{
			*pbyclass	= 25;
			return TRUE;
		}
		else if((oi >= 0x4510) && (oi <= 0x4517))
		{
			*pbyclass	= 26;
			return TRUE;
		}
		break;
	case 5:
		if((oi <= 0x500B) || (oi == 0x5011))
		{
			*pbyclass	= 9;
			return TRUE;
		}
		break;
	case 6:
		if((oi == 0x6000)
			|| (oi == 0x6002)
			|| (oi == 0x6014)
			|| (oi == 0x6016)
			|| (oi == 0x6018)
			|| (oi == 0x601A)
			|| (oi == 0x601C)
			|| (oi == 0x601E)
			|| (oi == 0x6020)
			|| (oi == 0x6032)
			|| (oi == 0x6034)
			)
		{
			*pbyclass	= 11;
			return TRUE;
		}
		else if((oi == 0x6001)
			|| (oi == 0x6003)
			|| (oi == 0x6004)
			|| (oi == 0x6013)
			|| (oi == 0x6015)
			|| (oi == 0x6017)
			|| (oi == 0x6019)
			|| (oi == 0x601B)
			|| (oi == 0x601D)
			|| (oi == 0x601F)
			|| (oi == 0x6033)
			|| (oi == 0x6035)
			|| (oi == 0x6040)|| (oi == 0x6041)|| (oi == 0x6042)
			)
		{
			*pbyclass	= 8;
			return TRUE;
		}
		else if((oi == 0x6012)
			)
		{
			*pbyclass	= 10;
			return TRUE;
		}
		else if((oi == 0x6051)
			)
		{
			*pbyclass	= 6;
			return TRUE;
		}
		break;
	case 7:
		if((oi == 0x7000)
			|| (oi == 0x7010)
			|| (oi == 0x7012)
			|| (oi == 0x7100)
			|| (oi == 0x7101)
			|| (oi == 0x7300)
			|| (oi == 0x7301)
			|| (oi == 0x7302)
			)
		{
			*pbyclass	= 11;
			return TRUE;
		}
		else if((oi == 0x7001)
			|| (oi == 0x7011)
			|| (oi == 0x7013)
			)
		{
			*pbyclass	= 8;
			return TRUE;
		}
		break;
	case 8:
		if(((oi >= 0x8000)&&(oi <= 0x8002))
			||((oi >= 0x8100)&&(oi <= 0x8102))
			||((oi >= 0x8109)&&(oi <= 0x8110))
			)
		{
			*pbyclass	= 8;
			return TRUE;
		}
		else if(((oi >= 0x8003)&&(oi <= 0x8004))
			)
		{
			*pbyclass	= 11;
			return TRUE;
		}
		else if(((oi >= 0x8103)&&(oi <= 0x8108))
			)
		{
			*pbyclass	= 13;
			return TRUE;
		}
		break;
	case 0x0F:
		if(((oi >= 0xF000)&&(oi <= 0xF002))
			)
		{
			*pbyclass	= 18;
			return TRUE;
		}
		else if(oi == 0xF100)
		{
			*pbyclass	= 21;
			return TRUE;
		}
		else if((oi == 0xF101)||(oi == 0xF210)||(oi == 0xF406))
		{
			*pbyclass	= 8;
			return TRUE;
		}
		else if(((oi >= 0xF200)&&(oi <= 0xF220))
			)
		{
			*pbyclass	= 22;
			return TRUE;
		}
		else if(((oi >= 0xF300)&&(oi <= 0xF301))
			)
		{
			*pbyclass	= 17;
			return TRUE;
		}
		else if(oi == 0xF400)
		{
			*pbyclass	= 8;
			return TRUE;
		}
		break;
	default:
		break;
	}
	return FALSE;
}

uint16 get_max_OAD_reponse_len(uint32 dwOAD)
{//OAD的最大响应长度
uint16 wRc=27,wRatio=(uint16)Gdw698Cfg.byMaxRatioNum;
uint8 byclass,byTmp;

	if(oi2class(HIWORD(dwOAD),&byclass))
	{
		switch(byclass)
		{
		case 1://电量
			if(LHBYTE(dwOAD) == 4)	//高精度
				byTmp	= 9;
			else
				byTmp	= 5;
			if(LLBYTE(dwOAD))
				wRc	= byTmp;
			else
				wRc	= (uint16)(byTmp*wRatio+2);
			break;
		case 2://需量
			byTmp	= 15;
			if(LLBYTE(dwOAD))
				wRc	= byTmp;
			else
				wRc	= (uint16)(byTmp*wRatio+2);
			break;
		case 3:
		case 4:
			byTmp	= 5;
			if(LLBYTE(dwOAD))
				wRc	= byTmp;
			else
				wRc	= byTmp*byclass+2;
			break;
		case 5://谐波类
			byTmp	= 3;
			if(LLBYTE(dwOAD))
				wRc	= byTmp;
			else
				wRc	= byTmp*19+2;
			break;
		}
	}
	return (wRc+5);//5代表请求的OAD长度+1个0x00
}

uint32 gdw698Buf_Num(uint8 *pBuf,uint32 *pdw,TRANS_DIR td)
{
uint32 tmp=1;
uint32 Num;
uint8 *pTmp = (uint8*)pdw;

	switch(td)
	{
	case TD12:
		pTmp[0] = 0;
		pTmp[1] = 0;
		pTmp[2] = 0;
		pTmp[3] = 0;
		if(pBuf[0] & 0x80)
		{
			Num	= (pBuf[0] & 0x7f);
			if(Num == 1)
			{
				pTmp[1]  = 0;
				pTmp[0]  = pBuf[1];
				tmp	++;
			}
			else if(Num == 2)
			{
				pTmp[1] = pBuf[1];
				pTmp[0] = pBuf[2];
				tmp	+= 2;
			}
			else if(Num == 3)
			{
				pTmp[2] = pBuf[1];
				pTmp[1] = pBuf[2];
				pTmp[0] = pBuf[3];
				tmp	+= 3;
			}
			else if(Num == 4)
			{
				pTmp[3] = pBuf[1];
				pTmp[2] = pBuf[2];
				pTmp[1] = pBuf[3];
				pTmp[0] = pBuf[4];
				tmp	+= 4;
			}
		}
		else
		{
			pTmp[1] = 0;
			pTmp[0] = pBuf[0];
		}
		break;
	case TD21:
		if(((uint32)((pTmp[3]<<24) | (pTmp[2]<<16) | (pTmp[1]<<8) | pTmp[0]) < 0x80))
			pBuf[0] = pTmp[0];
		else if((uint32)((pTmp[3]<<24) | (pTmp[2]<<16) | (pTmp[1]<<8) | pTmp[0]) < 0x100)
		{
			pBuf[0] = 0x81;
			pBuf[1] = pTmp[0];
			tmp++;
		}
		else if((uint32)((pTmp[3]<<24) | (pTmp[2]<<16) | (pTmp[1]<<8) | pTmp[0]) < 0xFFFF)
		{
			pBuf[0] = 0x82;
			pBuf[1] = pTmp[1];
			pBuf[2] = pTmp[0];
			tmp	+= 2;
		}
		else if((uint32)((pTmp[3]<<24) | (pTmp[2]<<16) | (pTmp[1]<<8) | pTmp[0]) < 0xFFFFFFFF)
		{
			pBuf[0] = 0x83;
			pBuf[1] = pTmp[2];
			pBuf[2] = pTmp[1];
			pBuf[3] = pTmp[0];
			tmp	+= 3;
		}
		else
		{
			pBuf[0] = 0x84;
			pBuf[1] = pTmp[3];
			pBuf[2] = pTmp[2];
			pBuf[3] = pTmp[1];
			pBuf[4] = pTmp[0];
			tmp	+= 4;
		}
		break;
	}
	return tmp;
}

static uint32 _getOBJ_MSLen(uint8 *pBuf,uint8 byMax)
{//获得电表集合的长度
uint32 Len=1,i;
uint32 DataNum=0;

	if((pBuf[0] >= 2) && (pBuf[0]<9))
		Len	+= gdw698Buf_Num(&pBuf[Len],&DataNum,TD12);
	switch(pBuf[0])
	{
	default:	break;
	case 2: //一组用户类型
		Len	+= DataNum;
		break;
	case 3: //一组用户地址
		for(i=0;i<DataNum;i++)
			Len += objGetDataLen(dt_TSA,&pBuf[Len],byMax);
		break;
	case 4: //一组配置序号--指定的若干电能表配置序号的那些电能表
		Len	+= DataNum*sizeof(uint16);
		break;
	case 5: //一组用户类型区间
	case 6: //一组用户地址区间
	case 7: //一组用户序号区间
		for(i=0;i<DataNum;i++)
			Len	+= objGetDataLen(dt_Region,&pBuf[Len],byMax);
		break;
	case 8:// 一组设备类型--指定的若干设备类型的表计 SEQUENCE OF long-unsigned
		Len += DataNum*sizeof(uint16); 
		break;
	case 9:// 特定逻辑设备--所有表计的特定逻辑设备 unsigned
		Len += DataNum;
		break;
	}
	return Len;
}

static uint32 _getOBJ_RSDLen(uint8 *pData,uint8 byMax)
{//获得记录选择描述符RSD的数据长度
uint8 byChioce=pData[0];
uint32 dwLen=1;
uint32 DataNum,j;

	switch(byChioce)
	{
	case 1: //对象属性描述符  OAD +  数值            Data
		dwLen	+= objGetDataLen(dt_OAD,&pData[dwLen],byMax);
		dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],byMax)+1;
		break;
	case 2: //对象属性描述符 OAD，起始值 Data，结束值 Data，数据间隔 Data
		dwLen	+= objGetDataLen(dt_OAD,&pData[dwLen],byMax);
		dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],byMax)+1;
		dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],byMax)+1;
		dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],byMax)+1;
		break;
	case 3:
		dwLen	+= gdw698Buf_Num(&pData[dwLen],&DataNum,TD12);
		for(j=0;j<DataNum;j++)
		{
			dwLen	+= objGetDataLen(dt_OAD,&pData[dwLen],byMax);
			dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],byMax)+1;
			dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],byMax)+1;
			dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],byMax)+1;
		}
		break;
	case 4:
	case 5:
		dwLen	+= objGetDataLen(dt_datetime_s,&pData[dwLen],byMax);
		dwLen	+= _getOBJ_MSLen(&pData[dwLen],byMax);
		break;
	case 6:
	case 7:
	case 8:
		dwLen	+= objGetDataLen(dt_datetime_s,&pData[dwLen],byMax);
		dwLen	+= objGetDataLen(dt_datetime_s,&pData[dwLen],byMax);
		dwLen	+= objGetDataLen(dt_TI,&pData[dwLen],byMax);
		dwLen	+= _getOBJ_MSLen(&pData[dwLen],byMax);
		break;
	case 9:
		dwLen	+= objGetDataLen(dt_unsigned,&pData[dwLen],byMax);
		break;
	case 10:
		dwLen	+= objGetDataLen(dt_unsigned,&pData[dwLen],byMax);
		dwLen	+= _getOBJ_MSLen(&pData[dwLen],byMax);
		break;
	}
	return dwLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : objGetDataLen
//	函数功能 : 获得指定缓冲区数据的长度
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月20日
//	返 回 值 : uint16
//	参数说明 : OBJ_DATA_TYPE objDataType,
//				uint8 *pInBuf,
//				uint8 byMax(最大嵌套级别)
///////////////////////////////////////////////////////////////
uint32 objGetDataLen(OBJ_DATA_TYPE objDataType,uint8 *pInBuf,uint8 byMax)
{
uint8 i;
uint32 Len_Type=0;
uint32 DataNum,j;
	//保护，防止报文异常，嵌套出错
	if(byMax == 0)
		return 0;
	byMax--;
	for (i=0; i<ArraySize(data_type_Len); ++i)
	{
		if(objDataType == data_type_Len[i].objType)
		{
			if (data_type_Len[i].wLen == INVALID_LEN )
			{
				if( NULL == pInBuf )
					return 0;
				switch(objDataType)
				{
				case dt_array		: //数量 数据类型 ...
				case dt_structure	: //ok
					Len_Type	+= gdw698Buf_Num(pInBuf,&DataNum,TD12);
					for(j=0;j<DataNum;j++)
						Len_Type	+= objGetDataLen((OBJ_DATA_TYPE)pInBuf[Len_Type],&pInBuf[Len_Type+1],byMax)+1;
					break;
				case dt_bit_string	: //位串
					Len_Type	+= gdw698Buf_Num(pInBuf,&DataNum,TD12);
					Len_Type	+= (DataNum+7)/8;
					break;
				case dt_octet_str	:
				case dt_visible_string:
				case dt_UTF8_string	:
				case dt_MAC	:
				case dt_Rand:
					Len_Type	+= gdw698Buf_Num(pInBuf,&DataNum,TD12);
					Len_Type	+= DataNum;
					break;
				case dt_TSA			:
					Len_Type	+= (pInBuf[Len_Type]+1);
					break;
				case dt_Region		:
					Len_Type	+= objGetDataLen((OBJ_DATA_TYPE)pInBuf[Len_Type+1],&pInBuf[Len_Type+2],byMax)+2;
					Len_Type	+= objGetDataLen((OBJ_DATA_TYPE)pInBuf[Len_Type],&pInBuf[Len_Type+1],byMax)+1;
					break;
				case dt_ESAM_SID	:  //标识       double-long-unsigned，+  附加数据   octet-string
					Len_Type	+= objGetDataLen(dt_double_long_unsigned,&pInBuf[Len_Type],byMax);
					Len_Type	+= objGetDataLen(dt_octet_str,&pInBuf[Len_Type],byMax);
					break;
				case dt_SID_MAC		:
					Len_Type	+= objGetDataLen(dt_ESAM_SID,&pInBuf[Len_Type],byMax);
					Len_Type	+= objGetDataLen(dt_MAC,&pInBuf[Len_Type],byMax);
					break;
				case dt_RSD		:
					Len_Type	+= _getOBJ_RSDLen(&pInBuf[Len_Type],byMax);
					break;
				case dt_ROAD	:
					Len_Type	+= objGetDataLen(dt_OAD,&pInBuf[Len_Type],byMax);
					Len_Type	+= gdw698Buf_Num(&pInBuf[Len_Type],&DataNum,TD12);
					Len_Type	+= DataNum*objGetDataLen(dt_OAD,&pInBuf[Len_Type],byMax);
					break;
				case dt_CSD		: //列选择描述符CSD
					if(pInBuf[Len_Type] == 0)
						Len_Type	+= objGetDataLen(dt_OAD,&pInBuf[Len_Type+1],byMax);
					else if(pInBuf[Len_Type] == 1)
						Len_Type	+= objGetDataLen(dt_ROAD,&pInBuf[Len_Type+1],byMax);
					Len_Type++;
					break;
				case dt_MS		: //电表集合
					Len_Type	+= _getOBJ_MSLen(pInBuf,byMax);
					break;
				case dt_RCSD	:
					Len_Type	+= gdw698Buf_Num(&pInBuf[Len_Type],&DataNum,TD12);
					for(j=0;j<DataNum;j++)
						Len_Type	+= objGetDataLen(dt_CSD,&pInBuf[Len_Type],byMax);
					break;
                default://异常
                    break;
				}
			}
			else//定长数据类型
				Len_Type =  data_type_Len[i].wLen;
			break;
		}
	}
	return Len_Type;
}

void DATETIME_Time(DATETIME *pdatatime,TTime *pTime,TRANS_DIR td)
{
TTime tTime;
DATETIME dTime;

	switch(td)
	{
	case TD12:
		memcpy(&dTime,pdatatime,sizeof(DATETIME));
		tTime.wYear	= dTime.year;
		tTime.Mon	= dTime.month;
		tTime.Day	= dTime.mday;
		tTime.Hour	= dTime.hour;
		tTime.Min	= dTime.minute;
		tTime.Sec	= dTime.second;
		tTime.wMSec	= dTime.msec;
		memcpy(pTime,&tTime,sizeof(TTime));
		break;
	case TD21:
		memcpy(&tTime,pTime,sizeof(TTime));
		dTime.year	= tTime.wYear;
		dTime.month	= tTime.Mon;
		dTime.mday	= tTime.Day;
		dTime.hour	= tTime.Hour;
		dTime.minute= tTime.Min;
		dTime.second= tTime.Sec;
		dTime.msec	= tTime.wMSec;
		dTime.wday	= GetWeek(pTime);
		memcpy(pdatatime,&dTime,sizeof(DATETIME));
		break;
	}
}

void DATETIME_S_Time(DATETIME_S *pdatatime,TTime *pTime,TRANS_DIR td)
{
TTime tTime;
DATETIME_S dTime;

	switch(td)
	{
	case TD12:
		memcpy(&dTime,pdatatime,sizeof(DATETIME_S));
		tTime.wYear	= dTime.year;
		tTime.Mon	= dTime.month;
		tTime.Day	= dTime.day;
		tTime.Hour	= dTime.hour;
		tTime.Min	= dTime.minute;
		tTime.Sec	= dTime.second;
		tTime.wMSec	= 0;
		memcpy(pTime,&tTime,sizeof(TTime));
		break;
	case TD21:
		memcpy(&tTime,pTime,sizeof(TTime));
		dTime.year	= tTime.wYear;
		dTime.month	= tTime.Mon;
		dTime.day	= tTime.Day;
		dTime.hour	= tTime.Hour;
		dTime.minute= tTime.Min;
		dTime.second= tTime.Sec;
		memcpy(pdatatime,&dTime,sizeof(DATETIME_S));
		break;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : gdw698buf_TSA
//	函数功能 : 规约缓冲区和地址转换
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月20日
//	返 回 值 : uint16
//	参数说明 : uint8 *pBuf,
//				TSA *psa,
//				TRANS_DIR td
//				BOOL bAddHead
///////////////////////////////////////////////////////////////
uint16 gdw698buf_TSA(uint8 *pBuf,TSA *psa,TRANS_DIR td,BOOL bAddHead)
{
uint16 tmp=0,i,num=0;
TSA sa={0};

	switch(td)
	{
	case TD12:
		if(bAddHead)
			num	= pBuf[tmp++];
		else
			num	= (uint8)(pBuf[tmp++]&ADDR_BITS)+1;
		if(num)
		{
			if(bAddHead)
			{
			#if(VER_2022)
				sa.af	= pBuf[tmp++];
				if(sa.flag)
				{
					sa.vxd = pBuf[tmp++];
					if(num >= 2)
					{
						num = num-2;
						for(i=0;i<num;i++)
							sa.addr[i]	= pBuf[tmp++];
					}
				}
				else
				{
					sa.vxd = sa.oldvxd;
					//.printf("sa.vxd = %d !!!!!!!!! \n",sa.vxd);
					num = num-1;
					if(num >= 1)
					{
						for(i=0;i<num;i++)
							sa.addr[i]	= pBuf[tmp++];
					}
				}	
			#else
				sa.AF	= pBuf[tmp++];
				num = num-1;
				if(num >= 1)
				{
					for(i=0;i<num;i++)
						sa.addr[(num-i)-1]	= pBuf[tmp++];
				}
			#endif	
			}
			else
			{
			#if(VER_2022)
				sa.af = pBuf[tmp-1];
				if(sa.flag)
				{
					sa.vxd = pBuf[tmp++];
					if(num >= 2)
					{
						for(i=0;i<num-1;i++)
							sa.addr[i]	= pBuf[tmp++];
					}
				}
				else
				{
					sa.vxd = sa.oldvxd;
					if(num >= 1)
					{
						for(i=0;i<num;i++)
							sa.addr[i]	= pBuf[tmp++];
					}
				}
			#else
				sa.AF = pBuf[tmp-1];
				if(num >= 1)
				{
					for(i=0;i<num;i++)
						sa.addr[(num-i)-1]	= pBuf[tmp++];
				}
			#endif	
			}
		}
		memcpy(psa,&sa,sizeof(TSA));
		break;
	case TD21:
		memcpy(&sa,psa,sizeof(TSA));
		if(bAddHead)
		{
		#if(VER_2022)
			pBuf[tmp++]	= ((sa.af&ADDR_BITS)+1)+1;
			pBuf[tmp++]	= sa.af;
			if(sa.flag)
			{
				pBuf[tmp++]	= sa.vxd;
				for(i=0;i<((sa.af&ADDR_BITS));i++)
					pBuf[tmp++]	= sa.addr[i];
			}
			else
			{
				for(i=0;i<((sa.af&ADDR_BITS)+1);i++)
					pBuf[tmp++]	= sa.addr[i];
			}
		#else
			pBuf[tmp++]	= ((sa.AF&ADDR_BITS)+1)+1;
			pBuf[tmp++]	= sa.AF;
			for(i=0;i<((sa.AF&ADDR_BITS)+1);i++)
				pBuf[tmp++]	= sa.addr[(sa.AF&ADDR_BITS)-i];
		#endif		
		}
		else
		{
		#if(VER_2022)
			pBuf[tmp++]	= sa.af;
			num	= (uint8)(sa.af&ADDR_BITS)+1;
			//for(i=0;i<((sa.af&ADDR_BITS)+1);i++)
			//	pBuf[tmp++]	= sa.addr[(sa.af&ADDR_BITS)-i];
			if(sa.flag)
			{
				pBuf[tmp++] = sa.vxd;
				if(num >= 2)
				{
					for(i=0;i<num-1;i++)
						pBuf[tmp++] = sa.addr[i];
				}
			}
			else
			{
				if(num >= 1)
				{
					for(i=0;i<num;i++)
						pBuf[tmp++] = sa.addr[i];
				}
			}
		#else
			pBuf[tmp++]	= sa.AF;
			for(i=0;i<((sa.AF&ADDR_BITS)+1);i++)
				pBuf[tmp++]	= sa.addr[(sa.AF&ADDR_BITS)-i];
		#endif
		}
		break;
	}
	return tmp;
}

uint16 gdw698bufLink_TSA(uint8 *pBuf,TSA *psa,uint8 byLogic,TRANS_DIR td)
{//.链路层需要反转
uint16 tmp=0,i,num=0;

	switch(td)
	{
	case TD12:
		memset(psa,0,sizeof(TSA));
	#if(VER_2022)
		if(pBuf[0]&BIT4)
			byLogic = 1;
		else if(pBuf[0]&BIT5)
			byLogic = pBuf[1];
		else
			byLogic = 0;
		if(byLogic==0 || byLogic==1)
		{
			num	= (uint8)(pBuf[tmp++]&ADDR_BITS)+1;
			psa->vxd = byLogic;
			if(num)
			{
				psa->af = pBuf[tmp-1];
				if( num >= 1 )
				{
					for(i=0;i<num;i++)
						psa->addr[num-1-i] = pBuf[tmp++];
				}
			}
		}
		else
		{
			psa->af = pBuf[tmp++];
			psa->vxd = pBuf[tmp++];
			num	= (uint8)((psa->af&ADDR_BITS));
			if(num>=1)
			{
				for(i=0; i<num; i++)
					psa->addr[num-1-i] = pBuf[tmp++]; //倒叙
			}
			else
				printf("Link logic addr error !!!! ");
		}
	#else
		num	= (uint8)(pBuf[tmp++]&ADDR_BITS)+1;
		if(num)
		{
			psa->AF = pBuf[tmp-1];
			if( num >= 1 )
			{
				for(i=0;i<num;i++)
					psa->addr[i] = pBuf[tmp++];
			}
		}
	#endif
		break;
	case TD21:
	#if(VER_2022)
		if(byLogic==0 || byLogic==1)
		{
			if(byLogic==1)
				pBuf[tmp++]	= (psa->af|BIT4);
			else
				pBuf[tmp++]	= psa->af;
			for(i=0;i<((psa->af&ADDR_BITS)+1);i++)
				pBuf[tmp++]	= psa->addr[i];
		}
		else
		{
			pBuf[tmp++]	= ((psa->af+1)|BIT5);
			pBuf[tmp++] = byLogic;
			for(i=0; i<((psa->af&ADDR_BITS)+1); i++)
				pBuf[tmp++]	= psa->addr[i];
		}
	#else
		if(byLogic==0 || byLogic==1)
		{
			if(byLogic==1)
				pBuf[tmp++]	= (psa->AF|BIT4);
			else
				pBuf[tmp++]	= psa->AF;
			for(i=0;i<((psa->AF&ADDR_BITS)+1);i++)
				pBuf[tmp++]	= psa->addr[i];
		}
		else
		{
			pBuf[tmp++]	= ((psa->AF+1)|BIT5);
			pBuf[tmp++] = byLogic;
			for(i=0; i<((psa->AF&ADDR_BITS)+1); i++)
				pBuf[tmp++]	= psa->addr[i];
		}
	#endif
		break;
	}
	return tmp;
}

uint16 gdw698bufLink_TSA_Oct_Str(uint8 *pBuf,TSA *psa,TRANS_DIR td)
{//按16进制字符串转换链路地址格式
uint16 tmp=0,i;
uint8 num=0;
TSA sa={0};

	switch(td)
	{
	case TD12:
		num	= pBuf[tmp++];	//转换成Oct_Str个数
		if(num > 16)
			num	= 16;
		if(num)
		{
			num--;
		#if(VER_2022)
			sa.af = (uint8)num;	
		#else
			sa.AF = (uint8)num;
		#endif	
			if(num >= 1)
			{
				for(i=0;i<num;i++)
					sa.addr[i]	= pBuf[tmp++];
			}
		}
		memcpy(psa,&sa,sizeof(TSA));
		break;
	case TD21:
		memcpy(&sa,psa,sizeof(TSA));
	#if(VER_2022)
		num = (uint8)((sa.af&ADDR_BITS)+1);
		pBuf[tmp++]	= num;					//Oct_Str个数转换成AF
		for(i=0;i<min(num,16);i++)
			pBuf[tmp++]	= sa.addr[i];
	#else	
		num = (uint8)((sa.AF&ADDR_BITS)+1);
	
		pBuf[tmp++]	= num;					//Oct_Str个数转换成AF
		for(i=0;i<min(num,16);i++)
			pBuf[tmp++]	= sa.addr[(num-i)-1];
	#endif	
		break;
	}
	return tmp;
}

uint16 gdw698OCTETVAR16_TSA(OOP_OCTETVAR16_T *pBuf,TSA *psa,TRANS_DIR td)
{//按16进制字符串转换链路地址格式
uint16 tmp=0,i;
uint8 num=0,byMax=16;
	
#if(VER_2022)
	byMax	= 15;
#endif
	switch(td)
	{
	case TD12:
		num	= pBuf->nNum;	//转换成Oct_Str个数
		if(num > byMax)
			num	= byMax;
		if(num)
		{
#if(VER_2022)
			psa->af = (uint8)num-1;
#else
			psa->AF = (uint8)num-1;
#endif	
			memcpy(psa->addr,pBuf->value,num);
		}
		else
		{
#if(VER_2022)
			psa->af = 5;
#else
			psa->AF = 5;
#endif	
			memset(psa->addr,0x11,num);
		}
		break;
	case TD21:
#if(VER_2022)	
		num = (uint8)((psa->af&ADDR_BITS)+1);
#else
		num = (uint8)((psa->AF&ADDR_BITS)+1);
#endif
		pBuf->nNum	= num;					//Oct_Str个数转换成AF
		for(i=0;i<min(num,byMax);i++)
			pBuf->value[i]	= psa->addr[i];
		break;
	}
	return tmp;
}

uint16 gdw698buf_WORD(uint8 *pBuf,uint16 *pword,TRANS_DIR td)
{
uint16 wData;

	switch(td)
	{
	case TD12:
		wData	= MW(pBuf[0],pBuf[1]);
		memcpy(pword,&wData,sizeof(uint16));
		break;
	case TD21:
		memcpy(&wData,pword,sizeof(uint16));
		pBuf[0]	= HIBYTE(wData);
		pBuf[1]	= LOBYTE(wData);
		break;
	}
	return 2;
}

uint16 gdw698buf_DWORD(uint8 *pBuf,uint32 *pdword,TRANS_DIR td)
{
uint32 dwData;

	switch(td)
	{
	case TD12:
		dwData	= MDW(pBuf[0],pBuf[1],pBuf[2],pBuf[3]);
		memcpy(pdword,&dwData,sizeof(uint32));
		break;
	case TD21:
		memcpy(&dwData,pdword,sizeof(uint32));
		pBuf[0]	= HHBYTE(dwData);
		pBuf[1]	= HLBYTE(dwData);
		pBuf[2]	= LHBYTE(dwData);
		pBuf[3]	= LLBYTE(dwData);
		break;
	}
	return 4;
}

uint16 gdw698buf_float32(uint8 *pBuf,float *pfloat,TRANS_DIR td)
{
float fData;
uint8 *pData;
uint32 data;

	switch(td)
	{
	case TD12:
		data = ( MDW(pBuf[0],pBuf[1],pBuf[2],pBuf[3]) );
		fData	= *(float*)&data;
		memcpy(pfloat,&fData,sizeof(float));
		break;
	case TD21:
	       	memcpy(&fData,pfloat,sizeof(float));
		pData	= (uint8*)(&fData);
		pBuf[0]	= pData[3];
		pBuf[1]	= pData[2];
		pBuf[2]	= pData[1];
		pBuf[3]	= pData[0];
		break;
	}
	return 4;
}

uint16 gdw698buf_OAD(uint8 *pBuf,uint32 *pdword,TRANS_DIR td)
{
	return gdw698buf_DWORD(pBuf,pdword,td);
}

uint16 gdw698buf_int(uint8 *pBuf,int32 *pint,TRANS_DIR td)
{
	return gdw698buf_DWORD(pBuf,(uint32*)pint,td);
}

uint16 gdw698buf_OMD(uint8 *pBuf,OMD *pomd,TRANS_DIR td)
{
OMD tmp={0};
uint32 dwTmp;
uint16 wRc;

	if(td == TD12)
	{
		wRc	= gdw698buf_DWORD(pBuf,&dwTmp,td);
		tmp.value	= dwTmp;
		memcpy(pomd,&tmp,sizeof(OMD));
	}
	else
	{
		memcpy(&tmp,pomd,sizeof(OMD));
		dwTmp	= tmp.value;
		wRc	= gdw698buf_DWORD(pBuf,&dwTmp,td);
	}
	return wRc;
}

uint16 gdw698buf_DATE(uint8 *pBuf,Date *pdate,TRANS_DIR td)
{
uint16 tmp=0,wRc;
Date dat={0};

	switch(td)
	{
	case TD12:
		tmp	= gdw698buf_WORD(pBuf,&wRc,TD12);
		dat.year	= wRc;
		dat.month	= pBuf[tmp++];		// 月
		dat.mday	= pBuf[tmp++];		// 日
		dat.wday	= pBuf[tmp++];		// 星期
		memcpy(pdate,&dat,sizeof(Date));
		break;
	case TD21:
		memcpy(&dat,pdate,sizeof(Date));
		wRc			= dat.year;
		tmp	= gdw698buf_WORD(pBuf,&wRc,TD21);
		pBuf[tmp++]	= dat.month;		// 月
		pBuf[tmp++]	= dat.mday;			// 日
		pBuf[tmp++]	= dat.wday;			// 星期
		break;
	}
	return tmp;
}

BOOL TimeHMSIsValid(Time *pTime)
{
	if((pTime->hour > 23)
		||(pTime->minute > 59)
		||(pTime->second > 59))
		return FALSE;
	return TRUE;
}

uint16 gdw698buf_TIME(uint8 *pBuf,Time *ptime,TRANS_DIR td)
{
uint16 tmp=0;
Time tTime={0};

	switch(td)
	{
	case TD12:
		tTime.hour	= pBuf[tmp++];	// 月
		tTime.minute= pBuf[tmp++];	// 日
		tTime.second= pBuf[tmp++];	// 星期
		memcpy(ptime,&tTime,sizeof(Time));
		break;
	case TD21:
		memcpy(&tTime,ptime,sizeof(Time));
		pBuf[tmp++]	= tTime.hour;		// 月
		pBuf[tmp++]	= tTime.minute;		// 日
		pBuf[tmp++]	= tTime.second;		// 星期
		break;
	}
	return tmp;
}

uint16 gdw698buf_DATETIME(uint8 *pBuf,DATETIME *pdatatime,TRANS_DIR td)
{
uint16 tmp=0,wRc;
TTime tm;
DATETIME dtime={0};

	switch(td)
	{
	case TD12:
		tmp	= gdw698buf_WORD(pBuf,&wRc,TD12);
		dtime.year	= wRc;
		dtime.month	= pBuf[tmp++];		// 月
		dtime.mday	= pBuf[tmp++];		// 日
		dtime.wday	= pBuf[tmp++];		// 星期
		dtime.hour	= pBuf[tmp++];		// 时
		dtime.minute= pBuf[tmp++];		// 分
		dtime.second= pBuf[tmp++];		// 秒
		tmp	+= gdw698buf_WORD(&pBuf[tmp],&wRc,TD12);
		dtime.msec	= wRc;
		memcpy(pdatatime,&dtime,sizeof(DATETIME));
		break;
	case TD21:
		memcpy(&dtime,pdatatime,sizeof(DATETIME));
		wRc	= dtime.year;
		tmp	= gdw698buf_WORD(pBuf,&wRc,TD21);
		DATETIME_Time(&dtime,&tm,TD12);
		pBuf[tmp++]	= dtime.month;		// 月
		pBuf[tmp++]	= dtime.mday;		// 日
		pBuf[tmp++]	= GetWeek(&tm);		// 星期
		pBuf[tmp++]	= dtime.hour;		// 时
		pBuf[tmp++]	= dtime.minute;		// 分
		pBuf[tmp++]	= dtime.second;		// 秒
		wRc	= dtime.msec;
		tmp	+= gdw698buf_WORD(&pBuf[tmp],&wRc,TD21);
		break;
	}
	return tmp;
}

uint16 gdw698buf_DATETIME_S(uint8 *pBuf,DATETIME_S *pdatatime,TRANS_DIR td)
{
uint16 tmp=0,wRc;
DATETIME_S dtime={0};

	switch(td)
	{
	case TD12:
		tmp	= gdw698buf_WORD(pBuf,&wRc,TD12);
		dtime.year	= wRc;
		dtime.month	= pBuf[tmp++];		// 月
		dtime.day	= pBuf[tmp++];		// 日
		dtime.hour	= pBuf[tmp++];		// 时
		dtime.minute= pBuf[tmp++];		// 分
		dtime.second= pBuf[tmp++];		// 秒
		memcpy(pdatatime,&dtime,sizeof(DATETIME_S));
		break;
	case TD21:
		memcpy(&dtime,pdatatime,sizeof(DATETIME_S));
		wRc	= dtime.year;
		tmp	= gdw698buf_WORD(pBuf,&wRc,TD21);
		pBuf[tmp++]	= dtime.month;		// 月
		pBuf[tmp++]	= dtime.day;		// 日
		pBuf[tmp++]	= dtime.hour;		// 时
		pBuf[tmp++]	= dtime.minute;		// 分
		pBuf[tmp++]	= dtime.second;		// 秒
		break;
	}
	return tmp;
}

uint16 gdw698buf_TI(uint8 *pBuf,TI *pti,TRANS_DIR td)
{
uint16 tmp=0,wRc;
TI tii={0};

	switch(td)
	{
	case TD12:
		tii.unit	= pBuf[tmp++];		// 间隔单位(enum{0=秒，1=分，2=时，3=日，4=月，5=年})
		tmp	+= gdw698buf_WORD(&pBuf[tmp],&wRc,TD12);
		tii.value	= wRc;
		memcpy(pti,&tii,sizeof(TI));
		break;
	case TD21:
		memcpy(&tii,pti,sizeof(TI));
		pBuf[tmp++]	= tii.unit;		// 间隔单位(enum{0=秒，1=分，2=时，3=日，4=月，5=年})
		wRc	= tii.value;
		tmp	+= gdw698buf_WORD(&pBuf[tmp],&wRc,TD21);
		break;
	}
	return tmp;
}

uint16 gdw698Buf_long_unsigned(uint8 *pbuf,uint16 *pvalue,TRANS_DIR td)
{
	return gdw698buf_WORD(pbuf,pvalue,td);
}

uint16 gdw698Buf_Integer(uint8 *pbuf,char *pvalue,TRANS_DIR td)
{
	switch(td)
	{
	case TD12:	*pvalue	= (char)pbuf[0];	break;
	case TD21:	pbuf[0]	= (uint8)(*pvalue);	break;
	}
	return 1;
}

uint16 gdw698buf_ROAD(uint8 *pBuf,ROAD *proad,TRANS_DIR td)
{
uint32 dwTmp,Num,tmp=0,tmp2=0;
uint16 wI;
ROAD data={0};

	switch(td)
	{
	case TD12:
		tmp	+= gdw698buf_DWORD(pBuf,&dwTmp,TD12);
		data.oadMain.value  = (uint32)dwTmp;
		tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD12);
		tmp2	= tmp;
		for(wI=0;(wI<Num)&&(wI<OOP_MAX_OADS);wI++)
		{
			tmp2	+= gdw698buf_OAD(&pBuf[tmp2],&dwTmp,TD12);
			data.oadCols.oad[wI].value  = (uint32)dwTmp;
			data.oadCols.nNum++;
		}
		tmp	+= Num*sizeof(uint32);
		memcpy(proad,&data,sizeof(ROAD));
		break;
	case TD21:
		memcpy(&data,proad,sizeof(ROAD));
		dwTmp   = data.oadMain.value;
		tmp	+= gdw698buf_DWORD(pBuf,&dwTmp,TD21);
		if(data.oadCols.nNum > OOP_MAX_OADS)
			Num	= 0;
		else
			Num	= data.oadCols.nNum;
		tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD21);
		for(wI=0;(wI<Num);wI++)
		{
		    dwTmp   = data.oadCols.oad[wI].value;
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD21);
		}
		break;
	}
	return (uint16)tmp;
}

uint16 gdw698buf_CSD(uint8 *pBuf,CSD *pcsd,TRANS_DIR td)
{
uint32 dwTmp;
CSD csdd;
uint16 tmp=0;

	memset(&csdd,0,sizeof(CSD));
	switch(td)
	{
	case TD12:
		csdd.choice	= pBuf[tmp++];
		if(csdd.choice == 0)
		{
		    tmp	+= gdw698buf_DWORD(&pBuf[tmp],&dwTmp,TD12);
		    csdd.oad.value  = (uint32)dwTmp;
		}
		else if(csdd.choice == 1)
			tmp	+= gdw698buf_ROAD(&pBuf[tmp],&csdd.road,TD12);
		memcpy(pcsd,&csdd,sizeof(CSD));
		break;
	case TD21:
		memcpy(&csdd,pcsd,sizeof(CSD));
		pBuf[tmp++]	= csdd.choice;
		if(csdd.choice == 0)
		{
		    dwTmp   = csdd.oad.value;
            tmp	+= gdw698buf_DWORD(&pBuf[tmp],&dwTmp,TD21);
		}
		else if(csdd.choice == 1)
			tmp	+= gdw698buf_ROAD(&pBuf[tmp],&csdd.road,TD21);
		break;
	}
	return tmp;
}

uint16 gdw698buf_ComDCB(uint8 *pBuf,ComDCB *pcomdcb,TRANS_DIR td)
{
ComDCB dbcom={0};
uint16 tmp=0;

	switch(td)
	{
	case TD12:
		dbcom.baud		= pBuf[tmp++];
		dbcom.parity	= pBuf[tmp++];
		dbcom.databits	= pBuf[tmp++];
		dbcom.stopbits	= pBuf[tmp++];
		dbcom.flowctrl	= pBuf[tmp++];
		memcpy(pcomdcb,&dbcom,sizeof(ComDCB));
		break;
	case TD21:
		memcpy(&dbcom,pcomdcb,sizeof(ComDCB));
		pBuf[tmp++]	= dbcom.baud;
		pBuf[tmp++]	= dbcom.parity;
		pBuf[tmp++]	= dbcom.databits;
		pBuf[tmp++]	= dbcom.stopbits;
		pBuf[tmp++]	= dbcom.flowctrl;
		break;
	}
	return tmp;
}

uint16 gdw698Buf_Variant(uint8 *pBuf,Variant *pvar,TRANS_DIR td)
{
uint32 dwTmp;
int32 nTmp;
uint32 tmp=0;
Variant var={0};

	switch(td)
	{
	case TD12:
		var.type	= pBuf[tmp++];
		switch(var.type)
		{
		case dt_Integer	:
			tmp	+= gdw698Buf_Integer(&pBuf[tmp],&var.cVal,TD12);
			break;
		case dt_unsigned:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&var.byVal,TD12);
			break;
		case dt_boolean	:
			tmp	+= gdw698Buf_boolean(&pBuf[tmp],&var.bVal,TD12);
			break;
		case dt_date_time:
			tmp	+= gdw698buf_DATETIME(&pBuf[tmp],&var.dtVal,TD12);
			break;
		case dt_date	:
			tmp	+= gdw698buf_DATE(&pBuf[tmp],&var.dVal,TD12);
			break;
		case dt_time	:
			tmp	+= gdw698buf_TIME(&pBuf[tmp],&var.tVal,TD12);
			break;
		case dt_datetime_s:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&var.tmVal,TD12);
			break;
		case dt_double_long:
		    tmp	+= gdw698Buf_double_long(&pBuf[tmp],&nTmp,TD12);
		    var.nVal    = (int)nTmp;
			break;
		case dt_long_unsigned:
			tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&var.wVal,TD12);
			break;
		case dt_long	:
			tmp	+= gdw698Buf_long(&pBuf[tmp],&var.sVal,TD12);
			break;
		case dt_double_long_unsigned:
			tmp	+= gdw698Buf_double_long_unsigned(&pBuf[tmp],&dwTmp,TD12);
			var.dwVal   = (uint32)dwTmp;
			break;
		case dt_long64:
			tmp	+= gdw698Buf_long64(&pBuf[tmp],&var.llVal,TD12);
			break;
		case dt_long64_unsigned:
			tmp	+= gdw698Buf_long64_unsigned(&pBuf[tmp],&var.ullVal,TD12);
			break;
		case dt_float32:
			tmp	+= gdw698buf_float32(&pBuf[tmp],&var.fVal,TD12);
			break;
		case dt_float64:
			tmp	+= gdw698buf_float64(&pBuf[tmp],&var.dbVal,TD12);
			break;
		case dt_OI:
			tmp	+= gdw698buf_OI(&pBuf[tmp],&var.oi,TD12);
			break;
		case dt_TI:
			tmp	+= gdw698buf_TI(&pBuf[tmp],&var.ti,TD12);
			break;
		case dt_TSA:
			tmp	+= gdw698buf_TSA(&pBuf[tmp],&var.tsa,TD12,TRUE);
			break;
		case dt_OAD:
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD12);
			var.oad.value   = (uint32)dwTmp;
			break;
		case dt_OMD:
			tmp	+= gdw698buf_OMD(&pBuf[tmp],&var.omd,TD12);
			break;
		case dt_CSD:
			tmp	+= gdw698buf_CSD(&pBuf[tmp],&var.csd,TD12);
			break;
		case dt_COMDCB:
			tmp	+= gdw698buf_ComDCB(&pBuf[tmp],&var.dcb,TD12);
			break;
		case dt_DAR:
			tmp	+= gdw698buf_DAR(&pBuf[tmp],&var.dar,TD12);
			break;
		case dt_bit_string:
			tmp += gdw698buf_BitStr_Max8B(&pBuf[tmp], (uint8*)&var.wVal, TD12); ///?????
			break;
		case dt_enum:
			tmp += gdw698Buf_unsigned(&pBuf[tmp],&var.byVal,TD12);
			break;
		case dt_visible_string:
			tmp += gdw698Buf_Num(&pBuf[tmp], &var.szVal.nNum, TD12);
			memcpy(var.szVal.value, pBuf + tmp, min(var.szVal.nNum, sizeof(var.szVal.value)));
			tmp += var.szVal.nNum;
			break;
		case dt_octet_str:
			tmp += gdw698Buf_Num(&pBuf[tmp], &var.octVal.nNum, TD12);
			memcpy(var.octVal.value, pBuf + tmp, min(var.octVal.nNum, sizeof(var.octVal.value)));
			tmp += var.octVal.nNum;
			break;
		default:
			tmp	+= objGetDataLen((OBJ_DATA_TYPE)var.type,&pBuf[tmp],MAX_NUM_NEST);
			break;
		}
		memcpy(pvar,&var,sizeof(Variant));
		break;
	case TD21:
		memcpy(&var,pvar,sizeof(Variant));
		pBuf[tmp++]	= var.type;
		switch(var.type)
		{
		case dt_Integer	:
			tmp	+= gdw698Buf_Integer(&pBuf[tmp],&var.cVal,TD21);
			break;
		case dt_unsigned:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&var.byVal,TD21);
			break;
		case dt_boolean	:
			tmp	+= gdw698Buf_boolean(&pBuf[tmp],&var.bVal,TD21);
			break;
		case dt_date_time:
			tmp	+= gdw698buf_DATETIME(&pBuf[tmp],&var.dtVal,TD21);
			break;
		case dt_date	:
			tmp	+= gdw698buf_DATE(&pBuf[tmp],&var.dVal,TD21);
			break;
		case dt_time	:
			tmp	+= gdw698buf_TIME(&pBuf[tmp],&var.tVal,TD21);
			break;
		case dt_datetime_s:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&var.tmVal,TD21);
			break;
		case dt_double_long:
	        nTmp = var.nVal;
			tmp	+= gdw698Buf_double_long(&pBuf[tmp],&nTmp,TD21);
			break;
		case dt_long_unsigned:
			tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&var.wVal,TD21);
			break;
		case dt_long	:
			tmp	+= gdw698Buf_long(&pBuf[tmp],&var.sVal,TD21);
			break;
		case dt_double_long_unsigned:
		    dwTmp   = var.dwVal;
			tmp	+= gdw698Buf_double_long_unsigned(&pBuf[tmp],&dwTmp,TD21);
			break;
		case dt_long64:
			tmp	+= gdw698Buf_long64(&pBuf[tmp],&var.llVal,TD21);
			break;
		case dt_long64_unsigned:
			tmp	+= gdw698Buf_long64_unsigned(&pBuf[tmp],&var.ullVal,TD21);
			break;
		case dt_float32:
			tmp	+= gdw698buf_float32(&pBuf[tmp],&var.fVal,TD21);
			break;
		case dt_float64:
			tmp	+= gdw698buf_float64(&pBuf[tmp],&var.dbVal,TD21);
			break;
		case dt_OI:
			tmp	+= gdw698buf_OI(&pBuf[tmp],&var.oi,TD21);
			break;
		case dt_TI:
			tmp	+= gdw698buf_TI(&pBuf[tmp],&var.ti,TD21);
			break;
		case dt_TSA:
			tmp	+= gdw698buf_TSA(&pBuf[tmp],&var.tsa,TD21,TRUE);
			break;
		case dt_OAD:
		    dwTmp   = var.oad.value;
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD21);
			break;
		case dt_OMD:
			tmp	+= gdw698buf_OMD(&pBuf[tmp],&var.omd,TD21);
			break;
		case dt_CSD:
			tmp	+= gdw698buf_CSD(&pBuf[tmp],&var.csd,TD21);
			break;
		case dt_COMDCB:
			tmp	+= gdw698buf_ComDCB(&pBuf[tmp],&var.dcb,TD21);
			break;
		case dt_DAR:
			tmp	+= gdw698buf_DAR(&pBuf[tmp],&var.dar,TD21);
			break;
		case dt_enum:
			tmp += gdw698Buf_unsigned(&pBuf[tmp],&var.byVal,TD21);
			break;
		case dt_visible_string:
			tmp += gdw698Buf_Num(&pBuf[tmp], &var.szVal.nNum, TD21);
			memcpy(pBuf + tmp, var.szVal.value, var.szVal.nNum);
			tmp += var.szVal.nNum;
			break;
		case dt_octet_str:
			tmp += gdw698Buf_Num(&pBuf[tmp], &var.octVal.nNum, TD21);
			memcpy(pBuf + tmp, var.octVal.value, var.octVal.nNum);
			tmp += var.octVal.nNum;
			break;
		}
		break;
	}
	return (uint16)tmp;
}

uint16 gdw698Buf_unsigned(uint8 *pbuf,uint8 *pvalue,TRANS_DIR td)
{
	return gdw698Buf_Integer(pbuf,(char*)pvalue,td);
}

uint16 gdw698buf_OI(uint8 *pBuf,OI *poi,TRANS_DIR td)
{
uint16 tmp=0;

	switch(td)
	{
	case TD12:
		tmp	+= gdw698buf_WORD(&pBuf[tmp],poi,TD12);
		break;
	case TD21:
		tmp	+= gdw698buf_WORD(&pBuf[tmp],poi,TD21);
		break;
	}
	return tmp;
}

uint16 gdw698buf_TimeTag(uint8 *pBuf,TimeTag *ptimetag,TRANS_DIR td)
{
uint16 tmp=0;
TimeTag tag={0};

	switch(td)
	{
	case TD12:
		tmp	= gdw698buf_DATETIME_S(pBuf,&tag.tmSend,TD12);
		tmp	+= gdw698buf_TI(&pBuf[tmp],&tag.tmDelay,TD12);
		memcpy(ptimetag,&tag,sizeof(TimeTag));
		break;
	case TD21:
		memcpy(&tag,ptimetag,sizeof(TimeTag));
		tmp	= gdw698buf_DATETIME_S(pBuf,&tag.tmSend,TD21);
		tmp	+= gdw698buf_TI(&pBuf[tmp],&tag.tmDelay,TD21);
		break;
	}
	return tmp;
}

BOOL DTBinToShortTime(DATETIME_S *pType, TTime *pTm, TRANS_DIR td)
{
TTime tTime={0};
DATETIME_S dtime={0};

	switch( td )
	{
	case TD12:
		memcpy(&dtime,pType,sizeof(DATETIME_S));
		tTime.Sec	= dtime.second;
		tTime.Min	= dtime.minute;
		tTime.Hour	= dtime.hour;
		tTime.Day	= dtime.day;
		tTime.Mon	= dtime.month;
		tTime.wYear	= dtime.year;
		tTime.wMSec	= 0;
		memcpy(pTm,&tTime,sizeof(TTime));
		break;
	case TD21:
		memcpy(&tTime,pTm,sizeof(TTime));
		dtime.second= tTime.Sec;
		dtime.minute= tTime.Min;
		dtime.hour	= tTime.Hour;
		dtime.day  = tTime.Day;
		dtime.month= tTime.Mon;
		dtime.year = tTime.wYear;
		memcpy(pType,&dtime,sizeof(DATETIME_S));
		break;
	}
	return TRUE;
}

uint16 gdw698buf_DAR(uint8 *pBuf,DAR *pdar,TRANS_DIR td)
{
DAR ar;

	switch(td)
	{
	case TD12:
		ar	= (DAR)pBuf[0];
		memcpy(pdar,&ar,sizeof(DAR));
		break;
	case TD21:
		memcpy(&ar,pdar,sizeof(DAR));
		pBuf[0]	= (uint8)ar;
		break;
	}
	return 1;
}

uint16 gdw698buf_BitStr_Max8B(uint8 *pBuf, uint8 *bit_s,TRANS_DIR td)
{
uint32 DataNum;
uint16 wLen_Type = 0;
uint16 bits_Bytes;
uint16 i;

	switch(td)
	{
	case TD12:
		wLen_Type	+= (uint16)gdw698Buf_Num(&pBuf[wLen_Type],&DataNum,TD12);
		bits_Bytes = (uint16)((DataNum+7)/8);
		if(bits_Bytes > 8)
		{	//最大8字节
			return 0;
		}
		for(i=0;i<bits_Bytes;i++)
		{
			wLen_Type += gdw698buf_Bit8Str(&pBuf[wLen_Type], &bit_s[i], TD12);
		}
		break;
	case TD21:
	default:
		return 0;
	}
	return 	wLen_Type;//bits_Bytes;
}

uint16 gdw698buf_float64(uint8 *pbuf,double *pdouble,TRANS_DIR td)
{
UDLONG dData=0;
uint8 i;

	switch(td)
	{
	case TD12:
		for(i=0;i<8;i++)
		{
			dData	<<= 8;
			dData	|= pbuf[i];
		}
		memcpy(pdouble,&dData,sizeof(double));
		break;
	case TD21:
		memcpy(&dData,pdouble,sizeof(double));
		for(i=0;i<8;i++)
		{
			pbuf[7-i]	= (uint8)(dData);
			dData	<<= 8;
		}
		break;
	}
	return 8;
}

uint16 gdw698Buf_long64_unsigned(uint8 *pbuf,UDLONG *pvalue,TRANS_DIR td)
{
UDLONG dData=0;
uint8 i;

	switch(td)
	{
	case TD12:
		for(i=0;i<8;i++)
		{
			dData	<<= 8;
			dData	|= pbuf[i];
		}
		memcpy(pvalue,&dData,sizeof(UDLONG));
		break;
	case TD21:
		memcpy(&dData,pvalue,sizeof(UDLONG));
		for(i=0;i<8;i++)
		{
			pbuf[7-i]	= (uint8)(dData);
			dData	>>= 8;
		}
		break;
	}
	return 8;
}

uint16 gdw698Buf_long64(uint8 *pbuf,DLONG *pvalue,TRANS_DIR td)
{
DLONG dData=0;
uint8 i;

	switch(td)
	{
	case TD12:
		for(i=0;i<8;i++)
		{
			dData	<<= 8;
			dData	|= pbuf[i];
		}
		memcpy(pvalue,&dData,sizeof(DLONG));
		break;
	case TD21:
		memcpy(&dData,pvalue,sizeof(DLONG));
		for(i=0;i<8;i++)
		{
			pbuf[7-i]	= (uint8)(dData);
			dData	>>= 8;
		}
		break;
	}
	return 8;
}

uint16 gdw698Buf_double_long_unsigned(uint8 *pbuf,uint32 *pvalue,TRANS_DIR td)
{
	return gdw698buf_DWORD(pbuf,pvalue,td);
}

uint16 gdw698Buf_long(uint8 *pbuf,short *pvalue,TRANS_DIR td)
{
	return gdw698buf_WORD(pbuf,(uint16 *)pvalue,td);
}

uint16 gdw698Buf_double_long(uint8 *pbuf,int32 *pvalue,TRANS_DIR td)
{
int32 data;

	switch(td)
	{
	case TD12:
		data	= (int32)MDW(pbuf[0],pbuf[1],pbuf[2],pbuf[3]);
		memcpy(pvalue,&data,sizeof(int32));
		break;
	case TD21:
		memcpy(&data,pvalue,sizeof(int32));
		pbuf[0]		= HHBYTE(data);
		pbuf[1]		= HLBYTE(data);
		pbuf[2]		= LHBYTE(data);
		pbuf[3]		= LLBYTE(data);
		break;
	}
	return 4;
}

uint16 gdw698Buf_boolean(uint8 *pbuf,bool *pbool,TRANS_DIR td)
{
BOOL bData;

	switch(td)
	{
	case TD12:
		bData	= pbuf[0];
		memcpy(pbool,&bData,sizeof(bool));
		break;
	case TD21:
		memcpy(&bData,pbool,sizeof(bool));
		pbuf[0]	= (uint8)bData;
		break;
	}
	return 1;
}

uint16 gdw698buf_Bit8Str(uint8 *pBuf,uint8 *pbyFlag,TRANS_DIR td)
{
uint16 wI;
uint8 byFlag=0;

	switch(td)
	{
	case TD12:
		for(wI=0;wI<8;wI++)
		{
			if(pBuf[0]&(1<<(7-wI)))
			{
				byFlag	|= (uint8)(1<<wI);
			}
		}
		*pbyFlag	= byFlag;
		break;
	case TD21:
		byFlag	= 0;
		for(wI=0;wI<8;wI++)
		{
			if((*pbyFlag)&(1<<(7-wI)))
			{
				byFlag	|= (uint8)(1<<wI);
			}
		}
		pBuf[0]	= byFlag;
		break;
	}
	return 1;
}

uint16 TI2Mins(TI *pTI)
{
uint16 wInterval=0;

	if( pTI == NULL )
		return 0;
	switch(pTI->unit)
	{
	case 0: wInterval	= pTI->value/60;	break;	//秒
	case 1: wInterval	= pTI->value;		break;	//分
	case 2: wInterval	= (uint16)(pTI->value*60);	break;	//时
	case 3: wInterval	= (uint16)(pTI->value*1440);	break;	//日
	case 4: wInterval	= 0xFFFF;			break;	//月
	}
	return wInterval;
}

uint32 TI2Secs(TI *pTI)
{
uint32 dwInterval=0;
	
	if( pTI == NULL )
		return 0;
	switch(pTI->unit)
	{
	case 0: dwInterval	= pTI->value;	break;	//秒
	case 1: dwInterval	= pTI->value*60;		break;	//分
	case 2: dwInterval	= (pTI->value*3600);	break;	//时
	case 3: dwInterval	= (pTI->value*86400);	break;	//日
	case 4: dwInterval	= 0xFFFFFFFF;			break;	//月
	}
	return dwInterval;
}

uint32 gdw698Buf_MSP(uint8 *pBuf,MSP *pms,TRANS_DIR td)
{
uint32 tmp=0,i,num=0,tmp2;

	switch(td)
	{
	case TD12:
		memset(pms,0,sizeof(MSP));
		pms->choice	= pBuf[tmp++];
		switch(pms->choice)
		{
		case 2: //一组用户类型  	[2] 	SEQUENCE OF unsigned
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSTYPE)//..OOP_MAX_MSPARAM
				pms->mst.size	= OOP_MAX_MSTYPE;//..OOP_MAX_MSPARAM
			else
				pms->mst.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->mst.size)
					tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->mst.type[i],TD12);
				else
					tmp	+= objGetDataLen(dt_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 3://一组用户地址
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSPARAM)
				pms->msa.size	= OOP_MAX_MSPARAM;
			else
				pms->msa.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msa.size)
					tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msa.add[i],TD12,TRUE);
				else
					tmp	+= objGetDataLen(dt_TSA,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 4://一组配置序号
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSNO)
				pms->msi.size	= OOP_MAX_MSNO;
			else
				pms->msi.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msi.size)
					tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msi.idx[i],TD12);
				else
					tmp	+= objGetDataLen(dt_long_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 5://一组用户类型区间
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSPARAM)
				pms->msrt.size	= OOP_MAX_MSPARAM;
			else
				pms->msrt.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msrt.size)
				{
					tmp2	= tmp;
					pms->msrt.region[i].nType	= pBuf[tmp2++];
					tmp2++;
					tmp2	+= gdw698Buf_unsigned(&pBuf[tmp2],&pms->msrt.region[i].start,TD12);
					tmp2++;
					tmp2	+= gdw698Buf_unsigned(&pBuf[tmp2],&pms->msrt.region[i].end,TD12);
				}
				tmp	+= objGetDataLen(dt_Region,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 6://一组用户地址空间
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSPARAM)
				pms->msra.size	= OOP_MAX_MSPARAM;
			else
				pms->msra.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msra.size)
				{
					tmp2	= tmp;
					pms->msra.region[i].nType	= pBuf[tmp2++];
					tmp2++;
					tmp2	+= gdw698buf_TSA(&pBuf[tmp2],&pms->msra.region[i].start,TD12,TRUE);
					tmp2++;
					tmp2	+= gdw698buf_TSA(&pBuf[tmp2],&pms->msra.region[i].end,TD12,TRUE);
				}
				tmp	+= objGetDataLen(dt_Region,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 7://一组用户序号空间
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSPARAM)
				pms->msri.size	= OOP_MAX_MSPARAM;
			else
				pms->msri.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msri.size)
				{
					tmp2	= tmp;
					pms->msri.region[i].nType	= pBuf[tmp2++];
					tmp2++;
					tmp2	+= gdw698Buf_long_unsigned(&pBuf[tmp2],&pms->msri.region[i].start,TD12);
					tmp2++;
					tmp2	+= gdw698Buf_long_unsigned(&pBuf[tmp2],&pms->msri.region[i].end,TD12);
				}
				tmp	+= objGetDataLen(dt_Region,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 8://一组设备类型
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSPARAM)
				pms->msdt.size	= OOP_MAX_MSPARAM;
			else
				pms->msdt.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msdt.size)
					tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msdt.type[i],TD12);
				else
					tmp	+= objGetDataLen(dt_long_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 9://特定逻辑地址
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSREAD)
				pms->msv.size	= OOP_MAX_MSREAD;
			else
				pms->msv.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msv.size)
					tmp += gdw698Buf_unsigned(&pBuf[tmp],&pms->msv.vxd[i],TD12);
				else
					tmp	+= objGetDataLen(dt_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 10://特定通讯协议
			tmp += gdw698Buf_unsigned(&pBuf[tmp],&pms->proto,TD12);
			break;
		}
		break;
	case TD21:
		pBuf[tmp++]	= pms->choice;
		switch(pms->choice)
		{
		case 2: //一组用户类型  	[2] 	SEQUENCE OF unsigned
			if(pms->mst.size > OOP_MAX_MSTYPE)//..OOP_MAX_MSPARAM
				pms->mst.size	= OOP_MAX_MSTYPE;//..OOP_MAX_MSPARAM
			num	= pms->mst.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->mst.size;i++)
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->mst.type[i],TD21);
			break;
		case 3://一组用户地址
			if(pms->msa.size > OOP_MAX_MSPARAM)
				pms->msa.size	= OOP_MAX_MSPARAM;
			num	= pms->msa.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msa.size;i++)
			{
				tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msa.add[i],TD21,TRUE);
			}
			break;
		case 4://一组配置序号
			if(pms->msi.size > OOP_MAX_MSNO)
				pms->msi.size	= OOP_MAX_MSNO;
			num	= pms->msi.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msi.size;i++)
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msi.idx[i],TD21);
			break;
		case 5://一组用户类型区间
			if(pms->msrt.size > OOP_MAX_MSPARAM)
				pms->msrt.size	= OOP_MAX_MSPARAM;
			num	= pms->msrt.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msrt.size;i++)
			{
				pBuf[tmp++]	= pms->msrt.region[i].nType;
				pBuf[tmp++]	= (uint8)dt_unsigned;
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->msrt.region[i].start,TD21);
				pBuf[tmp++]	= (uint8)dt_unsigned;
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->msrt.region[i].end,TD21);
			}
			break;
		case 6://一组用户地址空间
			if(pms->msra.size > OOP_MAX_MSPARAM)
				pms->msra.size	= OOP_MAX_MSPARAM;
			num	= pms->msra.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msra.size;i++)
			{
				pBuf[tmp++]	= pms->msra.region[i].nType;
				pBuf[tmp++]	= (uint8)dt_TSA;
				tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msra.region[i].start,TD21,TRUE);
				pBuf[tmp++]	= (uint8)dt_TSA;
				tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msra.region[i].end,TD21,TRUE);
			}
			break;
		case 7://一组用户序号空间
			if(pms->msri.size > OOP_MAX_MSPARAM)
				pms->msri.size	= OOP_MAX_MSPARAM;
			num	= pms->msri.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);

			for(i=0;i<pms->msri.size;i++)
			{
				pBuf[tmp++]	= pms->msri.region[i].nType;
				pBuf[tmp++]	= (uint8)dt_long_unsigned;
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msri.region[i].start,TD21);
				pBuf[tmp++]	= (uint8)dt_long_unsigned;
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msri.region[i].end,TD21);
			}
			break;
		case 8://一组设备类型
			if(pms->msdt.size > OOP_MAX_MSPARAM)
				pms->msdt.size	= OOP_MAX_MSPARAM;
			num	= pms->msdt.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msdt.size;i++)
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msdt.type[i],TD21);
			break;
		case 9://特定逻辑地址
			if(pms->msv.size > OOP_MAX_MSREAD)
				pms->msv.size	= OOP_MAX_MSREAD;
			num	= pms->msv.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msv.size;i++)
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->msv.vxd[i],TD21);
			break;
		case 10://特定通讯协议
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->proto,TD21);
			break;
		}
		break;
	}
	return tmp;
}

uint32 gdw698Buf_MSC(uint8 *pBuf,MSC *pms,TRANS_DIR td)
{
uint32 tmp=0,i,num,tmp2;

	switch(td)
	{
	case TD12:
		memset(pms,0,sizeof(MSC));
		pms->choice	= pBuf[tmp++];
		switch(pms->choice)
		{
		case 2: //一组用户类型  	[2] 	SEQUENCE OF unsigned
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSREAD)
				pms->mst.size	= OOP_MAX_MSREAD;
			else
				pms->mst.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->mst.size)
					tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->mst.type[i],TD12);
				else
					tmp	+= objGetDataLen(dt_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 3://一组用户地址
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSREAD)
				pms->msa.size	= OOP_MAX_MSREAD;
			else
				pms->msa.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msa.size)
					tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msa.add[i],TD12,TRUE);
				else
					tmp	+= objGetDataLen(dt_TSA,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 4://一组配置序号
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSNO)
				pms->msi.size	= OOP_MAX_MSNO;
			else
				pms->msi.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msi.size)
					tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msi.idx[i],TD12);
				else
					tmp	+= objGetDataLen(dt_long_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 5://一组用户类型区间
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSREAD)
				pms->msrt.size	= OOP_MAX_MSREAD;
			else
				pms->msrt.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msrt.size)
				{
					tmp2	= tmp;
					pms->msrt.region[i].nType	= pBuf[tmp2++];
					tmp2++;
					tmp2	+= gdw698Buf_unsigned(&pBuf[tmp2],&pms->msrt.region[i].start,TD12);
					tmp2++;
					tmp2	+= gdw698Buf_unsigned(&pBuf[tmp2],&pms->msrt.region[i].end,TD12);
				}
				tmp	+= objGetDataLen(dt_Region,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 6://一组用户地址空间
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSREAD)
				pms->msra.size	= OOP_MAX_MSREAD;
			else
				pms->msra.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msra.size)
				{
					tmp2	= tmp;
					pms->msra.region[i].nType	= pBuf[tmp2++];
					tmp2++;
					tmp2	+= gdw698buf_TSA(&pBuf[tmp2],&pms->msra.region[i].start,TD12,TRUE);
					tmp2++;
					tmp2	+= gdw698buf_TSA(&pBuf[tmp2],&pms->msra.region[i].end,TD12,TRUE);
				}
				tmp	+= objGetDataLen(dt_Region,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 7://一组用户序号空间
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSREAD)
				pms->msri.size	= OOP_MAX_MSREAD;
			else
				pms->msri.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msri.size)
				{
					tmp2	= tmp;
					pms->msri.region[i].nType	= pBuf[tmp2++];
					tmp2++;
					tmp2	+= gdw698Buf_long_unsigned(&pBuf[tmp2],&pms->msri.region[i].start,TD12);
					tmp2++;
					tmp2	+= gdw698Buf_long_unsigned(&pBuf[tmp2],&pms->msri.region[i].end,TD12);
				}
				tmp	+= objGetDataLen(dt_Region,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 8://一组设备类型
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSPARAM)
				pms->msi.size	= OOP_MAX_MSPARAM;
			else
				pms->msi.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msdt.size)
					tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msdt.type[i],TD12);
				else
					tmp	+= objGetDataLen(dt_long_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 9://特定逻辑地址
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD12);
			if(num > OOP_MAX_MSREAD)
				pms->msv.size	= OOP_MAX_MSREAD;
			else
				pms->msv.size	= (uint16)num;
			for(i=0;i<num;i++)
			{
				if(i < pms->msv.size)
					tmp += gdw698Buf_unsigned(&pBuf[tmp],&pms->msv.vxd[i],TD12);
				else
					tmp	+= objGetDataLen(dt_unsigned,&pBuf[tmp],MAX_NUM_NEST);
			}
			break;
		case 10://特定通讯协议
			tmp += gdw698Buf_unsigned(&pBuf[tmp],&pms->proto,TD12);
			break;
		}
		break;
	case TD21:
		pBuf[tmp++]	= pms->choice;
		switch(pms->choice)
		{
		case 2: //一组用户类型  	[2] 	SEQUENCE OF unsigned
			if(pms->mst.size > OOP_MAX_MSREAD)
				pms->mst.size	= OOP_MAX_MSREAD;
			num	= pms->mst.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->mst.size;i++)
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->mst.type[i],TD21);
			break;
		case 3://一组用户地址
			if(pms->msa.size > OOP_MAX_MSREAD)
				pms->msa.size	= OOP_MAX_MSREAD;
			num	= pms->msa.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msa.size;i++)
			{
				tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msa.add[i],TD21,TRUE);
			}
			break;
		case 4://一组配置序号
			if(pms->msi.size > OOP_MAX_MSNO)
				pms->msi.size	= OOP_MAX_MSNO;
			num	= pms->msi.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msi.size;i++)
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msi.idx[i],TD21);
			break;
		case 5://一组用户类型区间
			if(pms->msrt.size > OOP_MAX_MSREAD)
				pms->msrt.size	= OOP_MAX_MSREAD;
			num	= pms->msrt.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msrt.size;i++)
			{
				pBuf[tmp++]	= pms->msrt.region[i].nType;
				pBuf[tmp++]	= (uint8)dt_unsigned;
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->msrt.region[i].start,TD21);
				pBuf[tmp++]	= (uint8)dt_unsigned;
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->msrt.region[i].end,TD21);
			}
			break;
		case 6://一组用户地址空间
			if(pms->msra.size > OOP_MAX_MSREAD)
				pms->msra.size	= OOP_MAX_MSREAD;
			num	= pms->msra.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msra.size;i++)
			{
				pBuf[tmp++]	= pms->msra.region[i].nType;
				pBuf[tmp++]	= (uint8)dt_TSA;
				tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msra.region[i].start,TD21,TRUE);
				pBuf[tmp++]	= (uint8)dt_TSA;
				tmp	+= gdw698buf_TSA(&pBuf[tmp],&pms->msra.region[i].end,TD21,TRUE);
			}
			break;
		case 7://一组用户序号空间
			if(pms->msri.size > OOP_MAX_MSREAD)
				pms->msri.size	= OOP_MAX_MSREAD;
			num	= pms->msri.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msri.size;i++)
			{
				pBuf[tmp++]	= pms->msri.region[i].nType;
				pBuf[tmp++]	= (uint8)dt_long_unsigned;
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msri.region[i].start,TD21);
				pBuf[tmp++]	= (uint8)dt_long_unsigned;
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msri.region[i].end,TD21);
			}
			break;
		case 8://一组设备类型
			if(pms->msdt.size > OOP_MAX_MSPARAM)
				pms->msdt.size	= OOP_MAX_MSPARAM;
			num	= pms->msdt.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msdt.size;i++)
				tmp	+= gdw698Buf_long_unsigned(&pBuf[tmp],&pms->msdt.type[i],TD21);
			break;
		case 9://特定逻辑地址
			if(pms->msv.size > OOP_MAX_MSREAD)
				pms->msv.size	= OOP_MAX_MSREAD;
			num	= pms->msv.size;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&num,TD21);
			for(i=0;i<pms->msv.size;i++)
				tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->msv.vxd[i],TD21);
			break;
		case 10://特定通讯协议
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&pms->proto,TD21);
			break;
		}
		break;
	}
	return tmp;
}

uint32 gdw698buf_PRSD(uint8 *pBuf,PRSD *prsd,TRANS_DIR td)
{
uint32 tmp=0,i;
uint32 Num = 0;

	switch(td)
	{
	case TD12:
		prsd->choice	= pBuf[tmp++];
		switch(prsd->choice)
		{
		default:
		case 0:
			break;
		case 1:
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&prsd->sel1.oad.value,TD12);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel1.value,TD12);
			break;
		case 2:
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&prsd->sel2.oad.value,TD12);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.from,TD12);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.to,TD12);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.span,TD12);
			break;
		case 3:
			Num = prsd->sel3.nNum;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD12);
			for(i=0;i<prsd->sel3.nNum;i++)
			{
				if(i<MAX_SELECTOR2_NUM)
				{
					tmp	+= gdw698buf_OAD(&pBuf[tmp],&prsd->sel3.item[i].oad.value,TD12);
					tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].from,TD12);
					tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].to,TD12);
					tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].span,TD12);
				}
				else
				{
					tmp	+= objGetDataLen(dt_OAD,&pBuf[tmp],MAX_NUM_NEST);
					tmp	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[tmp],&pBuf[tmp+1],MAX_NUM_NEST)+1;
					tmp	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[tmp],&pBuf[tmp+1],MAX_NUM_NEST)+1;
					tmp	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[tmp],&pBuf[tmp+1],MAX_NUM_NEST)+1;
				}
			}
			if(prsd->sel3.nNum > MAX_SELECTOR2_NUM)
				prsd->sel3.nNum = MAX_SELECTOR2_NUM;
			break;
		case 4:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel4.time,TD12);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel4.ms,TD12);
			break;
		case 5:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel5.time,TD12);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel5.ms,TD12);
			break;
		case 6:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.start,TD12);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.end,TD12);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel6.ti,TD12);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel6.ms,TD12);
			break;
		case 7:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.start,TD12);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.end,TD12);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel7.ti,TD12);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel7.ms,TD12);
			break;
		case 8:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.start,TD12);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.end,TD12);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel8.ti,TD12);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel8.ms,TD12);
			break;
		case 9:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel9.nLast,TD12);
			break;
		case 10:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel10.nTimes,TD12);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel10.ms,TD12);
			break;
		}
		break;
	case TD21:
		pBuf[tmp++]	= prsd->choice;
		switch(prsd->choice)
		{
		default:
		case 0:
			break;
		case 1:
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&prsd->sel1.oad.value,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel1.value,TD21);
			break;
		case 2:
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&prsd->sel2.oad.value,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.from,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.to,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.span,TD21);
			break;
		case 3:
			Num = prsd->sel3.nNum;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD21);
			for(i=0;i<prsd->sel3.nNum;i++)
			{
				tmp	+= gdw698buf_OAD(&pBuf[tmp],&prsd->sel3.item[i].oad.value,TD21);
				tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].from,TD21);
				tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].to,TD21);
				tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].span,TD21);
			}
			break;
		case 4:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel4.time,TD21);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel4.ms,TD21);
			break;
		case 5:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel5.time,TD21);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel5.ms,TD21);
			break;
		case 6:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.start,TD21);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.end,TD21);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel6.ti,TD21);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel6.ms,TD21);
			break;
		case 7:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.start,TD21);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.end,TD21);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel7.ti,TD21);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel7.ms,TD21);
			break;
		case 8:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.start,TD21);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.end,TD21);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel8.ti,TD21);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel8.ms,TD21);
			break;
		case 9:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel9.nLast,TD21);
			break;
		case 10:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel10.nTimes,TD21);
			tmp	+= gdw698Buf_MSP(&pBuf[tmp],&prsd->sel10.ms,TD21);
			break;
		}
		break;
	}
	return tmp;
}

uint32 gdw698buf_RSD(uint8 *pBuf,RSD *prsd,TRANS_DIR td)
{
uint32 dwTmp;
uint32 tmp=0,i;
uint32 Num = 0;

	switch(td)
	{
	case TD12:
		prsd->choice	= pBuf[tmp++];
		switch(prsd->choice)
		{
		default:
		case 0:
			break;
		case 1:
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD12);
			prsd->sel1.oad.value    = (uint32)dwTmp;
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel1.value,TD12);
			break;
		case 2:
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD12);
			prsd->sel2.oad.value    = (uint32)dwTmp;
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.from,TD12);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.to,TD12);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.span,TD12);
			break;
		case 3:
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD12);
			prsd->sel3.nNum = (uint16)Num;
			for(i=0;i<prsd->sel3.nNum;i++)
			{
				if(i<MAX_SELECTOR2_NUM)
				{
					tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD12);
					prsd->sel3.item[i].oad.value    = (uint32)dwTmp;
					tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].from,TD12);
					tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].to,TD12);
					tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].span,TD12);
				}
				else
				{
					tmp	+= objGetDataLen(dt_OAD,&pBuf[tmp],MAX_NUM_NEST);
					tmp	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[tmp],&pBuf[tmp+1],MAX_NUM_NEST)+1;
					tmp	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[tmp],&pBuf[tmp+1],MAX_NUM_NEST)+1;
					tmp	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[tmp],&pBuf[tmp+1],MAX_NUM_NEST)+1;
				}
			}
			if(prsd->sel3.nNum > MAX_SELECTOR2_NUM)
				prsd->sel3.nNum = MAX_SELECTOR2_NUM;
			break;
		case 4:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel4.time,TD12);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel4.ms,TD12);
			break;
		case 5:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel5.time,TD12);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel5.ms,TD12);
			break;
		case 6:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.start,TD12);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.end,TD12);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel6.ti,TD12);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel6.ms,TD12);
			break;
		case 7:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.start,TD12);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.end,TD12);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel7.ti,TD12);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel7.ms,TD12);
			break;
		case 8:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.start,TD12);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.end,TD12);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel8.ti,TD12);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel8.ms,TD12);
			break;
		case 9:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel9.nLast,TD12);
			break;
		case 10:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel10.nTimes,TD12);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel10.ms,TD12);
			break;
		}
		break;
	case TD21:
		pBuf[tmp++]	= prsd->choice;
		switch(prsd->choice)
		{
		default:
		case 0:
			break;
		case 1:
		    dwTmp   = prsd->sel1.oad.value;
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel1.value,TD21);
			break;
		case 2:
		    dwTmp   = prsd->sel2.oad.value;
			tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.from,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.to,TD21);
			tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel2.span,TD21);
			break;
		case 3:
			Num = prsd->sel3.nNum;
			tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD21);
			for(i=0;i<prsd->sel3.nNum;i++)
			{
			    dwTmp   = prsd->sel3.item[i].oad.value;
				tmp	+= gdw698buf_OAD(&pBuf[tmp],&dwTmp,TD21);
				tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].from,TD21);
				tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].to,TD21);
				tmp	+= gdw698Buf_Variant(&pBuf[tmp],&prsd->sel3.item[i].span,TD21);
			}
			break;
		case 4:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel4.time,TD21);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel4.ms,TD21);
			break;
		case 5:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel5.time,TD21);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel5.ms,TD21);
			break;
		case 6:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.start,TD21);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel6.end,TD21);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel6.ti,TD21);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel6.ms,TD21);
			break;
		case 7:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.start,TD21);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel7.end,TD21);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel7.ti,TD21);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel7.ms,TD21);
			break;
		case 8:
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.start,TD21);
			tmp	+= gdw698buf_DATETIME_S(&pBuf[tmp],&prsd->sel8.end,TD21);
			tmp	+= gdw698buf_TI(&pBuf[tmp],&prsd->sel8.ti,TD21);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel8.ms,TD21);
			break;
		case 9:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel9.nLast,TD21);
			break;
		case 10:
			tmp	+= gdw698Buf_unsigned(&pBuf[tmp],&prsd->sel10.nTimes,TD21);
			tmp	+= gdw698Buf_MSC(&pBuf[tmp],&prsd->sel10.ms,TD21);
			break;
		}
		break;
	}
	return tmp;
}

uint32 get_csd_num_of_RCSD(uint8 *pRCSD)
{
	uint32 dwNum = 0;

	gdw698Buf_Num(pRCSD,&dwNum,TD12);
	return dwNum;
}

BOOL get_no_csd_of_RCSD(uint8 *pRCSD,uint16 wNo,CSD *pcsd)
{
	uint32 dwNum,dwLen=0,i;

	dwLen	+= gdw698Buf_Num(pRCSD,&dwNum,TD12);
	for(i=0;i<dwNum;i++)
	{
		if(wNo == (uint16)i)
		{
			gdw698buf_CSD(&pRCSD[dwLen],pcsd,TD12);
			return TRUE;
		}
		else
			dwLen	+= objGetDataLen(dt_CSD,&pRCSD[dwLen],MAX_NUM_NEST);
	}
	return FALSE;
}

uint32 gdw698buf_PCSD(uint8 *pBuf,OOP_PCSD_T *pcsd,TRANS_DIR td)
{
	uint32 tmp=0,Num,i;

	switch(td)
	{
	case TD12:
		memset(pcsd,0,sizeof(OOP_PCSD_T));
		tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD12);
		for(i=0;(i<Num)&&(i<OOP_MAX_CSDS);i++)
		{
			tmp	+= gdw698buf_CSD(&pBuf[tmp],&pcsd->cols[i],TD12);
			pcsd->nNum++;
		}
		break;
	case TD21:
		Num = pcsd->nNum;
		if(Num > OOP_MAX_CSDS)
			Num	= OOP_MAX_CSDS;
		tmp	+= gdw698Buf_Num(&pBuf[tmp],&Num,TD21);
		for(i=0;(i<Num);i++)
		{
			tmp	+= gdw698buf_CSD(&pBuf[tmp],&pcsd->cols[i],TD21);
		}
		break;
	}
	return tmp;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_X_data_of_buf
//	函数功能 : 获得数据数据组的第X个数据
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2017年8月11日
//	返 回 值 : BOOL
//	参数说明 : uint8 *pInbuf,
//				uint8 byoffset,
//				uint8 *poutbuf,
//				uint16 *pwoutlen
///////////////////////////////////////////////////////////////
BOOL get_X_data_of_buf(uint8 *pInbuf,uint8 byoffset,uint8 *poutbuf,uint16 *pwoutlen)
{
uint32 num,i,tmp,j;
uint32 Len=0;

	if(pInbuf[0] == (uint8)dt_null) 
	{//对组合为空的特殊处理
		poutbuf[0]	= (uint8)dt_null;
		*pwoutlen	= 1;
		return TRUE;
	}
	if(((pInbuf[0] != (uint8)dt_structure) && (pInbuf[0] != (uint8)dt_array))
		||(byoffset == 0))
	{
		*pwoutlen	= 0;
		return FALSE;
	}
	Len++;
	Len	+= gdw698Buf_Num(&pInbuf[Len],&num,TD12);
	for(i=0;i<num;i++)
	{
		if((uint32)(byoffset-1) == i)
		{
			tmp	= objGetDataLen((OBJ_DATA_TYPE)pInbuf[Len],&pInbuf[Len+1],MAX_NUM_NEST)+1;
			for(j=0;j<tmp;j++)
				poutbuf[j]	= pInbuf[Len+j];
			*pwoutlen	= (uint16)tmp;
			return TRUE;
		}
		else
			Len	+= objGetDataLen((OBJ_DATA_TYPE)pInbuf[Len],&pInbuf[Len+1],MAX_NUM_NEST)+1;
	}
	*pwoutlen	= 0;
	return FALSE;
}

static const uint16 fcstab[256] = {
	0x0000, 0x1189, 0x2312, 0x329b, 0x4624, 0x57ad, 0x6536, 0x74bf,
	0x8c48, 0x9dc1, 0xaf5a, 0xbed3, 0xca6c, 0xdbe5, 0xe97e, 0xf8f7,
	0x1081, 0x0108, 0x3393, 0x221a, 0x56a5, 0x472c, 0x75b7, 0x643e,
	0x9cc9, 0x8d40, 0xbfdb, 0xae52, 0xdaed, 0xcb64, 0xf9ff, 0xe876,
	0x2102, 0x308b, 0x0210, 0x1399, 0x6726, 0x76af, 0x4434, 0x55bd,
	0xad4a, 0xbcc3, 0x8e58, 0x9fd1, 0xeb6e, 0xfae7, 0xc87c, 0xd9f5,
	0x3183, 0x200a, 0x1291, 0x0318, 0x77a7, 0x662e, 0x54b5, 0x453c,
	0xbdcb, 0xac42, 0x9ed9, 0x8f50, 0xfbef, 0xea66, 0xd8fd, 0xc974,
	0x4204, 0x538d, 0x6116, 0x709f, 0x0420, 0x15a9, 0x2732, 0x36bb,
	0xce4c, 0xdfc5, 0xed5e, 0xfcd7, 0x8868, 0x99e1, 0xab7a, 0xbaf3,
	0x5285, 0x430c, 0x7197, 0x601e, 0x14a1, 0x0528, 0x37b3, 0x263a,
	0xdecd, 0xcf44, 0xfddf, 0xec56, 0x98e9, 0x8960, 0xbbfb, 0xaa72,
	0x6306, 0x728f, 0x4014, 0x519d, 0x2522, 0x34ab, 0x0630, 0x17b9,
	0xef4e, 0xfec7, 0xcc5c, 0xddd5, 0xa96a, 0xb8e3, 0x8a78, 0x9bf1,
	0x7387, 0x620e, 0x5095, 0x411c, 0x35a3, 0x242a, 0x16b1, 0x0738,
	0xffcf, 0xee46, 0xdcdd, 0xcd54, 0xb9eb, 0xa862, 0x9af9, 0x8b70,
	0x8408, 0x9581, 0xa71a, 0xb693, 0xc22c, 0xd3a5, 0xe13e, 0xf0b7,
	0x0840, 0x19c9, 0x2b52, 0x3adb, 0x4e64, 0x5fed, 0x6d76, 0x7cff,
	0x9489, 0x8500, 0xb79b, 0xa612, 0xd2ad, 0xc324, 0xf1bf, 0xe036,
	0x18c1, 0x0948, 0x3bd3, 0x2a5a, 0x5ee5, 0x4f6c, 0x7df7, 0x6c7e,
	0xa50a, 0xb483, 0x8618, 0x9791, 0xe32e, 0xf2a7, 0xc03c, 0xd1b5,
	0x2942, 0x38cb, 0x0a50, 0x1bd9, 0x6f66, 0x7eef, 0x4c74, 0x5dfd,
	0xb58b, 0xa402, 0x9699, 0x8710, 0xf3af, 0xe226, 0xd0bd, 0xc134,
	0x39c3, 0x284a, 0x1ad1, 0x0b58, 0x7fe7, 0x6e6e, 0x5cf5, 0x4d7c,
	0xc60c, 0xd785, 0xe51e, 0xf497, 0x8028, 0x91a1, 0xa33a, 0xb2b3,
	0x4a44, 0x5bcd, 0x6956, 0x78df, 0x0c60, 0x1de9, 0x2f72, 0x3efb,
	0xd68d, 0xc704, 0xf59f, 0xe416, 0x90a9, 0x8120, 0xb3bb, 0xa232,
	0x5ac5, 0x4b4c, 0x79d7, 0x685e, 0x1ce1, 0x0d68, 0x3ff3, 0x2e7a,
	0xe70e, 0xf687, 0xc41c, 0xd595, 0xa12a, 0xb0a3, 0x8238, 0x93b1,
	0x6b46, 0x7acf, 0x4854, 0x59dd, 0x2d62, 0x3ceb, 0x0e70, 0x1ff9,
	0xf78f, 0xe606, 0xd49d, 0xc514, 0xb1ab, 0xa022, 0x92b9, 0x8330,
	0x7bc7, 0x6a4e, 0x58d5, 0x495c, 0x3de3, 0x2c6a, 0x1ef1, 0x0f78
};

uint16 fcs16(uint8 *cp, uint32 len)
{//68K模式输出
	uint16 fcs=0xffff;

	while (len--)
		fcs = (fcs >> 8) ^ fcstab[(fcs ^ *cp++) & 0xff];

	fcs ^= 0xffff; // complement  //此为FCS值
	return fcs;
}

FRAME_RESULT objSmockRead( TFrame698_FULL_BASE *pAfnBase, uint8 *Buf )
{
uint8 byLen = 0;
uint32 dwLen;

	pAfnBase->pFrame = (OBJ_EXCEPT_TAIL*)Buf;
	dwLen	= pAfnBase->pFrame->wFmLen&0x3FFF;
	if(pAfnBase->pFrame->wFmLen & BIT14)
	{
		dwLen	*= 1024;
	}
	pAfnBase->pTail  = (OBJ_TAIL*) (Buf + dwLen+sizeof(uint8)-2 );
	if(pAfnBase->pFrame->byStart != OBJ_START_FLAG )
		return FR_NOT_START_FLAG;
	byLen = (uint8)( (pAfnBase->pFrame->byAddrF & ADDR_BITS)+1 );
	pAfnBase->pDataAPDU = (uint8 *)( &pAfnBase->pFrame->_byAddrStart+(byLen+3) );
	pAfnBase->pObjTsa = (TSA *)(&pAfnBase->pFrame->byAddrF);
	return FR_OK;
}

uint32 objGetFrameLength( TFrame698_FULL_BASE *pAfnBase )
{//获取帧长
uint32 dwLen;

	CHECKPTR( pAfnBase, 0 );
	dwLen	= pAfnBase->pFrame->wFmLen&0x3FFF;
	if(pAfnBase->pFrame->wFmLen & BIT14)
		dwLen	*= 1024;
	return dwLen;
}

uint32 objGetFrameSize( TFrame698_FULL_BASE *pAfnBase )
{//获取整帧总的字节数
	CHECKPTR( pAfnBase, 0 );
	return objGetFrameLength( pAfnBase ) + sizeof(uint8) + sizeof(uint8);//起始和结束字符
}

uint32 objGetAPDUSize(TFrame698_FULL_BASE *pAfnBase)
{//获得APDU大小
	return (uint32)((size_t)(pAfnBase->pTail)-(size_t)(pAfnBase->pDataAPDU));
}

uint32 gdw698_SearchOneFrame(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{//搜索有效帧
TFrame698_FULL_BASE afnBase;
uint32 dwRc,dwFrameSize,dwOffset=0; //帧总字节数
uint16 wCheck,wAddLen;	//校验和
uint8 *pAddCS,*pBuf=(uint8*)hBuf;
#define MIN_RXFM_SIZE   10

	*pdwOffset	= 0;
	while(1)
	{
		if(dwLen < MIN_RXFM_SIZE)
			return FM_LESS | dwOffset;
		//1、检验起始标识
		dwRc	= SearchHead1(pBuf,dwLen,0,0x68);
		if(dwRc)
		{
			dwOffset+= (dwRc&(~FM_SHIELD));
			dwLen	-= dwRc;
			pBuf	+= dwRc;
			continue;
		}
		//2、检验长度
		objSmockRead(&afnBase, pBuf );
		wAddLen = (uint16)( (afnBase.pFrame->byAddrF & ADDR_BITS)+1 );
		if((uint32)(wAddLen+8) > dwLen)
		{
			if(!bForce)
				return FM_LESS | dwOffset;
			else
			{//可能是个假头,继续往后找
				pBuf++;
				dwLen--;
				dwOffset++;
				continue;
			}
		}
		wCheck = fcs16( (uint8*)(&afnBase.pFrame->wFmLen), (uint16)(wAddLen+5) ) ;
		pAddCS = ( &afnBase.pFrame->_byAddrStart+(wAddLen+1) );
		if(wCheck != MW(pAddCS[1],pAddCS[0]) )
		{//帧头校验
			pBuf++;
			dwLen--;
			dwOffset++;
			continue;
		}
		dwFrameSize = objGetFrameSize( &afnBase );
		if (dwFrameSize > dwLen)
		{
			if(!bForce)
				return FM_LESS | dwOffset;
			else
			{
				pBuf++;
				dwLen--;
				dwOffset++;
				continue;
			}
		}
		//3、判断尾
		if ((afnBase.pTail->byEnd != 0x16)
			||(dwFrameSize < wAddLen+sizeof(OBJ_EXCEPT_TAIL)+sizeof(OBJ_TAIL)))
		{
			pBuf++;
			dwLen--;
			dwOffset++;
			continue;
		}
		wCheck = fcs16((uint8*)(&afnBase.pFrame->wFmLen), (objGetFrameLength(&afnBase)-2) );	//判断校验和
		if( wCheck != afnBase.pTail->wCheckCS)
		{
			pBuf++;
			dwLen--;
			dwOffset++;
			continue;
		}
		//判断传送方向错误
		if(byCtrl_Dir)
		{//发送
			if(afnBase.pFrame->byCtrl & 0x80)
			{
				dwOffset+= dwFrameSize;
				pBuf	+= dwFrameSize;
				dwLen	-= dwFrameSize;
				continue;
			}
		}
		else if((afnBase.pFrame->byCtrl & 0x80) == 0)
		{
			dwOffset+= dwFrameSize;
			pBuf	+= dwFrameSize;
			dwLen	-= dwFrameSize;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFrameSize;
	}
}

uint16 Make698FrameHead(TSA *sa,uint8 *pBuf,uint8 byLogic,uint8 byClientAddr)
{
	uint8 *pHead;
	uint16 wLen=0;

	pHead	= pBuf;
	pHead[wLen++]= OBJ_START_FLAG;
	wLen	+= 2;//跳过长度域
	wLen	++;	//控制域
	//地址域
	wLen += gdw698bufLink_TSA(&pHead[wLen], sa, byLogic, TD21);
	pHead[wLen++]=byClientAddr;//get_client_addr();	//客户地址区
	//跳过帧头校验
	wLen	+= 2;
	return wLen;
}

uint32 Add698FrameTail(uint8 *pBuf,uint8 byCtrl,uint32 dwFrameLen)
{
uint16 wLen=0,wTmp;
uint16 wFmLenFlag;

	if((dwFrameLen+2)<0x3FFF)
    {
        wFmLenFlag  = (uint16)(dwFrameLen+2);
    }
    else
    {
        wFmLenFlag  = BIT14;
        wFmLenFlag  |= (uint16)((dwFrameLen+2)/1024);
    }
	pBuf[1]	= LOBYTE(wFmLenFlag);
	pBuf[2]	= HIBYTE(wFmLenFlag);
	pBuf[3]	= byCtrl;

	//包头校验
	wLen	= (pBuf[4]&ADDR_BITS)+1+2;
	//固定头4字节
	wLen	+= 4;
	wTmp	= fcs16(&pBuf[1], (uint16)(((pBuf[4]&ADDR_BITS)+1)+5));
	pBuf[wLen++]	= LOBYTE(wTmp);
	pBuf[wLen++]	= HIBYTE(wTmp);
	//整包校验
	wTmp	= fcs16(&pBuf[1],dwFrameLen);
	//加入68长度1字节
	dwFrameLen++;
	pBuf[dwFrameLen++]	= LOBYTE(wTmp);
	pBuf[dwFrameLen++]	= HIBYTE(wTmp);
	pBuf[dwFrameLen++]	= 0x16;
	return dwFrameLen;
}

BOOL AddTime(DATETIME_S *pStartTime,uint16 wtiNum,TI *pti,DATETIME_S *pRealTime)
{
TTime tTimeS;
uint32 dwTime,dwOffset;

	DATETIME_S_Time(pStartTime,&tTimeS,TD12);
	dwTime	= Time2Sec(&tTimeS);
	switch(pti->unit)
	{
	case 0:	dwOffset	= pti->value;		break;	//秒
	case 1:	dwOffset	= pti->value*60;	break;	//分
	case 2:	dwOffset	= pti->value*3600;	break;	//时
	case 3:	dwOffset	= pti->value*86400;	break;	//日
	case 4://月
		tTimeS.wYear	+= wtiNum/12;
		dwOffset		= wtiNum%12;
		tTimeS.Mon		= (uint8)(tTimeS.Mon+dwOffset);
		if(tTimeS.Mon > 12)
		{
			tTimeS.wYear++;
			tTimeS.Mon	-= 12;
		}
		DATETIME_S_Time(pRealTime,&tTimeS,TD21);
		return TRUE;
	default:
		memset(pRealTime,0,sizeof(DATETIME_S));
		return FALSE;
	}
	if(dwOffset == 0)
	{
		if(pti->unit == 3)
			dwOffset	= 86400;
		else
			dwOffset	= 3600;
	}
	dwTime	+= wtiNum*dwOffset;
	Sec2Time(dwTime,&tTimeS);
	DATETIME_S_Time(pRealTime,&tTimeS,TD21);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetTimePointNum
//	函数功能 : 根据时间范围确定有多少个时间点
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年10月14日
//	返 回 值 : uint16
//	参数说明 : DATETIME_S *pStartTime,
//				DATETIME_S *pEndTime,
//				TI *pti
///////////////////////////////////////////////////////////////
uint16 GetTimePointNum(DATETIME_S *pStartTime,DATETIME_S *pEndTime,TI *pti)
{
TTime tTimeS,tTimeE,tNowTime;
uint32 dwTime,dwTime2,dwOffset = 0,dwTmp;
uint16 wNum=0;

	GetTime(&tNowTime);
	switch(pti->unit)
	{
	case 0:	dwOffset	= pti->value;		break;	//秒
	case 1:	dwOffset	= pti->value*60;	break;	//分
	case 2:	dwOffset	= pti->value*3600;	break;
	case 3:	dwOffset	= pti->value*86400;	break;
	case 4:	break;//月
	default: return 0;		//未知类型
	}
	if((0 == dwOffset) && (0 == pti->unit))
		dwOffset = 1;	//黑龙江主站会按照0秒间隔来抄读时间范围内的所有数据
	else if((dwOffset == 0)&&(pti->unit != 4))
		return 1;
	DATETIME_S_Time(pStartTime,&tTimeS,TD12);
	DATETIME_S_Time(pEndTime,&tTimeE,TD12);
	dwTime	= Time2Sec(&tTimeS);
	dwTime2	= Time2Sec(&tTimeE);
	if( dwTime2 > Time2Sec(&tNowTime) ) //结束时间大于当前时间
		dwTime2 = Time2Sec(&tNowTime);
	if(pti->unit == 4)
	{
		tTimeS.Day	= 1;
		tTimeS.Hour	= 0;
		tTimeS.Min	= 0;
		tTimeS.Sec	= 0;
		if(dwTime < dwTime2)
		{
			dwTmp	= (tTimeE.wYear-tTimeS.wYear)*12;
			if(tTimeE.Mon >= tTimeS.Mon)
				dwTmp	+= tTimeE.Mon-tTimeS.Mon;
			else
				dwTmp	= dwTmp+tTimeE.Mon-tTimeS.Mon;
			wNum	= (uint16)dwTmp;			
		}
	}
	else
	{
		dwTime	= ((dwTime+dwOffset-1)/dwOffset)*dwOffset;//规整时间
		if(dwTime < dwTime2)
		{
			dwTmp	= (dwTime2-dwTime+dwOffset-1)/dwOffset;	
			if((1 == dwOffset) && (0 == pti->unit))
				wNum = (uint16)min(dwTmp, 255);		//间隔1秒时设置上限
			else
				wNum	= (uint16)dwTmp;
		}
	}
	return wNum;
}

BOOL get_data_content(uint32 oad,uint8 *pSrcData,uint8 *pData,uint16 *wTmp)
{
uint16 wLen = 0,i,wIdx = 3;
uint32 dwOad;
TTime tTime;
DATETIME_S dTime;
uint8 byNum;// = pSrcData[3];
uint32 dwNum = 0,dwNum2,dwTmp = 0;

	if(pSrcData[0]==0) return FALSE;
	dwTmp = gdw698Buf_Num(&pSrcData[wIdx],&dwNum,TD12);//表达记录数的时候是多个字节
	byNum = (uint8)dwNum;
	wIdx += (uint16)dwTmp;
	for (i=0;i<byNum;i++)
	{
		if(pSrcData[wIdx]==0)
			wIdx+=1;
		else if(pSrcData[wIdx]==1)
			wIdx+=5;
		else
			return FALSE;
		dwOad = (uint32)(MDW(pSrcData[wIdx],pSrcData[wIdx+1],pSrcData[wIdx+2],pSrcData[wIdx+3]));
#if ECU
		wIdx += sizeof(OAD);
#else
		wIdx += sizeof(OAD)+1;
#endif
		if( oad == dwOad )
		{
			dwTmp = gdw698Buf_Num(&pSrcData[wIdx],&dwNum,TD12);
			if(dwNum)
			{
				memcpy(&pData[wLen],&pSrcData[wIdx+dwTmp],dwNum);
				wLen	+= (uint16)dwNum;
				*wTmp	= (uint16)dwNum;
				wIdx	+= (uint16)(dwNum+dwTmp);
			}
			else
			{
				pData[wLen++] = pSrcData[wIdx];
				 *wTmp = 1;
			}
			return TRUE;
		}
		else if(((oad&0xFFFFFF00)==(dwOad&0xFFFFFF00)) && LLBYTE(oad) && (LLBYTE(dwOad)==0) )//新增,如果查询分相,则按照分相回复
		{
			uint16 wNum=0;
			uint8 byOffset = LLBYTE(oad)&0xF;
			dwTmp = gdw698Buf_Num(&pSrcData[wIdx],&dwNum,TD12);
			if(dwNum)
			{
				wIdx += (uint16)dwTmp;
				if((pSrcData[wIdx]==(uint8)dt_array)||(pSrcData[wIdx]==(uint8)dt_structure))//数组
				{
					if(get_X_data_of_buf(&pSrcData[wIdx],byOffset,&pData[wLen],&wNum))
					{
						dwNum2 = wNum;
					}
					else
					{
						pData[wLen++] = (uint8)dt_null;//在数组中找不到,填空
						dwNum2 = 1;
					}
				}
				else
				{
					memcpy(&pData[wLen],&pSrcData[wIdx],dwNum);
					dwNum2 = dwNum;
				}
				wLen += (uint16)dwNum2;
				*wTmp = (uint16)dwNum2;
				wIdx += (uint16)(dwNum);
			}
			else
			{
				pData[wLen++] = pSrcData[wIdx];
				 *wTmp = 1;
			}
			return TRUE;
		}
		else
		{
			dwTmp = gdw698Buf_Num(&pSrcData[wIdx],&dwNum,TD12);
			wIdx += (uint16)(dwTmp+dwNum);
		}
	}
	if(i>=byNum)
	{
		if(pSrcData[wIdx++] ==0 )
			return FALSE;
		switch(oad)
		{
		case 0x60400200://采集启动时标
			pData[wLen++]	= (uint8)dt_datetime_s;
			Sec2Time(MDW(pSrcData[wIdx],pSrcData[wIdx+1],pSrcData[wIdx+2],pSrcData[wIdx+3]),&tTime);
			DATETIME_S_Time(&dTime,&tTime,TD21);
			wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
			*wTmp	= wLen;
			return TRUE;
		case 0x60410200://采集结束时标
			pData[wLen++]	= (uint8)dt_datetime_s;
			Sec2Time(MDW(pSrcData[wIdx+4],pSrcData[wIdx+5],pSrcData[wIdx+6],pSrcData[wIdx+7]),&tTime);
			DATETIME_S_Time(&dTime,&tTime,TD21);
			wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
			*wTmp	= wLen;
			return TRUE;
		case 0x60420200://采集存储时标
			pData[wLen++]	= (uint8)dt_datetime_s;
			Sec2Time(MDW(pSrcData[wIdx+8],pSrcData[wIdx+9],pSrcData[wIdx+10],pSrcData[wIdx+11]),&tTime);
			DATETIME_S_Time(&dTime,&tTime,TD21);
			wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
			*wTmp	= wLen;
			return TRUE;
		}
	}
	return FALSE;
}

uint16 MakeFileCrc16(char *szFileName)
{
TGetFileLen FL;
TFileRead FR;
uint32 dwFileLen;
uint32 dwDataLen;
uint32 dwIndex;
uint16 wCRC = 0xFFFF;
uint8 Buf[4096]={0};

	FL.iszName = szFileName;
	if (GetFileLen(&FL))
	{
		dwFileLen = FL.odwLen;
		FR.iszName = szFileName;
		FR.ipvBuf = Buf;
		FR.idwOffset = 0;
		FR.idwBufLen = sizeof(Buf);
		do 
		{
			if(FileRead(&FR) == 0)
			{
				dwDataLen = FR.odwReadLen;
				if(dwDataLen == 0)
					break;
				FR.idwOffset += dwDataLen;
				for(dwIndex=0;dwIndex<dwDataLen;dwIndex++)
				{
					wCRC = (wCRC>>8) ^ fcstab[(wCRC ^ Buf[dwIndex]) & 0xFF];
					//wCRC ^= 0xFFFF; 
				}
			}
			else
				break;
		} while(FR.idwOffset < dwFileLen);

		wCRC ^= 0xFFFF;
	}
	return wCRC;
}

