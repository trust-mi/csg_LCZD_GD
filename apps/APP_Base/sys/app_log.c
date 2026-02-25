#include "app_base.h"
//#include <string.h>
#include <stdio.h>
//#include <stdlib.h>
#include "app_log.h"
#include "../../../Flat/sys/os.h"
#if(!MOS_MSVC)
#include <syslog.h>
#endif

static TAppLog appLog;
static HPARA g_hPV_appLog = NULL;
static HPARA g_hPV_mqttLog = NULL;
static pid_t ppid = 0;

extern INT DF_sprintf2(char *buf, char *format, va_list *arg_pt);
extern void MSVCTrace(char *Msg);

static HPARA get_log_patch(void)
{
	return FOLDER_LOG_PATH;
}

static HPARA get_syslog_patch(void)
{
	return LOGFILE_SYSLOG;
}

static HPARA get_save_patch(void)
{
	return LOGFILE_SAVE;
}

static void _check_syslog_file(void)
{
	TFileInfo fileAttr;
	TTime tTime;

	if(FileIsExist(get_syslog_patch()))
	{
		if(!FileGetInfo(get_syslog_patch(),&fileAttr))
			GetTime(&tTime);
		else
			memcpy(&tTime,&fileAttr.FileTime,sizeof(TTime));
		appLog.syslogTime = Time2Sec(&tTime);
		appLog.logFlag |= LOG_FLAG_SYSLOG;
		if((uint32)(GetSec() - appLog.syslogTime) > 6*60*60)
		{//2小时
			appLog.logFlag &= ~LOG_FLAG_SYSLOG;
			remove(get_syslog_patch());
		}
	}
	else
	{
		appLog.logFlag &= ~LOG_FLAG_SYSLOG;
	}
}

static void _check_save_file(void)
{
	TFileInfo fileAttr;
	TTime tTime;

	if(FileIsExist(get_save_patch()))
	{
		if(!FileGetInfo(get_save_patch(),&fileAttr))
			GetTime(&tTime);
		else
			memcpy(&tTime,&fileAttr.FileTime,sizeof(TTime));
		if(Time2Sec(&tTime)!=appLog.saveFileTime)
		{//预防删除不掉
			appLog.saveFileTime = Time2Sec(&tTime);
			appLog.logFlag |= LOG_FLAG_SAVE;
			remove(get_save_patch());
		}
	}
}

static void _log_file_bak(char *fileName)
{
	char szNowName[128];
	char szNextName[128];
	uint8 i;

	for (i=0;i<LOG_FILE_NUM;i++)
	{
		snprintf(szNextName,128,"%s.%d.gz",fileName,LOG_FILE_NUM-i);
		if(i==(LOG_FILE_NUM - 1))
			snprintf(szNowName,128,"%s.gz",fileName);
		else
			snprintf(szNowName,128,"%s.%d.gz",fileName,(LOG_FILE_NUM-i-1));
		if(FileIsExist(szNowName))
		{
			if(FileIsExist(szNextName))
			{
				remove(szNextName);
			}
			FileRename(szNowName,szNextName);
		}
	}
}

static void _save_file_now(char *patch,char *pBuf,uint32 size)
{
	TFileWrite wFile;
	TGetFileLen FileLen;
	char szName[128];

	FileLen.iszName = patch;
	GetFileLen(&FileLen);
	if(size)
	{
		if(FileLen.odwLen > LOG_FILE_SIZE)
		{//文件大小超限
			_log_file_bak(patch);
			snprintf(szName,128,"%s.gz",patch);
			if(FileIsExist(szName))
				remove(szName);
			snprintf(szName,128,"gzip %s",patch);
			system(szName);
			wFile.idwOffset = 0;
		}
		else
			wFile.idwOffset = FileLen.odwLen;
		wFile.iszName = patch;
		wFile.ipvBuf = pBuf;
		wFile.idwBufLen = size;
		FileWrite(&wFile);
	}
}

