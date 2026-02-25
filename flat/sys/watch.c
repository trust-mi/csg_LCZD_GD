///////////////////////////////////////////////////////////////
//	文 件 名 :watch.c
//	文件功能 :端口收发报文监视
//	作    者 : jiangjy
//	创建时间 : 2015年9月17日
//	项目名称 ：DF6203
//	操作系统 : 
//	备    注 : 
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "os.h"
#include "usrfunc.h"
#include <stdio.h>
#include <stdarg.h>
#define WATCH_BUFSIZE				8192
#define MAX_PACK_SIZE				2048
#define WATCH_RX                    0x01
#define WATCH_TX                    0x02
/*********	调试状态监视端口，并输出到日志中,日志大小达到WATH_LOG_SIZE，停止监视	*********/
#define WATH_LOG_SIZE				(1024*1024*10)	//监视日志大小最大为50M
#define WATCH_LOG_BUFSIZE			(WATCH_BUFSIZE * 2)
#define WATCH_LOG_FILE_COUNT		3	//注意必须该宏定义必须大于2，最多同时保存五个日志文件
int32	g_nWatch_Log_File = -1;		//用于日志文件输出
int32	g_nWatch_Log_Size = 0;		//日志文件当前已输出大小
char	g_watch_path[128] = { 0 };	//用于输出监视的文件名
uint8	g_Watch_Log_Buf[WATCH_LOG_BUFSIZE];		//输出到日志文件的暂存buf
int16	g_nWatch_Buf_Len;			//g_Watch_Log_Buf中的长度
#define	Write_Length_Limit			1024		//往文件写入的大小限制
HPARA	g_hPV_Watch = NULL;			//监视时加锁

uint32	g_debug_watch_port[32];		//调试模式下保存监视的端口
static const int debug_num = sizeof(g_debug_watch_port) / sizeof(g_debug_watch_port[0]);


typedef struct _TWatchCtrl{
	//BIT1,BIT0 = 01  监视接收,10 监视发送 ,11 监视收发,0x04 调试状态
	uint8	byFlag;		
	uint32	dwID;
	uint16	wRptr;
	uint16	wWptr;
	uint8	WatchBuf[WATCH_BUFSIZE];//监视缓冲区	
	uint8	byCanelCount;
	uint32	dwOldCount;
}TWatchCtrl;
static TWatchCtrl PortWatch={0};

static void WriteString(char *p)
{
	if(NULL == p)
		return;
	PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = '%';
	PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = 's';
	//填充日志文件暂存buf
	if(0x04 == PortWatch.byFlag && g_nWatch_Log_File  >= 0)
	{
		g_Watch_Log_Buf[g_nWatch_Buf_Len++] = '%';
		g_Watch_Log_Buf[g_nWatch_Buf_Len++] = 's';
	}
	while(*p)
	{
		//填充日志文件暂存buf
		if(0x04 == PortWatch.byFlag && g_nWatch_Log_File  >= 0)
		{
			if('%' == *p)
				g_Watch_Log_Buf[g_nWatch_Buf_Len++] = '%';
			g_Watch_Log_Buf[g_nWatch_Buf_Len++] = (uint8)(*p);
		}
		if('%' == *p)
			PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = '%';
		PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = (uint8)(*p);
		p++;
	}
}

static void _WriteData(uint8 *pBuf,uint32 dwLen)
{
uint8 *p=pBuf;
uint32 i;

	if(dwLen == 0)
		return;
	PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = '%';
	PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = 'd';
	//填充日志文件暂存buf
	if(0x04 == PortWatch.byFlag && g_nWatch_Log_File  >= 0)
	{
		g_Watch_Log_Buf[g_nWatch_Buf_Len++] = '%';
		g_Watch_Log_Buf[g_nWatch_Buf_Len++] = 'd';
		g_Watch_Log_Buf[g_nWatch_Buf_Len++] = ':';
	}
	for(i=0;i<dwLen;i++)
	{
		if('%' == *p)
			PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = '%';
		PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = *p;
		//将报文填充至日志文件暂存buf
		if(0x04 == PortWatch.byFlag && g_nWatch_Log_File  >= 0 && g_nWatch_Buf_Len < (WATCH_LOG_BUFSIZE - 2))
		{
			DF_sprintf((char*)g_Watch_Log_Buf + g_nWatch_Buf_Len , "%02x ",*p);
			g_nWatch_Buf_Len += 3;
		}
		p++;
	}
}

