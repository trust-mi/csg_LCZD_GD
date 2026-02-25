#include "weihu.h"
#include "Flat_MZH.h"
#include <stdio.h>
#include "userdb.h"

extern BOOL sys_ReadTermNo(uint32 *pdwAreaCode,uint32 *pdwAddress);
#if(MOS_MSVC || MOS_LINUX)
static void DirFile(void);
static void DelFile(void);
#endif
//用于进程间UDP通讯，后续删除
int g_nUdpPort = -1;
BOOL g_bUdpOpen = FALSE;

static char _szWeihuAppName[32] = { 0 };

BOOL Weihu_SetAppName(char* szAppName)
{
	if(NULL == szAppName)
		return FALSE;
	if((0 == strlen(szAppName)) || (strlen(szAppName) > (sizeof(_szWeihuAppName) - 1)))
		return FALSE;

	strncpy(_szWeihuAppName, szAppName, strlen(szAppName));
	return TRUE;
}

static BOOL WeiHU_Init(HPARA hArg)
{//初始化
TWeiHu *pApp=(TWeiHu *)GethGy();

	if(NULL != pApp)
	{
		memset(pApp,0,sizeof(TWeiHu));
		pApp->pTransBuf = MemAlloc(MAX_WEIHU_BUF_SIZE);
		memset(pApp->pTransBuf, 0, MAX_WEIHU_BUF_SIZE);
	}

	return TRUE;
}

static BOOL WeiHU_GetGyCfg(TGyCfg *pCfg)
{//获得规约配置信息
	if(NULL == pCfg)
		return FALSE;
	pCfg->wTxdIdleTime	= 30;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 3000;	//对方最长等待时间
	pCfg->dwAPPSize		= sizeof(TWeiHu);
	return TRUE;
}

void* WH_RxH(void)
{
TRxFm	*pRxdFm=(TRxFm *)GetRxFm();

	return (void*)&pRxdFm[1];
}

static uint32 WeiHu_SearchOneFrame(HPARA hBuf,uint32 dwLen,BOOL bForce)
{
uint8 *pBuf=(uint8 *)hBuf;
uint16 NeedSumLen;
uint16 FrameLen;
uint32 Rc,dwOffset=0,dwLength=dwLen;
uint8 SumRemote,SumLocal;
uint16 SumOffset;
uint8 *p;
TWeiHu *pWeihu=(TWeiHu *)GethGy();
TRxFm  *pRxdFm=(TRxFm *)pBuf;
TCommIO *pRx=GetRx();

	while(1)
    {
		dwLength	= dwLen-dwOffset;
		if (dwLength < MIN_RXDFM_SIZE)
		{
			if(bForce)
				return FM_ERR | dwLen;
			return FM_LESS | dwOffset;
		}
		//寻找帧头，若不在位置0，则返回下次进来时所要抛弃的值
		Rc=SearchHead2(&pBuf[dwOffset],dwLength,0,SOH1,1,SOH2);
		if(Rc)
		{
			dwOffset	+= Rc;
			continue;
		}
		pRxdFm=(TRxFm *)&pBuf[dwOffset];
		FrameLen	= W68K(pRxdFm->wLen);
		if(FrameLen > (uint16)(pRx->BufSize-9))
		{
			dwOffset++;
			continue;
		}
		if((uint32)FrameLen > dwLength)
		{
			if(!bForce)
				return FM_LESS | dwOffset;
			dwOffset++;
			continue;
		}
		if(FrameLen < MIN_RXDFM_SIZE)
		{
			dwOffset++;
			continue;
		}
		NeedSumLen = FrameLen-1; //FrameLen包括校验码
		SumOffset  = FrameLen-1;

		SumRemote = pBuf[dwOffset+SumOffset];//接收到的ＣＲＣ码
		SumLocal  = CheckSum(&pBuf[dwOffset],NeedSumLen);
		if(SumLocal != SumRemote)
		{
			dwOffset++;
			continue;
		}
		if(pRxdFm->Code & BIT7)
		{
			dwOffset	+= FrameLen;
			continue;
		}
		pWeihu->bWhGangBo	= FALSE;
		//判地址
		if(FrameLen>=17)
		{//可能是新报文
			p=&pBuf[dwOffset + FrameLen - 11];
			if((p[0] == 9) && (p[1] == 0xBE) && ((p[2] & 0xF0)==0xA0))
			{//是新格式报文，需要校验地址码
//				pRxdFm->wLen = W68K((uint16)(W68K(pRxdFm->wLen)-10));
				switch(p[2] & 0x0F)
				{
				case 0: //广播
					pWeihu->bWhGangBo = TRUE;
					break;
				case 1://需要判地址
					//.sys_ReadTermNo(&dwAreaCode,&dwAddr);
					/*if(LOWORD(dwAreaCode) != MW(p[4],p[5]))
					{//地址校验不正确
						return  FM_ERR | dwLen;
					}
					if(LOWORD(dwAddr) != MW(p[6],p[7]))
					{//地址校验不正确
						return  FM_ERR | dwLen;
					}*/
					break;
				case 2://不需要判地址
					break;
				}
			}
		}
		//!!!!确保进入前无其他字符
		if(dwOffset)
			return  FM_ERR | dwOffset;
		return FM_OK | dwLen; //返回本帧总长度
	}
}

