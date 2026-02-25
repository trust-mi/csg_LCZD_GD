///////////////////////////////////////////////////////////////
//	文 件 名 :Class9_frz.c
//	文件功能 :交流采样、脉冲、总加组
//	作    者 : 蒋剑跃
//	创建时间 : 2017年9月18日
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
#include "../SGDW698/SGDW698.h"
extern uint8 get_logic_addr(void);

void sys_AddFrzCfgBatch(uint32 oad_index,OOP_FROZENSETS_T *pFrzPara, OOP_FROZENOBJ_T *pFrzcfg)
{
uint16 i;

	for(i=0;(i<pFrzPara->nNum);i++)
	{
		if(pFrzcfg->oad.value == pFrzPara->objs[i].oad.value)
		{//替换
			memcpy(&pFrzPara->objs[i],pFrzcfg,sizeof(OOP_FROZENOBJ_T));
			return;
		}
	}

	if (i>=pFrzPara->nNum && (pFrzPara->nNum<OOP_MAX_FROZENOBJ))
	{//新加
		memcpy(&pFrzPara->objs[i],pFrzcfg,sizeof(OOP_FROZENOBJ_T));
		pFrzPara->nNum++;
	}
}

void sys_AddFrzCfg(uint32 oad_index,OOP_FROZENOBJ_T *pFrzcfg)
{
	uint16 i;
	OOP_FROZENSETS_T para={0};
	uint8 byLogicNo=get_logic_addr();

	Dbase_ReadNormal(byLogicNo,0,oad_index,&para,sizeof(OOP_FROZENSETS_T));
	if (para.nNum > OOP_MAX_FROZENOBJ)
		para.nNum = OOP_MAX_FROZENOBJ;
	for(i=0;(i<para.nNum);i++)
	{
		if(pFrzcfg->oad.value == para.objs[i].oad.value)
		{//替换
			memcpy(&para.objs[i],pFrzcfg,sizeof(OOP_FROZENOBJ_T));
			Dbase_WriteNormal(byLogicNo,0,oad_index, &para,sizeof(OOP_FROZENSETS_T));
			return;
		}
	}

	if (i>=para.nNum && (para.nNum<OOP_MAX_FROZENOBJ))
	{//新加
		memcpy(&para.objs[i],pFrzcfg,sizeof(OOP_FROZENOBJ_T));
		para.nNum++;
		Dbase_WriteNormal(byLogicNo,0,oad_index, &para,sizeof(OOP_FROZENSETS_T));		
	}
}

void sys_DelFrzCfg(uint32 oad_index,uint32 frzOAD)
{
	uint16 i,j;
	OOP_FROZENSETS_T para={0};
	uint8 byLogicNo=get_logic_addr();

	Dbase_ReadNormal(byLogicNo,0,oad_index, &para,sizeof(OOP_FROZENSETS_T));
	if (para.nNum > OOP_MAX_FROZENOBJ)
		para.nNum = OOP_MAX_FROZENOBJ;

	for(i=0; i<para.nNum; i++)
	{
		if(frzOAD == para.objs[i].oad.value)
		{
			for (j=(i+1); j<para.nNum; j++)
			{
				memcpy(&para.objs[j-1],&para.objs[j],sizeof(OOP_FROZENOBJ_T));
			}
			para.nNum--;
			Dbase_WriteNormal(byLogicNo,0,oad_index, &para,sizeof(OOP_FROZENSETS_T));
		}
	}
}

void sys_ClrFrzCfg(uint32 oad_index)
{
OOP_FROZENSETS_T para={0};
uint8 byLogicNo=get_logic_addr();

	Dbase_WriteNormal(byLogicNo,0,oad_index, &para,sizeof(OOP_FROZENSETS_T));	
}

