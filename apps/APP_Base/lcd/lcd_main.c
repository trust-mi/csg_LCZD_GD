///////////////////////////////////////////////////////////////
//	文 件 名 : lcd_main
//	文件功能 : LCD与KEY任务入口
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "hal.h"
#include "usros.h"
#include "SdataCenter.h"
#include "module.h"

extern BOOL Old_DeskTop(void);
extern void Lcd_RedrawAll(void);
extern uint8 bspGetKey(void);
extern void infoInit(void);
extern void _Beep_Ctrl(BOOL isOn);
extern BOOL IsAlmStatus(void);
extern void SystemReset(char *Msg);
extern void lcd_damo(void);
extern void InitCycleDispStatus(void);
extern void Alarm_Led(BOOL isOn);
void OpenBackLight(void);
void CloseBackLight(void);
uint32 dwLastKeyTime=0;
#define CLOSE_BACK_LIGHT_TIME	60000	//关闭背光并退回主窗口时间
#define PROGRAM_KEY_TIME		3000	//编程按键持续时间
static BOOL bOpenBackLight = FALSE;
uint32 dwLastPassTime=0;
BOOL bOpenPass = TRUE;
uint16 g_LCDMPNo = 0;
uint8 g_LCDAlmFlag = 0;
extern TWin *pWinDeskTop;

static BOOL bCloseWin=FALSE;
extern void deskCycleDisp(void);
#define APP_WINDOW_BMP_DATA_SIZE	(160 * 240 / 8)
static uint8 lcd_data[APP_WINDOW_BMP_DATA_SIZE];
static uint8 OldLcdBuf[MLCD_HEIGHT][MLCD_WIDTH/8+1];
extern uint8 LcdBuf[MLCD_HEIGHT][MLCD_WIDTH/8+1];
static BOOL bFreshLCD = TRUE;
static uint8 _key_value = KEY_NULL;

static uint32 gdwAlmFlag;

#if MOS_LINUX
static struct hal_device_lcd *lcd = NULL;
static struct hal_device_key *key = NULL;

static int _app_lcd_init(void)
{
	lcd = (struct hal_device_lcd *)hal_device_get("+++lcd");
	if (!lcd) {
		Trace("hal_device_get lcd failed");
		return -1;
	}
//	Trace("hal_device_get lcd %x",lcd);
	return 0;
}

static int _app_key_init(void)
{
	key = (struct hal_device_key *)hal_device_get("+++key");
	if (!key) {
		Trace("hal_device_get key failed");
		return -1;
	}
//	Trace("hal_device_get key %x",key);
	return 0;
}

static BOOL _get_app_key(uint8 *pkeyValue)
{
	struct cached_key_event key_event;
	int ret = -1;

    if(key)
	{
		ret = key->get(key, &key_event, 1);
		if(ret == -1)
			return FALSE;
		if(key_event.status == 0)
		{
			*pkeyValue = KEY_NULL;
			return TRUE;
		}
		else
		{
			*pkeyValue = key_event.key;
			return TRUE;
		}
	}
	return FALSE;
}

void _app_lcd_screen_refresh(void)
{
	int i= 0,j,k;

	if(lcd)
	{
		for (k = 0; k < MLCD_HEIGHT; k++)
		{
			for (j = 0;  j < MLCD_WIDTH/8; j++)
			{
				lcd_data[i++] = OldLcdBuf[k][j];
			}
		}
		lcd->draw(lcd, 0, 0, 159, 239, lcd_data, APP_WINDOW_BMP_DATA_SIZE);
	}
}

void DX_UpdateWin(TRc *pRc)
{
int Row=pRc->Top ;
int Col;
int i,j;
int Len=(pRc->Width+7)/8;
int Left=pRc->Left;

	for(i=0;i<pRc->Height;i++,Row++)
	{
		Col	= Left/8;
		for(j=0;j<Len;j++,Col++)
		{
			if(OldLcdBuf[Row][Col] != LcdBuf[Row][Col])
			{
				OldLcdBuf[Row][Col] = LcdBuf[Row][Col];
				bFreshLCD = TRUE;
			}
		}
	}
}
//后期修改
void QRCode_UpdateWin(void)
{
    int row;
    int col;

    for (row = 0; row < MLCD_HEIGHT; row++)
    {
        for (col = 0; col < MLCD_WIDTH / 8; col++)
        {
            if (OldLcdBuf[row][col] != LcdBuf[row][col])
            {
                OldLcdBuf[row][col] = LcdBuf[row][col];
                bFreshLCD = TRUE;
            }
        }
    }
}
#endif