static void ResetWatchVars(void)
{//复位监视所需的全局变量
	//如果打开了日志文件，就关闭
	if(g_nWatch_Log_File >= 0) 
	{
		if(g_nWatch_Buf_Len > 0)
		{
			write(g_nWatch_Log_File , (const void*)g_Watch_Log_Buf , (uint32)g_nWatch_Buf_Len);
			g_nWatch_Buf_Len = 0;
		}
		close(g_nWatch_Log_File);
		g_nWatch_Log_File = -1;
		//调试模式取消监视
		memset(g_debug_watch_port, 0, sizeof(g_debug_watch_port));
	}
	//对从模式来自超时或者来自MQTT的主的通知均可结束
	memset(&PortWatch,0,sizeof(TWatchCtrl));
}

static void ResaveNewFile()
{
char szCmd[300] = { 0 };
int i = 0;
	
	//关闭已达到存储上限的日志文件
	if(g_nWatch_Log_File >= 0) 
	{
		if(g_nWatch_Buf_Len > 0)
		{
			write(g_nWatch_Log_File , (const void*)g_Watch_Log_Buf , (uint32)g_nWatch_Buf_Len);
			g_nWatch_Buf_Len = 0;
		}
		close(g_nWatch_Log_File);
		g_nWatch_Log_File = -1;
	}
	//重命名历史日志文件
	snprintf(szCmd, sizeof(szCmd) - 1, "rm %s_%d", g_watch_path, WATCH_LOG_FILE_COUNT - 1);
	system(szCmd);
	for(i = (WATCH_LOG_FILE_COUNT - 2); i >= 0 ; i--)
	{
		memset(szCmd, 0, sizeof(szCmd));
		snprintf(szCmd, sizeof(szCmd) - 1, "mv %s_%d %s_%d", g_watch_path, i, g_watch_path, i + 1);
		system(szCmd);
	}
	memset(szCmd, 0, sizeof(szCmd));
	snprintf(szCmd, sizeof(szCmd) - 1, "mv %s %s_0", g_watch_path, g_watch_path);
	system(szCmd);
	//打开新的日志文件
	if(0 == strlen(g_watch_path))
		return;
	g_nWatch_Log_File = open(g_watch_path , O_RDWR | O_CREAT | O_TRUNC , 0666);
	if(g_nWatch_Log_File < 0)
	{
		Trace("Open log file(%s) failed", g_watch_path);
		return;
	}
	g_nWatch_Log_Size = 0;
	g_nWatch_Buf_Len = 0;
}

static void WriteWatch(char *pStr1,uint8 *pBuf,uint32 dwLen,char *pStr2)
{//填充监视缓冲区
	if(dwLen)
	{
		//加锁操作
		os_SEM_P(g_hPV_Watch);

		WriteString(pStr1);
		_WriteData(pBuf,dwLen);
		WriteString(pStr2);

	//如果要往日志文件输出
		if(0x04 == PortWatch.byFlag && g_nWatch_Log_File  >= 0)
		{
			g_Watch_Log_Buf[g_nWatch_Buf_Len++] = '\n';
			//暂存buf存储内容大于其容量的一半时开始往文件里写
//			if(g_nWatch_Buf_Len >= (WATCH_LOG_BUFSIZE / 2))
			if(g_nWatch_Buf_Len >= Write_Length_Limit)
			{
				g_nWatch_Log_Size += write(g_nWatch_Log_File , (const void*)g_Watch_Log_Buf , (uint32)g_nWatch_Buf_Len);
				g_nWatch_Buf_Len = 0;
				//日志文件达到指定大小，取消监视
				if(g_nWatch_Log_Size > WATH_LOG_SIZE) {
					ResaveNewFile();
				}
			}
		}
		//解锁
		os_SEM_V(g_hPV_Watch);
	}
}

