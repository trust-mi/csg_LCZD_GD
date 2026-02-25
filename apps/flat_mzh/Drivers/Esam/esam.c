#include "__def.h"
#include "usrfunc.h"
#include "usros.h"
#include "hal.h"
#include "Esam.h"
#if MOS_LINUX
#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif
#include "gen_auth_data.h"
#define PATH "/tmp/dev/smiSecurity"
#define PATH_M "/tmp/dev/smiSsal"
#define MAX_BUF_NUM (2048+1024)
static uint8 *rec_Data=NULL;
static uint8 *tmpData=NULL;
static HPARA _PV_Esam=NULL;
static uint8 *send_test_buf=NULL;
static char Path_c[60]={0};
static char Path_m[60]={0};
extern uint16 fcs16(uint8 *cp, uint32 len);

#pragma pack(1)
typedef struct _TESAM_CMD2{
	uint8 Guide;
	uint8 Cla;
	uint8 Ins;
	uint8 P1;
	uint8 P2;
	uint16 wLen;
}PACK TESAM_CMD2;
#pragma pack()

typedef struct _TESAM_CMD{
 	TESAM_CMD2 CMD;
 	uint8	*pCmd;				//命令
 	uint16	wCmdLen;
 	uint8	*pTxData;
 	uint16	wTxDataLen;
 	uint8	*pTxData2;
 	uint16	wTxDataLen2;
 	uint8	*pRxBuff;
 	uint16	wReqRxLen;
 	uint16	wRealRxLen;
}TESAM_CMD;

static uint8 _calc_lrc(uint8* buf, uint32 len)
{
uint8 *pBuf=buf;
uint8 lrc = 0;

	for(; len>0; len--, pBuf++)
	{
		lrc ^= *pBuf;
	}
	return lrc;
}

BOOL ESAM_Reset(uint8 *pbyKeyType,char *esam_client)
{
uint16 wI = 0;
uint8 Buf[100];
uint16 wLen;

	*pbyKeyType	= 0;
	strncpy(Path_c,esam_client,sizeof(Path_c)-1);
	if(NULL == _PV_Esam)
	{
		rec_Data	= MemAlloc(MAX_BUF_NUM);
		send_test_buf= MemAlloc(MAX_BUF_NUM);
		tmpData		= MemAlloc(MAX_BUF_NUM);
		_PV_Esam	= os_SEMInit();
	}
	wLen = TESAM_CardInfo(4,100,Buf);
	for(wI=0;(wI<wLen)&&(wI<100);wI++)
	{
		if(Buf[wI]!=0)
		{
			*pbyKeyType	= 1;
            return TRUE;
		}
	}
	if(wLen == 0)
		Trace("ESAM 初始化失败!!!");
	return (wLen != 0);
}

static BOOL _ESAM_TxRx(TESAM_CMD *pCmd)
{
BOOL bRc=FALSE;
static int sockEsamfd=-1;
int wLen=0,wReLen=0;
uint8 bylrc=0,byRetryNum=0;
uint8 *pTxBuf = NULL;
uint8 *pData;
int nRc = 0,flag=0,dwI;
int s_esam_err_count = 0;
int len = 0;
#if MOS_LINUX
struct sockaddr_un address;
struct sockaddr_un local;
int i=0;
#endif
#if ECU
int auth_len = 64;
uint8 auth_data[64] = {0};
uint8 auth_time[8] = {0};
uint8 App_id[24] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                    0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
                    0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,};
uint8 AC_test[16] = {0x14, 0x16, 0x01, 0xA1, 0x3C, 0xE5, 0x70, 0xFF,
                    0xB2, 0xD4, 0xF6, 0x41, 0x61, 0x02, 0x02, 0x11};
