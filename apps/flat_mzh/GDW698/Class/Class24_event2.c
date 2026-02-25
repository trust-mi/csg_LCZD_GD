///////////////////////////////////////////////////////////////
//	文 件 名 :Class24_event2.c
//	文件功能 :7.3.24　分项事件对象接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月22日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 :(目前只支持事件是否上报的读写)
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"
#include "../SGDW698/SGDW698.h"
extern uint8 get_logic_addr(void);
extern void get_csd_T(uint8 *pBuf,OOP_PCSD_T *pcsd);

uint16 _Class24_2_get(uint32 oadd,uint8 *pData)
{
OOP_OADS_T para={0};
uint32 dwTMMP;
uint16 wLen=0;
uint8 byI,byLogicNo=get_logic_addr();

	Dbase_ReadNormal(byLogicNo,0,oadd,&para,sizeof(OOP_OADS_T));
	if (para.nNum > OOP_MAX_EVT_OADS)
		para.nNum = OOP_MAX_EVT_OADS;
	pData[wLen++]	= dt_array;
	pData[wLen++]	= (uint8)(para.nNum);
	for (byI=0;byI<para.nNum;byI++)
	{
		pData[wLen++]	= dt_OAD;
        dwTMMP  = para.oad[byI].value;
		wLen	+= gdw698buf_OAD(&pData[wLen],&dwTMMP,TD21);
	}
	return wLen;
}

uint16 _Class24_5_get(uint32 oadd,uint8 *pData)
{//配置参数
uint16 wLen=0;
uint8 byLogicNo=get_logic_addr();

	switch(HIWORD(oadd))
	{
	case 0x3000://电能表失压事件
		{
			OOP_EVTCFG_3000_T cfg={0};
			Dbase_ReadNormal(byLogicNo,0,oadd,&cfg,sizeof(OOP_EVTCFG_3000_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 04;
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.wVUp,TD21);	//电压触发上限 0.1V
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.wVDown,TD21);	//电压恢复下限
			pData[wLen++]	= dt_double_long;
			wLen	+= gdw698Buf_double_long(&pData[wLen],(int32*)&cfg.nADown,TD21);	//电流触发上限
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&cfg.nDelay,TD21);		//判断延时时间s
		}
		break;
	case 0x3001://电能表欠压事件配置
	case 0x3002://电能表过压事件
		{
			OOP_EVTCFG_WD_T cfg={0};
			Dbase_ReadNormal(byLogicNo,0,oadd,&cfg,sizeof(OOP_EVTCFG_WD_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 2;
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.wValue,TD21);	//过压电压触发上限 0.1V
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&cfg.nDelay,TD21);	//判断延时时间s
		}
		break;
	case 0x3003: //电能表断相事件
		{
			OOP_EVTCFG_3003_T  cfg={0};
			Dbase_ReadNormal(byLogicNo,0,oadd,&cfg,sizeof(OOP_EVTCFG_3003_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 03;
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[3],&cfg.wVUp,TD21);	//电压触发上限 0.1V
			pData[wLen++]	= dt_double_long;
			wLen	+= gdw698Buf_double_long(&pData[6],(int32*)&cfg.nAUp,TD21);	//电流触发上限
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[11],&cfg.nDelay,TD21);	//判断延时时间s
		}
		break;
	case 0x3005://电能表过流事件
	case 0x3008://电能表过载
		{
			OOP_EVTCFG_ID_T  cfg={0};
			Dbase_ReadNormal(byLogicNo,0,oadd,&cfg,sizeof(OOP_EVTCFG_ID_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 02;
			pData[wLen++]	= dt_double_long;
			wLen	+= gdw698Buf_double_long(&pData[wLen],(int32*)&cfg.nValue,TD21);	//过电流触发上限
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&cfg.nDelay,TD21);	//判断延时时间s
		}
		break;
	}
	return wLen;
}