void InitWatch(void)
{//初始化监视结构
	memset(&PortWatch,0,sizeof(TWatchCtrl));

	g_hPV_Watch = os_SEMInit();

	memset(g_debug_watch_port, 0, sizeof(g_debug_watch_port));
}

void SetWatchPath(char* path)
{
	if(NULL == path)
		return;
	if(0 == strlen(path))
		return;
	strncpy(g_watch_path, path, sizeof(g_watch_path));
}

///////////////////////////////////////////////////////////////
//	函 数 名 : SetWatch
//	函数功能 : 
//	处理过程 : 
//	备    注 : byFlag为0x04（调试模式）时，可以多次调用(每次调用byFlag必须等于0x04)来同时监视多个端口；
//					非调试模式仅能单次调用监视一个端口
//	作    者 : 
//	时    间 : 2021年12月20日
//	返 回 值 : void
//	参数说明 : uint32 dwPortID,
//				uint8 byFlag
///////////////////////////////////////////////////////////////
void SetWatch(uint32 dwPortID,uint8 byFlag)
{//复位监视信息
int i;

	memset(&PortWatch,0,sizeof(TWatchCtrl));
	//判断是否为调试模式
	if(byFlag == 0x04)
	{
		for(i = 0 ; i < debug_num; i++)
		{
			if(g_debug_watch_port[i] > 0)
				continue;
			g_debug_watch_port[i] = dwPortID;
			break;
		}
		if(i < debug_num)
		{
			//打开日志文件
			os_SEM_P(g_hPV_Watch);
			if(g_nWatch_Log_File < 0) {
				if(0 == strlen(g_watch_path))
				{
					os_SEM_V(g_hPV_Watch);
					return;
				}
				g_nWatch_Log_File = open(g_watch_path , O_RDWR | O_CREAT | O_APPEND , 0666);
				if(g_nWatch_Log_File < 0)
				{
					os_SEM_V(g_hPV_Watch);
					return;
				}
				g_nWatch_Log_Size = lseek(g_nWatch_Log_File, 0, SEEK_END);
				g_nWatch_Buf_Len = 0;
			}
			os_SEM_V(g_hPV_Watch);
		}
		else
		{
			Trace("Watched port count is too more in debug mode! watch failed");
			return;
		}
	}
//监视指定端口、指定的设备
	PortWatch.dwID		= dwPortID;
	PortWatch.byFlag	= byFlag;	
	PortWatch.dwOldCount= GetMSecs();
}

void WriteWatchData(uint8 *pBuf,uint32 dwLen)
{
uint32 i;
uint8 *p=pBuf;

	if(dwLen > WATCH_BUFSIZE)
		dwLen = WATCH_BUFSIZE;
	for(i=0;i<dwLen;i++)
	{
		PortWatch.WatchBuf[PortWatch.wWptr++%WATCH_BUFSIZE] = *p;
		p++;
	}
}

BOOL IsInWatching(uint32 portID)
{//检查该端口是否处于监视之下
char Head[40];
int i;
BOOL ret = TRUE;
TTime Time;

	//判断调试状态监视端口中是否有该端口
	if(0x04 == PortWatch.byFlag)
	{
		for(i = 0 ; i < debug_num; i++)
		{
			if(g_debug_watch_port[i] == portID)
				return TRUE;
		}
	}

	if(PortWatch.dwID != portID)
		return FALSE;
	if((uint32)(GetMSecs()-PortWatch.dwOldCount) >= 60000)
	{
		os_SEM_P(g_hPV_Watch);
		GetTime(&Time);
		DF_sprintf(Head,"\r\n\t === %d-%d %d:%d:%d ===",Time.Mon,Time.Day, Time.Hour,Time.Min,Time.Sec);
		WriteString(Head);
		PortWatch.dwOldCount	= GetMSecs();
		PortWatch.byCanelCount++;
		if(PortWatch.byCanelCount >= 3)
		{//3分钟没有任何读取报文，则认为本轮监视自动取消
			if(0x04 != PortWatch.byFlag)
				ResetWatchVars();
			ret = FALSE;
		}
		os_SEM_V(g_hPV_Watch);
	}
	return ret;
}