#else
uint8 proxy_data[] = {0x83, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
uint16 proxyLen = sizeof(proxy_data);
uint32 dwCrc = 0;
#endif

	os_SEM_P(_PV_Esam);
	pCmd->wRealRxLen= 0;
	pTxBuf=(uint8*)&pCmd->CMD;
	pData = tmpData;
	//1)发送命令
	if((pCmd->pCmd != NULL) && pCmd->wCmdLen)
	{//1、专用
		pData[wLen++] = 0x55;
		for(dwI=0;dwI<pCmd->wCmdLen;dwI++)
		{
			pData[wLen++] = pCmd->pCmd[dwI];
				bylrc	^= pCmd->pCmd[dwI];
		}
	}
	else
	{//标准
		pData[wLen++] = pTxBuf[0];
		for(dwI=1;dwI< (int)sizeof(TESAM_CMD2);dwI++)
		{
			pData[wLen++] = pTxBuf[dwI];
				bylrc	^= pTxBuf[dwI];
		}
	}
	//2)发送数据1
	if(pCmd->wTxDataLen && pCmd->pTxData)
	{
		for(dwI=0;dwI<pCmd->wTxDataLen;dwI++)
		{
			pData[wLen++] = pCmd->pTxData[dwI];
			bylrc	^= pCmd->pTxData[dwI];
		}
	}
	//2)发送数据2
	if(pCmd->wTxDataLen2 && pCmd->pTxData2)
	{
		for(dwI=0;dwI<pCmd->wTxDataLen2;dwI++)
		{
			pData[wLen++] = pCmd->pTxData2[dwI];
			bylrc	^= pCmd->pTxData2[dwI];
		}
	}
	bylrc	^= 0xFF;
	pData[wLen++] = bylrc;
	for (byRetryNum=0;byRetryNum<3;byRetryNum++)
	{
		flag = 0;
#if MOS_LINUX
	#if ECU
		sdt_msg_auth(pData, (uint32)wLen, App_id, 24, AC_test, 16, auth_data, (unsigned int*)&auth_len, auth_time);
		memcpy(send_test_buf, pData, (uint32)wLen);
		memcpy(send_test_buf + wLen, App_id, 24);
		memcpy(send_test_buf + wLen + 24, auth_data, 64);
		memcpy(send_test_buf + wLen + 24 + 64, auth_time, 8);
	#else
		proxyLen = sizeof(proxy_data);
		memcpy(send_test_buf, proxy_data, proxyLen);
		send_test_buf[proxyLen++] = LLBYTE(wLen);
		send_test_buf[proxyLen++] = LHBYTE(wLen);
		send_test_buf[proxyLen++] = HLBYTE(wLen);
		send_test_buf[proxyLen++] = HHBYTE(wLen);
		memcpy(&send_test_buf[proxyLen], pData, wLen);
		proxyLen += wLen;
		dwCrc =  CRC32(&send_test_buf[0],proxyLen);
		send_test_buf[proxyLen++] = LLBYTE(dwCrc);
		send_test_buf[proxyLen++] = LHBYTE(dwCrc);
		send_test_buf[proxyLen++] = HLBYTE(dwCrc);
		send_test_buf[proxyLen++] = HHBYTE(dwCrc);
	#endif
		if(sockEsamfd<0)
		{
			//.struct timeval tv_out;
			int nBio=1;
			int bReuseAddr = TRUE;

			sockEsamfd = socket(PF_UNIX, SOCK_DGRAM, 0);
			if(sockEsamfd<0)
			{
				Trace("esam sockEsamfd= %d \n",sockEsamfd);
				break;
			}
			setsockopt(sockEsamfd, SOL_SOCKET, SO_REUSEADDR, (char*)&bReuseAddr, sizeof(int));//ss=0:success;-1:fail
			//非阻塞模式
			ioctl(sockEsamfd,FIONBIO ,(char*)&nBio);			
			//.tv_out.tv_sec	= 5;//等待5秒
			//.tv_out.tv_usec	= 0;
			//.setsockopt(sockEsamfd,SOL_SOCKET,SO_RCVTIMEO,&tv_out, sizeof(tv_out));
			bzero(&local, sizeof(local));
			local.sun_family = AF_UNIX;
			strncpy(local.sun_path, Path_c, sizeof(local.sun_path) - 1);
			//.if (access(Path_c, 0) != -1)
			//.{
			unlink(Path_c);
			//.}
			if(	bind(sockEsamfd, (struct sockaddr *)&local, sizeof(local))<0 )
			{				
				unlink(Path_c);
				close(sockEsamfd);				
				sockEsamfd = -1;
				Trace("esam bind err!!!");
				break;
			}
			if(sockEsamfd < 0)
				continue;
		}
		bzero(&address, sizeof(address));
		address.sun_family = AF_UNIX;
		strcpy(address.sun_path, PATH);
		len = sizeof(address);
	#if ECU
		sendto(sockEsamfd, send_test_buf, (uint32)(wLen + 24 + 64 + 8), 0, (struct sockaddr *)&address, (uint32)len);
	#else
		sendto(sockEsamfd, send_test_buf,  proxyLen, 0, (struct sockaddr *)&address, len);
	#endif
		memset(rec_Data, '\0', MAX_BUF_NUM);
		for(i=0;i<500;i++)
		{//最长等待5秒
			nRc = recvfrom(sockEsamfd, rec_Data, MAX_BUF_NUM, 0, (struct sockaddr *)&address, (socklen_t*)&len);
			if(nRc > 0)
				break;
			os_Sleep(10);
		}
#endif
		if(nRc<3)
		{
			s_esam_err_count++;
			os_Sleep(20);
			continue;
		}
#if SCU
		proxyLen = sizeof(proxy_data);
		if(rec_Data[0]==send_test_buf[0] && (nRc>proxyLen+8) &&
			(uint32)(MDW(rec_Data[nRc-1],rec_Data[nRc-2],rec_Data[nRc-3],rec_Data[nRc-4])) == CRC32(rec_Data,nRc-4) )
		{
			flag += proxyLen+4;
		}
		else
		{
			s_esam_err_count++;
			os_Sleep(20);
			continue;
		}
#endif
		if(nRc > MAX_BUF_NUM)
			nRc = MAX_BUF_NUM;

		while ((rec_Data[flag]==0x55)&&(flag<nRc))
			flag++;
		if( MW(rec_Data[flag],rec_Data[flag+1]) != 0x9000 )
		{
			s_esam_err_count++;
			continue;
		}
		wReLen	= MW(rec_Data[flag+2],rec_Data[flag+3]);
		bylrc	= _calc_lrc(&rec_Data[flag],(uint32)(wReLen+4))^0xff;
		if((bylrc != rec_Data[flag+4+wReLen]) && wReLen )
		{
			s_esam_err_count++;
			Trace("esam bylrc %x %x \r\n",bylrc,rec_Data[flag+4+wReLen]);
			continue;
		}
		if(wReLen >  pCmd->wReqRxLen)
			wReLen  =  pCmd->wReqRxLen;
		pCmd->wRealRxLen = (uint16)wReLen;
		for(dwI=0;dwI<wReLen;dwI++)
		{
			if((dwI < pCmd->wReqRxLen)&&pCmd->pRxBuff)
				pCmd->pRxBuff[dwI]	= rec_Data[flag+4+dwI];
		}
		s_esam_err_count = 0;
		bRc	= TRUE;
		if(bRc)
			break;
	}
	os_SEM_V(_PV_Esam);
	return bRc;
}

uint16 TESAM_AutoReport( uint16 wDataLen, uint8 *pData)
{
TESAM_CMD esamCmd={0};

	esamCmd.CMD.Guide	= 0x55;
	esamCmd.CMD.Cla		= 0x80;
	esamCmd.CMD.Ins		= 0x14;
	esamCmd.CMD.P1		= 0x01;
	esamCmd.CMD.P2		= 0x03;
	esamCmd.CMD.wLen	= W68K(wDataLen);
	esamCmd.pRxBuff		= &pData[wDataLen];
	esamCmd.wReqRxLen	= 16;
	esamCmd.pTxData2	= pData;
	esamCmd.wTxDataLen2	= wDataLen;
	if(_ESAM_TxRx(&esamCmd))
		return esamCmd.wRealRxLen;
	return 0;
}
uint32 TESAM_SesionSetUpOrRecovery(uint16 wLen, uint8* pSendData, uint8* pRevData)
{
TESAM_CMD esamCmd={0};

	esamCmd.CMD.Guide =0x55;
	esamCmd.CMD.Cla = 0x80;
	esamCmd.CMD.Ins = 0x02;
	esamCmd.CMD.P1  = 0x00;
	esamCmd.CMD.P2  = 0x00;
	esamCmd.CMD.wLen= W68K(wLen);
	esamCmd.pTxData	= pSendData;
	esamCmd.wTxDataLen = wLen;
	esamCmd.pRxBuff	= pRevData;
	esamCmd.wReqRxLen= 128;
	if(_ESAM_TxRx(&esamCmd))
		return esamCmd.wRealRxLen;
	return 0;
}
uint32 TESAM_MACVerify(uint8 *byCmdType,uint16 wCmdLen,uint8 *pSendBuf,uint16 wDataLen,uint8 *byMacType,uint16 wMACLen, uint8 *pRecBuf)
{
TESAM_CMD esamCmd={0};

	esamCmd.pCmd	= byCmdType;
	esamCmd.wCmdLen	= wCmdLen;
	esamCmd.pTxData	= pSendBuf;
	esamCmd.wTxDataLen= wDataLen;
	esamCmd.pTxData2	= byMacType;
	esamCmd.wTxDataLen2 = wMACLen;
	esamCmd.pRxBuff		= pRecBuf;
	esamCmd.wReqRxLen	= (uint16)(wCmdLen+wDataLen+wMACLen);
	if(_ESAM_TxRx(&esamCmd))
	{
		#if(ENABLE_DEBUG_LOG)
		if( esamCmd.wRealRxLen<1024 )
			WriteRxWatch(pRecBuf,esamCmd.wRealRxLen,"esam");
		#endif
		return esamCmd.wRealRxLen;
	}
	return 0;
}

