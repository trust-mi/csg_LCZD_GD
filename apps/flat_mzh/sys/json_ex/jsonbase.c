///////////////////////////////////////////////////////////////
//	文 件 名 :jsonbase.c
//	文件功能 :json 操作
//	作    者 : 马玉可
//	创建时间 : 2021年3月16日
//	项目名称 : ECU
//	操作系统 :
//	备    注 :
//	历史记录 :
//////////////////////////////////////////////////////////////
#include <stdio.h>
#include <stdlib.h>
#include "oopType.h"
#include "gdw698base.h"
#include "userdb.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "jsonex.h"
#if(MOS_LINUX)
#include <unistd.h>
#endif

TJSONUPInfo *pGetJSonUPInfo(void)
{
	return &gJSonUP;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : IsThreePhaseMeter
//	函数功能 : 判断是否是三相表用户
//	处理过程 :
//	备    注 : 用户类型是江苏指定的
//	作    者 : myk
//	时    间 : 2022年1月6日
//	返 回 值 : BOOL
//	参数说明 : byType: 用户类型
///////////////////////////////////////////////////////////////
BOOL IsThreePhaseMeter(uint8 byType)
{
	switch(byType)
	{
	case 22:
	case 24:
	case 33:
	case 34:
	case 35:
	case 72:
	case 74:
	case 87:
	case 106:
	case 115:return TRUE;
	default:
		return FALSE;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetDoubleData
//	函数功能 : Bin数据变成double格式
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2022年1月6日
//	返 回 值 : uint8 已处理过的字节数
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint8 GetDoubleData(uint32 dwOAD,uint8 *pIn,double *pOut,TTime *pTime,BOOL bAdd)
{
uint8 *pBuf = NULL;
uint8 byNum=0;
uint32 dwTmp;
uint32 dwEE=0xEEEEEEEE;
int32 lTmp;
uint16 wTmp,wSize;
short sTmp;
uint16 wEE=0xEEEE;
DATETIME_S DateTime;

	if (HHBYTE(dwOAD) == 0x00)//Energy
	{
		byNum = 1;
		pBuf = pIn;
		if(bAdd)
			pBuf += 1;
		if (((HLBYTE(dwOAD)&0xF0)==0x30) || ((HLBYTE(dwOAD)&0xF0)==0x40))
		{
			wSize = gdw698Buf_double_long(pBuf,&lTmp,TD12);
			if (dwEE == (uint32)lTmp)
				byNum = 0;
			else
			{
				if (lTmp >= 0)
					*pOut = (double)((lTmp/100)*1.0+(lTmp%100)*0.01);
				else
				{
					lTmp = (0-lTmp);
					*pOut = (double)(((lTmp/100)*1.0+(lTmp%100)*0.01)*(-1.0));
				}
			}
		}
		else
		{
			wSize = gdw698Buf_double_long_unsigned(pBuf,&dwTmp,TD12);
			if (dwEE == dwTmp)
				byNum = 0;
			else
				*pOut = (double)((dwTmp/100)*1.0+(dwTmp%100)*0.01);
		}
		if(bAdd)
			pBuf += wSize;
	}
	else if (HHBYTE(dwOAD) == 0x10)//Demand
	{
		byNum = 1;
		pBuf = pIn;
		pBuf += 2;
		if (((HLBYTE(dwOAD)&0xF0)==0x30) || ((HLBYTE(dwOAD)&0xF0)==0x40))
		{
			pBuf += 1;
			wSize = gdw698Buf_double_long(pBuf,&lTmp,TD12);
			if (dwEE == (uint32)lTmp)
				byNum = 0;
			else
			{
				if (lTmp >= 0)
					*pOut = (double)((lTmp/10000)*1.0+(lTmp%10000)*0.0001);
				else
				{
					lTmp = (0-lTmp);
					*pOut = (double)(((lTmp/10000)*1.0+(lTmp%10000)*0.0001)*(-1.0));
				}
				pBuf += wSize;
				pBuf += 1;
				wSize = gdw698buf_DATETIME_S(pBuf,&DateTime,TD12);
				pBuf += wSize;
				DATETIME_S_Time(&DateTime,pTime,TD12);
			}
		}
		else
		{
			pBuf += 1;
			wSize = gdw698Buf_double_long_unsigned(pBuf,&dwTmp,TD12);
			if (dwEE == dwTmp)
				byNum = 0;
			else
			{
				*pOut = (double)((dwTmp/10000)*1.0+(dwTmp%10000)*0.0001);
				pBuf += wSize;
				pBuf += 1;
				wSize = gdw698buf_DATETIME_S(pBuf,&DateTime,TD12);
				pBuf += wSize;
				DATETIME_S_Time(&DateTime,pTime,TD12);
			}
		}
	}
	else if (HHBYTE(dwOAD) == 0x20)	//Variable
	{
		byNum = 1;
		pBuf = pIn;
		if(bAdd)
			pBuf += 1;
		if (HLBYTE(dwOAD) == 0x00)//Voltage
		{
			wSize = gdw698Buf_long_unsigned(pBuf,&wTmp,TD12);
			if (wEE == wTmp)
				byNum = 0;
			else
				*pOut = (double)((wTmp/10)*1.0+(wTmp%10)*0.1);
		}
		else if (HLBYTE(dwOAD) == 0x01)//Current
		{
			wSize = gdw698Buf_double_long(pBuf,&lTmp,TD12);
			if (dwEE == (uint32)lTmp)
				byNum = 0;
			else
			{
				if (lTmp >= 0)
					*pOut = (double)((lTmp/1000)*1.0+(lTmp%1000)*0.001);
				else
				{
					lTmp = (0-lTmp);
					*pOut = (double)(((lTmp/1000)*1.0+(lTmp%1000)*0.001)*(-1.0));
				}
			}
		}
		else if ((HLBYTE(dwOAD)==0x04) || (HLBYTE(dwOAD)==0x05))//Power
		{
			wSize = gdw698Buf_double_long(pBuf,&lTmp,TD12);
			if (dwEE == (uint32)lTmp)
				byNum = 0;
			else
			{
				if (lTmp >= 0)
					*pOut = (double)((lTmp/10)*1.0+(lTmp%10)*0.1);
				else
				{
					lTmp = (0-lTmp);
					*pOut = (double)(((lTmp/10)*1.0+(lTmp%10)*0.1)*(-1.0));
				}
			}
		}
		else if (HLBYTE(dwOAD) == 0x0A)	//Factor
		{
			wSize = gdw698Buf_long(pBuf,&sTmp,TD12);
			if (wEE == (uint16)sTmp)
				byNum = 0;
			else
			{
				if (sTmp >= 0)
					*pOut = (double)((sTmp/1000)*1.0+(sTmp%1000)*0.001);
				else
				{
					sTmp = (short)(0-sTmp);
					*pOut = (double)(((sTmp/1000)*1.0+(sTmp%1000)*0.001)*(-1.0));
				}
			}
		}
		if(bAdd)
			pBuf += wSize;
	}
	if(byNum && bAdd)
		return (uint8)(pBuf-pIn);
	else
		return byNum;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : OAD_Data2Str
//	函数功能 : Bin数据变成string格式
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2022年1月6日
//	返 回 值 : BOOL
//	参数说明 : 
///////////////////////////////////////////////////////////////
BOOL OAD_Data2Str(uint32 dwOAD,uint8 *pIn,char *pOut)
{
uint8 *pBuf = pIn;
uint32 dwTmp;
uint16 wTmp;
int32 lTmp;
short sTmp;
BOOL bRc=TRUE;

	CHECKPTR(pBuf,FALSE);
	if(HHBYTE(dwOAD) == 0x00)
	{
		if(((HLBYTE(dwOAD)&0xF0)==0x30) || ((HLBYTE(dwOAD)&0xF0)==0x40))
		{
			gdw698Buf_double_long(pBuf,&lTmp,TD12);
			if(0xEEEEEEEE == (uint32)lTmp)
				bRc = FALSE;
			else
			{
				if(lTmp >= 0)
					DF_sprintf(pOut,"%u.%02u",lTmp/100,lTmp%100);
				else
				{
					lTmp = (0-lTmp);
					DF_sprintf(pOut,"-%u.%02u",lTmp/100,lTmp%100);
				}
			}
		}
		else
		{
			gdw698Buf_double_long_unsigned(pBuf,&dwTmp,TD12);
			if(0xEEEEEEEE == dwTmp)
				bRc = FALSE;
			else
				DF_sprintf(pOut,"%u.%02u",dwTmp/100,dwTmp%100);
		}
	}
	else if(HHBYTE(dwOAD) == 0x20)
	{
		if(HLBYTE(dwOAD) == 0x00)
		{
			gdw698Buf_long_unsigned(pBuf,&wTmp,TD12);
			if (0xEEEE == wTmp)
				bRc = FALSE;
			else
				DF_sprintf(pOut,"%u.%01u",wTmp/10,wTmp%10);
		}
		else if(HLBYTE(dwOAD) == 0x01)
		{
			gdw698Buf_double_long(pBuf,&lTmp,TD12);
			if (0xEEEEEEEE == (uint32)lTmp)
				bRc = FALSE;
			else
			{
				if (lTmp >= 0)
					DF_sprintf(pOut,"%u.%03u",lTmp/1000,lTmp%1000);
				else
				{
					lTmp = (long)(0-lTmp);
					DF_sprintf(pOut,"-%u.%03u",lTmp/1000,lTmp%1000);
				}
			}
		}
		else if((HLBYTE(dwOAD)==0x04) || (HLBYTE(dwOAD)==0x05))
		{
			gdw698Buf_double_long(pBuf,&lTmp,TD12);
			if (0xEEEEEEEE == (uint32)lTmp)
				bRc = FALSE;
			else
			{
				if (lTmp >= 0)
					DF_sprintf(pOut,"%u.%01u",lTmp/10,lTmp%10);
				else
				{
					lTmp = (long)(0-lTmp);
					DF_sprintf(pOut,"-%u.%01u",lTmp/10,lTmp%10);
				}
			}
		}
		else if(HLBYTE(dwOAD) == 0x0A)
		{
			gdw698Buf_long(pBuf,&sTmp,TD12);
			if (0xEEEE == (uint16)sTmp)
				bRc = FALSE;
			else
			{
				if (sTmp >= 0)
					DF_sprintf(pOut,"%u.%03u",sTmp/1000,sTmp%1000);
				else
				{
					sTmp = (short)(0-sTmp);
					DF_sprintf(pOut,"-%u.%03u",sTmp/1000,sTmp%1000);
				}
			}
		}
		else
			bRc = FALSE;
	}
	else
		bRc = FALSE;
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Get_MeterData
//	函数功能 : 从数据库读取历史数据
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2021年3月30日
//	返 回 值 : BOOL
//	参数说明 : bTP: 是否返回6041、6042,放在pdwData中
///////////////////////////////////////////////////////////////
BOOL Get_MeterData(uint8 dataType,uint32 mainOAD,uint32 subOAD,uint32 timeMins,uint16 wMPSeq,BOOL bTP,uint32 *pdwData,uint8 *pOut,uint8 *byLen)
{
uint8 data[512]={0};
uint8 buf[100]={0};
uint8 byI,byoffset;
uint16 wTmp,wLen=0;
BOOL bRes=FALSE;
uint32 dwNum=0;
uint32 dwTmp1,dwTmp2;
uint32 dwOAD[3]={0};
uint8 oadNum=1;
DATETIME_S dtime;
TTime time1;

	dwOAD[0] = subOAD;
	if(bTP)
	{
		dwOAD[1] = 0x60410200;
		dwOAD[2] = 0x60420200;
		oadNum   = 3;
	}
	switch(dataType)
	{
	case DATA_01:
		dwTmp1 = timeMins;
		dwTmp2 = timeMins+1;break;
	case DATA_15:
		dwTmp1 = timeMins;
		dwTmp2 = timeMins+15;break;
	case DATA_DAY:
		dwTmp1 = timeMins/1440*1440 - 1;
		dwTmp2 = dwTmp1+1440;
		break;
	default:break;
	}
	wLen = sizeof(data);
	if(gdw698_read_record(0,wMPSeq,dwTmp1*60,dwTmp2*60,mainOAD,subOAD&0xFFFFFF00,data,&wLen))
	{
		for( byI=0; byI<oadNum; byI++ )
		{
			byoffset = 0;
			if( get_data_content(dwOAD[byI],&data[0],buf,&wTmp) )
			{
				switch(buf[byoffset])
				{
				case dt_long:
				case dt_double_long:
				case dt_long_unsigned:
				case dt_double_long_unsigned:
					memcpy(pOut,&buf[byoffset],wTmp);
					*byLen = (uint8)wTmp;
					bRes = TRUE;
					break;
				case dt_array:
				case dt_structure:
					byoffset++;
					gdw698Buf_Num(&buf[byoffset],&dwNum,TD12);
					if(dwNum)
					{
						memcpy(pOut,&buf[byoffset],(wTmp-byoffset));
						*byLen = (uint8)(wTmp-byoffset);
						bRes = TRUE;
					}
					break;
				case dt_datetime_s:
					byoffset++;
					byoffset += (uint8)gdw698buf_DATETIME_S(&buf[byoffset],&dtime,TD12);
					DATETIME_S_Time(&dtime,&time1,TD12);
					if(dwOAD[byI]==0x60410200)
						pdwData[0] = Time2Sec(&time1);
					else if(dwOAD[byI]==0x60420200)
						pdwData[1] = Time2Sec(&time1);
					break;
				default:break;
				}
			}
		}
	}
	return bRes;
}
//////////////////////////////////////////////////////////
//	函 数 名 : GetJsonName
//	函数功能 : 获取文件名
//	处理过程 : 
//	备    注 :
//	作    者 : myk
//	时    间 : 2022年1月8日
//	返 回 值 : void
//	参数说明 : nameType: 文件类型, bExt:是否带扩展名 .json
//////////////////////////////////////////////////////////
void GetJsonName(uint8 fileType,BOOL bExt, char *pFileName)
{
TTime Time1;
uint32 dwTime;
char szFullName[120] = {0};
char szFileName[100]  = {0};
char szTmpName[100]  = {0};
TSA ecusa;

    GetTime(&Time1);
	dwTime = Time2Min(&Time1);
	memset(&ecusa,0,sizeof(TSA));
	GetSysCfgTSA(&ecusa);
#if(MOS_MSVC)
	strcpy(szFullName,"C:/DF6203FS/INFO/");
#else
	strcpy(szFullName,"/home/admin/");
#endif

	if(fileType==FILE_FRZ)
	{
		CreatAppDir(szFullName);
		dwTime = (dwTime/1440)*1440 - 1440;
		Min2Time(dwTime,&Time1);
		strcpy(szFileName,"frz_data_");
	#if(VER_2022)
		sprintf(szTmpName,"%02x%02x%02x%02x%02x%02x_",ecusa.addr[0],ecusa.addr[1],ecusa.addr[2],ecusa.addr[3],ecusa.addr[4],ecusa.addr[5]);
	#else
		sprintf(szTmpName,"%02x%02x%02x%02x%02x%02x_",ecusa.addr[5],ecusa.addr[4],ecusa.addr[3],ecusa.addr[2],ecusa.addr[1],ecusa.addr[0]);
	#endif
		strcat(szFileName,szTmpName);
		memset(szTmpName,0,sizeof(szTmpName));
		sprintf(szTmpName,"%04d%02d%02d",Time1.wYear,Time1.Mon,Time1.Day);
		strcat(szFileName,szTmpName);
		if(bExt)
		{
			strcat(szFileName,".json");
			strcat(szFullName,szFileName);
			memcpy(pFileName,szFullName,strlen(szFullName));
		}
		else
			memcpy(pFileName,szFileName,strlen(szFileName));
	}
    else
	{
		strcat(szFullName,"realtime_data/");
		CreatAppDir(szFullName);
		
		strcpy(szFileName,"realtime_data_");
	#if(VER_2022)
		sprintf(szTmpName,"%02x%02x%02x%02x%02x%02x_",ecusa.addr[0],ecusa.addr[1],ecusa.addr[2],ecusa.addr[3],ecusa.addr[4],ecusa.addr[5]);	
	#else	
		sprintf(szTmpName,"%02x%02x%02x%02x%02x%02x_",ecusa.addr[5],ecusa.addr[4],ecusa.addr[3],ecusa.addr[2],ecusa.addr[1],ecusa.addr[0]);
	#endif	
		strcat(szFileName,szTmpName);
		memset(szTmpName,0,sizeof(szTmpName));
		sprintf(szTmpName,"%04u%02u%02u%02u%02u",Time1.wYear,Time1.Mon,Time1.Day,Time1.Hour,Time1.Min);
		strcat(szFileName,szTmpName);
		if(bExt)
		{
			strcat(szFileName,".json");
			strcat(szFullName,szFileName);
			memcpy(pFileName,szFullName,strlen(szFullName));
		}
		else
			memcpy(pFileName,szFileName,strlen(szFileName));
	}	
}

void JsonFileZip(uint8 fileType,BOOL bSuffix)
{
TJSONUPInfo *pUPInfo= pGetJSonUPInfo();
#if(MOS_LINUX)
char jsonFileName[64];
char cmdText[256];

	if(fileType==FILE_FRZ)
		chdir("/home/admin");
	else
		chdir("/home/admin/realtime_data");
	memset(jsonFileName,0,sizeof(jsonFileName));
	GetJsonName(fileType,bSuffix,jsonFileName);
	memset(cmdText,0,sizeof(cmdText));
	DF_sprintf(cmdText,"tar -cvf %s.tar %s.json && rm -rf %s.json",jsonFileName,jsonFileName,jsonFileName);
	system(cmdText);
	memset(cmdText,0,sizeof(cmdText));
	DF_sprintf(cmdText,"bzip2 -z %s.tar",jsonFileName);
	system(cmdText);
	if(fileType==FILE_REAL)
	{
		strcat(jsonFileName,".tar.bz2");
		memset(pUPInfo->szFullFileName,'\0',sizeof(pUPInfo->szFullFileName));
		strcpy(pUPInfo->szFullFileName,"/home/admin/realtime_data/");
		strcat(pUPInfo->szFullFileName,jsonFileName);
	}
#endif
}
///////////////////////////////////////////////////////////////
//	函 数 名 : AutoClearJson
//	函数功能 : 自动删除json数据
//	处理过程 : 日冻结删除7天前的，实时数据删除12个小时前的
//	备    注 :
//	作    者 : myk
//	时    间 : 2021年3月30日
//	返 回 值 : void
//	参数说明 : pTime: 当前时间, byType: file类型
///////////////////////////////////////////////////////////////
void AutoClearJsonData(TTime *pTime,uint8 byType)
{
#if(MOS_LINUX)
char cmdText[50] = {0};
uint32 dwMins=0,dwTmp;
TTime time1;
uint8 byI;

	if(TimeIsValid(pTime))
	{
		dwMins = Time2Min(pTime);
		switch(byType)
		{
		case FILE_FRZ:
			chdir("/home/admin");
			dwMins = dwMins/1440*1440;
			for( byI=0; byI<7; byI++ )
			{
				dwTmp = dwMins - (7+byI)*1440;
				Min2Time(dwTmp,&time1);
				DF_sprintf(cmdText,"rm -rf *_%04d%02d%02d.*",time1.wYear,time1.Mon,time1.Day);
				system(cmdText);
			}
			sync();
			break;
		case FILE_REAL:
			chdir("/home/admin/realtime_data/");
			for( byI=0; byI<12; byI++ )
			{
				dwTmp = dwMins - (12+byI)*60;
				Min2Time(dwTmp,&time1);
				DF_sprintf(cmdText,"rm -rf *_%04d%02d%02d%02d*",time1.wYear,time1.Mon,time1.Day,time1.Hour);
				system(cmdText);
			}
			sync();
			break;
		default: break;
		}
	}
#endif
}
