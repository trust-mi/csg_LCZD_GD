///////////////////////////////////////////////////////////////
//	文 件 名 :CSG2019AFN0F.c
//	文件功能 :
//	作    者 :jjy
//	创建时间 :2015.3.16
//	项目名称 :
//	操作系统 :Linux
//	备    注 :CSPG代表南方电网(China Southern Power Grid )，P代表规约。
//	历史记录 :
///////////////////////////////////////////////////////////////
#include <stdio.h>
#include <stdlib.h>
#include "CSG2019.h"
#include "Sdnlink.h"
#include "Sappmanager.h"
#include "Smapmanager.h"
#include "module.h"
#include "usrdos.h"
static TWaveFileInfo tWaveFileInfo;
const char szUpDateFileName[] = FILE_UPDATE".gz";

void StartRouterUpDate(const char* szFile,uint8 fileattr)
{//fileattr 1:集中器本地通讯模块 2:从节点模块
	DNC_FILEUPDATE_T ft;
	if(NULL == szFile)
		return;
	app_Trace("update cco file %s attr %d",szFile,fileattr);
	ft.attr = fileattr;
	ft.id   = 1;
	memset(ft.desAddr,0x99,sizeof(ft.desAddr));
	ft.timeout = 60;
	strcpy(ft.szpath,szFile);
	clldnlink_FileUpdate(&ft,NULL,0);
}

void StartAppUpDate(const char* szFile)
{
	Trace("sent mqtt to appman, start install app %s",szFile);
	if(!appman_verifyFile(NULL,szFile))
		Trace("verifyFile error ---------");
}

//升级模组
static void StartModuleUpdate(uint16 type,char *fileName,char *fullName,char *baseName)
{
	MAP_ACTFILE_T mapInfo;
	char cmd[128];
	uint8 i,fun=0;

	if(type == FILE_RS485_UPDATE)
		fun = MODULE_TYPE_RS485;
	else if(type == FILE_YX_UPDATE)
		fun = MODULE_TYPE_YX;
	else if(type == FILE_CTRL_UPDATE)
		fun = MODULE_TYPE_CTRL;
	else if(type == FILE_FZ_UPDATE)
		fun = MODULE_TYPE_FZ;
	else if(type == FILE_MBUS_UPDATE)
		fun = MODULE_TYPE_MBUS;
	else
		return;
	memset(&mapInfo,0,sizeof(mapInfo));
	snprintf(mapInfo.szpath,sizeof(mapInfo.szpath),"/tmp/%s",fileName);
	snprintf(cmd,sizeof(cmd),"mv %s %s",fullName,mapInfo.szpath);
	system(cmd);
	mapInfo.timeout = 60;
	//获取基准名称
	if(fun == MODULE_TYPE_FZ)//南网科技要求分支使用全0或全9
		snprintf(mapInfo.desAddr,sizeof(mapInfo.desAddr),"000000000000");
	else
		snprintf(mapInfo.desAddr,sizeof(mapInfo.desAddr),"%s",baseName);
	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		if(fun == module_getType(i))
		{
			mapInfo.index = i+1;//从第一个模组开始
			mapInfo.fileId = (uint8)(GetMSecs()+i);
			if(mapmanager_ActFileTrans(&mapInfo,NULL,0))
				app_Trace("update module %d",i+1);
		}
	}
}

void StartTerminalAppUpdate(const char* szFile)
{
	char szCpUpdate[256] = { 0 };
	char szDir[] = "/data/app/update";

	if(NULL == szFile)
		return;
	if(0 == strlen(szFile))
		return;
#if(!MOS_MSVC)
	if(access(szFile,0) != 0)
		return;
	if(access(szDir, 0) != 0)
		mkdirs(szDir, 0777);
	snprintf(szCpUpdate, sizeof(szCpUpdate) - 1, "cp %s %s/update.tar.gz", szFile, szDir);
	if(system(szCpUpdate) != 0)
		app_Trace("Copy update file failed: %s!!!!!", szCpUpdate);
	else
		app_Trace("Copy update file; Ready to update!!!!");
#endif
}

#define MBUFSIZE 4096
static uint16 Crc_File(char *filename)//求文件的CRC码
{
TGetFileLen DGFL;
TFileRead FR;
uint16 crc;
uint8 *pBuf;

	crc = 0;
	if(NULL == filename)
		return crc;

	DGFL.iszName = filename;
	if(GetFileLen(&DGFL)!=TRUE)   //获得文件长度的结构
		return crc;

	pBuf = MemAlloc(MBUFSIZE);
	if (pBuf == NULL)
		return crc;

	FR.iszName		= filename;
	FR.idwBufLen	= MBUFSIZE;
	FR.odwReadLen	= MBUFSIZE;
	FR.idwOffset	= 0;
	FR.ipvBuf		= pBuf;

	while(FR.odwReadLen == MBUFSIZE)
	{
		FileRead(&FR);
		crc	= CRC16_1021(crc,pBuf,FR.odwReadLen);
		FR.idwOffset += MBUFSIZE;
	}
	MemFree(pBuf);
	return crc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : IsContainCharacteristic
//	函数功能 : 检索数据，返回是否包含集中器特征字符串
//	处理过程 :
//	备    注 : 特征字符串为 '专变采集终端III型' D7 A8 B1 E4 B2 C9 BC AF D6 D5 B6 CB 49 49 49 D0 CD
//							 '专变III型终端'    D7 A8 B1 E4 49 49 49 D0 CD D6 D5 B6 CB
//				固定长度24字节
//	作    者 : WANG.K.C
//	时    间 : 2019年8月2日
//	返 回 值 : BOOL
//	参数说明 : uint8 *pFileBuf, uint32 dwLen
///////////////////////////////////////////////////////////////
static uint8 TmpFileBuf[2048+32];
#pragma pack(1)
typedef	struct ADD_TAIL_STRUCT{
	uint8 DFFlag[3];			//固定 0xDF6203
	uint8 FileTimeBcd[6];	//年月日时分 201103021623 BCD码
	uint8 byCRC1;			//FileTimeBcd 的奇数位 校验
	uint8 byCRC2;			//FileTimeBcd 的偶数位 校验
	uint8 byCRCALL;			//ADD_TAIL_STRUCT 全部校验
	uint32 FileCRC1;
	uint32 FileCRC2;
}PACK ADD_TAIL_STRUCT;
#pragma pack()

#if(APP_SEL == APP_JZQ)//南网公变
const char DevId[] = "@YTWISDOM-01-JZQ@@@@@@@@";
#elif(APP_SEL == APP_FK)//南网配变
const char DevId[] = "@YTWISDOM-03-FK@@@@@@@@@";
#else
const char DevId[] = "@YTWISDOM-06-@@@@@@@@@@@";
#endif

BOOL CheckTail( ADD_TAIL_STRUCT *pATS )
{
	uint8 CRC1=0xDF, CRC2=0x62;
	int i;

	if ((pATS->DFFlag[0]!=0xDF)	|| (pATS->DFFlag[1]!=0x62) || (pATS->DFFlag[2]!=0x03))
	{
		return FALSE;
	}
	for(i=0; i<sizeof(pATS->FileTimeBcd); ++i )
	{
		if (i%2)
		{//偶数位 246
			CRC2 += pATS->FileTimeBcd[i];
		}
		else
		{//奇数位 135
			CRC1 += pATS->FileTimeBcd[i];
		}
	}
	if ((CRC1!=pATS->byCRC1) || (CRC2!=pATS->byCRC2))
	{
		return FALSE;
	}
	return TRUE;
}

BOOL CheckFileTail2(char *szFileName,uint32 dwLen,uint32 *pdwCodeFileCrc)
{
	ADD_TAIL_STRUCT stTail;
	uint8 *pBuf=(uint8*)&stTail;
	uint32 dwCRC=0xDF6203,dwI=0,dwDataLen,dwJ,dwK=0;
	TFileRead FR;
	BOOL bRc=FALSE;

	if(dwLen < sizeof(ADD_TAIL_STRUCT))
		return FALSE;
	dwDataLen	= dwLen-sizeof(ADD_TAIL_STRUCT);
	//SM_P(MPV_WRITE_FILE);
	FR.iszName	= szFileName;
	FR.idwOffset= 0;
	FR.ipvBuf	= TmpFileBuf;
	FR.idwBufLen= 2048;
	for(dwI=0;dwI<(dwLen+2047)/2048;dwI++)
	{
		FileRead(&FR);
		FR.idwOffset	+= 2048;
		for(dwJ=0;(dwJ<2048);dwJ++)
		{
			if(dwDataLen)
			{
				dwCRC	+= TmpFileBuf[dwJ];
				dwDataLen--;
			}
			else if(dwK < sizeof(ADD_TAIL_STRUCT))
			{
				pBuf[dwK++]	= TmpFileBuf[dwJ];
			}
			else
				break;
		}
	}
	if((dwCRC==stTail.FileCRC1) && (dwCRC==stTail.FileCRC2) && (CheckTail(&stTail)))
	{
		bRc	= TRUE;
	}
	if(pdwCodeFileCrc)
	{
		*pdwCodeFileCrc = dwCRC;
	}
	//SM_V(MPV_WRITE_FILE);
	return bRc;
}

BOOL IsContainCharacteristic(uint8 *pFileBuf, uint32 dwLen)
{
uint32 dwI;

	if(dwLen < 24)
		return FALSE;
	for(dwI=0; dwI<=(dwLen-24); dwI++)
	{
		if(memcmp(&pFileBuf[dwI],DevId,24)!=0)
			continue;
		return TRUE;
	}
	return FALSE;
}

BOOL CheckTerminalFileType(char *szFileName,uint32 dwLen)
{
	uint32 dwBlockNum=0;
	TFileRead FR;
	uint8 *pBuff=&TmpFileBuf[0];

	if(dwLen < sizeof(ADD_TAIL_STRUCT))
		return FALSE;
	memset(TmpFileBuf,0,sizeof(TmpFileBuf));
	FR.iszName	= szFileName;
	FR.idwOffset= 0;
	FR.ipvBuf	= pBuff;
	FR.idwBufLen= 2048;
	FileRead(&FR);
	//1、判断ELF文件格式头
	if(MDW(pBuff[0],pBuff[1],pBuff[2],pBuff[3]) != 0x7F454C46)
	{
		Trace("ELF err,%x,%x,%x,%x",pBuff[0],pBuff[1],pBuff[2],pBuff[3]);
		return FALSE;
	}
	//2、从后向前检索集中器专有字符串
	memset(TmpFileBuf,0,sizeof(TmpFileBuf));
	dwBlockNum	= (dwLen+2047)/2048;
	while(dwBlockNum)
	{
		memcpy(&TmpFileBuf[2048],&TmpFileBuf[0],24);
		memset(pBuff,0,2048);
        FR.idwOffset = (dwBlockNum-1)*2048;
		FileRead(&FR);
        if(IsContainCharacteristic(TmpFileBuf,(uint32)(FR.odwReadLen+24)))
		{
			return TRUE;
		}
		dwBlockNum--;
	}
	return FALSE;
}

static BOOL RecFileProc(TCSG_E3010002 *pDIE3010002)
{
TFileWrite	FW;
uint32 dwSegNo;
uint8 *ptr;
char FileTempName[32+2]={0};
char szFullTempName[128]={0};
char szFullName[128]={0};
uint16 wCRC=0,wI,wSegNum,wSegLen;
TUpDataFileInfo *pUpDataFileInfo;
//TCSG2019	*p = (TCSG2019*)GethGy();
uint16 wFileProperties;

	dwSegNo = pDIE3010002->wFileSegNum;
	ptr	= &pDIE3010002->byFileCon;
	memcpy(&wCRC,&ptr[pDIE3010002->wFileSegSize],2);
	wSegLen	= pDIE3010002->wFileSegSize;
	CRC16_1021(0,&pDIE3010002->byFileCon,wSegLen);
	pUpDataFileInfo	= (TUpDataFileInfo*)pGetSysData()->CSGGyApp;

	wFileProperties = pUpDataFileInfo->FileInfo.wFileProperties;

	if ((wFileProperties==FILE_TERMINAL_UPDATE) || (wFileProperties==FILE_TERMINAL_NORMAL))
	{
		strcpy(FileTempName,"~"FILE_UPDATE".gz");
		GetFileFullName(FileTempName,szFullTempName);
	}
	else if(wFileProperties == FILE_APP_PACK)
	{
		Trace("app updata write step");
		strcpy(FileTempName,"~"FILE_UPDATA_APP".pack");
		GetFileFullName(FileTempName,szFullTempName);
	}
	else
	{
		FileTempName[0]	= '~';
		memcpy(&FileTempName[1],pUpDataFileInfo->FileInfo.szFileName,2);
		strcpy(&FileTempName[3],FILE_UPDATA_MODULE);
		GetFileFullName(FileTempName,szFullTempName);
	}

	if(pUpDataFileInfo->FileInfo.wFileSegSum == 0)
		return FALSE;
	if(pUpDataFileInfo->FileInfo.wFileSegSum != (dwSegNo+1))
		pUpDataFileInfo->wSegLen = wSegLen;
	FW.iszName = szFullTempName;
	FW.idwOffset = dwSegNo*pUpDataFileInfo->wSegLen;
	FW.idwBufLen = wSegLen;
	FW.ipvBuf = (void*)&pDIE3010002->byFileCon;
	if (0 == FileWrite(&FW))
	{
		if(dwSegNo < 2048)
			pUpDataFileInfo->RxOkFlag[dwSegNo/8] |= (1<<(dwSegNo&0x07));
		wSegNum	= pUpDataFileInfo->FileInfo.wFileSegSum;
		for(wI=0;wI<wSegNum;wI++)
		{
			if(wI < 2048)
			{//小于2048做判断
				if((pUpDataFileInfo->RxOkFlag[wI/8] & (1<<(wI&0x07))) == 0)
					break;
			}
			else if(wI > dwSegNo)
				break;
		}
//		printf("%s update seg no %04d/%04d success %d\n",szFullTempName,dwSegNo,pUpDataFileInfo->FileInfo.wFileSegSum,wI);
		if(wI >= wSegNum)
		{
			Crc_File(szFullTempName);
			if(TRUE)
			{
				if ((wFileProperties==FILE_TERMINAL_UPDATE) || (wFileProperties==FILE_TERMINAL_NORMAL))
				{
					strcpy(FileTempName,FILE_UPDATE".gz");
					GetFileFullName(FileTempName,szFullName);
				}
				else if(wFileProperties == FILE_APP_PACK)
				{
					strcpy(FileTempName,FILE_UPDATA_APP".pack");
					GetFileFullName(FileTempName,szFullName);
				}
				else
				{
					memcpy(&FileTempName[0],pUpDataFileInfo->FileInfo.szFileName,2);
					strcpy(&FileTempName[2],FILE_UPDATA_MODULE);
					GetFileFullName(FileTempName,szFullName);
				}

				FileDelete(szFullName);

				FileRename(szFullTempName,szFullName);

				if ((wFileProperties==FILE_TERMINAL_UPDATE) || (wFileProperties==FILE_TERMINAL_NORMAL))
				{
					StartTerminalAppUpdate(szFullName);
				}
				else if(wFileProperties == FILE_APP_PACK)
					StartAppUpDate(szFullName);
				else if (wFileProperties == FILE_LOCAL_UPDATE)
					StartRouterUpDate(szFullName,1);
				else if (wFileProperties == FILE_NODE_UPDATE)
					StartRouterUpDate(szFullName,2);
				else if((wFileProperties >= FILE_RS485_UPDATE)&&(wFileProperties <= FILE_MBUS_UPDATE))
					StartModuleUpdate(wFileProperties,FileTempName,szFullName,pUpDataFileInfo->FileInfo.szFileName);
				else
					Trace("wFileProperties:%X",wFileProperties);
			}
			else
			{//校验错误
				FileDelete(szFullTempName);
				memset(pUpDataFileInfo->RxOkFlag,0,sizeof(pUpDataFileInfo->RxOkFlag));
			}
		}
		return TRUE;
	}
	return FALSE;
}

void MoveNextAfn0Fup( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
uint16 *pwBuf;
uint16 wLen;

	switch (dwDI)
	{
	case 0xE3010001:
	case 0xE3010002:
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+1);			//1字节确认否认回复
		break;
	case 0xE3010003: //如果不包含数据体这儿还要去掉
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010003));
		pwBuf	= (uint16*)pShBase->_pCursor;
		wLen	= pwBuf[0]*2+2;
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+wLen);
		break;
	case 0xE3010004:
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010004));
		break;
	case 0xE3010005:
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010005)+GetAttachSize()+sizeof(uint16));
		break;
	case 0xE3010007:
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010007_UP));
		break;
	case 0xE3010008:
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010008_UP)+GetAttachSize());
		break;
	default:
		break;
	}
}

void MoveNextAfn0Fdwn( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	switch(dwDI)
	{
	case 0xE3010001: //文件传输启动
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010001));
		break;
	case 0xE3010002: //传输文件内容
		//加上变长文件部分
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010002)+GetAttachSize()+1);
		break;
	case 0xE3010003: //查询文件信息
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010003));
		break;
	case 0xE3010004: //查询录波文件信息
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+64);
		break;
	case 0xE3010005: //读取录波文件内容
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+64+2);
		break;
	case 0xE3010007: //查询录波数据信息
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010007_DW));
		break;
	case 0xE3010008: //查询录波数据内容
		pShBase->_pCursor  = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3010008_DW));
		break;
	default:
		break;
	}
}

void DealAfn0F(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG_DATA_SHELL_BASE shBaseUp;
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TCSG2019	*p = (TCSG2019*)GethGy();
TProtocol *pProtocol=(TProtocol *)GethProtocol();
TCSG_POINT   afn0FPoint;
TCSG_DATA_UNIT_ID DUId;
TUpDataFileInfo *pUpDataFileInfo;
TDataUnit *pDataUnit;
TDataCfg *pDataCfg;
TCMTDCfg *pCMTDCfg;
TCSG_E3010008_Unit *pE3010008Unit;
TCSG_E3010007_UP *pCSG_E3010007_Up;
TCSG_E3010008_UP *pCSG_E3010008_Up;
char FileTempName[64+1]={0};
char szFullTempName[128]={0};
uint16 wI,wEndSegNo,wNum=0,baseLen;
uint16 wFileProperties;
uint16 *pwBuf;
uint16 wMPNo;
uint32 dwTmp,packLen;
TFileInfo tFI;
TFileRead tFR;
TTime tTime;
uint8 *pBuf;
uint8 *pData;
uint8 byI;
BOOL bRc;

	CHECKPTR0( pAfnBaseDwn );
	CHECKPTR0( p );
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_0F ))
	{
		return;
	}
	if ( WR_OK == SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_0F, pAfnBaseDwn ) )
	{//组上行帧
		DUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
		if(!MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
		{
			goto  ERROR_PROC;
		}
		switch (DUId.dwDI)
		{
		case 0xE3010001: //文件传输启动
			afn0FPoint.pDIE3010001 = (TCSG_E3010001 *)Data(&shBaseDwn);
			pUpDataFileInfo	= (TUpDataFileInfo*)pGetSysData()->CSGGyApp;
			memset(pUpDataFileInfo,0,sizeof(TUpDataFileInfo));
			pUpDataFileInfo->FileInfo.wFileProperties = afn0FPoint.pDIE3010001->wFileProperties;
			pUpDataFileInfo->FileInfo.wFileSegSum = afn0FPoint.pDIE3010001->wFileSegSum;
			pUpDataFileInfo->FileInfo.dwFileSize = afn0FPoint.pDIE3010001->dwFileSize;
			pUpDataFileInfo->FileInfo.wCrc16 = afn0FPoint.pDIE3010001->wCrc16;
			memcpy(pUpDataFileInfo->FileInfo.szFileName,afn0FPoint.pDIE3010001->szFileName,32);

			//厂商代码(4)+芯片代码(4)+版本信息(4)_xxxx，如445743480001   (DWCH0000)
			if(1)//(pUpDataFileInfo->FileInfo.dwFileSize <= MAX_UPDATE_FILELEN)
			{
				wFileProperties = pUpDataFileInfo->FileInfo.wFileProperties;
				if ((wFileProperties==FILE_TERMINAL_UPDATE) || (wFileProperties==FILE_TERMINAL_NORMAL))
				{
					strcpy(FileTempName,"~"FILE_UPDATE".gz");
					GetFileFullName(FileTempName,szFullTempName);
				}
				else if(wFileProperties == FILE_APP_PACK)
				{
					Trace("app updata info");
					strcpy(FileTempName,"~"FILE_UPDATA_APP".pack");
					GetFileFullName(FileTempName,szFullTempName);
				}
				else
				{
					FileTempName[0] = '~';
					memcpy(&FileTempName[1],pUpDataFileInfo->FileInfo.szFileName,2);
					strcpy(&FileTempName[3],FILE_UPDATA_MODULE);
					GetFileFullName(FileTempName,szFullTempName);
				}

				if(CreateFixed(szFullTempName,pUpDataFileInfo->FileInfo.dwFileSize))
					bRc	= TRUE;
				else
					bRc	= FALSE;
			}
			else
				bRc = FALSE;

//			printf("update attr resule %d \n",bRc);
			AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,0,1);
			MoveNext(&shBaseUp,ATE_UNIT_ID,0);
			if(bRc)
			{
				p->lastUpdateTime = GetSec();
				*(uint8*)Data(&shBaseUp)	= EDC_OK;				//确认
			}
			else
				*(uint8*)Data(&shBaseUp) = EDC_VERIFY_FAILURE;	//否认
			MoveNext(&shBaseUp,AT_AFN_0F,0xE3010001);
			break;
		case 0xE3010002://传输文件内容
			AddUnitID( pAfnBaseDwn, &shBaseUp,DUId.dwDI,0,1);
			MoveNext(&shBaseUp,ATE_UNIT_ID,0);
			afn0FPoint.pDIE3010002 = (TCSG_E3010002 *)Data(&shBaseDwn);
			if(RecFileProc(afn0FPoint.pDIE3010002))
			{
				p->lastUpdateTime = GetSec();
				*(uint8*)Data(&shBaseUp) = EDC_OK;				//确认
			}
			else
			{
				*(uint8*)Data(&shBaseUp) = EDC_VERIFY_FAILURE;	//校验失败
			}
			MoveNext(&shBaseUp,AT_AFN_0F,0xE3010002);
			break;
		case 0xE3010003://查询文件信息
			AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,0,sizeof(TCSG_E3010003));
			MoveNext(&shBaseUp,ATE_UNIT_ID,0);
			afn0FPoint.pDIE3010003 = (TCSG_E3010003*)Data(&shBaseDwn);
			memcpy(Data(&shBaseUp),afn0FPoint.pDIE3010003,sizeof(TCSG_E3010003));
			wEndSegNo = afn0FPoint.pDIE3010003->wFileEndSegNo;
			if(wEndSegNo > 2048)
				wEndSegNo = 2048;
			bRc = TRUE;
			pUpDataFileInfo	= (TUpDataFileInfo*)pGetSysData()->CSGGyApp;
			if (memcmp(afn0FPoint.pDIE3010003->FD1.szFileName,pUpDataFileInfo->FileInfo.szFileName,strlen(afn0FPoint.pDIE3010003->FD1.szFileName)) == 0)
			{
				if (afn0FPoint.pDIE3010003->FD1.wFileSegSum == pUpDataFileInfo->FileInfo.wFileSegSum)
				{
					if (afn0FPoint.pDIE3010003->FD1.dwFileSize == pUpDataFileInfo->FileInfo.dwFileSize)
					{
						if (afn0FPoint.pDIE3010003->FD1.wCrc16 == pUpDataFileInfo->FileInfo.wCrc16)
							bRc = FALSE;
					}
				}
			}
			if (bRc)
				memset(pUpDataFileInfo->RxOkFlag,0,sizeof(pUpDataFileInfo->RxOkFlag));

			pwBuf = (uint16*)((size_t)Data(&shBaseUp)+sizeof(TCSG_E3010003));
			baseLen = sizeof(TCSG_EXCEPT_TAIL)-1+sizeof(TCSG_Tail)+sizeof(TCSG_DATA_PW)+sizeof(TCSG_DATA_Tp)+sizeof(TCSG_E3010003);
			for(wI=afn0FPoint.pDIE3010003->wFileStartSegNo;wI<wEndSegNo;wI++)
			{
				if((pUpDataFileInfo->RxOkFlag[wI/8] & (1<<(wI&0x07))) == 0)
				{
					pwBuf[wNum+1] = wI;
					wNum ++;
					if((wNum*sizeof(uint16)+baseLen) >= p->AckInfo.pTxCtrl->cacheLen)
						break;
				}
			}
			pwBuf[0] = wNum;
			MoveNext(&shBaseUp,AT_AFN_0F,0xE3010003);
			break;
		case 0xE3010004:
			AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,0,sizeof(TCSG_E3010004));
			MoveNext(&shBaseUp,ATE_UNIT_ID,0);
			afn0FPoint.pDIE3010004 = (TCSG_E3010004 *)Data(&shBaseUp);
			memset(FileTempName,'\0',sizeof(FileTempName));
			memcpy(FileTempName,(char *)Data(&shBaseDwn),64);
			memcpy(afn0FPoint.pDIE3010004->szFileName,FileTempName,64);

			if (InitFileLink())
			{
				memset(tWaveFileInfo.szPath,0,sizeof(tWaveFileInfo.szPath));
				if (UpDateFileName(FileTempName,tWaveFileInfo.szPath))
				{
					if (FileGetInfo(tWaveFileInfo.szPath,&tFI))
					{
						pCMTDCfg = &tWaveFileInfo.tCMTDCfg;
						pCMTDCfg->dwFileSize = tFI.FileLen;									//文件大小
						afn0FPoint.pDIE3010004->dwFileSize = pCMTDCfg->dwFileSize;
						afn0FPoint.pDIE3010004->wCRC = Crc_File(tWaveFileInfo.szPath);		//总校验
						
						if(pProtocol->wPortNo == 11)
							pCMTDCfg->wSegLen = 1024;
						else
							pCMTDCfg->wSegLen = 1536;
						pCMTDCfg->wSegNum = (uint16)(pCMTDCfg->dwFileSize/pCMTDCfg->wSegLen);
						if (pCMTDCfg->dwFileSize%pCMTDCfg->wSegLen)
							pCMTDCfg->wSegNum += 1;
						
						afn0FPoint.pDIE3010004->wSegNum = pCMTDCfg->wSegNum;				//文件总段数
						afn0FPoint.pDIE3010004->wSegLen = pCMTDCfg->wSegLen;				//文件段长度
					}
				}				
			}
			MoveNext(&shBaseUp,AT_AFN_0F,0xE3010004);
			break;
		case 0xE3010005:
			AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,0,sizeof(TCSG_E3010005));
			MoveNext(&shBaseUp,ATE_UNIT_ID,0);
			pBuf = (uint8 *)Data(&shBaseDwn);
			afn0FPoint.pDIE3010005 = (TCSG_E3010005 *)Data(&shBaseUp);
			memset(FileTempName,'\0',sizeof(FileTempName));
			memcpy(FileTempName,(char *)Data(&shBaseDwn),64);
			memcpy(afn0FPoint.pDIE3010005->szFileName,FileTempName,64);
			pBuf += 64;

			wI = MW(pBuf[1],pBuf[0]);
			afn0FPoint.pDIE3010005->wSegNo = wI;						//文件段号
			pData = (uint8 *)(afn0FPoint.pDIE3010005+1);

			tFR.iszName = tWaveFileInfo.szPath;
			tFR.ipvBuf = pData;
			pCMTDCfg = &tWaveFileInfo.tCMTDCfg;
			tFR.idwOffset = (uint32)(pCMTDCfg->wSegLen*wI);
			packLen = (uint32)(pCMTDCfg->dwFileSize-tFR.idwOffset);
			if (packLen >= pCMTDCfg->wSegLen)
			{
				tFR.idwBufLen = pCMTDCfg->wSegLen;						//文件段长度
				afn0FPoint.pDIE3010005->wSegLen = pCMTDCfg->wSegLen;
			}
			else
			{
				tFR.idwBufLen = (uint16)packLen;
				afn0FPoint.pDIE3010005->wSegLen = (uint16)packLen;					//文件段长度
			}

			if (FileRead(&tFR) == 0)
			{				
				SetAttachSize(tFR.idwBufLen);
				
				wFileProperties = 0;
				wFileProperties = CRC16_1021(wFileProperties,pData,tFR.idwBufLen);
				pData += tFR.idwBufLen;
				pData[0] = LOBYTE(wFileProperties);						//段校验
				pData[1] = HIBYTE(wFileProperties);
			}
			else
			{
				afn0FPoint.pDIE3010005->wSegLen = 0;
				SetAttachSize(0);
			}
			MoveNext(&shBaseUp,AT_AFN_0F,0xE3010005);
			break;
			//广东以太网光纤只有1400，128点无法满足
		case 0xE3010007:
			AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,0,sizeof(TCSG_E3010007_UP));
			MoveNext(&shBaseUp,ATE_UNIT_ID,0);
			afn0FPoint.pDIE3010007_DW = (TCSG_E3010007_DW *)Data(&shBaseDwn);
			
			wMPNo = 0;
			for(byI=0;byI<8;byI++)
			{
				if(LOBYTE(afn0FPoint.pDIE3010007_DW->wDA)&(uint8)(1<<byI))
				{
					wMPNo = (uint16)((HIBYTE(afn0FPoint.pDIE3010007_DW->wDA)-1)*8+byI+1);
					break;
				}
			}

			tTime.wYear = (uint16)(Bcd2Bin(afn0FPoint.pDIE3010007_DW->tOccTime.byYear)+2000);
			tTime.Mon = Bcd2Bin(afn0FPoint.pDIE3010007_DW->tOccTime.byMon);
			tTime.Day = Bcd2Bin(afn0FPoint.pDIE3010007_DW->tOccTime.byDay);
			tTime.Hour = Bcd2Bin(afn0FPoint.pDIE3010007_DW->tOccTime.byHour);
			tTime.Min = Bcd2Bin(afn0FPoint.pDIE3010007_DW->tOccTime.byMin);
			tTime.Sec = Bcd2Bin(afn0FPoint.pDIE3010007_DW->tOccTime.bySec);
			tTime.wMSec = (uint16)(Bcd2Bin(afn0FPoint.pDIE3010007_DW->tOccTime.byMSec)*10);
		
			if (InitFileLink())
			{
				memset(tWaveFileInfo.szPath,0,sizeof(tWaveFileInfo.szPath));
				if (GetLinkFileName(afn0FPoint.pDIE3010007_DW->dwDI,wMPNo,afn0FPoint.pDIE3010007_DW->byType,Time2MSec(&tTime),tWaveFileInfo.szPath))
				{
					pDataCfg = &tWaveFileInfo.tDataCfg;
					tWaveFileInfo.wMPNo = wMPNo;
					tWaveFileInfo.nOccTime = Time2MSec(&tTime);
					tWaveFileInfo.byType = afn0FPoint.pDIE3010007_DW->byType;
					tFR.iszName = tWaveFileInfo.szPath;
					tFR.ipvBuf = pDataCfg;
					tFR.idwOffset = 0;
					tFR.idwBufLen = sizeof(TDataCfg);
					if (FileRead(&tFR) == 0)
					{
						pCSG_E3010007_Up = (TCSG_E3010007_UP *)Data(&shBaseUp);
						if (pDataCfg->wCycleNum)
						{
							pCSG_E3010007_Up->wTotalNum = (uint16)(pDataCfg->dwSampNum/pDataCfg->wCycleNum);
							if (pDataCfg->dwSampNum%pDataCfg->wCycleNum)
								pCSG_E3010007_Up->wTotalNum += 1;
							pCSG_E3010007_Up->wAfterNum = WBin2Bcd((uint16)(pCSG_E3010007_Up->wTotalNum-pDataCfg->wBeforeNum));
							pCSG_E3010007_Up->wBeforeNum = WBin2Bcd(pDataCfg->wBeforeNum);
							pCSG_E3010007_Up->wTotalNum = WBin2Bcd(pCSG_E3010007_Up->wTotalNum);
							pCSG_E3010007_Up->wCycleNum = WBin2Bcd(pDataCfg->wCycleNum);
						}
						else
							app_Trace("wCycleNum Err:%u",tWaveFileInfo.tDataCfg.wCycleNum);
					}
					else
						app_Trace("FileRead:%s Fail",tFR.iszName);
				}
				else
					app_Trace("GetLinkFileName Fail");
			}
			else
				app_Trace("InitFileLink Fail");
			MoveNext(&shBaseUp,AT_AFN_0F,0xE3010007);
			break;
		case 0xE3010008:
			AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,0,sizeof(TCSG_E3010008_UP));
			MoveNext(&shBaseUp,ATE_UNIT_ID,0);
			afn0FPoint.pDIE3010008_DW = (TCSG_E3010008_DW *)Data(&shBaseDwn);
			pCSG_E3010008_Up = (TCSG_E3010008_UP *)Data(&shBaseUp);
			pCSG_E3010008_Up->wNo = afn0FPoint.pDIE3010008_DW->wNo;

			wMPNo = 0;
			for(byI=0;byI<8;byI++)
			{
				if(LOBYTE(afn0FPoint.pDIE3010008_DW->wDA)&(uint8)(1<<byI))
				{
					wMPNo = (uint16)((HIBYTE(afn0FPoint.pDIE3010008_DW->wDA)-1)*8+byI+1);
					break;
				}
			}

			tTime.wYear = (uint16)(Bcd2Bin(afn0FPoint.pDIE3010008_DW->tOccTime.byYear)+2000);
			tTime.Mon = Bcd2Bin(afn0FPoint.pDIE3010008_DW->tOccTime.byMon);
			tTime.Day = Bcd2Bin(afn0FPoint.pDIE3010008_DW->tOccTime.byDay);
			tTime.Hour = Bcd2Bin(afn0FPoint.pDIE3010008_DW->tOccTime.byHour);
			tTime.Min = Bcd2Bin(afn0FPoint.pDIE3010008_DW->tOccTime.byMin);
			tTime.Sec = Bcd2Bin(afn0FPoint.pDIE3010008_DW->tOccTime.bySec);
			tTime.wMSec = (uint16)(Bcd2Bin(afn0FPoint.pDIE3010008_DW->tOccTime.byMSec)*10);
			if ((tWaveFileInfo.wMPNo==wMPNo) && (tWaveFileInfo.byType==afn0FPoint.pDIE3010008_DW->byType) && (tWaveFileInfo.nOccTime==Time2MSec(&tTime)))
			{
				pDataCfg = &tWaveFileInfo.tDataCfg;
				pDataUnit = (TDataUnit *)MemAlloc(pDataCfg->wCycleNum*sizeof(TDataUnit));
				if (pDataUnit)
				{
					tFR.iszName = tWaveFileInfo.szPath;
					tFR.ipvBuf = pDataUnit;
					tFR.idwOffset = (uint32)(sizeof(TDataCfg)+pDataCfg->wCycleNum*sizeof(TDataUnit)*WBcd2Bin(afn0FPoint.pDIE3010008_DW->wNo));
					
					if ((uint32)(pDataCfg->dwSampNum-pDataCfg->wCycleNum*WBcd2Bin(afn0FPoint.pDIE3010008_DW->wNo)) >= pDataCfg->wCycleNum)
						pCSG_E3010008_Up->wNum = pDataCfg->wCycleNum;		
					else		
						pCSG_E3010008_Up->wNum = (uint16)(pDataCfg->dwSampNum%pDataCfg->wCycleNum);
					
					tFR.idwBufLen = (uint32)(pCSG_E3010008_Up->wNum*sizeof(TDataUnit));
					if (FileRead(&tFR) == 0)
					{
						pE3010008Unit = (TCSG_E3010008_Unit *)(pCSG_E3010008_Up+1);
						for (wI=0;wI<pCSG_E3010008_Up->wNum;wI++)
						{
							for (byI=0;byI<ArraySize(pE3010008Unit[wI].Vol);byI++)
							{
								dwTmp = (uint32)pDataUnit[wI].nData[byI];
								if (pDataUnit[wI].nData[byI] < 0)
									dwTmp = (uint16)(0-pDataUnit[wI].nData[byI]);
								dwTmp = DWBin2Bcd(dwTmp);
								pE3010008Unit[wI].Vol[byI] = LOWORD(dwTmp);
								if (pDataUnit[wI].nData[byI] < 0)
									pE3010008Unit[wI].Vol[byI] |= BIT15;
							}
							
							for (byI=0;byI<ArraySize(pE3010008Unit[wI].Cur);byI++)
							{
								dwTmp = (uint32)pDataUnit[wI].nData[byI+ArraySize(pE3010008Unit[wI].Vol)];
								if (pDataUnit[wI].nData[byI+ArraySize(pE3010008Unit[wI].Vol)] < 0)
									dwTmp = (uint16)(0-pDataUnit[wI].nData[byI+ArraySize(pE3010008Unit[wI].Vol)]);
								dwTmp = DWBin2Bcd(dwTmp);
								pE3010008Unit[wI].Cur[byI].by3Bytes[0] = LLBYTE(dwTmp);
								pE3010008Unit[wI].Cur[byI].by3Bytes[1] = LHBYTE(dwTmp);
								pE3010008Unit[wI].Cur[byI].by3Bytes[2] = HLBYTE(dwTmp);
								if (pDataUnit[wI].nData[byI+ArraySize(pE3010008Unit[wI].Vol)] < 0)
									pE3010008Unit[wI].Cur[byI].by3Bytes[2] |= BIT7;
							}
						}
						SetAttachSize((uint32)(pCSG_E3010008_Up->wNum*sizeof(TCSG_E3010008_Unit)));
						pCSG_E3010008_Up->wNum = WBin2Bcd(pCSG_E3010008_Up->wNum);
					}
					else
					{
						app_Trace("FileRead:%s Fail",tFR.iszName);
						SetAttachSize(0);
						pCSG_E3010008_Up->wNum = 0;
					}
					MemFree(pDataUnit);
				}
				else
				{
					app_Trace("pDataUnit MemAlloc:%u Fail",pDataCfg->wCycleNum*sizeof(TDataUnit));
					SetAttachSize(0);
					pCSG_E3010008_Up->wNum = 0;
				}
			}
			else
			{
				app_Trace("Link FileName Err:%s",tWaveFileInfo.szPath);
				SetAttachSize(0);
				pCSG_E3010008_Up->wNum = 0;
			}
			MoveNext(&shBaseUp,AT_AFN_0F,0xE3010008);
			break;
		default:
			break;
		}
		//加尾即可
		AddTail( pAfnBaseDwn, &shBaseUp ,TRUE);
		return;
