///////////////////////////////////////////////////////////////
//	文 件 名 :Class25_gprs.c
//	文件功能 :7.3.25　无线公网通信接口类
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
#include "../SGDW698/SGDW698.h"
static uint8 getStrLen(char *s)
{
uint8 i=0;

	for (i=0;i<min(strlen(s),50);i++)
	{
		if(!( (s[i]>='a' && s[i]<='z')
			|| (s[i]>='A' && s[i]<='Z')
			|| (s[i]>='0' && s[i]<='9') ) )
			break;
	}
	return i;
}

static uint8 _GetGprsDescriptor(uint8 byGPRSNo, uint8 *pBuf)
{
char szInfo[50]={0};
WL00020011_T cfg={0};
uint8 byLen;

	WIRELESS_read_dialinfo(byGPRSNo,&cfg);
	DF_sprintf(szInfo,"type=%02X%02X",cfg.netOperator,cfg.netType);
	strcat(szInfo,";id=");
	byLen = (uint8)strlen(szInfo);
	memcpy(&szInfo[byLen],cfg.simIMSI,strlen((char*)cfg.simIMSI));
	byLen = (uint8)strlen(szInfo);
	memcpy(pBuf,szInfo,byLen);
	return byLen;
}

uint16 Class25_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
TSGDW698 *p=(TSGDW698*)GethGy();
uint16 oi=HIWORD(oadd);
uint16 wLen=0,wTMMP=0;
uint8 i,byLen=0;
WL00020011_T cfg={0};

	*bNext	= FALSE;
	if (oi > 0x4501)
	{//2路GPRS
		return 0;
	}
	switch(LHBYTE(oadd))
	{
	case 1://1．逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2:
		{
			OOP_GPRSCONFIG_T cfg={0};			
			if(!DB_Read_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_GPRSCONFIG_T)))
			{
				cfg.apn.apn.nNum = 0;
				cfg.apn.username.nNum = 0;
				cfg.apn.pwd.nNum = 0;
				cfg.conmode		= 1;
				cfg.contype		= 0;
				cfg.workmode	= 1;
				cfg.heart		= 300;
			}
			pData[wLen++] = dt_structure;
			pData[wLen++] = 12;
			pData[wLen++] = dt_enum;
			pData[wLen++]	= cfg.workmode;
			pData[wLen++] = dt_enum;
			pData[wLen++]	= cfg.linetype;
			pData[wLen++] = dt_enum;
			pData[wLen++]	= cfg.contype;
			pData[wLen++] = dt_enum;
			pData[wLen++]	= cfg.conmode;
			pData[wLen++] = dt_array;
			if(cfg.listenNum > OOP_MAX_LISTENS)
				cfg.listenNum	= OOP_MAX_LISTENS;
			pData[wLen++]	= (uint8)(cfg.listenNum);
			for(i=0;i<cfg.listenNum;i++)
			{
				pData[wLen++] = dt_long_unsigned;
				wTMMP   = cfg.listen[i];
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTMMP,TD21);
			}
			pData[wLen++] = dt_visible_string;
			if((uint8)cfg.apn.apn.nNum > 64)
				cfg.apn.apn.nNum	= 64;
			pData[wLen++]	= (uint8)(cfg.apn.apn.nNum);
			if(cfg.apn.apn.nNum)
				memcpy(&pData[wLen],&cfg.apn.apn.value[0],cfg.apn.apn.nNum);
			wLen	+= (uint16)(cfg.apn.apn.nNum);
			pData[wLen++] = dt_visible_string;
			if(cfg.apn.username.nNum > 64)
				cfg.apn.username.nNum	= 64;
			pData[wLen++]	= (uint8)(cfg.apn.username.nNum);
			if(cfg.apn.username.nNum)
				memcpy(&pData[wLen],&cfg.apn.username.value[0],cfg.apn.username.nNum);
			wLen	+= (uint16)(cfg.apn.username.nNum);
			pData[wLen++] = dt_visible_string;
			if(cfg.apn.pwd.nNum > 64)
				cfg.apn.pwd.nNum	= 64;
			pData[wLen++]	= (uint8)(cfg.apn.pwd.nNum);
			memcpy(&pData[wLen],&cfg.apn.pwd.value[0],cfg.apn.pwd.nNum);
			wLen	+= (uint16)(cfg.apn.pwd.nNum);
			pData[wLen++] = dt_octet_str;
			if(cfg.apn.proxyip[0] || cfg.apn.proxyip[1] || cfg.apn.proxyip[2] || cfg.apn.proxyip[3]||(p->byUsrType!=MAR_SHAN_XI))
			{
				pData[wLen++] = 4;
				pData[wLen++] = cfg.apn.proxyip[0];
				pData[wLen++] = cfg.apn.proxyip[1];
				pData[wLen++] = cfg.apn.proxyip[2];
				pData[wLen++] = cfg.apn.proxyip[3];
			}
			else
				pData[wLen++] = dt_null;
			pData[wLen++] = dt_long_unsigned;
            wTMMP   = cfg.apn.proxyport;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTMMP,TD21);
			pData[wLen++] = dt_unsigned;
			wLen	+= gdw698Buf_unsigned(&pData[wLen],&cfg.dail.body,TD21);
			pData[wLen++] = dt_long_unsigned;
            wTMMP   = cfg.heart;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTMMP,TD21);
		}
		break;
	case 3:
		{
			OOP_MASTERPARAMS_T cfg={0};
			DB_Read_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_MASTERPARAMS_T));
			pData[wLen++] = dt_array;
			if(cfg.nNum > 2)
				cfg.nNum	= 2;
			pData[wLen++]	= (uint8)(cfg.nNum);
			for(i=0;i<cfg.nNum;i++)
			{
				pData[wLen++] = dt_structure;
				pData[wLen++] = 2;
				pData[wLen++] = dt_octet_str;
				pData[wLen++] = 4;
				pData[wLen++] = cfg.master[i].ip[0];
				pData[wLen++] = cfg.master[i].ip[1];
				pData[wLen++] = cfg.master[i].ip[2];
				pData[wLen++] = cfg.master[i].ip[3];
				pData[wLen++] = dt_long_unsigned;
				wTMMP   = cfg.master[i].port;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTMMP,TD21);
			}
		}
		break;
	case 4:
		{
			OOP_SMS_T cfg={0};
			uint16 wTmplen;

			if (!DB_Read_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_SMS_T)))
			{
				pData[wLen++] = dt_structure;
				pData[wLen++] = 3;
				pData[wLen++] = dt_visible_string;
				pData[wLen++] = 0;
				pData[wLen++] = dt_array;
				pData[wLen++] = 1;
				pData[wLen++] = dt_visible_string;
				pData[wLen++] = 0;
				pData[wLen++] = dt_array;
				pData[wLen++] = 1;
				pData[wLen++] = dt_visible_string;
				pData[wLen++] = 0;
				break;
			}
			pData[wLen++] = dt_structure;
			pData[wLen++] = 3;
			pData[wLen++] = dt_visible_string;
			pData[wLen++]	= (uint8)strlen(cfg.centernum);
			memcpy(&pData[wLen],cfg.centernum,strlen(cfg.centernum));
			wLen	+= (uint16)strlen(cfg.centernum);
			pData[wLen++] = dt_array;
			if(cfg.hostnum.nNum > OOP_MAX_HOST)
				cfg.hostnum.nNum	= OOP_MAX_HOST;
			pData[wLen++]	= (uint8)(cfg.hostnum.nNum);
			for(i=0;i<cfg.hostnum.nNum;i++)
			{
				wTmplen = (uint16)min(strlen(cfg.hostnum.item[i].value),16);
				pData[wLen++] = dt_visible_string;
				pData[wLen++]	= (uint8)wTmplen;
					memcpy(&pData[wLen],&cfg.hostnum.item[i].value[0],wTmplen);
				wLen	+= wTmplen;
			}
			pData[wLen++] = dt_array;
			if(cfg.localnum.nNum > OOP_MAX_HOST)
				cfg.localnum.nNum	= OOP_MAX_HOST;
			pData[wLen++]	= (uint8)(cfg.localnum.nNum);
			for(i=0;i<cfg.localnum.nNum;i++)
			{
				wTmplen = (uint16)min(strlen(cfg.localnum.item[i].value),16);
				pData[wLen++] = dt_visible_string;
				pData[wLen++]	= (uint8)wTmplen/*cfg.localnum.item[i].nNum*/;
				memcpy(&pData[wLen],&cfg.localnum.item[i].value[0],wTmplen);
				wLen	+= wTmplen;
			}
		}
		break;
	case 5://版本信息
		{
			WL00020010_T cfg={0};
			WIRELESS_read_moduleinfo(HLBYTE(oadd)+1, &cfg);
			pData[wLen++] = dt_structure;
			pData[wLen++] = 6;
			//.厂商代码       visible-string(SIZE (4))，
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = 4;
			memcpy(&pData[wLen],cfg.szFactory,4);
			wLen	+= 4;
			//.软件版本号     visible-string(SIZE (4))，
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = 4;
			memcpy(&pData[wLen],cfg.szSoftVer,4);
			wLen	+= 4;
			//软件版本日期   visible-string(SIZE (6))，
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = 6;
			memcpy(&pData[wLen],cfg.szSoftDate,6);
			wLen	+= 6;
			//硬件版本号     visible-string(SIZE (4))，
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = 4;
			memcpy(&pData[wLen],cfg.szHardVer,4);
			wLen	+= 4;
			//硬件版本日期   visible-string(SIZE (6))，
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = 6;
			memcpy(&pData[wLen],cfg.szHardDate,6);
			wLen	+= 6;
			//厂家扩展信息   visible-string(SIZE (8))
			pData[wLen++] = dt_visible_string;
			wTMMP = getStrLen(cfg.szModel);
			pData[wLen++] = (uint8)min(wTMMP,8);
			memcpy(&pData[wLen],cfg.szModel,min(wTMMP,8));
			wLen	+= min(wTMMP,8);
		}
		break;
	case 6://支持规约列表
		{
			uint8 byRealNum=0,byI,byNum=1;
			char szName[30];
			pData[wLen++] = dt_array;
			pData[wLen++] = 0;
			for(byI=0;byI<byNum;byI++)
			{
				pData[wLen++] = dt_visible_string;				
				strcpy(szName,"DLT698_45");
				pData[wLen]	= (uint8)strlen(szName);
				memcpy(&pData[wLen+1],szName,pData[wLen]);
				wLen	+= pData[wLen]+1;
				byRealNum++;
			}
			pData[1]	= byRealNum;
		}
		break;
	case 7:// SIM卡的ICCID
		{
			WIRELESS_read_dialinfo(HLBYTE(oadd)+1, &cfg);
			byLen = getStrLen((char*)cfg.simCCID);
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = byLen;
			memcpy(&pData[wLen],cfg.simCCID,byLen);
			wLen	+= byLen;
		}
		break;
	case 8://IMSI
		{
			WIRELESS_read_dialinfo(HLBYTE(oadd)+1, &cfg);
			byLen = getStrLen((char*)cfg.simIMSI);
			pData[wLen++] = dt_visible_string;
			pData[wLen++] = byLen;
			memcpy(&pData[wLen],cfg.simIMSI,byLen);
			wLen	+= byLen;
		}
		break;
	case 9://信号强度
		{
			short nTmp;
			WIRELESS_read_dialinfo(HLBYTE(oadd)+1, &cfg);
			pData[wLen++] = dt_long;
			nTmp	= (short)cfg.signalValue;
			wLen	+= gdw698Buf_long(&pData[wLen],&nTmp,TD21);
		}
		break;
	case 10:// SIM卡号码
		{
			if((oi == 0x4500)||(oi == 0x4501))
			{
				OOP_450x_0a00 simCard={0};							
				DB_Read_Normal(0,oadd&0xFFFFFF00,&simCard,sizeof(OOP_450x_0a00));
				pData[wLen++] = dt_visible_string;
				if(simCard.byNum > 19)
					simCard.byNum = 19;
				pData[wLen++] = simCard.byNum;
				memcpy(&pData[wLen],simCard.SIMCardNo,simCard.byNum);
				wLen	+= simCard.byNum;					
			}
		}
		break;
	case 11://拨号IP
		{
			WIRELESS_read_dialinfo(HLBYTE(oadd)+1, &cfg);
			pData[wLen++] = dt_octet_str;
			pData[wLen++] = 4;
			pData[wLen++] = cfg.szIP[0];
			pData[wLen++] = cfg.szIP[1];
			pData[wLen++] = cfg.szIP[2];
			pData[wLen++] = cfg.szIP[3];
		}
		break;
	case 12:
		{
			uint8 *pbyLen;
			pData[wLen++] = dt_visible_string;
			pbyLen = &pData[wLen];
			wLen ++;
			*pbyLen = _GetGprsDescriptor((uint8)(HLBYTE(oadd)+1),&pData[wLen]);
			wLen += *pbyLen;
		}    
		break;
	case 14:
		{
			uint32 dwNum;
			uint16 wTMMP,i=0,j=0,byGroupNum=0;
			OOP_APNGROUP_T oopNetCfg;
			memset(&oopNetCfg,0,sizeof(OOP_APNGROUP_T));
			DB_Read_Normal(0,oadd&0xFFFFFF00,&oopNetCfg,sizeof(OOP_APNGROUP_T));
			pData[wLen++] = dt_array;
			dwNum = oopNetCfg.nNum;
			wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD21);
			byGroupNum = min(dwNum,OOP_MAX_NETTYPE);
			for (j=0;j<byGroupNum;j++)
			{
				pData[wLen++] = dt_structure;
				pData[wLen++] = 9;
				pData[wLen++] = dt_enum;
				pData[wLen++] = oopNetCfg.net[j].factory;
				pData[wLen++] = dt_enum;
				pData[wLen++] = oopNetCfg.net[j].network;

				pData[wLen++] = dt_visible_string;
				dwNum = oopNetCfg.net[j].apn.apn.nNum;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD21);
				memcpy(&pData[wLen],oopNetCfg.net[j].apn.apn.value,dwNum);
				wLen += dwNum;

				pData[wLen++] = dt_visible_string;
				dwNum = oopNetCfg.net[j].apn.username.nNum;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD21);  //用户名
				memcpy(&pData[wLen],oopNetCfg.net[j].apn.username.value,dwNum);
				wLen += dwNum;

				pData[wLen++] = dt_visible_string;
				dwNum = oopNetCfg.net[j].apn.pwd.nNum;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD21);  //密码
				memcpy(&pData[wLen],oopNetCfg.net[j].apn.pwd.value,dwNum);
				wLen += dwNum;

				pData[wLen++] = dt_octet_str;
				pData[wLen++] = 4;
				pData[wLen++] = oopNetCfg.net[j].apn.proxyip[0];
				pData[wLen++] = oopNetCfg.net[j].apn.proxyip[1];
				pData[wLen++] = oopNetCfg.net[j].apn.proxyip[2];
				pData[wLen++] = oopNetCfg.net[j].apn.proxyip[3];

				pData[wLen++] = dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&oopNetCfg.net[j].apn.proxyport,TD21);

				pData[wLen++] = dt_enum;
				pData[wLen++] = oopNetCfg.net[j].auth;
				pData[wLen++] = dt_array;
				dwNum = oopNetCfg.net[j].master.nNum;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&dwNum,TD21);
				for(i=0;i<oopNetCfg.net[j].master.nNum;i++)
				{
					pData[wLen++] = dt_structure;
					pData[wLen++] = 2;
					pData[wLen++] = dt_octet_str;
					pData[wLen++] = 4;
					pData[wLen++] = oopNetCfg.net[j].master.master[i].ip[0];
					pData[wLen++] = oopNetCfg.net[j].master.master[i].ip[1];
					pData[wLen++] = oopNetCfg.net[j].master.master[i].ip[2];
					pData[wLen++] = oopNetCfg.net[j].master.master[i].ip[3];
					pData[wLen++] = dt_long_unsigned;
					wTMMP = oopNetCfg.net[j].master.master[i].port;
					wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTMMP,TD21);
				}
			}
		}
		break;
	case 22:
		{//监测信息
			uint8 data[256]={0};
			char *p=NULL;
			int nCnt=0;
			char dest[18][40];
			uint32 dwTemp;
			int nTmp;
			memset(&dest[0][0],0,sizeof(dest));
			if(WIRELESS_Trans_AT(1,"NETDMSG",data,&wTMMP))
			{
				p = strstr((char *)data,":");
				if(p==NULL) return 0;
				p ++;
				nCnt = split(p,",",dest);
				if(nCnt>=15)
				{
					pData[wLen++] = dt_structure;
					pData[wLen++] = 4;
					//接收功率 RSRP
					pData[wLen++] = dt_double_long;
					nTmp = atoi(dest[12]);
					wLen += gdw698Buf_double_long(&pData[wLen],&nTmp,TD21);
					//接收质量 RSRQ
					pData[wLen++] = dt_double_long;
					nTmp = atoi(dest[13]);
					wLen += gdw698Buf_double_long(&pData[wLen],&nTmp,TD21);
					//信噪比 SINR
					pData[wLen++] = dt_double_long;
					nTmp = atoi(dest[14]);
					wLen += gdw698Buf_double_long(&pData[wLen],(int32 *)&nTmp,TD21);
					//频点 ARFCN
					pData[wLen++] = dt_double_long_unsigned;
					dwTemp = atoi(dest[6]);
					wLen += gdw698Buf_double_long_unsigned(&pData[wLen],&dwTemp,TD21);
				}
			}
		}
		break;
	case 23:
		{// 误码率
			short sRatio=99;// 99表示无法测量
			char *p=NULL;
			uint8 data[100]={0};
			int nCnt=0;
			char dst[18][40];
			memset(&dst[0][0],0,sizeof(dst));
			if(WIRELESS_Trans_AT(1,"CSQEX",data,&wTMMP))
			{
				p = strstr((char *)data,":");
				if(p) 
				{
					p ++;
					nCnt = split(p, ",", dst);
				if(nCnt)
						sRatio = (short)atoi(dst[3]);
				}
			}
			pData[wLen++] = dt_long;
			wLen += gdw698Buf_long(&pData[wLen],&sRatio,TD21);
		}
		break;
	case 24:
		{//小区编号
			uint8 data[256]={0};
			int nCnt=0;
			char dest[18][40];
			uint32 dwTemp=0;
			memset(&dest[0][0],0,sizeof(dest));
			if(WIRELESS_Trans_AT(1,"NETDMSG",data,&wTMMP))
			{
				nCnt = split((char *)&data,",",dest);
				if(nCnt>=3)
					dwTemp = a2Hex(&dest[2][0], strlen(&dest[2][0]));
			}
			pData[wLen++] = dt_octet_str;
			pData[wLen++] = 4;
			pData[wLen++] = HHBYTE(dwTemp);
			pData[wLen++] = HLBYTE(dwTemp);
			pData[wLen++] = LHBYTE(dwTemp);
			pData[wLen++] = LLBYTE(dwTemp);
		}
		break;
	case 25:
		{//网络制式
			pData[wLen++] = dt_enum;
			if( WIRELESS_read_dialinfo(HLBYTE(oadd)+1, &cfg) )
			{
				if((cfg.netType>=0) && (cfg.netType<=3))
					pData[wLen++] = (uint8)(cfg.netType+2);
				else
					pData[wLen++] = cfg.netType;
			}
			else
				pData[wLen++] = dt_null;
		}
		break;
	default:break;
	}
	if(wLen && LLBYTE(oadd))
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

