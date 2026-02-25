///////////////////////////////////////////////////////////////
//	文 件 名 :Class26_net.c
//	文件功能 :7.3.26　以太网通信接口类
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

uint16 Class26_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
TSGDW698 *p=(TSGDW698*)GethGy();
uint16 oi=HIWORD(oadd),wTMMP;
uint16 wLen=0;
uint8 i;	

	*bNext	= FALSE;
	if(oi > 0x4517)	
	{		
		return 0;
	}
	switch(LHBYTE(oadd))
	{
	case 1://1．逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2:
		{
			OOP_ETHCONFIG_T cfg={0};					
			if(!DB_Read_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_ETHCONFIG_T)))
			{
				cfg.conmode = 1;
				cfg.workmode = 1;
				cfg.contype = 0;
				cfg.heart = 300;
			}
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 8;
			pData[wLen++]	= dt_enum;
			pData[wLen++]	= cfg.workmode;
			pData[wLen++]	= dt_enum;
			pData[wLen++]	= cfg.contype;
			pData[wLen++]	= dt_enum;
			pData[wLen++]	= cfg.conmode;			
			pData[wLen++]	= dt_array;			
			if(cfg.listenNum > OOP_MAX_LISTENS)
				cfg.listenNum	= OOP_MAX_LISTENS;
			pData[wLen++]	= (uint8)cfg.listenNum;		
			for(i=0;i<cfg.listenNum;i++)
			{
				pData[wLen++] = dt_long_unsigned;
                wTMMP   = cfg.listen[i];
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTMMP,TD21);				
			}
			pData[wLen++] = dt_octet_str;
			if(cfg.proxyip[0]||cfg.proxyip[1]||cfg.proxyip[2]||cfg.proxyip[3]||(p->byUsrType!=MAR_SHAN_XI))
			{
				pData[wLen++] = 4;
				pData[wLen++] = cfg.proxyip[0];
				pData[wLen++] = cfg.proxyip[1];
				pData[wLen++] = cfg.proxyip[2];
				pData[wLen++] = cfg.proxyip[3];
			}
			else
				pData[wLen++] = dt_null;
			pData[wLen++] = dt_long_unsigned;
			wTMMP   = cfg.proxyport;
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
			pData[wLen++]	= dt_array;
			if(cfg.nNum > OOP_MAX_HOST)
				cfg.nNum	= OOP_MAX_HOST;			
			pData[wLen++]	= (uint8)(cfg.nNum);
			for(i=0;i<cfg.nNum;i++)
			{
				pData[wLen++] = dt_structure;
				pData[wLen++] = 2;
				pData[wLen++] = dt_octet_str;
				pData[wLen++]	= 4;
				pData[wLen++]	= cfg.master[i].ip[0];
				pData[wLen++]	= cfg.master[i].ip[1];
				pData[wLen++]	= cfg.master[i].ip[2];
				pData[wLen++]	= cfg.master[i].ip[3];
				pData[wLen++] = dt_long_unsigned;
                wTMMP   = cfg.master[i].port;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTMMP,TD21);
			}			
		}
		break;
	case 4:
		{
			OOP_ETHIP_T cfg={0};
			DB_Read_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_ETHIP_T));
			pData[wLen++]	= dt_structure;
			pData[wLen++]	= 6;
			pData[wLen++]	= dt_enum;
			pData[wLen++]	= cfg.ipConfig;
			pData[wLen++]	= dt_octet_str;
			pData[wLen++]	= 4;
			pData[wLen++]	= cfg.ip[0];
			pData[wLen++]	= cfg.ip[1];
			pData[wLen++]	= cfg.ip[2];
			pData[wLen++]	= cfg.ip[3];
			pData[wLen++]	= dt_octet_str;
			pData[wLen++]	= 4;
			pData[wLen++]	= cfg.mask[0];
			pData[wLen++]	= cfg.mask[1];
			pData[wLen++]	= cfg.mask[2];
			pData[wLen++]	= cfg.mask[3];
			pData[wLen++]	= dt_octet_str;
			pData[wLen++]	= 4;
			pData[wLen++]	= cfg.ipGateway[0];
			pData[wLen++]	= cfg.ipGateway[1];
			pData[wLen++]	= cfg.ipGateway[2];
			pData[wLen++]	= cfg.ipGateway[3];	
			pData[wLen++] = dt_visible_string;
			if(cfg.pppoeUser.nNum > 64)
				cfg.pppoeUser.nNum	= 64;
			pData[wLen++]	= (uint8)(cfg.pppoeUser.nNum);
			if(cfg.pppoeUser.nNum)	
				memcpy(&pData[wLen],&cfg.pppoeUser.value[0],cfg.pppoeUser.nNum);
			wLen	+= (uint8)(cfg.pppoeUser.nNum);
			pData[wLen++] = dt_visible_string;
			if(cfg.pppoePwd.nNum > 64)
				cfg.pppoePwd.nNum	= 64;
			pData[wLen++]	= (uint8)(cfg.pppoePwd.nNum);
			if(cfg.pppoePwd.nNum)
				memcpy(&pData[wLen],&cfg.pppoePwd.value[0],cfg.pppoePwd.nNum);						
			wLen	+= (uint8)(cfg.pppoePwd.nNum);
		}
		break;
	case 5:
		{
			OOP_ETHMAC_T cfg={0};
			DB_Read_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_ETHMAC_T));			
			pData[wLen++]	= dt_octet_str;
			pData[wLen++]	= 6;
			pData[wLen++]	= cfg.data[0];
			pData[wLen++]	= cfg.data[1];
			pData[wLen++]	= cfg.data[2];
			pData[wLen++]	= cfg.data[3];
			pData[wLen++]	= cfg.data[4];
			pData[wLen++]	= cfg.data[5];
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