uint16 gdw698Buf_FrzCfg(uint8 *pBuf,OOP_FROZENOBJ_T *pcfg,TRANS_DIR td)
{
uint32 dwTMMP;
uint16 wLen=0,wTMMP;

	switch(td)
	{
	case TD12:
		memset(pcfg,0,sizeof(OOP_FROZENOBJ_T));
		if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 3))
			return 0xFFFF;
		wLen	+= 2;
		if(pBuf[wLen++] != dt_long_unsigned)
			return 0xFFFF;
		wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
		pcfg->nPeriod  = wTMMP;
		if(pBuf[wLen++] != dt_OAD)
			return 0xFFFF;
		wLen	+= gdw698buf_OAD(&pBuf[wLen],&dwTMMP,TD12);
		pcfg->oad.value      = dwTMMP;
		if(pBuf[wLen++] != dt_long_unsigned)
			return 0xFFFF;
		wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
		pcfg->nDepth = wTMMP;
		break;
	case TD21:
		pBuf[wLen++]	= dt_structure;
		pBuf[wLen++]	= 3;
		pBuf[wLen++]	= dt_long_unsigned;
		wTMMP   = pcfg->nPeriod;
		wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD21);
		pBuf[wLen++]	= dt_OAD;
		dwTMMP  = pcfg->oad.value;
		wLen	+= gdw698buf_OAD(&pBuf[wLen],&dwTMMP,TD21);
		pBuf[wLen++]	= dt_long_unsigned;
		wTMMP   = pcfg->nDepth;
		wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD21);
		break;
	}
	return wLen;
}

uint16 _Class9_3_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{//读冻结配置
uint16 oi=HIWORD(oadd);
uint16 wLen=0;
uint32 dwNum,i;
uint8 byLogicNo=get_logic_addr();

	switch(oi)
	{
	case 0x5002://分钟冻结
	case 0x5003://小时冻结
	case 0x5004://日冻结
	case 0x5005://结算日冻结
	case 0x5006://月冻结
		{
			OOP_FROZENSETS_T  cfg={0};			
			Dbase_ReadNormal(byLogicNo,0,oadd, &cfg,sizeof(OOP_FROZENSETS_T));
			dwNum	= cfg.nNum;
			if(dwNum > OOP_MAX_FROZENOBJ)
				dwNum	= OOP_MAX_FROZENOBJ;
			pData[wLen++]	= dt_array;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD21);
			for(i=0;i<dwNum;i++)
				wLen	+= gdw698Buf_FrzCfg(&pData[wLen],&cfg.objs[i],TD21);
		}
		break;
	default:
		pData[wLen++]	= dt_array;
		pData[wLen++]	= 0;
		break;
	}
	return wLen;
}

uint16 Class9_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1:	wLen	= Classx_1_get(HIWORD(oadd),pData);		break;
	case 3://冻结关联属性表
		wLen	= _Class9_3_Get(oadd&0xFFFFFF00,dwOffset,pData,dwMaxBufLen,bNext);
		break;
	}
	if(wLen && LLBYTE(oadd))
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

static uint16 _get_curv_frz_Interval(uint32 dwOAD,OOP_PCSD_T *pRCSD)
{
uint16 i,j,wInterval=15;
OOP_FROZENSETS_T cfg;
uint8 byLogicNo=get_logic_addr();

	if (!Dbase_ReadNormal(byLogicNo,0,0x50020300, &cfg,sizeof(OOP_FROZENSETS_T)))
		return wInterval;
	if(HIWORD(dwOAD) == 0x5003)
		wInterval	= 60;
	if( (HIWORD(dwOAD) == 0x5004) || (HIWORD(dwOAD) == 0x5005) )
		wInterval	= 1440;	
	for(i=0;i<pRCSD->nNum;i++)
	{		
		if(pRCSD->cols[i].choice)
			continue;
		for(j=0;j<cfg.nNum;j++)
		{
			if(pRCSD->cols[i].oad.value == cfg.objs[j].oad.value)
			{
				if(cfg.objs[j].nPeriod)
					wInterval	= cfg.objs[j].nPeriod;
				return wInterval;
			}
		}
	}
	return wInterval;
}

