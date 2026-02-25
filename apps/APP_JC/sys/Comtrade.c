///////////////////////////////////////////////////////////////
//	文 件 名 :Comtrade.c
//	文件功能 :故障录波数据处理
//	作    者 :张顺
//	创建时间 :2026年01月08日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "Comtrade.h"
#include "alarm.h"

TCMTDDATA *pCMTDData;
TFILELINK *pFileLink;

static void InitFileLink(void)
{
	TFileRead tFR;
	TFileInfo tFI;
	BOOL bRc;
	uint32 dwSize;
	char szPath[128];

	dwSize = sizeof(TFILELINK);
	pFileLink = MemAlloc(dwSize);
	if (pFileLink)
	{
		bRc = TRUE;
		strcpy(szPath,FILE_PATH);
		strcat(szPath,"/FileLink.cfg");
		if (FileGetInfo(szPath,&tFI))
		{
			if (tFI.FileLen == dwSize)
			{
				tFR.idwBufLen = dwSize;
				tFR.idwOffset = 0;
				tFR.ipvBuf = pFileLink;
				tFR.iszName = szPath;
				if (FileRead(&tFR) == 0)
				{
					if ((pFileLink->dwImagicB==IMAGIC_B) && (pFileLink->dwImagicE==IMAGIC_E))
						bRc = FALSE;
				}
			}
			else
				CreateFixed(szPath,dwSize);
		}
		
		if (bRc)
		{
			memset(pFileLink,0,sizeof(TFILELINK));
			pFileLink->dwImagicB = IMAGIC_B;
			pFileLink->dwImagicE = IMAGIC_E;
		}
	}	
}

static void SaveFileLink(void)
{
	char szPath[128];
	uint32 dwSize;
	TFileWrite tFW;

	if (pFileLink)
	{
		strcpy(szPath,FILE_PATH);
		strcat(szPath,"/FileLink.cfg");
		dwSize = sizeof(TFILELINK);
		tFW.iszName = szPath;
		tFW.idwOffset = 0;
		tFW.idwBufLen = dwSize;
		tFW.ipvBuf = pFileLink;
		if (FileWrite(&tFW))
			Trace("FileWrite:%s Fail",szPath);
	}
}

static void UpDateFileLink(TCMTDUNIT *pCMTDUnit,char *pName,BOOL bAdd)
{
	uint16 wI;
	uint16 wNo;
	BOOL bRc;
	TLINKUNIT *pLinkUnit;
	TTime tTime;
		
	if (pFileLink)
	{
		if (bAdd)
		{
			wNo = 0xFFFF;
			for (wI=0;wI<BACK_FILE_NUM;wI++)
			{
				pLinkUnit = &pFileLink->LinkUint[wI];
				if (strstr(pLinkUnit->szName,pName))
					break;
				else if (strlen(pLinkUnit->szName) == 0)
				{
					if (wNo == 0xFFFF)
						wNo = wI;
				}
			}
			
			if (wI >= BACK_FILE_NUM)
			{
				if (wNo == 0xFFFF)
					bRc = FALSE;
				else
					bRc = TRUE;
				
				if (bRc)
				{
					pLinkUnit = &pFileLink->LinkUint[wNo];
					pLinkUnit->byType = pCMTDUnit->byType;

					MSec2Time(pCMTDUnit->nOccTime,&tTime);
					tTime.wMSec %= 1000;
					tTime.wMSec /= 10;
					tTime.wMSec *= 10;
					pLinkUnit->nOccTime = Time2MSec(&tTime);

					MSec2Time(pCMTDUnit->nRecTime,&tTime);
					tTime.wMSec %= 1000;
					tTime.wMSec /= 10;
					tTime.wMSec *= 10;
					pLinkUnit->nRecTime = Time2MSec(&tTime);

					pLinkUnit->wMPNo = pCMTDUnit->wMPNo;
					strcpy(pLinkUnit->szName,pName);
					SaveFileLink();
				}
			}
		}
		else
		{
			bRc = FALSE;
			for (wI=0;wI<BACK_FILE_NUM;wI++)
			{
				pLinkUnit = &pFileLink->LinkUint[wI];
				if (strstr(pLinkUnit->szName,pName))
				{
					memset(pLinkUnit,0,sizeof(TLINKUNIT));
					bRc = TRUE;
				}
			}
			if (bRc)
				SaveFileLink();
		}
	}
}

