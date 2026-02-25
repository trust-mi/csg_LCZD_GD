///////////////////////////////////////////////////////////////
//	文 件 名 : ViewVersion.c
//	文件功能 : 查看版本信息
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"

const WIN_STRUCT g_wsTxt[WS_TXT_SIZE] = //因此结构共用，故修改时注意TXT结构大小
{
	{CT_TXT, 0|PS_ROW_CENT, PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
	{CT_TXT, 2|PS_ROW_CENT, PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
	{CT_TXT, 4|PS_ROW_CENT, PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
	{CT_TXT, 6|PS_ROW_CENT, PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
	{CT_TXT, 8|PS_ROW_CENT, PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
	{CT_TXT, 10|PS_ROW_CENT,PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
	{CT_TXT, 12|PS_ROW_CENT,PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
	{CT_TXT, 14|PS_ROW_CENT,PS_WIN_LEFT|1,0, NULL, NULL, NULL, NULL, 31},
};