void* WH_TxH(uint8 byCode,uint8 byVersion)
{
TCommIO *pTx=GetTx();
TTxFm	*pTxFm=(TTxFm *)pTx->Buf;

	pTx->WritePtr	= 0;
	pTx->ReadPtr	= 0;
	pTxFm->wStartCode = W68K(0xEB90);
	pTxFm->Code		= byCode | 0x80;
	pTxFm->Version=byVersion;
	//保留两个字节的帧长位置
	return &pTxFm[1];
}

static void WH_TxT(uint16 wWptr)
{
TWeiHu *pWeihu=(TWeiHu *)GethGy();
TCommIO *pTx=GetTx();
TTxFm *pTxFm=(TTxFm *)pTx->Buf;
uint8 *pBuf=(uint8 *)pTx->Buf;
uint16 Len;
uint8 bySum;

	if(pWeihu->bWhGangBo)
	{//维护广播命令标志,是广播命令时，禁止应答
		return;
	}
	wWptr+=sizeof(TTxFm);
	Len	= (uint16)wWptr+1;

	//写帧长度
	pTxFm->wLen = W68K(Len);

    //CRC校验
	bySum = CheckSum(pBuf,wWptr);
	pBuf[wWptr++]=bySum;
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= wWptr;
}

void TimeReq_T(void)
{
TTXTM *pT=(TTXTM *)WH_TxH(TIMEREQ,VERSION_01);
TTime  SysTime;


	GetTime(&SysTime);
	pT->wYear = W68K(SysTime.wYear);
	pT->Mon   = SysTime.Mon;
	pT->Day   = SysTime.Day ;
	pT->Hour  = SysTime.Hour ;
	pT->Min   = SysTime.Min ;
	pT->Sec   = SysTime.Sec ;
	pT->wMSec = W68K(SysTime.wMSec);
    WH_TxT(sizeof(TTXTM));
}

static void ResetSystem(void)
{
	if(0 == strlen(_szWeihuAppName))
		return;
	//sysMsg_Reboot(_szWeihuAppName);
}

static void ViewSysInfo()
{
TPDW* pR=(TPDW*)WH_RxH();
uint32 dwReadPtr=DW68K(pR->aV[0]);
uint8* pT=(uint8*)WH_TxH(SYS_INFO,VERSION_01);
uint16 wLen = ReadLogInfo(dwReadPtr,pT);

	WH_TxT(wLen);
}

static void TimeSet(void)
{
TRXTM *pR=(TRXTM *)WH_RxH();
uint8 *pT=WH_TxH(TIMESET,VERSION_01);
TTime SysTime;

	SysTime.wYear = W68K(pR->wYear);
	SysTime.Mon =pR->Mon;
	SysTime.Day = pR->Day;
	SysTime.Hour =pR->Hour;
	SysTime.Min =pR->Min;
	SysTime.Sec =pR->Sec;
	SysTime.wMSec = W68K(pR->wMSec);
	if(SetTime(&SysTime))
		*pT=TRUE;
	else
		*pT=FALSE;
	WH_TxT(1);
}

static void Tx_UnKnow(void)
{
	WH_TxH(WH_UNKNOW,VERSION_01);
	WH_TxT(0);
}

static void WatchOn(void)
{
TRXWATCH *pR=(TRXWATCH *)WH_RxH();
uint32 dwPortID,dwTmp,dwID=GetPortID();
uint8 byFlag = 0;
uint8* pBuf = NULL;

	//取出端口ID号
	dwTmp = DW68K(pR->dwPortID);
	if(HHBYTE(dwTmp) != 0x0D)
	{//老的监视报文
		switch(HHBYTE(dwTmp))
		{
		case 1: //串口
			dwPortID	= (uint32)MDW2(PORT_SERIAL,0);
			dwPortID	|= HLBYTE(dwTmp);
			break;
		case 2: //网络
			dwPortID	= (uint32)MDW2(PORT_ETNERNETA,0);
			dwPortID	|= LHBYTE(dwTmp);
			dwPortID	+= (HLBYTE(dwTmp)<<16);
			break;
		default:
			dwPortID	= dwTmp;
			break;
		}
	}
	else
		dwPortID	= dwTmp;
	if(dwPortID != dwID)
	{//不能监视自己的端口
		//取出监视标志
		byFlag = pR->Ctrl;
		SetWatch(dwPortID,byFlag);
	}
    pBuf = WH_TxH(ON_WATCH,VERSION_01);
	pBuf[0] = byFlag;
	WH_TxT(1);
}

static void WatchOff(void)
{
	WH_TxH(OFF_WATCH,VERSION_01);
	CancelWatch();
	WH_TxT(0);
}

static void ReadWatchData(void)
{
uint8 *pBuf=(uint8*)WH_TxH(GET_WATCHDATA,VERSION_01);
uint16 wWptr= (uint16)ReadWatch(pBuf,512);

	WH_TxT(wWptr);
}

#if(MOS_LINUX || MOS_MSVC)