static void InitCMTDInfo(TCMTDUNIT *pCMTDUnit,uint64 nOccTime)
{
	TCFGDATA *pCfgData;
	TDATDATA *pDatData;
	TCHANINFO_A *pChanInfo_A;
	uint32 dwI;
	uint16 wI;

	pCfgData = &pCMTDUnit->tCfgData;

	pCfgData->dwANum = MAX_CH_NUM;
	pCfgData->byCfg = 1;

	for (dwI=0;dwI<pCfgData->dwANum;dwI++)
	{		
		pChanInfo_A = &pCfgData->tCHANINFO_A[dwI];
		memset(pChanInfo_A,0,sizeof(TCHANINFO_A));

		pChanInfo_A->dwI = (uint32)(dwI+1);
		pChanInfo_A->Min = -32768;
		pChanInfo_A->Max = 32767;
		pChanInfo_A->Primary = 1.0;
		pChanInfo_A->Secodary = 1.0;

		if (pCfgData->byCfg == 1)
		{
			if (dwI == 1)
				pChanInfo_A->a = pGetPara()->Rates[3];
			else if (dwI == 2)
				pChanInfo_A->a = pGetPara()->Rates[1];
			else if (dwI == 3)
				pChanInfo_A->a = pGetPara()->Rates[4];
			else if (dwI == 4)
				pChanInfo_A->a = pGetPara()->Rates[2];
			else
				pChanInfo_A->a = pGetPara()->Rates[dwI];
		}
		else
			pChanInfo_A->a = pGetPara()->Rates[dwI];

		strcpy(pChanInfo_A->szPS,"S");
		if (dwI == 0)
		{
			strcpy(pChanInfo_A->szID,"UA");
			strcpy(pChanInfo_A->szPh,"A");
			strcpy(pChanInfo_A->szCcbm,"1PT");
			strcpy(pChanInfo_A->szUU,"V");
		}
		else if (dwI == 1)
		{
			if (pCfgData->byCfg == 1)
			{
				strcpy(pChanInfo_A->szID,"IA");
				strcpy(pChanInfo_A->szPh,"A");
				strcpy(pChanInfo_A->szCcbm,"1CT");
				strcpy(pChanInfo_A->szUU,"A");
			}
			else
			{
				strcpy(pChanInfo_A->szID,"UB");
				strcpy(pChanInfo_A->szPh,"B");
				strcpy(pChanInfo_A->szCcbm,"1PT");
				strcpy(pChanInfo_A->szUU,"V");				
			}
		}
		else if (dwI == 2)
		{
			if (pCfgData->byCfg == 1)
			{
				strcpy(pChanInfo_A->szID,"UB");
				strcpy(pChanInfo_A->szPh,"B");
				strcpy(pChanInfo_A->szCcbm,"1PT");
				strcpy(pChanInfo_A->szUU,"V");	
			}
			else
			{
				strcpy(pChanInfo_A->szID,"UC");
				strcpy(pChanInfo_A->szPh,"C");
				strcpy(pChanInfo_A->szCcbm,"1PT");
				strcpy(pChanInfo_A->szUU,"V");				
			}
		}
		else if (dwI == 3)
		{
			if (pCfgData->byCfg == 1)
			{
				strcpy(pChanInfo_A->szID,"IB");
				strcpy(pChanInfo_A->szPh,"B");
				strcpy(pChanInfo_A->szCcbm,"1CT");
				strcpy(pChanInfo_A->szUU,"A");
			}
			else
			{
				strcpy(pChanInfo_A->szID,"IA");
				strcpy(pChanInfo_A->szPh,"A");
				strcpy(pChanInfo_A->szCcbm,"1CT");
				strcpy(pChanInfo_A->szUU,"A");				
			}
		}
		else if (dwI == 4)
		{
			if (pCfgData->byCfg == 1)
			{
				strcpy(pChanInfo_A->szID,"UC");
				strcpy(pChanInfo_A->szPh,"C");
				strcpy(pChanInfo_A->szCcbm,"1PT");
				strcpy(pChanInfo_A->szUU,"V");	
			}
			else
			{
				strcpy(pChanInfo_A->szID,"IB");
				strcpy(pChanInfo_A->szPh,"B");
				strcpy(pChanInfo_A->szCcbm,"1CT");
				strcpy(pChanInfo_A->szUU,"A");				
			}
		}
		else
		{
			strcpy(pChanInfo_A->szID,"IC");
			strcpy(pChanInfo_A->szPh,"C");
			strcpy(pChanInfo_A->szCcbm,"1CT");
			strcpy(pChanInfo_A->szUU,"A");
		}
	}
	pCfgData->dwDNum = 0;
	pCfgData->Freq = 50.0;

	pCfgData->wRates = 1;
	for (wI=0;wI<pCfgData->wRates;wI++)
	{
		pCfgData->tSimpInfo[wI].dwSampRate = MAX_SAMPALE_NUM;
		pCfgData->tSimpInfo[wI].dwSampNum = 0;
	}
	pCfgData->ft = 1;
	pCfgData->TimeMult = 1.0;
	
	pCfgData->nTriggerTime = nOccTime;
	pCfgData->nDataStartTime = (uint64)(nOccTime-MAX_WAVE_NUM*20);
	
	pDatData = &pCMTDUnit->tDatData;
	memset(pDatData,0,sizeof(TDATDATA));
}

