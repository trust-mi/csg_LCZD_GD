///////////////////////////////////////////////////////////////
//	文 件 名 :Class7_event.c
//	文件功能 :7.3.7　事件对象接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月24日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 :
//	历史记录： :2021.11.1 马玉可 增加get_csd_T()函数,将字节对齐数据转成字节数据,否则读事件时get_no_csd_of_RCSD()找不对对应的OAD
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"
#include "../SGDW698/SGDW698.h"
extern uint8 get_logic_addr(void);
extern BOOL Event_Para_Read(uint32 oad_index,HPARA hPARA);

static  FB_H fSetScsPara=NULL;

void reSetfSetScsPara(FB_H ffun)
{//重新初始化函数
	fSetScsPara	= ffun;
}

uint16 _Class7_3_get(uint32 oadd,uint8 *pData)
{
uint32 dwI,dwTmp;
OOP_OADS_T para={0};
OOP_EVT_OADS_T para2={0};
uint16 wLen=0;
uint8 byLogicNo=get_logic_addr();

	if( !Dbase_ReadNormal(byLogicNo,0,oadd,&para,sizeof(OOP_OADS_T)) )
	{
		memset(&para2,0,sizeof(OOP_EVT_OADS_T));
		if(Event_Para_Read(oadd,&para2))
		{
			para.nNum = min(para2.nNum,OOP_MAX_OADS);
			for(dwI=0;dwI<para.nNum;dwI++)
				para.oad[dwI] = para2.oad[dwI];
		}
	}
	if (para.nNum > OOP_MAX_EVT_OADS)
		para.nNum = OOP_MAX_EVT_OADS;
	pData[wLen++]	= dt_array;
	pData[wLen++]	= (uint8)(para.nNum);
	for (dwI=0;dwI<para.nNum;dwI++)
	{
		pData[wLen++]	= dt_OAD;
		dwTmp	= para.oad[dwI].value;
		wLen	+= gdw698buf_OAD(&pData[wLen],&dwTmp,TD21);
	}
	return wLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _ClearPowerEventAttr
//	函数功能 : 将上电事件内容的属性字节的BIT7置0
//	处理过程 : 
//	备    注 : 
//	作    者 : myk
//	时    间 : 2023年3月2日
//	返 回 值 : void
//	参数说明 : 
///////////////////////////////////////////////////////////////
void _ClearPowerEventAttr(CSD *pcsd,uint8 *pData,uint16 wLenth)
{
uint8 byI,byTmp;
uint8 *pBuf=NULL;
uint16 wLen=0;
uint32 oadd,dwLen;

	pBuf = pData;
	wLen += 2;//跳过 02 06
	for(byI=0;byI<pcsd->road.oadCols.nNum;byI++)
	{
		oadd = pcsd->road.oadCols.oad[byI].value;
		dwLen = objGetDataLen((OBJ_DATA_TYPE)pBuf[wLen],&pBuf[wLen+1],MAX_NUM_NEST)+1;
		if(oadd==0x33090206)
		{
			if((pBuf[wLen]==dt_bit_string)&&(pBuf[wLen+1]==8))
			{
				gdw698buf_Bit8Str(&pBuf[wLen+2],&byTmp,TD12);
				if(byTmp&BIT7)//写事件时人为置位,在此清
				{
					byTmp &= ~BIT7;
					gdw698buf_Bit8Str(&pBuf[wLen+2],&byTmp,TD21);
				}
			}
		}
		wLen += dwLen;
		if(wLen>=wLenth)
			break;
	}
}

uint16 _Class7_2_get(uint32 oad,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
TSUp698Para *pSUp698Para=pGetSUp698Para();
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
	if( (oad>>8)==0x310602 )
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33090206;//特殊标识
	}
	else if( (oad>>8)==0x312002 )
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33180206;//特殊标识
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33180207;//特殊标识
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33180208;//特殊标识
	}
	else if((oad>>8)==0x311C02)
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x330F0206;//特殊标识
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x330F0207;//特殊标识
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x330F0208;//特殊标识
	}
	else if(oad==0x31400200)
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160206; //异常标志 bit-string（SIZE(16)）
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160207;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160208;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160209;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3316020A;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3316020B; //USB 设备接入信息 bit-string（SIZE(8)）
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3316020C; //本地维护端口信息 bit-string（SIZE(8)）
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3316020D; //关键文件目录变更信息 array visible-string
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3316020E; //以太网登录控制台信息
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3316020F; //串口登录控制台信息
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160210; //非法操作命令信息
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160211;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160212;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160213;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160214;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33160215;
	}
	else if(oad==0x304C0200)
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33430206;//特殊标识
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33430207;//特殊标识
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33430208;//特殊标识
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33430209;//特殊标识
	}
	else if((oad == 0x36000200) || (oad == 0x36010200) || (oad == 0x36020200))
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33270206; //告警类型
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33270207;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33270208;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33270209;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3327020A;
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x3327020B; 
	}
	else if(oad == 0x30300200)
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33120206; // 模块对应的通信地址
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33120207; // 变更前的模块描述符
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33120208; // 变更后的模块描述符
	}
	else if(oad == 0x311F0200)
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x332F0206;
	}
	else if(oad == 0x31110200)
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33030206;
	}
	else if(oad == 0x31180200)
	{
		csdd.road.oadCols.oad[csdd.road.oadCols.nNum++].value = 0x33020206;
	}

	if ( Event_Para_Read((oad|0x0300),&para) )
	{//关联属性
		for (i=0;i<para.nNum;i++)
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
	if ( !gdw698_read_event_record_begin(0,2,0,Time2Sec(&time)+1, &csdd, &dwHanle, &wRecNum) )
		return FALSE;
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
		if((csdd.road.oadMain.value==0x31060200) &&(pSUp698Para->dwMaskFunc&BIT0))
		{
			_ClearPowerEventAttr(&csdd,&pData[wLen],wTmpLen);
		}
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

uint16 _Class7_4_get(uint32 oadd,uint8 *pData)
{
uint16 wLen=0;
uint16 wNum = 0;

	pData[wLen++] = dt_long_unsigned;
	wNum	= (uint16)GetOADEventNum( (oadd&0xFFFF0000)+0x0200 );
	wLen	+=	gdw698Buf_long_unsigned(&pData[wLen],&wNum,TD21);
	return wLen;
}

uint16 _Class7_5_get(uint32 oadd,uint8 *pData)
{
uint16 wLen=0;
uint16 wNum = 0;

	pData[wLen++] = dt_long_unsigned;
	wNum	= GetOADEventMax(oadd);
	wLen	+=	gdw698Buf_long_unsigned(&pData[wLen],&wNum,TD21);
	return wLen;
}

uint16 _Class7_6_get(uint32 oadd,uint8 *pData)
{
uint16 wLen=0;
uint8 byLogicNo=get_logic_addr();

	switch(HIWORD(oadd))
	{
	case 0x300F://电能表逆向序
		{
			OOP_EVTCFG_DELAY_T para={0};
			Dbase_ReadNormal(byLogicNo,0,0x300F0600,&para,sizeof(OOP_EVTCFG_DELAY_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 0x01;
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nDelay,TD21);	//判断延时时间s
		}
		break;
	case 0x301D://电能表电压不平衡事件
	case 0x301E://电能表电流不平衡
		{
			OOP_CFG_LU_T para={0};
			Dbase_ReadNormal(byLogicNo,0,oadd,&para,sizeof(OOP_CFG_LU_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 02;
			pData[wLen++]	= dt_long;
			wLen	+= gdw698Buf_long(&pData[wLen],(short*)&para.nShort,TD21);	//电压不平衡上限 0.01%
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nByte,TD21);	//判断延时时间s
		}
		break;
	case 0x3105://电能表时钟超差事件配置参数
		{
			OOP_EVTCFG_3105_T para={0};
			Dbase_ReadNormal(byLogicNo,0,0x31050600,&para,sizeof(OOP_EVTCFG_3105_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 2;
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.nValue,TD21);
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nTID,TD21);
		}
		break;
	case 0x3106://停上电
		{
			uint16 i;
			OOP_POWERONCUT_T para={0};
			if (DB_Read_Normal(0,0x31060600,&para,sizeof(OOP_POWERONCUT_T)))
			{
				pData[wLen++]	= dt_structure;
				pData[wLen++]	= 2;
				pData[wLen++]	= dt_structure;
				pData[wLen++]	= 4;
				pData[wLen++]	= dt_bit_string;
				pData[wLen++]	= 8;
				wLen	+= gdw698buf_Bit8Str(&pData[wLen],&para.cParam.flag,TD21);
				pData[wLen++]	= dt_unsigned;
				wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.cParam.interval,TD21);
				pData[wLen++]	= dt_unsigned;
				wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.cParam.limit,TD21);
				pData[wLen++]	= dt_array;
				if(para.cParam.meterNum > OOP_MAX_POWERCUT_MET)
					para.cParam.meterNum	= OOP_MAX_POWERCUT_MET;
				pData[wLen++]	= para.cParam.meterNum;
				for(i=0;i<para.cParam.meterNum;i++)
				{
					pData[wLen++]	= dt_TSA;
					wLen	+= gdw698buf_TSA(&pData[wLen],&para.cParam.meter[i],TD21,TRUE);
				}
				pData[wLen++]	= dt_structure;
				pData[wLen++]	= 6;
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.lParam.minInterval,TD21);
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.lParam.maxInterval,TD21);
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.lParam.limit1,TD21);
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.lParam.limit2,TD21);
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.lParam.occVolt,TD21);
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.lParam.recVolt,TD21);
			}
		}
		break;
	case 0x310B: //电能表示度下降
	case 0x311C: //电能表数据变更
		{
			OOP_EVTCFG_310B_T para={0};
			Dbase_ReadNormal(byLogicNo,0,oadd,&para,sizeof(OOP_EVTCFG_310B_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 1;
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nTID,TD21);
		}
		break;
	case 0x310C: //电能表超差
	case 0x310D: //电能表飞走
		{
			OOP_EVTCFG_310X_T para={0};
			Dbase_ReadNormal(byLogicNo,0,oadd,&para,sizeof(OOP_EVTCFG_310X_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 2;
			pData[wLen++]	= dt_double_long_unsigned;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&para.nValue,TD21);
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nTID,TD21);
		}
		break;
	case 0x310E: //电能表停走
		{
			OOP_EVTCFG_310E_T para={0};
			Dbase_ReadNormal(byLogicNo,0,0x310E0600,&para,sizeof(OOP_EVTCFG_310E_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 2;
			pData[wLen++]	= dt_TI;
			wLen	+= gdw698buf_TI(&pData[wLen],&para.threshold,TD21);
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nTID,TD21);
		}
		break;
	case 0x310F: //终端抄表失败
		{
			OOP_EVTCFG_310F_T para={0};
			Dbase_ReadNormal(byLogicNo,0,0x310F0600,&para,sizeof(OOP_EVTCFG_310F_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 2;
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nTicks,TD21);
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nTID,TD21);
		}
		break;
	case 0x3110: //月通信流量超限
		{
			OOP_EVTCFG_3110_T para={0};
			Dbase_ReadNormal(byLogicNo,0,0x31100600,&para,sizeof(OOP_EVTCFG_3110_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 1;
			pData[wLen++]	= dt_double_long_unsigned;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&para.nValue,TD21);
		}
		break;
	case 0x31A0:
		{
			OOP_EVTCFG_3105_T para={0};
			Dbase_ReadNormal(byLogicNo,0,0x31A00600,&para,sizeof(OOP_EVTCFG_3105_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 2;
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&para.nValue,TD21);
			pData[wLen++]	= dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&para.nTID,TD21);
		}
			break;
	case 0x3140: //流量超限
		{
			OOP_EVTCFG_3140_T para={0};
			Dbase_ReadNormal(byLogicNo,0,0x31400600,&para,sizeof(OOP_EVTCFG_3140_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 3;
			pData[wLen++]	= dt_double_long_unsigned;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&para.nValue1,TD21);
			pData[wLen++]	= dt_double_long_unsigned;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&para.nValue2,TD21);
			pData[wLen++]	= dt_double_long_unsigned;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&para.nValue3,TD21);
		}
		break;
	case 0x3e63:
		{
			OOP_EVTCFG_3701_T evtPara={0};
			Dbase_ReadNormal(byLogicNo,0,0x3e630600,&evtPara,sizeof(OOP_EVTCFG_3701_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 3;
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&evtPara.dutySec,TD21);
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&evtPara.upLimitVolt,TD21);
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&evtPara.reBackVolt,TD21);
		}
		break;
	}
	return wLen;
}

