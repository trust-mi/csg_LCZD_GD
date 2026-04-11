#ifndef _CSG2019AFN0F_H__
#define _CSG2019AFN0F_H__
#if (MOS_MSVC)
#pragma pack(1)
#endif
typedef struct _TCSG_E3010001{
	uint16	wFileProperties;			//文件性质
	uint16	wFileSegSum;				//文件总段数
	uint32	dwFileSize;					//文件大小
	char	szFileName[32];				//文件名
	uint16	wCrc16;						//文件总校验
}PACK TCSG_E3010001;

typedef struct _TCSG_E3010002{
	uint16   wFileSegNum;				//文件段号
	uint16   wFileSegSize;				//文件段长度
	uint8   byFileCon;					//文件内容
	uint16   wCrc16;					//段校验
}PACK TCSG_E3010002;

typedef struct _TCSG_E3010003{
	TCSG_E3010001 FD1;
	uint16	wFileStartSegNo;			//查询起始段号
	uint16	wFileEndSegNo;				//查询结束段号
}PACK TCSG_E3010003;

typedef struct _TUpDataFileInfo{
	TCSG_E3010001 FileInfo;
	uint8 RxOkFlag[2048/8];				//每包最小256字节,可升级的文件最大长度为512KB
	uint16 wSegLen;						//分段长度
}PACK TUpDataFileInfo;

typedef struct _TCSG_E3010004{
	char szFileName[64];
	uint32 dwFileSize;
	uint16 wCRC;
	uint16 wSegNum;
	uint16 wSegLen;
}PACK TCSG_E3010004;

typedef struct _TCSG_E3010005{
	char szFileName[64];
	uint16 wSegNo;
	uint16 wSegLen;
}PACK TCSG_E3010005;

typedef struct _TCSG_E3010007_DW{
	uint32 dwDI;						//告警数据标识编码
	uint16 wDA;							//信息点标识
	uint8  byType;						//故障类型 
	TCSG_DateTimeYMDHMSMs tOccTime;		//告警发生时间
}PACK TCSG_E3010007_DW;

typedef struct _TCSG_E3010007_UP{
	uint16 wTotalNum;					//录波数据周波个数
	uint16 wBeforeNum;					//告警发生前周波数
	uint16 wAfterNum;					//告警发生前后波数
	uint16 wCycleNum;					//每周波录波点数
}PACK TCSG_E3010007_UP;

typedef struct _TCSG_E3010008_DW{
	uint32 dwDI;						//告警数据标识编码
	uint16 wDA;							//信息点标识
	uint8  byType;						//故障类型 
	TCSG_DateTimeYMDHMSMs tOccTime;		//告警发生时间
	uint16 wNo;							//录波数据周波序号
}PACK TCSG_E3010008_DW;

typedef struct _TCSG_E3010008_UP{
	uint16 wNo;							//录波数据周波序号
	uint16 wNum;						//周波录波点数
}PACK TCSG_E3010008_UP;

typedef struct
{	
	uint16 Vol[3];
	T3Bytes Cur[3];	
}PACK TCSG_E3010008_Unit;	

#if (MOS_MSVC)
#pragma pack()
#endif

typedef struct  
{
	uint64 nOccTime;
	uint64 nRecTime;
	uint8 byType;
	uint16 wMPNo;
	char szName[128];
}TLinkUnit;

typedef struct  
{
	uint32	dwImagicB;
	TLinkUnit tLinkUint[256];
	uint32	dwImagicE;
}TFileLink;

typedef struct  
{
	uint16 wBeforeNum;													//故障发生前周波数
	uint16 wAfterNum;													//故障发生前后波数
	uint16 wCycleNum;													//每周波录波点数
	uint32 dwSampNum;													//故障录波采样点数量
}TDataCfg;

typedef struct  
{
	uint32 dwFileSize;													//文件大小
	uint16 wSegLen;														//段长度
	uint16 wSegNum;														//总段数
}TCMTDCfg;

typedef struct  
{
	char szPath[128];
	uint64 nOccTime;
	uint8 byType;
	uint16 wMPNo;
	union
	{
		TDataCfg tDataCfg;
		TCMTDCfg tCMTDCfg;
	};
	TFileLink tFileLink;
}TWaveFileInfo;

typedef struct
{	
	int32 nData[6];	
}TDataUnit;	

#define MAX_UPDATE_FILELEN (2*1024*1024)
void MoveNextAfn0Fup( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MoveNextAfn0Fdwn( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void DealAfn0F(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn);
BOOL UpDateFileName(char *pSrc,char *pDes);
BOOL InitFileLink(void);
BOOL GetLinkFileName(uint32 dwDI,uint16 wMPNo,uint8 byType,uint64 nOccTime,char *pFileName);
#endif