uint16 _Class24_6_get(uint32 oad,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint32 dwHanle = 0;
uint8 dataEventBuf[2048];
OOP_EVT_OADS_T para={0};
CSD csdd = {0};
uint16 wLen=0,i=0,wTmpLen=0,wRecNum = 0;
TTime time;

	csdd.choice = 1;
	csdd.road.oadCols.nNum = 0;
	csdd.road.oadMain.value = (oad&0xFFFFFF00);
	csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x20220200;//序号
	csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x201E0200;//发生时间
	csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x20200200;//结束时间
	csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x20240200;//信号源
	csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33000200;//上报状态
	if ( Event_Para_Read(((oad&0xFFFF0000)|0x0200),&para) )
	{//关联属性
		for (i=0;i<min(para.nNum,OOP_MAX_OADS);i++) //20230513 
		{
			csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = para.oad[i].value;
		}
	}
	if( LLBYTE(oad)==0 )
	{//全部事件
		pData[wLen++] = dt_array;
		pData[wLen++] = 0;
	}
	GetTime(&time);
	if ( !gdw698_read_event_record_begin(0,2,0,Time2Sec(&time), &csdd, &dwHanle, &wRecNum) )
		return 0;
	//读文件中事件信息
	for(i=0;i<min(16,wRecNum);i++)
	{
		wTmpLen	= sizeof(dataEventBuf);
		if( !gdw698_read_event_record_step(dwHanle,NULL, dataEventBuf, &wTmpLen) )
			continue;
		if((i+1)!=LLBYTE(oad) && LLBYTE(oad))
			continue;
		if(wLen > dwMaxBufLen) //分帧
			break;
		wTmpLen = ReadOADEvent(&csdd,&pData[wLen],(uint16)dwMaxBufLen,dataEventBuf);
		if(wTmpLen)
		{
			if( LLBYTE(oad)==0 )
				pData[1]++;
			wLen += wTmpLen;
		}
		if(LLBYTE(oad))
			break;
	}
	gdw698_read_event_record_stop(dwHanle);
	return wLen;
}

uint16 _Class24_10_get(uint32 oad,uint8 *pData,uint32 wMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,i=0,wTMP= 0;
uint32 aValue[8] = {0};

	pData[wLen++] = dt_array;
	wTMP = wLen;
	pData[wLen++] = 0;
	switch(oad)
	{
	case 0x3000:
		//dwFlag = BIT0|BIT1;
		for (i=0;i<4;i++)
		{
			if( 0/*ReadSyEvent( i, dwFlag, aValue )*/ )
			{
				pData[wTMP]++;
				pData[wLen++] = dt_structure;
				pData[wLen++] = 2;
				pData[wLen++] = dt_double_long_unsigned;
				wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&aValue[0],TD21);	
				pData[wLen++] = dt_double_long_unsigned;
				wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&aValue[1],TD21);	
			}
		}
		break;
	case 0x3001:
		break;
	}
	return wLen;
}

uint16 _Class24_14_get(uint32 oad,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,i=0,wTMP= 0;
uint32 aValue[8] = {0};

	pData[wLen++] = dt_array;
	wTMP = wLen;
	pData[wLen++] = 0;
	switch(oad)
	{
	case 0x3000:
		//.	dwFlag = BIT2|BIT3;
		for (i=0;i<4;i++)
		{
			if( 0/*ReadSyEvent( i, dwFlag, aValue )*/ )
			{
				DATETIME_S dataTime;
				TTime tTime;
				pData[wTMP]++;
				pData[wLen++] = dt_structure;
				pData[wLen++] = 2;
				pData[wLen++] = dt_datetime_s;
				Min2Time(aValue[0],&tTime);
				DATETIME_S_Time(&dataTime,&tTime,TD21);
				wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dataTime,TD21);	
				pData[wLen++] = dt_datetime_s;
				Min2Time(aValue[1],&tTime);
				DATETIME_S_Time(&dataTime,&tTime,TD21);
				wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dataTime,TD21);	
			}
		}
		break;
	case 0x3001:
		break;
	}
	return wLen;
}

BOOL Class24_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen)
{
uint16 wLen=0,wTmpLen=0,wRecNum=0;
CSD csdd = {0};
uint8 *pRCSD;
uint8 bySelType = 2;
uint16 wI,wCSDNum,wNo=0xFFFF;
uint8 Bufdata[1024]={0};
uint32 dwHanle,dwStartSec,dwEndSec;
TTime tTime;

	pRecRead->byRealNum = 0;
	if(LHBYTE(oadd) == 6 || LHBYTE(oadd) == 7 || LHBYTE(oadd) == 8 || LHBYTE(oadd) == 9)
	{
		if(pRecRead->rsdd.choice == 2)
		{//分钟、时、日、月
			if(pRecRead->rsdd.sel2.oad.value == 0x201E0200)
			{//事件发生时间
				wNo	= 1;
			}
		}
		else if(pRecRead->rsdd.choice == 9)
		{//(最近几次)
			wNo	= pRecRead->rsdd.sel9.nLast;
		}
		if(wNo == 0xFF)
		{
			*pdwBufLen = 0;
			return FALSE;
		}
		if(pRecRead->dwStartTime)
			dwStartSec = pRecRead->dwStartTime;
		if(pRecRead->dwEndTime)
			dwEndSec = pRecRead->dwEndTime;
		else
		{
			GetTime(&tTime);
			dwEndSec = Time2Sec(&tTime)+1;
		}
		pRCSD = Bufdata;
		wCSDNum = (uint16)(pRecRead->rcsdd.nNum);
		csdd.choice = 1;
		csdd.road.oadMain.value = oadd;
		if(wCSDNum)
		{
			csdd.road.oadCols.nNum = wCSDNum;
			for (wI=0;wI<wCSDNum;wI++)
			{
				csdd.road.oadCols.oad[wI].value = pRecRead->rcsdd.cols[wI].oad.value;
			}
			get_csd_T(Bufdata,&pRecRead->rcsdd);
		}
		if ( !gdw698_read_event_record_begin(0,bySelType,dwStartSec,dwEndSec,&csdd,&dwHanle,&wRecNum) )
		{
			*pdwBufLen = 0;
			return FALSE;
		}
		if(wRecNum<wNo)
		{
			*pdwBufLen = 0;
			gdw698_read_event_record_stop(dwHanle);
			return FALSE;
		}
		for (wI=0;wI<wRecNum;wI++)
		{
			wTmpLen	= (uint16)(*pdwBufLen);
			gdw698_read_event_record_step(dwHanle,NULL, &pData[wLen], &wTmpLen);
			if(wNo == (wI+1))
				break;
			else
				continue;
		}
		wLen += ReadEvent(oadd,NULL,dwHanle,&pRecRead->rsdd,pRCSD,&pData[wLen],1024,FALSE);
		gdw698_read_event_record_stop(dwHanle);
		*pdwBufLen = wLen;
		pRecRead->byRealNum++;
	}
	return TRUE;
}

uint16 Class24_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://逻辑名
		wLen = Classx_1_get(oi,pData);
		break;
	case 2:
		wLen = _Class24_2_get(oadd,pData);
		break;
	case 3:
		{
			uint16 m_num = 0,i;
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 4;
			for(i=0;i<4;i++)
			{
				m_num = (uint16)GetOADEventNum((oadd&0xFFFF0000)+((6+i)<<8));
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&m_num,TD21);
			}
		}
		break;
	case 4:
		{
			uint16 max_num=16;
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&max_num,TD21);
		}
		break;
	case 5:	//配置参数
		wLen	= _Class24_5_get(oadd,pData);
		break;
	case 6:
	case 7:
	case 8:
	case 9:
		wLen = _Class24_6_get(oadd,pData,dwMaxBufLen,bNext);
		break;
	case 10:
		wLen = _Class24_10_get(oadd,pData,dwMaxBufLen,bNext);
		break;
	case 14:
		pData[wLen++]	= dt_array;
		pData[wLen++]	= 0;
		break;
	case 11://上报标识
		{
			uint8 byFlag=0;
			DB_Read_Normal(0, oadd, &byFlag,1);
			pData[wLen++]	= dt_enum;
			pData[wLen++]	= byFlag;
		}
		break;
	case 12://有效标识
		{
			bool byFlag=0;
			DB_Read_Normal(0, oadd, &byFlag,1);
			pData[wLen++]	= dt_boolean;
			pData[wLen++]	= (uint8)byFlag;
		}
		break;
	}
	if(wLen && LLBYTE(oadd) && ((LHBYTE(oadd)!=6)) &&
		((LHBYTE(oadd)!=7)) && ((LHBYTE(oadd)!=8)) && ((LHBYTE(oadd)!=9)))
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

