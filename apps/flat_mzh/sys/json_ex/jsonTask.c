///////////////////////////////////////////////////////////////
//	FileName	:jsonTask.c
//	FileFunc	:JsonFile Daemon
//	Author		:myk
//	CreatTime	:2022-01-04
//	Project		:ECU
//  Remarks		:The file's format is UTF-8,Don't modification,
//               do not use chinese characters
///////////////////////////////////////////////////////////////
#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "oopType.h"
#include "gdw698base.h"
#include "usros.h"
#include "userdb.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "jsonex.h"

typedef struct _TJSonFile{
	uint32 min1_OAD_D[MAX_DX_MIN1_OADS];
	uint32 min15_OAD_D[MAX_DX_MIN15_OADS];
	uint32 min1_OAD_S[MAX_SX_MIN1_OADS];
	uint32 min15_OAD_S[MAX_SX_MIN15_OADS];
	uint32 day_OAD[MAX_DAY_OADS];
	uint32 mon_OAD[MAX_MON_OADS];
}TJSonFile;

typedef struct _TJSonData{
	TJSonData_DX CurData_DX[MAX_DX_MP_NUM];
	TJSonData_SX CurData_SX[MAX_SX_MP_NUM];
	uint16 wMPListD[MAX_DX_MP_NUM];
	uint16 wMPListS[MAX_SX_MP_NUM];
}TJSonData;

typedef struct _TJSonTask{
	TJSonFile jsonFileInfo;
	TJSonData jsonData;
	uint32 additionTimeMins;
	uint32 fullTimeMins;
	uint32 DaySaveTimeMins;
	uint8  realType;//real json is total or additional
	BOOL bMakeFile;
}TJSonTask;

#if(MOS_MSVC)
extern void InitMemManage(void);
extern void TraceMemManage(char *pStr);
#endif
#define MTTIME_JSON  130