static void DirFile(void)
{
char DirName[128] = { 0 };
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint8 *pData=(uint8*)&pRxdFm[1];
uint8 *pBuf = NULL;
DIR* pDir = NULL;
struct dirent* pFile = NULL;
uint8 pTmp[512] = {0};
uint8 count = 0;
uint16 wLen = 1;

	//读目录序号
	if(pData[0] == 0)
		return;
	pData ++;
	strncpy(DirName, (char*)pData, sizeof(DirName) - 1);

	pBuf = (uint8*)WH_TxH(FILE_DIR,VERSION_01);
	pDir = opendir(DirName);
	if(NULL == pDir)
	{
		WH_TxT(0);
		return;
	}

	pFile = readdir(pDir);
	while(NULL != pFile)
	{
		if(0 == strcmp(pFile->d_name, ".") || 0 == strcmp(pFile->d_name, ".."))
		{
			pFile = readdir(pDir);
			continue;
		}
		if((wLen + strlen(pFile->d_name)) > sizeof(pTmp))
			break;
		if(0x04 == pFile->d_type)	//文件夹
			pTmp[wLen++] = (uint8)(strlen(pFile->d_name)) + 0x80;
		else
			pTmp[wLen++] = (uint8)(strlen(pFile->d_name));
		memcpy(pTmp + wLen, pFile->d_name, strlen(pFile->d_name));
		wLen += (uint16)strlen(pFile->d_name);
		pFile = readdir(pDir);
		count++;
	}

	pTmp[0] = count;

	memcpy(pBuf, pTmp, wLen);
	WH_TxT(wLen);
}

static void DelFile(void)
{
/*	uint8 *pRc=(uint8 *)WH_TxH(FILE_DEL,VERSION_01);
	TRxFm *pRxdFm=(TRxFm *)GetRxFm();

	char DirName[80]=DATA_PATH;
	uint16 wLen,FrameLen,i,j;
	uint8 ErrorFlag;

	uint8 *pData=(uint8*)&pRxdFm[1];

	FrameLen=W68K(pRxdFm->wLen);
	wLen = FrameLen-7;
	if(wLen>=50)
		return;
	j	= strlen(DirName);
	for(i=0;i<wLen;i++)
	{
		if(pData[i] == '\\')
			pData[i]	= '/';
		DirName[i+j] = pData[i];
	}
	DirName[i+j] = 0;
	ErrorFlag = (uint8)FileDelete(DirName);
	*pRc = ErrorFlag;
	WH_TxT(1);*/
}
#endif

void FileUploadRead(void)
{
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint8 *pBuf = NULL;
uint8 *pData=(uint8*)&pRxdFm[1];
uint8 pTmp[512 + 64 + 8] = {0};
uint16 FrameLen = W68K(pRxdFm->wLen) - 7;
uint8 name_len = 0;
uint16  nIndex = 0;
int offset = 0;
TWeiHu *pApp=(TWeiHu *)GethGy();

	if((0 == FrameLen) || (NULL == pApp))
		return;
	name_len = pData[nIndex++];
	if(0 == name_len)
		return;
	if(name_len >= (sizeof(pApp->szFileName) - 1))
		name_len = sizeof(pApp->szFileName) - 1;
	if((uint16)(nIndex + name_len) > FrameLen)
		return;
	nIndex += name_len;
	if((nIndex + 4) > FrameLen)
		return;
	pBuf = (uint8*)WH_TxH(FILE_READ,VERSION_01);
	if(NULL == pBuf)
		return;
	if((NULL == pApp->pFileHandle) || (strncmp(pApp->szFileName, (char*)(pData + 1), name_len)))
	{
		memset(pBuf, 0, 1);
		WH_TxT(1);
		return;
	}
	get_double_long_unsigned_buffer(pData + nIndex, (uint32*)&offset);
	nIndex = 0;
	//写文件名
	pTmp[nIndex++] = name_len;
	memcpy(pTmp + nIndex, pApp->szFileName, name_len);
	nIndex += name_len;
	//文件总大小
	nIndex += (uint16)set_double_long_unsigned_buffer(pTmp + nIndex, (uint32)pApp->nFileSize);
	//当前偏移量
	nIndex += (uint16)set_double_long_unsigned_buffer(pTmp + nIndex, (uint32)offset);
	fseek(pApp->pFileHandle, offset, SEEK_SET);
	nIndex += (uint16)fread(pTmp + nIndex, 1, sizeof(pTmp) - nIndex, pApp->pFileHandle);
	memcpy(pBuf, pTmp, nIndex);
	WH_TxT(nIndex);
}