void StartMakeFile(uint64 nOccTime,uint64 nRecTime,uint8 byType)
{
	TCMTDUNIT *pCMTDUnit;
	TCFGDATA *pCfgData;
	TDATDATA *pDatData;
	uint16 wI;
	
	if (pCMTDData)
	{
		pCMTDUnit = &pCMTDData->tCMTDUint[pCMTDData->dwWptr%MAX_CMTD_NUM];
		pCfgData = &pCMTDUnit->tCfgData;
		pDatData = &pCMTDUnit->tDatData;
		pCMTDUnit->nOccTime = nOccTime;
		pCMTDUnit->nRecTime = nRecTime;
		pCMTDUnit->byType = byType;
		pCMTDUnit->dwDI = 0xE2000085;
		for (wI=0;wI<pCfgData->wRates;wI++)
			pCfgData->tSimpInfo[wI].dwSampNum = pDatData->dwNum;
		pCMTDData->dwWptr ++;
//		app_Trace("Start Make File:%llX",pCMTDUnit->nOccTime);
	}
}

void UpDateWave(uint64 nOccTime,uint32 dwLen,uint8 *pData)
{
	TCMTDUNIT *pCMTDUnit;
	TCFGDATA *pCfgData;
	TDATDATA *pDatData;
	uint8 *pBuf;
	uint8 byCh;
	uint32 dwNum;
	uint32 dwI;
	BOOL bRc;
	
	if (pCMTDData)
	{
		pCMTDUnit = &pCMTDData->tCMTDUint[pCMTDData->dwWptr%MAX_CMTD_NUM];
		pCfgData = &pCMTDUnit->tCfgData;
		pDatData = &pCMTDUnit->tDatData;	
		
		if (pCfgData->nTriggerTime == 0)
			bRc = FALSE;
		else if (pCfgData->nTriggerTime == nOccTime)
			bRc = FALSE;
		else
			bRc = TRUE;
		
		if (bRc)
		{
			app_Trace("New Falt:%llX-%llX",pCfgData->nTriggerTime,nOccTime);
			memset(pCMTDUnit,0,sizeof(TCMTDUNIT));		
		}
		
		if (pCfgData->nTriggerTime == 0)
			InitCMTDInfo(pCMTDUnit,nOccTime);
		
		dwNum = dwLen;
		dwNum /= (uint32)(MAX_CH_NUM*sizeof(uint16));
		pBuf = pData;
		for (dwI=0;dwI<dwNum;dwI++)
		{
			if (pDatData->dwNum >= MAX_DAT_NUM)
				break;
			
			for (byCh=0;byCh<MAX_CH_NUM;byCh++)
			{
				if (pCfgData->byCfg == 1)
					memcpy(pDatData->tDataUnit[pDatData->dwNum].Data[byCh<3?byCh*2:2*(byCh-3)+1],pBuf,sizeof(uint16));
				else
					memcpy(pDatData->tDataUnit[pDatData->dwNum].Data[byCh],pBuf,sizeof(uint16));
				pBuf += sizeof(uint16);
			}
							
			pDatData->tDataUnit[pDatData->dwNum].dwSimpleNo = (uint32)(pDatData->dwNum+1);
			pDatData->tDataUnit[pDatData->dwNum].dwTimeStamp = (uint32)(pDatData->dwNum*SAMPALE_CYCLE);				
			pDatData->dwNum ++;
		}
	}	
}
//////////////////////////////////////////////////////////////////////////
//	函 数 名 : CompareTime
//	函数功能 : 比较文件的修改时间
//	处理过程 : 
//	备    注 : 用于文件排序
//	作    者 : 张顺
//	时    间 : 2026年01月14日
//	返 回 值 : 小于等于0时 qsort()函数不对其进行交换
//			   大于0时 qsort()函数对其进行交换
//	参数说明 : pSrc待比较文件信息指针 pDes被比较文件信息指针
//////////////////////////////////////////////////////////////////////////
int CompareTime(const void *pSrc,const void *pDes)
{   
    if ((*(TFILEINFO *)pSrc).nTime < (*(TFILEINFO *)pDes).nTime) 
		return -1;
    else if ((*(TFILEINFO *)pSrc).nTime > (*(TFILEINFO *)pDes).nTime) 
		return 1;
	else
		return 0;	
}