ERROR_PROC:
		AllDeny(&shBaseUp);
	}
}

BOOL InitFileLink(void)
{
	TFileRead tFR;
	TFileInfo tFI;
	TFileLink *pFileLink;
	uint32 dwSize;
	char szPath[128];

	pFileLink = &tWaveFileInfo.tFileLink;
	dwSize = sizeof(TFileLink);

	memset(pFileLink,0,dwSize);
	strcpy(szPath,FOLDER_WAVE_PATH"FileLink.cfg");
	if (FileGetInfo(szPath,&tFI))
	{
		tFR.idwBufLen = dwSize;
		tFR.idwOffset = 0;
		tFR.ipvBuf = pFileLink;
		tFR.iszName = szPath;
		if (FileRead(&tFR) == 0)
		{
			return TRUE;
		}
	}	
	memset(pFileLink,0,sizeof(TFileLink));	
	return FALSE;	
}

BOOL GetLinkFileName(uint32 dwDI,uint16 wMPNo,uint8 byType,uint64 nOccTime,char *pFileName)
{
	TFileLink *pFileLink;
	TLinkUnit *pLinkUnit;
	uint16 wI;

	if ((dwDI==0xE2000085) || (dwDI==0xE2000086) || (dwDI==0xE2000087))
	{
		pFileLink = &tWaveFileInfo.tFileLink;
		for (wI=0;wI<ArraySize(pFileLink->tLinkUint);wI++)
		{
			pLinkUnit = &pFileLink->tLinkUint[wI];
			if (pLinkUnit->wMPNo == wMPNo)
			{
				if (pLinkUnit->byType == byType)
				{
					if ((nOccTime>=pLinkUnit->nOccTime) && (nOccTime<=pLinkUnit->nRecTime))
					{
						if (pFileName)
							strcpy(pFileName,pLinkUnit->szName);
						return TRUE;
					}
				}
			}
		}
	}
	return FALSE;
}