void app_Trace(char *szLogInfo,...)
{//注册错误信息
	char *patch = get_log_patch();
	TTask    *pTK;
	va_list  arg_pt;
	TTime tTime;
	char szLog[200];
	char name[128];
	uint8 len = 0;

	if(NULL == patch)
		return;
	pTK		= (TTask *)os_GethTask();
	if(NULL == pTK)
		snprintf(name,128,"root");
	else
		snprintf(name,128,"%s",pTK->szName);
	os_SEM_P(g_hPV_appLog);
	GetTime(&tTime);
	memset(szLog,0,200);
	snprintf(szLog,200,"%02d-%02d %02d:%02d:%02d.%03d [%d][%s]:",tTime.Mon,tTime.Day,\
		tTime.Hour,tTime.Min,tTime.Sec,tTime.wMSec,ppid,name);
	len = strlen(szLog);
	va_start(arg_pt, szLogInfo);
#if(MOS_MSVC)
	DF_sprintf2(&szLog[len],szLogInfo,&arg_pt);
#else
	vsnprintf(&szLog[len],200-len-2,szLogInfo, arg_pt);
#endif
	va_end(arg_pt);
#if(!MOS_MSVC)
	if(appLog.logFlag&LOG_FLAG_SYSLOG)
	{
		syslog(LOG_INFO | LOG_USER, "[%s]%s ",name,&szLog[len]);
	}
	szLog[strlen(szLog)] = '\n';
	snprintf(name,128,"%s%s",patch,LOGFILE_TRACE);
	_save_file_now(name,szLog,strlen(szLog));
	printf("%s",szLog);
#else
	szLog[strlen(szLog)] = '\n';
	MSVCTrace(szLog);
#endif
	os_SEM_V(g_hPV_appLog);
}

static void _save_file_type(uint8 type)
{
	char *patch = get_log_patch();
	char name[128];

	if(type == 1)
	{
		if(patch)
		{
			snprintf(name,128,"%s%s",patch,LOGFILE_FRAME);
			_save_file_now(name,appLog.downBuf,appLog.downLen);
		}
		memset(appLog.downBuf,0,sizeof(appLog.downBuf));
		appLog.downLen = 0;
	}
	else
	{
		if(patch)
		{
			snprintf(name,128,"%s%s",patch,LOGFILE_MQTT);
			_save_file_now(name,appLog.upBuf,appLog.upLen);
		}
		memset(appLog.upBuf,0,sizeof(appLog.upBuf));
		appLog.upLen = 0;
	}
}

static void _log_frame(char *taskName,char *head, uint8 *buf,uint32 len)
{
#if(!MOS_MSVC)
	char szlog[1024]={0};
	uint32 logLen,i;
	
	snprintf(szlog,1024,"[%s][%s]",taskName,head);
	logLen = strlen(szlog);
	for(i = 0; i < len; i++)
	{
		DF_sprintf(&szlog[logLen],"%02X",buf[i]);
		logLen+=2;
		if(logLen > 1024)
			break;
	}
	syslog(LOG_INFO | LOG_USER, "%s",szlog);
#endif
}

void frame_Trace(char *head, uint8 *pBuf,uint32 len)
{
	TTask  *pTK;
	TTime tTime;
	uint32 i;
	char szTmp[100];
	char name[32];

	CHECKPTR0(head);
	CHECKPTR0(pBuf);
	if(len == 0)
		return;
	pTK		= (TTask *)os_GethTask();
	if(NULL == pTK)
		snprintf(name,32,"root");
	else
		snprintf(name,32,"%s",pTK->szName);
	if(appLog.logFlag&LOG_FLAG_FRAME)
	{
		GetTime(&tTime);
		snprintf(szTmp, 100, "%02d-%02d %02d:%02d:%02d.%03d [%d][%s] %s:", tTime.Mon, tTime.Day, \
			tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec,ppid,name,head);
		if((appLog.downLen+strlen(szTmp)) >= LOG_FRAME_SIZE)
			_save_file_type(1);
		//此处不能添加else,否则此帧报文存储不上
		{
			strncat(&appLog.downBuf[appLog.downLen], szTmp, strlen(szTmp));
			appLog.downLen += strlen(szTmp);
			for (i = 0; i < len; i++)
			{
				if ((appLog.downLen + 2) >= LOG_FRAME_SIZE)
					_save_file_type(1);
				snprintf(szTmp, 3, "%02X", pBuf[i]);
				strncat(&appLog.downBuf[appLog.downLen], szTmp, 2);
				appLog.downLen += 2;
			}
			if ((appLog.downLen + 1) >= LOG_FRAME_SIZE)
				_save_file_type(1);
			appLog.downBuf[appLog.downLen++]='\n';
		}
	}
#if(!MOS_MSVC)
	if(appLog.logFlag&LOG_FLAG_SYSLOG)
	{
		_log_frame(name,head,pBuf,len);
	}
	TraceHex(head,pBuf,(uint16)len);
#else
	TraceHex(head,pBuf,(uint16)len);
#endif
}