static void WaveFileManager(void)
{
	TFILEINFO *pFileInfo;
	TFILEINFO *pSort;
	struct dirent *pEnt;
	struct stat tStat;
	DIR *pDir;
	char szCmd[128];
	char szPath[128];
	int nNum;
	int nI;

	pFileInfo = (TFILEINFO *)MemAlloc(sizeof(TFILEINFO)*MAX_FILE_NUM);
	if (pFileInfo)
	{
		nNum = 0;
		memset(pFileInfo,0,sizeof(TFILEINFO)*MAX_FILE_NUM);
		pDir = opendir(FILE_PATH);
		if (pDir)
		{
			while (TRUE)
			{
				pEnt = readdir(pDir);
				if (pEnt)
				{
					if (strstr(pEnt->d_name,".tar.gz"))
					{
						if (nNum >= MAX_FILE_NUM)						//文件数量过大 清除所有该类型文件
						{
							strcpy(szCmd,"rm ");
							strcat(szCmd,FILE_PATH);
							strcat(szCmd,"/");
							strcat(szCmd,"*");
#if(MOS_LINUX)
							system(szCmd);
#endif
							nNum = 0;
							memset(pFileInfo,0,sizeof(TFILEINFO)*MAX_FILE_NUM);
							break;
						}
						strcpy(szPath,FILE_PATH);
						strcat(szPath,"/");
						strcat(szPath,pEnt->d_name);
						if (stat(szPath,&tStat) == 0)
						{
							strcpy(pFileInfo[nNum].szPath,szPath);
							pFileInfo[nNum].nTime = tStat.st_mtime;		//记录最近一次修改时间	
							nNum += 1;
						}
						else
						{
							FileDelete(szPath);							//无法获取文件信息时删除该文件
							UpDateFileLink(NULL,szPath,FALSE);			//更新关联文件
						}
					}
				}
				else
					break;
			}
			closedir(pDir);
		}

		if (nNum >= BACK_FILE_NUM)
		{
			pSort = pFileInfo;											//qsort函数直接修改传入数组 故待排序地址需采用原申请地址的备份 否则无法释放内存
			qsort(pSort,nNum,sizeof(TFILEINFO),CompareTime);			//文件列表按照文件修改时间升序排列
			
			nNum -= BACK_FILE_NUM;										//待删除文件数量
			for (nI=0;nI<(int)(nNum+1);nI++)
			{
				FileDelete(pSort[nI].szPath);							//删除多余文件
				UpDateFileLink(NULL,pSort[nI].szPath,FALSE);			//更新关联文件
			}
		}
		MemFree(pFileInfo);
	}
}