BOOL Class9_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen)
{//读冻结历史数据
uint8 byLogic = 0,byColNum=1;
uint16 wLen=0,i=0,ii,iii,wNum=0,oi=HIWORD(oadd),wTmp,wTmp2,wOldLen;
uint32 dwMaxLen=*pdwBufLen,dwTmp;
uint8 Buf[518];
uint8 tmpData[518];
TTime tTime;
DATETIME_S sTime={0},sTimeList[4]={0};
uint16 PointList[4]={0};
TI ti={0},tiList[4]={0};
BOOL bFrameLimit = FALSE;

	pRecRead->byRealNum	= 0;
	pRecRead->bNext	= FALSE;	
	if(LHBYTE(oadd) != 2)
		return FALSE;
	byLogic = (uint8)(get_logic_addr());	
	switch(pRecRead->rsdd.choice)
	{
	default: return FALSE;
	case 1:	
		if((pRecRead->rsdd.sel1.value.type == dt_datetime_s)
			&&(pRecRead->rsdd.sel1.oad.value == 0x20210200))
		{
			PointList[0]	= 1;
			memcpy(&sTimeList[0],&pRecRead->rsdd.sel1.value.tmVal,sizeof(DATETIME_S));
		}
		break;
	case 2://分钟、时、日、月(指定时间间隔)
		if((pRecRead->rsdd.sel2.from.type == dt_datetime_s)
			&&(pRecRead->rsdd.sel2.to.type == dt_datetime_s)
			&&((pRecRead->rsdd.sel2.span.type == dt_TI)||(pRecRead->rsdd.sel2.span.type == dt_null))
			&&(pRecRead->rsdd.sel2.oad.value == 0x20210200))
		{		
			memcpy(&sTimeList[0],&pRecRead->rsdd.sel2.from.tmVal,sizeof(DATETIME_S));
			if(pRecRead->rsdd.sel2.span.type == dt_null)
				memset(&tiList[0],0,sizeof(TI));
			else
				memcpy(&tiList[0],&pRecRead->rsdd.sel2.span.ti,sizeof(TI));
			if(tiList[0].value == 0)
			{
				if((oi == 0x5002)||(oi == 0x5003))
				{
					tiList[0].unit	= 1;
					tiList[0].value	= _get_curv_frz_Interval(oadd,&pRecRead->rcsdd);
				}
				else if(oi == 0x5004 || oi == 0x5005)
				{
					tiList[0].unit	= 3;
					tiList[0].value= 1;
				}
				else if(oi == 0x5006)
				{
					tiList[0].unit	= 4;
					tiList[0].value= 1;
				}
			}
			PointList[0]	= GetTimePointNum(&sTimeList[0],&pRecRead->rsdd.sel2.to.tmVal,&tiList[0]);			
		}		
		break;
	case 3://分钟、时、日、月(指定时间间隔) 2的组形势
		for(i=0;(i<4)&&(i<pRecRead->rsdd.sel3.nNum);i++)
		{
			if((pRecRead->rsdd.sel3.item[i].from.type == dt_datetime_s)
				&&(pRecRead->rsdd.sel3.item[i].to.type == dt_datetime_s)
				&&((pRecRead->rsdd.sel3.item[i].span.type == dt_TI)||(pRecRead->rsdd.sel3.item[i].span.type == dt_null))
				&&(pRecRead->rsdd.sel3.item[i].oad.value == 0x20210200))
			{		
				memcpy(&sTimeList[i],&pRecRead->rsdd.sel3.item[i].from.tmVal,sizeof(DATETIME_S));
				if(pRecRead->rsdd.sel3.item[i].span.type == dt_null)
					memset(&tiList[i],0,sizeof(TI));
				else
					memcpy(&tiList[i],&pRecRead->rsdd.sel3.item[i].span.ti,sizeof(TI));
				if(tiList[i].value == 0)
				{
					if((oi == 0x5002)||(oi == 0x5003))
					{
						tiList[i].unit	= 1;
						tiList[i].value	= _get_curv_frz_Interval(oadd,&pRecRead->rcsdd);
					}
					else if(oi == 0x5004 || oi==0x5005)
					{
						tiList[i].unit	= 3;
						tiList[i].value= 1;
					}
					else if(oi == 0x5006)
					{
						tiList[i].unit	= 4;
						tiList[i].value= 1;
					}
				}
				PointList[i]	= GetTimePointNum(&sTimeList[i],&pRecRead->rsdd.sel3.item[i].to.tmVal,&tiList[i]);				
			}		
		}
		byColNum	= (uint8)i;
		break;	
	case 9: 		
		GetTime(&tTime);
		if((oi == 0x5002)||(oi == 0x5003))
		{//曲线冻结
			uint16 wInterval=_get_curv_frz_Interval(oadd,&pRecRead->rcsdd);
			if( wInterval ==0 )
				wInterval	= 15;
			dwTmp	= (Time2Min(&tTime)/wInterval)*wInterval;
			Min2Time(dwTmp,&tTime);
			PointList[0]	= 1;
		}
		else if((oi == 0x5004) || (oi == 0x5005))
		{//日冻结
			dwTmp	= (Time2Min(&tTime)/1440)*1440;
			if(pRecRead->rsdd.sel9.nLast > 1)
				dwTmp	-= (pRecRead->rsdd.sel9.nLast-1)*1440;
			Min2Time(dwTmp,&tTime);
			PointList[0]	= 1;			
		}
		else if(oi == 0x5006)
		{//月冻结			
			tTime.Day	= 1;
			tTime.Hour	= 0;
			tTime.Min	= 0;
			tTime.Sec	= 0;
			if(pRecRead->rsdd.sel9.nLast > 1)
			{
				for(i=0;i<(pRecRead->rsdd.sel9.nLast-1);i++)
				{
					tTime.Mon--;
					if(tTime.Mon == 0)
					{
						tTime.Mon	= 12;
						tTime.wYear--;
					}
				}
			}
			PointList[0]	= 1;
		}
		DATETIME_S_Time(&sTimeList[0],&tTime,TD21);
		break;//日、月冻结（最近几次）
	}
	for(i=0;i<byColNum;i++)
	{//只有选择方法3才有多个
		memcpy(&sTime,&sTimeList[i],sizeof(DATETIME_S));
		memcpy(&ti,&tiList[i],sizeof(TI));
		for(ii=0;ii<PointList[i];ii++)
		{
			if(wNum >= pRecRead->offset)
			{
				DATETIME_S_Time(&sTime,&tTime,TD12);
				wTmp2	= 0;
				wOldLen	= wLen;
				for(iii=0;iii<pRecRead->rcsdd.nNum;iii++)
				{						
					if(pRecRead->rcsdd.cols[iii].choice)
						continue;
					wTmp	= sizeof(Buf);
					if((oi == 0x5002)||(oi == 0x5003))
					{//曲线						
						if(get_record_data(byLogic,REQ_CURV,0,&tTime,&tTime,pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],&wTmp))
						{
							if(get_data_content(pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],tmpData,&wTmp))
							{
								wTmp2++;
							}
							else
							{
								wTmp = 1;
								tmpData[0] = dt_null;
							}

						}
						else
						{
							wTmp = 1;
							tmpData[0] = dt_null;
						}
					}
					else if(oi == 0x5004 || oi==0x5005)
					{//日冻结数据	
						uint8 byClass = 0;
						if( !oi2class( HIWORD(pRecRead->rcsdd.cols[iii].oad.value),&byClass) )
						{
							wTmp = 1;
							tmpData[0]	= dt_null;
							wTmp2++;
						}
						else
						{
							if(get_record_data(byLogic,REQ_DFRZ,0,&tTime,&tTime,pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],&wTmp))
							{
								if(get_data_content(pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],tmpData,&wTmp))
								{
									wTmp2++;
								}
								else
								{
									wTmp = 1;
									tmpData[0] = dt_null;
								}
							}
							else
							{
								wTmp = 1;
								tmpData[0] = dt_null;
							}
						}
					}
					else if(oi == 0x5006)
					{//月冻结数据
						wTmp	= sizeof(Buf);
						if(get_record_data(byLogic,REQ_MFRZ,0,&tTime,&tTime,pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],&wTmp))
						{
							if(get_data_content(pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],tmpData,&wTmp))
							{
								wTmp2++;
							}
							else
							{
								wTmp = 1;
								tmpData[0] = dt_null;
							}
						}
						else
						{
							wTmp = 1;
							tmpData[0] = dt_null;
						}
					}
					if((wLen + wTmp) > dwMaxLen)
					{
						bFrameLimit = TRUE;
						break;
					}
					else if(wTmp > 0)
					{
						memcpy(&pData[wLen], tmpData, wTmp);
						wLen += wTmp;
					}
				}
				if(bFrameLimit)
				{
					pRecRead->bNext	= TRUE;
					wLen	= wOldLen;	
					break;
				}
				else if(wTmp2)
				{
					pRecRead->byRealNum++;
				}
				else
				{
					wLen	= wOldLen;	
				}
			}
			wNum++;
			if(pRecRead->byRealNum>=127)
			{
				pRecRead->bNext	= TRUE;
				break;
			}
			else
				AddTime(&sTime,1,&ti,&sTime);
		}
	}	
	*pdwBufLen	= wLen;
	return (wLen != 0);	
}

