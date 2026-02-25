///////////////////////////////////////////////////////////////
//	文 件 名 : app_zlog.c
//	文件功能 : 日志接口
//	作    者 : WANG.YL
//	创建时间 : 2025年11月14日
//	项目名称 : Apps
//	操作系统 :
//	备    注 : log_debug 控制台输出
//			   log_trace 日志输出
//			   log_mqtt  MQTT输出	
//	           log_frame 报文输出
//	历史记录 :
///////////////////////////////////////////////////////////////
#include <stdio.h>
#include "zlog.h"
#include "app_base.h"
#if EN_ZLOG
#define ZLOG_CFG_FILE_PATH FOLDER_INSTALL_PATH APP_NAME ".cfg"
#define FOLDER_LOG_TMP_PATH "/tmp/"APP_NAME"/"

zlog_category_t *debug = NULL;

/*
/ 默认配置文件(输出到/tmp/APP_NAME/)
*/
char* generate_zlog_config(const char* module_name, const char* rotate_size, int file_count) 
{
    char* config = MemAlloc(2048);
    if (!config) 
		return NULL;
    
    snprintf(config, 2048,
        "[global]\n"
        "strict init = true\n"
        "buffer min = 1024\n"
        "buffer max = 2MB\n"
        "rotate lock file = /tmp/%s_log.lock\n"
        "file perms = 777\n"
        "default format = \"%%d %%m%%n\"\n"
        "\n"
        "[levels]\n"
		"TRACE = 30, LOG_DEBUG\n"
		"MQTT = 31, LOG_DEBUG\n"
		"TFRAME = 32, LOG_DEBUG\n"
		"RFRAME = 33, LOG_DEBUG\n"
        "\n"
        "[formats]\n"
        "tx\t= \"%%d.%%ms %%X%%m%%n\"\n"
        "rx\t= \"%%d.%%ms %%x%%m%%n\"\n"
        "\n"
        "[rules]\n"
        "debug.=debug >stdout;\n"
        "debug.=TRACE   \"/tmp/%s/trace.log\",%s * %d ~ \"/data0/log/%s/trace.#3r.log\";\n"
        "debug.=MQTT   \"/tmp/%s/mqtt.log\",%s * %d ~ \"/data0/log/%s/mqtt.#3r.log\";\n"
        "debug.=TFRAME   \"/tmp/%s/frame.log\",%s * %d ~ \"/data0/log/%s/frame.#3r.log\";tx\n"
        "debug.=RFRAME   \"/tmp/%s/frame.log\",%s * %d ~ \"/data0/log/%s/frame.#3r.log\";rx\n",
        module_name,
        module_name, rotate_size, file_count, module_name,
        module_name, rotate_size, file_count, module_name,
        module_name, rotate_size, file_count, module_name,
        module_name, rotate_size, file_count, module_name
    );
    
    return config;
}

/*
/ 16进制打印
*/
void log_frame(char *head, unsigned char *pBuf,unsigned short len)
{
#if(MOS_MSVC)
	TraceHex(head,pBuf,len);
#else
	if (!debug)
		return;
	if (memcmp(head,LOGTX,1) == 0)
		hzlog_tframe(debug,pBuf,len);
	else
		hzlog_rframe(debug,pBuf,len);
#endif
}

/*
/ mqtt打印
*/
void log_mqtt(char *topic, char *payload)
{
#if(MOS_MSVC)
//	Trace(topic);
//	Trace(payload);
#else
	if (!debug)
		return;
	zlog_mqtt(debug, "%s\n%s", topic, payload);
#endif
}

static void log_load(void) {
#if (MOS_LINUX)
    const char *log_files[] = {"trace.log", "frame.log", "mqtt.log"};
    const int file_count = sizeof(log_files) / sizeof(log_files[0]);
    
    char src_path[512];
    char dst_path[512]; 
	char cmd[1024];
    int ret;

    for (int i = 0; i < file_count; i++) {
        const char *filename = log_files[i];

        ret = snprintf(src_path, sizeof(src_path), "%s%s", FOLDER_LOG_PATH, filename);
        if (ret < 0 || ret >= sizeof(src_path)) {
            continue;
        }
        ret = snprintf(dst_path, sizeof(dst_path), "%s%s", FOLDER_LOG_TMP_PATH, filename);
        if (ret < 0 || ret >= sizeof(dst_path)) {
            continue;
        }

        if (access(src_path, F_OK) != 0) {
            continue;
        }
		
        ret = snprintf(cmd, sizeof(cmd), "mv %s %s", src_path, dst_path);
        if (ret < 0 || ret >= sizeof(cmd)) {
            continue;
        }
	
        ret = system(cmd);
		sync();
    }
#endif
}

/*
/ 初始化
*/
int Log_Lib_Init(void)
{
#if(MOS_LINUX)
	struct stat st;
	int ret = 0;
	int rc;
	char *config_str;
	
	log_load();
	
	if (stat(ZLOG_CFG_FILE_PATH, &st) < 0)
	{
		config_str = generate_zlog_config(APP_NAME, "2M", 10);
		rc = zlog_init(config_str);
		MemFree(config_str);
		if (rc) {
			printf("init log cfg failed\n");
			return -1;
		}
	}
	else
	{
		rc = zlog_init(ZLOG_CFG_FILE_PATH);
		if (rc) {
			printf("init log failed %s\n",ZLOG_CFG_FILE_PATH);
			return -1;
		}
	}
	
	debug = zlog_get_category("debug");
	if(debug == NULL)
		ret = -2;

	if(ret == 0)
	{
		zlog_trace(debug,"init zlog success!");
	}

	return ret;
#endif
	return 0;
}

static void log_reserve(void) {
#if (MOS_LINUX)
    const char *log_files[] = {"trace.log", "frame.log", "mqtt.log"};
    const int file_count = sizeof(log_files) / sizeof(log_files[0]);
    
    char src_path[512];
    char dst_path[512]; 
	char cmd[1024];
    int ret;

    for (int i = 0; i < file_count; i++) {
        const char *filename = log_files[i];

        ret = snprintf(src_path, sizeof(src_path), "%s%s", FOLDER_LOG_TMP_PATH, filename);
        if (ret < 0 || ret >= sizeof(src_path)) {
            continue;
        }
        ret = snprintf(dst_path, sizeof(dst_path), "%s%s", FOLDER_LOG_PATH, filename);
        if (ret < 0 || ret >= sizeof(dst_path)) {
            continue;
        }

        if (access(src_path, F_OK) != 0) {
            continue;
        }
		
        ret = snprintf(cmd, sizeof(cmd), "mv %s %s", src_path, dst_path);
		log_debug("%s",cmd);
        if (ret < 0 || ret >= sizeof(cmd)) {
            continue;
        }
	
        ret = system(cmd);
		sync();
    }
#endif
}

/*
/ 释放
*/
int Log_Lib_fini(void)
{
#if(MOS_LINUX)
	log_reserve();
	zlog_fini();
#endif
	return 0;
}
#endif