void FileUploadHead(void)
{
TRxFm* pRxdFm = (TRxFm*)GetRxFm();
uint8* pData = (uint8*)&pRxdFm[1];
uint8 *pBuf = NULL;
uint16 FrameLen = W68K(pRxdFm->wLen) - 7;
uint8 name_len = 0;
uint16 index = 0;
char pTmp[256] = { 0 };
TWeiHu *pApp=(TWeiHu *)GethGy();

	if((FrameLen == 0) || (NULL == pApp))
		return;
	//读取文件名
	name_len = pData[index++];
	if(name_len == 0)
		return;
	if(name_len > (sizeof(pApp->szFileName) - 1))
		name_len = sizeof(pApp->szFileName) - 1;
	if((uint16)(index + name_len) > FrameLen)
		return;
	if(pApp->pFileHandle != NULL)
	{
		fclose(pApp->pFileHandle);
		pApp->pFileHandle = NULL;
	}
	memset(pApp->szFileName, 0, sizeof(pApp->szFileName));
	strncpy(pApp->szFileName, (char*)pData + index, name_len);
	pApp->pFileHandle = fopen(pApp->szFileName, "r");
	pBuf = (uint8*)WH_TxH(FILE_UPLOAD_HEAD,VERSION_01);
	if(NULL == pBuf)
		return;
	if(NULL == pApp->pFileHandle)
	{
		memset(pBuf, 0, 1);
		WH_TxT(1);
		return;
	}
	index = 0;
	pTmp[index++] = (char)name_len;
	memcpy(pTmp + index, pApp->szFileName, name_len);
	index += name_len;
	fseek(pApp->pFileHandle, 0, SEEK_END);
	pApp->nFileSize = ftell(pApp->pFileHandle);
	index += (uint16)set_double_long_unsigned_buffer((uint8*)pTmp + index, (uint32)pApp->nFileSize);
	memcpy(pBuf, pTmp, index);
	WH_TxT(index);
}

void FileUploadTail(void)
{
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint8 *pBuf = NULL;
uint8 *pData=(uint8*)&pRxdFm[1];
uint8 pTmp[256] = {0};
uint16 FrameLen = W68K(pRxdFm->wLen) - 7;
uint8 name_len = 0;
uint16 index = 0;
int size = 0;
uint16 crc = 0;
uint16 file_crc = 0;
uint8 file_data[1024] = { 0 };
uint16 read_count;
TWeiHu *pApp=(TWeiHu *)GethGy();

	if((0 == FrameLen) || (NULL == pApp))
		return;
	name_len = pData[index++];
	if(0 == name_len)
		return;
	if(name_len >= (sizeof(pApp->szFileName) - 1))
		name_len = sizeof(pApp->szFileName) - 1;
	if((uint16)(index + name_len) > FrameLen)
		return;
	index += name_len;
	if((index + 6) > FrameLen)
		return;
	pBuf = (uint8*)WH_TxH(FILE_UPLOAD_TAIL,VERSION_01);
	if(NULL == pBuf)
		return;
	if((NULL == pApp->pFileHandle) || (strncmp(pApp->szFileName, (char*)(pData + 1), name_len)))
	{
		memset(pBuf, 0, 1);
		WH_TxT(1);
		return;
	}
	index += (uint16)get_double_long_unsigned_buffer(pData + index, (uint32*)&size);	//读取文件大小
	index += (uint16)get_long_unsigned_buffer(pData + index, (uint16*)&crc);	//读取校验
	//准备回复
	index = 0;
	//写文件名
	pTmp[index++] = name_len;
	memcpy(pTmp + index, pApp->szFileName, name_len);
	index += name_len;
	//判断文件大小
	if(size != pApp->nFileSize)
	{
		pTmp[index++] = 1;	//错误
		memcpy(pBuf, pTmp, index);
		WH_TxT(index);
		return;
	}
	//判断校验码
	fseek(pApp->pFileHandle, 0, SEEK_SET);
	read_count = (uint16)fread(file_data, 1, sizeof(file_data), pApp->pFileHandle);
	while(read_count == sizeof(file_data))
	{
		file_crc = CRC16_1021(file_crc, file_data, read_count);
		read_count = (uint16)fread(file_data, 1, sizeof(file_data), pApp->pFileHandle);
	}
	if(read_count > 0)
	{
		file_crc = CRC16_1021(file_crc, file_data, read_count);
	}
	if(NULL != pApp->pFileHandle)
	{
		fclose(pApp->pFileHandle);
		pApp->pFileHandle = NULL;
	}
	if(crc == file_crc)
		pTmp[index++] = 0x00;
	else
		pTmp[index++] = 0x01;

	memcpy(pBuf, pTmp, index);
	WH_TxT(index);
}

void WriteDownloadFile(void)
{
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint8 *pBuf = NULL;
uint8 *pData=(uint8*)&pRxdFm[1];
uint16 FrameLen = W68K(pRxdFm->wLen) - 7;
uint8 name_len = 0;
uint16 index = 0;
int offset = 0;
uint16 write_count = 0;
uint32 write_total = 0;
TWeiHu *pApp=(TWeiHu *)GethGy();

	if((0 == FrameLen) || (NULL == pApp))
		return;
	name_len = pData[index++];
	if(0 == name_len)
		return;
	if(name_len >= (sizeof(pApp->szFileName) - 1))
		name_len = sizeof(pApp->szFileName) - 1;
	if((uint16)(index + name_len) > FrameLen)
		return;
	index += name_len;
	pBuf = (uint8*)WH_TxH(FILE_WRITE,VERSION_01);
	if(NULL == pBuf)
		return;
	if((NULL == pApp->pFileHandle) || (strncmp(pApp->szFileName, (char*)(pData + 1), name_len)))
	{
		memset(pBuf, 0, 1);
		WH_TxT(1);
		return;
	}
	//获取偏移位置
	if((index + 4) > FrameLen)
		return;
	index += (uint16)get_double_long_unsigned_buffer(pData + index, (uint32*)&offset);
	//下装文件写入内容
	if(index > FrameLen)
		return;
	write_count = FrameLen - index;
	write_total = (uint32)offset;
	if(0 == fseek(pApp->pFileHandle, offset, SEEK_SET))
		if(write_count == (uint16)fwrite(pData + index, 1, write_count, pApp->pFileHandle))
			write_total = (uint32)(offset + write_count);
	//准备回复
	memcpy(pBuf, pData, 1 + name_len);
	//已接收长度
	set_double_long_unsigned_buffer(pBuf + 1 + name_len, write_total);
	WH_TxT(1 + name_len + sizeof(write_total));
}

