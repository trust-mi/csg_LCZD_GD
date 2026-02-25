///////////////////////////////////////////////////////////////
//	文 件 名 :Class22_io.c
//	文件功能 :7.3.22　输入输出设备接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月18日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
//2022.10.31 修正0xF2060400参数不存在时的处理
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"
extern uint16 TransparentSend(TTrans *pTrans);
extern BOOL bt_setSlaveMode(uint8 byMode,OOP_BLUETOOTHMOD_T *pBlueToothMod);
extern BOOL bt_QueryLinkInfo(OOP_BTCONNECTINFO_T *pLinkList);
extern BOOL bt_CheckMeter(OOPM_BLUETOOTHERRCHK_T *pCheck);

static BOOL bBTInit = FALSE;	//蓝牙预处理
BOOL ComDCBIsValid(ComDCB *pPortcfg)
{
	if((pPortcfg->baud > 20) 
		&& (pPortcfg->baud != 0xFF))
		return FALSE;
	if(pPortcfg->parity > 2)
		return FALSE;
	if((pPortcfg->databits<5)
		||(pPortcfg->databits>8))
		return FALSE;
	if((pPortcfg->stopbits<1)
		||(pPortcfg->stopbits>2))
		return FALSE;
	if(pPortcfg->flowctrl > 2)
		return FALSE;
	return TRUE;
}

uint16 _Class22_4_get(uint16 oi,uint8 *pData)
{
uint16 wLen=0;

	if(oi == 0xF203)
	{//遥信配置参数
		OOP_SWITCHIN_FLAG_T cfg={0};
		DB_Read_Normal(0,0xF2030400,&cfg,sizeof(OOP_SWITCHIN_FLAG_T));		
		pData[wLen++]	= dt_structure;
		pData[wLen++]	= 2;
		pData[wLen++]	= dt_bit_string;	
		pData[wLen++]	= 8;
		wLen	+= gdw698buf_Bit8Str(&pData[wLen],&cfg.inputFlag.nValue,TD21);			
		pData[wLen++]	= dt_bit_string;	
		pData[wLen++]	= 8;
		wLen	+= gdw698buf_Bit8Str(&pData[wLen],&cfg.attrFlag.nValue,TD21);
	}
	else if(oi == 0xF204)
	{//直流模拟量
		DCCFGPARAM *para;
		OOP_ANALOG_CONFIG_T cfg;
		uint32 i;
		DB_Read_Normal(0,0xF2040400,&cfg,sizeof(OOP_ANALOG_CONFIG_T));
		pData[wLen++] = dt_array;
		pData[wLen++] = (uint8)(cfg.nNum);
		for (i = 0; i < cfg.nNum && i < OOP_MAX_DCANALOG; i++) 
		{
			 para	= &cfg.param[i];
			pData[wLen++] = dt_structure;
			pData[wLen++] = 3;
			pData[wLen++] = dt_double_long;
			wLen += gdw698Buf_double_long(pData +wLen, (int32 *)&para->startValue, TD21);
			pData[wLen++] = dt_double_long;
			wLen += gdw698Buf_double_long(pData +wLen, (int32 *)&para->endValue, TD21);
			pData[wLen++] = dt_Scaler_Unit;
			pData[wLen++] = (uint8)(para->value.scaler);
			pData[wLen++] = para->value.unit;
		}
	}
	else if(oi == 0xF206)
	{//允许告警时段			
		OOP_WARNINGTIME_T cfg;
		uint16 i;
		if( DB_Read_Normal(0,0xF2060400,&cfg,sizeof(OOP_WARNINGTIME_T)) )
		{
			if(cfg.nNum > OOP_MAX_WARINGTIME)
				cfg.nNum	= 0;
			pData[wLen++]	= dt_array;
			pData[wLen++]	= (uint8)(cfg.nNum);			
			for(i=0;i<cfg.nNum;i++)
			{
				pData[wLen++]	= dt_structure;
				pData[wLen++]	= 2;
				pData[wLen++]	= dt_time;			
				wLen	+= gdw698buf_TIME(&pData[wLen],&cfg.period[i].startTime,TD21);
				pData[wLen++]	= dt_time;
				wLen	+= gdw698buf_TIME(&pData[wLen],&cfg.period[i].endTime,TD21);
			}
		}
		else
		{
			pData[wLen++] = dt_array;
			pData[wLen++] = 0;
		}
	}
	else if(oi == 0xF20B)
	{//蓝牙从设备列表
		pData[wLen++]	= dt_array;
		pData[wLen++]	= 0;
	}
	return wLen;
}

