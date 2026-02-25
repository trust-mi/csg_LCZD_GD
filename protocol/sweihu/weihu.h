#ifndef _WEIHU_H_
#define _WEIHU_H_
#include "__def.h"
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "usros.h"
#include "usrfunc.h"
#if(!MOS_LINUX)
#include <cstring>
#endif
#include "whcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#define M_WH_VERSION    2		//维护规约版本号

#define MIN_RXDFM_SIZE  7		//最小接收帧长
#define SOH1			0xEB    //启动字符
#define SOH2			0x90    //启动字符

#define USE_MIMA		NO
	
#define MAX_WEIHU_BUF_SIZE		1024	//维护buffer的长度

typedef struct {
	uint8 FunCode;				//命令码
	uint32 dwOffset;				//已上传的文件长度
	uint32 dwOldOffset;			//发送前的Offset
	uint8  byFormatCnt;			//格式化计数
	BOOL bWhGangBo;				//维护广播
	uint8* pTransBuf;			//维护buffer缓存
	char  szFileName[128];		//上装和下装文件的文件名
	FILE* pFileHandle;			//上装和下装文件的文件句柄
	int	  nFileSize;			//文件大小
}TWeiHu;

//SWeiHu规约的接收帧结构（头部）
#pragma pack(1)
typedef struct {
	uint16 wStartCode;			//启动字符
    uint8 Code;					//主功能码
    uint8 Version;				//版本号
	uint16 wLen;
}TRxFm;

//SWeiHu规约的发送帧结构（头部）
typedef struct {
	uint16 wStartCode;			//启动字符
    uint8 Code;					//主功能码
    uint8 Version;				//版本号
	uint16 wLen;
}TTxFm;  

///////////////////////////////////////////////////////////////
//	结构体名 : 对钟报文格式
//	描    述 : 
//	功    能 : 
///////////////////////////////////////////////////////////////
typedef struct _TTXTM{
	uint16 wYear;
	uint8 Mon;
	uint8 Day;
	uint8 Hour;
	uint8 Min;
	uint8 Sec;
	uint16 wMSec;
}TTXTM,TRXTM;

///////////////////////////////////////////////////////////////
//	结构体名 : TWWF
//	描    述 : 下装文件格式
//	功    能 : 
///////////////////////////////////////////////////////////////
typedef struct _TRXWF{
	char Name[12];
	uint32 dwOffset;
	uint8 Buf[512];
}TRXWF;

typedef struct _TTXWF{
	char Name[12];
	uint32 dwLen;
	uint16  wErrID;			//错误代码
}TTXWF;

///////////////////////////////////////////////////////////////
//	结构体名 : TTXRXF
//	描    述 : 读文件格式
//	功    能 : 
///////////////////////////////////////////////////////////////
typedef struct _TRXRF{
	char Name[12];
	uint32 dwOffset;
	uint8 Buf[1000];
}TRXRF;

typedef struct _TTXRF{
	char Name[12];
	uint32 dwLen;
	uint32 dwOffset;
	uint8 Buf[1000];
}TTXRF;

///////////////////////////////////////////////////////////////
//	结构体名 : TTXDIR
//	描    述 : 文件列目录格式
//	功    能 : 
///////////////////////////////////////////////////////////////
typedef struct _TTXDIR{
	uint16 wOffset;
	uint8 Buf[1000];
}TTXDIR;

typedef struct _TRXWFH{
	char Name[12];
	uint32 dwLen;
	uint16 wYear;
	uint8 Mon;
	uint8 Day;
	uint8 Hour;
	uint8 Min;
	uint8 Sec;
	uint16 wMSec;
}TRXWFH;

typedef struct _TTXWFH{
	char Name[12];
	uint32 dwLen;
}TTXWFH;

typedef struct TRXWFT{
	char Name[12];
	uint32 dwLen;
	uint16 wYear;
	uint8 Mon;
	uint8 Day;
	uint8 Hour;
	uint8 Min;
	uint8 Sec;
	uint16 wCRC;
}TRXWFT;

typedef struct _TTXWFT{
	char Name[12];
	uint8 ErrID;
}TTXWFT;

typedef struct _TRXWATCH{
	uint32 dwPortID;
	uint32 dwDevAddr;
	uint16  wExDevAddr;
	uint8  Ctrl;
}TRXWATCH;

typedef struct TTXTRINFO {
	uint8 byMode;
}TTXTRINFO;

typedef struct TRXTRINFO {
	uint8 byMode;
}TRXTRINFO;

typedef struct _TPDW{
	uint32 aV[10000];
}TPDW;
#pragma pack()

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif

