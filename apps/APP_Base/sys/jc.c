///////////////////////////////////////////////////////////////
//	文 件 名 :jcfunc.c
//	文件功能 :能源管理路由器访问JCAPP的接口
//	作    者 :
//	创建时间 : 2020年4月30日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 : 电科院设计要求: 为实现交采数据访问的一致性以及效率，
//  各终端厂商实现的交采应用程序，需提供UDP访问端口，采用PF_UNIX域协议，
//  文件路径“tmp/dev/acmeter”，UDP接口传输协议遵循DL/T 698.45的APDU部分，
//  APDU最大长度支持不小于4K。
//	历史记录： :
// 2022 5.18 修正将UDP套接字不设成非阻塞模式导致的当stAmr、taskManger先启动，acMeter后启动导致的taskManager读交采数据导致延时回应的问题
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "gy.h"
#include "gdw698base.h"
#include <math.h>
#if(MOS_LINUX)
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif
#define PORT_UDP_UP			((PORT_ETNERNETA<<16)+1)
static HPARA _PV_jc_sub=NULL;
static int JCfd=-1;

#define CLIENT_SOCK_FILE SOCKET_PATH"acmeter_tc"
#define SERVER_SOCK_FILE SOCKET_PATH"acmeter"

extern void _mpWriteCI2(uint16 wMPNo,uint32 dwNo,uint32 dwCI);
extern void _mpWriteAI2(uint16 wMPNo,uint32 dwNo,int32 nAI);

uint16 gdw698buf_XL(uint32 oad,uint8 *pBuf,TXLDBase *pxl,TRANS_DIR td)
{
uint32 dwTMMP;
uint16 wLen=0;
DATETIME_S dateTime_s;
TTime tTime;

	switch(td)
	{
	case TD12:
		memset(pxl,0,sizeof(TXLDBase));
		//02 02 结构+数据个数
		if( pBuf[wLen] != dt_structure ) return 0;
		if( pBuf[wLen+1] != 2 )          return 0;
		wLen	+= 2;
		wLen++;//数据类型
		wLen	+= gdw698buf_DWORD(&pBuf[wLen],&dwTMMP,TD12);
        pxl->dwVal    = dwTMMP;
		wLen++;//数据类型
		wLen	+= gdw698buf_DATETIME_S(&pBuf[wLen],&dateTime_s,TD12);
		DATETIME_S_Time(&dateTime_s,&tTime,TD12);
		if(tTime.wYear == 0)
			pxl->hTime.Buf[5]	= 0;
		else if((tTime.wYear>=2000)&&(tTime.wYear<=2099))
			pxl->hTime.Buf[5]  = (uint8)(tTime.wYear-2000);
		else
			pxl->hTime.Buf[5]	= 0xFF;
		pxl->hTime.Buf[4]	= tTime.Mon;
		pxl->hTime.Buf[3]	= tTime.Day;
		pxl->hTime.Buf[2]	= tTime.Hour;
		pxl->hTime.Buf[1]	= tTime.Min;
		pxl->hTime.Buf[0]	= tTime.Sec;
		break;
	case TD21:
		//02 02 结构+数据个数
		pBuf[wLen++]	= dt_structure;
		pBuf[wLen++]	= 2;
		if((HLBYTE(oad) >= 30) && (HLBYTE(oad) < 50))
			pBuf[wLen++]	= dt_double_long;
		else
			pBuf[wLen++]	= dt_double_long_unsigned;
		dwTMMP  = pxl->dwVal;
		wLen	+= gdw698buf_DWORD(&pBuf[wLen],&dwTMMP,TD21);
		if(pxl->hTime.Buf[5] != 0xFF)
		{
			if ((pxl->hTime.Buf[5] == 0)&&(pxl->hTime.Buf[4] == 0)&&(pxl->hTime.Buf[3] == 0))
			{
				tTime.wYear	= pxl->hTime.Buf[5];
			}
			else
				tTime.wYear	= (pxl->hTime.Buf[5]+2000);
		}
		else
			tTime.wYear	= 0xFFFF;
		tTime.Mon	= pxl->hTime.Buf[4];
		tTime.Day	= pxl->hTime.Buf[3];
		tTime.Hour	= pxl->hTime.Buf[2];
		tTime.Min	= pxl->hTime.Buf[1];
		tTime.Sec	= pxl->hTime.Buf[0];
		DATETIME_S_Time(&dateTime_s,&tTime,TD21);
		pBuf[wLen++]	= dt_datetime_s;
		wLen	+= gdw698buf_DATETIME_S(&pBuf[wLen],&dateTime_s,TD21);
		break;
	}
	return wLen;
}

static int _socketInit(void)
{
#if MOS_LINUX
struct sockaddr_un clientaddr;
socklen_t addrlen = sizeof(clientaddr);
int fd=-1,nBio=1;
int bReuseAddr = TRUE;

	if(!FileIsExist(SOCKET_PATH))
		CreatAppDir(SOCKET_PATH);

	fd	= socket(PF_UNIX,SOCK_DGRAM,0);
	if(fd >= 0)
	{		
		setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (char*)&bReuseAddr, sizeof(int));//ss=0:success;-1:fail
		//非阻塞模式
		ioctl(fd,FIONBIO ,(char*)&nBio);			

		unlink(CLIENT_SOCK_FILE);
		//第二步:填充客户机本地信息结构体
		bzero(&clientaddr, sizeof(clientaddr));
		clientaddr.sun_family = AF_UNIX;
		strncpy(clientaddr.sun_path, CLIENT_SOCK_FILE, sizeof(clientaddr.sun_path) - 1);
		//第三步:将套接字与客户机网络信息结构体绑定
		if(bind(fd, (struct sockaddr *)&clientaddr, addrlen) < 0)
		{
			unlink(CLIENT_SOCK_FILE);
			close(fd);						
			fd = -1;
		}
	}
	return fd;
#else
	return -1;
#endif
}

static uint16 _RequestOAD(uint32 oadd,uint8 *pBuf)
{
uint16 wlen=0;

	pBuf[wlen++] = GET_Request;
	pBuf[wlen++] = 1;
	pBuf[wlen++] = 0;//piid
	wlen += gdw698buf_OAD(&pBuf[wlen],&oadd,TD21);
	pBuf[wlen++] = 0;//无时间标签
	return wlen;
}