uint16 _Class22_5_get(uint16 oi,uint8 *pData,uint32 dwOffset,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,wTemp=0,i;
TTime time;
	switch(oi)
	{
	case 0xF209:
		{//从节点对象列表，只读
 			uint16 wNum = (uint16)gdw698_get_storage_num(0xF2090500),wCount=0,wOffset2=0;
 			uint16 wJ;
			uint32 dwBufMPNum =(dwMaxBufLen/216),dwTmp=0;
			OOP_CHILDNODE_T nodeInfo;
			if((uint16)(wNum-dwOffset) > dwBufMPNum)
				*bNext	= TRUE;
			else
				dwBufMPNum	= (uint16)(wNum-dwOffset);
			pData[wLen++]	= dt_array;
			wTemp = wLen;
			pData[wLen++]   = 0;
			GetTime(&time);
		//	wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwBufMPNum,TD21);
			for(i=1;i<=MAX_MP_NUM;i++)
			{
				if(!MP_IsValid(i))
					continue;
				if(!DB_Read_Normal(i,0xF2090500,&nodeInfo,sizeof(OOP_CHILDNODE_T)) )
					continue;
				wOffset2++;
				if(wOffset2 <= dwOffset)
					continue;
				wCount++;
				pData[wLen++]	= dt_structure;
				pData[wLen++]	= 5;
				pData[wLen++]	= dt_long_unsigned;
				pData[wLen++]   = (nodeInfo.index>>8);
				pData[wLen++]   = (uint8)nodeInfo.index;
				pData[wLen++]	= dt_octet_str;
				pData[wLen++]   = 6;
				for (wJ=0;wJ<6;wJ++)
				{
				#if(VER_2022)
					pData[wLen++] = nodeInfo.add.add[wJ];
				#else
					pData[wLen++] = nodeInfo.add.add[5-wJ];
				#endif
				}	
				pData[wLen++]	= dt_visible_string;
				dwTmp = (uint16)nodeInfo.id.nNum;
				wLen += (uint16)gdw698Buf_Num(&pData[wLen],&dwTmp,TD21);
				memcpy(&pData[wLen],nodeInfo.id.value,dwTmp);
				wLen += (uint16)dwTmp;
				pData[wLen++]	= dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&nodeInfo.wResponse,TD21);
				pData[wLen++]	= dt_datetime_s;
				wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&nodeInfo.dtLastOk,TD21);
				if(wCount >= (uint16)dwBufMPNum)
					break;
			}
			pData[wTemp] = (uint8)wCount;
		}
		break;
	case 0xF20B:
		{//蓝牙连接信息
			OOP_BTCONNECTINFO_T conInfo;
			conInfo.oad.value = 0xF20B0201;
			pData[wLen++]	= dt_array;
			pData[wLen++]	= 1;
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 3;
			if( bt_QueryLinkInfo( &conInfo ) )
			{
				pData[wLen++]	= dt_OAD;
				wLen += gdw698buf_OAD(&pData[wLen],&conInfo.oad.value,TD21);
				pData[wLen++]	= dt_array;
				pData[wLen++]	= conInfo.nMasterNum;
				for(i=0;i<conInfo.nMasterNum;i++)
				{
					pData[wLen++]	= dt_structure;
					pData[wLen++]	= 2;
					pData[wLen++]	= dt_visible_string;
					pData[wLen++]	= 0;
					pData[wLen++]	= dt_octet_str;
					pData[wLen++]	= conInfo.master[i].mac.nNum;
					memcpy(&pData[wLen],conInfo.master[i].mac.value,conInfo.master[i].mac.nNum);
					wLen += conInfo.master[i].mac.nNum;
				}
				pData[wLen++]	= dt_array;
				pData[wLen++]	= conInfo.nSlaveNum;
				for(i=0;i<conInfo.nSlaveNum;i++)
				{
					pData[wLen++]	= dt_structure;
					pData[wLen++]	= 2;
					pData[wLen++]	= dt_octet_str;
					pData[wLen++]	= 0;
					pData[wLen++]	= dt_octet_str;
					pData[wLen++]	= conInfo.slave[i].mac.nNum;
					memcpy(&pData[wLen],conInfo.slave[i].mac.value,conInfo.slave[i].mac.nNum);
					wLen += conInfo.slave[i].mac.nNum;
				}
			}
			else
			{
				pData[wLen++]	= dt_OAD;
				wLen += gdw698buf_OAD(&pData[wLen],&conInfo.oad.value,TD21);
				pData[wLen++]	= dt_array;
				pData[wLen++]	= 0;
				pData[wLen++]	= dt_array;
				pData[wLen++]	= 0;
			}
		}
		break;
	default:
		{
			OOPM_ADDPORT_T portSetRight={0};
			pData[wLen++]	= dt_array;
			pData[1]	= 0;
			for (i=1;i<4;i++)
			{
				if( DB_Read_Normal(0,(uint32)((oi<<16)+0x0200),&portSetRight,sizeof(OOPM_ADDPORT_T)) )
				{
					if(i==portSetRight.index)
					{
						pData[wLen++]	= dt_unsigned;
						pData[wLen++]	= portSetRight.times--;
						pData[1] ++;
					}
				}
			}
		}
		break;
	}
	return wLen;
}

uint16 _Class22_6_get(uint16 oi,uint8 *pData)
{
uint16 wLen=0,i;
TI ti={0};

	if(oi == 0xF209)
	{//从节点更新周期
		DB_Read_Normal(0,0xF2090600,&ti,sizeof(OOP_TI_T));
		pData[wLen++]	= dt_TI;
		wLen	+= gdw698buf_TI(&pData[wLen],&ti,TD21);
	}
	else if(oi==0xF20B)
	{
		OOP_BTWORKPARAMS_T cfg={0};
		DB_Read_Normal(0,0xF20B0600,&cfg,sizeof(OOP_BTWORKPARAMS_T));
		pData[wLen++] = dt_array;
		pData[wLen++] = cfg.nNum;
		for(i=0;i<cfg.nNum;i++)
		{
			pData[wLen++] = dt_structure;
			pData[wLen++] = 4;
			pData[wLen++] = dt_OAD;
			wLen	+= gdw698buf_OAD(&pData[wLen],&cfg.param[i].oad.value,TD21);
			pData[wLen++] = dt_unsigned;
			pData[wLen++] = cfg.param[i].nPowerLevel;
			pData[wLen++] = dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.param[i].nBroadCastInterval,TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.param[i].nScanPeriod,TD21);
		}
	}
	return wLen;
}