void WriteFileHead(void)
{
TRxFm* pRxdFm = (TRxFm*)GetRxFm();
uint8* pData = (uint8*)&pRxdFm[1];
uint8 *pBuf = NULL;
uint16 FrameLen = W68K(pRxdFm->wLen) - 7;
uint8 name_len = 0;
uint16 index = 0;
TWeiHu *pApp=(TWeiHu *)GethGy();

	if((0 == FrameLen) || (NULL == pApp))
		return;
	name_len = pData[index++];
	if(0 == name_len)
		return;
	if(name_len > (sizeof(pApp->szFileName) - 1))
		name_len = sizeof(pApp->szFileName) - 1;
	if((uint16)(index + name_len) > FrameLen)
		return;
	//打开下装文件，准备写入
	if(pApp->pFileHandle != NULL)
	{
		fclose(pApp->pFileHandle);
		pApp->pFileHandle = NULL;
	}
	memset(pApp->szFileName, 0, sizeof(pApp->szFileName));
	strncpy(pApp->szFileName, (char*)pData + index, name_len);
	index += name_len;
	pApp->pFileHandle = fopen(pApp->szFileName, "w+");
	pBuf = (uint8*)WH_TxH(FILE_WRITE_HEAD,VERSION_01);
	if(NULL == pBuf)
		return;
	if(NULL == pApp->pFileHandle)
	{
		memset(pBuf, 0, 1);
		WH_TxT(1);
		return;
	}
	//获取文件大小
	pApp->nFileSize = 0;
	if((index + sizeof(pApp->nFileSize)) > FrameLen)
		return;
	index += (uint16)get_double_long_unsigned_buffer(pData + index, (uint32*)&pApp->nFileSize);
	//准备回复
	memcpy(pBuf, pData, name_len + 1);
	memset(pBuf + name_len + 1, 0, 4);
	WH_TxT(1 + name_len + 4);
}

void WriteFileTail(void)
{
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint8 *pBuf = NULL;
uint8 *pData=(uint8*)&pRxdFm[1];
uint8 pTmp[256] = {0};
uint16 FrameLen = W68K(pRxdFm->wLen) - 7;
uint8 name_len = 0;
uint16 index = 0;
int size = 0;
uint16 crc = 0;
uint16 file_crc = 0;
uint8 file_data[1024] = { 0 };
uint16 read_count;
TWeiHu *pApp=(TWeiHu *)GethGy();

	if((0 == FrameLen) || (NULL == pApp))
		return;
	name_len = pData[index++];
	if(0 == name_len)
		return;
	if(name_len >= (sizeof(pApp->szFileName) - 1))
		name_len = sizeof(pApp->szFileName) - 1;
	if((uint16)(index + name_len) > FrameLen)
		return;
	index += name_len;
	if((index + 6) > FrameLen)
		return;
	pBuf = (uint8*)WH_TxH(FILE_WRITE_TAIL,VERSION_01);
	if(NULL == pBuf)
		return;
	if((NULL == pApp->pFileHandle) || (strncmp(pApp->szFileName, (char*)(pData + 1), name_len)))
	{
		memset(pBuf, 0, 1);
		WH_TxT(1);
		return;
	}
	index += (uint16)get_double_long_unsigned_buffer(pData + index, (uint32*)&size);	//读取文件大小
	index += (uint16)get_long_unsigned_buffer(pData + index, (uint16*)&crc);	//读取校验
	//准备回复
	index = 0;
	//写文件名
	pTmp[index++] = name_len;
	memcpy(pTmp + index, pApp->szFileName, name_len);
	index += name_len;
	//判断文件大小
	if(size != pApp->nFileSize)
	{
		pTmp[index++] = 1;	//错误
		memcpy(pBuf, pTmp, index);
		WH_TxT(index);
		return;
	}
	//判断校验码
	fseek(pApp->pFileHandle, 0, SEEK_SET);
	read_count = (uint16)fread(file_data, 1, sizeof(file_data), pApp->pFileHandle);
	while(read_count == sizeof(file_data))
	{
		file_crc = CRC16_1021(file_crc, file_data, read_count);
		read_count = (uint16)fread(file_data, 1, sizeof(file_data), pApp->pFileHandle);
	}
	if(read_count > 0)
	{
		file_crc = CRC16_1021(file_crc, file_data, read_count);
	}
	if(NULL != pApp->pFileHandle)
	{
		fclose(pApp->pFileHandle);
		pApp->pFileHandle = NULL;
	}
	if(crc == file_crc)
		pTmp[index++] = 0x00;
	else
		pTmp[index++] = 0x01;

	memcpy(pBuf, pTmp, index);
	WH_TxT(index);

}