BOOL Class26_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint16 oi=HIWORD(oadd),wTMMP;
BOOL bNext=FALSE;
uint8 Buf[MAX_PARA_BUF_LEN];
uint8 *pBuf;
uint16 wLen=0;

	*rc	= dar_object_unavailable;
	if(oi > 0x4517)
	{
		return FALSE;
	}
	if(LLBYTE(oadd))
	{
		if(Class26_Get((oadd&0xFFFFFF00),0,Buf,MAX_PARA_BUF_LEN,&bNext) == 0)	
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
	case 2://2.通信配置
		{
			OOP_ETHCONFIG_T cfg={0};
			uint8 i,byNum;
			*rc	= dar_type_unmatched;
			if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 8))
				return FALSE;	
			wLen	+= 2;
			if((pBuf[wLen] != dt_enum)||(pBuf[wLen+2] != dt_enum)||(pBuf[wLen+4] != dt_enum))
				return FALSE;			
			cfg.workmode	= pBuf[wLen+1];
			cfg.contype		= pBuf[wLen+3];
			cfg.conmode		= pBuf[wLen+5];
			wLen	+= 6;
			if(pBuf[wLen++] != dt_array)
				return FALSE;
			byNum	= pBuf[wLen++];
			if (byNum > OOP_MAX_LISTENS)
				byNum = OOP_MAX_LISTENS;
			cfg.listenNum = byNum;
			for(i=0;i<byNum;i++)
			{
				if(pBuf[wLen++] != dt_long_unsigned)
					return FALSE;
				wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
				cfg.listen[i]    = wTMMP;
			}
			if(pBuf[wLen++] != dt_octet_str)
				return FALSE;	
			if(pBuf[wLen++] != 4)
				return FALSE;
			cfg.proxyip[0] = pBuf[wLen++];
			cfg.proxyip[1] = pBuf[wLen++];
			cfg.proxyip[2] = pBuf[wLen++];
			cfg.proxyip[3] = pBuf[wLen++];
			if(pBuf[wLen++] != dt_long_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
			cfg.proxyport  = wTMMP;
			if(pBuf[wLen++] != dt_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_unsigned(&pBuf[wLen],&cfg.dail.body,TD12);
			if(pBuf[wLen++] != dt_long_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_long_unsigned(&pBuf[wLen],&wTMMP,TD12);
			cfg.heart   = wTMMP;
			return DB_Write_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_ETHCONFIG_T));
		}
	case 3://3.主站通信参数表
		{
			OOP_MASTERPARAMS_T cfg={0};
			uint8 i,byNum;
			*rc	= dar_type_unmatched;
			if(pBuf[wLen++] != dt_array)
				return FALSE;
			byNum	= pBuf[wLen++];
			if (byNum > OOP_MAX_HOST)
				byNum = OOP_MAX_HOST;
			for(i=0;i<byNum;i++)
			{
				if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 2))
					return FALSE;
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
			}
			cfg.nNum	= byNum;
			return DB_Write_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_MASTERPARAMS_T));
		}
		break;
	case 4://4.终端IP
		{
			OOP_ETHIP_T cfg={0};
			*rc	= dar_type_unmatched;
			if((pBuf[wLen] != dt_structure)||(pBuf[wLen+1] != 6))
				return FALSE;			
			wLen	+= 2;
			if(pBuf[wLen++] != dt_enum)
				return FALSE;
			cfg.ipConfig	= pBuf[wLen++];
			if(pBuf[wLen++] != dt_octet_str)
				return FALSE;	
			if (pBuf[wLen++] != 4)
				return FALSE;
			cfg.ip[0]	= pBuf[wLen++];
			cfg.ip[1]	= pBuf[wLen++];
			cfg.ip[2]	= pBuf[wLen++];
			cfg.ip[3]	= pBuf[wLen++];
			if(pBuf[wLen++] != dt_octet_str)
				return FALSE;
			if (cfg.ip[0]==0x0 || cfg.ip[3]==0x0 || cfg.ip[3]==0xFF)
				return FALSE;
			if (pBuf[wLen++] != 4)
				return FALSE;
			cfg.mask[0]	= pBuf[wLen++];
			cfg.mask[1]	= pBuf[wLen++];
			cfg.mask[2]	= pBuf[wLen++];
			cfg.mask[3]	= pBuf[wLen++];
			if(pBuf[wLen++] != dt_octet_str)
				return FALSE;
			if (pBuf[wLen++] != 4)
				return FALSE;
			cfg.ipGateway[0]	= pBuf[wLen++];
			cfg.ipGateway[1]	= pBuf[wLen++];
			cfg.ipGateway[2]	= pBuf[wLen++];
			cfg.ipGateway[3]	= pBuf[wLen++];	
			if(pBuf[wLen++] != dt_visible_string)
				return FALSE;
			cfg.pppoeUser.nNum	= pBuf[wLen++];
			if(cfg.pppoeUser.nNum > 64)
				cfg.pppoeUser.nNum	= 64;
			memcpy(&cfg.pppoeUser.value[0],&pBuf[wLen],cfg.pppoeUser.nNum);
			wLen	+= (uint8)(cfg.pppoeUser.nNum);
			if(pBuf[wLen++] != dt_visible_string)
				return FALSE;
			cfg.pppoePwd.nNum	= pBuf[wLen++];
			if(cfg.pppoePwd.nNum > 64)
				cfg.pppoePwd.nNum	= 64;
			memcpy(&cfg.pppoePwd.value[0],&pBuf[wLen],cfg.pppoePwd.nNum);
			wLen	+= (uint8)(cfg.pppoePwd.nNum);
			return DB_Write_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_ETHIP_T));
		}
		break;
	case 5://5.MAC地址
		{
			OOP_ETHMAC_T cfg={0};
			*rc	= dar_type_unmatched;
			if(pBuf[wLen++] != dt_octet_str)
				return FALSE;
			if (pBuf[wLen++] != 6)
				return FALSE;
			cfg.data[0] = pBuf[wLen++];
			cfg.data[1] = pBuf[wLen++];
			cfg.data[2] = pBuf[wLen++];
			cfg.data[3] = pBuf[wLen++];
			cfg.data[4] = pBuf[wLen++];
			cfg.data[5] = pBuf[wLen++];
			return DB_Write_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_ETHMAC_T));
		}
		break;
	default:
		*rc	= dar_object_class_inconsistent;
		return FALSE;
	}
	return TRUE;
}

