#include "os.h"
#include <stdarg.h>
#include <stdio.h>
#include "usrdos.h"
#define	MNUM_TRACEINFO		128		//TRACE信息条数	
#define	MLEN_TRACEINFO		128		//单条TRACE信息的最大长度
#define MLEN_TRACEPATH		128		//保存TRACE信息的文件路径最大长度
extern void MSVCTrace(char *Msg);
extern INT DF_sprintf2(char *buf, char *format, va_list *arg_pt);
#if(MNUM_TRACEINFO && MLEN_TRACEINFO)
typedef struct _TLogInfo{
	TTime	Time;					//错误发生时间
	char    szTaskName[9];
	char	szLogInfo[MLEN_TRACEINFO]; //错误信息
}TLogInfo;

typedef struct _TLogInfoWrap{	
	uint32 dwWPtr;					/*写指针*/
	uint32 dwRPtr;					//存盘指针
	TLogInfo aLogInfo[MNUM_TRACEINFO]; /*信息*/
}TLogInfoWrap;

#pragma pack(1)
typedef struct {
	uint32 dwPtr;
	uint8 szTaskName[9];
	uint16 wYear;
	uint8 Mon;
	uint8 Day;
	uint8 Hour;
	uint8 Min;
	uint8 Sec;
	uint16 wMSec;
	uint8 cErrClass;					//错误级别
	char szLogInfo[MLEN_TRACEINFO]; //错误信息
}PACK TLogReportInfo;
#pragma pack()

static TLogInfoWrap *pLIW=NULL;
static HPARA hPV_TRACE=NULL;
static HPARA hPV_TIMESTR=NULL;
static char	szPath[MLEN_TRACEPATH]={0};	//掉电时保存TRACE信息的路径
static uint8 bUpdate = 0x00;			//判断初始化后是否有新的TRACE信息
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : SaveTraceFile
//	函数功能 : 掉电时将TRACE信息保存到文件中，供下一次启动时读取
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2021年12月9日
//	返 回 值 : void
//	参数说明 : 
///////////////////////////////////////////////////////////////
void SaveTraceFile(void)
{
#if(MNUM_TRACEINFO && MLEN_TRACEINFO)
TFileWrite FW={0};

	if(0x00 == bUpdate)
		return;
	if(0 == strlen(szPath))
		return;
	if(NULL==pLIW)
		return;
	FW.iszName	= szPath;
	FW.idwBufLen= sizeof(TLogInfoWrap);
	FW.ipvBuf	= pLIW;
	FileWrite(&FW);
	bUpdate = 0x00;
#endif	
}

void SetTracePath(char* path)
{
#if(MNUM_TRACEINFO && MLEN_TRACEINFO)
TFileInfo FI={0};
TFileRead FR={0};
uint32 dwFileLen=sizeof(TLogInfoWrap);
TLogInfo *pTmpBuf = NULL;
uint16 wNum=0,wI;

	if(NULL == path)
		return;
	if(0 == strlen(path))
		return;
	strncpy(szPath, path, sizeof(szPath)  - 1);
	if(!FileGetInfo(szPath,&FI))
		FI.FileLen	= 0;
	if(FI.FileLen != dwFileLen)
		CreateFixed(szPath,dwFileLen);
	else
	{//读出最多50条
		os_SEM_P(hPV_TRACE);	
		wNum	= (uint16)pLIW->dwWPtr;
		if(wNum > 50)
			wNum	= 50;
		if(wNum)
		{
			pTmpBuf	= MemAlloc(sizeof(TLogInfo)*wNum);		
			if(NULL != pTmpBuf)	
			{
				memcpy(pTmpBuf,pLIW->aLogInfo,sizeof(TLogInfo)*wNum);
			}			
		}	
		FR.iszName	= szPath;
		FR.idwBufLen= dwFileLen;
		FR.ipvBuf	= pLIW;
		if((0 == FileRead(&FR)) && wNum && (NULL != pTmpBuf))
		{
			for(wI=0;wI<wNum;wI++)
			{
				memcpy(&pLIW->aLogInfo[pLIW->dwWPtr%MNUM_TRACEINFO],&pTmpBuf[wI],sizeof(TLogInfo));
				pLIW->dwWPtr++;
			}
			MemFree(pTmpBuf);
			bUpdate = 0x01;
		}
		os_SEM_V(hPV_TRACE);
	}
#endif
}