void ReadSystemVersion(void)
{
uint8 *pBuf = NULL;
uint8 pTmp[512] = {0};
uint32 nTmpLen = sizeof(pTmp);
char* pAppName = (char*)WH_RxH();
BOOL bRet = FALSE;//sysMsg_appIsRegister(_szWeihuAppName, pAppName,pTmp, (int*)(&nTmpLen));
uint32 i = 0;
#if(VER_2022)
uint32 nVersionLength = 7;		//发布日期总长为7
uint32 nStrLen = 0;
#else
uint32 nVersionLength = 11;		//版本信息和发布日期总长为11
#endif
uint32 nTmp;

	if(!bRet) {
		return;
	}
	//解析报文
	//跳过visible-string类型的组件名称
	nTmp = pTmp[i++];
	if(nTmpLen <= (i + nTmp))
		return;
	i += nTmp;
	//跳过订阅事件数组
	nTmp = pTmp[i++];
	if(nTmpLen <= (i + nTmp * 4))
		return;
	i += nTmp * 4;
#if(VER_2022)
	nStrLen = get_length_buffer(pTmp + i, &nTmp);
	if((i + nStrLen + nTmp + nVersionLength) >= nTmpLen)
		return;
	nVersionLength += nStrLen + nTmp;
#else
	//判断是否有版本信息和发布日期的报文内容,
	if((i + nVersionLength) >= nTmpLen)
		return;
#endif

	pBuf = (uint8*)WH_TxH(READ_SYSTEM,VERSION_01);
	memcpy(pBuf, (pTmp + i), nVersionLength);
	WH_TxT((uint16)nVersionLength);
}

void ReadContainerInfo()
{
uint8 *pBuf = NULL;
uint8 pTmp[2048] = {0};
uint8 pRet[512] = { 0 };
int nTmpLen = sizeof(pTmp);
BOOL bRet;
int i = 0 ,j = 0;
int nCount;
int nTmp = 0;
int nDataLen = 0;
uint32 nStrLength = 0;
uint32 dwPortID = GetPortID();

	//if(HIWORD(dwPortID) == PORT_SERIAL)
	//	bRet = sysMsg_GetContainerInfo("puAmr", "OS-system",pTmp, &nTmpLen);
	//else
	//	bRet = sysMsg_GetContainerInfo("acMeter", "smiOS",pTmp, &nTmpLen);
	if(!bRet || nTmpLen < 1)
		goto RETCODE;
	pRet[nDataLen++] = pTmp[nTmp];
	nCount = (int)(pTmp[nTmp++]);
	for(i = 0 ; i < nCount ; i++) {
		if((nTmp + 2) > nTmpLen)
			break;
		nTmp++;	//跳过容器ID
		//获取容器名称
		nStrLength += gdw698Buf_Num(pTmp + nTmp, &nStrLength, TD12);
		if((nTmp + (int)nStrLength) > nTmpLen)
			break;
		memcpy(pRet + nDataLen, pTmp + nTmp, nStrLength);
		nDataLen += (int)nStrLength;
		nTmp += (int)nStrLength;
		//跳过内容
		nStrLength += gdw698Buf_Num(pTmp + nTmp, &nStrLength, TD12);
		if((nTmp + (int)nStrLength) > nTmpLen)
			break;
		nTmp += (int)nStrLength;
		if(nTmpLen < (nTmp + 1))
			break;
		nTmp++;
		//跳过visible-string
		for(j = 0 ; j < 5 ; j++) {
			nStrLength += gdw698Buf_Num(pTmp + nTmp, &nStrLength, TD12);
			if((nTmp + (int)nStrLength) > nTmpLen)
				break;
			nTmp += (int)nStrLength;
		}
		if(j < 5)
			break;
		//跳过3个long-unsigned
		if((nTmp + 2 * 3) > nTmpLen)
			break;
		nTmp += 2 * 3;
		//获取容器IP
		nStrLength += gdw698Buf_Num(pTmp + nTmp, &nStrLength, TD12);
		if((nTmp + (int)nStrLength) > nTmpLen)
			break;
		memcpy(pRet + nDataLen, pTmp + nTmp, nStrLength);
		nDataLen += (int)nStrLength;
		nTmp += (int)nStrLength;
		//跳过镜像名称
		nStrLength += gdw698Buf_Num(pTmp + nTmp, &nStrLength, TD12);
		if((nTmp + (int)nStrLength) > nTmpLen)
			break;
		nTmp += (int)nStrLength;
		//跳过容器创建时间、启动时间、运行时间
		if((nTmp + 7 + 7 + 4) > nTmpLen)
			break;
		nTmp += 7 + 7 + 4;
	}
	//回复
RETCODE:
	pBuf = (uint8*)WH_TxH(READ_CONTAINER,VERSION_01);
	memcpy(pBuf, pRet,  (uint32)nDataLen);
	WH_TxT((uint16)nDataLen);
}