void WriteRxWatch(uint8 *pBuf,uint32 dwLen,char *pStr)
{
char Head[30];
TTime tt;

	if(dwLen > WATCH_BUFSIZE)
		dwLen = WATCH_BUFSIZE;
//	DF_sprintf(Head,"\r\n[%5d]Rx: ",GetMSecs()%100000);
	GetTime(&tt);
	DF_sprintf(Head,"\r\n\n[%04d%02d%02d %02d%02d%02d.%3d]Rx: ",tt.wYear, tt.Mon, tt.Day, tt.Hour, tt.Min, tt.Sec, tt.wMSec);
	WriteWatch(Head,pBuf,dwLen,pStr);
}

//填充发送缓冲区
void WriteTxWatch(uint8 *pBuf,uint32 dwLen,char *pStr)
{
char Head[30];
TTime tt;

	if(dwLen > WATCH_BUFSIZE)
		dwLen = WATCH_BUFSIZE;

//	DF_sprintf(Head,"\r\n\n[%5d]Tx: ",GetMSecs()%100000);
	GetTime(&tt);
	DF_sprintf(Head,"\r\n\n[%04d%02d%02d %02d%02d%02d.%3d]Tx: ",tt.wYear, tt.Mon, tt.Day, tt.Hour, tt.Min, tt.Sec, tt.wMSec);
	WriteWatch(Head,pBuf,dwLen,pStr);
}

uint32 ReadWatch(uint8 *pBuf,uint32 dwLen)
{
uint16	dwDataNum=(uint16)(PortWatch.wWptr-PortWatch.wRptr);
uint8 *sp,*dp;
uint32 i;

	if(dwDataNum > WATCH_BUFSIZE)
	{
		dwDataNum = WATCH_BUFSIZE;
		PortWatch.wRptr	= PortWatch.wWptr-WATCH_BUFSIZE;
	}
	if(dwDataNum>dwLen)
		dwDataNum = (uint16)dwLen;

	if(NULL != pBuf)	
	{
		sp = PortWatch.WatchBuf;
		dp = pBuf;
		for(i=0;i<dwDataNum;i++)
		{
			dp[i] = sp[PortWatch.wRptr++%WATCH_BUFSIZE];
		}	
	}	
	PortWatch.byCanelCount	= 0;
	return dwDataNum;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : SaveWatchFile
//	函数功能 : 用于停电、复位等情况时保存缓冲区数据
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2022年2月16日
//	返 回 值 : void
//	参数说明 : 
///////////////////////////////////////////////////////////////
void SaveWatchFile()
{
	//加锁操作
	os_SEM_P(g_hPV_Watch);
	
	//如果要往日志文件输出
	if(0x04 == PortWatch.byFlag && g_nWatch_Log_File  >= 0)
	{
		if(g_nWatch_Buf_Len > 0)
		{
			g_Watch_Log_Buf[g_nWatch_Buf_Len++] = '\n';
			g_nWatch_Log_Size += write(g_nWatch_Log_File , (const void*)g_Watch_Log_Buf , (uint32)g_nWatch_Buf_Len);
			g_nWatch_Buf_Len = 0;
			//日志文件达到指定大小，取消监视
			if(g_nWatch_Log_Size > WATH_LOG_SIZE) {
				ResaveNewFile();
			}
		}
	}
	//解锁
	os_SEM_V(g_hPV_Watch);	
}

void CancelWatch(void)
{//解除监视	
	os_SEM_P(g_hPV_Watch);
	ResetWatchVars();
	os_SEM_V(g_hPV_Watch);
}