uint16 _Class22_7_get(uint16 oi,uint8 *pData,uint32 wOffset,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen=0;
uint8 data[20];

	if(oi == 0xF209)
	{//网络拓扑信息，只读
		uint16 wNumOffset = 0,wI,wNum2=0,wNum=0,wJ,wCount;
		uint32 wMaxNum = gdw698_get_storage_num(0xF2090700);	
		pData[wLen++]	= dt_array;
		wNumOffset		= wLen++;
		for(wI=0;wI<=wMaxNum;wI++)
		{
			if(wNum >= wOffset)
			{
				if((wNum2 == 0) || ((dwMaxBufLen-wLen)>100))
				{
					if( DB_Read_Normal(wI,0xF2090700,&data[0],sizeof(data)) )
					{
						pData[wLen++] = dt_structure;
						pData[wLen++] = 5;
						pData[wLen++] = dt_octet_str;
						pData[wLen++] = 6;
						for (wJ=0;wJ<6;wJ++)
							pData[wLen++] = data[wJ];
						pData[wLen++] = dt_enum;
						if(wI == 0)
							pData[wLen++] = 0; //主节点
						else
							pData[wLen++] = 1; //从节点
						pData[wLen++] = dt_long_unsigned;
						wCount = MW(data[6],data[7]);
						wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wCount,TD21);
						pData[wLen++] = dt_long_unsigned;
						wCount = MW(data[8],data[9]);
						wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wCount,TD21);
						pData[wLen++] = dt_unsigned;
						wLen	+= gdw698Buf_unsigned(&pData[wLen],&data[10],TD21);
						wNum2++;
					}
				}
				else
				{
					*bNext	= TRUE;
					break;
				}
			}
			wNum++;
		}
		pData[wNumOffset]	= (uint8)wNum2;
	}
	return wLen;
}

uint16 _Class22_8_get(uint16 oi,uint8 *pData)
{
uint16 wLen=0;
uint8 byData[200]={0};

	if(oi == 0xF209)
	{//多网信息
		uint16 wJ = 0;
		DB_Read_Normal(1,0xF2090800,byData,sizeof(byData));
		pData[wLen++]	= dt_structure;
		pData[wLen++]	= 3;
		pData[wLen++]	= dt_octet_str;
		pData[wLen++]	= 3;
		pData[wLen++]   = byData[1];
		pData[wLen++]   = byData[2];
		pData[wLen++]   = byData[3];
		pData[wLen++]	= dt_octet_str;
		pData[wLen++]	= 6;
		for (wJ=0;wJ<6;wJ++)
			pData[wLen++] = byData[4+wJ];
		pData[wLen++]	= dt_array;
		pData[wLen++]	= min(byData[10],9);
		for (wJ=0;wJ<min(byData[10],9);wJ++)
		{
			pData[wLen++]	= dt_octet_str;
			pData[wLen++]	= 3;
			pData[wLen++]   = byData[11+wJ*3];
			pData[wLen++]   = byData[12+wJ*3];
			pData[wLen++]   = byData[13+wJ*3];
		}
	}
	return wLen;
}

uint16 _Class22_9_get(uint16 oi,uint8 *pData)
{
uint16 wLen=0;

	if(oi == 0xF209)
	{//宽带载波频段序号
		uint8 byChanelNo = 1;
		TTrans Trans={0};
		uint8  byData[100] = {0x68,0x0F,0x00,0x43,0x00,0x00,0x28,0x00,0x00,0x5C,0x03,0x80,0x01,0x4B,0x16};
		Trans.portoad.value = 0xF2090201;
		Trans.dwMaxCharTimeOut	= 800;
		Trans.dwMaxRxTimeOut	= 45*1000;
		Trans.pTx	= &byData[0];
		Trans.wTxLen = 15;
		Trans.pRx	= &byData[0];
		if(TransparentSend(&Trans))
		{
			if(Trans.wRxLen && byData[Trans.wRxLen-1]==0x16)
				byChanelNo = byData[Trans.wRxLen-3];
		}
		pData[wLen++]	= dt_unsigned;
		wLen	+= gdw698Buf_unsigned(&pData[wLen],&byChanelNo,TD21);
	}
	return wLen;
}

uint16 _Class22_10_get(uint16 oi,uint8 *pData,uint32 dwOffset,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen=0;
uint8 data[100];

	if(oi == 0xF209)
	{
		uint16 wNumOffset = 0,wI,wNum2=0,wNum=0,wJ,wCount;
		uint32 wMaxNum = gdw698_get_storage_num(0xF2090A00);
		pData[wLen++]	= dt_array;
		wNumOffset		= wLen++;
		for(wI=0;wI<wMaxNum;wI++)
		{
			if(wNum >= dwOffset)
			{
				if((wNum2 == 0) || ((dwMaxBufLen-wLen)>100))
				{
					if(  DB_Read_Normal((uint16)(wI+1),0xF2090A00,&data[0],sizeof(data)))
					{
						pData[wLen++] = dt_structure;
						pData[wLen++]  = 3;
						pData[wLen++]  = dt_long_unsigned;
						wCount = (uint16)(wI+1); //节点序号
                        wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wCount,TD21);
						pData[wLen++] = dt_octet_str;
						pData[wLen++] = 6;
						for (wJ=0;wJ<6;wJ++)
							pData[wLen++] = data[2+wJ];
						pData[wLen++] = dt_long_unsigned;
						pData[wLen++] = data[8];
						pData[wLen++] = data[9];
						wNum2++;
					}
				}
				else
				{
					*bNext	= TRUE;
					break;
				}
			}
			wNum++;
		}
		pData[wNumOffset]	= (uint8)wNum2;
	}
	return wLen;
}