void WatchDebug(void)
{
uint8 *pBuf=(uint8*)WH_RxH();
uint32 dwPortID, dwID=GetPortID();
uint8 byFlag = 0x04;
int count,i, offset = 0;
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint16 wLen = W68K(pRxdFm->wLen) - 7;

	if(wLen <= 0)
		return;
	//获取监视端口数量
	count = (int)pBuf[offset++];
	if((uint16)(1 + 4 * count + 1) > wLen)
	{
		byFlag = 0x00;
		goto RetCode;
	}

	for(i = 0 ; i < count; i++)
	{
		gdw698Buf_double_long_unsigned(pBuf + offset, &dwPortID, TD12);
		offset += 4;
//		dwPortID = DW68K(dwPortID);
		Trace("watch port : %x", dwPortID);
		if(dwPortID != dwID)
		{//不能监视自己的端口
			//取出监视标志
			byFlag = 0x04;
			SetWatch(dwPortID,byFlag);
		}
	}
RetCode:
    pBuf = WH_TxH(SET_WATCH_DEBUG,VERSION_01);
	pBuf[0] = byFlag;
	WH_TxT(1);
}

static BOOL Config_Write(uint8 byCode,uint16 wLen)
{
uint8 *pBuf=(uint8 *)WH_RxH();
TUsrCfg_6203 cfg={0};

	if(byCode == USER_CONFIG_W)
	{//用户配置-41()
	//	memcpy(&cfg,pBuf,sizeof(TUsrCfg_6203));
		cfg.byUsrType = pBuf[0];//暂时只写第一个用户类型
	//	DB_Write_Normal(0,0xDFDF6203,&cfg,sizeof(cfg));		
	}
	return TRUE;
}

static void Config_Read(uint8 byCode)
{
uint8 *pBuf=(uint8 *)WH_TxH(byCode,VERSION_01);
TUsrCfg_6203 cfg={0};
uint8 byLen=0;

	if(byCode == USER_CONFIG_R)
	{//用户配置
		memset(&cfg,0,sizeof(TUsrCfg_6203));
	//	DB_Read_Normal(0,0xDFDF6203,&cfg,sizeof(cfg));
		pBuf[byLen++] = cfg.byUsrType;
		memset(&pBuf[byLen],0,40);
	//	memcpy(pBuf,&cfg,sizeof(cfg));
	//	byLen	+= sizeof(cfg);
		byLen +=40;
	}
	if(byLen == 0)
	{
		WH_TxH(WH_UNKNOW,VERSION_01);
		WH_TxT(0);
		return;
	}
	else
	{
		pBuf[byLen++] = 0xDF;
		pBuf[byLen++] = 0x62;
		pBuf[byLen++] = 0x03;
	}
	WH_TxH(byCode,VERSION_01);
	WH_TxT(byLen);
}

void ExecWeihuCommand()
{
uint8 *pBuf=(uint8*)WH_RxH();
char szCommand[256] = {0};
uint8 byRet= 0x00;
uint32 nLen = 0;
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint16 wLen = W68K(pRxdFm->wLen) - 7, wOffset = 0;

	if(wLen == 0)
		return;
	wOffset += gdw698Buf_Num(pBuf + wOffset, &nLen, TD12);
	if( (nLen > 0) && ((wOffset + (uint16)nLen) <= wLen) )
	{
		if(nLen > (sizeof(szCommand) - 1))
			memcpy(szCommand, pBuf + wOffset, sizeof(szCommand) - 1);
		else 
			memcpy(szCommand, pBuf + wOffset, nLen);

		if(0 == system(szCommand))
			byRet = 1;
	}
	
	pBuf = WH_TxH(EXEC_COMMAND,VERSION_01);
	pBuf[0] = byRet;
	WH_TxT(1);
}

void Weihu_Transmit()
{
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint8* pBuf = (uint8*)WH_RxH();
uint16 wLen = W68K(pRxdFm->wLen) - 7;	//数据域长度
uint16 wWptr = 0;
char szAppName[128] = { 0 };
uint32 dwTmp = 0, dwIndex = 0;
uint8 byCode = 0;
TWeiHu *pApp=(TWeiHu *)GethGy();

	if((NULL == pApp) || (NULL == pApp->pTransBuf))
		return;
	//转发的数据域格式为：对方app名+实际功能码+转发数据域(格式等同于实际功能码对应的数据域)
	dwIndex = get_length_buffer(pBuf, &dwTmp);
	if(((uint16)(dwIndex + dwTmp + 1) > wLen) || (dwTmp >= sizeof(szAppName)))
		goto RETCODE;
	strncpy(szAppName, (char*)(pBuf + dwIndex), dwTmp);
	dwIndex += dwTmp;
	byCode = pBuf[dwIndex++];

	switch(byCode)
	{
	case WH_UNKNOW:
		if(0 == strlen(_szWeihuAppName))
			return;
		//if(!sysMsg_appIsRegister(_szWeihuAppName, szAppName, NULL, NULL))
		//	return;
		break;
	case SYS_INFO:
		if((uint16)(dwIndex + 4) > wLen)
			goto RETCODE;
		get_double_long_unsigned_buffer(pBuf + dwIndex, &dwTmp);
		wWptr = MAX_WEIHU_BUF_SIZE;
		if(!weihuReadTrace(szAppName, dwTmp, pApp->pTransBuf, &wWptr))
			wWptr = 0;
		break;
	case ON_WATCH:
		if((uint16)(dwIndex + 4 + 4 + 2 + 1) > wLen)
			goto RETCODE;
		dwIndex += get_double_long_unsigned_buffer(pBuf + dwIndex, &dwTmp);
		if(weihuOpenWatch(szAppName, &dwTmp, 1, pBuf[dwIndex + 4 + 2]))
			pApp->pTransBuf[0] = pBuf[dwIndex + 4 + 2];
		else
			pApp->pTransBuf[0] = 0x00;
		wWptr = 1;
		break;
	case OFF_WATCH:
		weihuCloseWatch(szAppName);
		return;
	case GET_WATCHDATA:
		wWptr = MAX_WEIHU_BUF_SIZE;
		if(!weihuReadWatch(szAppName, pApp->pTransBuf, &wWptr))
			wWptr = 0;	
		break;
	case READ_SYSTEM:
		break;
	case SET_WATCH_DEBUG:
		if((uint16)(dwIndex + 6) > wLen)
			goto RETCODE;
		{
			uint8 i = 0, count = pBuf[dwIndex++];
			uint32* pPort = NULL;
			if((uint16)(dwIndex + 4 * count + 1)  > wLen)
				break;
			pPort = MemAlloc(4 *count);
			for(i = 0; i < count; i++)
				dwIndex += get_double_long_unsigned_buffer(pBuf + dwIndex, pPort + i);

			if(weihuOpenWatch(szAppName, pPort, count, pBuf[dwIndex]))
				pApp->pTransBuf[0] = 0x04;
			else
				pApp->pTransBuf[0] = 0x00;
			wWptr = 1;

			MemFree(pPort);
		}
		break;
	}
	

RETCODE:
	pBuf = WH_TxH(byCode, VERSION_01);
	if(wWptr > 0)
		memcpy(pBuf, pApp->pTransBuf, wWptr);
	WH_TxT(wWptr);
}

