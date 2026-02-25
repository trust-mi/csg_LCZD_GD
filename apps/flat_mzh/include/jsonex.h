#ifndef __JSONEX_H__
#define __JSONEX_H__
#include "__def.h"
#include "usrtime.h"

#define DATA_01	 1
#define	DATA_15  2
#define	DATA_DAY 3
#define	DATA_MON 4

#define FILE_REAL 1
#define FILE_FRZ  2

#define MAX_JSON_TIME_OFFSET 40 //生成Json文件的最大延时

#define MAX_DAY_OADS   12
#define MAX_MON_OADS   12

typedef struct _TData_Unit  
{
	uint8 byData[4];	//数据内容
}TData_Unit;
////////////////单相表////////////////////////////
#define MAX_DX_MIN1_OADS  5
#define MAX_DX_MIN15_OADS 4
#define MAX_DX_MP_NUM  384

typedef struct _TDX_Curv1{
	TData_Unit Data[1440+60][MAX_DX_MIN1_OADS];
	uint32  dwSaveTime[1440+60];
	uint8   byFlag[(1440+60)/8];
}TDX_Curv1;


typedef struct _TDX_Curv15{
	TData_Unit Data[96+4][MAX_DX_MIN15_OADS];
	uint32  dwSaveTime[96+4];
	uint8   byFlag[96/8+1];
}TDX_Curv15;

typedef struct _TJSonData_DX{
	TDX_Curv1  Curve1;
	TDX_Curv15 Curve15;
}TJSonData_DX;
////////////////三相表////////////////////////////
#define MAX_SX_MIN1_OADS  11
#define MAX_SX_MIN15_OADS 14
#define MAX_SX_MP_NUM  32


typedef struct _TSX_Curv1{
	TData_Unit Data[1440+60][MAX_SX_MIN1_OADS];
	uint32  dwSaveTime[1440+60];
	uint8   byFlag[(1440+60)/8];
}TSX_Curv1;


typedef struct _TSX_Curv15{
	TData_Unit Data[96+4][MAX_SX_MIN15_OADS];
	uint32  dwSaveTime[96+4];
	uint8   byFlag[96/8+1];
}TSX_Curv15;

typedef struct _TJSonData_SX{
	TSX_Curv1  Curve1;
	TSX_Curv15 Curve15;
}TJSonData_SX;

typedef struct  
{
	char	*szDes;	//描述符
	uint32	dwOAD;	//OAD			
}TDevRealData;


typedef struct
{
	uint32	dwFileSize;				//文件长度		
	uint32	dwUpSize;				//已上报长度
	uint16	wSumPack;				//总包数
	uint16	wUpPack;				//已上报包数
	uint16	wPackSize;				//数据包长度
	uint8	byStatus;				//上报状态:5A-正在上报 其他-未上报或上报结束
	uint8	byStep;					//上报流程:0-启动传输(方法7) 1-写文件(方法8) 2-传输结束
	uint8	byPIID;					//数据上报用PIID
	char	szFileName[64];			//文件名称
	char	szFullFileName[128];	//路径+文件名称
}TJSONUPInfo;

TJSONUPInfo gJSonUP;

TJSONUPInfo *pGetJSonUPInfo(void);
BOOL IsThreePhaseMeter(uint8 byType);
void JsonFileZip(uint8 fileType,BOOL bSuffix);
void GetJsonName(uint8 fileType,BOOL bExt, char *pFileName);
uint8 GetDoubleData(uint32 dwOAD,uint8 *pIn,double *pOut,TTime *pTime,BOOL bAdd);
BOOL OAD_Data2Str(uint32 dwOAD,uint8 *pIn,char *pOut);
BOOL Get_MeterData(uint8 dataType,uint32 mainOAD,uint32 subOAD,uint32 timeMins,uint16 wMPSeq,BOOL bTP,uint32 *pdwData,uint8 *pOut,uint8 *byLen);
BOOL Write_file(char *p ,uint32 dwLen,BOOL bReal);
void AutoClearJsonData(TTime *pTime,uint8 byType);
#endif