static BOOL CMTD_MakeCfg(char *pFileName,TCMTDUNIT *pCMTDUnit)
{
	char szDir[128];
	char szFile[96];
	char *pText;
	int nOffset;
	int nRc;
	BOOL bRc;
	uint16 wI;
	uint32 dwI;
	TTime tTime;
	FILE *pFile;
	TCFGDATA *pCfgData;
	TCHANINFO_A *pChanInfo_A;

	strcpy(szFile,pFileName);
	strcat(szFile,".cfg");

	strcpy(szDir,FILE_PATH);
	strcat(szDir,"/");
	strcat(szDir,szFile);
	pFile = fopen(szDir,"w");
	if (pFile)
	{
		pText = MemAlloc(CFG_FILE_SIEZ);
		if (pText)
		{
			pCfgData = &pCMTDUnit->tCfgData;

			memset(pText,0,CFG_FILE_SIEZ);

			sprintf(pText,"%s,%s,%s",gUsrCfg.szFactory,gUsrCfg.szTermType,REV_YEAR);
			strcat(pText,"\r\n");

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%u,%uA,%uD",pCfgData->dwANum+pCfgData->dwDNum,pCfgData->dwANum,pCfgData->dwDNum);
			strcat(pText,"\r\n");

			for (dwI=0;dwI<pCfgData->dwANum;dwI++)
			{
				pChanInfo_A = &pCfgData->tCHANINFO_A[dwI];
				nOffset = strlen(pText);
				sprintf(&pText[nOffset],"%u,%s,%s,%s,%s,%f,%f,%f,%d,%d,%f,%f,%s",
					pChanInfo_A->dwI,pChanInfo_A->szID,pChanInfo_A->szPh,pChanInfo_A->szCcbm,pChanInfo_A->szUU,
					pChanInfo_A->a,pChanInfo_A->b,pChanInfo_A->skew,
					pChanInfo_A->Min,pChanInfo_A->Max,
					pChanInfo_A->Primary,pChanInfo_A->Secodary,
					pChanInfo_A->szPS);
				strcat(pText,"\r\n");
			}

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%f",pCfgData->Freq);
			strcat(pText,"\r\n");

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%u",pCfgData->wRates);
			strcat(pText,"\r\n");

			for (wI=0;wI<pCfgData->wRates;wI++)
			{
				nOffset = strlen(pText);
				sprintf(&pText[nOffset],"%u,%u",pCfgData->tSimpInfo[wI].dwSampRate,pCfgData->tSimpInfo[wI].dwSampNum);
				strcat(pText,"\r\n");
			}

			MSec2Time(pCfgData->nDataStartTime,&tTime);
			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%02u/%02u/%04u,%02u:%02u:%02u.%03u",
				tTime.Day,tTime.Mon,tTime.wYear,tTime.Hour,tTime.Min,tTime.Sec,tTime.wMSec%1000);
			strcat(pText,"\r\n");

			MSec2Time(pCfgData->nTriggerTime,&tTime);
			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%02u/%02u/%04u,%02u:%02u:%02u.%03u",
				tTime.Day,tTime.Mon,tTime.wYear,tTime.Hour,tTime.Min,tTime.Sec,tTime.wMSec%1000);
			strcat(pText,"\r\n");
			
			if (pCfgData->ft == 0)
				strcat(pText,"ASCII");
			else
				strcat(pText,"BINARY");

			strcat(pText,"\r\n");

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%f",pCfgData->TimeMult);

			strcat(pText,"\r\n");

			nOffset = strlen(pText);
			nRc = fwrite(pText,1,nOffset,pFile);
			if (nRc == nOffset)
				bRc = FALSE;
			else
				bRc = TRUE;
			if (bRc)
				app_Trace("Write %s Fail",szDir);

			MemFree(pText);
		}
		fclose(pFile);
#if(MOS_LINUX)
		sync();
#endif
	}
	return TRUE;
}

static BOOL CMTD_MakeDat(char *pFileName,TCMTDUNIT *pCMTDUnit)
{
	char szDir[128];
	char szFile[96];
	int nRc;
	BOOL bRc;	
	uint32 dwI;
	FILE *pFile;
	TDATDATA *pDatData;
	TDATAUNIT *pDataUint;

	strcpy(szFile,pFileName);
	strcat(szFile,".dat");

	strcpy(szDir,FILE_PATH);
	strcat(szDir,"/");
	strcat(szDir,szFile);
	pFile = fopen(szDir,"ab");
	if (pFile)
	{
		pDatData = &pCMTDUnit->tDatData;
		for (dwI=0;dwI<pDatData->dwNum;dwI++)
		{
			pDataUint = &pDatData->tDataUnit[dwI];
			nRc = fwrite(pDataUint,1,sizeof(TDATAUNIT),pFile);

			if (nRc == sizeof(TDATAUNIT))
				bRc = FALSE;
			else
				bRc = TRUE;
			if (bRc)
				app_Trace("Write %s Block:%u Fail",szDir,dwI);
		}

		fclose(pFile);
#if(MOS_LINUX)
		sync();
#endif
	}
	return TRUE;
}