void fresh_batPower(uint8 flag)
{
	static uint32 lastCtrlTime = 0;
	uint32 nowTime = GetMSecs();

	if(IsACSupply())
		return;
	if ((lastCtrlTime == 0)||((uint32)(nowTime - lastCtrlTime)>1*1000))
	{
		lastCtrlTime = nowTime;
		module_setBatCtrl(MAX_MODULE_NUM-1,MODULE_BAT_CTRL,flag);
	}
}

static void ReadKey(void)
{
TSysData *pSysData = pGetSysData();
//TCapRem remian;
uint8 KeySta;
static	uint8 KeyOldSta = KEY_NULL;
static uint32 dwDCIdleCount=0,dwCloseCount=0;
char Info[50];
BOOL bRc;
uint32 nowTime = GetMSecs(), elapsed;

	if (pSysData->Program.byStatus == 0x5A)
	{
		if ((uint32)(GetSec()-pSysData->Program.dwProgramTime) >= (uint32)(30*60))
			pSysData->Program.byStatus = 0;
	}

	KeySta = _key_value;
	if (IsACSupply())
		dwDCIdleCount	= 0;
	else
	{
		if(dwDCIdleCount == 0)
		{
			dwCloseCount	= 0;
			dwDCIdleCount	= nowTime;
		}
		else if((uint32)(nowTime-dwDCIdleCount) > 5*1000)
		{
//			app_Trace("dc power time %d",nowTime-dwDCIdleCount);
			if(KeySta == KEY_LEFT_RIGHT)
				dwCloseCount ++;
			else
				dwCloseCount = 0;

			if (dwCloseCount > 10)													//强制关机 立即执行
				bRc = TRUE;
			else
			{
				bRc = FALSE;
				if ((uint32)(nowTime-dwLastKeyTime) >= (uint32)(30*1000))		//无按键30s后开始停电时长检索
				{
					if ((uint32)(nowTime-dwDCIdleCount) >= (uint32)(150*1000))	//停电3min后进入关机倒计时
					{
						DF_sprintf(Info,"!!!30秒后关机!!!");
						MsgBox("提示",Info);
						for(KeySta=0;KeySta<30;KeySta++)
						{
							if(IsACSupply())
							{
								WinClose();
								break;												//电源恢复 倒计时退出
							}
							os_Sleep(1000);
							DF_sprintf(Info,"!!!%02u秒后关机!!!",30-KeySta);
							WinOnPaint();
#if(MOS_LINUX)
							_app_lcd_screen_refresh();
#endif
						}
						if (KeySta >= 30)
							bRc = TRUE;
					}
				}
			}
			if (bRc)
			{
#if(MOS_LINUX)
				SystemReset("shut down...");
				os_Sleep(200);
				while(1)
				{
				};
#endif
			}
		}
	}

	if (KeyOldSta == KeySta)
	{
		elapsed = (uint32)(nowTime-dwLastKeyTime);
		if((elapsed >= CLOSE_BACK_LIGHT_TIME))
		{
			if (dwLastKeyTime == 0)
				dwLastKeyTime = nowTime;
			if (!bCloseWin)
			{
				bCloseWin = TRUE;
				CloseAllWin();
				CloseBackLight();
			}
			else if(g_LCDAlmFlag==BIT7)
			{
				g_LCDAlmFlag = 0;
				CloseBackLight();
			}
		}
		if((KeySta == KEY_RIGHT_UP) && (elapsed >= 5000))
		{
			pSysData->lock_screen_stime = 0;
			MsgBoxAutoClose("提示","解锁屏幕", 2);
		}
		if((KeySta == KEY_LEFT_DOWN) && (elapsed >= 2000))
		{
			fresh_batPower(0);
			MsgBoxAutoClose("提示","停止电池输出!", 2);
		}
		if (KeySta == KEY_PROG)
		{
			if (pSysData->Program.byAct == 0)
			{
				if ((uint32)(nowTime-pSysData->Program.dwKeyTime) >= PROGRAM_KEY_TIME)
				{
					if (pSysData->Program.byStatus == 0x5A)
						pSysData->Program.byStatus = 0;
					else
					{
						pSysData->Program.byStatus = 0x5A;
						pSysData->Program.dwProgramTime = GetSec();
					}
					pSysData->Program.byAct = 0x5A;
				}
			}
		}
	}
	else
	{
		bFreshLCD	= TRUE;

		if(!bOpenBackLight)
			OpenBackLight();

 		if (bCloseWin)
 			bCloseWin = FALSE;

		pSysData->Program.byAct = 0;
		switch(KeySta)
		{
		case KEY_UP:
		case KEY_DOWN:
		case KEY_RIGHT:
		case KEY_LEFT:
		case KEY_ENT:
		case KEY_ESC:
			if (pSysData->lock_screen_stime)
				MsgBoxAutoClose("提示","屏幕已锁24h!", 2);
			else
				WinOnKey(KeySta);
			dwLastKeyTime = nowTime;
			//刷新电池供电时间
			fresh_batPower(1);
			//有按键重新刷新直流供电时间
			dwDCIdleCount = nowTime;
			break;
		case KEY_PROG:
			dwLastKeyTime = nowTime;
			pSysData->Program.dwKeyTime = nowTime;
			break;
		case KEY_NULL:
			break;
		default:
			dwLastKeyTime = nowTime;
			break;
		}
	}
	KeyOldSta = KeySta;
}