uint16 TESAM_GetStationcMAC(uint8 *pbyRand,uint8 *pSend,uint16 wDataLen)
{
TESAM_CMD esamCmd={0};
uint8 aMAC[8]={0};

	//1、命令
	esamCmd.CMD.Guide	= 0x55;
	esamCmd.CMD.Cla		= 0x80;
	esamCmd.CMD.Ins		= 0x0e;
	esamCmd.CMD.P1		= 0x40;
	esamCmd.CMD.P2		= 0x02;
	esamCmd.CMD.wLen	= W68K( (uint16)(wDataLen+16) );
	esamCmd.pRxBuff		= aMAC;
	esamCmd.wReqRxLen	= 4;
	//2、随机数
	esamCmd.pTxData		= pbyRand;
	esamCmd.wTxDataLen	= 16;
	//3、数据
	esamCmd.pTxData2	= pSend;
	esamCmd.wTxDataLen2	= wDataLen;
	if(_ESAM_TxRx(&esamCmd))
	{
		if(esamCmd.wRealRxLen==4)
		{
			memcpy(&pSend[wDataLen],aMAC,4);
			return esamCmd.wRealRxLen+wDataLen;
		}

	}
	return 0;
}

//..不可在液晶里多次调用
BOOL EsamKeyCheck(void)
{
uint8 Buf[100] ={0};
uint16 wI,wLen = 0;

	wLen = TESAM_CardInfo(4,100,Buf);
	if(wLen == 0)
		return FALSE;
	for(wI=0;(wI<wLen)&&(wI<100);wI++)
	{
		if(Buf[wI]!=0)
            return TRUE;
	}
    return FALSE;
}

///////////////////////////////////////////////////////////////
//	函数功能 : 获取卡片信息 F11
//	处理过程 : ByTYPE 1 厂商编码 2 termId 3离线计数器 4 生命周期 0xFF 全部信息
///////////////////////////////////////////////////////////////
uint16 TESAM_CardInfo(uint8 ByTYPE,uint32 dwLen,uint8 *pData )
{
TESAM_CMD esamCmd={0};

	switch(ByTYPE)
	{
	//2．ESAM序列号
	//3．ESAM版本号
	//4．对称密钥版本
	case 5:	ByTYPE = 6;	break;	//5．会话时效门限
	case 6:	ByTYPE = 7;	break;	//6．会话时效剩余时间
	case 7://7．当前计数器
		ByTYPE = 8;
		break;
	case 8://8．主站证书版本
		ByTYPE = 5;
		break;
	case 10: ByTYPE = 11;break;	//终端证书
	case 11: ByTYPE = 10;break;	//主站证书序列号
	default: break;
	//9．终端证书序列号
	//10．终端证书
	//11．主站证书序列号
	//12. 主站证书
	}
 	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x36;
 	esamCmd.CMD.P1  = 0;
 	esamCmd.CMD.P2  = ByTYPE;
 	esamCmd.pRxBuff	= pData;
 	esamCmd.wReqRxLen= (uint16)dwLen;
 	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}
uint32 TESAM_Update(uint8 *byCmdType,uint16 wCmdLen,uint8 *pSendBuf,uint16 wDataLen,uint8 *pMacBuf,uint16 wMacLen)
{
TESAM_CMD esamCmd={0};
uint8 RxBuf[2]={0};

	esamCmd.pCmd	= byCmdType;
	esamCmd.wCmdLen	= wCmdLen;
	esamCmd.pTxData	= pSendBuf;
	esamCmd.wTxDataLen= wDataLen;
	esamCmd.pTxData2	= pMacBuf;
	esamCmd.wTxDataLen2	= wMacLen;
	esamCmd.pRxBuff		= RxBuf;
	esamCmd.wReqRxLen	= 2;
	if(_ESAM_TxRx(&esamCmd))
	{
		return 0;
	}
	return 1;
}

uint32 TESAM_RESET_NUM(uint8 *pSendBuf,uint16 wDataLen)
{
TESAM_CMD esamCmd={0};
uint8 RxBuf[2]={0};
uint8 byCmdType[]={0x81,0x34,0x01,0x05};
	esamCmd.pCmd	= byCmdType;
	esamCmd.wCmdLen	= 4;
	esamCmd.pTxData	= pSendBuf;
	esamCmd.wTxDataLen= wDataLen;
	esamCmd.pTxData2	= NULL;
	esamCmd.wTxDataLen2	= 0;
	esamCmd.pRxBuff		= RxBuf;
	esamCmd.wReqRxLen	= 2;
	if(_ESAM_TxRx(&esamCmd))
	{
		return 0;
	}
	return 1;
}

