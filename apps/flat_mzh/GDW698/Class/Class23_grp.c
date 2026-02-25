///////////////////////////////////////////////////////////////
//	文 件 名 :Class_grp.c
//	文件功能 :总加组接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月13日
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

uint16 Class23_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;
uint32 dwNum=0;
uint8 i,byGRPNo=LOBYTE(oi);

	*bNext	= FALSE;
	if(byGRPNo==0) return 0;
	//判断该参数是否有效
	switch(LHBYTE(oadd))
	{
	case 1: //逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2://总加配置表
		{
			OOP_TGSETS_T cfg={0};
			DB_Read_Normal(0,0x23000200+(byGRPNo<<16),&cfg,sizeof(OOP_TGSETS_T));
			pData[wLen++] = dt_array;
			if(cfg.nNum > OOP_MAX_TGSETS)
				cfg.nNum	= 0;
			dwNum	= cfg.nNum;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD21);
			for(i=0;i<cfg.nNum;i++)
			{
				pData[wLen++] = dt_structure;
				pData[wLen++] = 3;
				pData[wLen++] = dt_TSA;
				wLen	+= gdw698buf_TSA(&pData[wLen],&cfg.tg[i].add,TD21,TRUE);
				pData[wLen++] = dt_enum;
				pData[wLen++]	= cfg.tg[i].tgFlag;
				pData[wLen++] = dt_enum;
				pData[wLen++]	= cfg.tg[i].opFlag;
			}
		}
		break;
	case 18: //换算及单位
		{
			uint8 unit[10]={27,31,27,31,33,35,33,35,33,27};
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 10;
			for(i=0;i<10;i++)
			{
				pData[wLen++]	= dt_Scaler_Unit;
				if((i < 4)||(i == 9))
					pData[wLen++]	= (uint8)(-1);
				else
					pData[wLen++]	= (uint8)(-4);
				pData[wLen++]	= unit[i];
			}
		}
		break;
	default:
		break;
	}
	if(wLen)
	{
		if(LLBYTE(oadd))
		{
			if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
				wLen	= 0;
		}
	}
	return wLen;
}

BOOL Class23_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;
uint32 dwTmp;
uint8 byGRPNo=LOBYTE(oi);
uint8 Buf[200];
uint8 *pBuf;
BOOL bNext;

	if((uint8)(byGRPNo-1) >= MAX_GRP_NUM)
		return FALSE;
	if(LLBYTE(oadd))
	{
		if(Class23_Get(oadd,0,pData,200,&bNext) == 0)
			return FALSE;
		if(!set_X_data_of_buf(pData,LLBYTE(oadd),Buf))
			return FALSE;
		pBuf	= Buf;
	}
	else
		pBuf	= pData;
	switch(LHBYTE(oadd))
	{
	case 2: //总加配置表
		//先清空后加
		Class23_action(MDW2(oi,0x100),pBuf,pBuf,&dwTmp);
		if(!Class23_action(MDW2(oi,0x400),pBuf,pBuf,&dwTmp))
		{
			*rc	= dar_type_unmatched;
			return FALSE;
		}
		break;
	case 13://总加组滑差时间周期
		if(pBuf[wLen++] != dt_unsigned)
		{
			*rc	= dar_type_unmatched;
			return FALSE;
		}
		{
			TGRPCtrlPara para={0};
			SM_P(MPV_GVARS);
			DB_Read_Normal(MW(0x23,byGRPNo), 0x80000000, &para, sizeof(TGRPCtrlPara));			
			para.byHCTime	= pBuf[wLen];
			DB_Write_Normal(MW(0x23,byGRPNo), 0x80000000, &para, sizeof(TGRPCtrlPara));
			SM_V(MPV_GVARS);
		}
		break;
	case 14://总加组功控轮次配置
	case 15://总加组电控轮次配置
		if((pBuf[wLen] != dt_bit_string) && (pBuf[wLen+1] != 8))
		{
			*rc	= dar_type_unmatched;
			return FALSE;
		}
		wLen	+= 2;
		{
			TGRPCtrlPara para={0};
			SM_P(MPV_GVARS);
			DB_Read_Normal(MW(0x23,byGRPNo), 0x80000000, &para, sizeof(TGRPCtrlPara));			
			if(LHBYTE(oadd) == 14)
			{
				gdw698buf_Bit8Str(&pBuf[wLen],&para.byPKLCFlag,TD12);
			}
			else
			{
				gdw698buf_Bit8Str(&pBuf[wLen],&para.byDKLCFlag,TD12);
			}
			DB_Write_Normal(MW(0x23,byGRPNo), 0x80000000, &para, sizeof(TGRPCtrlPara));
			SM_V(MPV_GVARS);
		}
		break;
	}
	*rc	= dar_success;
	return TRUE;
}
//..oadd 对应总加组，如 23010200
//..oi	 对应0x8103: //时段功控 0x8104: //厂休功控  0x8105: //营业报停控  0x8106: //当前功率下浮控 0x8107: //购电控  0x8108: //月电控