void InitTrace(void)
{
#if(MNUM_TRACEINFO && MLEN_TRACEINFO)
	pLIW	= MemAlloc(sizeof(TLogInfoWrap));
	hPV_TRACE= os_SEMInit();
	hPV_TIMESTR = os_SEMInit();
#endif
}

void Trace(char *szLogInfo,...)
{//注册错误信息
#if(MNUM_TRACEINFO && MLEN_TRACEINFO)
TLogInfo *p;
uint32    dwWPtr;
TTask    *pTK;
va_list  arg_pt;

	if(NULL == pLIW)
		return;
	if(szLogInfo == NULL)
		return;
	if(*szLogInfo == 0)
		return;
	/*必需要有PV操作*/
	os_SEM_P(hPV_TRACE);	
	dwWPtr	= pLIW->dwWPtr;
	dwWPtr	%= MNUM_TRACEINFO;
	p		= &pLIW->aLogInfo[dwWPtr];
	pTK		= (TTask *)os_GethTask();
	if(NULL == pTK)
	{
		strcpy(p->szTaskName,"Root" );
	}
	else
	{
		strncpy(p->szTaskName,pTK->szName,sizeof(p->szTaskName));
		p->szTaskName[sizeof(p->szTaskName)-1]	= 0;
	}	
	GetTime(&(p->Time));
	va_start(arg_pt, szLogInfo);
//	DF_sprintf2(p->szLogInfo,szLogInfo,&arg_pt);
#if(MOS_MSVC)
	DF_sprintf2(p->szLogInfo,szLogInfo,&arg_pt);
#else
	vsnprintf(p->szLogInfo,MLEN_TRACEINFO,szLogInfo, arg_pt);
#endif
	va_end(arg_pt);
	{
#if(MOS_MSVC)
		char LBuf[MLEN_TRACEINFO+50];
		DF_sprintf(LBuf,"[%3d] %s %02d-%02d %02d:%02d:%02d.%03d %s\r\n",
			pLIW->dwWPtr,
			p->szTaskName, p->Time.Mon, p->Time.Day,
			p->Time.Hour ,p->Time.Min,p->Time.Sec,
			p->Time.wMSec,p->szLogInfo
			);
		MSVCTrace(LBuf);
#elif(MOS_LINUX)
		printf("[%3u] %s %02d-%02d %02d:%02d:%02d %s\r\n",
			pLIW->dwWPtr,
			p->szTaskName, p->Time.Mon, p->Time.Day,
			p->Time.Hour ,p->Time.Min,p->Time.Sec,
			p->szLogInfo
			);
#endif
	}
	pLIW->dwWPtr++;
	//提示TRACE信息更新
	bUpdate = 0x01;
	os_SEM_V(hPV_TRACE);	
#endif
}