uint32 Meter_EnSec_Data(uint8 *pSendBuf,uint32 wDataLen,uint8 *RxBuf)
{
TESAM_CMD esamCmd={0};
	
	if(pSendBuf==NULL || wDataLen==0 || RxBuf==NULL)
	{
		Trace("!!!!!!!!!!!! %d %x\n",wDataLen,RxBuf);
		return 0;
	}
	esamCmd.pCmd = pSendBuf;
	esamCmd.wCmdLen = wDataLen;
	esamCmd.pTxData	= pSendBuf;
	esamCmd.wTxDataLen = 0;
	esamCmd.pTxData2 = NULL;
	esamCmd.wTxDataLen2 = 0;
	esamCmd.pRxBuff		= RxBuf;
	esamCmd.wReqRxLen	= 512;
	if(_ESAM_TxRx(&esamCmd))
		return esamCmd.wRealRxLen;
	return 0;
}
//电表会话密钥协商
//密钥包+AMTCTR+FLG 终端与电表会话计数器
uint32 Meter_SessionSet(OOP_OCTETVAR512_T *pseesion,uint32 sesionNum,uint16 meterType,uint8 *RxSecBuf)
{
TESAM_CMD esamCmd={0};
uint8 txBuf[6],wLen = 0;
	//.printf("Meter_SessionSet %d %d %d \n",pseesion->nNum,sesionNum,meterType);
	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x72;
 	esamCmd.CMD.P1  = 0;
 	esamCmd.CMD.P2  = 0;
	esamCmd.CMD.wLen = W68K((uint16)(pseesion->nNum+4+1));
	esamCmd.pTxData	= pseesion->value;
	esamCmd.wTxDataLen= pseesion->nNum;	
	sesionNum += 1;
	txBuf[wLen++] = HHBYTE(sesionNum);
	txBuf[wLen++] = HLBYTE(sesionNum);
	txBuf[wLen++] = LHBYTE(sesionNum);
	txBuf[wLen++] = LLBYTE(sesionNum);
	if(meterType>=0x100)
		txBuf[wLen++] = 0;
	else
		txBuf[wLen++] = 1;
	esamCmd.pTxData2	= txBuf;
	esamCmd.wTxDataLen2	= wLen;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 256;

	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

uint32 Meter_SessionSetResult(OOP_OCTETVAR512_T *pKey,uint8 *pDataBuf,uint8 wDataLen,uint8 *pMac,uint8 macNum,uint16 meterType,uint8 *RxSecBuf)
{
TESAM_CMD esamCmd={0};
	
	if(pKey==NULL || RxSecBuf==NULL)
	{
		//.printf("Meter_SessionSetResult ==null \n");
		return 0;
	}
	//.printf("Result:%d %d %d \n",pKey->nNum,wDataLen,macNum);
	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x74;
	if(meterType>=0x100)
 		esamCmd.CMD.P1  = 0;
	else
		esamCmd.CMD.P1  = 1;
 	esamCmd.CMD.P2  = 0;
	esamCmd.CMD.wLen = W68K((uint16)(pKey->nNum+wDataLen+macNum));
	esamCmd.pTxData	= pKey->value;
	esamCmd.wTxDataLen= pKey->nNum;
	memcpy(&pDataBuf[wDataLen],pMac,macNum);
	esamCmd.pTxData2	= pDataBuf;
	esamCmd.wTxDataLen2	= macNum+wDataLen;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;
 	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

uint32 Meter_SecPara1(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pTaskData,uint8 *RxSecBuf)
{//80760300+LC+会话密钥包个数+会话密钥包+任务数据密文
TESAM_CMD esamCmd={0};

	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0xD4;
 	esamCmd.CMD.P1  = 0x03;
	esamCmd.CMD.P2  = 0;   //设置 ESAM 参数
	esamCmd.CMD.wLen = W68K((uint16)(pSeesion->nNum+pTaskData->nNum));
	esamCmd.pTxData	= pSeesion->value;
	esamCmd.wTxDataLen= pSeesion->nNum;
	esamCmd.pTxData2	= pTaskData->value;
	esamCmd.wTxDataLen2	= pTaskData->nNum;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;
 	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

//会话密钥包个数+会话密钥包+任务数据密文
uint32 Meter_SecPara2(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pTaskData,uint8 *pEndata1,uint32 pEndataLen1,uint8 *RxSecBuf)
{//80760300+LC+会话密钥包个数+会话密钥包+任务数据密文
TESAM_CMD esamCmd={0};
uint16 wLen = 0;
uint8 sendData[512];

	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x76;
 	esamCmd.CMD.P1  = 0x03;
	esamCmd.CMD.P2  = 1;
	esamCmd.CMD.wLen = W68K((uint16)(pSeesion->nNum+pTaskData->nNum+pEndataLen1+2));
	esamCmd.pTxData	= pSeesion->value;
	esamCmd.wTxDataLen= pSeesion->nNum;
	sendData[wLen++] = pEndataLen1/256;
	sendData[wLen++] = pEndataLen1%256;
	memcpy(&sendData[wLen],pEndata1,pEndataLen1);
	wLen += pEndataLen1;
	memcpy(&sendData[wLen],pTaskData->value,pTaskData->nNum);
	wLen += pTaskData->nNum;
	esamCmd.pTxData2	= sendData;
	esamCmd.wTxDataLen2	= wLen;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;
	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

uint32 Meter_SecPara0(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pTaskData,uint8 *RxSecBuf)
{//80760300+LC+会话密钥包个数+会话密钥包+转加密任务数据
TESAM_CMD esamCmd={0};

	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x76;
 	esamCmd.CMD.P1  = 0x03;
	esamCmd.CMD.P2  = 0;
	esamCmd.CMD.wLen =  W68K(pSeesion->nNum+pTaskData->nNum);
	esamCmd.pTxData	= pSeesion->value;
	esamCmd.wTxDataLen= pSeesion->nNum;
	esamCmd.pTxData2	= pTaskData->value;
	esamCmd.wTxDataLen2	= pTaskData->nNum;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;
	//.printf("Meter_SecData== [%d][%d] \n",pSeesion->nNum,pTaskData->nNum);
	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

uint32 Meter_SetGroup(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pTaskData,uint8 *RxSecBuf)
{//80760300+LC+会话密钥包个数+会话密钥包+任务数据密文
TESAM_CMD esamCmd={0};

	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x76;
 	esamCmd.CMD.P1  = 0x03;
	esamCmd.CMD.P2  = 0;   //设置 GROUP参数
	esamCmd.CMD.wLen =  W68K((uint16)(pSeesion->nNum+pTaskData->nNum));
	esamCmd.pTxData	= pSeesion->value;
	esamCmd.wTxDataLen= pSeesion->nNum;
	esamCmd.pTxData2	= pTaskData->value;
	esamCmd.wTxDataLen2	= pTaskData->nNum;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;
 	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

//会话密钥包个数+会话密钥包+任务数据密文
uint32 Meter_SetGroupResult(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pResultData,uint8 *pMac,uint8 *RxSecBuf)
{//80780300+LC+会话密钥包个数+会话密钥包+80241300+LC1+Data3+MAC3
TESAM_CMD esamCmd={0};
uint16 wLen = 0;
uint8 sendData[512];

	sendData[wLen++] = 0x80;
	sendData[wLen++] = 0x24;
	sendData[wLen++] = 0x13;
	sendData[wLen++] = 0x00;
	sendData[wLen++] = (pResultData->nNum+4)/256;
	sendData[wLen++] = (pResultData->nNum+4)%256;
	memcpy(&sendData[wLen],pResultData->value,pResultData->nNum);
	wLen += pResultData->nNum;
	memcpy(&sendData[wLen],pMac,4);
	wLen += 4;

	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x78;
 	esamCmd.CMD.P1  = 0x00;
	esamCmd.CMD.P2  = 0;
	esamCmd.CMD.wLen =  W68K((uint16)(pSeesion->nNum+wLen));
	esamCmd.pTxData	= pSeesion->value;
	esamCmd.wTxDataLen= pSeesion->nNum;
	esamCmd.pTxData2	= sendData;
	esamCmd.wTxDataLen2	= wLen;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;
	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

uint32 Meter_JustTimeData(OOP_OCTETVAR512_T *pSecPackage,uint8 *pdateTime,OOP_OCTETVAR512_T *pTaskData,uint8 *RxSecBuf)
{//80760301+LC+会话密钥包个数+会话密钥包+LC1+Date+转加密任务数据
TESAM_CMD esamCmd={0};
uint16 len = 0;
uint8 sendData[256];

	sendData[len++]	= 0;
    sendData[len++]	= 7/*+pTaskData->nNum*/; //==LC1

	memcpy(&sendData[len],pdateTime,7);
	len += 7;
	memcpy(&sendData[len],pTaskData->value,pTaskData->nNum);
	len += pTaskData->nNum;

	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x76;
 	esamCmd.CMD.P1  = 0x03;
 	esamCmd.CMD.P2  = 1;
	//.printf("Meter_JustTimeData:%d %d\n",pSecPackage->nNum,len);
	//.TraceHex("   ",pSecPackage->value,pSecPackage->nNum);
	//.TraceHex("   ",sendData,len);
	esamCmd.CMD.wLen = W68K((uint16)(pSecPackage->nNum+len));
	esamCmd.pTxData	= pSecPackage->value;
	esamCmd.wTxDataLen= pSecPackage->nNum;
	esamCmd.pTxData2	= sendData;
	esamCmd.wTxDataLen2	= len;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;

 	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}
//byType = 0  明文+mac; byType=2 密文; byType=3 密文+mac
uint32 Meter_DataResult(uint8 *pSessionBuf,uint16 wDataLen,uint8 *pSecData,uint16 secNum,uint8 byType,uint8 *RxSecBuf)
{//80780000+LC+会话密钥包个数+会话密钥包+80241100+LC1+明文数据+MAC
TESAM_CMD esamCmd={0};
uint8 data[512]={0};
uint16 wLen = 0;
	
	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x78;
 	esamCmd.CMD.P1  = 0;
 	esamCmd.CMD.P2  = 0;
	if(byType==2)
 	{
 		data[wLen++] = 0x81;data[wLen++] = 0x1C;data[wLen++] = 0x00;data[wLen++] = 0xA6;		
 	}
 	else
	{
		data[wLen++] = 0x80;data[wLen++] = 0x24;data[wLen++] = 0x13;data[wLen++] = 0x00;
	}	
	data[wLen++] = (secNum)/256;data[wLen++] = (secNum)%256;
	memcpy(&data[wLen],pSecData,secNum);
	wLen += secNum;
	esamCmd.CMD.wLen =  W68K((uint16)(wDataLen+wLen));
	esamCmd.pTxData	= pSessionBuf;
	esamCmd.wTxDataLen= wDataLen;
	esamCmd.pTxData2	= data;
	esamCmd.wTxDataLen2	= wLen;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 512;
	//esamCmd
 	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}

//IV为8字节分散因子，测试密钥下为ESAM序列号，正式密钥下为电能表表号
uint32 Meter_auth(uint8 *pDataBuf,uint16 wDataLen,uint8 *rand,uint16 randNum,uint8 *RxSecBuf)
{
TESAM_CMD esamCmd={0};
	//800808040010
	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x08;
 	esamCmd.CMD.P1  = 0x08;
 	esamCmd.CMD.P2  = 0x04;
	esamCmd.CMD.wLen =  W68K((uint16)(wDataLen+randNum));
	esamCmd.pTxData	= pDataBuf;
	esamCmd.wTxDataLen= wDataLen;
	esamCmd.pTxData2	= rand;
	esamCmd.wTxDataLen2	= randNum;
	esamCmd.pRxBuff		= RxSecBuf;
 	esamCmd.wReqRxLen   = 16;
//	esamCmd
 	if(_ESAM_TxRx(&esamCmd))
 		return esamCmd.wRealRxLen;
	return 0;
}
// byType 0 明文 +mac
// byType 1 密文
// byType 2 密文 +mac
uint16 TESAM_GetRtuMAC(uint8 byType,uint8 *pSend,uint16 wDataLen )
{
TESAM_CMD esamCmd={0};

	esamCmd.CMD.Guide = 0x55;
	esamCmd.CMD.Cla = 0x80;
	esamCmd.CMD.Ins = 0x1C;
	esamCmd.CMD.P1  = 0x00;
	esamCmd.CMD.wLen = W68K(wDataLen);
	switch(byType)
	{
	case 1:	esamCmd.CMD.P2 = 0x11;	break;
	case 2:	esamCmd.CMD.P2 = 0x96;  break;
	default:esamCmd.CMD.P2 = 0x97;  break;
	}
	esamCmd.pTxData		= pSend;
	esamCmd.wTxDataLen	= wDataLen;
	esamCmd.pRxBuff		= pSend;
	esamCmd.wReqRxLen	= (uint16)(((wDataLen+127)/128+1)*128+4);

	if(_ESAM_TxRx(&esamCmd))
		return esamCmd.wRealRxLen;
	return 0;
}

BOOL TESAM_GetRandom( uint8 *prRand,uint8 byDataLen )
{
TESAM_CMD esamCmd={0};

 	esamCmd.CMD.Guide =0x55;
 	esamCmd.CMD.Cla = 0x80;
 	esamCmd.CMD.Ins = 0x04;
 	esamCmd.CMD.P1  = 0x0;
 	esamCmd.CMD.P2  = byDataLen;
 	esamCmd.pRxBuff	= prRand;
 	esamCmd.wReqRxLen= byDataLen;
  	if(_ESAM_TxRx(&esamCmd))
  	{
  		return(esamCmd.wRealRxLen == byDataLen);
  	}
	return FALSE;
}

BOOL TESAM_VerifyMeterMAC(uint8 *pMerterNo,uint8 *pbyRand,uint8 *pSend,uint16 wDataLen)
{
TESAM_CMD esamCmd={0};
uint8 Buf[30];

	memcpy(Buf,pMerterNo,8);
	memcpy(&Buf[8],pbyRand,16);
	esamCmd.CMD.Guide =0x55;
	esamCmd.CMD.Cla = 0x80;
	esamCmd.CMD.Ins = 0x0e;
	esamCmd.CMD.P1  = 0x48;
	esamCmd.CMD.P2  = 0x87;
	esamCmd.CMD.wLen= W68K((uint16)(wDataLen+8+16));
	esamCmd.pTxData	= Buf;
	esamCmd.wTxDataLen = 8+16;
	esamCmd.pTxData2= pSend;
	esamCmd.wTxDataLen2 = wDataLen;
	return _ESAM_TxRx(&esamCmd);
}

uint16 TESAM_645Auth(uint8 *pMerterNo,uint8 *pbyRand,uint8 *pSend,uint16 wDataLen,uint8 *pSecData)
{
TESAM_CMD esamCmd={0};
uint8 Buf[30];

	memcpy(Buf,pMerterNo,8);
	memcpy(&Buf[8],pbyRand,8);
	esamCmd.CMD.Guide =0x55;
	esamCmd.CMD.Cla = 0x84;
	esamCmd.CMD.Ins = 0x54;
	esamCmd.CMD.P1  = 0x00;
	esamCmd.CMD.P2  = 0x01; //表号为实际表号时 P2 设置为01 分散因子为 0000+6 字节
	//.esamCmd.CMD.P2  = 0x02; //表号 8 字节 AA 时 P2 设置为02 分散因子的任务数据（2 字节）+表号+0000+表号
	esamCmd.CMD.wLen= W68K((uint16)(wDataLen+8+8));
	esamCmd.pTxData= pSend;
	esamCmd.wTxDataLen = wDataLen;
	esamCmd.pTxData2	= Buf;
	esamCmd.wTxDataLen2 = 8+8;
	esamCmd.pRxBuff		= pSecData;
	esamCmd.wReqRxLen	= 64;
	if(_ESAM_TxRx(&esamCmd))
  	{
  		return esamCmd.wRealRxLen;
  	}
	return 0;
}


uint16 TESAM_645EnSecTime(uint8 *ptime,OOP_OCTETVAR512_T *task,uint8 *pSecBuf,uint8 *pRnd,uint8 *Rxbuf)
{//84560404+LC（004F）+任务类型（01）+L（05）+0027+0005+07 +YYMMDDWWhhmmss+
	//转加密任务数据+0401020C 数据标识+转加密密钥包 2+ R2（4字节）
TESAM_CMD esamCmd={0};
uint8 Buf[100],len=0;

	Buf[len++] = 1;
	Buf[len++] = 5;
	Buf[len++] = 0;
	Buf[len++] = 0x27;
	Buf[len++] = 0;
	Buf[len++] = 5;
	Buf[len++] = 7;
	memcpy(&Buf[len],ptime,7);
	len += 7;        //13
	memcpy(&Buf[len],task->value,task->nNum);
	len += task->nNum;  //32
	Buf[len++] = 0x04;
	Buf[len++] = 0x01;
	Buf[len++] = 0x02;
	Buf[len++] = 0x0C;
	memcpy(&Buf[len],pSecBuf,32);
	len += 32;
	memcpy(&Buf[len],pRnd,4);
	len += 4;        //36
	esamCmd.CMD.Guide =0x55;
	esamCmd.CMD.Cla = 0x84;
	esamCmd.CMD.Ins = 0x56;
	esamCmd.CMD.P1  = 0x04;
	esamCmd.CMD.P2  = 0x04;
	esamCmd.CMD.wLen= W68K((uint16)(len));
	esamCmd.pTxData= Buf;
	esamCmd.wTxDataLen = len;
	//.TraceHex("645EnSec ",Buf,len);
	esamCmd.pTxData2	= Buf;
	esamCmd.wTxDataLen2 = 0;
	esamCmd.pRxBuff		= Rxbuf;
	esamCmd.wReqRxLen	= 20;
	if(_ESAM_TxRx(&esamCmd))
  	{
  		return esamCmd.wRealRxLen;
  	}
	return 0;
}

//广播加密 
uint16 TESAM_BroadCastData(uint8 *pAddr,uint8 *pbyRand,uint32 dwBoradNum,uint8 *pSend,uint16 wDataLen,uint8 *pSecData)
{//800A4808+LC+终端地址+Rand1+AGCTR+Data
TESAM_CMD esamCmd={0};
uint8 Buf[32],wLen=0;

	memcpy(Buf,pAddr,8);
	wLen += 8;
	memcpy(&Buf[wLen],pbyRand,16);
	wLen += 16;

	Buf[wLen++] = HHBYTE(dwBoradNum+1);
	Buf[wLen++] = HLBYTE(dwBoradNum+1);
	Buf[wLen++] = LHBYTE(dwBoradNum+1);
	Buf[wLen++] = LLBYTE(dwBoradNum+1);	

	esamCmd.CMD.Guide =0x55;
	esamCmd.CMD.Cla = 0x80;
	esamCmd.CMD.Ins = 0x0A;
	esamCmd.CMD.P1  = 0x48;
	esamCmd.CMD.P2  = 0x08; 
	esamCmd.CMD.wLen= W68K((uint16)(wDataLen+wLen));
	esamCmd.pTxData= Buf;
	esamCmd.wTxDataLen = wLen;
	//.TraceHex("Buf ",Buf,wLen);
	//.TraceHex("pSend ",pSend,wDataLen);
	esamCmd.pTxData2	= pSend;
	esamCmd.wTxDataLen2 = wDataLen;
	esamCmd.pRxBuff		= pSecData;
	esamCmd.wReqRxLen	= 64;
	if(_ESAM_TxRx(&esamCmd))
  	{
  		return esamCmd.wRealRxLen;
  	}
	return 0;
}
uint16 TESAM_BroadCastMac(uint8 *pAddr,uint8 *pbyRand,uint8 *pSend,uint16 wDataLen,uint8 *pSecData)
{//800E4808+LC+终端地址+Rand1+801E400A+LC1+Rand1+01+Data1
TESAM_CMD esamCmd={0};
uint8 Buf[100],wLen=0;

	esamCmd.wCmdLen = 0;
	memcpy(Buf,pAddr,8);
	wLen += 8;
	memcpy(&Buf[wLen],pbyRand,16);
	wLen += 16;
	Buf[wLen++] = 0x80;
	Buf[wLen++] = 0x1E;
	Buf[wLen++] = 0x40;
	Buf[wLen++] = 0x0A;
	Buf[wLen++] = (wDataLen+16)/256;
	Buf[wLen++] = (wDataLen+16)%256;
	memcpy(&Buf[wLen],pbyRand,16);
	wLen += 16;
	Buf[wLen++] = 1;
	
	esamCmd.CMD.Guide =0x55;
	esamCmd.CMD.Cla = 0x80;
	esamCmd.CMD.Ins = 0x0E;
	esamCmd.CMD.P1  = 0x48;
	esamCmd.CMD.P2  = 0x08; 
	esamCmd.CMD.wLen= W68K((uint16)(wDataLen+wLen));
	esamCmd.pTxData= Buf;
	esamCmd.wTxDataLen = wLen;
	esamCmd.pTxData2	= pSend;
	esamCmd.wTxDataLen2 = wDataLen;
	esamCmd.pRxBuff		= pSecData;
	esamCmd.wReqRxLen	= 4;
	if(_ESAM_TxRx(&esamCmd))
  	{
  		return esamCmd.wRealRxLen;
  	}
	return 0;
}


#define PATH_Manager "/data/app/smiSecurity_c3"
//#define PATH_LICENSE_CHECK "/data/app/smiSecurity_c4"

static int sockManagerfd = -1;
int initSocketfd()
{
#if MOS_LINUX
uint8 i=0;
struct sockaddr_un local;

	for(i=0;i<3;i++)
	{
		if(sockManagerfd<0)
		{
			//.struct timeval tv_out;
			int nBio=1;
			int bReuseAddr = TRUE;
			sockManagerfd = socket(PF_UNIX, SOCK_DGRAM, 0);
			if(sockManagerfd<0)
			{
				Trace("esam sockManagerfd= %d \n",sockManagerfd);
				continue;
			}
			setsockopt(sockManagerfd, SOL_SOCKET, SO_REUSEADDR, (char*)&bReuseAddr, sizeof(int));//ss=0:success;-1:fail
			//非阻塞模式
			ioctl(sockManagerfd,FIONBIO ,(char*)&nBio);			
			//.tv_out.tv_sec	= 5;//等待5秒
			//.tv_out.tv_usec	= 0;
			//.setsockopt(sockManagerfd,SOL_SOCKET,SO_RCVTIMEO,&tv_out, sizeof(tv_out));
			bzero(&local, sizeof(local));
			local.sun_family = AF_UNIX;
			strncpy(local.sun_path, Path_m, sizeof(local.sun_path) - 1);
			//.if (access(Path_m, 0) != -1)
			//.{
			unlink(Path_m);
			//.}
			if(	bind(sockManagerfd, (struct sockaddr *)&local, sizeof(local))<0 )
			{				
				unlink(Path_m);
				close(sockManagerfd);
				Trace("esam bind");	
				sockManagerfd = -1;
				continue;
			}
			if(sockManagerfd >=0 )
				break;
		}
	}
#endif
	return sockManagerfd;
}

int closeSocketfd()
{
#if MOS_LINUX
	unlink(Path_m);
	if(sockManagerfd >=0 )
		close(sockManagerfd);	
	sockManagerfd = -1;
#endif
	return 0;
}

int TESAM_GetAPPInfo(uint8 *appName,uint32 dataLen,uint8 *strObj)
{//05 00 00 06 05 00 00 00 00 10 06 00 73 6d 69 4f 53 00 9c 3f
int nRc = 0;
#if MOS_LINUX
int len = 0;
struct sockaddr_un address;
uint16 proxyLen = 0,i=0;
uint16 dwCrc = 0;
uint8 send_buf[256],rec_Data2[MAX_BUF_NUM];
int sockfd = -1;

	strncpy(Path_m,PATH_Manager,sizeof(Path_m)-1);
	send_buf[proxyLen++] = 0x05;
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0x06;
	for (i=0;i<6;i++)
	{
		send_buf[proxyLen++] = 0;
	}
	i = dataLen+1;
	send_buf[proxyLen++] = i%256;
	send_buf[proxyLen++] = i/256;
	memcpy(&send_buf[proxyLen],appName,dataLen);
	proxyLen += dataLen;
	send_buf[proxyLen++] = 0;
	dwCrc =  fcs16(&send_buf[0],proxyLen);
	send_buf[proxyLen++] = dwCrc%256;
	send_buf[proxyLen++] = dwCrc/256;

	sockfd = initSocketfd();
	if(sockfd<0)
		return nRc;

	bzero(&address, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, PATH_M);
	len = sizeof(address);
	//TraceHex("Tx:",send_buf,proxyLen);
	sendto(sockfd, send_buf,  proxyLen, 0, (struct sockaddr *)&address, len);
	memset(rec_Data2, '\0', MAX_BUF_NUM);
	for(i=0;i<500;i++)
	{//最长等待5秒
		nRc = recvfrom(sockfd, rec_Data2, MAX_BUF_NUM, 0, (struct sockaddr *)&address, (socklen_t*)&len);
		if(nRc>0)
		{
//			TraceHex("RX:",rec_Data2,nRc);
			if(rec_Data2[0] == 5 && rec_Data2[3] == 6)
			{
				uint16 ii = 1+2+MW(rec_Data2[13],rec_Data2[14])+2+64;
				if(ii>=512)
					ii = 512;
				strObj[0] = 0x82;
				strObj[1] = ii/256;
				strObj[2] = ii%256;
				memcpy(&strObj[3],&rec_Data2[12],ii);
				nRc = 3+ii;
			}
			break;
		}
		else
			os_Sleep(10);
	}
	if(i >= 500)
	{
		nRc	= 0;
		closeSocketfd();	
	}	
#endif
	return nRc;
}

int TESAM_GetAPPID(uint8 *strObj)
{//04 00 00 06 05 00 00 00 00 10 00 00 43 d3
int nRc = 0;
#if MOS_LINUX
int len = 0;
struct sockaddr_un address;
uint16 proxyLen = 0,i;
uint16 dwCrc = 0;
uint8 send_buf[128],rec_Data2[512];
int sockManfd = -1;

	strncpy(Path_m,PATH_Manager,sizeof(Path_m)-1);
	send_buf[proxyLen++] = 4;
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0x06;
	send_buf[proxyLen++] = 0x05;
	send_buf[proxyLen++] = 0x00;
	send_buf[proxyLen++] = 0x00;
	send_buf[proxyLen++] = 0x00;
	send_buf[proxyLen++] = 0x00;
	send_buf[proxyLen++] = 0x10;
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0;
	dwCrc =  fcs16(&send_buf[0],proxyLen);
	send_buf[proxyLen++] = dwCrc%256;
	send_buf[proxyLen++] = dwCrc/256;

	sockManfd = initSocketfd();
	if(sockManfd<0)
		return nRc;

	bzero(&address, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, PATH_M);
	len = sizeof(address);
	//TraceHex("Tx:",send_buf,proxyLen);
	sendto(sockManfd, send_buf,  proxyLen, 0, (struct sockaddr *)&address, len);
	memset(rec_Data2, '\0', sizeof(rec_Data2));

	for(i=0;i<500;i++)
	{//最长等待5秒
		nRc = recvfrom(sockManfd, rec_Data2, sizeof(rec_Data2), 0, (struct sockaddr *)&address, (socklen_t*)&len);
		if(nRc>0)
		{
			//.TraceHex("RX:",rec_Data2,nRc);
			if(rec_Data2[0] == 4 && rec_Data2[3] == 6)
			{
				i = MW(rec_Data2[11],rec_Data2[10]);
				if(i>=128)
					continue;
				strObj[0] = i;
				memcpy(&strObj[1],&rec_Data2[12],i);
				nRc = 1+i;
			}
			break;
		}
		else
			os_Sleep(10);
	}
	if(i>=500)
	{
		nRc	= 0;
		closeSocketfd();
	}
#endif
	return nRc;
}

int TESAM_GetAPPVerSion(uint8 *strObj)
{//ff 00 00 06 05 00 00 00 00 10 00 00 89 99
int nRc = 0;
#if MOS_LINUX
int len = 0;
struct sockaddr_un address;
uint16 proxyLen = 0,i;
uint16 dwCrc = 0;
uint8 send_buf[128],rec_Data2[512];
int sockManfd = -1;

	strncpy(Path_m,PATH_Manager,sizeof(Path_m)-1);
	send_buf[proxyLen++] = 0xFF;
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0x06;
	for (i=0;i<6;i++)
	{
		send_buf[proxyLen++] = 0;
	}
	send_buf[proxyLen++] = 0;
	send_buf[proxyLen++] = 0;
	dwCrc =  fcs16(&send_buf[0],proxyLen);
	send_buf[proxyLen++] = dwCrc%256;
	send_buf[proxyLen++] = dwCrc/256;

	sockManfd = initSocketfd();
	if(sockManfd<0)
		return nRc;
	bzero(&address, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, PATH_M);
	len = sizeof(address);
	//TraceHex("Tx:",send_test_buf,proxyLen);
	sendto(sockManfd, send_buf,  proxyLen, 0, (struct sockaddr *)&address, len);
	memset(rec_Data2, '\0', sizeof(rec_Data2));

	for(i=0;i<500;i++)
	{//最长等待5秒
		nRc = recvfrom(sockManfd, rec_Data2, sizeof(rec_Data2), 0, (struct sockaddr *)&address, (socklen_t*)&len);
		if(nRc>0)
		{
			//.TraceHex("RX:",rec_Data2,nRc);
			if(rec_Data2[0] == 0xFF && rec_Data2[3] == 6)
			{
				i = MW(rec_Data2[11],rec_Data2[10]);
				if(i>=128)
					continue;
				strObj[0] = i;
				memcpy(&strObj[1],&rec_Data2[12],i);
				nRc = 1+i;
			}
			break;
		}
		else
			os_Sleep(10);
	}
	if(i >= 500)
	{
		nRc	= 0;
		closeSocketfd();
	}	
#endif
	return nRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : TESAM_CheckAppLicense
//	函数功能 : 跟安全管理APP通讯，判断注册码是否正确
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年4月15日
//	返 回 值 : BOOL
//	参数说明 : char* szAppNo,
//				 char* szAppName,
//				 uint8* licApp,
//				 uint16 wLen
///////////////////////////////////////////////////////////////
//BOOL TESAM_CheckAppLicense(char* szAppNo, char* szAppName, uint8* licApp, uint16 wLen)
//{
//BOOL bRet = FALSE;
//int nRc = 0;
//#if MOS_LINUX
//int len = 0;
//struct sockaddr_un address;
//uint16 proxyLen = 0,i;
//uint16 dwCrc = 0;
//uint16 wPayLen = 2 + 2 + (uint16)strlen(szAppNo) + 2 + (uint16)strlen(szAppName) + 2 + wLen;
//uint8 send_buf[256],rec_Data2[32];
//int sockManfd = -1;
//	
//	memset(Path_m, 0, sizeof(Path_m));
//	strncpy(Path_m,PATH_LICENSE_CHECK,sizeof(Path_m)-1);
//	send_buf[proxyLen++] = 0x06;
//	send_buf[proxyLen++] = 0;
//	send_buf[proxyLen++] = 0;
//	send_buf[proxyLen++] = 0x06;
//	for (i=0;i<6;i++)
//	{
//		send_buf[proxyLen++] = 0;
//	}
//	send_buf[proxyLen++] = LOBYTE(wPayLen);
//	send_buf[proxyLen++] = HIBYTE(wPayLen);
//	if((proxyLen + wPayLen + 2) > sizeof(send_buf))
//		return FALSE;
//	send_buf[proxyLen++] = 0x02;
//	send_buf[proxyLen++] = 0x03;
//	//appno
//	send_buf[proxyLen++] = 0x0a;
//	send_buf[proxyLen++] = (uint8)strlen(szAppNo);
//	memcpy(send_buf + proxyLen, szAppNo, strlen(szAppNo));
//	proxyLen += (uint16)strlen(szAppNo);
//	//appname
//	send_buf[proxyLen++] = 0x0a;
//	send_buf[proxyLen++] = (uint8)strlen(szAppName);
//	memcpy(send_buf + proxyLen, szAppName, strlen(szAppName));
//	proxyLen += (uint16)strlen(szAppName);
//	//license
//	send_buf[proxyLen++] = 0x09;
//	send_buf[proxyLen++] = (uint8)wLen;
//	memcpy(send_buf + proxyLen, licApp, wLen);
//	proxyLen += wLen;
//	
//	dwCrc =  fcs16(&send_buf[0],proxyLen);
//	send_buf[proxyLen++] = dwCrc%256;
//	send_buf[proxyLen++] = dwCrc/256;
//	
//	sockManfd = initSocketfd();
//	if(sockManfd<0)
//		return FALSE;
//	bzero(&address, sizeof(address));
//	address.sun_family = AF_UNIX;
//	strcpy(address.sun_path, PATH_M);
//	len = sizeof(address);
////	TraceHex("Tx:",send_buf,proxyLen);
//	sendto(sockManfd, send_buf,  proxyLen, 0, (struct sockaddr *)&address, len);
//	memset(rec_Data2, '\0', sizeof(rec_Data2));
//	
//	for(i=0;i<500;i++)
//	{//最长等待5秒
//		nRc = recvfrom(sockManfd, rec_Data2, sizeof(rec_Data2), 0, (struct sockaddr *)&address, (socklen_t*)&len);
//		if(nRc >= 15)
//		{
//			TraceHex("RX:",rec_Data2,nRc);
//			if(rec_Data2[0] == 0x06 && rec_Data2[3] == 6)
//			{
//				i = MW(rec_Data2[11],rec_Data2[10]);
//				bRet = (rec_Data2[12] == 0) ? TRUE : FALSE;
//				break;
//			}	
//		}
//		else
//			os_Sleep(10);
//	}
//	if(i >= 500)
//	{
//		bRet = FALSE;
//		closeSocketfd();
//	}	
//#endif
//	return bRet;
//}

#if MOS_MSVC
// struct tag_HW_DEVICE *hal_device_get(const char *device_id)
// {
// 	return NULL;
// }
// int hal_device_release(struct tag_HW_DEVICE* dev)
// {
// 	return NULL;
// }
#endif