uint16 _Class22_11_get(uint16 oi,uint8 *pData)
{
uint16 wLen=0;

	switch(oi)
	{
	case 0xF209://台区识别启停标识
		pData[wLen++]	= dt_unsigned;
		DB_Read_Normal(0,0xF2090B00,&pData[wLen++],1);
		break;
	case 0xF20B:
		{
			const uint8 preSN[]={0x2a,0x71,0x87,0x1a,0x5c,0xde,0xd4,0x6e,0xcc,0xd7,0x6f,0x5d,0x76,0xa2,0x88,0x86,0xdd,0x4f,0x95,0xea};
			OOP_OCTETVAR64_T  strData;
			BOOL bDefault = FALSE;
			strData.nNum = 0;			
			if(DB_Read_Normal(0,0xF20B0B00,&strData,sizeof(OOP_OCTETVAR64_T)))
			{
				if(!bBTInit)
					bDefault = TRUE;
			}
			else
				bDefault = TRUE;

			if(bDefault)
			{//全是D9
				pData[wLen++] = dt_octet_str;
				pData[wLen++] = 20;
				memcpy(&pData[wLen],preSN,20);
				wLen += 20;
			}
			else
			{
				pData[wLen++] = dt_octet_str;
				pData[wLen++] = strData.nNum;
				memcpy(&pData[wLen],strData.value,strData.nNum);
				wLen += strData.nNum;
			}
		}
		break;
	}
	return wLen;
}

uint16 _Class22_12_get(uint16 oi,uint8 *pData,uint32 dwOffset,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen = 0;
uint16 wIndex;
OOP_NODEVERSIONINFO_T NodeVerInfo;
uint16 wInfoLen;
uint32 dwAllNo,dwHandle,dwMaxNo;
BOOL closeHandle=TRUE;

	wLen = 0;
	*bNext	= FALSE;
	switch(oi)
	{
	case 0xF209:
		if(!StartRecRead_OAD(0xF2090C00,&dwAllNo,&dwHandle))
		{
			dwAllNo	= 0;
			closeHandle	= FALSE;
		}		
		dwMaxNo = (uint16)(dwMaxBufLen/17);
		wLen = 0;
		if(dwAllNo > dwOffset)
		{
			if((uint16)(dwAllNo-dwOffset) > dwMaxNo)
				*bNext	= TRUE;
			else
				dwMaxNo	= (uint16)(dwAllNo-dwOffset);
		}
		else
			dwMaxNo	= 0;
		pData[wLen++] = dt_array;
		wLen += gdw698Buf_Num(&pData[wLen],&dwMaxNo,TD21);
		for (wIndex=0;(wIndex<dwMaxNo);wIndex++)
		{
			wInfoLen	= sizeof(OOP_NODEVERSIONINFO_T);
			RecRead_OAD(dwHandle,0xF2090C00,(uint8*)&NodeVerInfo,&wInfoLen);
			pData[wLen++] = dt_structure;
			pData[wLen++] = 6;

			pData[wLen++] = dt_octet_str;
			pData[wLen++] = 6;
			memcpy(&pData[wLen],NodeVerInfo.addr.nValue,6);
			wLen	+= 6;
			pData[wLen++] = dt_enum;
			pData[wLen++] = NodeVerInfo.type;
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pData[wLen],&NodeVerInfo.wVer,TD21);
			pData[wLen++] = dt_date;
			wLen += gdw698buf_DATE(&pData[wLen],&NodeVerInfo.dtVer,TD21);
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = 2;
			memcpy(&pData[wLen],NodeVerInfo.factory.value,2);
			wLen += 2;
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = 2;
			memcpy(&pData[wLen],NodeVerInfo.ic.value,2);
			wLen += 2;
		}
		if(closeHandle)
			EndRecRead_OAD(dwHandle);		
		break;
	default:
		break;
	}
	return wLen;
}

uint16 _Class22_20_get(uint16 oi,uint8 *pData)
{
uint16 wLen=0;
	if(oi == 0xF209)
	{
		uint16 wNetWorkSize = 0;
		BOOL bRc;

		if (GetUserType() == MAR_JI_LIN)
			bRc = TRUE;
		else if (DB_Read_Normal(1,0xF2091400,&wNetWorkSize,2))
			bRc = FALSE;
		else
			bRc = TRUE;

		if(bRc)
		{//先取数据中心,没有再透传网络规模
			TTrans Trans={0};
			uint8  byData[32] = {0x68,0x0F,0x00,0x43,0x00,0x00,0x00,0x00,0x00,0xCF,0x10,0x01,0x01,0x24,0x16};
			Trans.portoad.value = 0xF2090201;
			Trans.dwMaxCharTimeOut	= 800;
			Trans.dwMaxRxTimeOut	= 45*1000;
			Trans.pTx	= &byData[0];
			Trans.wTxLen = 15;
			Trans.pRx	= &byData[0];
			Trans.wRxLen= 32;	
			if(TransparentSend(&Trans))
			{
				if(Trans.wRxLen && byData[Trans.wRxLen-1]==0x16)
					wNetWorkSize = MW(byData[Trans.wRxLen-3],byData[Trans.wRxLen-4]);
			}
		}
		pData[wLen++] = dt_long_unsigned;
        wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wNetWorkSize,TD21);
	}
	return wLen;
}