static uint16 _Rx_ResponseNormal(uint32 oad,uint8 *pData,uint16 Lenth,uint8 *pOutBuf)
{
uint32 oadd;
uint16 wLen=0,wDataLen=0;
uint8 choice;

	wLen	+= gdw698buf_OAD(&pData[wLen],&oadd,TD12);
	if(oadd != oad)
		return 0;
	choice	= pData[wLen++];
	if(choice == 1)//有数据
	{
		wDataLen	= (uint16)(objGetDataLen(pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1);
		if(wDataLen < Lenth)
			memcpy(pOutBuf,&pData[wLen],wDataLen);
		else
			wDataLen	= 0;
	}
	return wDataLen;
}

static uint16 _ReveiveApdu(uint32 oad,uint8 *papdu,uint16 apdulenth,uint8 *pOutBuf)
{
uint16 len=0;
uint8 choice = papdu[1];

	if(papdu[0] == GET_Response)
	{
		if(choice == 1)
			 len = _Rx_ResponseNormal(oad,&papdu[3],(uint16)(apdulenth-2),pOutBuf);
	}	
	return len;
}

void initJC(void)
{
	_PV_jc_sub	= os_SEMInit();
	JCfd	= _socketInit();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Get_JCData
//	函数功能 : 提供获取交采数据接口
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2020年11月19日
//	返 回 值 : uint16
//	参数说明 : uint32 oadd,
//				uint8 *pBuff
///////////////////////////////////////////////////////////////
uint16 Get_JCData(uint32 oadd,uint8 *pBuff)
{
uint16 wLen=0;
#if MOS_LINUX
struct sockaddr_un address;
uint16 i,wTxLen;
int len,length,j,RetryMax=500;
static uint32 dwErrCount=0;
uint8 Buf[1024];

	os_SEM_P(_PV_jc_sub);
	for(i=0;i<3;i++)
	{
		if(JCfd < 0)
		{
			JCfd	= _socketInit();			
			continue;
		}
		bzero(&address, sizeof(address));
		address.sun_family = AF_UNIX;
		strcpy(address.sun_path, SERVER_SOCK_FILE);
		len = sizeof(address);
		wTxLen	= _RequestOAD(oadd&0xFFFFFF00,Buf);		
		if(IsInWatching(PORT_UDP_UP))
			WriteTxWatch(Buf,wTxLen,"OK");
		sendto(JCfd, Buf, wTxLen,0, (struct sockaddr *)&address, len);
//		TraceHex("JTx",Buf,wTxLen);
		for(j=0;j<RetryMax;j++)
		{			
			len = sizeof(address);
			length = recvfrom(JCfd,Buf,sizeof(Buf), 0, (struct sockaddr *)&address, (socklen_t*)&len);
			if (length > 0)
			{
				wLen	= _ReveiveApdu(oadd&0xFFFFFF00,Buf,(uint16)length,pBuff);		
				if(IsInWatching(PORT_UDP_UP))
				{
					if(wLen)
						WriteRxWatch(Buf,(uint32)length,"OK");
					else
						WriteRxWatch(Buf,(uint32)length,"ERR");
				}	
				if(wLen)
				{
//					TraceHex("JRx",Buf,length);
					dwErrCount	= 0;
					break;
				}	
			}
			else
				os_Sleep(1);
		}
		if(j >= RetryMax)
		{
			dwErrCount++;
			if(dwErrCount >= 3)
			{
				dwErrCount	= 0;
				close(JCfd);				
				JCfd = -1;				
			}
		}
		else//不需要重发
			break;
	}
	os_SEM_V(_PV_jc_sub);
#endif
	if(wLen && LLBYTE(oadd))
	{		
		if(!get_X_data_of_buf(pBuff,LLBYTE(oadd),pBuff,&wLen))
			wLen	= 0;
	}
	return wLen;
}

void ClearJCCmd(uint32 dwOad)
{
#if MOS_LINUX
uint16 wlen=0;
uint8 Buf[20],i;
uint32 oad=dwOad;
struct sockaddr_un address;
int len;

	Buf[wlen++] = ACTION_Request;
	Buf[wlen++] = 1;
	Buf[wlen++] = 0;//piid
	wlen += gdw698buf_OAD(&Buf[wlen],&oad,TD21);
	Buf[wlen++] = 0;
	Buf[wlen++] = 0;//无时间标签

	os_SEM_P(_PV_jc_sub);
	for(i=0;i<3;i++)
	{
		if(JCfd < 0)
		{
			JCfd	= _socketInit();
			continue;
		}
		bzero(&address, sizeof(address));
		address.sun_family = AF_UNIX;
		strcpy(address.sun_path, SERVER_SOCK_FILE);
		len = sizeof(address);
		sendto(JCfd, Buf, wlen,0, (struct sockaddr *)&address, len);
		os_Sleep(1000);
		recvfrom(JCfd,Buf,sizeof(Buf), 0, (struct sockaddr *)&address, (socklen_t*)&len);
		break;
	}
	os_SEM_V(_PV_jc_sub);
#endif
}

BOOL JC_GetYC(uint8 byType,int32 *pYC)
{
BOOL bRc=FALSE;
uint8 Buf[256];
uint16 wLen,i,wOffset=2,wTmp;
uint32 oads[]={0x20000200,0x20010200,0x20040200,0x20050200,0x200A0200,0x20020200,0x20060200,0x20070200,0x20010600,0x200F0200};
uint8 maxNums[]={3,3,4,4,4,3,4,4,1,1};
int16 sVal;
uint8 startno=0;
uint8 oadIndex[]={0,3,6,10,14,19,25,30,18,29,0xff};

	if(byType >= ArraySize(oads))
		return FALSE;
    startno = oadIndex[byType];
	memset(pYC,0,sizeof(int32)*maxNums[byType]);
	wLen	= Get_JCData(oads[byType],Buf);	
	if(wLen)
	{
		if(Buf[0] == dt_array)
		{
			if(Buf[1])
				bRc	= TRUE;			
			for(i=0;(i<Buf[1])&&(i<maxNums[byType]);i++)
			{
				wOffset++;//类型
				if((byType == 0)||(byType==5))
				{
					wOffset	+= gdw698Buf_long_unsigned(&Buf[wOffset],&wTmp,TD12);
					pYC[i]	= (int32)wTmp;
				}
				else if(byType == 4)
				{//功率因素
					wOffset	+= gdw698Buf_long(&Buf[wOffset],&sVal,TD12);
					pYC[i]	= (int32)sVal;
				}
				else 
					wOffset	+= gdw698Buf_double_long(&Buf[wOffset],&pYC[i],TD12);
				_mpWriteAI2(0,startno+i,pYC[i]);
			}
		}
		else if((Buf[0] == dt_double_long) && (maxNums[byType]==1))
		{
			wOffset	+= gdw698Buf_double_long(&Buf[1],&pYC[0],TD12);
			_mpWriteAI2(0,startno,pYC[0]);
			bRc	= TRUE;
		}
		else if((Buf[0] == dt_long_unsigned) && (maxNums[byType]==1))
		{
			wOffset	+= gdw698Buf_long_unsigned(&Buf[1],(uint16 *)&pYC[0],TD12);
			_mpWriteAI2(0,startno,pYC[0]);
			bRc	= TRUE;
		}
	}
	return bRc;
}

BOOL JC_GetAngUI(uint16 *pYC)
{//获得电压、电流相角
	BOOL bRc;
	uint8 Buf[32];
	uint16 wLen,i,wOffset,wTmp;
	uint32 oads[]={0x20020200,0x20030200};
	uint8 maxNums[]={3,3};
	uint32 startno[]={19,22};
	uint16 yc[3] = {0};
	uint8 byI;
	
	bRc = FALSE;
	for (byI=0;byI<ArraySize(oads);byI++)
	{
		wOffset = 2;
		memset(&pYC[byI*maxNums[byI]],0,sizeof(uint32)*maxNums[byI]);
		wLen = Get_JCData(oads[byI],Buf);
		if (wLen)
		{
			if ((Buf[0]==dt_array) && Buf[1])
			{
				for(i=0;(i<Buf[1])&&(i<maxNums[byI]);i++)
				{
					if(Buf[wOffset++] == dt_long_unsigned)
					{
						wOffset	+= gdw698Buf_long_unsigned(&Buf[wOffset],&wTmp,TD12);
						if (byI == 0)
						{
							yc[i] = wTmp;
#if(MUSER == MAR_HAI_NAN)
							pYC[i+byI*maxNums[byI]]	= wTmp;
#else
							pYC[i+byI*maxNums[byI]]	= wTmp;
							if (i)
								pYC[i+byI*maxNums[byI]] = (uint16)(3600-pYC[i+byI*maxNums[byI]]);	//转为逆向序
#endif
							
						}
						else if (byI == 1)
						{
							pYC[i+byI*maxNums[byI]] = (uint16)(wTmp+yc[i]);
							if (pYC[i+byI*maxNums[byI]] > 3600)
								pYC[i+byI*maxNums[byI]] -= 3600;							
						}
						_mpWriteAI2(0,(uint32)(startno[byI]+i),pYC[i+byI*maxNums[byI]]);
						bRc = TRUE;
					}
				}
			}
		}
	}	
	return bRc;
}

BOOL JC_GetOtherValue(uint32 oad,HPARA hData,uint8 num)
{
	BOOL bRc=FALSE;
	uint8 Buf[256];
	uint16 wLen,i,wOffset=2,wTmp;
	uint8 type;
	int16 sVal;
	uint32 *value = (uint32 *)hData;
	uint64 *uValue64 = (uint64 *)hData;
	
	printf("jc proxy oad %08X \n",oad);
	memset(value,0,sizeof(uint32)*num);
	wLen	= Get_JCData(oad,Buf);
	if(wLen)
	{
		if(Buf[0] == dt_array)
		{
			if(Buf[1])
				bRc	= TRUE;			
			for(i=0;(i<Buf[1])&&(i<num);i++)
			{
				type = Buf[wOffset];
				wOffset++;//类型
				if(type == 18)
				{
					wOffset	+= gdw698Buf_long_unsigned(&Buf[wOffset],&wTmp,TD12);
					value[i]	= (int32)wTmp;
				}
				else if(type == 16)
				{
					wOffset	+= gdw698Buf_long(&Buf[wOffset],&sVal,TD12);
					value[i]	= (int32)sVal;
				}
				else if(type == 5)
					wOffset	+= gdw698Buf_double_long(&Buf[wOffset],(int32*)&value[i],TD12);
				else if(type == 6)
					wOffset	+= gdw698Buf_double_long_unsigned(&Buf[wOffset],&value[i],TD12);
				else if(type == 4)
				{
					if (Buf[wOffset] == 16)
					{
						value[i] = MDW(0,0,Buf[wOffset+2],Buf[wOffset+1]);
						wOffset+=3;
					}
					else if(Buf[wOffset++] == 16)
					{
						value[i] = Buf[wOffset+1];
						wOffset+=2;
					}
					else
						return FALSE;
				}
				else if((type == 21)||(type == 20))
				{
					wOffset += gdw698Buf_long64_unsigned(&Buf[wOffset],(uint64 *)&uValue64[i], TD12);
					printf("id %d value %llX\n",i,uValue64[i]);
				}
			}
		}
		else if(Buf[0] == dt_double_long)
		{
			wOffset	+= gdw698Buf_double_long(&Buf[1],(int32*)&value[0],TD12);
			bRc	= TRUE;
		}
		else if(Buf[0] == dt_long_unsigned)
		{
			wOffset	+= gdw698Buf_long_unsigned(&Buf[1],(uint16 *)&value[0],TD12);
			bRc	= TRUE;
		}
	}
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : JC_GetDD
//	函数功能 : 获得交采电度数据
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年9月23日
//	返 回 值 : BOOL
//	参数说明 : uint8 byType,0~7代表[正有、反有、正无、反无、一、二、三、四象限无功]
//				uint32 *pDD
///////////////////////////////////////////////////////////////
BOOL JC_GetDD(uint8 byType,uint32 *pDD)
{
BOOL bRc=FALSE;
uint8 Buf[256];
uint16 wLen,i,wOffset=2;
uint32 oads[]={0x00100200,0x00200200,0x00300200,0x00400200,0x00500200,0x00600200,0x00700200,0x00800200,0x00000200, \
               0x00110200,0x00120200,0x00130200,0x00210200,0x00220200,0x00230200, \
               0x00310200,0x00320200,0x00330200,0x00410200,0x00420200,0x00430200,0x00900200,0x00A00200};

	if(byType >= ArraySize(oads))
		return FALSE;
	memset(pDD,0,sizeof(uint32)*5);
	wLen	= Get_JCData(oads[byType],Buf);
	if(wLen)
	{
		if(Buf[0] == dt_array)
		{
			if(Buf[1])
				bRc	= TRUE;
			for(i=0;(i<Buf[1])&&(i<5);i++)
			{
				wOffset++;//类型
				if((byType == 2)||(byType == 3))
					wOffset	+= gdw698Buf_double_long(&Buf[wOffset],(int32*)&pDD[i],TD12);
				else
					wOffset	+= gdw698Buf_double_long_unsigned(&Buf[wOffset],&pDD[i],TD12);
				if(byType < 8)
					_mpWriteCI2(0,byType*5+i,pDD[i]);
				else if(byType == 8)
					_mpWriteCI2(0,55+i,pDD[i]);
				else if((byType == 21)||(byType == 22))
					_mpWriteCI2(0,(byType-21)*5+60+i,pDD[i]);
				else
					_mpWriteCI2(0,byType-9+40,pDD[i]);
			}
		}
	}
	return bRc;
}

BOOL JC_GetHighDD(uint8 byType,uint64 *pDD)
{
BOOL bRc=FALSE;
uint8 i,Buf[128]={0};
uint16 wLen=0,wOffset=2;
int64 tmp64=0;
uint32 oads[]={0x00100400,0x00200400,0x00300400,0x00400400,0x00500400,0x00600400,0x00700400,0x00800400};

	if(byType >= ArraySize(oads))
		return FALSE;
	memset(pDD,0,sizeof(DLONG)*5);
	wLen = Get_JCData(oads[byType],Buf);
	if(wLen)
	{
		if((Buf[0] == dt_array)&&Buf[1])
		{
			bRc	= TRUE;
			for(i=0;(i<Buf[1])&&(i<5);i++)
			{
				wOffset++;//类型
				if((byType == 2)||(byType == 3))
				{
					wOffset	+= gdw698Buf_long64(&Buf[wOffset],&tmp64,TD12);
					pDD[i] = tmp64;
				}
				else
					wOffset	+= gdw698Buf_long64_unsigned(&Buf[wOffset],(UDLONG*)&pDD[i],TD12);
			}
		}
	}
	return bRc;
}

BOOL JC_GetXL(uint8 byType,TXLDBase *pXL)
{
BOOL bRc=FALSE; 
uint8 Buf[256];
uint16 wLen,i,wOffset=2;
uint32 oads[]={0x10100200,0x10200200,0x10300200,0x10400200};
TXL tmpXL;

	if(byType >= ArraySize(oads))
		return FALSE;
	memset(pXL,0,sizeof(TXLDBase)*5);
	wLen	= Get_JCData(oads[byType],Buf);
	if(wLen)
	{
		if(Buf[0] == dt_array)
		{
			if(Buf[1])
				bRc	= TRUE;
			for(i=0;(i<Buf[1])&&(i<5);i++)
			{				
				wOffset += gdw698buf_XL(oads[byType],&Buf[wOffset],&pXL[i],TD12);	
				
				tmpXL.dwValue = pXL[i].dwVal;
				tmpXL.Time.wYear = pXL[i].hTime.Buf[5]+2000;
				tmpXL.Time.Mon   = pXL[i].hTime.Buf[4];
				tmpXL.Time.Day   = pXL[i].hTime.Buf[3];
				tmpXL.Time.Hour  = pXL[i].hTime.Buf[2];
				tmpXL.Time.Min   = pXL[i].hTime.Buf[1];
				tmpXL.Time.Sec   = pXL[i].hTime.Buf[0];
				mpWriteXL(0,byType*5+i,&tmpXL);
			}
		}
	}	
	return bRc;
}

BOOL JC_GetClockBattery(uint16 *pBattery)
{
	uint8 Buf[256];
	uint16 wLen;
	uint32 oads[]={0x20110200};
	uint16 wTmp = 0;
	
	wLen	= Get_JCData(oads[0],Buf);
	if(wLen)
	{
		if(Buf[0] == dt_long_unsigned)
		{
			gdw698Buf_long_unsigned(&Buf[1],&wTmp,TD12);
			*pBattery = wTmp;
			return TRUE;
		}
	}	
	return FALSE;
}

BOOL JC_GetOther(uint16 wNo,HPARA hData)
{
	uint8 Buf[256];
	uint16 wLen;
	uint32 oads = 0;
	uint32 dwTmp = 0;
	
	switch(wNo)
	{
	case 6: oads = 0x40000200; break;
	case 10:
	case 11:
	case 12:
	case 13:
	case 14:
	case 15:
	case 16: oads = (uint32)(0x20140201+wNo-10); break;
	default: return FALSE;
	}
	wLen	= Get_JCData(oads,Buf);
	if(wLen)
	{
		if(Buf[0]==dt_datetime_s)
		{
			DATETIME_S dateTime_s;
			TTime tTime = {0};
			gdw698buf_DATETIME_S(&Buf[1],&dateTime_s,TD12);
			DATETIME_S_Time(&dateTime_s,&tTime,TD12);						
			dwTmp	= Time2Sec(&tTime);
			mpWriteMeterData(0,wNo,dwTmp);
			return TRUE;
		}
		else if (Buf[0]==dt_bit_string)
		{
			uint8 Lo;
			uint8 Hi;
			wLen = 1;
			wLen += gdw698Buf_Num(&Buf[wLen], &dwTmp,TD12);
			wLen += gdw698buf_Bit8Str(&Buf[wLen],&Lo,TD12);
			wLen += gdw698buf_Bit8Str(&Buf[wLen],&Hi,TD12);
			mpWriteMeterData(0,wNo,MW(Hi,Lo));
			return TRUE;
		}
	}	
	return FALSE;
}

BOOL JC_GetVol_Aux(uint16 *pVol)
{
	uint8 Buf[32];
	uint16 wLen;
	uint16 wTmp = 0;
	
	wLen = Get_JCData(0xDF500200,Buf);
	if(wLen)
	{
		if(Buf[0] == dt_long_unsigned)
		{
			gdw698Buf_long_unsigned(&Buf[1],&wTmp,TD12);
			*pVol = wTmp;
			mpWriteAI(2000,0,(int32)wTmp);
			return TRUE;
		}
	}	
	return FALSE;
}

uint8 get_jcsta_datatype(uint8 byNo)
{//获取交采统计数据的类型
	uint8 datatype;
	
	if(byNo <= 3)
		datatype = MTP_VHG;			
	else if(byNo <= 7)
		datatype = MTP_MM_CUR;	
	else if(byNo <= 9)
		datatype = MTP_MM_PWR;	
	else if (byNo == 10)
		datatype = MTP_MM_PF;	
	else if (byNo == 11)
		datatype = MTP_UB_CUR;
	else if(byNo == 12)
		datatype = MTP_UB_VOL;
	else if(byNo <= 16)
		datatype = MTP_VHG;
	else
		datatype = 0;
	return datatype;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : JC_GetStaData
//	函数功能 : 读取交采统计数据
//	处理过程 : 
//	备    注 : 
//	作    者 : 张顺
//	时    间 : 2025年01月10日
//	返 回 值 : BOOL
//	参数说明 : uint8 byType, 类型 0日统计 1:月统计
//           : uint8 byNo, 0-备用 1:A相 2:B相 3:C相
//           : uint8 *pData, [OUT]
///////////////////////////////////////////////////////////////
BOOL JC_GetStaData(uint8 byType,uint8 byNo,uint8 *pData)
{
	uint16 wLen;
	uint8 Buf[256];
	uint32 tx_oad;
	uint32 day_oads[17] = {
		0x21300200,0x21310200,0x21320200,0x21330200,      //电压合格率
			0x21340200,0x21350200,0x21360200,0x21370200,  //电流极值
			0x21380200,0x21390200,0x213A0200,             //功率极值
			0x213B0200,0x213C0200,                        //不平衡
			0x21600200,0x21610200,0x21620200,0x21630200   //电压合格率
	};
	uint32 mon_oads[13] = {
		0x21300300,0x21310300,0x21320300,0x21330300,
			0x21340300,0x21350300,0x21360300,0x21370300,
			0x21380300,0x21390300,0x213A0300,
			0x213B0300,0x213C0300
	};
	
	if(byType == 0)
	{
		if(byNo >= ArraySize(day_oads))
			return FALSE;
		tx_oad = day_oads[byNo];
	}
	else
	{
		if(byNo >= ArraySize(mon_oads))
			return FALSE;
		tx_oad = mon_oads[byNo];
	}
	memset(Buf,0,sizeof(Buf));
	wLen = Get_JCData(tx_oad,Buf);
	if (wLen)
	{
		uint8 datatype = get_jcsta_datatype(byNo);
		if(datatype)
		{
			csg_dbasebuf_2_structdata(datatype,Buf,wLen,pData);
			return TRUE;
		}
		return FALSE;
	}
	else
	{
		Trace("Get_JCData:%08X Fail",tx_oad);
		return FALSE;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : JC_GetOtherStaData
//	函数功能 : 读取交采断相 失压 失流统计数据
//	处理过程 : 
//	备    注 : 
//	作    者 : lhb
//	时    间 : 2026年05月06日
//	返 回 值 : BOOL
//	参数说明 : uint8 byType, 类型 0：断相 1:失压 2:失流
//           : uint8 byNo,  0：总 1:日 2：月
//           : uint8 *pData, [OUT]
///////////////////////////////////////////////////////////////
BOOL JC_GetOtherStaData(uint8 byType, uint8 byNo, uint8* pData)
{
	uint16 wLen;
	uint16 wIdx;
	uint32 dwTmp;
	uint8 byI;
	uint8 Buf[256];
	uint16 wRec;
	TTime time = { 0 };
	uint32 oads[3][3] =
	{
		{0x21910200,0x21910300,0x21910400},
		{0x21920200,0x21920300,0x21920400},
		{0x21930200,0x21930300,0x21930400},
	};

	memset(Buf, 0, sizeof(Buf));
	wRec = Get_JCData(oads[byType][byNo], Buf);
	if (wRec)
	{
		wIdx = 0;
		wLen = 0;

		if (byNo == 0)
		{//三相失压数据 三相失流数据
			if (Buf[wLen++] != dt_array)
				return FALSE;
			if (Buf[wLen++] != 0x03)
				return FALSE;
			for (byI = 0; byI < 3; byI++)
			{
				if (Buf[wLen++] != dt_structure)
					return FALSE;
				if (Buf[wLen++] != 0x02)
					return FALSE;
				if (Buf[wLen++] != dt_double_long_unsigned)
					return FALSE;
				wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//次数
				dwTmp = DWBin2Bcd(dwTmp);
				pData[wIdx++] = LLBYTE(dwTmp);
				pData[wIdx++] = LHBYTE(dwTmp);
				pData[wIdx++] = HLBYTE(dwTmp);

				if (Buf[wLen++] != dt_double_long_unsigned)
					return FALSE;
				wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//时间
				dwTmp /= 60;//sec=>min
				dwTmp = DWBin2Bcd(dwTmp);
				pData[wIdx++] = LLBYTE(dwTmp);
				pData[wIdx++] = LHBYTE(dwTmp);
				pData[wIdx++] = HLBYTE(dwTmp);
			}
			return TRUE;
		}
		else if (byNo <= 2)
		{//本日 本月统计数据
			if (Buf[wLen++] != dt_structure)
				return FALSE;
			if (byType == 0)
			{//断相
				if (Buf[wLen++] != 16)
					return FALSE;
				for (byI = 0; byI < 4; byI++)
				{
					if (Buf[wLen++] != dt_double_long_unsigned)
						return FALSE;
					wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//次数
					dwTmp = DWBin2Bcd(dwTmp);
					pData[wIdx++] = LLBYTE(dwTmp);
					pData[wIdx++] = LHBYTE(dwTmp);
					pData[wIdx++] = HLBYTE(dwTmp);
				}
				for (byI = 0; byI < 4; byI++)
				{
					if (Buf[wLen++] != dt_double_long_unsigned)
						return FALSE;
					wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//时间
					dwTmp /= 60;//sec=>min
					dwTmp = DWBin2Bcd(dwTmp);
					pData[wIdx++] = LLBYTE(dwTmp);
					pData[wIdx++] = LHBYTE(dwTmp);
					pData[wIdx++] = HLBYTE(dwTmp);
				}
				for (byI = 0; byI < 8; byI++)
				{
					if (Buf[wLen++] != dt_double_long_unsigned)
						return FALSE;
					wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//最近开始结束时间
					Sec2Time(dwTmp, &time);
#if(MUSER==MAR_HAI_NAN)
					if (dwTmp == 0)
						memset(&time, 0, sizeof(TTime));
#endif
					pData[wIdx++] = Bin2Bcd(time.Sec);
					pData[wIdx++] = Bin2Bcd(time.Min);
					pData[wIdx++] = Bin2Bcd(time.Hour);
					pData[wIdx++] = Bin2Bcd(time.Day);
					pData[wIdx++] = Bin2Bcd(time.Mon);
					pData[wIdx++] = Bin2Bcd((uint8)(time.wYear % 100));
				}
				return TRUE;
			}
			else if (byType <= 2)
			{//失压 失流
				if (Buf[wLen++] != 12)
					return FALSE;
				for (byI = 0; byI < 4; byI++)
				{
					if (Buf[wLen++] != dt_double_long_unsigned)
						return FALSE;
					wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//次数
					dwTmp = DWBin2Bcd(dwTmp);
					pData[wIdx++] = LLBYTE(dwTmp);
					pData[wIdx++] = LHBYTE(dwTmp);
					pData[wIdx++] = HLBYTE(dwTmp);
				}
				for (byI = 0; byI < 4; byI++)
				{
					if (Buf[wLen++] != dt_double_long_unsigned)
						return FALSE;
					wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//时间
					dwTmp /= 60;//sec=>min
					dwTmp = DWBin2Bcd(dwTmp);
					pData[wIdx++] = LLBYTE(dwTmp);
					pData[wIdx++] = LHBYTE(dwTmp);
					pData[wIdx++] = HLBYTE(dwTmp);
				}
				for (byI = 0; byI < 4; byI++)
				{
					if (Buf[wLen++] != dt_double_long_unsigned)
						return FALSE;
					wLen += gdw698Buf_double_long_unsigned(&Buf[wLen], &dwTmp, TD12);//电能增量
					dwTmp = DWBin2Bcd(dwTmp);
					memcpy(&pData[wIdx], &dwTmp, 4);
					wIdx += 4;
				}
				return TRUE;
			}
			else
				return FALSE;
		}
		else
			return FALSE;
	}
	else
	{
		Trace("BreakPh_Sta:%08X Fail", oads[byType][byNo]);
		return FALSE;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : JC_GetPfSecSta
//	函数功能 : 读取交采区段统计数据
//	处理过程 : 
//	备    注 : byType:类型 0日统计 1:月统计
//			   byNo:0-总 1:A相 2:B相 3:C相
//	作    者 : 张顺
//	时    间 : 2025年03月12日
//	返 回 值 : BOOL
//	参数说明 : uint8 byType,uint8 byNo,uint8 *pData
///////////////////////////////////////////////////////////////
BOOL JC_GetPfSecSta(uint8 byType,uint8 byNo,uint8 *pData)
{
	uint16 wLen;
	uint16 wTmp;
	uint16 wIdx;
	uint32 dwTmp;
	uint8 byI;
	uint8 byNum;
	uint8 Buf[256];
	uint16 wRec;
	uint32 oads[2][4]=
	{
		{0x21500200,0x21510200,0x21520200,0x21530200},
		{0x21500300,0x21510300,0x21520300,0x21530300}
	};

	memset(Buf,0,sizeof(Buf));
	wRec = Get_JCData(oads[byType][byNo],Buf);
	if (wRec)
	{
		wIdx = 0;
		wLen = 0;
		
		if (byNo <= 3)
		{
			if (Buf[wLen ++] != dt_structure)
				return FALSE;

			if (Buf[wLen ++] != 0x02)
				return FALSE;

			if (Buf[wLen ++] != dt_long_unsigned)
				return FALSE;														//功率因数监测时间
			wLen += gdw698Buf_long_unsigned(&Buf[wLen],&wTmp,TD12);
			
			dwTmp = DWBin2Bcd(wTmp);
			pData[wIdx ++] = LLBYTE(dwTmp);
			pData[wIdx ++] = LHBYTE(dwTmp);
			pData[wIdx ++] = HLBYTE(dwTmp);
			
			if (Buf[wLen ++] != dt_array)
				return FALSE;

			byNum = Buf[wLen ++];
			if (byNum > 10)
				byNum = 10;

			for (byI=0;byI<byNum;byI++)
			{
				if (Buf[wLen ++] != dt_long_unsigned)
					return FALSE;
				wLen += gdw698Buf_long_unsigned(&Buf[wLen],&wTmp,TD12);
				
				dwTmp = DWBin2Bcd(wTmp);											//区段统计时间
				pData[wIdx ++] = LLBYTE(dwTmp);
				pData[wIdx ++] = LHBYTE(dwTmp);
				pData[wIdx ++] = HLBYTE(dwTmp);
			}				
			return TRUE;
		}
		else
			return FALSE;		
	}
	else
	{
		Trace("Pf_Sec_Sta:%08X Fail",oads[byType][byNo]);
		return FALSE;
	}
}

BOOL JC_GetHarm(uint8 byType,uint8 byPh,uint16 byNo,uint16 *pHarm)
{
	uint8 Buf[128];
	uint16 wLen;
	uint32 oads[2][3] = 
	{
		{0x200D0200,0x200D0300,0x200D0400},
		{0x200E0200,0x200E0300,0x200E0400}
	};
	uint8 byI;
	int16 Harm[21];
	uint16 wTmp;
	uint8 byCnt;
	uint8 byNum;
	double nTmp;
	BOOL bRc;	
	
	bRc = FALSE;
	wLen = 0;	
	wTmp = Get_JCData(oads[byType][byPh],Buf);
	if (wTmp)
	{
		if (Buf[wLen ++] == dt_array)
		{
			bRc = TRUE;	
			
			memset(Harm,0,sizeof(int16)*21);
			if (sys_CSGxxParaRead(0,0xE0800206,&byNum,sizeof(uint8)))
			{
				byNum = Bcd2Bin(byNum);
				if (byNum == 0)
					byNum = 19;
				else if (byNum > ArraySize(Harm))
					byNum = ArraySize(Harm);
			}
			else
				byNum = 19;

			byCnt = Buf[wLen ++];
			if (byCnt > byNum)
				byCnt = byNum;
			
			for (byI=0;byI<byCnt;byI++)
			{
				wLen ++;
				wLen += gdw698Buf_long(&Buf[wLen],&Harm[byI],TD12);			//先计算2-21次各次谐波
			}

			nTmp = 0;
			for (byI=1;byI<byCnt;byI++)
			{
				nTmp += (double)(Harm[byI]*Harm[byI]);
			}
			wTmp = (uint16)sqrt(nTmp);

			Harm[0] = wTmp;													//再计算2-21次总谐波
			
			if (byNo == 0)
				memcpy(pHarm,&Harm[0],sizeof(uint16));						//总谐波
			else if (byNo == 0xFF)
				memcpy(pHarm,Harm,sizeof(Harm));							//总谐波数据块
			else if ((byNo>=2) && (byNo<=21))
				memcpy(pHarm,&Harm[byNo-1],sizeof(uint16));					//2-21次各次谐波
			else
				bRc = FALSE;
		}
	}
	else
		Trace("JC_GetHarm:%08X Fail",oads[byType][byPh]);
	return bRc;
}

BOOL JC_GetHarmP(uint8 byType,uint8 byPh,uint16 byNo,int32 *pHarm)
{
	uint8 Buf[128];
	uint16 wLen;
	uint32 dwOAD;
	uint32 oads[1][4] = 
	{
		{0x20480200,0x20480300,0x20480400,0x20480700},
	};
	uint8 byI;
	int32 Harm[21];
	uint16 wTmp;
	uint8 byCnt;
	uint8 byNum;
	int32 nTmp;
	BOOL bRc;	
	
	bRc = FALSE;
	wLen = 0;
	dwOAD = oads[byType][byPh];
	wTmp = Get_JCData(dwOAD,Buf);
	if (wTmp)
	{
		memset(Harm,0,sizeof(Harm));
		bRc = TRUE;		
// 		if (dwOAD == 0x20480700)
// 		{
// 			if (Buf[wLen ++] == dt_double_long)
// 			{				
// 				wLen += gdw698Buf_double_long(&Buf[wLen],Harm,TD12);				
// 				if (byNo == 0xFF)
// 					memcpy(pHarm,Harm,sizeof(int32));							//合相谐波有功功率
// 				else
// 					bRc = FALSE;
// 			}
// 			else
// 				bRc = FALSE;
// 		}
// 		else
		{
			if (Buf[wLen ++] == dt_array)
			{
				if (sys_CSGxxParaRead(0,0xE0800206,&byNum,sizeof(uint8)))
				{
					byNum = Bcd2Bin(byNum);
					if (byNum == 0)
						byNum = 19;
					else if (byNum > ArraySize(Harm))
						byNum = ArraySize(Harm);
				}
				else
					byNum = 19;
				
				byCnt = Buf[wLen ++];
				if (byCnt > byNum)
					byCnt = byNum;
				
				for (byI=0;byI<byCnt;byI++)
				{
					wLen ++;
					wLen += gdw698Buf_double_long(&Buf[wLen],&Harm[byI],TD12);//先计算2-21次各次谐波有功功率
				}
				
				nTmp = 0;
				for (byI=1;byI<byCnt;byI++)
				{
					nTmp += Harm[byI];											//再计算2-21次总谐波有功功率
				}
				Harm[0] = nTmp;
				
				if (byNo == 0)
					memcpy(pHarm,&Harm[0],sizeof(int32));						//总谐波
				else if (byNo == 0xFF)
					memcpy(pHarm,Harm,sizeof(Harm));							//谐波数据块
				else if ((byNo>=2) && (byNo<=21))
					memcpy(pHarm,&Harm[byNo-1],sizeof(int32));					//2-21次各次谐波
				else
					bRc = FALSE;				
			}
			else
				bRc = FALSE;
		}
	}
	else
		Trace("JC_GetHarmP:%08X Fail",oads[byType][byPh]);
	return bRc;
}

BOOL JC_GetHarmAng(uint8 byType,uint8 byPh,uint16 byNo,uint16 *pHarm)
{
	uint8 Buf[128];
	uint16 wLen;
	uint32 dwOAD;
	uint32 oads[1][3] = 
	{
		{0xDF600200,0xDF600300,0xDF600400},
	};
	uint8 byI;
	uint16 Harm[21];
	uint16 wTmp;
	uint8 byCnt;
	uint8 byNum;
	BOOL bRc;	
	
	bRc = FALSE;
	wLen = 0;
	dwOAD = oads[byType][byPh];
	DEBUG_LINE;
	wTmp = Get_JCData(dwOAD,Buf);
	DEBUG_LINE;
	if (wTmp)
	{
		memset(Harm,0,sizeof(Harm));
		bRc = TRUE;		
		if (Buf[wLen ++] == dt_array)
		{
			if (sys_CSGxxParaRead(0,0xE0800206,&byNum,sizeof(uint8)))
			{
				byNum = Bcd2Bin(byNum);
				if (byNum == 0)
					byNum = 19;
				else if (byNum > ArraySize(Harm))
					byNum = ArraySize(Harm);
			}
			else
				byNum = 19;
			
			byCnt = Buf[wLen ++];
			if (byCnt > byNum)
				byCnt = byNum;
			//从2此开始
			for (byI=0;byI<byCnt;byI++)
			{
				wLen ++;
				wLen += gdw698Buf_long_unsigned(&Buf[wLen],&Harm[byI],TD12);//2-21次各次谐波电压电流相角
			}
			//			app_Trace("index %d",byNo);
			//从2此开始
			if (byNo == 0xFF)
				memcpy(pHarm,&Harm[1],sizeof(uint16)*20);							//谐波数据块
			else if ((byNo>=2) && (byNo<=21))
				memcpy(pHarm,&Harm[byNo-1],sizeof(uint16));					//2-21次各次谐波
			else
				bRc = FALSE;				
		}
		else
			bRc = FALSE;
	}
	else
		Trace("JC_GetHarmAng:%08X Fail",oads[byType][byPh]);
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _GetProxyData
//	函数功能 : 代理透传获取交采数据接口
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年10月19日
//	返 回 值 : uint16
//	参数说明 : uint8 *pBuff 透传数据
///////////////////////////////////////////////////////////////
static uint16 _GetProxyData(uint8 *pBuff,uint16 wDataLen,uint8 *pOutBuf,uint16 wOutlen)
{
	uint32 dwLen=0;
#if MOS_LINUX
	struct sockaddr_un address;
	uint16 i,wTxLen=0;
	int len,length,j,RetryMax=1000;
	static uint32 dwErrCount=0;
	uint8 Buf[1024];
	uint32 datalen = wDataLen;

	os_SEM_P(_PV_jc_sub);
	for(i=0;i<3;i++)
	{
		if(JCfd < 0)
		{
			JCfd	= _socketInit();
			continue;
		}
		bzero(&address, sizeof(address));
		address.sun_family = AF_UNIX;
		strcpy(address.sun_path, SERVER_SOCK_FILE);
		len = sizeof(address);
		wTxLen = 0;
		Buf[wTxLen++] = PROXY_Request;
		wTxLen	+= gdw698Buf_Num(&Buf[wTxLen],&datalen,TD21);
		memcpy(&Buf[wTxLen],pBuff,wDataLen);
		wTxLen	+= wDataLen;
		if(IsInWatching(PORT_UDP_UP))
			WriteTxWatch(Buf,wTxLen,"OK");
		sendto(JCfd, Buf, wTxLen,0, (struct sockaddr *)&address, len);
//		frame_Trace("jcjltx:",Buf,wTxLen);
		for(j=0;j<RetryMax;j++)
		{
			len = sizeof(address);
			length = recvfrom(JCfd,Buf,sizeof(Buf), 0, (struct sockaddr *)&address, (socklen_t*)&len);
			if (length > 0)
			{
				uint32 offset = 0;
				if(Buf[0] == PROXY_Response)
				{
					offset = gdw698Buf_Num(&Buf[1],&dwLen,TD12);
				}
				if(IsInWatching(PORT_UDP_UP))
				{
					if(dwLen)
						WriteRxWatch(Buf,(uint32)length,"OK");
					else
						WriteRxWatch(Buf,(uint32)length,"ERR");
				}
//				frame_Trace("jcjlrx:",Buf,length);
				if(dwLen)
				{
                    memcpy(pOutBuf,&Buf[offset+1],min(dwLen,wOutlen));
					dwErrCount	= 0;
					break;
				}
			}
			else
				os_Sleep(1);
		}
		if(j >= RetryMax)
		{
			dwErrCount++;
			if(dwErrCount >= 3)
			{
				dwErrCount	= 0;
				close(JCfd);
				JCfd = -1;
			}
		}
		else//不需要重发
			break;
	}
	os_SEM_V(_PV_jc_sub);
#endif
	return (uint16)min(dwLen,wOutlen);
}

BOOL JC_ProxyTrans(uint8 *pTxBuf,uint16 txLen,uint8 *pRxBuf,uint16 *rxLen)
{
	uint16 len = 0;
	len = _GetProxyData(pTxBuf,txLen,pRxBuf,*rxLen);
	if(len)
	{
		*rxLen = len;
		return TRUE;
	}
	return FALSE;
}

static void _recv_698_up_apdu_get_Version(HPARA pDat, uint16 len,char *ver ,char *hardVer,char *softver)
{
	uint8 *p = (uint8 *)pDat;
	uint8 choice;
	uint32 OAD;
	uint32 num,c_len;
	uint8 i;
	char sz[60]={0};
	char hardVerd[60]={0};
	char softVerd[60]={0};
	
	if(*p++ != GET_Response)
	{
		return ;
	}
	if(*p++ != 1)
	{//是否有数据
		return;
	}
	p += 1;		//PIID
	p += gdw698buf_OAD(p, &OAD, TD12);
	choice = *p++;
	if(choice == 1)
	{
		p += 1;
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			if(*p++ != dt_visible_string)
				return ;
			p += gdw698Buf_Num(p, &c_len, TD12);
			if(i == 1)
				memcpy(&sz[0], p, min(c_len,sizeof(sz)-1));
			else if(i == 2)
				memcpy(&softVerd[0], p, min(c_len,sizeof(hardVerd)-1));
			else if(i == 3)
				memcpy(&hardVerd[0], p, min(c_len,sizeof(hardVerd)-1));
			p += c_len;
		}
		if(softver)
			strcpy(softver,softVerd);
		if(ver)
			strcpy(ver, sz);
		if(hardVer)
			strcpy(hardVer, hardVerd);
	}
}


BOOL JC_GetVersion(char *version,char *hardVer,char *softver)
{
	uint16 wlen;
	uint32 dwRc,tmp;
	uint8 Tx_buf[]={0x68,0x17,0x00,0x43,0x55,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0x00,0x23,0x14,0x05,0x01,0x00,0x43,0x00,0x03,0x00,0x00,0x46,0x58,0x16};
	uint8 Rx_buf[128];

	wlen = _GetProxyData(Tx_buf,sizeof(Tx_buf),Rx_buf,128);
	if (wlen > 128)
	{
		return FALSE;
	}
//	TraceHex("getversion",Rx_buf,wlen);

	dwRc	= gdw698_SearchOneFrame(0,TRUE,Rx_buf,wlen,&tmp);
	if((dwRc & FM_SHIELD) == FM_OK)
		_recv_698_up_apdu_get_Version(Rx_buf+14,wlen,version,hardVer,softver);
	else
		return FALSE;
	return TRUE;
}

BOOL JC_GetVolFluc(uint32 dwNo,uint32 *pVal)
{
	uint8 byNum;
	uint8 byI;
	uint8 Buf[32];
	uint16 wOffset;
	uint32 Fluc[3];
	
	wOffset = 0;
	if(Get_JCData(0x20350200,Buf))
	{
		if (Buf[wOffset] == dt_array)
		{
			wOffset += 1;
			byNum = Buf[wOffset ++];
			if (byNum)
			{
				if (byNum > 3)
					byNum = 3;
				for (byI=0;byI<byNum;byI++)
				{
					if (Buf[wOffset] == dt_double_long_unsigned)
					{
						wOffset += 1;
						wOffset += gdw698Buf_double_long_unsigned(&Buf[wOffset],&Fluc[byI],TD12);
					}
					else
						break;
				}
				if (byI >= byNum)
				{
					*pVal = Fluc[dwNo];
					return TRUE;
				}
			}			
		}
	}
	else
		Trace("Get_JCData Fail:20350200");
	return FALSE;
}

BOOL JC_GetVolFlick(uint8 byType,uint32 dwNo,uint32 *pVal)
{
	uint8 byNum;
	uint8 byI;
	uint8 Buf[32];
	uint16 wOffset;
	uint32 dwOAD;
	uint32 Fluc[3];
	
	wOffset = 0;
	
	if (byType == 0)
		dwOAD = 0x20370200;
	else
		dwOAD = 0x20380200;
	if(Get_JCData(dwOAD,Buf))
	{
		if (Buf[wOffset] == dt_array)
		{
			wOffset += 1;
			byNum = Buf[wOffset ++];
			if (byNum)
			{
				if (byNum > 3)
					byNum = 3;
				for (byI=0;byI<byNum;byI++)
				{
					if (Buf[wOffset] == dt_double_long_unsigned)
					{
						wOffset += 1;
						wOffset += gdw698Buf_double_long_unsigned(&Buf[wOffset],&Fluc[byI],TD12);
					}
					else
						break;
				}
				if (byI >= byNum)
				{
					*pVal = Fluc[dwNo];
					return TRUE;
				}
			}			
		}
	}
	else
		Trace("Get_JCData Fail:%08X",dwOAD);
	return FALSE;
}

BOOL JC_GetDiffStat(uint8 byNo,TDiffStat *pDiffStat)
{
	uint8 byI;
	uint8 Buf[128];
	uint16 wOffset;
	uint32 dwOAD;
	
	wOffset = 0;
	dwOAD = (uint32)(0x21700200+(byNo<<16));
	if(Get_JCData(dwOAD,Buf))
	{
		if (Buf[wOffset ++] == dt_structure)
		{
			if (Buf[wOffset ++] == 0x14)
			{
				for (byI=0;byI<3;byI++)
				{
					if (Buf[wOffset ++] != dt_long)
						return FALSE;
					wOffset += gdw698Buf_long(&Buf[wOffset],&pDiffStat->Vol_Diff[byI],TD12);
				}
				
				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->Freq_Diff,TD12);
				
				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->U_Unbalance,TD12);

				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->U_Seq[0],TD12);

				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->U_Seq[1],TD12);

				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->U_Seq[2],TD12);

				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->I_Unbalance,TD12);

				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->I_Seq[0],TD12);

				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->I_Seq[1],TD12);

				if (Buf[wOffset ++] != dt_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->I_Seq[2],TD12);

				if (Buf[wOffset ++] != dt_double_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_double_long_unsigned(&Buf[wOffset],&pDiffStat->Flicker_Short,TD12);

				if (Buf[wOffset ++] != dt_double_long_unsigned)
					return FALSE;
				wOffset += gdw698Buf_double_long_unsigned(&Buf[wOffset],&pDiffStat->Flicker_Long,TD12);

				for (byI=0;byI<3;byI++)
				{
					if (Buf[wOffset ++] != dt_long_unsigned)
						return FALSE;
					wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->Vol_Aber[byI],TD12);
				}

				for (byI=0;byI<3;byI++)
				{
					if (Buf[wOffset ++] != dt_long_unsigned)
						return FALSE;
					wOffset += gdw698Buf_long_unsigned(&Buf[wOffset],&pDiffStat->Cur_Aber[byI],TD12);
				}
				return TRUE;
			}
		}
	}
	else
		Trace("Get_JCData Fail:%08X",dwOAD);
	return FALSE;
}