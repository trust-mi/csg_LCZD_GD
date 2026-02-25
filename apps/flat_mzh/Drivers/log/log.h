/*
 * log.h
 * qianfan Zhao
 */

#ifndef FMIP_LOG_H
#define FMIP_LOG_H

#define LOG_LEVEL_DBG				3
#define LOG_LEVEL_INF				2
#define LOG_LEVEL_ERR				1
#define LOG_LEVEL_NONE				0

#ifndef LOG_LEVEL
#define LOG_LEVEL LOG_LEVEL_NONE
#endif

#define SHELL_COLOR_RESET                "\033[0m"
#define SHELL_COLOR_TEXT_BLACK           "\033[2;30m"
#define SHELL_COLOR_TEXT_RED             "\033[2;31m"
#define SHELL_COLOR_TEXT_GREEN           "\033[2;32m"
#define SHELL_COLOR_TEXT_YELLOW          "\033[2;33m"
#define SHELL_COLOR_TEXT_BLUE            "\033[2;34m"
#define SHELL_COLOR_TEXT_MAGENTA         "\033[2;35m"
#define SHELL_COLOR_TEXT_CYAN            "\033[2;36m"
#define SHELL_COLOR_TEXT_WHITE           "\033[2;37m"

//..#include <stdint.h>

/*
 * 2020-03-20 11:17:00 [LOG_ID ERR]: This is an error message.
 */
#ifndef LOG_ID
#define LOG_ID ""
#endif

#ifndef CONFIG_ENABLE_LOG_DATE
#define CONFIG_ENABLE_LOG_DATE 1
#endif

#ifndef CONFIG_ENABLE_LOG_TIME
#define CONFIG_ENABLE_LOG_TIME 1
#endif

#ifndef CONFIG_LOG_BUFSIZE
#define CONFIG_LOG_BUFSIZE 5120
#endif

#ifndef CONFIG_ENABLE_LOG_COLOR
#define CONFIG_ENABLE_LOG_COLOR 1
#endif

#ifndef _MSC_VER
int log_log(int level, const char *id, const char *fmt, ...);
int log_with_hexdump(int level, const char *id, const unsigned char *hex, int hexsize,const char *fmt, ...);
#endif

#if LOG_LEVEL >= LOG_LEVEL_ERR
	#define log_err(fmt, ...) do {					\
		log_log(LOG_LEVEL_ERR, LOG_ID, fmt, ##__VA_ARGS__);	\
	} while (0)

	#define log_err_hexdump(buf, size, fmt, ...) do {		\
		log_with_hexdump(LOG_LEVEL_ERR, LOG_ID, buf, size,	\
				 fmt, ##__VA_ARGS__);			\
	} while (0)
#if LOG_LEVEL >= LOG_LEVEL_INF
	#define log_inf(fmt, ...) do {					\
		log_log(LOG_LEVEL_INF, LOG_ID, fmt, ##__VA_ARGS__);	\
	} while (0)

	#define log_inf_hexdump(buf, size, fmt, ...) do {		\
		log_with_hexdump(LOG_LEVEL_INF, LOG_ID, buf, size,	\
				 fmt, ##__VA_ARGS__);			\
	} while (0)
#if LOG_LEVEL >= LOG_LEVEL_DBG
	#define log_dbg(fmt, ...) do {					\
		log_log(LOG_LEVEL_DBG, LOG_ID, fmt, ##__VA_ARGS__);	\
	} while (0)

	#define log_dbg_hexdump(buf, size, fmt, ...) do {		\
		log_with_hexdump(LOG_LEVEL_DBG, LOG_ID, buf, size,	\
				 fmt, ##__VA_ARGS__);			\
	} while (0)
#endif /* LOG_LEVEL_DBG */
#endif /* LOG_LEVEL_INF */
#endif /* LOG_LEVEL_ERR */
#endif

#ifdef _MSC_VER
#define log_dbg
#define log_inf
#define log_err
#define log_dbg_hexdump
#else
#ifndef log_dbg
#define log_dbg(fmt, ...)
#define log_dbg_hexdump(buf, size, fmt, ...)
#endif

#ifndef log_inf
#define log_inf(fmt, ...)
#define log_inf_hexdump(buf, size, fmt, ...)
#endif

#ifndef log_err
#define log_err(fmt, ...)
#define log_err_hexdump(buf, size, fmt, ...)
#endif
#endif