uint16 Class22_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://1．逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 4://配置参数
		wLen	= _Class22_4_get(oi,pData);
		break;
	case 5:
		wLen	= _Class22_5_get(oi,pData,dwOffset,dwMaxBufLen,bNext);
		break;
	case 6:
		wLen	= _Class22_6_get(oi,pData);
		break;
	case 7:
		wLen	= _Class22_7_get(oi,pData,dwOffset,dwMaxBufLen,bNext);
		break;
	case 8:
		wLen	= _Class22_8_get(oi,pData);
		break;
	case 9:
		wLen	= _Class22_9_get(oi,pData);
		break;
	case 10: //相位信息
		wLen	= _Class22_10_get(oi,pData,dwOffset,dwMaxBufLen,bNext);
		break;
	case 11: //台区识别启停标记
		wLen	= _Class22_11_get(oi,pData);
		break;
	case 12: //
		wLen 	= _Class22_12_get(oi,pData,dwOffset,dwMaxBufLen,bNext);
		break;
	case 20: //网络规模
		wLen	= _Class22_20_get(oi,pData);
		break;
	}
	if(wLen && LLBYTE(oadd))
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

DAR _Class22_4_set(uint16 oi,uint8 *pData)
{
DAR dr=dar_success;
uint16 wLen=0;

	switch(oi)
	{
	case 0xF203:
		{
			OOP_SWITCHIN_FLAG_T cfg={0};	
			if((pData[wLen] != dt_structure)||(pData[wLen+1] != 2))
				return dar_type_unmatched;
			wLen	+=2;
			if((pData[wLen] != dt_bit_string)||(pData[wLen+1] != 8))
				return dar_type_unmatched;
			wLen	+= 2;
			wLen	+= gdw698buf_Bit8Str(&pData[wLen],&cfg.inputFlag.nValue,TD12);				
			if((pData[wLen] != dt_bit_string)||(pData[wLen+1] != 8))
				return dar_type_unmatched;
			wLen	+= 2;
			wLen	+= gdw698buf_Bit8Str(&pData[wLen],&cfg.attrFlag.nValue,TD12);	
			if(!DB_Write_Normal(0,0xF2030400,&cfg,sizeof(OOP_SWITCHIN_FLAG_T)))			
				return dar_read_write_denied;
		}
		break;
	case 0xF204:
		{
			OOP_ANALOG_CONFIG_T cfg;
			uint32 i;

			if (pData[wLen++] != dt_array)
				return dar_type_unmatched;
			cfg.nNum = pData[wLen++];
			if (cfg.nNum > OOP_MAX_DCANALOG)
				cfg.nNum = OOP_MAX_DCANALOG;
			for (i = 0; i < cfg.nNum; i++) {
				DCCFGPARAM *para = &cfg.param[i];
				if (pData[wLen++] != dt_structure)
					return dar_type_unmatched;
				if (pData[wLen++] != 3)
					return dar_type_unmatched;
				if (pData[wLen++] != dt_double_long)
					return dar_type_unmatched;
				wLen += gdw698Buf_double_long(pData + wLen, (int32 *)&para->startValue, TD12);
				if (pData[wLen++] != dt_double_long)
					return dar_type_unmatched;
				wLen += gdw698Buf_double_long(pData + wLen, (int32 *)&para->endValue, TD12);
				if (pData[wLen++] != dt_Scaler_Unit)
					return dar_type_unmatched;
				para->value.scaler = (int8)pData[wLen++];
				para->value.unit = pData[wLen++];
			}
			if (!DB_Write_Normal(0,0xF2040400,&cfg,sizeof(OOP_ANALOG_CONFIG_T)))
				return dar_read_write_denied;
		}
		break;
	case 0xF206:
		{//允许告警时段
			OOP_WARNINGTIME_T cfg={0};
			uint16 i;			
			if(pData[wLen++] != dt_array)
				return dar_type_unmatched;
			cfg.nNum	= pData[wLen++];
			if(cfg.nNum > OOP_MAX_WARINGTIME)
				cfg.nNum	= OOP_MAX_WARINGTIME;
			for(i=0;i<cfg.nNum;i++)
			{
				if((pData[wLen] != dt_structure) && (pData[wLen+1] != 2))
					return dar_type_unmatched;
				wLen	+= 2;			
				if(pData[wLen++] != dt_time)
					return dar_type_unmatched;				
				wLen	+= gdw698buf_TIME(&pData[wLen],&cfg.period[i].startTime,TD12);
				if(pData[wLen++] != dt_time)
					return dar_type_unmatched;
				wLen	+= gdw698buf_TIME(&pData[wLen],&cfg.period[i].endTime,TD12);
			}
			if (!DB_Write_Normal(0,0xF2060400,&cfg,sizeof(OOP_WARNINGTIME_T)))
			{
				return dar_read_write_denied;
			}
		}
		break;
	default:
		dr=dar_read_write_denied;
		break;
	}
	return dr;
}