static void OnTimeOut(void)
{
	char szName[96];
	char szPath[128];
#if(MOS_LINUX)
	char szCmd[512];
#endif
	uint32 dwTmp;
	uint32 dwNum;
	int nOffset;
	TTime tTime;
	TCMTDUNIT *pCMTDUnit;
	
	if (pCMTDData)
	{
		dwNum = (uint32)(pCMTDData->dwWptr-pCMTDData->dwRptr);
		if (dwNum)
		{
			WaveFileManager();

			pCMTDUnit = &pCMTDData->tCMTDUint[pCMTDData->dwRptr%MAX_CMTD_NUM];
			
			memset(szName,0,sizeof(szName));
			
			dwTmp = MDW(0,pGetPara()->addr[0],pGetPara()->addr[1],pGetPara()->addr[2]);
			nOffset = 0;
			sprintf(&szName[nOffset],"%06X",dwTmp);
			
			strcat(szName,"_");
			
			dwTmp = MDW(0,pGetPara()->addr[3],pGetPara()->addr[4],pGetPara()->addr[5]);
			dwTmp = DWBcd2Bin(dwTmp);
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%06X",dwTmp);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%08X",pCMTDUnit->dwDI);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%02u",pCMTDUnit->byType);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%04u",pCMTDUnit->wMPNo);
			
			strcat(szName,"_");
			
			MSec2Time(pCMTDUnit->nOccTime,&tTime);
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%04u%02u%02u",tTime.wYear,tTime.Mon,tTime.Day);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%02u%02u%02u",tTime.Hour,tTime.Min,tTime.Sec);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%02u",tTime.wMSec%1000/10);
			
			if (CMTD_MakeCfg(szName,pCMTDUnit))
			{
				if (CMTD_MakeDat(szName,pCMTDUnit))
				{				
#if(MOS_LINUX)
					chdir(FILE_PATH);
					memset(szCmd,0,sizeof(szCmd));
					sprintf(szCmd,"tar -czf %s.tar.gz %s.cfg %s.dat && rm -rf %s.cfg %s.dat",szName,szName,szName,szName,szName);				
					system(szCmd);
#endif
//					app_Trace("Make File Over:%llX",pCMTDUnit->nOccTime);
					strcpy(szPath,FILE_PATH);
					strcat(szPath,"/");
					strcat(szPath,szName);
					strcat(szPath,".tar.gz");
					UpDateFileLink(pCMTDUnit,szPath,TRUE);
					
					memset(pCMTDUnit,0,sizeof(TCMTDUNIT));
					pCMTDData->dwRptr ++;
				}
			}
		}
	}
}

static void InitWaveRecordPath(void)
{
	char szDir[64];
#if (MOS_LINUX)
	DIR *pDir;
#endif

	strcpy(szDir,FILE_PATH);
	strcat(szDir,"/");

#if (MOS_LINUX)
	pDir = opendir(szDir);
	if (pDir)
		closedir(pDir);
	else
		mkdirs(szDir,777);
#endif
}

static BOOL CMTD_Init(HPARA hPara)
{	
	pCMTDData = MemAlloc(sizeof(TCMTDDATA));
	if (pCMTDData)
	{
		memset(pCMTDData,0,sizeof(TCMTDDATA));
		InitWaveRecordPath();
		InitFileLink();
		os_OnCommand(MCMD_ONTIMEOUT,OnTimeOut);
		os_SetTimer(TIMER_1000MS,1000);		
		return TRUE;
	}
	else
		return FALSE;	
}

static void TK_CMTD(HPARA hPara)
{
	StdTaskEntry(CMTD_Init,hPara,0);
}

void init_CMTD(void)
{
	TTKI tki;

	memset(&tki,0,sizeof(TTKI));
	tki.bNoDetached = NO;
	tki.ifTaskEntry	= (FV_H)TK_CMTD;
	tki.iPri = TP_NORMAL;
	tki.idwStackSize = 0x20000;
	tki.iszName	= "CMTD";
	os_tkInstall(&tki);
}

void ResetWaveData(void)
{	
	if (pCMTDData)
		memset(pCMTDData,0,sizeof(TCMTDDATA));	
}

void ResetWaveFile(void)
{
	char szCmd[64];

	strcpy(szCmd,"rm ");
	strcat(szCmd,FILE_PATH);
	strcat(szCmd,"/");
	strcat(szCmd,"*");
#if(MOS_LINUX)
	system(szCmd);
#endif
	memset(pFileLink,0,sizeof(TFILELINK));
	pFileLink->dwImagicB = IMAGIC_B;
	pFileLink->dwImagicE = IMAGIC_E;
}