void json_Trace(char *topic, char *payload)
{
	char *patch = get_log_patch();
	char szPPid[10];
	char name[128];

	CHECKPTR0(topic);
	CHECKPTR0(payload);
//	printf("%s\n",topic);
	if(appLog.logFlag&LOG_FLAG_MQTT)
	{
		os_SEM_P(g_hPV_mqttLog);
		snprintf(szPPid,10,"[%d]",ppid);
		if((appLog.upLen+strlen(topic)+strlen(szPPid))>=LOG_MQTT_SIZE)
			_save_file_type(2);
		//此处不能添加else,否则此帧报文存储不上
		{
			strncat(&appLog.upBuf[appLog.upLen], topic, strlen(topic));
			appLog.upLen += strlen(topic);
			strncat(&appLog.upBuf[appLog.upLen], szPPid, strlen(szPPid));
			appLog.upLen += strlen(szPPid);
			if((appLog.upLen+strlen(payload)) >= LOG_MQTT_SIZE)
			{
				_save_file_type(2);
				if(strlen(payload) > LOG_MQTT_SIZE)
				{
					if(patch)
					{
						snprintf(name,128,"%s%s",patch,LOGFILE_MQTT);
						_save_file_now(name,payload,strlen(payload));
					}
				}
				else
				{
					memcpy(&appLog.upBuf[appLog.upLen],payload,strlen(payload));
					appLog.upLen+=strlen(payload);
				}
			}
			else
			{
				memcpy(&appLog.upBuf[appLog.upLen],payload,strlen(payload));
				appLog.upLen+=strlen(payload);
			}
			if ((appLog.upLen + 1) >= LOG_MQTT_SIZE)
				_save_file_type(2);
			appLog.upBuf[appLog.upLen++]= '\n';
		}
		os_SEM_V(g_hPV_mqttLog);
	}
}

void asn_Trace(char *topic, uint8 *pBuf,uint32 len)
{
	TTime tTime;
	uint32 i;
	char szTmp[30];

	CHECKPTR0(topic);
	CHECKPTR0(pBuf);

	if(appLog.logFlag&LOG_FLAG_MQTT)
	{
		os_SEM_P(g_hPV_mqttLog);
		GetTime(&tTime);
		snprintf(szTmp, 30, "%02d-%02d %02d:%02d:%02d.%03d [%d]:", tTime.Mon, tTime.Day, \
			tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec,ppid);
		if((appLog.upLen+strlen(topic)+strlen(szTmp)) >= LOG_MQTT_SIZE)
			_save_file_type(2);
		//此处不能添加else,否则此帧报文存储不上
		{
			//时间
			strncat(&appLog.upBuf[appLog.upLen], szTmp, strlen(szTmp));
			appLog.upLen += strlen(szTmp);
			//主题
			strncat(&appLog.upBuf[appLog.upLen], topic, strlen(topic));
			appLog.upLen += strlen(topic);

			for (i = 0; i < len; i++)
			{
				if ((appLog.upLen + 2) >= LOG_MQTT_SIZE)
					_save_file_type(2);
				snprintf(szTmp, 3, "%02X", pBuf[i]);
				strncat(&appLog.upBuf[appLog.upLen], szTmp, 2);
				appLog.upLen += 2;
			}
			if ((appLog.upLen + 1) >= LOG_MQTT_SIZE)
				_save_file_type(2);
			appLog.upBuf[appLog.upLen++]='\n';
		}
		os_SEM_V(g_hPV_mqttLog);
	}
}

void check_log_timeout(BOOL bSave)
{
	_check_syslog_file();
	_check_save_file();

	if(((uint32)(GetSec()-appLog.lastSaveTime) > (5*60))||(appLog.logFlag & LOG_FLAG_SAVE)||(bSave))
	{//5分帧
		_save_file_type(1);
		_save_file_type(2);
		appLog.lastSaveTime = GetSec();
		appLog.logFlag &= ~LOG_FLAG_SAVE;
	}
}

void set_log_level(uint16 level)
{//111
	if(level/100)
		appLog.logFlag|=LOG_FLAG_MQTT;
	if(level/10)
		appLog.logFlag|=LOG_FLAG_FRAME;
	if(level%10)
		appLog.logFlag|=LOG_FLAG_TRACE;
}

void Init_appLog(void)
{
#if(MOS_LINUX)
	ppid =  getpid();
#endif
	g_hPV_appLog = os_SEMInit();
	g_hPV_mqttLog = os_SEMInit();
	memset(&appLog,0,sizeof(TAppLog));
	mkdirs(get_log_patch(),0755);
	//初始化syslog标志
	_check_syslog_file();
	appLog.lastSaveTime = GetSec();

	set_log_level(111); //TODO
}