typedef struct{
	BOOL appLogin;	//已在系统管理器注册
	BOOL appID;		//注册桌面ID
}TLcdManager;

void checkpasstime(void)
{
	uint8 openpasstime = 0;

	if (!bOpenPass)
	{
		sys_CSGxxParaRead(0,0xE0001301,&openpasstime,1);
		if(openpasstime == 0)
			openpasstime = 3;
		if ((GetSec() - dwLastPassTime) >(uint32)(openpasstime*60))
		{
			bOpenPass = TRUE;
		}
	}
}

void checkLockScreentime(void)
{
	TSysData *pSysData = pGetSysData();

	if(pSysData == NULL)
		return;

	if (pSysData->lock_screen_stime)
	{
		if (GetSec() - pSysData->lock_screen_stime > 86400)
		{
			pSysData->lock_screen_stime = 0;
		}
	}
}

void almAlarmDaemon(void)
{//告警声音提示
	static uint8 beeSta = 0;
	static uint8 almRun=0xFF;
	uint8 status = 0;
	BOOL bAlm = IsAlmStatus();

	//先关告警灯
	if(gdwAlmFlag == 0)
	{
		if(bAlm)
		{//打开告警继电器
			gdwAlmFlag	= 1;
		}
		//关闭
		if(beeSta)
			_Beep_Ctrl(FALSE);
		return;
	}
	else if(!bAlm)
	{//关闭告警继电器
		_Beep_Ctrl(FALSE);
		gdwAlmFlag	= 0;
		beeSta = 0;
	}
	else
	{
		if(beeSta)
			beeSta = 0;
		else
			beeSta = 1;
	}
	//测试用
	if(beeSta)
		_Beep_Ctrl(TRUE);
	else
		_Beep_Ctrl(FALSE);

	if(bAlm)
		status = 1;
	if(almRun == 0xFF)
	{//启动先关告警
		Alarm_Led(FALSE);
	}
	if(almRun != status)
	{
		almRun = status;
		Alarm_Led(almRun==1);
	}
}

