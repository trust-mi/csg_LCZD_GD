///////////////////////////////////////////////////////////////
//	文 件 名 :cJSONFILE.c
//	文件功能 :写表计冻结数据json文件
//	作    者 : 马玉可
//	创建时间 : 2022年1月19日
//	项目名称 ：ECU
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include "cJSON.h"
#include "jsonex.h"
#include "usrdos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if(MOS_MSVC)
#define MAX_MEM_UNIT		2048
typedef struct  {
	uint32	dwAddr;
	uint32	dwSize;
}TMemUnit;

typedef struct  
{
	uint32		dwRecCnt;
	uint32		dwUnFreeSize;
	TMemUnit	MemUnit[MAX_MEM_UNIT];
}TMemManage;
TMemManage MemManage;
void InitMemManage(void);
void TraceMemManage(char *pStr);
void UpDateMenUnit(uint32 dwAddr,uint32 dwSize,BOOL bFree);
#endif
extern void GetJsonName(uint8 fileType,BOOL bExt, char *pFileName);

BOOL _JsonFileWrite(TFileWrite *pW,BOOL bReal)
{
FILE *fd = NULL;
char FileName[128];
uint8 byEnd = 0x0A;


	if (NULL == pW)
		return FALSE;
	memset(FileName,0,sizeof(FileName));
	if (TRUE == bReal)
		GetJsonName(FILE_REAL,TRUE,FileName);
	else
		GetJsonName(FILE_FRZ,TRUE,FileName);

	//有多条记录，则需判断文件大小是否超出
	fd = fopen(FileName, "a+");
	if (NULL != fd)
	{
		fwrite(pW->ipvBuf, pW->idwBufLen, 1, fd);
		fwrite(&byEnd, 1, 1, fd);
		fclose(fd);
	}
	else 
		printf("fopen %s fail \n", FileName);
	return TRUE;
}
#if(MOS_MSVC)
void InitMemManage(void)
{
	memset(&MemManage,0,sizeof(MemManage));
}

void UpDateMenUnit(uint32 dwAddr,uint32 dwSize,BOOL bFree)
{
uint16 wIndex;

	if (TRUE == bFree)
	{
		if (MemManage.dwRecCnt)
			MemManage.dwRecCnt --;
	}
	else
		MemManage.dwRecCnt ++;

	for (wIndex=0;wIndex<MAX_MEM_UNIT;wIndex++)
	{
		if (TRUE == bFree)
		{
			if (MemManage.MemUnit[wIndex].dwAddr == dwAddr)
			{
				if (MemManage.dwUnFreeSize)
					MemManage.dwUnFreeSize -= MemManage.MemUnit[wIndex].dwSize;
				MemManage.MemUnit[wIndex].dwAddr = 0;
				MemManage.MemUnit[wIndex].dwSize = 0;
				break;
			}
		}
		else
		{
			if (MemManage.MemUnit[wIndex].dwAddr == 0)
			{
				MemManage.MemUnit[wIndex].dwAddr = dwAddr;
				MemManage.MemUnit[wIndex].dwSize = dwSize;
				MemManage.dwUnFreeSize += MemManage.MemUnit[wIndex].dwSize;
				break;
			}
		}
	}
}

void TraceMemManage(char *pStr)
{
uint16 wIndex;

	if (MemManage.dwUnFreeSize)
	{
		for (wIndex=0;wIndex<MAX_MEM_UNIT;wIndex++)
		{
			if (MemManage.MemUnit[wIndex].dwAddr)
				printf("List(%s):%08X-%u\n",pStr,MemManage.MemUnit[wIndex].dwAddr,MemManage.MemUnit[wIndex].dwSize);
		}
	}
}

HPARA JsonMemMalloc(uint32 dwMemSize)
{
uint32 *pMem;

	pMem = malloc(dwMemSize);
	if (pMem)
		UpDateMenUnit((uint32)pMem,dwMemSize,FALSE);
	else
		printf("%u-申请失败");
	return pMem;
}

void JsonMemFree(HPARA hMem)
{
	free(hMem);
	UpDateMenUnit((uint32)hMem,0,TRUE);
}
#endif
//初始化内存管理函数入口，目的在与自己内存管理
void InitJson(void)
{	
#if(MOS_MSVC)
cJSON_Hooks hook;

	hook.malloc_fn = (void*)(size_t)JsonMemMalloc;
	hook.free_fn = JsonMemFree;
	cJSON_InitHooks(&hook);
#else
	cJSON_InitHooks(NULL);
#endif
}

BOOL Write_file(char *p ,uint32 dwLen,BOOL bReal)
{
TFileWrite tfile;
BOOL bRc;

	tfile.idwBufLen = dwLen;
	tfile.ipvBuf = p;
	bRc = _JsonFileWrite(&tfile,bReal);
	return bRc;
}

void cJSON_Lib_Init(void)
{
	InitJson();
}
