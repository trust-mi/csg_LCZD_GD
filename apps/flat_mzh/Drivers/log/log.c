/*
 * log.c
 * String and print log messages to console.
 * qianfan Zhao 2020-03-20
 *
 * C example:
 *   log_err("this is an %s message, %d", "error", 123);
 *   log_inf("this is an %s message, %f", "info", 1.23);
 *   log_dbg("this is a debug message");
 * Console output:
 *   2020-03-20 15:17:05 [ERR]: this is an error message, 123
 *   2020-03-20 15:17:05 [INF]: this is an info message, 1.230000
 *   2020-03-20 15:17:05 [DBG]: this is a debug message
 */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include "log.h"

#ifndef _MSC_VER
#if CONFIG_LOG_BUFSIZE < 100
#error "CONFIG_LOG_BUFSIZE limited"
#endif

static const char *log_level_names[] = {
	[LOG_LEVEL_DBG] = "DBG",
	[LOG_LEVEL_INF] = "INF",
	[LOG_LEVEL_ERR] = "ERR",
};

#if CONFIG_ENABLE_LOG_COLOR > 0
static const char *log_level_colors[] = {
	[LOG_LEVEL_DBG] = SHELL_COLOR_TEXT_YELLOW,
	[LOG_LEVEL_INF] = SHELL_COLOR_TEXT_GREEN,
	[LOG_LEVEL_ERR] = SHELL_COLOR_TEXT_RED,
};
#endif

#if CONFIG_ENABLE_LOG_DATE > 0 || CONFIG_ENABLE_LOG_TIME > 0
static int log_append_date_time(char **buf, size_t *bufsize, time_t epoch)
{
	struct tm *local = localtime(&epoch);
	const char *convent_formater =
		#if CONFIG_ENABLE_LOG_DATE > 0
		"%04d-%02d-%02d "
		#endif
		#if CONFIG_ENABLE_LOG_TIME > 0
		"%02d:%02d:%02d "
		#endif
		;
	size_t size = *bufsize;
	char *p = *buf;
	int ret = 0;

	int actsize = snprintf(p, size, convent_formater
		#if CONFIG_ENABLE_LOG_DATE > 0
			, local->tm_year + 1900,
			local->tm_mon + 1,
			local->tm_mday
		#endif
		#if CONFIG_ENABLE_LOG_TIME > 0
			, local->tm_hour,
			local->tm_min,
			local->tm_sec
		#endif
		);

	if (actsize >= size) { /* bufsize is not enough */
		actsize = size - 1;
		ret = -1;
	}

	*bufsize = size - actsize;
	*buf = p + actsize;
	return ret;
}
#endif

static int log_append_title(char **buf, size_t *bufsize, int level, const char *id)
{
	const char *name = log_level_names[level];
	size_t size = *bufsize;
	char *p = *buf;
	int ret = 0, actsize;

	if (id && id[0] != '\0')
		actsize = snprintf(p, size, "[%s %s]: ", id, name);
	else
		actsize = snprintf(p, size, "[%s]: ", name);

	if (actsize >= size) { /* bufsize is not enough */
		actsize = size - 1;
		ret = -1;
	}

	*bufsize = size - actsize;
	*buf = p + actsize;
	return ret;
}

static int log_check_level(int level)
{
	if (level > LOG_LEVEL_DBG && level < LOG_LEVEL_ERR)
		return -1;
	return 0;
}

static int log_snlog_va(int level, const char *id, char **buf, size_t *bufsize,
			const char *fmt, va_list arg, char endc)
{
	int used, actsize, turncated = 0;
	size_t size = *bufsize;
	char *p = *buf;

	size -= 3; /* keep space for "..." means log was truncated */
	size -= 1; /* keep space for endc */

#if CONFIG_ENABLE_LOG_DATE > 0 || CONFIG_ENABLE_LOG_TIME > 0
	if (log_append_date_time(&p, &size, time(NULL)) < 0) {
		turncated = 1;
		goto log_truncated;
	}
#endif

	if (log_append_title(&p, &size, level, id) < 0) {
		turncated = 1;
		goto log_truncated;
	}

	actsize = vsnprintf(p, size, fmt, arg);
	if (actsize >= size) { /* bufsize is not enough */
		actsize = size - 1;
		turncated = 1;
	}
	p += actsize;

log_truncated:
	if (turncated) {
		/* set the last as ... means that the log are truncated */
		*p++ = '.';
		*p++ = '.';
		*p++ = '.';
	}
	*p++ = endc;

	used = p - *buf;
	*bufsize -= used;
	*buf = p;

	return used;
}

