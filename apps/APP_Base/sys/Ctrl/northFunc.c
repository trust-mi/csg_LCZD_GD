///////////////////////////////////////////////////////////////
//	文 件 名 : northFunc.c
//	文件功能 : 南向设备规约控制
//	作    者 : 张东
//	创建时间 : 2025年10月06日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "northFunc.h"
#include "transproxy.h"
#include "dualChannel.h"
#include "flexible.h"
#include "vppCtrl.h"

//检查64507报文
static BOOL _check_frame_07(uint8 *buf,uint16 len,uint16 *dataOffset)
{
	TNorth_07Head *pHead;
	uint8 *pBuf=(uint8 *)buf;
	uint32 fmLen,nRc,offset=0,dataLen=len;
	
	while(1)
	{
		dataLen	= len-offset;
		nRc = SearchHead2(&pBuf[offset],dataLen,0,0x68,7,0x68);
		if(nRc)
		{
			offset	+= nRc;
			continue;
		}
		pHead	= (TNorth_07Head *)&pBuf[offset];
		fmLen = pHead->len + sizeof(TNorth_07Head) + sizeof(TNorth_07Tail);
		if(fmLen > 242)
		{
			offset++;
			continue;
		}
		if(fmLen > dataLen)
			return FALSE;
		//检验校验是否合格
		if(pBuf[pHead->len+offset+sizeof(TNorth_07Head)] != CheckSum(&pBuf[offset],pHead->len + sizeof(TNorth_07Head)))
			return FALSE;
		if(pBuf[pHead->len+offset+sizeof(TNorth_07Head)+1] != 0x16 )
			return FALSE;
		*dataOffset	= offset;
		return TRUE;
	}
}

#ifdef FUNC_VPP
static BOOL _check_frame_vpp(uint8 *buf,uint16 len,uint16 *dataOffset)
{
	TNorth_vppHead *pHead;
	uint8 *pBuf=(uint8 *)buf;
	uint32 fmLen,nRc,offset=0,dataLen=len;
	
	while(1)
	{
		dataLen	= len-offset;
		nRc = SearchHead2(&pBuf[offset],dataLen,0,0x68,7,0x68);
		if(nRc)
		{
			offset	+= nRc;
			continue;
		}
		pHead	= (TNorth_vppHead *)&pBuf[offset];
		fmLen = pHead->len + sizeof(TNorth_vppHead) + sizeof(TNorth_07Tail);
		if(fmLen > 242)
		{
			offset++;
			continue;
		}
		if(fmLen > dataLen)
			return FALSE;
		//检验校验是否合格
		if(pBuf[pHead->len+offset+sizeof(TNorth_vppHead)] != CheckSum(&pBuf[offset],pHead->len + sizeof(TNorth_vppHead)))
			return FALSE;
		if(pBuf[pHead->len+offset+sizeof(TNorth_vppHead)+1] != 0x16 )
			return FALSE;
		*dataOffset	= offset;
		return TRUE;
	}
}
#endif

//检查报文
static BOOL _check_frame(uint8 protocol,uint8 *buf,uint16 len,uint16 *dataOffset)
{
	switch(protocol)
	{
	case 0x01:
	case 0x0D:
		return _check_frame_07(buf,len,dataOffset);
#ifdef FUNC_VPP
	case 203:
		return _check_frame_vpp(buf,len,dataOffset);
#endif
	default:
		return FALSE;
	}
}

//生成645帧报文
static uint8 _make_64507_frame(uint8 *addr,uint8 ctrl,uint8 *apdu,uint8 apduLen,uint8 *outBuf)
{
	TNorth_07Head *pHead = (TNorth_07Head *)outBuf;
	TNorth_07Tail *ptail = NULL;
	uint8 *pBuf = (uint8 *)(pHead+1);
	uint8 i;
	
	pHead->s68 = pHead->e68 = 0x68;
	memcpy(pHead->addr,addr,6);
	pHead->ctrl = ctrl;
	pHead->len = apduLen;
	for (i=0;i<apduLen;i++)
		pBuf[i] = apdu[i]+0x33;
	ptail = (TNorth_07Tail *)&pBuf[apduLen];
	ptail->crc = CheckSum(pHead,sizeof(TNorth_07Head)+apduLen);;
	ptail->e16 = 0x16;
	return sizeof(TNorth_07Head)+apduLen+sizeof(TNorth_07Tail);
}