uint16 _Class7_8_get(uint32 oadd,uint8 *pData)
{
uint16 wLen=0;
uint8 byFlag=0;

	DB_Read_Normal(0, oadd, &byFlag,1);
	pData[wLen++]	= dt_enum;
	pData[wLen++]	= byFlag;

	return wLen;
}

uint16 _Class7_9_get(uint32 oadd,uint8 *pData)
{
uint16 wLen=0;
bool byFlag=0;

	DB_Read_Normal(0, oadd, &byFlag,1);
	pData[wLen++]	= dt_boolean;
	pData[wLen++]	= (uint8)byFlag;

	return wLen;
}

uint16 Class7_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1:
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2:
		wLen	= _Class7_2_get(oadd,pData,dwMaxBufLen,bNext);
		break;
	case 3:
		wLen	= _Class7_3_get(oadd,pData);
		break;
	case 4:	//当前记录数
		wLen	= _Class7_4_get(oadd,pData);
		break;
	case 5: //最大记录数
		wLen	= _Class7_5_get(oadd,pData);
		break;
	case 6: //配置参数
		wLen	= _Class7_6_get(oadd,pData);
		break;
	case 8: //上报标识
		wLen	= _Class7_8_get(oadd,pData);
		break;
	case 9: //有效标识
		wLen	= _Class7_9_get(oadd,pData);
		break;
	}
	if(wLen && (LLBYTE(oadd)) && (LHBYTE(oadd)!=2) )
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