DAR _Class22_6_set(uint16 oi,uint8 *pData)
{
DAR dr=dar_success;
uint16 wLen=0,i=0;

	switch(oi)
	{
	case 0xF209:
		{
			TI ti;
			if((pData[wLen++] != dt_TI))
				return dar_type_unmatched;
			wLen	+= gdw698buf_TI(&pData[wLen],&ti,TD12);
			DB_Write_Normal(0,0xF2090600,&ti,sizeof(OOP_TI_T));
		}
		break;
	case 0xF20B:
		{
			OOP_BTWORKPARAMS_T cfg;
			if((pData[wLen++] != dt_array))
				return dar_type_unmatched;
			cfg.nNum	= pData[wLen++];
			if(cfg.nNum > 6)
				cfg.nNum	= 6;
			for(i=0;i<cfg.nNum;i++)
			{
				if((pData[wLen] != dt_structure) && (pData[wLen+1] != 4))
					return dar_type_unmatched;
				wLen	+= 2;
				if((pData[wLen++] != dt_OAD))
					return dar_type_unmatched;
				wLen	+= gdw698buf_OAD(&pData[wLen],&cfg.param[i].oad.value,TD12);
				if((pData[wLen++] != dt_unsigned))
					return dar_type_unmatched;
				cfg.param[i].nPowerLevel = pData[wLen++];
				if((pData[wLen++] != dt_long_unsigned))
					return dar_type_unmatched;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.param[i].nBroadCastInterval,TD12);
				if((pData[wLen++] != dt_long_unsigned))
					return dar_type_unmatched;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.param[i].nScanPeriod,TD12);
			}
			DB_Write_Normal(0,0xF20B0600,&cfg,sizeof(OOP_BTWORKPARAMS_T));
		}
	default:
		dr=dar_read_write_denied;
		break;
	}
	return dr;
}

DAR _Class22_9_set(uint16 oi,uint8 *pData)
{
DAR dr=dar_success;
uint16 wLen=0;

	switch(oi)
	{
	case 0xF209:
		{
			if((pData[wLen++] != dt_unsigned))
				return dar_type_unmatched;
			DB_Write_Normal(0,0xF2090900,&pData[wLen],1);
		}
		break;
	default:
		dr=dar_read_write_denied;
		break;
	}
	return dr;
}

DAR _Class22_11_set(uint16 oi,uint8 *pData)
{
DAR dr=dar_success;
uint16 wLen=0;

	switch(oi)
	{
	case 0xF209:
		{
			if((pData[wLen++] != dt_unsigned))
				return dar_type_unmatched;
			DB_Write_Normal(0,0xF2090B00,&pData[wLen],1);
		}
		break;
	case 0xF20B:
		{
			OOP_OCTETVAR64_T  strData;
			if((pData[wLen++] != dt_octet_str))
				return dar_type_unmatched;
			strData.nNum = pData[wLen++];
			memcpy(strData.value,&pData[wLen],strData.nNum);
			wLen += strData.nNum;
			DB_Write_Normal(0,0xF20B0B00,&strData,sizeof(OOP_OCTETVAR64_T));
			bBTInit = TRUE;
		}
		break;
	default:
		dr=dar_read_write_denied;
		break;
	}
	return dr;
}

DAR _Class22_13_set(uint16 oi,uint8 *pData)
{
DAR dr=dar_success;
uint16 wLen=0;

	switch(oi)
	{
	case 0xF209:
		{
			uint8 bySwitch;
			if((pData[wLen++] != dt_enum))
				return dar_type_unmatched;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&bySwitch,TD12);
		//	SetHPLCDentInfoSwitch(bySwitch);
			{//禁止从节点上报使能
				TTrans Trans={0};
				uint8  byData0[100] = {0x68,0x10,0x00,0x3,0x00,0x00,0x00,0x25,0x80,0x06,0x05,0x02,0x00,0x00,0xF5,0x16};
				uint8  byData1[100] = {0x68,0x10,0x00,0x3,0x00,0x00,0x00,0x25,0x80,0x06,0x05,0x02,0x00,0x01,0xF6,0x16};
				Trans.portoad.value = 0xF2090201;
				Trans.dwMaxCharTimeOut	= 500;
				Trans.dwMaxRxTimeOut	= 5*1000;
				Trans.wTxLen = 16;
				if(bySwitch==0)
					Trans.pTx	= &byData0[0];
				else
					Trans.pTx	= &byData1[0];
				Trans.pRx	= &byData0[0];
				if(TransparentSend(&Trans))
				{
					if(Trans.wRxLen && byData0[Trans.wRxLen-1]==0x16)
						dr=dar_success;
					else
						dr=dar_read_write_denied;
				}
			}
		}
		break;
	default:
		dr=dar_read_write_denied;
		break;
	}
	return dr;
}