static void WeiHu_RxMonitor(void)
{
TWeiHu *p=(TWeiHu *)GethGy();
TRxFm *pRxdFm=(TRxFm *)GetRxFm();
uint8  byCode=pRxdFm->Code;

	p->FunCode = byCode;
	if(WEIHU_TRANS == p->FunCode)
	{//需要转发给其他程序
		Weihu_Transmit();
		return;
	}
	switch(byCode)
	{
	case SYS_RESET:		ResetSystem();  break;//系统复位
	case SYS_INFO:		ViewSysInfo();  break;//查看系统运行信息
	case TIMEREQ:		TimeReq_T();	break;//察看实时时钟(ok)
	case TIMESET:		TimeSet();		break;//对钟(ok)
	case FILE_WRITE:	WriteDownloadFile();	break;//不带地址信息的文件下装
//.	case FILE_WRITE2:	//带地址信息的文件下装
//.		WriteFile(byCode);
//.		break;//文件下装
	case FILE_WRITE_HEAD:	WriteFileHead();	break; //文件下装
	case FILE_WRITE_TAIL:	WriteFileTail();	break;//文件下装
	case FILE_READ:		FileUploadRead();		break;	//文件上装
	case FILE_UPLOAD_HEAD:	FileUploadHead();	break;	//文件上装头
	case FILE_UPLOAD_TAIL:	FileUploadTail();	break;	//文件上装尾
#if(MOS_LINUX||MOS_MSVC)
	case FILE_DIR		: DirFile();		break;//目录列表
	case FILE_DEL		: DelFile();		break;//删除文件
#endif
	case ON_WATCH		: WatchOn();		return;//打开报文监视
	case OFF_WATCH		: WatchOff();		return;//关闭报文监视
	case GET_WATCHDATA	: ReadWatchData();	return;//读监视数据
	case READ_SYSTEM	: ReadSystemVersion();	return;	//读取版本信息
	case READ_CONTAINER	: ReadContainerInfo();	return;	//读取容器信息
	case SET_WATCH_DEBUG: WatchDebug();		return;		//调试模式监视
	case USER_CONFIG_W	:								//用户配置
		if(!Config_Write(USER_CONFIG_W,(W68K(pRxdFm->wLen)-6)))
		{//失败
			WH_TxH(WH_UNKNOW,VERSION_01);
			WH_TxT(0);
		}
		else
		{//成功
			WH_TxH(byCode,VERSION_01);
			WH_TxT(0);
		}
		break;
	case USER_CONFIG_R	:							//用户配置
		Config_Read(USER_CONFIG_R);
		break;
	case EXEC_COMMAND	: ExecWeihuCommand();	break;
	default				: Tx_UnKnow();		break;	//暂时用于连接请求
	}
}

void SetUdpPort(int nPortID)
{
	if(nPortID >= 0) {
		g_nUdpPort = nPortID;
	}
}

void gy_SWeiHu(HPARA hPara)
{
TSGyInfo *pGyInfo=(TSGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)WeiHU_GetGyCfg;
	pGyInfo->fInit		= (FB_H)WeiHU_Init;
	pGyInfo->fRxMonitor	= (FV_V)WeiHu_RxMonitor;
	//不赋值，程序崩溃
	pGyInfo->fTxMonitor = NULL;
	pGyInfo->fSearchOneFrame = (FD_HDB)WeiHu_SearchOneFrame;
	//仅在Tcp与PC端进行维护规约通讯时使用
//	pGyInfo->fTimeOut = (FV_V)OnTimeOut;
}