void Del_Grp_Ctr_Para(uint8 byGRPNo)//..总加组参数全清 需评估
{
	TGRPCtrlPara cfg={0};
	GB698_GRP_CFG *pCfg=pGetGrpCfg(byGRPNo);
	SM_P(MPV_GVARS);	
	DB_Write_Normal(MW(0x23,byGRPNo), 0x80000000, &cfg, sizeof(TGRPCtrlPara));
	memset(&pCfg->tGRPPara,0,sizeof(TGRPCtrlPara));
	SM_V(MPV_GVARS);
}
BOOL Class23_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint16 wLen=0,i=0,j=0;
uint32 dwNum=1;
uint8 byGRPNo=HLBYTE(oadd);
OOP_TGSETS_T cfg = {0};
TSA tmpSa1={0},tmpSa2={0};

	if(NULL != poutLen)
		*poutLen	= 0;
	if((uint8)(byGRPNo-1)>=MAX_GRP_NUM)
		return FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://清空总加配置单元
		{//..清总加组配置单元前清相关控制参数
			Del_Grp_Ctr_Para(byGRPNo);
		}
		DB_Write_Normal(0,0x23000200+(byGRPNo<<16),&cfg,sizeof(OOP_TGSETS_T));
		break;
	case 4://批量添加总加配置单元
		if(pData[wLen++] != dt_array)
			return FALSE;
		wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD12);
	case 3://添加一个总加配置单元
		DB_Read_Normal(0,0x23000200+(byGRPNo<<16),&cfg,sizeof(OOP_TGSETS_T));
		if(cfg.nNum > OOP_MAX_TGSETS)
			cfg.nNum	= 0;
		for(i=0;i<dwNum;i++)
		{
			if(cfg.nNum	== OOP_MAX_TGSETS)
				break;
			if((pData[wLen] != dt_structure)
				|| (pData[wLen+1] != 3))
				return FALSE;
			wLen	+= 2;
			if(pData[wLen++] != dt_TSA)
				return FALSE;
			wLen	+= gdw698buf_TSA(&pData[wLen],&tmpSa1,TD12,TRUE);
			memcpy(&cfg.tg[cfg.nNum].add,&tmpSa1,sizeof(TSA));
			cfg.tg[cfg.nNum].opFlag	= 0;
			cfg.tg[cfg.nNum].tgFlag	= 0;
			if((pData[wLen] != dt_enum) || (pData[wLen+2] != dt_enum))
				return FALSE;
			if(pData[wLen+1])
				cfg.tg[cfg.nNum].tgFlag = BIT0;
			if(pData[wLen+3])
				cfg.tg[cfg.nNum].opFlag = BIT0;
			wLen	+= 4;
			for(j=0;j<cfg.nNum;j++)
			{
				memcpy(&tmpSa2,&cfg.tg[j].add,sizeof(TSA));
				if(comp_TSA_addr(&tmpSa2,&tmpSa1) == 0)
				{
					cfg.tg[j].tgFlag	= cfg.tg[cfg.nNum].tgFlag;
					cfg.tg[j].opFlag	= cfg.tg[cfg.nNum].opFlag;
				}
			}
			cfg.nNum++;

		}
		DB_Write_Normal(0,0x23000200+(byGRPNo<<16),&cfg,sizeof(OOP_TGSETS_T));
		break;
	case 5://删除一个总加配置单元
		{
			TSA sa;
			uint16 j;
			if(pData[wLen++] != dt_TSA)
				return FALSE;
			wLen	+= gdw698buf_TSA(&pData[wLen],&sa,TD12,TRUE);
			if( !DB_Read_Normal(0,0x23000200+(byGRPNo<<16),&cfg,sizeof(OOP_TGSETS_T)) )
				return FALSE;
			if(cfg.nNum > OOP_MAX_TGSETS)
				cfg.nNum	= OOP_MAX_TGSETS;
			for(i=0;i<cfg.nNum;i++)
			{
				if(comp_TSA_addr(&sa,&cfg.tg[i].add) == 0)
				{
					for(j=i+1;j<cfg.nNum;j++)
						memcpy(&cfg.tg[j-1].add,&cfg.tg[j].add,sizeof(TSA));
					cfg.nNum--;
					DB_Write_Normal(0,0x23000200+(byGRPNo<<16),&cfg,sizeof(OOP_TGSETS_T));
					break;
				}
			}
		}
		break;
	}
	return TRUE;
}