//生成645 apdu 数据内容
static BOOL _north_64507_frame(uint8 *addr,uint32 dataId,uint8 *data,uint16 dataLen,uint8 *buf,uint16 *len)
{
	uint8 apdu[128];
	uint8 apduLen = 0;
	uint8 ctrl;
	
	memset(apdu,0,sizeof(apdu));
	switch(dataId)
	{
	case 0x04001401: //控制断线检测
	case 0x04001402: //分闸通知命令
		if(data)
			ctrl = 0x14;
		else
			ctrl = 0x11;
		break;
	case 0x08000401: //空调制冷设置温度
	case 0x08000402: //空调制热设置温度
	case 0x08050000: //充电桩控制
		if(data)
			ctrl = 0x1C;
		else
			ctrl = 0x11;
		break;
	case 0xFFFFFFFF:
		ctrl = 0x1C;
		break;
	default:
		ctrl = 0x11;
		break;
	}
	if(ctrl != 0x1C)
	{
		apdu[apduLen++] = LLBYTE(dataId);
		apdu[apduLen++] = LHBYTE(dataId);
		apdu[apduLen++] = HLBYTE(dataId);
		apdu[apduLen++] = HHBYTE(dataId);
	}
	if(data)
	{
		memcpy(&apdu[apduLen],data,dataLen);
		apduLen+=dataLen;
	}
	*len = _make_64507_frame(addr,ctrl,apdu,(uint8)apduLen,buf);
	return TRUE;
}

#ifdef FUNC_VPP
static uint16 _make_vpp_frame(uint8 *addr,uint8 ctrl,uint32 dataId,uint8 *apdu,uint16 apduLen,uint8 *outBuf)
{
	TNorth_vppHead *pHead = (TNorth_vppHead *)outBuf;
	TNorth_07Tail *ptail = NULL;
	uint8 *pBuf = (uint8 *)(pHead+1);
	uint16 i,len=0;
	
	pHead->s68 = pHead->e68 = 0x68;
	memcpy(pHead->addr,addr,6);
	pHead->ctrl = ctrl;
	pHead->len = apduLen;
	if(ctrl == 0x1F)
	{
		pBuf[len++] = LLBYTE(dataId);
		pBuf[len++] = LHBYTE(dataId);
		pBuf[len++] = HLBYTE(dataId);
		pBuf[len++] = HHBYTE(dataId);
	}
	for (i=0;i<apduLen;i++)
		pBuf[len++] = apdu[i]+0x33;
	ptail = (TNorth_07Tail *)&pBuf[len];
	ptail->crc = CheckSum(pHead,sizeof(TNorth_vppHead)+len);
	ptail->e16 = 0x16;
	return sizeof(TNorth_vppHead)+len+sizeof(TNorth_07Tail);
}

static BOOL _north_vpp_frame(uint8 *addr,uint32 dataId,uint8 *data,uint16 dataLen,uint8 *buf,uint16 *len)
{
	uint8 ctrl = 0x1C;

	if(dataId == 0xFFFFFFFF)
		ctrl = 0x1C;
	else 
		ctrl = 0x1F;
	*len = _make_vpp_frame(addr,ctrl,dataId,data,dataLen,buf);
	return TRUE;
}
#endif

