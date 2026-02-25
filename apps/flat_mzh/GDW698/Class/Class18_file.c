///////////////////////////////////////////////////////////////
//	文 件 名 :Class18_file.c
//	文件功能 :7.3.18　文件传输接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月17日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "usrdos.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "../SGDW698/SGDW698.h"
#include "gy.h"
extern BOOL subModuleUpdate(uint32 dwModleNo,char *fileName);
FB_HH fGetFileUpdateName=NULL;

static uint32 _Update_Write(uint8 *pBuf,uint32 dwOffset,uint32 dwLen)
{
TFileWrite FW;
char szFullName[120]={0};
TSGDW698 *p=(TSGDW698*)GethGy();

	if(fGetFileUpdateName)
	{
		fGetFileUpdateName(p->upDateFileName,szFullName);
		FW.iszName	= szFullName;
		FW.ipvBuf	= pBuf;
		FW.idwOffset= dwOffset;
		FW.idwBufLen= dwLen;
		return FileWrite(&FW);
	}
	return 0xFFFFFFFF;
}

static uint32 _Update_Read(uint32 dwOffset, uint32 dwLen, uint8* pBuf, uint32* dwRealLen)
{
TFileRead FR = { 0 };
TSGDW698 *p=(TSGDW698*)GethGy();
uint32 dwRet = 0xFFFFFFFF;

	if(0 < strlen(p->upDateFileName))
	{
		FR.iszName	= p->upDateFileName;
		FR.ipvBuf	= pBuf;
		FR.idwOffset= dwOffset;
		FR.idwBufLen= dwLen;
		dwRet = FileRead(&FR);
		if((0 == dwRet) && (NULL != dwRealLen))
			*dwRealLen = FR.odwReadLen;
	}
	return dwRet;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _WindowPathToLinuxPath
//	函数功能 : 将windows路径中的'\'处理成linux可接受的文件名
//	处理过程 :
//	备    注 :
//	作    者 : 吴阳
//	时    间 : 2023年2月15日
//	返 回 值 : void
//	参数说明 : pWin,	Windows格式路径
//				pLinux,	输出Linux可接受的路径
//				nLinuxLen,	pLinux字符串的最大长度
//				bFullPath,  是否需要完整路径
///////////////////////////////////////////////////////////////
static void _WindowPathToLinuxPath(char* pWin, char* pLinux, int nLinuxLen, BOOL bFullPath)
{
char* p = NULL;

	if((NULL == pWin) || (NULL == pLinux))
		return;
	if((0 == strlen(pWin)) || (0 == nLinuxLen))
		return;

	if(bFullPath)
	{
		strncpy(pLinux, pWin, min(strlen(pWin), nLinuxLen - 1));
		p = strchr(pLinux, '\\');
		while(NULL != p)
		{
			*p = '/';
			p += 1;
			if(0 == *p)
				break;
			p = strchr(p, '\\');
		}
	}
	else
	{
		p = strrchr(pWin, '\\');
		if(NULL == p)//当找不到'\'，再尝试查找'/'
			p = strrchr(pWin, '/');

		if(NULL != p)
		{
			p += 1;
			if(0 == *p)
				strncpy(pLinux, "updata.tar.gz", nLinuxLen - 1);
			else
				strncpy(pLinux, p, min(strlen(p), nLinuxLen - 1));
			}
		else
		{
			strncpy(pLinux, pWin, min(strlen(pWin), nLinuxLen - 1));
		}
	}
}

uint16 Class18_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;
uint32 dwI,num,i;
TSGDW698 *p=(TSGDW698*)GethGy();

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://1．逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2:
	case 3:
		break;
	case 4:
		{
			if(p->dwBlockLen)
			{
				pData[wLen++]	= dt_bit_string;
				num		= ((p->dwUpDateFileLen+p->dwBlockLen-1)/p->dwBlockLen);
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD21);
				for(dwI=0;dwI<num/8;dwI++)
				{
					pData[wLen]	= 0;
					for(i=0;i<8;i++)
					{	
						if(p->aUpdateMark[dwI]	& (1<<i))
							pData[wLen]	|= (uint8)(1<<(7-i));
					}
					wLen++;
				}
				if(num%8)
				{
					pData[wLen]	= 0;
					for(i=0;i<(num%8);i++)
					{	
						if(p->aUpdateMark[dwI]	& (1<<i))
							pData[wLen]	|= (uint8)(1<<(7-i));
					}
					wLen++;
				}
			}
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

BOOL Class18_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
	switch(LHBYTE(oadd))
	{
	case 1:
		break;
	case 2:
	case 3:
		*rc	= dar_read_write_denied;
		return FALSE;
	default:
		*rc	= dar_object_class_inconsistent;
		return FALSE;
	}
	return TRUE;
}

