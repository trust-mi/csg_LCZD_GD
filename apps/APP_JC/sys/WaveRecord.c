///////////////////////////////////////////////////////////////
//	文 件 名 :WaveRecord.c
//	文件功能 :故障录波数据处理
//	作    者 :张顺
//	创建时间 :2026年03月18日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "WaveRecord.h"
#include "alarm.h"
TFAULTWAVE *pFaultWave;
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
		strcpy(szPath,FOLDER_WAVE_PATH);
		strcat(szPath,"FileLink.cfg");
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

static void InitWaveRecordPath(void)
{
	char szDir[64];
	DIR *pDir;
	
	strcpy(szDir,FOLDER_WAVE_PATH);	
	pDir = opendir(szDir);
	if (pDir)
		closedir(pDir);
	else
		mkdirs(szDir,777);	
}

static void SaveFileLink(void)
{
	char szPath[128];
	uint32 dwSize;
	TFileWrite tFW;
	
	if (pFileLink)
	{
		strcpy(szPath,FOLDER_WAVE_PATH);
		strcat(szPath,"FileLink.cfg");
		dwSize = sizeof(TFILELINK);
		tFW.iszName = szPath;
		tFW.idwOffset = 0;
		tFW.idwBufLen = dwSize;
		tFW.ipvBuf = pFileLink;
		if (FileWrite(&tFW))
			Trace("FileWrite:%s Fail",szPath);
	}
}

