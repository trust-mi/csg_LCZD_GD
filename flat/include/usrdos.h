/*===============================================
//
//有关文件的应用接口
//
===============================================*/
#ifndef _USERDOS_H_
#define _USERDOS_H_
#include "usrtime.h"
#if(MOS_LINUX)
#include <fcntl.h>
#else
#include "VLinuxTypes.h"
#endif
///////////////////////////////////////////////////////////////
//	函 数 名 : FileRename
//	函数功能 : 文件重命名
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2005年4月8日
//	返 回 值 : uint32
//	参数说明 : char *szOldFileName,原文件名
//				char *szNewFileName  新文件名
///////////////////////////////////////////////////////////////
uint32 FileRename(char *szOldFileName,char *szNewFileName);

//读文件结构
typedef struct{
	char *iszName; //输入项：文件名
	void *ipvBuf;  //输入项：缓冲区
	uint32 idwBufLen;//输入项：缓冲区大小
	uint32 idwOffset;//输入项：文件偏移量
	uint32 odwReadLen; //输出项：实际读的长度
}TFileRead;

///////////////////////////////////////////////////////////////
//	函 数 名 : FileRead
//	函数功能 : 读文件
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2005年4月8日
//	返 回 值 : uint32
//	参数说明 : TFileRead *pR
///////////////////////////////////////////////////////////////
uint32 FileRead(TFileRead *pR);

typedef struct{
	char *iszName; //输入项：文件名
	void *ipvBuf;  //输入项：缓冲区
	uint32 idwBufLen;//输入项：缓冲区大小
	uint32 idwOffset;//输入项：文件偏移量
}TFileWrite;
///////////////////////////////////////////////////////////////
//	函 数 名 : FileWrite
//	函数功能 : 写文件
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2005年4月8日
//	返 回 值 : uint32
//	参数说明 : TFileWrite *pW
///////////////////////////////////////////////////////////////
uint32 FileWrite(TFileWrite *pW);
//1·清楚 2·重新写文件
uint32 FileCWrite(TFileWrite *pW);
//没有则创建，末尾追加
uint32 FileAWrite(TFileWrite *pW);

///////////////////////////////////////////////////////////////
//	函 数 名 : FileDelete
//	函数功能 : 文件删除
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2005年4月8日
//	返 回 值 : uint32
//	参数说明 : char *szFileName
///////////////////////////////////////////////////////////////
uint32 FileDelete(char *szFileName);

typedef struct
{
	uint32 FileLen;//输出项：文件长度
	TTime FileTime;//输出项：  文件时间
}TFileInfo;
BOOL FileGetInfo(char *FileName,TFileInfo *pFI);

typedef struct{
	char *iszName; //输入项：文件名
	uint32 odwLen;  //输出项：长度
}TGetFileLen;
BOOL GetFileLen(TGetFileLen *pGFL);

BOOL CreateFixed(char *pFileName,uint32 dwFileSize);
void GetSoftBuildTime(TTime *pT);
void CreatAppDir(char *pDir);
void mkdirs(char *muldir, mode_t mode);
BOOL FileIsExist(char *pPath);
BOOL GetFileAttrTime(char *path,TTime *pTime);
#endif