DAR _Class24_2_set(uint32 oadd,uint8 *pData)
{
DAR dr=dar_type_unmatched;
uint32 dwNum,dwLen=0,i,dwTmp;
OOP_OADS_T para={0};

	if(pData[dwLen++] != dt_array)
		return dr;
	dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum,TD12);
	if (dwNum > OOP_MAX_EVT_OADS)
		dwNum = OOP_MAX_EVT_OADS;
	para.nNum = dwNum;
	for(i=0;i<dwNum;i++)
	{
		if( pData[dwLen++] != dt_OAD )
			return dar_type_unmatched;
		dwLen	+=	gdw698buf_OAD(&pData[dwLen],&dwTmp,TD12);
		para.oad[i].value	= dwTmp;
	}
	if (DB_Write_Normal(0,oadd,&para,sizeof(OOP_OADS_T)))
		dr = dar_success;
	return dr;
}

DAR _Class24_5_set(uint32 oadd,uint8 *pData)
{//配置参数
DAR dr=dar_type_unmatched;
uint8 byLogicNo=get_logic_addr();

	switch(HIWORD(oadd))
	{
	case 0x3000:
		{
			OOP_EVTCFG_3000_T cfg={0};
			if((pData[0] != dt_structure)
				&&(pData[1] != 4)
				&&(pData[2] != dt_long_unsigned)
				&&(pData[5] != dt_long_unsigned)
				&&(pData[8] != dt_double_long)
				&&(pData[13] != dt_unsigned))
			{
				return dr;
			}
			gdw698Buf_long_unsigned(&pData[3],&cfg.wVUp,TD12);	//电压触发上限 0.1V
			gdw698Buf_long_unsigned(&pData[6],&cfg.wVDown,TD12);	//电压恢复下限
			gdw698Buf_double_long(&pData[9],(int32*)&cfg.nADown,TD12);	//电流触发上限
			gdw698Buf_unsigned(&pData[14],&cfg.nDelay,TD12);	//判断延时时间s
			if (Dbase_WriteNormal(byLogicNo,0,0x30000500, &cfg,sizeof(OOP_EVTCFG_3000_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x3001://电能表欠压事件配置
	case 0x3002://电能表过压事件
		{
			OOP_EVTCFG_WD_T cfg={0};
			if((pData[0] != dt_structure)
				&&(pData[1] != 2)
				&&(pData[2] != dt_long_unsigned)
				&&(pData[5] != dt_unsigned))
			{
				return dr;
			}
			gdw698Buf_long_unsigned(&pData[3],&cfg.wValue,TD12);	//过压电压触发上限 0.1V
			gdw698Buf_unsigned(&pData[6],&cfg.nDelay,TD12);	//判断延时时间s
			if (Dbase_WriteNormal(byLogicNo,0,oadd, &cfg,sizeof(OOP_EVTCFG_WD_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x3003: //电能表断相事件
		{
			OOP_EVTCFG_3003_T  cfg={0};
			if((pData[0] != dt_structure)
				&&(pData[1] != 3)
				&&(pData[2] != dt_long_unsigned)
				&&(pData[5] != dt_double_long)
				&&(pData[10] != dt_unsigned))
			{
				return dr;
			}
			gdw698Buf_long_unsigned(&pData[3],&cfg.wVUp,TD12);	//电压触发上限 0.1V
			gdw698Buf_double_long(&pData[6],(int32*)&cfg.nAUp,TD12);	//电流触发上限
			gdw698Buf_unsigned(&pData[11],&cfg.nDelay,TD12);	//判断延时时间s
			if (Dbase_WriteNormal(byLogicNo,0,oadd, &cfg,sizeof(OOP_EVTCFG_3003_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x3005://电能表过流事件
	case 0x3008://电能表过载
		{
			OOP_EVTCFG_ID_T  cfg={0};
			if((pData[0] != dt_structure)
				&&(pData[1] != 2)
				&&(pData[2] != dt_double_long)
				&&(pData[7] != dt_unsigned))
			{
				return dr;
			}
			gdw698Buf_double_long(&pData[3],(int32*)&cfg.nValue,TD12);	//过电流触发上限
			gdw698Buf_unsigned(&pData[8],&cfg.nDelay,TD12);	//判断延时时间s
			if (Dbase_WriteNormal(byLogicNo,0,oadd, &cfg,sizeof(OOP_EVTCFG_ID_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	default:
		dr=dar_read_write_denied;
		break;
	}

	return dr;
}

DAR _Class24_11_set(uint32 oadd,uint8 *pData)
{
DAR dr=dar_type_unmatched;
uint8 byFlag;

	if(pData[0] != dt_enum)
		return dr;
	byFlag = pData[1];
	if (DB_Write_Normal(0, oadd, &byFlag, sizeof(byFlag)))
		dr	= dar_success;
	return dr;
}

DAR _Class24_12_set(uint32 oadd,uint8 *pData)
{
DAR dr=dar_type_unmatched;
uint8 byFlag;

	if(pData[0] != dt_boolean)
		return dr;
	byFlag = pData[1];
	if (DB_Write_Normal(0, oadd, &byFlag, sizeof(byFlag)))
		dr	= dar_success;
	return dr;
}

BOOL Class24_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
	*rc	= dar_read_write_denied;
	switch(LHBYTE(oadd))
	{
	case 2:		*rc	= _Class24_2_set(oadd,pData);		break;
	case 5:		*rc	= _Class24_5_set(oadd,pData);		break;
	case 11:	*rc	= _Class24_11_set(oadd,pData);		break;
	case 12:	*rc	= _Class24_12_set(oadd,pData);		break;
	}
	return (*rc == dar_success);
}

BOOL _Class24_action_4(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint32 dwTMMP;
uint8 byI = 0,byLogicNo=get_logic_addr();
uint16 oi=HIWORD(oadd),wTmp = 0;
OOP_OADS_T para={0};

	if(Dbase_ReadNormal(byLogicNo,0,((oi<<16)|0x0300),&para,sizeof(OOP_OADS_T)) )
	{
		if( pData[wTmp++] == dt_OAD )
		{
            wTmp += gdw698buf_OAD(&pData[wTmp],&dwTMMP,TD12);
        }
		else
		{
			return FALSE;
		}
		for (byI=0;byI<para.nNum;byI++)
		{
			if(para.oad[byI].value==dwTMMP)
				break;
		}
		if(byI>=para.nNum && byI<OOP_MAX_OADS)
		{
			para.oad[byI].value = dwTMMP;
			para.nNum++;
		}
		return Dbase_WriteNormal(byLogicNo,0,((oi<<16)|0x0300),&para,sizeof(OOP_OADS_T));
	}
	return FALSE;
}

BOOL _Class24_action_5(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint32 dwTMMP;
uint16 oi=HIWORD(oadd),wTmp=0;
BOOL bFind=FALSE;
uint8 byI = 0,byJ=0,byLogicNo=get_logic_addr();
OOP_OADS_T para={0};

	if(Dbase_ReadNormal(byLogicNo,0,((oi<<16)|0x0300),&para,sizeof(OOP_OADS_T)) )
	{
		if( pData[wTmp++] == dt_OAD )
		{
			wTmp	+= gdw698buf_OAD(&pData[wTmp],&dwTMMP,TD12);
        }
		else
		{
			return FALSE;
		}
		for (byI=0;byI<para.nNum;byI++)
		{
			if(para.oad[byI].value==dwTMMP)
			{
				bFind = TRUE;
				break;
			}
		}
		if(bFind)
		{
			for (byJ=byI+1;byJ<para.nNum;byJ++)
			{
				para.oad[byJ-1].value = para.oad[byJ].value;
			}
			if(	para.nNum )
			{
				para.nNum--;
			}
		}
		return Dbase_WriteNormal(byLogicNo,0,((oi<<16)|0x0300),&para,sizeof(OOP_OADS_T));
	}
	return FALSE;
}

BOOL Class24_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
BOOL bRc = FALSE;

	*poutLen	= 0;
	switch(LHBYTE(oadd))
	{
	case 4:	bRc	= _Class24_action_4(oadd,pData,pOutData,poutLen);	break;
	case 5:	bRc	= _Class24_action_5(oadd,pData,pOutData,poutLen);	break;
	}
	return bRc;
}