//组南向报文
BOOL make_northFrame(uint8 protocol,uint8 *addr,uint32 dataId,uint8 *data,uint16 dataLen,uint8 *buf,uint16 *len)
{
	switch(protocol)
	{
	case 0x01: //DL/T645-2007
	case 0x0D: //量测开关及分支装置
		return _north_64507_frame(addr,dataId,data,dataLen,buf,len);
#ifdef FUNC_VPP
	case 203: 
		return _north_vpp_frame(addr,dataId,data,dataLen,buf,len);
#endif
	default:
		return FALSE;
	}
}

//南向发送
int north_send(uint16 mpno,uint32 dataId,uint8 timeOut,uint8 *data,uint16 dataLen,uint32 *hash)
{
	TProxyInfo proxy;
#ifdef FUNC_VPP
	uint8 buf[1024];		
#else
	uint8 buf[256];
#endif
	uint8 nRc;

	memset(&proxy,0,sizeof(TProxyInfo));
	proxy.hData = buf;
	if(!csg_mp_info(mpno,proxy.addr,&proxy.protocol,&proxy.port))
		return -1; //设备不存在
	if(!proxy_mpParam(mpno,&proxy,timeOut,200))//超时时间暂定为5秒
		return -2;
#ifdef FUNC_VPP
	if((proxy.protocol == 1)&&(csg_mp_checkCategory(mpno,VPP_CATEFORY_VPP)))
		proxy.protocol = 203;
#endif
	if(!make_northFrame(proxy.protocol,proxy.addr,dataId,data,dataLen,(uint8 *)proxy.hData,&proxy.len))
		return -2;
	nRc = proxy_send(&proxy,hash);
	if(PROXY_ERR_SUCCESS != nRc)
		return 1;
	return 0;
}