BOOL UpDateFileName(char *pSrc,char *pDes)
{
	char *pStr;
	uint8 byType;
	uint16 wMPNo;
	uint32 dwDI;
	uint64 nTime;
	TTime tTime;

	if (pSrc)
	{
		pStr = pSrc;
		pStr += 6;															//行政区划
		pStr += 1;															//_

		pStr += 6;															//终端地址
		pStr += 1;															//_

		dwDI = a2Hex(pStr,8);
		pStr += 8;															//DI

		pStr += 1;															//_

		byType = (uint8)a2Hex(pStr,2);
		pStr += 2;															//类别

		pStr += 1;															//_

		wMPNo = (uint16)a2i(pStr,4);
		pStr += 4;															//测量点号

		pStr += 1;															//_

		memset(&tTime,0,sizeof(TTime));
		tTime.wYear = (uint32)a2i(pStr,4);
		pStr += 4;															//YYYY

		tTime.Mon = (uint8)a2i(pStr,2);
		pStr += 2;															//MM

		tTime.Day = (uint8)a2i(pStr,2);
		pStr += 2;															//DD

		pStr += 1;															//_

		tTime.Hour = (uint8)a2i(pStr,2);
		pStr += 2;															//hh

		tTime.Min = (uint8)a2i(pStr,2);
		pStr += 2;															//mm

		tTime.Sec = (uint8)a2i(pStr,2);
		pStr += 2;															//ss

		pStr += 1;															//_

		tTime.wMSec = (uint16)a2i(pStr,2);
		pStr += 2;															//ZZ

		tTime.wMSec *= 10;
		nTime = Time2MSec(&tTime);

		return GetLinkFileName(dwDI,wMPNo,byType,nTime,pDes);
	}
	return FALSE;
}