static void UpDateFileLink(TWAVEDATA *pWaveData,char *pName,BOOL bAdd)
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
			for (wI=0;wI<MAX_FILE_NUM;wI++)
			{
				pLinkUnit = &pFileLink->LinkUnit[wI];
				if (strstr(pLinkUnit->szName,pName))
					break;
				else if (strlen(pLinkUnit->szName) == 0)
				{
					if (wNo == 0xFFFF)
						wNo = wI;
				}
			}
			
			if (wI >= MAX_FILE_NUM)
			{
				if (wNo == 0xFFFF)
					bRc = FALSE;
				else
					bRc = TRUE;
				
				if (bRc)
				{
					pLinkUnit = &pFileLink->LinkUnit[wNo];
					pLinkUnit->byType = pWaveData->byFaultType;
					
					MSec2Time(pWaveData->nOccTime,&tTime);
					tTime.wMSec %= 1000;
					tTime.wMSec /= 10;
					tTime.wMSec *= 10;
					pLinkUnit->nOccTime = Time2MSec(&tTime);
					
					MSec2Time(pWaveData->nRecTime,&tTime);
					tTime.wMSec %= 1000;
					tTime.wMSec /= 10;
					tTime.wMSec *= 10;
					pLinkUnit->nRecTime = Time2MSec(&tTime);
					
					pLinkUnit->wMPNo = pWaveData->wMPNo;
					strcpy(pLinkUnit->szName,pName);
					SaveFileLink();
				}
			}
		}
		else
		{
			bRc = FALSE;
			for (wI=0;wI<MAX_FILE_NUM;wI++)
			{
				pLinkUnit = &pFileLink->LinkUnit[wI];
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

static void WaveFileManager(uint8 byFileType)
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
		pDir = opendir(FOLDER_WAVE_PATH);
		if (pDir)
		{
			while (TRUE)
			{
				pEnt = readdir(pDir);
				if (pEnt)
				{
					if (strstr(pEnt->d_name,byFileType==1?".tar.gz":".Dat"))
					{
						if (nNum >= MAX_FILE_NUM)						//文件数量过大 清除所有该类型文件
						{
							strcpy(szCmd,"rm ");
							strcat(szCmd,FOLDER_WAVE_PATH);
							strcat(szCmd,byFileType==1?"*.tar.gz":"*.Dat");
#if(MOS_LINUX)
							system(szCmd);
#endif
							nNum = 0;
							memset(pFileInfo,0,sizeof(TFILEINFO)*MAX_FILE_NUM);
							break;
						}
						strcpy(szPath,FOLDER_WAVE_PATH);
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

void UpDateWave(uint64 nOccTime,uint32 dwLen,uint8 *pData)
{
	TWAVEDATA *pWaveData;
	TDATACFG *pDataCfg;
	TCMTDCFG *pCMTDCfg;
	TANCHANINFO *pAnChInfo;
	uint8 *pBuf;
	uint8 byCh;
	int16 nTmp;
	uint16 wI;
	uint32 dwNum;
	uint32 dwI;
	float fRate;
	float fTmp;
	BOOL bRc;
	
	if (pFaultWave)
	{
		pWaveData = &pFaultWave->tWaveData[pFaultWave->dwWptr%MAX_FAULT_NUM];
		
		if (pWaveData->nOccTime == 0)
			bRc = FALSE;
		else if (pWaveData->nOccTime == nOccTime)
			bRc = FALSE;
		else
			bRc = TRUE;
		
		if (bRc)
		{
			app_Trace("New Fault:%llX-%llX",pWaveData->nOccTime,nOccTime);
			memset(pWaveData,0,sizeof(TWAVEDATA));		
		}
		
		if (pWaveData->nOccTime == 0)
		{			
			if (gUsrCfg.byUsrType == MAR_SHEN_ZHEN || gUsrCfg.byUsrType == MAR_GUI_ZHOU)
			{
				pWaveData->byFileType = 0;
				pWaveData->byChCfg = 0;
			}
			else
			{
				pWaveData->byFileType = 1;
				pWaveData->byChCfg = 1;
			}
			pWaveData->byFaultType = 0;
			pWaveData->nOccTime = nOccTime;
			pWaveData->dwNum = 0;
			if (pWaveData->byFileType == 1)
			{
				pCMTDCfg = &pWaveData->tCMTDCfg;
				pCMTDCfg->dwAnNum = MAX_CH_NUM;
				
				for (dwI=0;dwI<pCMTDCfg->dwAnNum;dwI++)
				{		
					pAnChInfo = &pCMTDCfg->tAnChanInfo[dwI];
					memset(pAnChInfo,0,sizeof(TANCHANINFO));
					
					pAnChInfo->dwI = (uint32)(dwI+1);
					pAnChInfo->Min = -32768;
					pAnChInfo->Max = 32767;
					pAnChInfo->Primary = 1.0;
					pAnChInfo->Secodary = 1.0;
					
					if (pWaveData->byChCfg == 1)
					{
						if (dwI == 1)
							pAnChInfo->a = pGetPara()->Rates[3];
						else if (dwI == 2)
							pAnChInfo->a = pGetPara()->Rates[1];
						else if (dwI == 3)
							pAnChInfo->a = pGetPara()->Rates[4];
						else if (dwI == 4)
							pAnChInfo->a = pGetPara()->Rates[2];
						else
							pAnChInfo->a = pGetPara()->Rates[dwI];
					}
					else
						pAnChInfo->a = pGetPara()->Rates[dwI];
					
					strcpy(pAnChInfo->szPS,"S");
					if (dwI == 0)
					{
						strcpy(pAnChInfo->szID,"UA");
						strcpy(pAnChInfo->szPh,"A");
						strcpy(pAnChInfo->szCcbm,"1PT");
						strcpy(pAnChInfo->szUU,"V");
					}
					else if (dwI == 1)
					{
						if (pWaveData->byChCfg == 1)
						{
							strcpy(pAnChInfo->szID,"IA");
							strcpy(pAnChInfo->szPh,"A");
							strcpy(pAnChInfo->szCcbm,"1CT");
							strcpy(pAnChInfo->szUU,"A");
						}
						else
						{
							strcpy(pAnChInfo->szID,"UB");
							strcpy(pAnChInfo->szPh,"B");
							strcpy(pAnChInfo->szCcbm,"1PT");
							strcpy(pAnChInfo->szUU,"V");				
						}
					}
					else if (dwI == 2)
					{
						if (pWaveData->byChCfg == 1)
						{
							strcpy(pAnChInfo->szID,"UB");
							strcpy(pAnChInfo->szPh,"B");
							strcpy(pAnChInfo->szCcbm,"1PT");
							strcpy(pAnChInfo->szUU,"V");	
						}
						else
						{
							strcpy(pAnChInfo->szID,"UC");
							strcpy(pAnChInfo->szPh,"C");
							strcpy(pAnChInfo->szCcbm,"1PT");
							strcpy(pAnChInfo->szUU,"V");				
						}
					}
					else if (dwI == 3)
					{
						if (pWaveData->byChCfg == 1)
						{
							strcpy(pAnChInfo->szID,"IB");
							strcpy(pAnChInfo->szPh,"B");
							strcpy(pAnChInfo->szCcbm,"1CT");
							strcpy(pAnChInfo->szUU,"A");
						}
						else
						{
							strcpy(pAnChInfo->szID,"IA");
							strcpy(pAnChInfo->szPh,"A");
							strcpy(pAnChInfo->szCcbm,"1CT");
							strcpy(pAnChInfo->szUU,"A");				
						}
					}
					else if (dwI == 4)
					{
						if (pWaveData->byChCfg == 1)
						{
							strcpy(pAnChInfo->szID,"UC");
							strcpy(pAnChInfo->szPh,"C");
							strcpy(pAnChInfo->szCcbm,"1PT");
							strcpy(pAnChInfo->szUU,"V");	
						}
						else
						{
							strcpy(pAnChInfo->szID,"IB");
							strcpy(pAnChInfo->szPh,"B");
							strcpy(pAnChInfo->szCcbm,"1CT");
							strcpy(pAnChInfo->szUU,"A");				
						}
					}
					else
					{
						strcpy(pAnChInfo->szID,"IC");
						strcpy(pAnChInfo->szPh,"C");
						strcpy(pAnChInfo->szCcbm,"1CT");
						strcpy(pAnChInfo->szUU,"A");
					}
				}
				pCMTDCfg->dwDgNum = 0;
				pCMTDCfg->Freq = 50.0;
					
				pCMTDCfg->wRates = 1;
				for (wI=0;wI<pCMTDCfg->wRates;wI++)
				{
					pCMTDCfg->tSimpInfo[wI].dwSampRate = (DWORD)(MAX_SAMPALE_NUM*50);
					pCMTDCfg->tSimpInfo[wI].dwSampNum = 0;
				}
				pCMTDCfg->ft = 1;
				pCMTDCfg->TimeMult = 1.0;
					
				pCMTDCfg->nTriggerTime = nOccTime;
				pCMTDCfg->nDataStartTime = (uint64)(nOccTime-5*20);
			}
			else
			{
				pDataCfg = &pWaveData->tDataCfg;				
				pDataCfg->wAfterNum = 5;
				pDataCfg->wBeforeNum = 5;
				pDataCfg->wCycleNum = MAX_SAMPALE_NUM;				
			}
			memset(pWaveData->tDataUnit,0,sizeof(pWaveData->tDataUnit));
		}
		
		dwNum = dwLen;													//数据长度
		dwNum /= (uint32)(MAX_CH_NUM*sizeof(uint16));					//采样点数
		pBuf = pData;
		for (dwI=0;dwI<dwNum;dwI++)
		{
			if (pWaveData->dwNum >= MAX_DAT_NUM)
				break;
			
			for (byCh=0;byCh<MAX_CH_NUM;byCh++)
			{
				if (pWaveData->byChCfg == 1)
				{
					if (pWaveData->byFileType == 1)
						memcpy(pWaveData->tDataUnit[pWaveData->dwNum].uData[byCh<3?byCh*2:2*(byCh-3)+1],pBuf,sizeof(uint16));
					else
					{
						nTmp = MW(pBuf[1],pBuf[0]);
						fTmp = (float)nTmp;
						
						fRate = pGetPara()->Rates[byCh<3?byCh*2:2*(byCh-3)+1];
						fTmp *= fRate;
						if (byCh < 3)
							fTmp *= 10;
						else
							fTmp *= 1000;
						pWaveData->tDataUnit[pWaveData->dwNum].nData[byCh<3?byCh*2:2*(byCh-3)+1] = (int32)fTmp;						
					}
				}
				else
				{
					if (pWaveData->byFileType == 1)
						memcpy(pWaveData->tDataUnit[pWaveData->dwNum].uData[byCh],pBuf,sizeof(uint16));
					else
					{
						nTmp = MW(pBuf[1],pBuf[0]);
						fTmp = (float)nTmp;
						fRate = pGetPara()->Rates[byCh];
						fTmp *= fRate;
						if (byCh < 3)
							fTmp *= 10;
						else
							fTmp *= 1000;
						pWaveData->tDataUnit[pWaveData->dwNum].nData[byCh] = (int32)fTmp;
					}
				}				
				pBuf += sizeof(int16);
			}			
			pWaveData->dwNum ++;
		}
	}	
}

void StartMakeFile(uint64 nOccTime,uint64 nRecTime,uint8 byType)
{
	TWAVEDATA *pWaveData;
	TCMTDCFG *pCMTDCfg;
	TDATACFG *pDataCfg;
	uint16 wI;
	
	if (pFaultWave)
	{
		pWaveData = &pFaultWave->tWaveData[pFaultWave->dwWptr%MAX_FAULT_NUM];
		pWaveData->nRecTime = nRecTime;
		pWaveData->byFaultType = byType;
		pWaveData->dwDI = 0xE2000085;
		if (pWaveData->byFileType == 1)
		{
			pCMTDCfg = &pWaveData->tCMTDCfg;
			for (wI=0;wI<pCMTDCfg->wRates;wI++)
				pCMTDCfg->tSimpInfo[wI].dwSampNum = pWaveData->dwNum;
		}
		else
		{
			pDataCfg = &pWaveData->tDataCfg;
			pDataCfg->dwSampNum = pWaveData->dwNum;
		}
		pFaultWave->dwWptr ++;
		app_Trace("Start Make File:%llX",pWaveData->nOccTime);
	}
}

static BOOL CMTD_MakeCfg(char *pFileName,TCMTDCFG *pCMTDCfg)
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
	TANCHANINFO *pAnChanInfo;

	strcpy(szFile,pFileName);
	strcat(szFile,".cfg");

	strcpy(szDir,FOLDER_WAVE_PATH);
	strcat(szDir,szFile);
	pFile = fopen(szDir,"w");
	if (pFile)
	{
		pText = MemAlloc(CFG_FILE_SIEZ);
		if (pText)
		{
			memset(pText,0,CFG_FILE_SIEZ);

			sprintf(pText,"%s,%s,%s",gUsrCfg.szFactory,gUsrCfg.szTermType,REV_YEAR);
			strcat(pText,"\r\n");

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%u,%uA,%uD",pCMTDCfg->dwAnNum+pCMTDCfg->dwDgNum,pCMTDCfg->dwAnNum,pCMTDCfg->dwDgNum);
			strcat(pText,"\r\n");

			for (dwI=0;dwI<pCMTDCfg->dwAnNum;dwI++)
			{
				pAnChanInfo = &pCMTDCfg->tAnChanInfo[dwI];
				nOffset = strlen(pText);
				sprintf(&pText[nOffset],"%u,%s,%s,%s,%s,%f,%f,%f,%d,%d,%f,%f,%s",
					pAnChanInfo->dwI,pAnChanInfo->szID,pAnChanInfo->szPh,pAnChanInfo->szCcbm,pAnChanInfo->szUU,
					pAnChanInfo->a,pAnChanInfo->b,pAnChanInfo->skew,
					pAnChanInfo->Min,pAnChanInfo->Max,
					pAnChanInfo->Primary,pAnChanInfo->Secodary,
					pAnChanInfo->szPS);
				strcat(pText,"\r\n");
			}

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%f",pCMTDCfg->Freq);
			strcat(pText,"\r\n");

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%u",pCMTDCfg->wRates);
			strcat(pText,"\r\n");

			for (wI=0;wI<pCMTDCfg->wRates;wI++)
			{
				nOffset = strlen(pText);
				sprintf(&pText[nOffset],"%u,%u",pCMTDCfg->tSimpInfo[wI].dwSampRate,pCMTDCfg->tSimpInfo[wI].dwSampNum);
				strcat(pText,"\r\n");
			}

			MSec2Time(pCMTDCfg->nDataStartTime,&tTime);
			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%02u/%02u/%04u,%02u:%02u:%02u.%03u",
				tTime.Day,tTime.Mon,tTime.wYear,tTime.Hour,tTime.Min,tTime.Sec,tTime.wMSec%1000);
			strcat(pText,"\r\n");

			MSec2Time(pCMTDCfg->nTriggerTime,&tTime);
			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%02u/%02u/%04u,%02u:%02u:%02u.%03u",
				tTime.Day,tTime.Mon,tTime.wYear,tTime.Hour,tTime.Min,tTime.Sec,tTime.wMSec%1000);
			strcat(pText,"\r\n");
			
			if (pCMTDCfg->ft == 0)
				strcat(pText,"ASCII");
			else
				strcat(pText,"BINARY");

			strcat(pText,"\r\n");

			nOffset = strlen(pText);
			sprintf(&pText[nOffset],"%f",pCMTDCfg->TimeMult);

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
	}
	return TRUE;
}

static BOOL CMTD_MakeDat(char *pFileName,TWAVEDATA *pWaveData)
{
	char szDir[128];
	char szFile[96];
	int nRc;
	BOOL bRc;	
	uint32 dwI;
	FILE *pFile;
	TDATAUNIT *pDataUint;
	TCMTDUNIT tCMTDUnit;

	strcpy(szFile,pFileName);
	strcat(szFile,".dat");

	strcpy(szDir,FOLDER_WAVE_PATH);
	strcat(szDir,szFile);
	pFile = fopen(szDir,"ab");
	if (pFile)
	{
		for (dwI=0;dwI<pWaveData->dwNum;dwI++)
		{
			pDataUint = &pWaveData->tDataUnit[dwI];
			tCMTDUnit.dwSimpleNo = (uint32)(pWaveData->dwNum+1);
			tCMTDUnit.dwTimeStamp = (uint32)(pWaveData->dwNum*SAMPALE_CYCLE);
			memcpy(tCMTDUnit.uData,pDataUint->uData,sizeof(tCMTDUnit.uData));
			nRc = fwrite(&tCMTDUnit,1,sizeof(TCMTDUNIT),pFile);

			if (nRc == sizeof(TCMTDUNIT))
				bRc = FALSE;
			else
				bRc = TRUE;
			if (bRc)
			{
				app_Trace("CMTD_MakeDat %s Fail",szDir);
				break;
			}
		}
		fclose(pFile);
	}
	return TRUE;
}

static BOOL MakeWaveDat(char *pFileName,TWAVEDATA *pWaveData)
{
	char szDir[128];
	char szFile[96];
	uint32 dwI;
	int nRc;
	BOOL bRc;
	FILE *pFile;
	TDATACFG *pDataCfg;
		
	strcpy(szFile,pFileName);
	strcat(szFile,".Dat");
	strcpy(szDir,FOLDER_WAVE_PATH);
	strcat(szDir,szFile);
	pFile = fopen(szDir,"ab");
	if (pFile)
	{
		pDataCfg = &pWaveData->tDataCfg;
		nRc = fwrite(pDataCfg,1,sizeof(TDATACFG),pFile);
		if (nRc == sizeof(TDATACFG))
		{
			for (dwI=0;dwI<pDataCfg->dwSampNum;dwI++)
			{
				nRc = fwrite(&pWaveData->tDataUnit[dwI],1,sizeof(TDATAUNIT),pFile);
				if (nRc == sizeof(TDATAUNIT))
					bRc = FALSE;
				else
					bRc = TRUE;
				if (bRc)
				{
					app_Trace("MakeWaveDat Dat Fail:%s",szDir);
					break;
				}
			}
		}
		else
			app_Trace("MakeWaveDat Cfg Fail:%s",szDir);
		fclose(pFile);
	}
	return TRUE;
}

static void OnTimeOut(void)
{
	TWAVEDATA *pWaveData;
	char szName[96];
	char szPath[128];
#if(MOS_LINUX)
	char szCmd[512];
#endif
	uint32 dwTmp;
	uint32 dwNum;
	int nOffset;
	TTime tTime;
	
	if (pFaultWave)
	{
		dwNum = (uint32)(pFaultWave->dwWptr-pFaultWave->dwRptr);
		if (dwNum)
		{			
			pWaveData = &pFaultWave->tWaveData[pFaultWave->dwRptr%MAX_FAULT_NUM];
			
			memset(szName,0,sizeof(szName));
			
			dwTmp = MDW(0,pGetPara()->addr[0],pGetPara()->addr[1],pGetPara()->addr[2]);
			nOffset = 0;
			sprintf(&szName[nOffset],"%06X",dwTmp);
			
			strcat(szName,"_");
			
			dwTmp = MDW(0,pGetPara()->addr[3],pGetPara()->addr[4],pGetPara()->addr[5]);
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%06X",dwTmp);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%08X",pWaveData->dwDI);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%02u",pWaveData->byFaultType);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%04u",pWaveData->wMPNo);
			
			strcat(szName,"_");
			
			MSec2Time(pWaveData->nOccTime,&tTime);
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%04u%02u%02u",tTime.wYear,tTime.Mon,tTime.Day);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%02u%02u%02u",tTime.Hour,tTime.Min,tTime.Sec);
			
			strcat(szName,"_");
			
			nOffset = strlen(szName);
			sprintf(&szName[nOffset],"%02u",tTime.wMSec%1000/10);
			
			WaveFileManager(pWaveData->byFileType);
			if (pWaveData->byFileType == 1)
			{
				if (CMTD_MakeCfg(szName,&pWaveData->tCMTDCfg))
				{
					if (CMTD_MakeDat(szName,pWaveData))
					{				
#if(MOS_LINUX)
						chdir(FOLDER_WAVE_PATH);
						memset(szCmd,0,sizeof(szCmd));
						sprintf(szCmd,"tar -czf %s.tar.gz %s.cfg %s.dat && rm -rf %s.cfg %s.dat",szName,szName,szName,szName,szName);				
						system(szCmd);
#endif
						app_Trace("Make File Over:%llX",pWaveData->nOccTime);
						strcpy(szPath,FOLDER_WAVE_PATH);
						strcat(szPath,szName);
						strcat(szPath,".tar.gz");
						UpDateFileLink(pWaveData,szPath,TRUE);
						
						memset(pWaveData,0,sizeof(TWAVEDATA));
						pFaultWave->dwRptr ++;
					}
				}
			}
			else
			{
				if (MakeWaveDat(szName,pWaveData))
				{
					app_Trace("Make File Over:%llX",pWaveData->nOccTime);					
					
					strcpy(szPath,FOLDER_WAVE_PATH);
					strcat(szName,".Dat");
					strcat(szPath,szName);
					UpDateFileLink(pWaveData,szPath,TRUE);
					
					memset(pWaveData,0,sizeof(TWAVEDATA));
					pFaultWave->dwRptr ++;
				}				
			}
		}
		else
		{
			if (pFaultWave->dwRptr || pFaultWave->dwWptr)
			{
				pFaultWave->dwRptr = 0;
				pFaultWave->dwWptr = 0;
				memset(pFaultWave,0,sizeof(TFAULTWAVE));
			}
		}
	}
}

static BOOL WaveRec_Init(HPARA hPara)
{	
	pFaultWave = MemAlloc(sizeof(TFAULTWAVE));
	if (pFaultWave)
	{
		memset(pFaultWave,0,sizeof(TFAULTWAVE));
		InitWaveRecordPath();
		InitFileLink();
		os_OnCommand(MCMD_ONTIMEOUT,OnTimeOut);
		os_SetTimer(TIMER_1000MS,1000);
		app_Trace("WaveRec Init OK !!!");
		return TRUE;
	}
	else
		return FALSE;	
}

static void TK_WaveRec(HPARA hPara)
{
	StdTaskEntry(WaveRec_Init,hPara,0);
}

void init_WaveRec(void)
{
	TTKI tki;
	
	memset(&tki,0,sizeof(TTKI));
	tki.bNoDetached = NO;
	tki.ifTaskEntry	= (FV_H)TK_WaveRec;
	tki.iPri = TP_NORMAL;
	tki.idwStackSize = 0x20000;
	tki.iszName	= "WaveRec";
	os_tkInstall(&tki);
}

void ResetWaveData(void)
{	
	if (pFaultWave)
		memset(pFaultWave,0,sizeof(TFAULTWAVE));	
}

void ResetWaveFile(void)
{
	if (pFileLink)
	{
		memset(pFileLink,0,sizeof(TFILELINK));
		pFileLink->dwImagicB = IMAGIC_B;
		pFileLink->dwImagicE = IMAGIC_E;
	}
}