//解析645-07报文
static BOOL _pasre_data_07(TNorthInfo *pInfo,uint32 dataId,uint8 *buf,uint8 len,HPARA hData)
{
	switch(dataId)
	{
	case 0x04001501:
		{
			uint8 status ;
			
			//产生变位则正常
			status = !(buf[79/8]&(1<<(79%8)));
			dualchan_setData((uint8)pInfo->index,1,(uint32)status);
		}
		break;
	case 0x04000503:
		{
			uint8 status = buf[0];
			
			dualchan_setOther((uint8)pInfo->index,0,(uint32)status);
		}
		break;
	case 0x0203FF00:
		{
			uint32 data;
			int32 value = 0;
			uint8 i;
			
			for(i=0;i<4;i++)
			{
				//将BCD转化为二进制
				data		= MDW(0,(uint8)(buf[2]&0x7f),buf[1],buf[0]);
				if(IsBCD(data))
				{
					data		= DWBcd2Bin(data);
					if(buf[2]&0x80)
					{//取符号
						value = (0-data);
					}
					else
						value = data;
					dualchan_setData((uint8)pInfo->index,(uint8)(2+i),value);
				}
				buf += 3;
			}
		}
		break;
	case 0x08000201: //开机状态
		flexible_setData(pInfo->index,0,DWBcd2Bin((uint32)buf[0]));
		break;
	case 0x08000301: //工作模式
		flexible_setData(pInfo->index,1,DWBcd2Bin((uint32)buf[0]));
		break;
	case 0x08000501: //最高制冷温度
	case 0x08000503: //最高制热温度
		flexible_setData(pInfo->index,2,DWBcd2Bin(MDW(0,0,buf[1],buf[0])));
		break;
	case 0x08000502: //最低制冷温度
	case 0x08000504: //最低制热温度
		flexible_setData(pInfo->index,3,DWBcd2Bin(MDW(0,0,buf[1],buf[0])));
		break;
	case 0x08000401: //制冷设置温度
	case 0x08000402:
		{
			uint32 value,initTmp;

			value = DWBcd2Bin(MDW(0,0,buf[1],buf[0]));
			flexible_setData(pInfo->index,4,value);
			if(!flexible_getData(pInfo->index,5,&initTmp))
			{//设置初始温度
				flexible_setData(pInfo->index,5,value);
			}
		}
		break;
	case 0x02030000: //功率
		{
			uint32 data;
			int32 value = 0;

			data = MDW(0,(uint8)(buf[2]&0x7f),buf[1],buf[0]);
			if(IsBCD(data))
			{
				data = DWBcd2Bin(data);
				if(buf[2]&0x80)
				{//取符号
					value = (0-data);
				}
				else
					value = data;
			}
			flexible_setData(pInfo->index,6,value);
		}
		break;
	case 0x0400010C: 
		{
			TTime *pTime = (TTime *)hData;

			if(pTime)
			{
				pTime->wYear = (2000+Bcd2Bin(buf[6]));
				pTime->Mon = Bcd2Bin(buf[5]);
				pTime->Day = Bcd2Bin(buf[4]);
				pTime->Hour = Bcd2Bin(buf[2]);
				pTime->Min = Bcd2Bin(buf[1]);
				pTime->Sec = Bcd2Bin(buf[0]);
			}
		}
		break;
	case 0x0201FF00:
		{//电压
			uint16 *value = (uint16 *)hData;
			uint8 i;

			for (i=0;i<(len/2);i++)
			{
				value[i] = WBcd2Bin(MW(buf[1],buf[0]));
				buf+=2;
			}
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

//解析645-07报文
static BOOL _parse_frame_07(TNorthInfo *pInfo,uint8 *buf,uint16 len,HPARA hData)
{
	TNorth_07Head *pHead = (TNorth_07Head *)buf;
	uint8 *pBuf=(uint8 *)(pHead+1);
	uint32 dataId;
	uint8 i;

	if(pHead->ctrl&BIT6)
		return FALSE;
	else
	{
		for(i=0;i<pHead->len;i++)
			pBuf[i] -= 0x33;
		if((pHead->ctrl&0x01F) == 0x11)
		{
			dataId= MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
			pBuf+=4;
			return _pasre_data_07(pInfo,dataId,pBuf,(uint8)(pHead->len-4),hData);
		}
	}
	return TRUE;
}

#ifdef FUNC_VPP
static BOOL _parse_vpp_frame(TNorthInfo *pInfo,uint8 *buf,uint16 len,HPARA hData)
{
	TNorth_vppHead *pHead = (TNorth_vppHead *)buf;
	
	if(pHead->ctrl&BIT6)
		return FALSE;
	return TRUE;
}
#endif

//南向解析
static BOOL _north_parse(TNorthInfo *pInfo,uint8 protocol,uint8 *buf,uint16 len,HPARA hData)
{
	switch(protocol)
	{
	case 0x01:
	case 0x0D:
		return _parse_frame_07(pInfo,buf,len,hData);
#ifdef FUNC_VPP
	case 203:
		return _parse_vpp_frame(pInfo,buf,len,hData);
#endif
	default:
		return FALSE;
	}
}

//南向接收
int north_revc(TNorthInfo *pInfo,uint32 hash,uint32 timeOut,HPARA hData)
{
	HPARA hCache = NULL;
	uint16 len,offset;
	uint8 nRc,protocol;
	uint8 *pBuf;
	int iRc = -3;

	nRc = proxy_revc(hash,&hCache,&len,timeOut);
	if(nRc == PROXY_ERR_ING)
	{
		if(timeOut)
			proxy_distory(hash);
		return 1;
	}
	else if(nRc == PROXY_ERR_SUCCESS)
	{
		if(csg_mp_info(pInfo->mpno,NULL,&protocol,NULL))
		{
#ifdef FUNC_VPP
			if((protocol == 1)&&(csg_mp_checkCategory(pInfo->mpno,VPP_CATEFORY_VPP)))
				protocol = 203;
#endif
			if(_check_frame(protocol,hCache,len,&offset))
			{
				pBuf = (uint8 *)hCache;
				if(_north_parse(pInfo,protocol,&pBuf[offset],(uint16)(len-offset),hData))
					iRc = 0;
				else 
					iRc = -2;
			}
		}
		else
			iRc = -1;

	}
	proxy_distory(hash);
	return iRc;
}