BOOL Class9_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint32 dwNum,dwLen=0,i,dwTmp;
uint8 byLogicNo=get_logic_addr();

	if(LHBYTE(oadd) == 3)
	{
		OOP_FROZENOBJ_T cfg={0};
		OOP_FROZENSETS_T para={0};
		if(pData[dwLen++] != dt_array)
		{
			*rc	= dar_type_unmatched;
			return FALSE;
		}
		dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwTmp	= gdw698Buf_FrzCfg(&pData[dwLen],&cfg,TD12);
			if(dwTmp == 0xFFFF)
			{
				*rc	= dar_type_unmatched;
				return FALSE;
			}
			dwLen	+= dwTmp;
			sys_AddFrzCfgBatch(oadd,&para,&cfg);
		}
		if (!Dbase_WriteNormal(byLogicNo,0,oadd, &para,sizeof(OOP_FROZENSETS_T)))
		{
			*rc	= dar_read_write_denied;
			return FALSE;
		}
		*rc	= dar_success;
		return TRUE;
	}
	else
		*rc	= dar_read_write_denied;
	return FALSE;
}

BOOL Class9_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint16 wLen=0;
uint16 oi=HIWORD(oadd);
BOOL bRc=TRUE;
uint8 byLogicNo=get_logic_addr();

	*poutLen	= 0;
	switch(LHBYTE(oadd))
	{
	case 4: //添加一个冻结对象属性
		{
			OOP_FROZENOBJ_T cfg={0};
			if(gdw698Buf_FrzCfg(pData,&cfg,TD12) == 0xFFFF)
				return FALSE;
			sys_AddFrzCfg(MDW2(oi,0x0300),&cfg);
		}
		break;
	case 5: //删除一个冻结对象属性
		{
			uint32 frzoadd;
			if(pData[wLen++] != dt_OAD)
				return FALSE;
			gdw698buf_OAD(&pData[wLen],&frzoadd,TD12);
			sys_DelFrzCfg(MDW2(oi,0x0300),frzoadd);
		}
		break;
	case 7: //批量添加冻结对象属性
		{
			uint32 wNum,i,wTmp;
			OOP_FROZENOBJ_T cfg;
			OOP_FROZENSETS_T para={0};
			Dbase_ReadNormal(byLogicNo,0,MDW2(oi,0x0300),&para,sizeof(OOP_FROZENSETS_T));
			if(pData[wLen++] != dt_array)
				return FALSE;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&wNum,TD12);
			for(i=0;i<wNum;i++)
			{
				wTmp	= gdw698Buf_FrzCfg(&pData[wLen],&cfg,TD12);
				if(wTmp == 0xFFFF)
					return FALSE;
				wLen	+= (uint16)wTmp;
				sys_AddFrzCfgBatch(MDW2(oi,0x0300),&para,&cfg);
			}
			if (!Dbase_WriteNormal(byLogicNo,0,MDW2(oi,0x0300),&para,sizeof(OOP_FROZENSETS_T)))
				return FALSE;
		}
		break;
	case 8: //清除关联对象属性表
		sys_ClrFrzCfg(MDW2(oi,0x0300));
		break;
	}
	return bRc;
}