static BOOL _copyFileToUpdate(char *szfileName)
{
char updateFileName[128]={0};
	
	if(fGetFileUpdateName)
	{		
		if(fGetFileUpdateName(szfileName,updateFileName))
		{
			char cmd[256]={0};
			DF_sprintf(cmd,"cp %s /data/app/update.tar.gz", updateFileName);
	        system(cmd);
			system("mv /data/app/update.tar.gz /data/app/update/update.tar.gz");
			Trace("start update %s!!!",updateFileName);
			return TRUE;
		}       
	}
    return FALSE;
}

BOOL _GetFileData(char *szFileName,uint32 dwOffset, uint32 dwDataLenIn, char *pData, uint16 *pwDataLenOut)
{
	uint32 dwDataLen;
	TFileRead FR;
	BOOL bRc=FALSE;
	TGetFileLen DGFL;
	
	DGFL.iszName = szFileName;
	if(!GetFileLen(&DGFL))
		return FALSE;
	dwDataLen	= DGFL.odwLen;
	if(dwOffset >= dwDataLen)
		return FALSE;
	if((dwOffset+dwDataLenIn)>dwDataLen)
	{
		dwDataLen = dwDataLen-dwOffset;
	}
	else
	  dwDataLen	= dwDataLenIn;
	FR.iszName	 = szFileName;
	FR.idwOffset = dwOffset;	
	FR.ipvBuf	 = pData;
	FR.idwBufLen = dwDataLen;
	FileRead(&FR);
	*pwDataLenOut = (uint16)dwDataLen;
	bRc = TRUE;
	return bRc;
}