BOOL Class22_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint16 oi=HIWORD(oadd);
BOOL bNext=FALSE;
uint8 *pBuf;
	
	if(GetUserType() == MAR_JI_LIN)
	{
		if(oadd == 0xF2090601) //兼容吉林流水线设置周期OAD不对的问题
			oadd = 0xF2090600;
	}
	*rc	= dar_read_write_denied;
	if(LLBYTE(oadd))
	{	
		pBuf	= gdw698_malloc(1024);
		*rc		= dar_temporary_failure;
		if(NULL == pBuf)
			return FALSE;
		if(Class22_Get(oadd&0xFFFFFF00,0,pBuf,1024,&bNext) == 0)	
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
		pBuf	= pData;
	switch(LHBYTE(oadd))
	{
	case 2:		
		break;
	case 4://配置参数
		*rc	= _Class22_4_set(oi,pBuf);
		break;	
	case 6://更新周期
		*rc	= _Class22_6_set(oi,pBuf);
		break;
	case 9://宽带载波频段序号
		*rc	= _Class22_9_set(oi,pBuf);
		break;
	case 11://台区识别启停标记
		*rc = _Class22_11_set(oi,pBuf);
		break;
	case 13://拒绝节点上报使能标志
		*rc	= _Class22_13_set(oi,pBuf);
		break;
	default:
		*rc	= dar_object_class_inconsistent;
		break;
	}
	if(LLBYTE(oadd))
		gdw698_free(pBuf);
	return (*rc == dar_success);
}