static uint16 ReadLogInfo2( uint32 dwReadPtr, uint8 *pBuf)
{
#if(MNUM_TRACEINFO && MLEN_TRACEINFO)
INT i;
TLogInfo *pLogInfo;
TLogReportInfo *pLRI=(TLogReportInfo *)pBuf;
uint32 dwWPtr,dwRPtr;
static uint32 start_time = 0;

	if(NULL==pLIW)
		return 0;
	if((uint32)(pLIW->dwWPtr - pLIW->dwRPtr) > MNUM_TRACEINFO)
		pLIW->dwRPtr= pLIW->dwWPtr-MNUM_TRACEINFO;
	dwWPtr = pLIW->dwWPtr;
	//判断dwRPtr与dwWPtr中间包含0的情况
	if(pLIW->dwWPtr < pLIW->dwRPtr)
	{
		TTime tim;
		uint32 sec;
		GetTime(&tim);
		sec = Time2Sec(&tim);
		if(dwReadPtr == 0)
		{
			//根据时间判断，如果跟start_time时间间隔大于3秒，则说明维护软件开始请求读trace信息（非数组的第0条数据）
			if((sec - start_time) > 3)
				dwReadPtr = pLIW->dwRPtr;
		}
		start_time = sec;
		if(dwReadPtr >= pLIW->dwWPtr && dwReadPtr < pLIW->dwRPtr)
			return 0;
	}
	else
	{
		if(dwReadPtr < pLIW->dwRPtr)
			dwReadPtr = pLIW->dwRPtr;
		if(dwReadPtr >= dwWPtr)
			return 0;
	}
	while(dwReadPtr != dwWPtr)
	{
		dwRPtr	= dwReadPtr;
		dwRPtr	%= MNUM_TRACEINFO;
		pLogInfo= &(pLIW->aLogInfo[dwRPtr]);
		if(pLogInfo->szLogInfo[0])
		{
			//name
			pLRI->dwPtr = DW68K(dwReadPtr);
			for(i=0;i<8;i++)
			{
				pLRI->szTaskName[i]=pLogInfo->szTaskName[i];
			}
			pLRI->szTaskName[8] = 0;
			//class
			pLRI->wYear = W68K(pLogInfo->Time.wYear);
			pLRI->Mon=pLogInfo->Time.Mon;
			pLRI->Day	= pLogInfo->Time.Day;
			pLRI->Hour	= pLogInfo->Time.Hour;

			pLRI->Min	= pLogInfo->Time.Min;
			pLRI->Sec	= pLogInfo->Time.Sec;
			pLRI->wMSec = W68K(pLogInfo->Time.wMSec);

			pLRI->cErrClass = 4;//pLogInfo->cErrClass;
			strcpy(pLRI->szLogInfo,pLogInfo->szLogInfo);
			return (uint16)(sizeof(TLogReportInfo)-(MLEN_TRACEINFO-strlen(pLogInfo->szLogInfo))+1);
		}
		dwReadPtr++;
	}
	return 0;
#else
	return	0;
#endif
}

uint16 ReadLogInfo( uint32 dwRPtr, uint8* szBuf)
{
uint16 wLen;
uint32 dwWPtr;

	/*必需要有PV操作*/
	os_SEM_P(hPV_TRACE);	
	wLen=ReadLogInfo2(dwRPtr,szBuf);
	if(NULL!=pLIW)
		dwWPtr=pLIW->dwWPtr;
	else
		dwWPtr=0;
	os_SEM_V(hPV_TRACE);
	if(wLen)
		return wLen;
	szBuf[0]	= HHBYTE(dwWPtr);
	szBuf[1]	= HLBYTE(dwWPtr);
	szBuf[2]	= LHBYTE(dwWPtr);
	szBuf[3]	= LLBYTE(dwWPtr);
	return 4;
}

void TraceHex(char *pInfo,uint8 *pBuf,uint16 wDataLen)
{
uint32 i;
TTime tTime;

	if(NULL != pInfo)
		printf("%s ",pInfo);

	GetTime(&tTime);
	printf("%02u-%02u %02u:%02u:%02u.%03u:",tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec,tTime.wMSec);

	for(i=0;i<wDataLen;i++)
	{
		printf("%02X ",pBuf[i]);
	}
	printf("\r\n");
}

///////////////////////////////////////////////////////////////
//	函 数 名 : ctimestr
//	函数功能 : 根据传入的数值，转成时间字符串格式
//	参数说明 : [IN]type 0-分 1-秒
///////////////////////////////////////////////////////////////
#define MAX_TIMESTR_NUM (256)
char strtime_buffer[MAX_TIMESTR_NUM][32];
uint16 strtime_index = 0;
char* ctimestr(uint8 type,uint32 data)
{
	TTime ttime;
	uint16 cur_index;
	os_SEM_P(hPV_TIMESTR);	
	if(++strtime_index >= MAX_TIMESTR_NUM)
		strtime_index = 0;
	cur_index = strtime_index;
	os_SEM_V(hPV_TIMESTR);
    memset(&strtime_buffer[cur_index][0],0,32);
	if(type == 0)
	{
		Min2Time(data,&ttime);
		DF_sprintf(&strtime_buffer[cur_index][0],"[%02d-%02d-%02d %02d:%02d]",(uint8)(ttime.wYear-2000),ttime.Mon,ttime.Day,ttime.Hour,ttime.Min);
	}
	else
	{
		Sec2Time(data,&ttime);
		DF_sprintf(&strtime_buffer[cur_index][0],"[%02d-%02d-%02d %02d:%02d:%02d]",(uint8)(ttime.wYear-2000),ttime.Mon,ttime.Day,ttime.Hour,ttime.Min,ttime.Sec);
	}
	return &strtime_buffer[cur_index][0];
}