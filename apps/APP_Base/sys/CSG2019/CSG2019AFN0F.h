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
	TLinkUnit tLinkUint[128];
	uint32	dwImagicE;
}TFileLink;

typedef struct  
{
	char szPath[128];
	uint32 dwFileSize;
	uint16 wSegLen;
	uint16 wSegNum;
	TFileLink tFileLink;
}TWaveFileInfo;

#define MAX_UPDATE_FILELEN (2*1024*1024)
void MoveNextAfn0Fup( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MoveNextAfn0Fdwn( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void DealAfn0F(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn);
void UpDateFileName(char *pSrc,char *pDes);
BOOL InitFileLink(void);
#endif