BOOL Class22_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	*poutLen	= 0;
	switch(LHBYTE(oadd)) 
	{
	case 3: //终端端口授权功能
		{
			OOPM_ADDPORT_T portSetRight={0};			
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 2))
				return FALSE;
			wLen += 2;
			if (pData[wLen++] != dt_unsigned)
				return FALSE;
			portSetRight.index = pData[wLen++];
			if (pData[wLen++] != dt_unsigned)
				return FALSE;
			portSetRight.times = pData[wLen++];
			DB_Write_Normal(0,oadd,&portSetRight,sizeof(OOPM_ADDPORT_T));			
		}
		return TRUE;
	case 127://配置端口
		if((oi == 0xF200) || (oi == 0xF201))
		{//RS232/RS485
			uint32 oadd;			
			ComDCB portcfg={0};
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 3))
				return FALSE;
			wLen	+= 2;
			if(pData[wLen++] != dt_OAD)
				return FALSE;
			wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
			if(HIWORD(oadd) != 0xF200)
				return FALSE;
			if(pData[wLen++] != dt_COMDCB)
				return FALSE;
			wLen	+= gdw698buf_ComDCB(&pData[wLen],&portcfg,TD12);
			if(!ComDCBIsValid(&portcfg))
				return FALSE;
			if(pData[wLen++] != dt_enum)
				return FALSE;
			if(pData[wLen++] > 3)
				return FALSE;
			if (DB_Write_Normal(LLBYTE(oadd), (oadd&0xFFFFFF00), &portcfg, sizeof(ComDCB)))
			{
				return TRUE;
			}
		}
		else if(oi == 0xF202)
		{//红外
			uint32 oadd;			
			ComDCB portcfg={0};
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 2))
				return FALSE;
			wLen	+= 2;
			if(pData[wLen++] != dt_OAD)
				return FALSE;
			wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
			if(HIWORD(oadd) != 0xF202)
				return FALSE;
			if(pData[wLen++] != dt_COMDCB)
				return FALSE;
			wLen	+= gdw698buf_ComDCB(&pData[wLen],&portcfg,TD12);
			if(!ComDCBIsValid(&portcfg))
				return FALSE;
			if (DB_Write_Normal(0,oadd,&portcfg,sizeof(ComDCB)))
			{
				return TRUE;
			}
			return TRUE;
		}
		else if(oi == 0xF205)
		{//继电器输出
			uint32 oadd2=0xF2050200;
			OOP_SWITCHOUT_T swcfg;
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 2))
				return FALSE;
			wLen	+= 2;
			if(!DB_Read_Normal(0,oadd2,&swcfg,sizeof(OOP_SWITCHOUT_T)))
				memset(&swcfg,0,sizeof(OOP_SWITCHOUT_T));
			swcfg.nNum = OOP_MAX_SWITCHOUT;
			if(pData[wLen++] != dt_OAD)
				return FALSE;
			wLen	+= gdw698buf_OAD(&pData[wLen],&oadd2,TD12);
			if((uint8)(LLBYTE(oadd2)) > OOP_MAX_SWITCHOUT)
				return FALSE;
			if(pData[wLen++] != dt_enum)
				return FALSE;
			swcfg.value[LLBYTE(oadd2)-1].attribute = pData[wLen++];
			if (DB_Write_Normal(0,(oadd2&0xFFFFFF00),&swcfg,sizeof(OOP_SWITCHOUT_T)))
			{
				return TRUE;
			}
		}
		else if(oi == 0xF209)
		{//透明转发（参数）
			uint32 num,txlen=0,i;
			uint16 timeout;
			TSA sa;
			TTrans Trans={0};
			memset(&Trans,0,sizeof(TTrans));
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 3))
				return FALSE;
			wLen	+= 2;
			//通信地址    TSA，
			if(pData[wLen++] != dt_TSA)
				return FALSE;
			wLen	+= gdw698buf_TSA(&pData[wLen],&sa,TD12,TRUE);
			//接收等到报文超时时间（秒）
			if(pData[wLen++] != dt_long_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&timeout,TD12);
			//透明转发命令
			if(pData[wLen++] != dt_octet_str)
				return FALSE;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
			Trans.portoad.value = 0xF2090201;
			Trans.dwMaxCharTimeOut	= 500;
			Trans.dwMaxRxTimeOut	= timeout*1000;
			Trans.pTx	= &pData[wLen];
			Trans.wTxLen = (uint16)num;
			Trans.pRx	= &pOutData[5];
			pOutData[txlen++]	= dt_octet_str;
			Trans.commdcb.baud = 6;
			Trans.commdcb.databits = 8;
			Trans.commdcb.parity	= 2;//.0x20;
			Trans.commdcb.stopbits	= 1;
			Trans.commdcb.flowctrl	= 0;
			if(TransparentSend(&Trans))
			{
				uint32 dwTmpp=Trans.wRxLen;
				txlen	+= (uint16)gdw698Buf_Num(&pOutData[txlen],&dwTmpp,TD21);
				for(i=0;i<Trans.wRxLen;i++)
				{
					pOutData[txlen++]	= pOutData[5+i];
				}
			}
			else
				pOutData[txlen++]	= 0;
			*poutLen	= txlen;
			return TRUE;
		}
		else if(oi == 0xF20B)
		{
			uint32 num = 0,byMode = 0;
			OOP_OAD_U oadd2;
			OOP_BLUETOOTHMOD_T cfg;

			memset(&cfg,0,sizeof(OOP_BLUETOOTHMOD_T));
			cfg.nMod = 2;
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 2))
				return FALSE;
			wLen	+= 2;
			if(pData[wLen++] != dt_OAD)
				return FALSE;
			wLen	+= gdw698buf_OAD(&pData[wLen],&oadd2.value,TD12);
			if((uint8)(LLBYTE(oadd2.value)-1) >= 6)
				return FALSE;
			cfg.nIdx = (uint8)(LLBYTE(oadd2.value)-1);
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 2))
				return FALSE;
			wLen	+= 2;
			if(LLBYTE(oadd2.value)==1 || LLBYTE(oadd2.value)==2)
			{
				if(pData[wLen++] != dt_visible_string)
					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
				cfg.info.info.nNum = num;
				memcpy(cfg.info.info.value,&pData[wLen],num);
				wLen += num;

				if(pData[wLen++] != dt_octet_str)
					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
				cfg.info.mac.nNum = num;
				memcpy(cfg.info.mac.value,&pData[wLen],num);
				wLen += num;
			}
			else
			{
				//if(pData[wLen++] != dt_octet_str)
				//	return FALSE;
				wLen++;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
				cfg.info.mac.nNum = num;
				memcpy(cfg.info.mac.value,&pData[wLen],num);
				wLen += num;
				if(pData[wLen++] != dt_octet_str)
					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
				cfg.info.info.nNum = num;
				memcpy(cfg.info.info.value,&pData[wLen],num);
				wLen += num;
				byMode = 1;
			}
			return bt_setSlaveMode(byMode,&cfg);
		}
		break;
	case 128://
		if((oi == 0xF20B))
		{//误差检定
			uint32 num = 0,i=0;
			OOPM_BLUETOOTHERRCHK_T oopCheck;
			memset(&oopCheck,0,sizeof(OOPM_BLUETOOTHERRCHK_T));
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 6))
				return FALSE;
			wLen	+= 2;
			if(pData[wLen++] != dt_OAD)
				return FALSE;
			wLen	+= gdw698buf_OAD(&pData[wLen],&oopCheck.oad.value,TD12);
			if(HIWORD(oopCheck.oad.value) != 0xF20B)
				return FALSE;
			if(pData[wLen++] != dt_enum)
				return FALSE;
			oopCheck.nType = pData[wLen++];
			if(pData[wLen++] != dt_unsigned)
				return FALSE;
			oopCheck.nFreq = pData[wLen++];
			//if(pData[wLen++] != dt_enum)
			wLen++;
			//	return FALSE;
			oopCheck.nPowerLevel = pData[wLen++];

			if(pData[wLen++] != dt_octet_str)
				return FALSE;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
			oopCheck.devAddr.nNum = num;
			memcpy(oopCheck.devAddr.value,&pData[wLen],num);
			wLen += num;

			if(pData[wLen++] != dt_array)
				return FALSE;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
			oopCheck.nPathNum = num;
			for(i=0;i<min(8,num);i++)
			{
				if(pData[wLen++] != dt_long_unsigned)
					return FALSE;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&oopCheck.pathNum[i],TD12);
			}
			return bt_CheckMeter(&oopCheck);
		}
		break;
	case 129://
		if((oi == 0xF20B))
		{//修改密钥		
			uint32 oadd;
			uint32 num = 0,i=0;
			OOP_BLUETOOTHMODS_T cfg;
			if( !DB_Read_Normal(0,0xF20B0200,&cfg,sizeof(OOP_BLUETOOTHMODS_T)) )
				cfg.nNum = 0;
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 2))
				return FALSE;
			wLen	+= 2;
			if(pData[wLen++] != dt_OAD)
				return FALSE;
			wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
			if(HIWORD(oadd) != 0xF20B)
				return FALSE;
			if(pData[wLen++] != dt_visible_string)
				return FALSE;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
			for (i=0;i<cfg.nNum;i++)
			{
				if(oadd==cfg.value[i].nIdx+0xF20B0200)
					break;
			}
			if(i>=cfg.nNum)
				cfg.nNum++;
			cfg.value[i].nIdx = oadd-0xF20B0200;
			cfg.value[i].pass.nNum = num;
			memcpy(cfg.value[i].pass.value,&pData[wLen],num);
			wLen += num;

			if (DB_Write_Normal(0,0xF20B0200,&cfg,sizeof(OOP_BLUETOOTHMODS_T)))
			{
				return TRUE;
			}
		}
		break;
	default:
		break;
	}
	return FALSE;
}