BOOL Class25_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint16 oi=HIWORD(oadd),wTMMP;
BOOL bNext=FALSE;
uint8 Buf[MAX_PARA_BUF_LEN];
uint8 *pBuf;
uint16 wLen=0;

	*rc	= dar_object_unavailable;
	if(oi > 0x4501)
	{//2路GPRS
		return FALSE;
	}
	if(LLBYTE(oadd))
	{
		if(Class25_Get((oadd&0xFFFFFF00),0,Buf,MAX_PARA_BUF_LEN,&bNext) == 0)
		{
			return FALSE;
		}
		if(!set_X_data_of_buf(pData,LLBYTE(oadd),Buf))
			return FALSE;
		pBuf	= Buf;
	}
	else
		pBuf	= pData;
	switch(LHBYTE(oadd))
	{
	case 1:
		break;
	case 2:
		{
			OOP_GPRSCONFIG_T cfg={0};
			uint8 i,byNum;
			*rc	= dar_type_unmatched;
			if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 12))
				return FALSE;
			wLen	+= 2;
			if((pBuf[wLen] != dt_enum)||(pBuf[wLen+2] != dt_enum)
				||(pBuf[wLen+4] != dt_enum)||(pBuf[wLen+6] != dt_enum))
				return FALSE;
			cfg.workmode	= pBuf[wLen+1];
			cfg.linetype	= pBuf[wLen+3];
			cfg.contype		= pBuf[wLen+5];
			cfg.conmode		= pBuf[wLen+7];
			if((cfg.workmode > 2)||(cfg.linetype > 1)
				||(cfg.contype > 1)||(cfg.conmode > 1))
			{
				*rc	= dar_scope_of_access_violated;
				return FALSE;
			}
			wLen	+= 8;
			if(pBuf[wLen++] != dt_array)
				return FALSE;
			byNum	= pBuf[wLen++];
			if (byNum > OOP_MAX_LISTENS)
				byNum = OOP_MAX_LISTENS;
			cfg.listenNum	= byNum;
			for(i=0;i<byNum;i++)
			{
				if(pBuf[wLen++] != dt_long_unsigned)
					return FALSE;
				wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
				cfg.listen[i]    = wTMMP;
			}
			if(pBuf[wLen++] != dt_visible_string)
				return FALSE;
			cfg.apn.apn.nNum	= pBuf[wLen++];
			if(cfg.apn.apn.nNum > 64)
				cfg.apn.apn.nNum	= 64;
			if (cfg.apn.apn.nNum)
			{
				memcpy(&cfg.apn.apn.value[0],&pBuf[wLen],cfg.apn.apn.nNum);
				wLen	+= (uint16)(cfg.apn.apn.nNum);
			}			
			if(pBuf[wLen++] != dt_visible_string)
				return FALSE;
			cfg.apn.username.nNum	= pBuf[wLen++];
			if(cfg.apn.username.nNum > 64)
				cfg.apn.username.nNum	= 64;
			if(cfg.apn.username.nNum)
			{
				memcpy(&cfg.apn.username.value[0],&pBuf[wLen],cfg.apn.username.nNum);
				wLen	+= (uint16)(cfg.apn.username.nNum);
			}
			if(pBuf[wLen++] != dt_visible_string)
				return FALSE;
			cfg.apn.pwd.nNum	= pBuf[wLen++];
			if(cfg.apn.pwd.nNum > 64)
				cfg.apn.pwd.nNum	= 64;
			if(cfg.apn.pwd.nNum)
			{
				memcpy(&cfg.apn.pwd.value[0],&pBuf[wLen],cfg.apn.pwd.nNum);
				wLen	+= (uint16)(cfg.apn.pwd.nNum);
			}
			if(pBuf[wLen] == dt_null)
				wLen++;
			else
			{
				uint32 wNum = 0;
				if(pBuf[wLen++] != dt_octet_str)
 					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pBuf[wLen],&wNum,TD12);
				for (wTMMP=0;wTMMP<wNum;wTMMP++)
				{
					if(wTMMP>3)
						continue;
					cfg.apn.proxyip[wTMMP] = pBuf[wLen+wTMMP];
				}
				wLen += wNum;
			}
			if(pBuf[wLen++] != dt_long_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
			cfg.apn.proxyport  = wTMMP;
			if(pBuf[wLen++] != dt_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_unsigned(&pBuf[wLen],&cfg.dail.body,TD12);
			if(pBuf[wLen++] != dt_long_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
			cfg.heart   = wTMMP;
			DB_Write_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_GPRSCONFIG_T));			
		}
		break;
	case 3:
		{
			OOP_MASTERPARAMS_T cfg={0};			
			uint8 i,byNum;
			*rc	= dar_type_unmatched;
			if(pBuf[wLen++] != dt_array)
				return FALSE;
			byNum	= pBuf[wLen++];
			if(byNum > 2)
				byNum	= 2;
			cfg.nNum	= byNum;
			for(i=0;i<byNum;i++)
			{
				if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 2))
					return FALSE;
				if(i < 2)
				{
					wLen	+= 2;
					if(pBuf[wLen++] != dt_octet_str)
						return FALSE;
					if (pBuf[wLen++] != 4)
						return FALSE;
                    cfg.master[i].ip[0] = pBuf[wLen++];
                    cfg.master[i].ip[1] = pBuf[wLen++];
                    cfg.master[i].ip[2] = pBuf[wLen++];
                    cfg.master[i].ip[3] = pBuf[wLen++];
					if(pBuf[wLen++] != dt_long_unsigned)
						return FALSE;
					if (cfg.master[i].ip[0]==0x0 || cfg.master[i].ip[3]==0x0 || cfg.master[i].ip[3]==0xFF)
						return FALSE;
					wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
					cfg.master[i].port     = wTMMP;
					if (cfg.master[i].port==0x0 || cfg.master[i].port > 65536)
						return FALSE;
				}
				else
					wLen	+= (uint16)objGetDataLen((OBJ_DATA_TYPE)pBuf[wLen],&pBuf[wLen+1],MAX_NUM_NEST)+1;
			}
			DB_Write_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_MASTERPARAMS_T));
		}
		break;
	case 4:
		{
			OOP_SMS_T cfg={0};
			uint8 i,nNum=0;
			*rc	= dar_type_unmatched;
			if((pBuf[wLen] != dt_structure)&&(pBuf[wLen+1] != 3))
				return FALSE;
			wLen	+= 2;
			if(pBuf[wLen++] != dt_visible_string)
				return FALSE;
			nNum	= pBuf[wLen++];
			if(nNum > 16)
				nNum	= 16;
			if(nNum)
				memcpy(&cfg.centernum[0],&pBuf[wLen],nNum);
			wLen	+= nNum;
			if(pBuf[wLen++] != dt_array)
				return FALSE;
			cfg.hostnum.nNum	= pBuf[wLen++];
			if (cfg.hostnum.nNum > OOP_MAX_HOST)
				cfg.hostnum.nNum = OOP_MAX_HOST;
			for(i=0;i<cfg.hostnum.nNum ;i++)
			{
				if(pBuf[wLen++] != dt_visible_string)
					return FALSE;
				nNum	= pBuf[wLen++];
				if(nNum > 16)
					nNum	= 16;
				memcpy(&cfg.hostnum.item[i].value[0],&pBuf[wLen],nNum);
				wLen	+= nNum;
			}
			if(pBuf[wLen++] != dt_array)
				return FALSE;
			cfg.localnum.nNum	= pBuf[wLen++];
			if(cfg.localnum.nNum > OOP_MAX_HOST)
				cfg.localnum.nNum	= OOP_MAX_HOST;
			for(i=0;i<cfg.localnum.nNum;i++)
			{
				if(pBuf[wLen++] != dt_visible_string)
					return FALSE;
				nNum	= pBuf[wLen++];
				if(nNum > 16)
					nNum	= 16;
				memcpy(&cfg.localnum.item[i].value[0],&pBuf[wLen],nNum);
				wLen	+= nNum;
			}
			DB_Write_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_SMS_T));
		}
		break;
	case 10:
		{
			OOP_450x_0a00 simCard={0};			
			uint32 dwNum;
			if(pBuf[wLen++] != dt_visible_string)
				return FALSE;
			wLen	+= (uint16)gdw698Buf_Num(&pBuf[wLen],&dwNum,TD12);
			if(dwNum > 19)
				dwNum = 19;
			simCard.byNum	= (uint8)dwNum;
			memcpy(simCard.SIMCardNo,&pBuf[wLen],dwNum);
			DB_Write_Normal(0,oadd&0xFFFFFF00,&simCard,sizeof(OOP_450x_0a00));
		}
		break;
	case 5:
	case 6:
	case 7:
	case 8:
	case 9:
	case 11:
		*rc	= dar_read_write_denied;
		return FALSE;
	case 14:
		{
			uint32 dwNum;
			uint16 byNum=0,i=0,j=0,byGroupNum=0;
			OOP_APNGROUP_T oopNetCfg;
			*rc	= dar_type_unmatched;
			memset(&oopNetCfg,0,sizeof(OOP_APNGROUP_T));
			if(pBuf[wLen++] != dt_array)
				return FALSE;
			wLen	+= (uint16)gdw698Buf_Num(&pBuf[wLen],&dwNum,TD12);
			byGroupNum = min(dwNum,OOP_MAX_NETTYPE);
			oopNetCfg.nNum = byGroupNum;
			for (j=0;j<byGroupNum;j++)
			{
				if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 9))
					return FALSE;
				wLen += 2;
				if(pBuf[wLen++] != dt_enum)
					return FALSE;
				oopNetCfg.net[j].factory = pBuf[wLen++];
				if(pBuf[wLen++] != dt_enum)
					return FALSE;
				oopNetCfg.net[j].network = pBuf[wLen++];

				if(pBuf[wLen++] != dt_visible_string)
					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pBuf[wLen],&dwNum,TD12);
				oopNetCfg.net[j].apn.apn.nNum = dwNum;
				memcpy(oopNetCfg.net[j].apn.apn.value,&pBuf[wLen],dwNum);
				wLen += dwNum;

				if(pBuf[wLen++] != dt_visible_string)
					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pBuf[wLen],&dwNum,TD12);  //用户名
				oopNetCfg.net[j].apn.username.nNum = dwNum;
				memcpy(oopNetCfg.net[j].apn.username.value,&pBuf[wLen],dwNum);
				wLen += dwNum;

				if(pBuf[wLen++] != dt_visible_string)
					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pBuf[wLen],&dwNum,TD12);  //密码
				oopNetCfg.net[j].apn.pwd.nNum = dwNum;
				memcpy(oopNetCfg.net[j].apn.pwd.value,&pBuf[wLen],dwNum);
				wLen += dwNum;

				if(pBuf[wLen++] != dt_octet_str)
					return FALSE;
				wLen	+= (uint16)gdw698Buf_Num(&pBuf[wLen],&dwNum,TD12);  //代理服务器地址
				for (wTMMP=0;wTMMP<dwNum;wTMMP++)
				{
					if(wTMMP>3)
						continue;
					oopNetCfg.net[j].apn.proxyip[wTMMP] = pBuf[wLen+wTMMP];
				}
				wLen += dwNum;

				if(pBuf[wLen++] != dt_long_unsigned)
					return FALSE;
				wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&oopNetCfg.net[j].apn.proxyport,TD12);

				if(pBuf[wLen++] != dt_enum)
					return FALSE;
				oopNetCfg.net[j].auth = pBuf[wLen++];

				if(pBuf[wLen++] != dt_array)
					return FALSE;
				byNum	= pBuf[wLen++];
				if(byNum > 2)
					byNum	= 2;
				oopNetCfg.net[j].master.nNum	= byNum;
				for(i=0;i<byNum;i++)
				{
					if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 2))
						return FALSE;
					if(i < 2)
					{
						wLen	+= 2;
						if(pBuf[wLen++] != dt_octet_str)
							return FALSE;
						if (pBuf[wLen++] != 4)
							return FALSE;
						oopNetCfg.net[j].master.master[i].ip[0] = pBuf[wLen++];
						oopNetCfg.net[j].master.master[i].ip[1] = pBuf[wLen++];
						oopNetCfg.net[j].master.master[i].ip[2] = pBuf[wLen++];
						oopNetCfg.net[j].master.master[i].ip[3] = pBuf[wLen++];
						if(pBuf[wLen++] != dt_long_unsigned)
							return FALSE;
						if (oopNetCfg.net[j].master.master[i].ip[0]==0x0 || oopNetCfg.net[j].master.master[i].ip[3]==0x0
							|| oopNetCfg.net[j].master.master[i].ip[3]==0xFF)
							return FALSE;
						wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
						oopNetCfg.net[j].master.master[i].port     = wTMMP;
						if (oopNetCfg.net[j].master.master[i].port==0x0 || oopNetCfg.net[j].master.master[i].port > 65536)
							return FALSE;
					}
					else
						wLen	+= (uint16)objGetDataLen((OBJ_DATA_TYPE)pBuf[wLen],&pBuf[wLen+1],MAX_NUM_NEST)+1;
				}
			}
			DB_Write_Normal(0,oadd&0xFFFFFF00,&oopNetCfg,sizeof(OOP_APNGROUP_T));
		}
		break;
	default:
		*rc	= dar_object_class_inconsistent;
		return FALSE;
	}
	return TRUE;
}