BOOL Class18_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
TSGDW698 *p=(TSGDW698*)GethGy();
uint16 oi=HIWORD(oadd);
uint32 dwLen=0;

	p->wAckWaitTime = 15000;//传输文件延时15秒
	if(NULL != poutLen)
		*poutLen	= 0;
	switch(LHBYTE(oadd))
	{
	case 4:	//校验文件
		if(0xF001 == oi)
		{
			char szFile[256] = { 0 };
			uint8 md5Array[MD5_DIGEST_SIZE] = { 0 };
			uint32 dwStart = 0, dwEnd = 0, dwTmp = 0;
			if((dt_structure != pData[dwLen]) && (0x04 != pData[dwLen + 1]))
				return FALSE;
			dwLen += 2;
			if(dt_visible_string != pData[dwLen++])
				return FALSE;
			dwLen += gdw698Buf_Num(pData + dwLen, &dwTmp, TD12);
			if(dwTmp > (sizeof(szFile) -1))
				return FALSE;
			memcpy(szFile, pData + dwLen, dwTmp);
			dwLen += dwTmp;
			if(dt_enum != pData[dwLen++])
				return FALSE;
			switch(pData[dwLen])
			{
			case 0x01:
				dwLen++;
				if(dt_double_long_unsigned != pData[dwLen++])
					return FALSE;
				dwLen += gdw698Buf_double_long_unsigned(pData + dwLen, &dwStart, TD12);
				if(dt_double_long_unsigned != pData[dwLen++])
					return FALSE;
				dwLen += gdw698Buf_double_long_unsigned(pData + dwLen, &dwEnd, TD12);
				if(!md5_fromFile(szFile, dwStart, dwEnd, md5Array))
					return FALSE;
				dwLen = 0;
				pOutData[dwLen++] = dt_octet_str;
				dwTmp = MD5_DIGEST_SIZE;
				dwLen += gdw698Buf_Num(pOutData + dwLen, &dwTmp, TD21);
				memcpy(pOutData + dwLen, md5Array, MD5_DIGEST_SIZE);
				dwLen += MD5_DIGEST_SIZE;
				*poutLen = dwLen;
				break;
			default:
				return FALSE;
			}
		}
		break;
	case 5://代发
		//CCO升级代发参数有个dt_structure
		if(pData[dwLen] == dt_structure)
			dwLen += 2;
		switch(pData[dwLen])
		{
		case dt_OAD:
			if(pData[dwLen+1]==0xF2 && pData[dwLen+2]==0x0D && pData[dwLen+3]==0x02)
			{
				char szFullName[120]={0};				
				if(fGetFileUpdateName)	
				{
					fGetFileUpdateName(p->upDateFileName,szFullName);
					mt_upDateSubModule(pData[dwLen+4],szFullName);
				}					
			}
		#if(VER_2022)
			else if((pData[dwLen+1]==0xF2) && (pData[dwLen+2]==0x09) && (pData[dwLen+3]==0x02) && (pData[dwLen + 4] == 0x01))
			{
				char szFullName[120]={0};
				char szCmd[256] = { 0 };
				char* szDest = "/data/app/updateFile.dat";
				if(fGetFileUpdateName)	
				{
					fGetFileUpdateName(p->upDateFileName,szFullName);
					if(strcmp(szFullName, szDest))
					{
						//将文件复制到/data/app下，用于ccoRouter可以找到该文件(由于cco容器内无法找到文件)
						snprintf(szCmd, sizeof(szCmd) - 1, "cp %s %s", szFullName, szDest);
						system(szCmd);
						memset(szFullName, 0, sizeof(szFullName));
						strncpy(szFullName, szDest, sizeof(szFullName) - 1);
					}
					if(!updateFileTrans(szDest, 1, 1, 0xe0, pData + dwLen, 5,0))
						return FALSE;
				}					
			}
		#endif
			break;
		case dt_ROAD:
		#if(VER_2022)
			{
				ROAD sRoad = { 0 };
				uint16 wOffset = 1;
				char* szDest = "/data/app/updateFile.dat";
				char szCmd[256] = { 0 };
				wOffset += gdw698buf_ROAD(pData + (dwLen + wOffset), &sRoad, TD12);
				if(0xF2090201 == sRoad.oadMain.value)
				{
					char szFullName[120]={0};				
					if(fGetFileUpdateName)	
					{
						fGetFileUpdateName(p->upDateFileName,szFullName);
						if(strcmp(szFullName, szDest))
						{
							//将文件复制到/data/app下，用于ccoRouter可以找到该文件(由于cco容器内无法找到文件)
							snprintf(szCmd, sizeof(szCmd) - 1, "cp %s %s", szFullName, szDest);
							system(szCmd);
							memset(szFullName, 0, sizeof(szFullName));
							strncpy(szFullName, szDest, sizeof(szFullName) - 1);
						}
						if(!updateFileTrans(szDest, 1, 1, 0xe0, pData + dwLen, wOffset,0))
							return FALSE;
					}	
				}
			}
		#endif
			break;
		case dt_TSA:
		    break;
		case dt_MS:
			{
				MSP Ms;
				uint16 wOffset = dwLen + 1;
				char szFullName[120]={0};
				char szCmd[256] = { 0 };
				uint16 wMsLen = 0;
				char* szDest = "/data/app/updateFile.dat";
				uint32 dwFileSize = 0;
				uint16 wPackSize = 0;
				uint8 byFileFlag,bySafe = 0;

				wOffset += (uint16)gdw698Buf_MSP(&pData[wOffset],&Ms,TD12);
				wMsLen = wOffset - dwLen;
				if((dt_structure != pData[wOffset]) || (0x06 != pData[wOffset + 1]))
					return FALSE;
				wOffset += 2;
				if((dt_structure != pData[wOffset]) || (0x06 != pData[wOffset + 1]))
					return FALSE;
				wOffset += 2;
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;
				if(dt_double_long_unsigned != pData[wOffset++])
					return FALSE;
				wOffset += gdw698Buf_double_long_unsigned(pData + wOffset, &dwFileSize, TD12);
				if((dt_bit_string != pData[wOffset]) || (0x03 != pData[wOffset + 1]))
					return FALSE;
				wOffset += 2;
				byFileFlag = pData[wOffset++];
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;
				if(dt_long_unsigned != pData[wOffset++])
					return FALSE;
				wOffset += gdw698Buf_long_unsigned(pData + wOffset, &wPackSize, TD12);
				if((dt_structure != pData[wOffset]) || (0x02 != pData[wOffset]))
					return FALSE;
				wOffset += 2; //校验
				if( dt_enum != pData[wOffset++] )
					return FALSE;
				wOffset ++;
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;//兼容软件版本号
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;//兼容硬件版本号
				wOffset += objGetDataLen((OBJ_DATA_TYPE)pData[wOffset],&pData[wOffset+1],MAX_NUM_NEST)+1;//下载方的标识
				if(pData[wOffset++]!=dt_boolean)
					break;
				bySafe = pData[wOffset++];
				if(fGetFileUpdateName)	
				{
					fGetFileUpdateName(p->upDateFileName,szFullName);
					if(strcmp(szFullName, szDest))
					{
						//将文件复制到/data/app下，(防止容器内无法找到文件)
						snprintf(szCmd, sizeof(szCmd) - 1, "cp %s %s", szFullName, szDest);
						system(szCmd);
						memset(szFullName, 0, sizeof(szFullName));
						strncpy(szFullName, szDest, sizeof(szFullName) - 1);
					}
					if(!updateFileTrans(szDest, dwFileSize, wPackSize, byFileFlag, pData + dwLen, wMsLen,bySafe))
						return FALSE;
				}				
			}
		    break;
		}
		break;
	case 7://启动传输（参数）
		if(oi == 0xF001)
		{//文件传输			
			char szFullName[100]={0};
			char szFileName[100] = { 0 };
			char szDestName[100] = { 0 };
			BOOL bDown = TRUE;	//下装
			p->dwWriteFileLen = 0;
			memset(p->aUpdateMark,0,sizeof(p->aUpdateMark));
			if((pData[dwLen] != dt_structure) || (pData[dwLen+1] != 3))
				return FALSE;
			dwLen	+= 2;
			//文件信息    structure，
			{
				if((pData[dwLen] != dt_structure) || (pData[dwLen+1] != 6))
					return FALSE;
				dwLen	+= 2;
				//源文件    visible-string，
				if(pData[dwLen] == dt_visible_string)
				{
					uint32 dwTmp;
					dwLen++;
					dwLen += gdw698Buf_Num(pData + dwLen, &dwTmp, TD12);
					memcpy(szFileName, pData + dwLen, (dwTmp > (sizeof(szFileName) - 1)) ? (sizeof(szFileName) - 1) : dwTmp);
					dwLen += dwTmp;
				}
				else
					dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;

				if((pData[dwLen] != dt_visible_string) /*|| (pData[dwLen+1] > 15)*/)
					return FALSE;
				dwLen	++;
				//.p->upDateFileName[min(pData[dwLen],64)]	= 0;
				memset(p->upDateFileName,0,sizeof(p->upDateFileName));
				memcpy(szDestName,&pData[dwLen+1],min(64,pData[dwLen]));
				//防止目的地址中还有'\'字符
				_WindowPathToLinuxPath(szDestName, p->upDateFileName, sizeof(p->upDateFileName), TRUE);
				//.printf("upDateFileName = %s \r\n", pDF6203->upDateFileName);
				dwLen	+= pData[dwLen]+1;
				//根据目的文件名和源文件名长度来判断是否为上装
				if((strlen(p->upDateFileName)==0) && (strlen(szFileName) != 0))
				{
					TSGDW698 *p=(TSGDW698*)GethGy();
					uint8 byDataType = pData[dwLen++];

					if(dt_null == byDataType)
						p->dwUpDateFileLen = 0;
					else if(dt_double_long_unsigned == byDataType)
						dwLen	+= gdw698Buf_double_long_unsigned(&pData[dwLen],&p->dwUpDateFileLen,TD12);
					else
						return FALSE;

					if((NULL != p) && p->dwUpDateFileLen)	//上装的文件大小要为0
					{
						bDown = TRUE;
						//当没有目的地址时，从源文件地址中获取文件名当做目的地址
						_WindowPathToLinuxPath(szFileName, p->upDateFileName, sizeof(p->upDateFileName), FALSE);
					}
					else
					{
						bDown = FALSE;
						_WindowPathToLinuxPath(szFileName, p->upDateFileName, sizeof(p->upDateFileName), TRUE);
					}
				}
				else
				{
					if(pData[dwLen++] != dt_double_long_unsigned)
						return FALSE;
					dwLen	+= gdw698Buf_double_long_unsigned(&pData[dwLen],&p->dwUpDateFileLen,TD12);
				}
				dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
				dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
				if(strlen(p->upDateFileName)==0)
				{
					memcpy(p->upDateFileName,"update.tar",10);
					p->upDateFileName[10]='\0';
					bDown = TRUE;
				}
				if(bDown)
				{
					if(pData[dwLen++] != dt_enum)
						return FALSE;
					p->byUpFileType	= pData[dwLen++];
					if(fGetFileUpdateName)
						fGetFileUpdateName(p->upDateFileName,szFullName);	
						
					FileDelete(szFullName);				
				}		
				else
					dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
				
				if(p->byUpFileType==1) //其他设备文件
				{
					Trace("no auth pro \n");
				}
				if((uint8)(p->byUpFileType+1) > 10)
					return FALSE;
			}
			//传输块大小  long-unsigned，
			{
				if(pData[dwLen] == dt_long_unsigned)
				{
					uint16 wTmp;
					dwLen++;
					dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTmp,TD12);
					p->dwBlockLen	= wTmp;
				}
				else if(pData[dwLen] == dt_double_long_unsigned)
				{
				    uint32 dwTmp;
					dwLen++;
					dwLen	+= gdw698Buf_double_long_unsigned(&pData[dwLen],&dwTmp,TD12);
					p->dwBlockLen  = dwTmp;
				}
				else
					return FALSE;
			}
			//校验        structure
			if(bDown)
			{
				if((pData[dwLen] != dt_structure) || (pData[dwLen+1] != 2))
					return FALSE;
				dwLen	+= 2;
				if(pData[dwLen++] != dt_enum)
					return FALSE;
				if((uint8)(pData[dwLen++]+1) > 3)
					return FALSE;		
				if(pData[dwLen++] != dt_octet_str)
					return FALSE;
				dwLen++;
				p->dwUpdateCRC	= MDW(pData[dwLen],pData[dwLen+1],pData[dwLen+2],pData[dwLen+3]);	
			}
			p->wLastPackNo = 0;
		}
		else if(oi == 0xF002)
		{//扩展文件传输(FTP)
		}
		break;
	case 8://写文件（参数）
		if(oi == 0xF001)
		{//文件传输
			uint32 num,i;
			uint16 no;			
			if((pData[dwLen] != dt_structure) || (pData[dwLen+1] != 2))
				return FALSE;
			dwLen	+= 2;
			{
				if(pData[dwLen++] != dt_long_unsigned)
					return FALSE;
				dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&no,TD12);
				if(no >= sizeof(p->aUpdateMark)*8)
					return FALSE;
			}
			{
				if(pData[dwLen++] != dt_octet_str)
					return FALSE;
				dwLen	+= (uint16)gdw698Buf_Num(&pData[dwLen],&num,TD12);
				if(p->dwBlockLen)
				{
					if((p->aUpdateMark[no>>3]	& (1<<(no&0x07))) == 0)
					{
						if((no - p->wLastPackNo) == 1)
							_Update_Write(&pData[dwLen], p->dwWriteFileLen, num);
						else
							_Update_Write(&pData[dwLen], p->dwBlockLen * no, num);
						p->wLastPackNo = no;
						p->dwWriteFileLen += num;
					}
					num	= (uint16)((p->dwUpDateFileLen+p->dwBlockLen-1)/p->dwBlockLen);
					p->aUpdateMark[no>>3]	|= (1<<(no&0x07));
					for (i=0;i<num;i++)
					{
						if( (p->aUpdateMark[i/8] & (1<<(i%8))) == 0 )
							break;
					}
					if((i >= num) && (0 == p->byUpFileType))
					{						
						_copyFileToUpdate(p->upDateFileName);
					}
				}
			}
		}
		break;
	case 9:	//上装文件
		if(oi == 0xF001)
		{//文件传输
			uint16 no;			
			if((pData[dwLen] != dt_structure) || (pData[dwLen+1] != 1))
				return FALSE;
			dwLen	+= 2;

			if(pData[dwLen++] != dt_long_unsigned)
				return FALSE;
			dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&no,TD12);			
			if(p->dwBlockLen)
			{
				uint32 dwRealNum;
				TCommIO *pTx=GetTx();
				uint8* pBuffer;

				if(p->dwBlockLen >= (pTx->BufSize-200))
					return FALSE;	
				
				pBuffer = MemAlloc(p->dwBlockLen);
				if(pBuffer==NULL) return FALSE;
				if(_Update_Read(no * p->dwBlockLen, p->dwBlockLen, pBuffer, &dwRealNum))
					dwRealNum	= 0;
				dwLen = 0;
				pOutData[dwLen++] = dt_structure;
				pOutData[dwLen++] = 0x01;
				pOutData[dwLen++] = dt_octet_str;
				dwLen += gdw698Buf_Num(pOutData + dwLen, &dwRealNum, TD21);
				memcpy(pOutData + dwLen, pBuffer, dwRealNum);
				dwLen += dwRealNum;
				if(NULL != poutLen)
					*poutLen = dwLen;
				MemFree(pBuffer);
			}
			else
				*poutLen = 0;
		}
		break;
	case 15:
		if(oi == 0xF001)
		{
			char cFileName[40] = { 0 },cFilePath[80] = { 0 };
			uint32 dwOffset = 0,dwDataLen = 0,dwTmp2=0;
			uint16 wI,wLenTmp = 0,wLen = dwLen,wTmp=0;
			if((pData[wLen] != dt_structure) || (pData[wLen+1] != 4))
				return FALSE;
			wLen	+= 2;
			//应用名称    visible-string,
			if((pData[wLen] != dt_visible_string) /*|| (pData[wLen+1] > 15)*/)
				return FALSE;
			wLen	++;
			cFileName[min(pData[wLen],sizeof(cFileName) - 1)]	= 0;
			memcpy(cFileName,&pData[wLen+1],min(sizeof(cFileName) - 1,pData[wLen]));
			wLen	+= pData[wLen]+1;

			//应用路径    visible-string,
			if((pData[wLen] != dt_visible_string) /*|| (pData[wLen+1] > 15)*/)
				return FALSE;
			wLen	++;
			cFilePath[min(pData[wLen],sizeof(cFilePath) - 1)]	= 0;
			memcpy(cFilePath,&pData[wLen+1],min(sizeof(cFilePath) - 1,pData[wLen]));
			wLen	+= pData[wLen]+1;

			//应用偏移路径
			if(pData[wLen++] != dt_double_long_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&dwOffset,TD12);
			//读取数据长度
			if(pData[wLen++] != dt_double_long_unsigned)
				return FALSE;
			wLen	+= gdw698Buf_double_long_unsigned(&pData[wLen],&dwDataLen,TD12);

			if(strlen(cFileName)&&strlen(cFilePath)&&(dwDataLen!=0))
			{
				char FileFullName[128]={0};
				uint16 wLenRead = 0;
				strcpy(FileFullName,cFilePath);
				if(FileFullName[strlen(cFilePath)-1] == '/')
					strcat(FileFullName,cFileName);
				else
				{
					strcat(FileFullName,"/");
					strcat(FileFullName,cFileName);
				}
				pOutData[wLenRead++] = dt_structure;
				pOutData[wLenRead++] = 1;
				pOutData[wLenRead++] = dt_octet_str;
				wLenTmp = wLenRead;
				if(dwDataLen>2000)
					dwDataLen = 2000;
				_GetFileData(FileFullName,dwOffset,dwDataLen,(char*)&pOutData[wLenTmp+5] ,&wTmp);
				dwTmp2 = wTmp;
				wLenRead	+= gdw698Buf_Num(&pOutData[wLenRead],&dwTmp2,TD21);
				for(wI=0;wI<wTmp;wI++)
					pOutData[wLenRead++] = pOutData[wLenTmp+5+wI];
				*poutLen = wLenRead;
			}

		}
		break;
	case 127: 
		if(oi == 0xF000)
		{
			char szFullName[100] = {0},fileName[65]={0};
			uint32 dwOffset,dwReadLen;
			TFileRead FR;
			uint32 dwIdx = 0;
			TCommIO *pTx=GetTx();
			uint8* pBuffer;

			memset(szFullName, 0, sizeof(szFullName));
			if((pData[dwLen] != dt_structure) || (pData[dwLen+1] != 3))
				return FALSE;
			dwLen	+= 2;
			if((pData[dwLen++] != dt_visible_string) /*|| (pData[dwLen+1] > 15)*/)
				return FALSE;
			memcpy(fileName,&pData[dwLen+1],min(64,pData[dwLen]));
			fileName[64] = 0;
			dwLen	+= pData[dwLen]+1;
			if(pData[dwLen++] != dt_double_long_unsigned)
				return FALSE;
			dwLen	+= gdw698Buf_double_long_unsigned(&pData[dwLen],&dwOffset,TD12);
			if(pData[dwLen++] != dt_double_long_unsigned)
				return FALSE;
			dwLen	+= gdw698Buf_double_long_unsigned(&pData[dwLen],&dwReadLen,TD12);
			if(dwReadLen >= (pTx->BufSize-200))
				return FALSE;	
			pBuffer = MemAlloc(dwReadLen);
			if(pBuffer==NULL) 
				return FALSE;
			pOutData[dwIdx++] = dt_octet_str;
			if(fGetFileUpdateName)
				fGetFileUpdateName(p->upDateFileName,szFullName);
		
			FR.iszName		= szFullName;
			FR.ipvBuf		= pOutData;
			FR.idwOffset	= dwOffset;
			FR.ipvBuf		= pBuffer;//.pOutData + dwIdx;
			FR.idwBufLen	= dwReadLen;
			if(FileRead(&FR))
				FR.odwReadLen	= 0;
			dwReadLen	= FR.odwReadLen;
			dwIdx += gdw698Buf_Num(pOutData + dwIdx, &dwReadLen, TD21);
			memcpy(pOutData + dwIdx, pBuffer, dwReadLen);
			*poutLen	= dwReadLen + dwIdx;
			MemFree(pBuffer);
		}
		break;
	}
	return TRUE;
}

