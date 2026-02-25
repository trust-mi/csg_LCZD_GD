#ifndef __APP_LOG_H__
#define __APP_LOG_H__

#define LOGFILE_SYSLOG		FOLDER_LOG_PATH"syslog"		//syslog打开标志
#define LOGFILE_SAVE		FOLDER_LOG_PATH"savelog"	//日志存储标志

#define LOGFILE_TRACE		"trace.log"					//trace
#define LOGFILE_MQTT		"mqtt.log"					//mqtt
#define LOGFILE_FRAME		"frame.log"					//frame

#define LOG_FRAME_SIZE		(1024*10)					//10K
#define LOG_MQTT_SIZE		(1024*50)					//50k

#define LOG_FILE_SIZE		(1024*1024*4)				//1M
#define LOG_FILE_NUM		(10)						//文件个数

#define LOG_FLAG_TRACE		(BIT0)
#define LOG_FLAG_FRAME		(BIT1)
#define LOG_FLAG_MQTT		(BIT2)
#define LOG_FLAG_SYSLOG		(BIT3)
#define	LOG_FLAG_SAVE		(BIT4)

typedef struct
{
	uint32	downLen;	//下行日志长度
	uint32	upLen;		//上行mqtt长度

	char	downBuf[LOG_FRAME_SIZE];	//下行缓冲区
	char	upBuf[LOG_MQTT_SIZE];	//上行缓冲区

	uint8	logFlag;	//日志标志bit0-trace,BIT1-376.2,bit2-mqtt,bit3-
	uint32	syslogTime;	//系统日志开启时间
	uint32	saveFileTime;//存储文件时间

	uint32	lastSaveTime;//最后一次下行存储时间
}TAppLog;

void set_log_level(uint16 level);
void app_Trace(char *szLogInfo,...);
void frame_Trace(char *head, uint8 *pBuf,uint32 len);
void json_Trace(char *topic, char *payload);
void asn_Trace(char *topic, uint8 *pBuf,uint32 len);
void check_log_timeout(BOOL bSave);
#endif