static int log_buf_reserved_for_header(int level)
{
#if CONFIG_ENABLE_LOG_COLOR > 0
	return strlen(log_level_colors[level]);
#else
	return 0;
#endif
}

static int log_buf_reserved_for_tail(int newline)
{
	int len = 1; /* for '\0' */

#if CONFIG_ENABLE_LOG_COLOR > 0
	len += strlen(SHELL_COLOR_RESET);
#endif

	return len + !!newline;
}

static int log_buf_set_header(int level, char *buf)
{
#if CONFIG_ENABLE_LOG_COLOR > 0
	strcpy(buf, log_level_colors[level]);
#endif
	return 0;
}

static int log_buf_set_tail(int level, char *buf, int newline)
{
#if CONFIG_ENABLE_LOG_COLOR > 0
	strcat(buf, SHELL_COLOR_RESET);
#endif
	if (newline)
		strcat(buf, "\n");

	return 0;
}

static int log_snlog_va_color(int level, const char *id, char *buf, size_t bufsize,
			      const char *fmt, va_list arg)
{
	size_t size = bufsize - log_buf_reserved_for_tail(0);
	char *p = buf;

	if (!log_check_level(level)) {
		int l = log_buf_reserved_for_header(level);
		size -= l;
		if (size <= 0) /* bufsize limited */
			return -1;
		log_buf_set_header(level, p);
		p += l;

		l = log_snlog_va(level, id, &p, &size, fmt, arg, '\n');
		log_buf_set_tail(level, p, 0);

		return l + log_buf_reserved_for_header(level)
			 + log_buf_reserved_for_tail(0);
	}

	return -1;
}

int log_log(int level, const char *id, const char *fmt, ...)
{
	char buf[CONFIG_LOG_BUFSIZE] = { 0 };
	va_list arg;
	int ret;

	va_start(arg, fmt);
	ret = log_snlog_va_color(level, id, buf, sizeof(buf), fmt, arg);
	va_end(arg);

	printf("%s", buf);

	return ret;
}

/*
 * 2020-03-23 14:29:40 [TLOG DBG]: hexdump: size = 124
 * 0102030405060708 090A0B0C0D0E0F10 1112131415161718 191A1B1C1D1E1F20
 * 2122232425262728 292A2B2C2D2E2F30 3132333435363738 393A3B3C3D3E3F40
 * 4142434445464748 494A4B4C4D4E4F50 5152535455565758 595A5B5C5D5E5F60
 * 6162636465666768 696A6B6C6D6E6F70 7172737475767778 797A7B7C
 */
int log_with_hexdump(int level, const char *id,
		     const unsigned char *hex, int hexsize,
		     const char *fmt, ...)
{
	char buf[CONFIG_LOG_BUFSIZE] = { 0 }, *p = buf;
	size_t bufsize = sizeof(buf) - log_buf_reserved_for_tail(1);
	char endc = hexsize <= 24 ? ' ' : '\n';
	int end_with_newline = 0;
	int i;
	va_list arg;

	if (log_check_level(level) < 0)
		return -1;

	int l = log_buf_reserved_for_header(level);
	bufsize -= l;
	log_buf_set_header(level, p);
	p += l;

	va_start(arg, fmt);
	log_snlog_va(level, id, &p, &bufsize, fmt, arg, endc);
	va_end(arg);

	for (i = 0; i < hexsize && bufsize >= 3; i++) {
		end_with_newline = 0;
		snprintf(p, 3, "%02X", hex[i]);
		bufsize -= 2;
		p += 2;

		if (bufsize >= 2) {
			int n = i + 1;
			if (n % 8 == 0) {
				const char *split = " ";
				if (n % 32 == 0) {
					end_with_newline = 1;
					split = "\n";
				}
				strcat(p, split);
				--bufsize;
				p++;
			}
		}
	}

	log_buf_set_tail(level, p, !end_with_newline);
	printf("%s", buf);

	return 0;
}
#endif

