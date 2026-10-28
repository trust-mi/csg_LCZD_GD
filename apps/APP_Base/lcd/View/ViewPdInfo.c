///////////////////////////////////////////////////////////////
//	文 件 名 : ViewSysUsage.c
//	文件功能 : 显示物联二维码
//	作    者 : 终端软件
//	创建时间 : 2025年10月10日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "sysData.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "csgFunc.h"
#include "qrencode.h"
#ifdef SOFTWARE_PLAT_EULER
#if(APP_SEL == APP_STTU)
extern void QRCode_UpdateWin(void);
extern void UpdateScreen(void);

static void Onpaint(HPARA hPara,int nPage);
static void OnCreate(HPARA hObj);

#include <dlfcn.h>
typedef QRcode* (*QRCODE_ENCODESTRING)(const char *string, int version, int level, int hint, int casesensitive);
typedef void (*QRCODE_FREE)(QRcode *qrcode);
typedef struct
{
	QRCODE_ENCODESTRING	QRcode_encodeString;
	QRCODE_FREE QRcode_free;
	HPARA dyhandle;
}TdlQr;
TdlQr qrdl = {NULL,NULL};
// 二维码配置
#define QR_VERSION   6
#define QR_SCALE     3      
#define OUT_PIXEL_W  128       
#define OUT_PIXEL_H  128       
char QRInfo[24];
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint8 LcdBuf[MLCD_HEIGHT][MLCD_WIDTH/8 + 1];
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

typedef struct _TLcdPdInfo{
	char Buf[WS_TXT_SIZE][31];
}TLcdPdInfo;

static BOOL _init_qrdl(void)
{
	char path[128];
	char *error;
	uint8 count = 0;
	TdlQr *p = &qrdl;
	
	if(NULL == p)
		return FALSE;
	
	if(p->dyhandle)
		return TRUE;
	snprintf(path,128,"%slibqrencode.so",FOLDER_LIB_PATH);
	if(!FileIsExist(path))
		return FALSE;
	p->dyhandle = dlopen(path,RTLD_LAZY);
	if(!p->dyhandle)
	{
		return FALSE;
	}
	dlerror();
	p->QRcode_encodeString = dlsym(p->dyhandle,"QRcode_encodeString");
	if((error=dlerror())!=NULL)	count++;
	p->QRcode_free = dlsym(p->dyhandle,"QRcode_free");
	if((error=dlerror())!=NULL)	count++;

	if(count)
	{
		dlclose(p->dyhandle);
		p->dyhandle = NULL;
		return FALSE;
	}
	return TRUE;
}

static void generate_qrcode2LcdBuf(const char *text,BOOL isClose)
{
	TdlQr *p = &qrdl;
    int qr_pixel_w, qr_pixel_h, start_x, start_y;
    int x, y, mx, my, px, py;
    int byte_idx, bit_idx;
    QRcode *qrcode;

    qrcode = p->QRcode_encodeString(text, QR_VERSION, QR_ECLEVEL_Q, QR_MODE_8, 1);

    if (!qrcode)
    {
        fprintf(stderr, "QRcode encode failed!\n");
        return;
    }

    qr_pixel_w = qrcode->width * QR_SCALE;
    qr_pixel_h = qrcode->width * QR_SCALE;

    start_x = (MLCD_WIDTH - qr_pixel_w) / 2;
    start_y = (MLCD_HEIGHT - qr_pixel_h) / 2;
    for (y = 0; y < qr_pixel_h; y++)
    {
        for (x = 0; x < qr_pixel_w; x++)
        {
            mx = x / QR_SCALE;
            my = y / QR_SCALE;

            if (qrcode->data[my * qrcode->width + mx] & 0x01)
            {
                px = start_x + x;
                py = start_y + y;
				
                if (px < 0 || px >= MLCD_WIDTH || py < 0 || py >= MLCD_HEIGHT)
                {
                    continue;
                }
				
                byte_idx = px / 8;
                bit_idx  = 7 - (px % 8);

				if (isClose)
				{
					LcdBuf[py][byte_idx] |= ~(1 << bit_idx);
				}
				else
					LcdBuf[py][byte_idx] |= (1 << bit_idx);
            }
        }
    }
	
    p->QRcode_free(qrcode);
}

static void OnKey(HPARA hPara,uint32 dwKey)
{
	if (dwKey == KEY_ESC)
	{
		if (strlen(QRInfo) != 0)
		{
			//ClearWin();
			generate_qrcode2LcdBuf(QRInfo,TRUE);
			UpdateScreen();
		}
		WinClose();
	}
}

void ViewQRCode(HPARA hUser)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	p->fOnPaint = Onpaint;
	p->fOnKey	= OnKey;
	p->fOnCreate = OnCreate;
	SetWinStruct( p,NULL, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}


void OnCreate(HPARA hObj)
{
	memset(QRInfo,0,sizeof(QRInfo));
	if(_init_qrdl())
	{
		if (shell_command("devinfo -n | awk '{print $2}'",NULL,QRInfo,24))
		{
			MsgBoxAutoClose("提示","NodeID获取失败",2);
		}
	}
	else
	{
		MsgBoxAutoClose("提示","动态库初始化失败",2);
	}
}

static void Onpaint(HPARA hPara,int nPage)
{
	if (strlen(QRInfo) != 0)
	{
		generate_qrcode2LcdBuf(QRInfo,FALSE);
		UpdateScreen();
	}
	else
	{
		WinClose();
	}
}
#endif
#endif