static void _OnTimeOut(uint32 dwTimeID)
{
	static uint8 Cnt=0;
	uint8 fresh_const = 10;//III型专变 1秒刷新,其他 2秒刷新一次

	ReadKey();
	lcd_damo();
	if((++Cnt) >= fresh_const)
	{
		almAlarmDaemon();
		Cnt	= 0;
		WinOnTimeOut();
		checkpasstime();
		checkLockScreentime();
	}
	if(bFreshLCD)
	{
		bFreshLCD	= FALSE;
#if MOS_LINUX
		_app_lcd_screen_refresh();
#else
		Lcd_RedrawAll();
#endif
	}
}

void getLcdPass(char *pass)
{
	uint8 Buf[128];
	DBC_READDATA_RESP_T *pNormal = (DBC_READDATA_RESP_T *)Buf;
	DBC_READDATA_T dbRd;
	BOOL bRc;

	bRc = TRUE;
	SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0001300);
	if(dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
	{
		if(pNormal->arrynum)
		{
			if (pNormal->dataitem.datalen == 6)
			{
				memcpy(pass,pNormal->dataitem.databuf,6);
				bRc = FALSE;
			}
		}
	}
	if (bRc)
		memset(pass,'0',6);
}

void SetLcdPass(char *Pass)
{
	uint8 byI;
	uint8 Buf[6];

	for (byI=0;byI<6;byI++)
		Buf[byI] = (uint8)(Pass[byI]);

	sys_CSGxxParaWrite(0,0xE0001300,Buf,6);
}

BOOL IsBackLight(void)
{
	return bOpenBackLight;
}

void OpenBackLight(void)
{
#if(MOS_LINUX)
	if(lcd)
	{
		if(ERR_OK == lcd->backlight_set(lcd,1))
			bOpenBackLight = TRUE;
	}
#endif
}

void CloseBackLight(void)
{
#if(MOS_LINUX)
	if(lcd) {
		if(ERR_OK == lcd->backlight_set(lcd,0))
			bOpenBackLight = FALSE;
	}
#endif
}

void SetContrast(int32 nLevel)
{
#if(MOS_LINUX)
	if (lcd)
		lcd->ctrst_set(lcd,nLevel);
#endif
}

void displayInit()
{
	InitCycleDispStatus();
#if(APP_SEL == APP_FK)
	SetDisplayFlag(1);
#else
	SetDisplayFlag(0);
#endif
}

static BOOL _Init(HPARA hArg)
{
#if MOS_LINUX
	int hal = -1;

	while (hal<0)
	{
		hal = _app_lcd_init();
		if(hal<0)
			os_Sleep(1000);
	}
	_Beep_Ctrl(FALSE);
#endif
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_OnTimeOut);
	os_SetTimer(25,100);
	OpenBackLight();
	Open_DeskTop();
	infoInit();
	displayInit();
	dwLastKeyTime = GetMSecs();
	return TRUE;
}

void TK_LCD(HPARA hArg)
{
	StdTaskEntry(_Init, 0, sizeof(TLcdManager));
}

static void _deal_keyCom(uint8 key)
{
	static uint32 eventTime = 0;
	uint32 nowTime = GetMSecs();

	if (key != _key_value)
	{
		if ((key != KEY_NULL) && ((uint32)(nowTime - eventTime) < 200))
		{
			_key_value = (key|_key_value);
		}
		else
			_key_value = key;
		eventTime = nowTime;
	}
	return;
}

static void _OnTimeOut2(uint32 dwTimeID)
{
	uint8 keyNow = KEY_NULL;
#if( MOS_LINUX )
	if(_get_app_key(&keyNow))
		_deal_keyCom(keyNow);
	else
		_key_value = KEY_NULL;
#else
	_key_value = bspGetKey();
#endif
}

static BOOL _InitKey(HPARA hArg)
{
#if MOS_LINUX
	int hal = -1;

	while (hal<0)
	{
		hal = _app_key_init();
		if(hal<0)
			os_Sleep(1000);
	}
#endif
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_OnTimeOut2);
	os_SetTimer(30,100);
	os_DisableMonitor(); //因该任务为阻塞等待按键，禁止监控，避免引发复位
	return TRUE;
}

void TK_KEY(HPARA hArg)
{
	StdTaskEntry(_InitKey, 0, sizeof(TLcdManager));
}