const TDevRealData DevRealData[] = 
{
	{"20000201(A相电压)",				0x20000201},
	{"20000202(B相电压)",				0x20000202},
	{"20000203(C相电压)",				0x20000203},

	{"20010201(A相电流)",				0x20010201},
	{"20010202(B相电流)",		        0x20010202},
	{"20010203(C相电流)",			    0x20010203},

	{"20010400(零线电流)",		       	0x20010400},
	{"20010500(剩余电流)",			   	0x20010500},

	{"20040201(总有功功率)",		    0x20040201},
	{"20040202(A相有功功率)",		    0x20040202},
	{"20040203(B相有功功率)",		    0x20040203},
	{"20040204(C相有功功率)",			0x20040204},

	{"43140506(室外温度)",			   	0x43140506},
	{"43140505(室内温度)",			   	0x43140505},

	{"43140501(空调设置温度)",	   		0x43140501},
	{"43140400(空调开关机状态)",		0x43140400},

	{"43110502(热水器加热温度)",		0x43110502},
	{"43110400(热水器开关机状态)",		0x43110400},

	{"00100201(正向有功总电能)",		0x00100201},
	{"00100203(正向有功峰电能)",		0x00100203},
	{"00100205(正向有功谷电能)",		0x00100205},

	{"00200201(反向有功总电能)",		0x00200201},
	{"00200203(反向有功峰电能)",		0x00200203},
	{"00200205(反向有功谷电能)",		0x00200205}
};
/////////////////////////////////////////////////////////////
//	Func Name : _IsNeedReport
//	Function  : if the meter need to make json file
//	Proce     : RS485 Meter is not
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-6
/////////////////////////////////////////////////////////////
static BOOL _IsNeedReport(uint16 wSeq,TSA *pSA,uint8 *pUser)
{
OOP_METER_T cfg;
BOOL bRc = FALSE;
	
	memset(&cfg,0,sizeof(OOP_METER_T));
	if(GetMP698Para(wSeq,&cfg))
	{
		if(((HIWORD(cfg.basic.port.value)==0xF208) || (HIWORD(cfg.basic.port.value)==0xF209))&&
			((cfg.basic.protocol==2)||(cfg.basic.protocol==3)))
		{
			memcpy(pSA,&cfg.basic.tsa,sizeof(TSA));
			*pUser = cfg.basic.userType;
			bRc = TRUE;
		}
	}
	return bRc;
}
/////////////////////////////////////////////////////////////
//	Func Name : _MakeDayJsonFileD
//	Function  : Make Day's frzone json file for Single phase meter
//	Proce     :
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-6
/////////////////////////////////////////////////////////////
static void _MakeDayJsonFileD(uint16 wMPSeq,uint16 wNo,TSA *pSa)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
cJSON *pRoot = NULL;
cJSON *pItem = NULL;
cJSON *pData = NULL;
cJSON *pValue = NULL;
cJSON *pArray = NULL;
char *pBuf = NULL;
TDX_Curv15 *pCurve15;
TDX_Curv1  *pCurve1;
char szTmp[128]={0};
TTime Time;
uint8 byIndex;
uint8 byI,byK;
uint8 byLen=0,byDataLen=0;
uint8 byNum,byOffset;
uint8 byData[100]={0};
uint16 wIndex;
double dfData;
uint32 dwData[2]={0};
uint32 dwTime,dwOAD;

	pRoot = cJSON_CreateObject();
	if(pRoot)
	{
		for( byIndex=0; byIndex<(pSa->len+1); byIndex++ )
		{
		#if(VER_2022)
			byLen += Hex2ASCII(pSa->addr[byIndex],&szTmp[byLen],TRUE);
		#else
			byLen += Hex2ASCII(pSa->addr[pSa->len-byIndex],&szTmp[byLen],TRUE);
		#endif
		}
		cJSON_AddStringToObject(pRoot,"addr",szTmp);
		
		pItem = cJSON_CreateArray();//Data:Mp
		if(pItem)
		{
			cJSON_AddItemToObject(pRoot,"itemList",pItem);	
			for( byIndex=0; byIndex<2; byIndex++ )
			{
				byOffset = 0;
				dwOAD = pTask->jsonFileInfo.day_OAD[byIndex];
				Get_MeterData(DATA_DAY,0x50040200,dwOAD,pTask->DaySaveTimeMins,wMPSeq,TRUE,dwData,byData,&byDataLen);
				byOffset++;//the number of element
				for( byI=1; byI<=5; byI++ )
				{
					dwOAD += 1;
					pData = cJSON_CreateObject(); //Day
					if(pData)
					{
						cJSON_AddItemToArray(pItem,pData);	
						cJSON_AddStringToObject(pData,"type","5004");
						memset(szTmp,0,sizeof(szTmp));
						byLen = 0;
						for( byK=0; byK<4; byK++ )
							byLen += Hex2ASCII((uint8)(dwOAD>>(24-byK*8)),&szTmp[byLen],FALSE);
						cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
						
						memset(&Time,0,sizeof(TTime));
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(dwData[0],&Time);
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"ot",szTmp);	//successful time
						
						memset(&Time,0,sizeof(TTime));
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(dwData[1],&Time);//23:59:00
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"dt",szTmp);	//save time
						
						cJSON_AddNumberToObject(pData,"intv",1);
						cJSON_AddNumberToObject(pData,"num",1);
						
						pArray = cJSON_CreateArray();
						if(pArray)
						{
							cJSON_AddItemToObject(pData,"dl",pArray);
							byNum = GetDoubleData(dwOAD,&byData[byOffset],&dfData,&Time,TRUE);
							byOffset += byNum;
							if(byNum)
							{
								if(HHBYTE(dwOAD) == 0x00)
									pValue = cJSON_CreateNumber(dfData);
								else
								{
									pValue = cJSON_CreateObject();
									if(pValue)
									{
										cJSON_AddNumberToObject(pValue,"mv",dfData);
										memset(szTmp,0,sizeof(szTmp));
										DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
										cJSON_AddStringToObject(pValue,"mdt",szTmp);
									}
								}
							}
							else
								pValue = cJSON_CreateNull();
							if(pValue)
								cJSON_AddItemToArray(pArray,pValue);
						}
						else
							cJSON_Delete(pData);
					}
				}
			}
			GetTime(&Time);
			if(Time.Day==1)
			{
				for( byIndex=0; byIndex<2; byIndex++ )//MAX_MON_OADS
				{
					byOffset = 0;
					dwOAD = pTask->jsonFileInfo.mon_OAD[byIndex];
					Get_MeterData(DATA_MON,0x50060200,dwOAD,pTask->DaySaveTimeMins,wMPSeq,TRUE,dwData,byData,&byDataLen);
					byOffset++;
					for( byI=1; byI<=5; byI++ )
					{
						dwOAD += 1;
						pData = cJSON_CreateObject();//Mon
						if(pData)
						{
							cJSON_AddItemToArray(pItem,pData);	
							cJSON_AddStringToObject(pData,"type","5006");
							memset(szTmp,0,sizeof(szTmp));
							byLen = 0;
							for( byK=0; byK<4; byK++ )
								byLen += Hex2ASCII((uint8)(dwOAD>>(24-byK*8)),&szTmp[byLen],FALSE);
							cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
							
							memset(&Time,0,sizeof(TTime));
							memset(szTmp,0,sizeof(szTmp));
							Sec2Time(dwData[0],&Time);
							DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);							
							cJSON_AddStringToObject(pData,"ot",szTmp);//AcquisitionTime

							memset(&Time,0,sizeof(TTime));
							memset(szTmp,0,sizeof(szTmp));
							Sec2Time(dwData[1],&Time);//23:59:00
							DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
							cJSON_AddStringToObject(pData,"dt",szTmp);//FrozenTime
							
							cJSON_AddNumberToObject(pData,"intv",1);
							cJSON_AddNumberToObject(pData,"num",1);
							
							pArray = cJSON_CreateArray();
							if(pArray)
							{
								cJSON_AddItemToObject(pData,"dl",pArray);	
								byNum = GetDoubleData(dwOAD,&byData[byOffset],&dfData,&Time,TRUE);
								byOffset += byNum;
								if(byNum)
								{
									if(HHBYTE(dwOAD) == 0x10)
									{
										pValue = cJSON_CreateObject();
										if(pValue)
										{
											cJSON_AddNumberToObject(pValue,"mv",dfData);
											memset(szTmp,0,sizeof(szTmp));
											DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
											cJSON_AddStringToObject(pValue,"mdt",szTmp);
										}
									}
									else
										pValue = cJSON_CreateNumber(dfData);
								}
								else
									pValue = cJSON_CreateNull();
								
								if(pValue)
									cJSON_AddItemToArray(pArray,pValue);
							}
							else
								cJSON_Delete(pData);
						}
					}
				}
			}
			pCurve15 = &pTask->jsonData.CurData_DX[wNo].Curve15;
			if(pCurve15)
			{
				for( byIndex=0; byIndex<MAX_DX_MIN15_OADS; byIndex++ )
				{
					dwOAD = pTask->jsonFileInfo.min15_OAD_D[byIndex];
					pData = cJSON_CreateObject();
					if(pData)
					{
						cJSON_AddItemToArray(pItem,pData);	
						cJSON_AddStringToObject(pData,"type","5002");
						
						memset(szTmp,0,sizeof(szTmp));
						byLen = 0;
						for( byI=0; byI<4; byI++ )
							byLen += Hex2ASCII((uint8)(dwOAD>>(24-byI*8)),&szTmp[byLen],FALSE);
						cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
						
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(pCurve15->dwSaveTime[95],&Time);
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"ot",szTmp);//The Last success time of 96
						
						GetTime(&Time);
						dwTime = Time2Min(&Time);
						dwTime = dwTime/1440*1440 - 1;
						Min2Time(dwTime,&Time);
						memset(szTmp,0,sizeof(szTmp));
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"dt",szTmp);//FrozenTime
						
						cJSON_AddNumberToObject(pData,"intv",15);
						cJSON_AddNumberToObject(pData,"num",96);
						
						pArray = cJSON_CreateArray();
						if(pArray)
						{
							cJSON_AddItemToObject(pData,"dl",pArray);
							for( byK=0; byK<96; byK++ )
							{
								if( pCurve15->byFlag[byK/8]&(1<<(byK%8)) )
								{
									byNum = GetDoubleData(dwOAD,&pCurve15->Data[byK][byIndex].byData[0],&dfData,&Time,FALSE);
									if(byNum)
										pValue = cJSON_CreateNumber(dfData);
									else
										pValue = cJSON_CreateNull();
								}
								else
									pValue = cJSON_CreateNull();
								if(pValue)
									cJSON_AddItemToArray(pArray,pValue);
							}
						}
						else
							cJSON_Delete(pData);
					}
				}
			}
			pCurve1 = &pTask->jsonData.CurData_DX[wNo].Curve1;
			if(pCurve1)
			{
				for( byIndex=0 ;byIndex<MAX_DX_MIN1_OADS; byIndex++ )
				{
					dwOAD = pTask->jsonFileInfo.min1_OAD_D[byIndex];
					pData = cJSON_CreateObject();
					if(pData)
					{
						cJSON_AddItemToArray(pItem,pData);	
						cJSON_AddStringToObject(pData,"type","5002");
						memset(szTmp,0,sizeof(szTmp));
						byLen = 0;
						for( byI=0; byI<4; byI++ )
							byLen += Hex2ASCII((uint8)(dwOAD>>(24-byI*8)),&szTmp[byLen],FALSE);
						cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
						
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(pCurve1->dwSaveTime[1439] ,&Time);
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"ot",szTmp);//AcquisitionTime
						GetTime(&Time);
						dwTime = Time2Min(&Time);
						dwTime = dwTime/1440*1440 - 1;
						Min2Time(dwTime,&Time);
						memset(szTmp,0,sizeof(szTmp));
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"dt",szTmp);//FrozenTime
						cJSON_AddNumberToObject(pData,"intv",1);
						cJSON_AddNumberToObject(pData,"num",1440);
						pArray = cJSON_CreateArray();
						if(pArray)
						{
							cJSON_AddItemToObject(pData,"dl",pArray);
							for( wIndex=0; wIndex<1440; wIndex++ )
							{
								if( pCurve1->byFlag[wIndex/8]&(1<<(wIndex%8)))
								{
									byNum = GetDoubleData(dwOAD,&pCurve1->Data[wIndex][byIndex].byData[0],&dfData,&Time,FALSE);
									if(byNum)
										pValue = cJSON_CreateNumber(dfData);
									else
										pValue = cJSON_CreateNull();
								}
								else
									pValue = cJSON_CreateNull();
								if(pValue)
									cJSON_AddItemToArray(pArray,pValue);
							}
						}
						else
							cJSON_Delete(pData);
					}
				}
			}
			pBuf = cJSON_PrintUnformatted(pRoot);
			if (pBuf)
			{
				Write_file(pBuf,strlen(pBuf),FALSE);
				cJSON_free(pBuf);
			//	Trace("Singla meter %d Day frzone json file finish",wMPSeq);
			}
			cJSON_Delete(pRoot);
		}
	}
}
/////////////////////////////////////////////////////////////
//	Func Name : _MakeDayJsonFileS
//	Function  : Make Day's frzone json file for Three phase meter
//	Proce     :
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-6
/////////////////////////////////////////////////////////////
static void _MakeDayJsonFileS(uint16 wMPSeq,uint16 wNo,TSA *pSa)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
cJSON *pRoot = NULL;
cJSON *pItem = NULL;
cJSON *pData = NULL;
cJSON *pValue = NULL;
cJSON *pArray = NULL;
char *pBuf = NULL;
TSX_Curv15 *pCurve15;
TSX_Curv1  *pCurve1;
char szTmp[128]={0};
TTime Time;
uint8 byIndex;
uint8 byI,byK;
uint8 byLen=0,byDataLen=0;
uint8 byNum,byOffset;
uint8 byData[100]={0};
uint16 wIndex;
double dfData;
uint32 dwData[2]={0};
uint32 dwTime,dwOAD;

	pRoot = cJSON_CreateObject();
	if(pRoot)
	{
		for( byIndex=0; byIndex<(pSa->len+1); byIndex++ )
		{
		#if(VER_2022)
			byLen += Hex2ASCII(pSa->addr[byIndex],&szTmp[byLen],TRUE);
		#else
			byLen += Hex2ASCII(pSa->addr[pSa->len-byIndex],&szTmp[byLen],TRUE);
		#endif
		}
		cJSON_AddStringToObject(pRoot,"addr",szTmp);
		
		pItem = cJSON_CreateArray();//Data:Mp
		if(pItem)
		{
			cJSON_AddItemToObject(pRoot,"itemList",pItem);	
			for( byIndex=0; byIndex<MAX_DAY_OADS; byIndex++ )
			{
				byOffset = 0;
				dwOAD = pTask->jsonFileInfo.day_OAD[byIndex];
				Get_MeterData(DATA_DAY,0x50040200,dwOAD,pTask->DaySaveTimeMins,wMPSeq,TRUE,dwData,byData,&byDataLen);
				byOffset++;
				for( byI=1; byI<=5; byI++ )
				{
					dwOAD += 1;
					pData = cJSON_CreateObject(); //Day
					if(pData)
					{
						cJSON_AddItemToArray(pItem,pData);	
						cJSON_AddStringToObject(pData,"type","5004");
						memset(szTmp,0,sizeof(szTmp));
						byLen = 0;
						for( byK=0; byK<4; byK++ )
							byLen += Hex2ASCII((uint8)(dwOAD>>(24-byK*8)),&szTmp[byLen],FALSE);
						cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
						
						memset(&Time,0,sizeof(TTime));
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(dwData[0],&Time);
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"ot",szTmp);	//successful time
						
						memset(&Time,0,sizeof(TTime));
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(dwData[1],&Time);//23:59:00
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"dt",szTmp);	//save time
						
						cJSON_AddNumberToObject(pData,"intv",1);
						cJSON_AddNumberToObject(pData,"num",1);
						
						pArray = cJSON_CreateArray();
						if(pArray)
						{
							cJSON_AddItemToObject(pData,"dl",pArray);
							byNum = GetDoubleData(dwOAD,&byData[byOffset],&dfData,&Time,TRUE);
							byOffset += byNum;
							if(byNum)
							{
								if(HHBYTE(dwOAD) == 0x00)
									pValue = cJSON_CreateNumber(dfData);
								else
								{
									pValue = cJSON_CreateObject();
									if(pValue)
									{
										cJSON_AddNumberToObject(pValue,"mv",dfData);
										memset(szTmp,0,sizeof(szTmp));
										DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
										cJSON_AddStringToObject(pValue,"mdt",szTmp);
									}
								}
							}
							else
								pValue = cJSON_CreateNull();
							if(pValue)
								cJSON_AddItemToArray(pArray,pValue);
						}
						else
							cJSON_Delete(pData);
					}
				}
			}
			GetTime(&Time);
			if(Time.Day==1)
			{
				for( byIndex=0; byIndex<MAX_MON_OADS; byIndex++ )
				{
					byOffset = 0;
					dwOAD = pTask->jsonFileInfo.mon_OAD[byIndex];
					Get_MeterData(DATA_MON,0x50060200,dwOAD,pTask->DaySaveTimeMins,wMPSeq,TRUE,dwData,byData,&byDataLen);
					byOffset++;
					for( byI=1; byI<=5; byI++ )
					{
						dwOAD += 1;
						pData = cJSON_CreateObject();//Mon
						if(pData)
						{
							cJSON_AddItemToArray(pItem,pData);	
							cJSON_AddStringToObject(pData,"type","5006");
							memset(szTmp,0,sizeof(szTmp));
							byLen = 0;
							for( byK=0; byK<4; byK++ )
								byLen += Hex2ASCII((uint8)(dwOAD>>(24-byK*8)),&szTmp[byLen],FALSE);
							cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
							
							memset(&Time,0,sizeof(TTime));
							memset(szTmp,0,sizeof(szTmp));
							Sec2Time(dwData[0],&Time);
							DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);							
							cJSON_AddStringToObject(pData,"ot",szTmp);//AcquisitionTime

							memset(&Time,0,sizeof(TTime));
							memset(szTmp,0,sizeof(szTmp));
							Sec2Time(dwData[1],&Time);//23:59:00
							DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
							cJSON_AddStringToObject(pData,"dt",szTmp);//FrozenTime
							
							cJSON_AddNumberToObject(pData,"intv",1);
							cJSON_AddNumberToObject(pData,"num",1);
							
							pArray = cJSON_CreateArray();
							if(pArray)
							{
								cJSON_AddItemToObject(pData,"dl",pArray);	
								byNum = GetDoubleData(dwOAD,&byData[byOffset],&dfData,&Time,TRUE);
								byOffset += byNum;
								if(byNum)
								{
									if(HHBYTE(dwOAD) == 0x10)
									{
										pValue = cJSON_CreateObject();
										if(pValue)
										{
											cJSON_AddNumberToObject(pValue,"mv",dfData);
											memset(szTmp,0,sizeof(szTmp));
											DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
											cJSON_AddStringToObject(pValue,"mdt",szTmp);
										}
									}
									else
										pValue = cJSON_CreateNumber(dfData);
								}
								else
									pValue = cJSON_CreateNull();
								
								if(pValue)
									cJSON_AddItemToArray(pArray,pValue);
							}
							else
								cJSON_Delete(pData);
						}
					}
				}
			}
			pCurve15 = &pTask->jsonData.CurData_SX[wNo].Curve15;
			if(pCurve15)
			{
				for( byIndex=0; byIndex<MAX_SX_MIN15_OADS; byIndex++ )
				{
					dwOAD = pTask->jsonFileInfo.min15_OAD_S[byIndex];
					pData = cJSON_CreateObject();
					if(pData)
					{
						cJSON_AddItemToArray(pItem,pData);	
						cJSON_AddStringToObject(pData,"type","5002");
						
						memset(szTmp,0,sizeof(szTmp));
						byLen = 0;
						for( byI=0; byI<4; byI++ )
							byLen += Hex2ASCII((uint8)(dwOAD>>(24-byI*8)),&szTmp[byLen],FALSE);
						cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
						
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(pCurve15->dwSaveTime[95],&Time);
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"ot",szTmp);//The Last success time of 96
						
						GetTime(&Time);
						dwTime = Time2Min(&Time);
						dwTime = dwTime/1440*1440 - 1;
						Min2Time(dwTime,&Time);
						memset(szTmp,0,sizeof(szTmp));
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"dt",szTmp);//FrozenTime
						
						cJSON_AddNumberToObject(pData,"intv",15);
						cJSON_AddNumberToObject(pData,"num",96);
						
						pArray = cJSON_CreateArray();
						if(pArray)
						{
							cJSON_AddItemToObject(pData,"dl",pArray);
							for( byK=0; byK<96; byK++ )
							{
								if( pCurve15->byFlag[byK/8]&(1<<(byK%8)) )
								{
									byNum = GetDoubleData(dwOAD,&pCurve15->Data[byK][byIndex].byData[0],&dfData,&Time,FALSE);
									if(byNum)
										pValue = cJSON_CreateNumber(dfData);
									else
										pValue = cJSON_CreateNull();
								}
								else
									pValue = cJSON_CreateNull();
								if(pValue)
									cJSON_AddItemToArray(pArray,pValue);
							}
						}
						else
							cJSON_Delete(pData);
					}
				}
			}
			pCurve1 = &pTask->jsonData.CurData_SX[wNo].Curve1;
			if(pCurve1)
			{
				for( byIndex=0 ;byIndex<MAX_SX_MIN1_OADS; byIndex++ )
				{
					dwOAD = pTask->jsonFileInfo.min1_OAD_S[byIndex];
					pData = cJSON_CreateObject();
					if(pData)
					{
						cJSON_AddItemToArray(pItem,pData);	
						cJSON_AddStringToObject(pData,"type","5002");
						memset(szTmp,0,sizeof(szTmp));
						byLen = 0;
						for( byI=0; byI<4; byI++ )
							byLen += Hex2ASCII((uint8)(dwOAD>>(24-byI*8)),&szTmp[byLen],FALSE);
						cJSON_AddStringToObject(pData,"itemId",szTmp);//OAD
						
						memset(szTmp,0,sizeof(szTmp));
						Sec2Time(pCurve1->dwSaveTime[1439],&Time);
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"ot",szTmp);//AcquisitionTime
						GetTime(&Time);
						dwTime = Time2Min(&Time);
						dwTime = dwTime/1440*1440 - 1;
						Min2Time(dwTime,&Time);
						memset(szTmp,0,sizeof(szTmp));
						DF_sprintf(szTmp,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						cJSON_AddStringToObject(pData,"dt",szTmp);//FrozenTime
						cJSON_AddNumberToObject(pData,"intv",1);
						cJSON_AddNumberToObject(pData,"num",1440);
						pArray = cJSON_CreateArray();
						if(pArray)
						{
							cJSON_AddItemToObject(pData,"dl",pArray);
							for( wIndex=0; wIndex<1440; wIndex++ )
							{
								if( pCurve1->byFlag[wIndex/8]&(1<<(wIndex%8)))
								{
									byNum = GetDoubleData(dwOAD,&pCurve1->Data[wIndex][byIndex].byData[0],&dfData,&Time,FALSE);
									if(byNum)
										pValue = cJSON_CreateNumber(dfData);
									else
										pValue = cJSON_CreateNull();
								}
								else
									pValue = cJSON_CreateNull();
								if(pValue)
									cJSON_AddItemToArray(pArray,pValue);
							}
						}
						else
							cJSON_Delete(pData);
					}
				}
			}
			pBuf = cJSON_PrintUnformatted(pRoot);
			if (pBuf)
			{
				Write_file(pBuf,strlen(pBuf),FALSE);
				cJSON_free(pBuf);
			//	Trace("Three Meter %d Day frzone json file finish",wMPSeq);
			}
			cJSON_Delete(pRoot);
		}
	}
}
static void _MakeFrzJsonFile(void)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
uint16 wNo,wMPNo;
TSA sa;

	for( wNo=0; wNo<MAX_DX_MP_NUM; wNo++)
	{
		if(pTask->jsonData.wMPListD[wNo]==0)
			continue;
		wMPNo = pTask->jsonData.wMPListD[wNo];
		memset(&sa,0,sizeof(TSA));
		GetMPAddr(wMPNo,&sa);
		_MakeDayJsonFileD(wMPNo,wNo,&sa);
	}
	for( wNo=0; wNo<MAX_SX_MP_NUM; wNo++)
	{
		if(pTask->jsonData.wMPListS[wNo]==0)
			continue;
		wMPNo = pTask->jsonData.wMPListS[wNo];
		memset(&sa,0,sizeof(TSA));
		GetMPAddr(wMPNo,&sa);
		_MakeDayJsonFileS(wMPNo,wNo,&sa);
	}
}
/////////////////////////////////////////////////////////////
//	Func Name : _upDateRealData
//	Function  : upDate 1's & 15's Curve data
//	Proce     :
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-13
/////////////////////////////////////////////////////////////
void _upDateRealData(TTime *pTime)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
TJSonData_DX *pDataDX=NULL;
TJSonData_SX *pDataSX=NULL;
uint16 wNo,wMPNo;
uint16 wOffset;
uint8 byI,byJ,byK;
uint8 byLenth=0;
uint8 byElement,dataLen;
uint32 dwOAD;
uint32 dwData[2];
uint8 byBuf[30];
uint32 dwMins;

	dwMins = Time2Min(pTime);
	wOffset = (dwMins-1)%1440;//The last cycle
	for( wNo=0; wNo<MAX_SX_MP_NUM; wNo++)
	{
		if(pTask->jsonData.wMPListS[wNo]==0)
			continue;
		wMPNo = pTask->jsonData.wMPListS[wNo];
		//1 mins
		pDataSX = &pTask->jsonData.CurData_SX[wNo];
		if(pDataSX==NULL)
			continue;
		if(wOffset<60)
		{
			wOffset += 1440;//00:00~~00:59
		}
		for( byI=0; byI<MAX_SX_MIN1_OADS; byI++)
		{
			if(dwOAD == (pTask->jsonFileInfo.min1_OAD_S[byI]&0xFFFFFF00))
				continue;
			dwOAD = pTask->jsonFileInfo.min1_OAD_S[byI]&0xFFFFFF00;
			byK = 0;
			if( Get_MeterData(DATA_01,0x50020200,dwOAD,(dwMins-1),wMPNo,TRUE,dwData,byBuf,&byLenth) )
			{
				byElement = byBuf[byK++];//element number
				dataLen = (byLenth-1)/byElement - 1;//every element lenth,because the byLenth include data type
				for( byJ=0; byJ<byElement; byJ++ )
				{
					byK++;
					memcpy(&pDataSX->Curve1.Data[wOffset][byI+byJ],&byBuf[byK],dataLen);
					byK += dataLen;
				}
				pDataSX->Curve1.byFlag[wOffset/8] |= (1<<(wOffset%8));
				pDataSX->Curve1.dwSaveTime[wOffset] = dwData[0];
			}
		}
		if((dwMins%15)==0)//The last 15 mins
		{
			wOffset = (dwMins-15)%1440;
			wOffset /=15;
			if(wOffset<4)
				wOffset += 96;
			for( byI=0; byI<MAX_SX_MIN15_OADS; byI++)
			{
				if(dwOAD == (pTask->jsonFileInfo.min15_OAD_S[byI]&0xFFFFFF00))
					continue;
				dwOAD = pTask->jsonFileInfo.min15_OAD_S[byI]&0xFFFFFF00;
				byK=0;
				if( Get_MeterData(DATA_15,0x50020200,dwOAD,(dwMins-15),wMPNo,TRUE,dwData,byBuf,&byLenth) )
				{
					byElement = byBuf[byK++];
					dataLen = (byLenth-1)/byElement - 1;
					for( byJ=0; byJ<byElement; byJ++ )
					{
						byK++;
						memcpy(&pDataSX->Curve15.Data[wOffset][byI+byJ],&byBuf[byK],dataLen);
						byK += dataLen;
					}
					pDataSX->Curve15.byFlag[wOffset/8] |= (1<<(wOffset%8));
					pDataSX->Curve15.dwSaveTime[wOffset] = dwData[0];
				}
			}
		}
	}
	wOffset = (dwMins-1)%1440;
	for( wNo=0; wNo<MAX_DX_MP_NUM; wNo++)
	{
		if(pTask->jsonData.wMPListD[wNo]==0)
			continue;
		wMPNo = pTask->jsonData.wMPListD[wNo];
		//1 mins
		pDataDX = &pTask->jsonData.CurData_DX[wNo];
		if(pDataDX==NULL)
			continue;
		if(wOffset<60)
		{
			wOffset += 1440;//00:00~~00:59
		}
		for( byI=0; byI<MAX_DX_MIN1_OADS; byI++)
		{
			if(dwOAD == (pTask->jsonFileInfo.min1_OAD_D[byI]&0xFFFFFF00))
				continue;
			dwOAD = pTask->jsonFileInfo.min1_OAD_D[byI]&0xFFFFFF00;
			byK = 0;
			if( Get_MeterData(DATA_01,0x50020200,dwOAD,(dwMins-1),wMPNo,TRUE,dwData,byBuf,&byLenth) )
			{
				byElement = byBuf[byK++];
				dataLen = (byLenth-1)/byElement - 1;
				for( byJ=0; byJ<byElement; byJ++ )
				{
					byK++;
					memcpy(&pDataDX->Curve1.Data[wOffset][byI+byJ],&byBuf[byK],dataLen);
					byK += dataLen;
				}
				pDataDX->Curve1.byFlag[wOffset/8] |= (1<<(wOffset%8));
				pDataDX->Curve1.dwSaveTime[wOffset] = dwData[0];
			}
		}
		if((dwMins%15)==0)//15 mins
		{
			wOffset = (dwMins-15)%1440;
			wOffset /=15;
			if(wOffset<4)
				wOffset += 96;
			for( byI=0; byI<MAX_DX_MIN15_OADS; byI++)
			{
				if(dwOAD == (pTask->jsonFileInfo.min15_OAD_D[byI]&0xFFFFFF00))
					continue;
				dwOAD = pTask->jsonFileInfo.min15_OAD_D[byI]&0xFFFFFF00;
				byK=0;
				if( Get_MeterData(DATA_15,0x50020200,dwOAD,(dwMins-15),wMPNo,TRUE,dwData,byBuf,&byLenth) )
				{
					byElement = byBuf[byK++];
					dataLen = (byLenth-1)/byElement - 1;
					for( byJ=0; byJ<byElement; byJ++ )
					{
						byK++;
						memcpy(&pDataDX->Curve15.Data[wOffset][byI+byJ],&byBuf[byK],dataLen);
						byK += dataLen;
					}
					pDataDX->Curve15.byFlag[wOffset/8] |= (1<<(wOffset%8));
					pDataDX->Curve15.dwSaveTime[wOffset] = dwData[0];
				}
			}
		}
	}
}
/////////////////////////////////////////////////////////////
//	Func Name : _MakeJson_Real_Total
//	Function  : Make total json file
//	Proce     :
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-6
/////////////////////////////////////////////////////////////
void _MakeJson_Real_Total(void)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
TJSonData_DX *pDataDX=NULL;
TJSonData_SX *pDataSX=NULL;
cJSON *pRoot = NULL;
cJSON *pArray = NULL;
cJSON *pObject = NULL;
char *pBuf = NULL;
TTime Time;
uint32 dwTime;
BOOL bRc;
uint16 wNo;
uint16 wOffset;
uint8 byIndex;
uint8 byI,byJ;
uint16 wMPNo;
char szTmp[768];
char szAddr[48];
char szBuf[32];
TSA sa;

	pRoot = cJSON_CreateObject();
	if(pRoot)
	{
		pArray = cJSON_CreateFormatArray();
		if(pArray)
		{
			cJSON_AddItemToArray(pRoot,pArray);
			pObject = cJSON_CreateObject();
			if(pObject)
			{
				cJSON_AddItemToArray(pArray,pObject);
				memset(szTmp,'\0',sizeof(szTmp));
				strcpy(szTmp,"dateTime(数据时间)");
				for (byIndex=0;byIndex<ArraySize(DevRealData);byIndex++)
				{
					strcat(szTmp,",");
					strcat(szTmp,DevRealData[byIndex].szDes);
				}
				cJSON_AddStringToObject(pObject,"coloumnhead",szTmp);
			}
			for( wNo=0; wNo<MAX_DX_MP_NUM; wNo++ )
			{
				if(pTask->jsonData.wMPListD[wNo]==0)
					continue;
				pDataDX = &pTask->jsonData.CurData_DX[wNo];
				if(pDataDX==NULL)
					continue;
				memset(&sa,0,sizeof(TSA));
				wMPNo = pTask->jsonData.wMPListD[wNo];
				GetMPAddr(wMPNo,&sa);
				memset(szAddr,'\0',sizeof(szAddr));
				byJ = 0;
				for( byIndex=0; byIndex<(sa.len+1); byIndex++ )
				{
				#if(VER_2022)
					byJ += Hex2ASCII(sa.addr[byIndex],&szAddr[byJ],TRUE);		
				#else
					byJ += Hex2ASCII(sa.addr[sa.len-byIndex],&szAddr[byJ],TRUE);
				#endif
				}
				pObject = cJSON_CreateObject();
				if(pObject)
				{
					cJSON_AddItemToArray(pArray,pObject);
					memset(szTmp,'\0',sizeof(szTmp));
					memset(szBuf,'\0',sizeof(szBuf));
					dwTime = pTask->fullTimeMins -1;
					wOffset = dwTime%1440;
					Min2Time(dwTime,&Time);
					DF_sprintf(szBuf,"%u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
					strcat(szTmp,szBuf);
					for( byIndex=0; byIndex<ArraySize(DevRealData); byIndex++ )
					{
						strcat(szTmp,",");
						bRc = FALSE;
						for( byI=0; byI<MAX_DX_MIN1_OADS; byI++ )
						{
							if( pTask->jsonFileInfo.min1_OAD_D[byI]==DevRealData[byIndex].dwOAD)
							{
								bRc = TRUE;
								break;
							}
						}
						if(TRUE == bRc)
						{
							memset(szBuf,'\0',sizeof(szBuf));
							if(pDataDX->Curve1.byFlag[wOffset/8]&(1<<(wOffset%8)))
							{
								if(OAD_Data2Str(DevRealData[byIndex].dwOAD,&pDataDX->Curve1.Data[wOffset][byI].byData[0],szBuf))
									strcat(szTmp,szBuf);
							}
						}
					}
					cJSON_AddStringToObject(pObject,szAddr,szTmp);
				}
			}
			for( wNo=0; wNo<MAX_SX_MP_NUM; wNo++)
			{
				if(pTask->jsonData.wMPListS[wNo]==0)
					continue;
				pDataSX = &pTask->jsonData.CurData_SX[wNo];
				if(pDataSX==NULL)
					continue;
				memset(&sa,0,sizeof(TSA));
				wMPNo = pTask->jsonData.wMPListS[wNo];
				GetMPAddr(wMPNo,&sa);
				memset(szAddr,'\0',sizeof(szAddr));
				byJ = 0;
				for( byIndex=0; byIndex<(sa.len+1); byIndex++ )
				{
				#if(VER_2022)
					byJ += Hex2ASCII(sa.addr[byIndex],&szAddr[byJ],TRUE);	
				#else
					byJ += Hex2ASCII(sa.addr[sa.len-byIndex],&szAddr[byJ],TRUE);
				#endif
				}
				pObject = cJSON_CreateObject();
				if(pObject)
				{
					cJSON_AddItemToArray(pArray,pObject);
					memset(szTmp,'\0',sizeof(szTmp));
					memset(szBuf,'\0',sizeof(szBuf));
					dwTime =pTask->fullTimeMins -1;
					wOffset = dwTime%1440;
					Min2Time(dwTime,&Time);
					DF_sprintf(szBuf,"%u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
					strcat(szTmp,szBuf);
					for( byIndex=0; byIndex<ArraySize(DevRealData); byIndex++ )
					{
						strcat(szTmp,",");
						bRc = FALSE;
						for( byI=0; byI<MAX_SX_MIN1_OADS; byI++ )
						{
							if( pTask->jsonFileInfo.min1_OAD_S[byI]==DevRealData[byIndex].dwOAD)
							{
								bRc = TRUE;
								break;
							}
						}
						if(TRUE == bRc)
						{
							memset(szBuf,'\0',sizeof(szBuf));
							if(pDataSX->Curve1.byFlag[wOffset/8]&(1<<(wOffset%8)))
							{
								if(OAD_Data2Str(DevRealData[byIndex].dwOAD,&pDataSX->Curve1.Data[wOffset][byI].byData[0],szBuf))
									strcat(szTmp,szBuf);
							}
						}
					}
					cJSON_AddStringToObject(pObject,szAddr,szTmp);
				}
			}
			pBuf = cJSON_PrintUnformatted(pArray);
			if (pBuf)
			{
				Trace("Total json finish");
				Write_file(pBuf,strlen(pBuf),TRUE);
				cJSON_free(pBuf);
			}
		}
		cJSON_Delete(pRoot);
	}
}
/////////////////////////////////////////////////////////////
//	Func Name : _MakeJson_Real_Add
//	Function  : make additional file
//	Proce     :
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-6
/////////////////////////////////////////////////////////////
void _MakeJson_Real_Add(void)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
TSUp698Para *pSUp698Para=pGetSUp698Para();
TJSonData_DX *pDataDX=NULL;
TJSonData_SX *pDataSX=NULL;
TTime Time;
cJSON *pRoot = NULL;
cJSON *pArray = NULL;
cJSON *pObject = NULL;
BOOL bRc;
uint32 dwTime;
uint16 wOffset,wInterval=0;
uint16 wNo,wMPNo;
char *pBuf = NULL;
char szTmp[768];
char szAddr[48];
char szBuf[32];
uint8 byIndex;
uint8 byI,byJ,byK;
TSA sa;

	pRoot = cJSON_CreateObject();
	if(pRoot)
	{
		pArray = cJSON_CreateFormatArray();
		if(pArray)
		{
			wInterval = TI2Mins(&pSUp698Para->jsonCmd.intelTI);
			cJSON_AddItemToArray(pRoot,pArray);
			pObject = cJSON_CreateObject();
			if(pObject)
			{
				cJSON_AddItemToArray(pArray,pObject);
				memset(szTmp,'\0',sizeof(szTmp));
				strcpy(szTmp,"dateTime(数据时间)");
				for (byIndex=0;byIndex<ArraySize(DevRealData);byIndex++)
				{
					strcat(szTmp,",");
					strcat(szTmp,DevRealData[byIndex].szDes);
				}
				cJSON_AddStringToObject(pObject,"coloumnhead",szTmp);
			}
			for( wNo=0; wNo<MAX_DX_MP_NUM; wNo++)
			{
				if(pTask->jsonData.wMPListD[wNo]==0)
					continue;
				pDataDX = &pTask->jsonData.CurData_DX[wNo];
				if(pDataDX==NULL)
					continue;
				wMPNo = pTask->jsonData.wMPListD[wNo];
				memset(&sa,0,sizeof(TSA));
				GetMPAddr(wMPNo,&sa);
				memset(szAddr,0,sizeof(szAddr));
				byJ = 0;
				for( byIndex=0; byIndex<(sa.len+1); byIndex++ )
				{
				#if(VER_2022)
					byJ += Hex2ASCII(sa.addr[byIndex],&szAddr[byJ],TRUE);
				#else
					byJ += Hex2ASCII(sa.addr[sa.len-byIndex],&szAddr[byJ],TRUE);
				#endif
				}
				for( byI=1; byI<=wInterval; byI++ )
				{
					pObject = cJSON_CreateObject();
					if(pObject)
					{
						cJSON_AddItemToArray(pArray,pObject);	
						memset(szTmp,'\0',sizeof(szTmp));
						memset(szBuf,'\0',sizeof(szBuf));
						dwTime = pTask->additionTimeMins-byI-1;
						wOffset = dwTime%1440;
						Min2Time(dwTime,&Time);
						DF_sprintf(szBuf,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						strcat(szTmp,szBuf);
						for( byIndex=0; byIndex<ArraySize(DevRealData); byIndex++ )
						{
							strcat(szTmp,",");
							bRc = FALSE;
							for( byK=0; byK<MAX_DX_MIN1_OADS; byK++ )
							{
								if(pTask->jsonFileInfo.min1_OAD_D[byK] == DevRealData[byIndex].dwOAD)
								{
									bRc = TRUE;
									break;
								}
							}
							if(TRUE == bRc)
							{
								memset(szBuf,'\0',sizeof(szBuf));
								if(pDataDX->Curve1.byFlag[wOffset/8]&(1<<(wOffset%8)))
								{
									if(OAD_Data2Str(DevRealData[byIndex].dwOAD,&pDataDX->Curve1.Data[wOffset][byK].byData[0],szBuf))
										strcat(szTmp,szBuf);
								}
							}
						}
						cJSON_AddStringToObject(pObject,szAddr,szTmp);
					}
				}
				for( byI=1; byI<=4; byI++ )
				{
					pObject = cJSON_CreateObject();
					if(pObject)
					{
						cJSON_AddItemToArray(pArray,pObject);	
						memset(szTmp,'\0',sizeof(szTmp));
						memset(szBuf,'\0',sizeof(szBuf));
						dwTime = (pTask->additionTimeMins-byI*15)/15*15;
						wOffset = (dwTime%1440)/15;
						Min2Time(dwTime,&Time);
						DF_sprintf(szBuf,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						strcat(szTmp,szBuf);
						
						for( byIndex=0; byIndex<ArraySize(DevRealData); byIndex++ )
						{
							strcat(szTmp,",");
							bRc = FALSE;
							for( byK=0; byK<MAX_DX_MIN15_OADS; byK++ )
							{
								if(pTask->jsonFileInfo.min15_OAD_D[byK] == DevRealData[byIndex].dwOAD)
								{
									bRc = TRUE;
									break;
								}
							}
							if(TRUE == bRc)
							{
								memset(szBuf,'\0',sizeof(szBuf));
								if(pDataDX->Curve15.byFlag[wOffset/8]&(1<<(wOffset%8)))
								{
									if(OAD_Data2Str(DevRealData[byIndex].dwOAD,&pDataDX->Curve15.Data[wOffset][byK].byData[0],szBuf))
										strcat(szTmp,szBuf);
								}
							}
						}
						cJSON_AddStringToObject(pObject,szAddr,szTmp);
					}
				}
			}
			for( wNo=0; wNo<MAX_SX_MP_NUM; wNo++)
			{
				if(pTask->jsonData.wMPListS[wNo]==0)
					continue;
				pDataSX = &pTask->jsonData.CurData_SX[wNo];
				if(pDataSX==NULL)
					continue;
				wMPNo = pTask->jsonData.wMPListS[wNo];
				memset(&sa,0,sizeof(TSA));
				GetMPAddr(wMPNo,&sa);
				memset(szAddr,0,sizeof(szAddr));
				byJ = 0;
				for( byIndex=0; byIndex<(sa.len+1); byIndex++ )
				{
				#if(VER_2022)
					byJ += Hex2ASCII(sa.addr[byIndex],&szAddr[byJ],TRUE);
				#else
					byJ += Hex2ASCII(sa.addr[sa.len-byIndex],&szAddr[byJ],TRUE);
				#endif
				}
				for( byI=1; byI<=wInterval; byI++ )
				{
					pObject = cJSON_CreateObject();
					if(pObject)
					{
						cJSON_AddItemToArray(pArray,pObject);	
						memset(szTmp,'\0',sizeof(szTmp));
						memset(szBuf,'\0',sizeof(szBuf));
						dwTime = pTask->additionTimeMins-byI-1;
						wOffset = dwTime%1440;
						Min2Time(dwTime,&Time);
						DF_sprintf(szBuf,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						strcat(szTmp,szBuf);
						for( byIndex=0; byIndex<ArraySize(DevRealData); byIndex++ )
						{
							strcat(szTmp,",");
							bRc = FALSE;
							for( byK=0; byK<MAX_SX_MIN1_OADS; byK++ )
							{
								if(pTask->jsonFileInfo.min1_OAD_S[byK] == DevRealData[byIndex].dwOAD)
								{
									bRc = TRUE;
									break;
								}
							}
							if(TRUE == bRc)
							{
								memset(szBuf,'\0',sizeof(szBuf));
								if(pDataSX->Curve1.byFlag[wOffset/8]&(1<<(wOffset%8)))
								{
									if(OAD_Data2Str(DevRealData[byIndex].dwOAD,&pDataSX->Curve1.Data[wOffset][byK].byData[0],szBuf))
										strcat(szTmp,szBuf);
								}
							}
						}
						cJSON_AddStringToObject(pObject,szAddr,szTmp);
					}
				}
				for( byI=1; byI<=4; byI++ )
				{
					pObject = cJSON_CreateObject();
					if(pObject)
					{
						cJSON_AddItemToArray(pArray,pObject);	
						memset(szTmp,'\0',sizeof(szTmp));
						memset(szBuf,'\0',sizeof(szBuf));
						dwTime = (pTask->additionTimeMins-byI*15)/15*15;
						wOffset = (dwTime%1440)/15;
						Min2Time(dwTime,&Time);
						DF_sprintf(szBuf,"%04u-%02u-%02u %02u:%02u:%02u",Time.wYear,Time.Mon,Time.Day,Time.Hour,Time.Min,Time.Sec);
						strcat(szTmp,szBuf);
						
						for( byIndex=0; byIndex<ArraySize(DevRealData); byIndex++ )
						{
							strcat(szTmp,",");
							bRc = FALSE;
							for( byK=0; byK<MAX_SX_MIN15_OADS; byK++ )
							{
								if(pTask->jsonFileInfo.min15_OAD_S[byK] == DevRealData[byIndex].dwOAD)
								{
									bRc = TRUE;
									break;
								}
							}
							if(TRUE == bRc)
							{
								memset(szBuf,'\0',sizeof(szBuf));
								if(pDataSX->Curve15.byFlag[wOffset/8]&(1<<(wOffset%8)))
								{
									if(OAD_Data2Str(DevRealData[byIndex].dwOAD,&pDataSX->Curve15.Data[wOffset][byK].byData[0],szBuf))
										strcat(szTmp,szBuf);
								}
							}
						}
						cJSON_AddStringToObject(pObject,szAddr,szTmp);
					}
				}
			}
			pBuf = cJSON_PrintUnformatted(pArray);
			if(pBuf)
			{
				Trace("Additional json finish");
				Write_file(pBuf,strlen(pBuf),TRUE);
				cJSON_free(pBuf);
			}
		}
		cJSON_Delete(pRoot);
	}
}
void _Datainversion(void)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
TJSonData_DX *pDataDX=NULL;
TJSonData_SX *pDataSX=NULL;
uint8 byI,byJ;
uint16 wI,wNo;

	for(wNo=0;wNo<MAX_DX_MP_NUM;wNo++)//�����
	{
		if(pTask->jsonData.wMPListD[wNo]==0)
			continue;
		pDataDX = &pTask->jsonData.CurData_DX[wNo];
		if(pDataDX==NULL)
			continue;
		for(wI=0;wI<1440;wI++)
		{
			pDataDX->Curve1.byFlag[wI/8] &= ~(1<<(wI%8));
			pDataDX->Curve1.dwSaveTime[wI/8] = 0;		
			for(byI=0;byI<MAX_DX_MIN1_OADS;byI++)
				memset(&pDataDX->Curve1.Data[wI][byI].byData[0],0,sizeof(pDataDX->Curve1.Data[wI][byI].byData));
		}
		for(byJ=0;byJ<60;byJ++)
		{
			for(byI=0;byI<MAX_DX_MIN1_OADS;byI++)
				memcpy(&pDataDX->Curve1.Data[byJ][byI].byData[0],&pDataDX->Curve1.Data[byJ+1440][byI].byData[0],sizeof(pDataDX->Curve1.Data[byJ+1440][byI].byData));
			pDataDX->Curve1.dwSaveTime[byJ] = pDataDX->Curve1.dwSaveTime[byJ+1440];
		}
		for(byJ=0;byJ<(60/8);byJ++)
			pDataDX->Curve1.byFlag[byJ] = pDataDX->Curve1.byFlag[1440/8+byJ];
		// clean the last 60's data
		for( byI=0; byI<60; byI++ )
		{
			wI = byI+1440;
			pDataDX->Curve1.byFlag[wI/8] &= ~(1<<(wI%8));
			pDataDX->Curve1.dwSaveTime[wI] = 0;
			for( byJ=0; byJ<MAX_DX_MIN1_OADS; byJ++)
				memset(&pDataDX->Curve1.Data[wI][byJ].byData[0],0,sizeof(pDataDX->Curve1.Data[wI][byJ].byData));
		}
		for( byI=0; byI<96; byI++ )
		{
			pDataDX->Curve15.byFlag[byI/8] &= ~(1<<(byI%8));
			pDataDX->Curve15.dwSaveTime[byI] = 0;
			for( byJ=0; byJ<MAX_DX_MIN15_OADS; byJ++ )
				memset(&pDataDX->Curve15.Data[byI][byJ].byData[0],0,sizeof(pDataDX->Curve15.Data[byI][byJ].byData));
		}
		for( byI=0; byI<4; byI++ )
		{
			for( byJ=0; byJ<MAX_DX_MIN15_OADS; byJ++ )
				memcpy(&pDataDX->Curve15.Data[byI][byJ].byData[0],&pDataDX->Curve15.Data[byI+96][byJ].byData[0],sizeof(pDataDX->Curve15.Data[byI][byJ].byData));
			pDataDX->Curve15.dwSaveTime[byI] = pDataDX->Curve15.dwSaveTime[byI+96];
		}
		pDataDX->Curve15.byFlag[0] = pDataDX->Curve15.byFlag[96/8];
		for( byI=0; byI<4; byI++)
		{
			pDataDX->Curve15.dwSaveTime[96+byI] = 0;
			for( byJ=0; byJ<MAX_DX_MIN15_OADS; byJ++ )
				memset(&pDataDX->Curve15.Data[96+byI][byJ].byData[0],0,sizeof(pDataDX->Curve15.Data[96+byI][byJ].byData));
		}
		pDataDX->Curve15.byFlag[96/8] = 0;
	}
	// Three phase meter
	for(wNo=0;wNo<MAX_SX_MP_NUM;wNo++)
	{
		if(pTask->jsonData.wMPListS[wNo]==0)
			continue;
		pDataSX = &pTask->jsonData.CurData_SX[wNo];
		if(pDataSX==NULL)
			continue;
		for(wI=0;wI<1440;wI++)
		{
			pDataSX->Curve1.byFlag[wI/8] &= ~(1<<(wI%8));
			pDataSX->Curve1.dwSaveTime[wI/8] = 0;		
			for(byI=0;byI<MAX_SX_MIN1_OADS;byI++)
				memset(&pDataSX->Curve1.Data[wI][byI].byData[0],0,sizeof(pDataSX->Curve1.Data[wI][byI].byData));
		}
		for(byJ=0;byJ<60;byJ++)
		{
			for(byI=0;byI<MAX_SX_MIN1_OADS;byI++)
				memcpy(&pDataSX->Curve1.Data[byJ][byI].byData[0],&pDataSX->Curve1.Data[byJ+1440][byI].byData[0],sizeof(pDataSX->Curve1.Data[byJ+1440][byI].byData));
			pDataSX->Curve1.dwSaveTime[byJ] = pDataSX->Curve1.dwSaveTime[byJ+1440];
		}
		for(byJ=0;byJ<(60/8);byJ++)
			pDataSX->Curve1.byFlag[byJ] = pDataSX->Curve1.byFlag[1440/8+byJ];
		for( byI=0; byI<60; byI++ )
		{
			wI = byI+1440;
			pDataSX->Curve1.byFlag[wI/8] &= ~(1<<(wI%8));
			pDataSX->Curve1.dwSaveTime[wI] = 0;
			for( byJ=0; byJ<MAX_SX_MIN1_OADS; byJ++)
				memset(&pDataSX->Curve1.Data[wI][byJ].byData[0],0,sizeof(pDataSX->Curve1.Data[wI][byJ].byData));
		}
		for( byI=0; byI<96; byI++ )
		{
			pDataSX->Curve15.byFlag[byI/8] &= ~(1<<(byI%8));
			pDataSX->Curve15.dwSaveTime[byI] = 0;
			for( byJ=0; byJ<MAX_SX_MIN15_OADS; byJ++ )
				memset(&pDataSX->Curve15.Data[byI][byJ].byData[0],0,sizeof(pDataSX->Curve15.Data[byI][byJ].byData));
		}
		for( byI=0; byI<4; byI++ )
		{
			for( byJ=0; byJ<MAX_SX_MIN15_OADS; byJ++ )
				memcpy(&pDataSX->Curve15.Data[byI][byJ].byData[0],&pDataSX->Curve15.Data[byI+96][byJ].byData[0],sizeof(pDataSX->Curve15.Data[byI][byJ].byData));
			pDataSX->Curve15.dwSaveTime[byI] = pDataSX->Curve15.dwSaveTime[byI+96];
		}
		pDataSX->Curve15.byFlag[0] = pDataSX->Curve15.byFlag[96/8];
		for( byI=0; byI<4; byI++)
		{
			pDataSX->Curve15.dwSaveTime[96+byI] = 0;
			for( byJ=0; byJ<MAX_SX_MIN15_OADS; byJ++ )
				memset(&pDataSX->Curve15.Data[96+byI][byJ].byData[0],0,sizeof(pDataSX->Curve15.Data[96+byI][byJ].byData));
		}
		pDataSX->Curve15.byFlag[96/8] = 0;
	}
}
/////////////////////////////////////////////////////////////
//	Func Name : OnTimeOut
//	Function  : 
//	Proce     :
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-5
/////////////////////////////////////////////////////////////
static void OnTimeOut(uint32 dwTimeID)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
TSUp698Para *pSUp698Para=pGetSUp698Para();
TJSONUPInfo *pUPInfo= pGetJSonUPInfo();
TTime Time;
static uint8 byCnt=0;
uint16 wInterval;
uint32 dwMins;

	GetTime(&Time);
	dwMins = Time2Min(&Time);

	byCnt++;
	if(byCnt>=6)
	{
		byCnt = 0;
		_upDateRealData(&Time);
	}

	if((dwMins%1440) > MAX_JSON_TIME_OFFSET)
	{
		if((dwMins/1440*1440 - pTask->DaySaveTimeMins)>=1440)
		{
			pTask->DaySaveTimeMins = dwMins/1440*1440;
        #if(MOS_MSVC)
			InitMemManage();
        #endif
			_MakeFrzJsonFile();
			JsonFileZip(FILE_FRZ,FALSE);
        #if(MOS_MSVC)
			TraceMemManage("M-T");
        #endif
			AutoClearJsonData(&Time,FILE_FRZ);
			_Datainversion();
		}
	}
	
	if(pSUp698Para->jsonCmd.byCmdType==0)
		return;
	wInterval = TI2Mins(&pSUp698Para->jsonCmd.intelTI);
	if(wInterval==0)
		return;
	if(pTask->fullTimeMins < pSUp698Para->jsonCmd.dwTimeStart)	
	{
		pTask->realType = 1;
		pTask->additionTimeMins = dwMins;
		pTask->fullTimeMins    = dwMins;
	}
	else
	{
		if(dwMins%60)
		{
			if((dwMins-pTask->additionTimeMins) >= wInterval)
			{
				pTask->realType = 2;
				pTask->additionTimeMins = dwMins;
			}
			else
				pTask->realType = 0;
		}
		else
		{
			if(dwMins > pTask->fullTimeMins)
			{
				pTask->realType = 1;
				pTask->fullTimeMins = dwMins;
			}
			else
				pTask->realType = 0;
		}
	}
	
	if(pTask->realType)
	{
	 #if(MOS_MSVC)
		InitMemManage();
     #endif
		if(pTask->realType==1)
			_MakeJson_Real_Total();
		else if(pTask->realType==2)
			_MakeJson_Real_Add();
		JsonFileZip(FILE_REAL,FALSE);
     #if(MOS_MSVC)
		TraceMemManage("M-T");
     #endif
		pUPInfo->byStatus= 0x5A;
		pUPInfo->byStep  = 0;
		AutoClearJsonData(&Time,FILE_REAL);
	}
}
/////////////////////////////////////////////////////////////
//	Func Name : _InitJsonOAD
//	Function  : Init Json file'OAD
//	Proce     :
//	Remarks   :
//	Author    : myk
//	Date      : 2022-1-6
/////////////////////////////////////////////////////////////
static void _InitJsonOAD(void)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
uint16 wI,wJ=0,wK=0;
TSA sa;
uint8 byUser;

	for( wI=0; wI<(MAX_DAY_OADS-4); wI++ )
	{
		pTask->jsonFileInfo.day_OAD[wI] = 0x00100200 + (wI<<20);
		pTask->jsonFileInfo.mon_OAD[wI] = 0x00100200 + (wI<<20);
	}
	for( wI=0; wI<4; wI++ )
	{
		pTask->jsonFileInfo.day_OAD[MAX_DAY_OADS-4+wI] = 0x10100200 + (wI<<20);
		pTask->jsonFileInfo.mon_OAD[MAX_DAY_OADS-4+wI] = 0x10100200 + (wI<<20);
	}
	//Single phase meter
	pTask->jsonFileInfo.min1_OAD_D[0] = 0x20000201;
	pTask->jsonFileInfo.min1_OAD_D[1] = 0x20010201;
	pTask->jsonFileInfo.min1_OAD_D[2] = 0x20010400;
	pTask->jsonFileInfo.min1_OAD_D[3] = 0x20040201;
	pTask->jsonFileInfo.min1_OAD_D[4] = 0x20040202;
	pTask->jsonFileInfo.min15_OAD_D[0] = 0x00100201;
	pTask->jsonFileInfo.min15_OAD_D[1] = 0x00200201;
	pTask->jsonFileInfo.min15_OAD_D[2] = 0x200a0201;
	pTask->jsonFileInfo.min15_OAD_D[3] = 0x200a0202;
	//Three phase meter
	for( wI=0; wI<3; wI++ )
	{
		pTask->jsonFileInfo.min1_OAD_S[wI] = 0x20000201 + wI;
		pTask->jsonFileInfo.min1_OAD_S[wI+3] = 0x20010201 + wI;
	}
	pTask->jsonFileInfo.min1_OAD_S[6] = 0x20010400;
	for( wI=0; wI<4; wI++ )
	{
		pTask->jsonFileInfo.min1_OAD_S[wI+7] = 0x20040201 + wI;
	}
	pTask->jsonFileInfo.min15_OAD_S[0] = 0x00100201;
	pTask->jsonFileInfo.min15_OAD_S[1] = 0x00200201;
	pTask->jsonFileInfo.min15_OAD_S[2] = 0x00500201;
	pTask->jsonFileInfo.min15_OAD_S[3] = 0x00600201;
	pTask->jsonFileInfo.min15_OAD_S[4] = 0x00700201;
	pTask->jsonFileInfo.min15_OAD_S[5] = 0x00800201;
	for( wI=0; wI<4; wI++ )
		pTask->jsonFileInfo.min15_OAD_S[6+wI] = 0x20050201 + wI;
	for( wI=0; wI<4; wI++ )
		pTask->jsonFileInfo.min15_OAD_S[10+wI] = 0x200A0201 + wI;
	for( wI=1; wI<=MAX_MP_NUM; wI++ )
	{
		memset(&sa,0,sizeof(TSA));
		if(_IsNeedReport(wI,&sa,&byUser))
		{
			if(IsThreePhaseMeter(byUser))
			{
				if(wJ>=MAX_SX_MP_NUM)
					continue;
				else
					pTask->jsonData.wMPListS[wJ++] = wI;
			}
			else
			{
				if(wK>=MAX_DX_MP_NUM)
					continue;
				else
					pTask->jsonData.wMPListD[wK++] = wI;
			}
		}
	}
}

static BOOL _InitJson(HPARA hArg)
{
TJSonTask *pTask=(TJSonTask *)os_GethApp();
TTime tTime;
char szFullName[50] = {0};
	
	memset(&gJSonUP,0,sizeof(TJSONUPInfo));
	_InitJsonOAD();
	GetTime(&tTime);
	pTask->DaySaveTimeMins  = Time2Min(&tTime)/1440*1440;
#if(MOS_MSVC)
	strcpy(szFullName,"C:/DF6203FS/INFO/");
#else
	strcpy(szFullName,"/home/admin/realtime_data/");
#endif
	CreatAppDir(szFullName);	
	os_SetTimer(MTTIME_JSON,10000);
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)OnTimeOut);
	return TRUE;
}

void TK_JSonFileDaemon(void)
{
	StdTaskEntry(_InitJson,0,sizeof(TJSonTask));
}