DAR _Class7_3_set(uint32 oadd,uint8 *pData)
{
DAR dr=dar_type_unmatched;
uint32 dwNum,dwLen=0,dwTmp;
uint8 i;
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
	if (DB_Write_Normal(0, oadd, &para, sizeof(para)))
	{
		dr = dar_success;
	}
	return dr;
}

DAR _Class7_5_set(uint32 oadd,uint8 *pData)
{
uint16 wLen = 0;
uint16 wNum;

	DAR dr=dar_type_unmatched;
	if(pData[wLen ++] == dt_long_unsigned)
	{
		wLen += gdw698Buf_long_unsigned(&pData[wLen],&wNum,TD12);
		DB_Write_Normal(0, oadd, &wNum, sizeof(uint16));
		dr = dar_success;
	}
	return dr;
}

DAR _Class7_6_set(uint32 oadd,uint8 *pData)
{//配置参数
uint16 wTmp;
DAR dr=dar_type_unmatched;
uint8 byLogicNo=get_logic_addr();

	switch(HIWORD(oadd))
	{
	case 0x300F://电压逆相序事件
		{
			OOP_EVTCFG_DELAY_T para={0};
			if((pData[0] != dt_structure)
				&&(pData[1] != 2) &&(pData[2] != dt_unsigned))
				return dr;
			gdw698Buf_unsigned(&pData[3],&para.nDelay,TD12);
			if (Dbase_WriteNormal(byLogicNo,0,0x300F0600, &para,sizeof(OOP_EVTCFG_DELAY_T)))
			{
				dr = dar_success;
			}
		}
		break;
	case 0x301D://电能表电压不平衡
	case 0x301E://电能表电流不平衡
		{
			OOP_CFG_LU_T para={0};
			if((pData[0] != dt_structure)
				&&(pData[1] != 2)
				&&(pData[2] != dt_long)
				&&(pData[5] != dt_unsigned))
			{
				return dr;
			}
			gdw698Buf_long(&pData[3],(short*)&para.nShort,TD12);	//电压不平衡上限 0.01%
			gdw698Buf_unsigned(&pData[6],&para.nByte,TD12);	//判断延时时间s
			if (Dbase_WriteNormal(byLogicNo,0,oadd, &para,sizeof(OOP_CFG_LU_T)))
			{
				dr = dar_success;
			}
		}
		break;
	case 0x3105://电能表时钟超差事件配置参数
		{
			OOP_EVTCFG_3105_T para={0};
			if((pData[0] != dt_structure)||(pData[1] != 2)
				||(pData[2] != dt_long_unsigned) || (pData[5] != dt_unsigned))
			{
				return dar_type_unmatched;
			}
			gdw698Buf_long_unsigned(&pData[3],&para.nValue,TD12);
			gdw698Buf_unsigned(&pData[6],&para.nTID,TD12);
			if (Dbase_WriteNormal(byLogicNo,0,0x31050600,&para,sizeof(OOP_EVTCFG_3105_T)))
			{
				dr = dar_success;
			}
		}
		break;
	case 0x3106://停上电参数
		{
			OOP_POWERONCUT_T data={0};
			uint16 wOffset2=4,i;
			if((pData[0] != dt_structure)||(pData[1] != 2)
				||(pData[2] != dt_structure) || (pData[3] != 4))
				return dar_type_unmatched;
			if((pData[wOffset2] != dt_bit_string)&&(pData[wOffset2+1] != 8))
				return dar_type_unmatched;
			wOffset2	+= 2;
			wOffset2	+= gdw698buf_Bit8Str(&pData[wOffset2],&data.cParam.flag,TD12);
			if(pData[wOffset2++] != dt_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_unsigned(&pData[wOffset2],&data.cParam.interval,TD12);
			if(pData[wOffset2++] != dt_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_unsigned(&pData[wOffset2],&data.cParam.limit,TD12);
			if(pData[wOffset2++] != dt_array)
				return dar_type_unmatched;
			data.cParam.meterNum	= pData[wOffset2++];
			if (data.cParam.meterNum > OOP_MAX_POWERCUT_MET)
				data.cParam.meterNum = OOP_MAX_POWERCUT_MET;
			for(i=0;i<data.cParam.meterNum;i++)
			{
				if(pData[wOffset2++] != dt_TSA)
					return dar_type_unmatched;
				wOffset2	+= gdw698buf_TSA(&pData[wOffset2],&data.cParam.meter[i],TD12,TRUE);
			}
			if((pData[wOffset2] != dt_structure) && (pData[wOffset2+1] != 6))
				return dar_type_unmatched;
			wOffset2	+= 2;
			if(pData[wOffset2++] != dt_long_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_long_unsigned(&pData[wOffset2],&data.lParam.minInterval,TD12);
			if(pData[wOffset2++] != dt_long_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_long_unsigned(&pData[wOffset2],&data.lParam.maxInterval,TD12);
			if(pData[wOffset2++] != dt_long_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_long_unsigned(&pData[wOffset2],&data.lParam.limit1,TD12);
			if(pData[wOffset2++] != dt_long_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_long_unsigned(&pData[wOffset2],&data.lParam.limit2,TD12);
			if(pData[wOffset2++] != dt_long_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_long_unsigned(&pData[wOffset2],&data.lParam.occVolt,TD12);
			if(pData[wOffset2++] != dt_long_unsigned)
				return dar_type_unmatched;
			wOffset2	+= gdw698Buf_long_unsigned(&pData[wOffset2],&data.lParam.recVolt,TD12);
			if (Dbase_WriteNormal(byLogicNo,0,0x31060600,&data,sizeof(OOP_POWERONCUT_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x310B: //电能表示度下降
	case 0x311C: //电能表数据变更
		{
			OOP_EVTCFG_310B_T para={0};
			if((pData[0] != dt_structure)||(pData[1] != 1)||(pData[2] != dt_unsigned))
			{
				return dar_type_unmatched;
			}
			gdw698Buf_unsigned(&pData[3],&para.nTID,TD12);
			if (Dbase_WriteNormal(byLogicNo,0,oadd,&para,sizeof(OOP_EVTCFG_310B_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x310C: //电能表超差
	case 0x310D: //电能表飞走
		{
			OOP_EVTCFG_310X_T data={0};
			if((pData[0] != dt_structure)||(pData[1] != 2))
				return dar_type_unmatched;
			wTmp	= 2;
			if(pData[wTmp++] != dt_double_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_double_long_unsigned(&pData[wTmp],&data.nValue,TD12);
			if(pData[wTmp++] != dt_unsigned)
				return dar_type_unmatched;
			gdw698Buf_unsigned(&pData[wTmp],&data.nTID,TD12);
			if (Dbase_WriteNormal(byLogicNo,0,oadd,&data,sizeof(OOP_EVTCFG_310X_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x310E: //电能表停走
		{
			OOP_EVTCFG_310E_T data={0};
			if((pData[0] != dt_structure)||(pData[1] != 2))
				return dar_type_unmatched;
			wTmp	= 2;
			if(pData[wTmp++] != dt_TI)
				return dar_type_unmatched;
			wTmp	+= gdw698buf_TI(&pData[wTmp],&data.threshold,TD12);
			if(pData[wTmp++] != dt_unsigned)
				return dar_type_unmatched;
			gdw698Buf_unsigned(&pData[wTmp],&data.nTID,TD12);
			if (Dbase_WriteNormal(byLogicNo,0,0x310E0600,&data,sizeof(OOP_EVTCFG_310E_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x310F: //终端抄表失败
		{
			OOP_EVTCFG_310F_T data={0};
			if((pData[0] != dt_structure)||(pData[1] != 2))
				return dar_type_unmatched;
			wTmp	= 2;
			if(pData[wTmp++] != dt_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_unsigned(&pData[wTmp],&data.nTicks,TD12);
			if(pData[wTmp++] != dt_unsigned)
				return dar_type_unmatched;
			gdw698Buf_unsigned(&pData[wTmp],&data.nTID,TD12);
			if (DB_Write_Normal(0,0x310F0600,&data,sizeof(OOP_EVTCFG_310F_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x3110: //月通信流量超限
		{
			OOP_EVTCFG_3110_T data={0};
			if((pData[0] != dt_structure)||(pData[1] != 1))
				return dar_type_unmatched;
			wTmp	= 2;
			if(pData[wTmp++] != dt_double_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_double_long_unsigned(&pData[wTmp],&data.nValue,TD12);
			if (DB_Write_Normal(0,0x31100600,&data,sizeof(OOP_EVTCFG_3110_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	case 0x31A0:
		{
			OOP_EVTCFG_3105_T para={0};
			if((pData[0] != dt_structure)||(pData[1] != 2)
				||(pData[2] != dt_long_unsigned) || (pData[5] != dt_unsigned))
			{
				return dar_type_unmatched;
			}
			gdw698Buf_long_unsigned(&pData[3],&para.nValue,TD12);
			gdw698Buf_unsigned(&pData[6],&para.nTID,TD12);
			if (Dbase_WriteNormal(byLogicNo,0,0x31A00600,&para,sizeof(OOP_EVTCFG_3105_T)))
			{
				dr = dar_success;
			}
		}
		break;
	case 0x3600: //系统监测事件
		{
			OOP_EVTCFG_3600_T data = { 0 };
			if((pData[0] != dt_structure) || (pData[1] != 6))
				return dar_type_unmatched;
			wTmp = 2;
			if(pData[wTmp++] != dt_long_unsigned)
				return dar_type_unmatched;
			wTmp += gdw698Buf_long_unsigned(pData + wTmp, &data.nMemUsageThreshold, TD12);
			if(pData[wTmp++] != dt_long_unsigned)
				return dar_type_unmatched;
			wTmp += gdw698Buf_long_unsigned(pData + wTmp, &data.nDiskUsageThreshold, TD12);
			if(pData[wTmp++] != dt_long_unsigned)
				return dar_type_unmatched;
			wTmp += gdw698Buf_long_unsigned(pData + wTmp, &data.nCpuUsageThreshold, TD12);
			if(pData[wTmp++] != dt_long)
				return dar_type_unmatched;
			wTmp += gdw698Buf_long(pData + wTmp, &data.nTemperaTopLimit, TD12);
			if(pData[wTmp++] != dt_long)
				return dar_type_unmatched;
			wTmp += gdw698Buf_long(pData + wTmp, &data.nTemperaBottomLimit, TD12);
			if(pData[wTmp++] != dt_long_unsigned)
				return dar_type_unmatched;
			wTmp += gdw698Buf_long_unsigned(pData + wTmp, &data.nMonitorInterval, TD12);
			if (iotManager_SetMonitorCfg(&data))
				dr	= dar_success;
			else 
				dr = dar_temporary_failure;
		}
		break;
	case 0x3140:
		{
			OOP_EVTCFG_3140_T data={0};
			if((pData[0] != dt_structure)||(pData[1] != 3))
				return dar_type_unmatched;
			wTmp	= 2;
			if(pData[wTmp++] != dt_double_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_double_long_unsigned(&pData[wTmp],&data.nValue1,TD12);
			if(pData[wTmp++] != dt_double_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_double_long_unsigned(&pData[wTmp],&data.nValue2,TD12);
			if(pData[wTmp++] != dt_double_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_double_long_unsigned(&pData[wTmp],&data.nValue3,TD12);
			if (DB_Write_Normal(0,0x31400600,&data,sizeof(OOP_EVTCFG_3140_T)))
			{	
				if(fSetScsPara)
					fSetScsPara(&data);
				dr	= dar_success;
			}
		}
		break;
	case 0x3e63:
		{
			OOP_EVTCFG_3701_T evtData={0};
			if((pData[0] != dt_structure)||(pData[1] != 3))
				return dar_type_unmatched;
			wTmp	= 2;
			if(pData[wTmp++] != dt_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_long_unsigned(&pData[wTmp],&evtData.dutySec,TD12);
			if(pData[wTmp++] != dt_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_long_unsigned(&pData[wTmp],&evtData.upLimitVolt,TD12);
			if(pData[wTmp++] != dt_long_unsigned)
				return dar_type_unmatched;
			wTmp	+= gdw698Buf_long_unsigned(&pData[wTmp],&evtData.reBackVolt,TD12);
			if (DB_Write_Normal(0,0x3e630600,&evtData,sizeof(OOP_EVTCFG_3701_T)))
			{
				dr	= dar_success;
			}
		}
		break;
	default:
		dr=dar_object_undefined;
		break;
	}
	return dr;
}

DAR _Class7_8_set(uint32 oadd,uint8 *pData)
{
uint8 para;
DAR dr=dar_type_unmatched;

	if(pData[0] != dt_enum)
		return dr;

	para = pData[1];
	if (DB_Write_Normal(0,oadd,&para,sizeof(uint8)))
	{
		dr	= dar_success;
	}
	return dr;
}

DAR _Class7_9_set(uint32 oadd,uint8 *pData)
{
uint8 para;
DAR dr=dar_type_unmatched;

	if(pData[0] != dt_boolean)
		return dr;

	para = pData[1];
	if (DB_Write_Normal(0,oadd,&para,sizeof(uint8)))
	{
		alm_freshEn(oadd,para);
		dr	= dar_success;
	}
	return dr;
}

BOOL Class7_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
BOOL bNext=FALSE;
uint8 *pBuf;

	*rc		= dar_read_write_denied;
	if(LLBYTE(oadd))
	{
		pBuf	= gdw698_malloc(1024);
		if(NULL == pBuf)
			return FALSE;
		if(Class7_Get(oadd&0xFFFFFF00,0,pBuf,1024,&bNext) == 0)
		{
			gdw698_free(pBuf);
			return FALSE;
		}
		if(!set_X_data_of_buf(pData,LLBYTE(oadd),pBuf))
		{
			gdw698_free(pBuf);
			return FALSE;
		}
	}
	else
	{
		pBuf	= pData;
	}
	switch(LHBYTE(oadd))
	{
	case 3:	*rc	= _Class7_3_set(oadd,pBuf);		break;
	case 5:	*rc	= _Class7_5_set(oadd,pBuf);		break;
	case 6:	*rc	= _Class7_6_set(oadd,pBuf);		break;
	case 8:	*rc	= _Class7_8_set(oadd,pBuf);		break;
	case 9:	*rc	= _Class7_9_set(oadd,pBuf);		break;
	}
	if(LLBYTE(oadd))
		gdw698_free(pBuf);
	return (*rc == dar_success);
}

void get_csd_T(uint8 *pBuf,OOP_PCSD_T *pcsd)
{
uint32 dwI;
uint16 len=0;
	
	len = (uint16)gdw698Buf_Num(&pBuf[len],&pcsd->nNum,TD21);
	for(dwI=0;dwI<pcsd->nNum;dwI++)
	{
		if( pcsd->cols[dwI].choice==0 )
		{
			pBuf[len++] = 0;
			len += gdw698buf_OAD(&pBuf[len],&pcsd->cols[dwI].oad.value,TD21);
		}
		else if(pcsd->cols[dwI].choice==1)
		{
			len += gdw698buf_CSD(&pBuf[len],&pcsd->cols[dwI],TD21);
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _isEventRestore
//	函数功能 : 从事件记录中判断是否为恢复事件
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2024年2月5日
//	返 回 值 : BOOL
//	参数说明 : uint8* pRCSD,
//				 uint8* pData,
//				 uint32* pIndex
///////////////////////////////////////////////////////////////
static BOOL _isEventRestore(uint8* pRCSD, uint8* pData)
{
uint16 wCSDNum = 0;
uint16 i = 0;
uint16 wLen = 0;
CSD csdd;
DATETIME_S dtime = { 0 };
TTime tStartTime = { 0 }, tEndTime = { 0 };

	CHECKPTR(pRCSD, FALSE);
	CHECKPTR(pData, FALSE);

	wCSDNum	= (uint16)get_csd_num_of_RCSD(pRCSD);
	for(; i < wCSDNum; i++)
	{
		get_no_csd_of_RCSD(pRCSD,i,&csdd);
		if(0x201e0200 == csdd.oad.value)
		{
			if(dt_datetime_s == pData[wLen])
			{
				gdw698buf_DATETIME_S(pData + wLen + 1, &dtime, TD12);
				DATETIME_S_Time(&dtime,&tStartTime,TD12);
			}
		}
		else if(0x20200200 == csdd.oad.value)
		{
			if(dt_datetime_s == pData[wLen])
			{
				gdw698buf_DATETIME_S(pData + wLen + 1, &dtime, TD12);
				DATETIME_S_Time(&dtime,&tEndTime,TD12);
				if(!TimeIsValid(&tEndTime))
					return FALSE;
				if(TimeIsValid(&tStartTime))
				{
					if(TimeComp(&tEndTime, &tStartTime) > 0)
						return TRUE;
					else
						return FALSE;
				}
				else
					return TRUE;
			}

			return FALSE;
		}
		wLen += ((uint16)objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1);
	}

	return FALSE;
}

BOOL Class7_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen)
{
uint8 *pRCSD;
uint16 wNo=0xFFFF,i=0;
CSD csdd = {0};
uint32 dwHanle = 0;
uint8 wCSDNum = 0;
uint16 wLen=0,wRecNum = 0;
uint8 byData[250] ={0x04,0x00,0x20,0x22,0x02,0x00,0x00,0x20,0x1E,0x02,0x00,0x00,0x20,0x20,0x02,0x00,0,0x20,0x24,0x02,0x00,0x00};
uint16 wTmpLen = 0;
BOOL bReadOne = TRUE;
uint8 bySelType = 0xFF;
uint32 dwBeginTime =0, dwEndTime = 0;
BOOL bOnlyRestore = FALSE;

	pRecRead->byRealNum = 0;
	if(LHBYTE(oadd) == 2)
	{
		if(pRecRead->rsdd.choice == 2)
		{//分钟、时、日、月
			if(pRecRead->rsdd.sel2.oad.value == 0x201E0200)
			{//事件发生时间
				wNo	= 1;
				bReadOne = FALSE;
				
				if((pRecRead->rsdd.sel2.from.type == dt_datetime_s) && (pRecRead->rsdd.sel2.to.type == dt_datetime_s))
				{
					TTime tTime = { 0 };
					bySelType = 2;
					DATETIME_S_Time(&pRecRead->rsdd.sel2.from.tmVal, &tTime, TD12);
					dwBeginTime = Time2Sec(&tTime);
					DATETIME_S_Time(&pRecRead->rsdd.sel2.to.tmVal, &tTime, TD12);
					dwEndTime = Time2Sec(&tTime);
				}
				else
				{
					if(NULL != pdwBufLen)
						*pdwBufLen = 0;
					return FALSE;
				}
			}
		}
		else if(pRecRead->rsdd.choice == 9)
		{//（最近几次）
			wNo	= pRecRead->rsdd.sel9.nLast;
		}
		pRCSD = byData;
		wCSDNum = (uint8)(pRecRead->rcsdd.nNum);
		csdd.choice = 1;
		csdd.road.oadMain.value = oadd;
		if(wCSDNum)
		{
			csdd.road.oadCols.nNum = wCSDNum;
			for (i=0;i<wCSDNum;i++)
			{
				csdd.road.oadCols.oad[i].value = pRecRead->rcsdd.cols[i].oad.value;
			}
			get_csd_T(byData,&pRecRead->rcsdd);
		}
		if ( !gdw698_read_event_record_begin(0,bySelType,dwBeginTime,dwEndTime,&csdd,&dwHanle,&wRecNum) )
		{//当无事件时,回复0条记录,附带基本单元的OAD,否则台体软件判不合格
			*pdwBufLen = 0;
			return FALSE;
		}
		if(wRecNum<wNo)
		{
			*pdwBufLen = 0;
			gdw698_read_event_record_stop(dwHanle);
			return FALSE;
		}
		for (i=0;i<wRecNum;i++)
		{
			if(bReadOne)
			{
				wTmpLen	= (uint16)(*pdwBufLen);
				gdw698_read_event_record_step(dwHanle,NULL, pData, &wTmpLen);
				wLen = ReadEvent(oadd,NULL,dwHanle,&pRecRead->rsdd,pRCSD,pData,1024,FALSE);
				pRecRead->byRealNum = 1;
			}
			else
			{
				uint16 wTmpMax = (uint16)(*pdwBufLen) - wLen;
				uint16 wRealLen = 0;
				
				gdw698_read_event_record_step(dwHanle,NULL, &pData[wLen], &wTmpMax);
				wRealLen = ReadEvent(oadd,NULL,dwHanle,&pRecRead->rsdd,pRCSD,&pData[wLen],(uint16)(*pdwBufLen) - wLen,FALSE);
				
				if((uint32)(wRealLen + (uint32)wLen) > *pdwBufLen)
					break;

				if(0x300F == HIWORD(oadd))
				{//台体要求一次发生事件一次恢复事件后，只能读到恢复事件
					BOOL bRestore = _isEventRestore(pRCSD, pData + wLen);
					if(bOnlyRestore && !bRestore)
					{
						if(wNo == (wRecNum-i))
							break;

						bOnlyRestore = FALSE;
						continue;
					}
					else
						bOnlyRestore = bRestore;
				}
				
				wLen += wRealLen;
				pRecRead->byRealNum++;	
			}

			if(wNo == (wRecNum-i))
				break;	
		}
		gdw698_read_event_record_stop(dwHanle);
	}	
	*pdwBufLen = wLen;
	return TRUE;
}

static BOOL _Class7_action_1(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
	//进入上报缓存无法清空此种类型事件
	//ClearFKEvent(oadd);
	return TRUE;
}

BOOL _Class7_action_4(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint32 dwTMMP;
uint16 oi=HIWORD(oadd),wTmp=0;
uint8 byI = 0;
OOP_OADS_T para={0};
uint8 byLogicNo=get_logic_addr();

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
		for (byI=0;byI<min(para.nNum,OOP_MAX_EVT_OADS);byI++)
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

BOOL _Class7_action_5(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint32 dwTMMP;
uint16 oi=HIWORD(oadd),wTmp=0;
BOOL bFind=FALSE;
uint8 byI = 0,byJ=0;
OOP_OADS_T para={0};
uint8 byLogicNo=get_logic_addr();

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

BOOL Class7_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
BOOL bRc = FALSE;

	*poutLen	= 0;
	switch(LHBYTE(oadd))
	{
	case 1:	bRc	= _Class7_action_1(oadd,pData,pOutData,poutLen);	break;
	case 4:	bRc	= _Class7_action_4(oadd,pData,pOutData,poutLen);	break;
	case 5:	bRc	= _Class7_action_5(oadd,pData,pOutData,poutLen);	break;
	}
	return bRc;
}

