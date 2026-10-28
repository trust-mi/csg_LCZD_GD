///////////////////////////////////////////////////////////////
//	文 件 名 :alarm.c
//	文件功能 :告警处理
//	作    者 :张顺
//	创建时间 :2025年02月11日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include <math.h>
#include "alarm.h"
#include "Para.h"
#include "JcFreeze.h"
#include "usrfunc.h"
#include "SdataCenter.h"
#include "almStat.h"
char *Alarm_Condition_File = FOLDER_DATA_PATH"MyAlarmCondition.dat";
static tAlarmData AlarmData;

static void SaveWorkCondition(void)
{
	uint32 dwSize;
	TFileWrite tFW;
	tWorkCondition *pWorkCondition;

	dwSize = sizeof(tWorkCondition);
	pWorkCondition = &AlarmData.WorkCondition;
	tFW.iszName = Alarm_Condition_File;
	tFW.idwOffset = 0;
	tFW.idwBufLen = dwSize;
	tFW.ipvBuf = pWorkCondition;
	if (FileWrite(&tFW))
		Trace("FileWrite:%s Fail",Alarm_Condition_File);
}

void Hook_Save_Alarm_File(void)
{
	SaveWorkCondition();
}

static void InitWorkCondition(void)
{
	BOOL bRc;
	uint32 dwSize;
	TFileInfo tFI;
	TFileRead tFR;
	tWorkCondition *pWorkCondition;

	bRc = TRUE;
	dwSize = sizeof(tWorkCondition);
	pWorkCondition = &AlarmData.WorkCondition;
	if (FileGetInfo(Alarm_Condition_File,&tFI))
	{
		if (tFI.FileLen == dwSize)
		{			
			tFR.iszName = Alarm_Condition_File;
			tFR.idwOffset = 0;
			tFR.idwBufLen = dwSize;
			tFR.ipvBuf = pWorkCondition;
			if (FileRead(&tFR) == 0)
			{
				if ((pWorkCondition->dwImagicB==IMAGIC_B) && (pWorkCondition->dwImagicE==IMAGIC_E))
					bRc = FALSE;
			}
		}
		else
			CreateFixed(Alarm_Condition_File,dwSize);
	}

	if (bRc)
	{
		memset(pWorkCondition,0,sizeof(tWorkCondition));
		pWorkCondition->dwImagicB = IMAGIC_B;
		pWorkCondition->dwImagicE = IMAGIC_E;
		Trace("Init:%s Fail",Alarm_Condition_File);
	}
}

void ResetWorkCondition(void)
{
	tWorkCondition *pWorkCondition;
	
	pWorkCondition = &AlarmData.WorkCondition;
	if (pWorkCondition)
	{
		memset(pWorkCondition,0,sizeof(tWorkCondition));
		pWorkCondition->dwImagicB = IMAGIC_B;
		pWorkCondition->dwImagicE = IMAGIC_E;
	}	
}

static void Load_Default_Alarm_Para_Lose_Vol(TMeterPara *pPara)
{
tAlaLoseVolPara *para = (tAlaLoseVolPara *)&pPara->AlaLoseVolPara;

	memset(para, 0x00, sizeof(tAlaLoseVolPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Lose_Cur(TMeterPara *pPara)
{
tAlaLoseCurPara *para = (tAlaLoseCurPara *)&pPara->AlaLoseCurPara;

	memset(para, 0x00, sizeof(tAlaLoseCurPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Break_Ph(TMeterPara *pPara)
{
tAlaBreakPhPara *para = (tAlaBreakPhPara *)&pPara->AlaBreakPhPara;

	memset(para, 0x00, sizeof(tAlaBreakPhPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Over_Vol(TMeterPara *pPara)
{
tAlaOverVolPara *para = (tAlaOverVolPara *)&pPara->AlaOverVolPara;

	memset(para, 0x00, sizeof(tAlaOverVolPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Over_Load(TMeterPara *pPara)
{
tAlaOverLoadPara *para = (tAlaOverLoadPara *)&pPara->AlaOverLoadPara;
	
	memset(para, 0x00, sizeof(tAlaOverLoadPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Over_Cap(TMeterPara *pPara)
{
tAlaOverCapPara *para = (tAlaOverCapPara *)&pPara->AlaOverCapPara;
	
	memset(para, 0x00, sizeof(tAlaOverCurPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Over_Cur(TMeterPara *pPara)
{
tAlaOverCurPara *para = (tAlaOverCurPara *)&pPara->AlaOverCurPara;

	memset(para, 0x00, sizeof(tAlaOverCurPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Reversal_Vol(TMeterPara *pPara)
{
tAlaReversalVolPara *para = (tAlaReversalVolPara *)&pPara->AlaReversalVolPara;

	memset(para, 0x00, sizeof(tAlaReversalVolPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_RePolarity_Cur(TMeterPara *pPara)
{
tAlaRePolarityCurPara *para = (tAlaRePolarityCurPara *)&pPara->AlaRePolarityCurPara;

	memset(para, 0x00, sizeof(tAlaRePolarityCurPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Over_CompensateNeg(TMeterPara *pPara)
{
tAlaOverCompensateNegPara *para = (tAlaOverCompensateNegPara *)&pPara->AlaOverCompensateNegPara;

	memset(para, 0x00, sizeof(tAlaOverCompensateNegPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Weak_CompensateNeg(TMeterPara *pPara)
{
tAlaWeakCompensateNegPara *para = (tAlaWeakCompensateNegPara *)&pPara->AlaWeakCompensateNegPara;

	memset(para, 0x00, sizeof(tAlaWeakCompensateNegPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Aberration_Vol(TMeterPara *pPara)
{
tAlaAberrationVolPara *para = (tAlaAberrationVolPara *)&pPara->AlaAberrationVolPara;

	memset(para, 0x00, sizeof(tAlaAberrationVolPara));

	para->link_DI[para->link_DI_num ++] = 0x020A0100;
	para->link_DI[para->link_DI_num ++] = 0x020A0200;
	para->link_DI[para->link_DI_num ++] = 0x020A0300;

	para->link_DI[para->link_DI_num ++] = 0x020B0100;
	para->link_DI[para->link_DI_num ++] = 0x020B0200;
	para->link_DI[para->link_DI_num ++] = 0x020B0300;

	para->link_DI[para->link_DI_num ++] = 0xE1000101;
	para->link_DI[para->link_DI_num ++] = 0xE1000102;
	para->link_DI[para->link_DI_num ++] = 0xE1000103;
	para->link_DI[para->link_DI_num ++] = 0xE1000104;
	para->link_DI[para->link_DI_num ++] = 0xE1000105;
	para->link_DI[para->link_DI_num ++] = 0xE100010D;
	para->link_DI[para->link_DI_num ++] = 0xE100010E;
	para->link_DI[para->link_DI_num ++] = 0xE100010F;
	para->link_DI[para->link_DI_num ++] = 0xE1000110;
	para->link_DI[para->link_DI_num ++] = 0xE1000111;
}

static void Load_Default_Alarm_Para_Aberration_Cur(TMeterPara *pPara)
{
tAlaAberrationCurPara *para = (tAlaAberrationCurPara *)&pPara->AlaAberrationCurPara;

	memset(para, 0x00, sizeof(tAlaAberrationCurPara));

	para->link_DI[para->link_DI_num ++] = 0x020A0100;
	para->link_DI[para->link_DI_num ++] = 0x020A0200;
	para->link_DI[para->link_DI_num ++] = 0x020A0300;

	para->link_DI[para->link_DI_num ++] = 0x020B0100;
	para->link_DI[para->link_DI_num ++] = 0x020B0200;
	para->link_DI[para->link_DI_num ++] = 0x020B0300;

	para->link_DI[para->link_DI_num ++] = 0xE1000101;
	para->link_DI[para->link_DI_num ++] = 0xE1000102;
	para->link_DI[para->link_DI_num ++] = 0xE1000103;
	para->link_DI[para->link_DI_num ++] = 0xE1000104;
	para->link_DI[para->link_DI_num ++] = 0xE1000105;
	para->link_DI[para->link_DI_num ++] = 0xE100010D;
	para->link_DI[para->link_DI_num ++] = 0xE100010E;
	para->link_DI[para->link_DI_num ++] = 0xE100010F;
	para->link_DI[para->link_DI_num ++] = 0xE1000110;
	para->link_DI[para->link_DI_num ++] = 0xE1000111;
}

static void Load_Default_Alarm_Para_Unbalance_Vol(TMeterPara *pPara)
{
tAlaUnbalanceVolPara *para = (tAlaUnbalanceVolPara *)&pPara->AlaUnbalanceVolPara;

	memset(para, 0x00, sizeof(tAlaUnbalanceVolPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Unbalance_Cur(TMeterPara *pPara)
{
tAlaUnbalanceCurPara *para = (tAlaUnbalanceCurPara *)&pPara->AlaUnbalanceCurPara;

	memset(para, 0x00, sizeof(tAlaUnbalanceCurPara));
	
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_Over_ZeroCur(TMeterPara *pPara)
{
tAlaOverZeroCurPara *para = (tAlaOverZeroCurPara *)&pPara->AlaOverZeroCurPara;
	
	memset(para, 0x00, sizeof(tAlaOverZeroCurPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;
}

static void Load_Default_Alarm_Para_TA(TMeterPara *pPara)
{
tAlaLoopTAPara *para = (tAlaLoopTAPara *)&pPara->AlaLoopTAPara;
	
	memset(para, 0x00, sizeof(tAlaLoopTAPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;

	para->Shake_active_time = 60;
	para->Shake_recover_time = 60;
}

static void Load_Default_Alarm_Para_TV(TMeterPara *pPara)
{
tAlaLoopTVPara *para = (tAlaLoopTVPara *)&pPara->AlaLoopTVPara;
	
	memset(para, 0x00, sizeof(tAlaLoopTVPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;

	para->Shake_active_time = 60;
	para->Shake_recover_time = 60;
}

static void Load_Default_Alarm_Para_Over_Pow(TMeterPara *pPara)
{
tAlaOverPowPara *para = (tAlaOverPowPara *)&pPara->AlaOverPowPara;
	
	memset(para, 0x00, sizeof(tAlaOverPowPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x0201FF00;
	para->link_DI[para->link_DI_num ++] = 0x0202FF00;
	para->link_DI[para->link_DI_num ++] = 0x0203FF00;
	para->link_DI[para->link_DI_num ++] = 0x0204FF00;
	para->link_DI[para->link_DI_num ++] = 0x0206FF00;

	para->Shake_active_time = 900;
	para->Shake_recover_time = 900;
}

static void Load_Default_Alarm_Para_Demand_Clear(TMeterPara *pPara)
{
tAlaDemandPara *para = (tAlaDemandPara *)&pPara->AlaDemandPara;
	
	memset(para, 0x00, sizeof(tAlaDemandPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
	para->link_DI[para->link_DI_num ++] = 0x01010000;
	para->link_DI[para->link_DI_num ++] = 0x01020000;
	para->link_DI[para->link_DI_num ++] = 0x01030000;
	para->link_DI[para->link_DI_num ++] = 0x01040000;
}

static void Load_Default_Alarm_Para_Over_Flick(TMeterPara *pPara)
{
tAlaFlickOverPara *para = (tAlaFlickOverPara *)&pPara->AlaFlickOverPara;

	memset(para, 0x00, sizeof(tAlaFlickOverPara));
	para->link_DI[para->link_DI_num ++] = 0x020A0100;
	para->link_DI[para->link_DI_num ++] = 0x020A0200;
	para->link_DI[para->link_DI_num ++] = 0x020A0300;

	para->link_DI[para->link_DI_num ++] = 0x020B0100;
	para->link_DI[para->link_DI_num ++] = 0x020B0200;
	para->link_DI[para->link_DI_num ++] = 0x020B0300;

	para->link_DI[para->link_DI_num ++] = 0xE1000101;
	para->link_DI[para->link_DI_num ++] = 0xE1000102;
	para->link_DI[para->link_DI_num ++] = 0xE1000103;
	para->link_DI[para->link_DI_num ++] = 0xE1000104;
	para->link_DI[para->link_DI_num ++] = 0xE1000105;
	para->link_DI[para->link_DI_num ++] = 0xE100010D;
	para->link_DI[para->link_DI_num ++] = 0xE100010E;
	para->link_DI[para->link_DI_num ++] = 0xE100010F;
	para->link_DI[para->link_DI_num ++] = 0xE1000110;
	para->link_DI[para->link_DI_num ++] = 0xE1000111;
}

void Load_Default_Alarm_Para(TMeterPara *pPara)
{
	memset(pPara->AlarmMaskWord,0x00,sizeof(pPara->AlarmMaskWord));

	Load_Default_Alarm_Para_Lose_Vol(pPara);

	Load_Default_Alarm_Para_Lose_Cur(pPara);

	Load_Default_Alarm_Para_Break_Ph(pPara);

	Load_Default_Alarm_Para_Over_Vol(pPara);

	Load_Default_Alarm_Para_Over_Load(pPara);

	Load_Default_Alarm_Para_Over_Cur(pPara);

	Load_Default_Alarm_Para_Over_Cap(pPara);

	Load_Default_Alarm_Para_Reversal_Vol(pPara);

	Load_Default_Alarm_Para_RePolarity_Cur(pPara);

	Load_Default_Alarm_Para_Over_CompensateNeg(pPara);

	Load_Default_Alarm_Para_Weak_CompensateNeg(pPara);

	Load_Default_Alarm_Para_Aberration_Vol(pPara);

	Load_Default_Alarm_Para_Aberration_Cur(pPara);

	Load_Default_Alarm_Para_Unbalance_Vol(pPara);

	Load_Default_Alarm_Para_Unbalance_Cur(pPara);

	Load_Default_Alarm_Para_Over_ZeroCur(pPara);

	Load_Default_Alarm_Para_TA(pPara);

	Load_Default_Alarm_Para_TV(pPara);

	Load_Default_Alarm_Para_Over_Pow(pPara);

	Load_Default_Alarm_Para_Demand_Clear(pPara);

	Load_Default_Alarm_Para_Over_Flick(pPara);
}

static BOOL _check_param_valid(uint8 *buf,uint8 len)
{
	uint8 i;

	for (i=0;i<len;i++)
	{
		if(buf[i]!=0xFF)
			return TRUE;
	}
	return FALSE;
}

void Sync_dbCenter_Alarm_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara = pGetPara();
uint8 Buf[512];
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;
TTime tTime;
uint8 *pBuf;
uint8 byI;
uint16 wRate;
uint16 wTmp;
uint32 dwTmp;
int32 nTmp;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE0000151) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000151);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
				memcpy(pPara->AlarmMaskWord,pNormal->dataitem.databuf,sizeof(pPara->AlarmMaskWord));
		}
	}

	if ((dwOad == 0xE080010F) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080010F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				if(_check_param_valid(&pNormal->dataitem.databuf[0],2))
				{
					wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
					pPara->AlaUnbalanceCurPara.Rate_active_limit = wTmp;
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[2],2))
				{
					wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[2])+Bcd2Bin(pNormal->dataitem.databuf[3])*100));
					pPara->AlaUnbalanceCurPara.Rate_recover_limit = wTmp;
				}
				
				if(_check_param_valid(&pNormal->dataitem.databuf[8],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[8])+Bcd2Bin(pNormal->dataitem.databuf[9])*100));
					nTmp = (int32)(wRate*pPara->AcsPara.Ib/100);
					pPara->AlaOverCurPara.I_active_limit = nTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[10],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[10])+Bcd2Bin(pNormal->dataitem.databuf[11])*100));
					nTmp = (int32)(wRate*pPara->AcsPara.RatedCap/100);
					pPara->AlaOverLoadPara.S_active_limit = nTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[12],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[12])+Bcd2Bin(pNormal->dataitem.databuf[13])*100));
					nTmp = (int32)(wRate*pPara->AcsPara.RatedCap/100);
					pPara->AlaOverLoadPara.S_recover_limit = nTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[14],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[14])+Bcd2Bin(pNormal->dataitem.databuf[15])*100));
					wTmp = (uint16)(wRate*pPara->AcsPara.Ib/10000);
					pPara->AlaOverZeroCurPara.I_active_limit = wTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[16],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[16])+Bcd2Bin(pNormal->dataitem.databuf[17])*100));
					wTmp = (uint16)(wRate*pPara->AcsPara.Ib/10000);
					pPara->AlaOverZeroCurPara.I_recover_limit = wTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[18],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[18])+Bcd2Bin(pNormal->dataitem.databuf[19])*100));
					nTmp = (int32)(wRate*pPara->AcsPara.Ib/100);
					pPara->AlaOverCurPara.I_recover_limit = nTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[20],2))
				{
					wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[20])+Bcd2Bin(pNormal->dataitem.databuf[21])*100));
					pPara->AlaUnbalanceVolPara.Rate_active_limit = wTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[22],2))
				{
					wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[22])+Bcd2Bin(pNormal->dataitem.databuf[23])*100));
					pPara->AlaUnbalanceVolPara.Rate_recover_limit = wTmp;					
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[24],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[24])+Bcd2Bin(pNormal->dataitem.databuf[25])*100));
					wTmp = (uint16)(wRate*pPara->AcsPara.Un/10000);
					pPara->AlaLoseVolPara.U_active_limit = wTmp;
					pPara->AlaLoseCurPara.U_active_limit = wTmp;
					pPara->AlaBreakPhPara.U_active_limit = wTmp;
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[26],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[26])+Bcd2Bin(pNormal->dataitem.databuf[27])*100));
					wTmp = (uint16)(wRate*pPara->AcsPara.Un/10000);
					pPara->AlaLoseVolPara.U_recover_limit = wTmp;
					pPara->AlaBreakPhPara.U_recover_limit = wTmp;
				}

				if(_check_param_valid(&pNormal->dataitem.databuf[28],2))
				{
					wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[28])+Bcd2Bin(pNormal->dataitem.databuf[29])*100));
					nTmp = (int32)(wRate*pPara->AcsPara.Ib/10000);
					pPara->AlaLoseVolPara.I_active_limit = nTmp;
					pPara->AlaLoseCurPara.I_active_limit = nTmp;
					pPara->AlaBreakPhPara.I_active_limit = nTmp;
				}
			}
		}
	}

	if ((dwOad == 0xE0800200) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800200);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->AlaAberrationVolPara.Rate_active_limit = wTmp;
			}
		}
	}

	if ((dwOad == 0xE0800201) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800201);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->AlaAberrationCurPara.Rate_active_limit = wTmp;
			}
		}
	}

	if ((dwOad == 0xE0800202) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800202);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->AlaAberrationVolPara.Rate_recover_limit = wTmp;
			}
		}
	}

	if ((dwOad == 0xE0800203) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800203);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->AlaAberrationCurPara.Rate_recover_limit = wTmp;
			}
		}
	}

	if ((dwOad == 0xE080020D) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080020D);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->AlaOverCompensateNegPara.COS_active_limit = wTmp;
				pPara->AlaWeakCompensateNegPara.COS_active_limit = wTmp;
			}
		}
	}

	if ((dwOad == 0xE080020E) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080020E);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->AlaOverCompensateNegPara.COS_recover_limit = wTmp;
				pPara->AlaWeakCompensateNegPara.COS_recover_limit = wTmp;
			}
		}
	}

	if ((dwOad == 0xE000018F) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE000018F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[0])*60);
				pPara->AlaOverVolPara.Shake_active_time = dwTmp;
				pPara->AlaOverLoadPara.Shake_active_time = dwTmp;
				pPara->AlaOverCurPara.Shake_active_time = dwTmp;
				pPara->AlaOverCompensateNegPara.Shake_active_time = dwTmp;
				pPara->AlaWeakCompensateNegPara.Shake_active_time = dwTmp;
				pPara->AlaAberrationVolPara.Shake_active_time = dwTmp;
				pPara->AlaAberrationCurPara.Shake_active_time = dwTmp;
				pPara->AlaUnbalanceVolPara.Shake_active_time = dwTmp;
				pPara->AlaUnbalanceCurPara.Shake_active_time = dwTmp;
				pPara->AlaOverZeroCurPara.Shake_active_time = dwTmp;
				pPara->AlaOverCapPara.Shake_active_time = dwTmp;
				pPara->AlaOverPowPara.Shake_active_time = dwTmp;

				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[1])*60);
				pPara->AlaOverVolPara.Shake_recover_time = dwTmp;
				pPara->AlaOverLoadPara.Shake_recover_time = dwTmp;
				pPara->AlaOverCurPara.Shake_recover_time = dwTmp;
				pPara->AlaOverCompensateNegPara.Shake_recover_time = dwTmp;
				pPara->AlaWeakCompensateNegPara.Shake_recover_time = dwTmp;
				pPara->AlaAberrationVolPara.Shake_recover_time = dwTmp;
				pPara->AlaAberrationCurPara.Shake_recover_time = dwTmp;
				pPara->AlaUnbalanceVolPara.Shake_recover_time = dwTmp;
				pPara->AlaUnbalanceCurPara.Shake_recover_time = dwTmp;
				pPara->AlaOverZeroCurPara.Shake_recover_time = dwTmp;
				pPara->AlaOverCapPara.Shake_recover_time = dwTmp;
				pPara->AlaOverPowPara.Shake_recover_time = dwTmp;

				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[2])*60);
				pPara->AlaLoseVolPara.Shake_active_time = dwTmp;
				pPara->AlaLoseCurPara.Shake_active_time = dwTmp;
				pPara->AlaBreakPhPara.Shake_active_time = dwTmp;

				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[3])*60);
				pPara->AlaLoseVolPara.Shake_recover_time = dwTmp;
				pPara->AlaLoseCurPara.Shake_recover_time = dwTmp;
				pPara->AlaBreakPhPara.Shake_recover_time = dwTmp;

				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[4])*60);
				pPara->AlaReversalVolPara.Shake_active_time = dwTmp;

				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[5])*60);
				pPara->AlaReversalVolPara.Shake_recover_time = dwTmp;

				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[6])*60);
				pPara->AlaRePolarityCurPara.Shake_active_time = dwTmp;

				dwTmp = (uint32)(Bcd2Bin(pNormal->dataitem.databuf[7])*60);
				pPara->AlaRePolarityCurPara.Shake_recover_time = dwTmp;
			}
		}
	}

	if ((dwOad == 0xE0000C6B) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000C6B);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				pPara->PowCtrlPara.byRate = pNormal->dataitem.databuf[0];
			}
		}
	}

	if ((dwOad == 0xE0000D0F) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000D0F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				pBuf = pNormal->dataitem.databuf;
				pPara->PowCtrlPara.bySeg = Bcd2Bin(pBuf[0]);
				if (pPara->PowCtrlPara.bySeg > ArraySize(pPara->PowCtrlPara.tSegPara))
					pPara->PowCtrlPara.bySeg = ArraySize(pPara->PowCtrlPara.tSegPara);
				GetTime(&tTime);
				for (byI=0;byI<pPara->PowCtrlPara.bySeg;byI++)
				{					
					tTime.Min = Bcd2Bin(pBuf[1+byI*7]);
					tTime.Hour = Bcd2Bin(pBuf[2+byI*7]);
					tTime.Sec = 0;
					tTime.wMSec = 0;
					pPara->PowCtrlPara.tSegPara[byI].dwTime = (uint32)(Time2Sec(&tTime)%86400);

					pPara->PowCtrlPara.tSegPara[byI].byType = pBuf[3+byI*7];
					pPara->PowCtrlPara.tSegPara[byI].dwPow = (uint32)(Bcd2Bin(pBuf[4+byI*7])+Bcd2Bin(pBuf[5+byI*7])*100+Bcd2Bin(pBuf[6+byI*7])*10000+Bcd2Bin(pBuf[7+byI*7])*1000000);
				}
			}
		}
	}
}

static void FreshLinkData(void)
{
tAlarmLinkData *pAlarmLinkData;
DLONG dlVal[OOP_FULL_RATES];
tDIFFSTA tDiffSta;
uint8 byI;
uint8 byPhase;
double nTmp;
uint16 U_Harm[HAMONIC_ANYSIS_NUM];
int32 I_Harm[HAMONIC_ANYSIS_NUM];
uint16 MetStat[7];
tOneXLDB XL[OOP_FULL_RATES];

	pAlarmLinkData = &AlarmData.AlarmLinkData;
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_WORDx3, (void *)pAlarmLinkData->U, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_INTx3, (void *)pAlarmLinkData->I, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_P_INTx4, (void *)pAlarmLinkData->P, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_Q_INTx4, (void *)pAlarmLinkData->Q, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_S_INTx4, (void *)pAlarmLinkData->S, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_PF_SHORTx4, (void *)pAlarmLinkData->Cos, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_I0_INTx1, (void *)&pAlarmLinkData->I[PH_N], NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_U_UNBALANCE_WORDx1, (void *)&pAlarmLinkData->U_Unbalance, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_I_UNBALANCE_WORDx1, (void *)&pAlarmLinkData->I_Unbalance, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_HARM_U_ABERRATION_WORDx3, (void *)pAlarmLinkData->U_Aberration, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_HARM_I_ABERRATION_WORDx3, (void *)pAlarmLinkData->I_Aberration, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_U_WORDx3, (void *)pAlarmLinkData->Ang_U, NULL);
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_I_WORDx3, (void *)pAlarmLinkData->Ang_I, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_UI_WORDx3, (void *)pAlarmLinkData->Ang_UI, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_ZERO_INTx1, (void *)&pAlarmLinkData->I_Zero, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_LOOP_STATUS_BYTEx3, (void *)&pAlarmLinkData->Loop_Status, NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_LONG,(void *)&pAlarmLinkData->LongFlick,NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_SHORT,(void *)&pAlarmLinkData->ShortFlick,NULL);

	Get_Data_From_JC_Dbase(JC_DBASE_DIFF_STAT_DAY_MAX, (void *)&tDiffSta, NULL);
	memcpy(pAlarmLinkData->Diff_U_Max,tDiffSta.Vol_Diff,sizeof(pAlarmLinkData->Diff_U_Max));
	pAlarmLinkData->Diff_F_Max = tDiffSta.Freq_Diff;
	pAlarmLinkData->U_Unbalance_Max = tDiffSta.U_Unbalance;
	pAlarmLinkData->Flicker_Max[0] = tDiffSta.Flicker_Long;
	pAlarmLinkData->Flicker_Max[1] = tDiffSta.Flicker_Short;
	memcpy(pAlarmLinkData->U_Aberration_Max,tDiffSta.Vol_Aber,sizeof(pAlarmLinkData->U_Aberration_Max));
	
	for (byPhase=0;byPhase<PH_NUM;byPhase++)
	{		
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_UA_Harm_WORDx41+byPhase), (void *)U_Harm, NULL);
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_IA_Harm_INTx41+byPhase), (void *)I_Harm, NULL);
		
		nTmp = 0;
		for (byI=1;byI<HAMONIC_ANYSIS_NUM;byI++)
		{
			nTmp += (double)(U_Harm[byI]*U_Harm[byI]);
		}
		pAlarmLinkData->U_Harm[byPhase] = (uint16)sqrt(nTmp);

		nTmp = 0;
		for (byI=1;byI<HAMONIC_ANYSIS_NUM;byI++)
		{
			nTmp += (double)(I_Harm[byI]*I_Harm[byI]);
		}
		pAlarmLinkData->I_Harm[byPhase] = (uint16)sqrt(nTmp);
	}

#if(MOS_MSVC)
	Trace("Diff_U_Max:[%d][%d][%d],Diff_F_Max:%u,U_Unbalance_Max:%u,U_Aberration_Max:[%u][%u][%u],U_Harm:[%u][%u][%u],I_Harm:[%u][%u][%u]",
		pAlarmLinkData->Diff_U_Max[0],
		pAlarmLinkData->Diff_U_Max[1],
		pAlarmLinkData->Diff_U_Max[2],
		pAlarmLinkData->Diff_F_Max,
		pAlarmLinkData->U_Unbalance_Max,
		pAlarmLinkData->U_Aberration_Max[0],
		pAlarmLinkData->U_Aberration_Max[1],
		pAlarmLinkData->U_Aberration_Max[2],
		pAlarmLinkData->U_Harm[0],
		pAlarmLinkData->U_Harm[1],
		pAlarmLinkData->U_Harm[2],
		pAlarmLinkData->I_Harm[0],
		pAlarmLinkData->I_Harm[1],
		pAlarmLinkData->I_Harm[2]);
#endif
	
	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void *)dlVal, NULL);
	pAlarmLinkData->Eng_Active_Pos = (uint32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void *)dlVal, NULL);
 	pAlarmLinkData->Eng_Active_Neg = (uint32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void *)dlVal, NULL);
 	pAlarmLinkData->Eng_ReActive_Comb_I = (int32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void *)dlVal, NULL);
 	pAlarmLinkData->Eng_ReActive_Comb_II = (int32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5, (void *)dlVal, NULL);
 	pAlarmLinkData->Eng_ReActive_I = (uint32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5, (void *)dlVal, NULL);
 	pAlarmLinkData->Eng_ReActive_II = (uint32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

 	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5, (void *)dlVal, NULL);
	pAlarmLinkData->Eng_ReActive_III = (uint32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

 	Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5, (void *)dlVal, NULL);
	pAlarmLinkData->Eng_ReActive_IV = (uint32)(dlVal[0]/(Eng_HFloat_Point/Eng_Normal_Point));

	Get_Data_From_JC_Dbase(JC_DBASE_DEMAND_ACTIVE_POS_T_tOneXLDBx5, (void *)XL, NULL);
	memcpy(&pAlarmLinkData->Active_Pos_XL,&XL[0],sizeof(tOneXLDB));
	Get_Data_From_JC_Dbase(JC_DBASE_DEMAND_ACTIVE_NEG_T_tOneXLDBx5, (void *)XL, NULL);
	memcpy(&pAlarmLinkData->Active_Neg_XL,&XL[0],sizeof(tOneXLDB));
	Get_Data_From_JC_Dbase(JC_DBASE_DEMAND_REACTIVE_POS_T_tOneXLDBx5, (void *)XL, NULL);
	memcpy(&pAlarmLinkData->ReActive_Comb_I_XL,&XL[0],sizeof(tOneXLDB));
	Get_Data_From_JC_Dbase(JC_DBASE_DEMAND_REACTIVE_NEG_T_tOneXLDBx5, (void *)XL, NULL);
	memcpy(&pAlarmLinkData->ReActive_Comb_II_XL,&XL[0],sizeof(tOneXLDB));	
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_METERWORD_WORDx7, (void *)MetStat, NULL);
	if (memcmp(pAlarmLinkData->MetStat,MetStat,3*sizeof(uint16)))
	{
		memcpy(pAlarmLinkData->MetStat,MetStat,3*sizeof(uint16));
		WriteNormalData(0,0x0C,0x040005FF,(uint8 *)pAlarmLinkData->MetStat,(uint16)sizeof(pAlarmLinkData->MetStat));
	}

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_SEQ_WORDx3,pAlarmLinkData->U_Seq,NULL);
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_SEQ_INTx3,pAlarmLinkData->I_Seq,NULL);
}

static void GetAlarmLinkData(uint32 dwDI,uint8 byType,uAlarmArd *pAlarmArd) 
{
	tAlarmLinkData *pAlarmLinkData;
	uint8 byI;

	pAlarmLinkData = &AlarmData.AlarmLinkData;
	switch(dwDI)
	{
	case 0x00010000:
		if (byType == ARD2)
			pAlarmArd->CsgArd_2.DD[0] = pAlarmLinkData->Eng_Active_Pos;
		else if(byType == ARD7)
			pAlarmArd->CsgArd_7.DD[0] = pAlarmLinkData->Eng_Active_Pos;
		break;
	case 0x00020000:
		if (byType == ARD2)
			pAlarmArd->CsgArd_2.DD[1] = pAlarmLinkData->Eng_Active_Neg;
		else if (byType == ARD7)
			pAlarmArd->CsgArd_7.DD[1] = pAlarmLinkData->Eng_Active_Neg;
		break;
	case 0x00030000:
		if (byType == ARD2)
			pAlarmArd->CsgArd_2.DD[2] = pAlarmLinkData->Eng_ReActive_Comb_I;
		else if (byType == ARD7)
			pAlarmArd->CsgArd_7.DD[2] = pAlarmLinkData->Eng_ReActive_Comb_I;
 		break;
	case 0x00040000:
		if (byType == ARD2)
			pAlarmArd->CsgArd_2.DD[3] = pAlarmLinkData->Eng_ReActive_Comb_II;
		else if (byType == ARD7)
			pAlarmArd->CsgArd_7.DD[3] = pAlarmLinkData->Eng_ReActive_Comb_II;
		break;
	case 0x00050000:
		break;
	case 0x00060000:
		break;
	case 0x00070000:
		break;
	case 0x00080000:
		break;
	case 0x01010000:
		if (byType == ARD7)
		{
			pAlarmArd->CsgArd_7.XL[0].tim_sec = pAlarmLinkData->Active_Pos_XL.tim_sec;
			pAlarmArd->CsgArd_7.XL[0].XL_max = pAlarmLinkData->Active_Pos_XL.XL_max;
		}
		break;
	case 0x01020000:
		if (byType == ARD7)
		{
			pAlarmArd->CsgArd_7.XL[1].tim_sec = pAlarmLinkData->Active_Neg_XL.tim_sec;
			pAlarmArd->CsgArd_7.XL[1].XL_max = pAlarmLinkData->Active_Neg_XL.XL_max;
		}
		break;
	case 0x01030000:
		if (byType == ARD7)
		{
			pAlarmArd->CsgArd_7.XL[2].tim_sec = pAlarmLinkData->ReActive_Comb_I_XL.tim_sec;
			pAlarmArd->CsgArd_7.XL[2].XL_max = pAlarmLinkData->ReActive_Comb_I_XL.XL_max;
		}
		break;
	case 0x01040000:
		if (byType == ARD7)
		{
			pAlarmArd->CsgArd_7.XL[3].tim_sec = pAlarmLinkData->ReActive_Comb_II_XL.tim_sec;
			pAlarmArd->CsgArd_7.XL[3].XL_max = pAlarmLinkData->ReActive_Comb_II_XL.XL_max;
		}
		break;
	case 0x0201FF00:
		if (byType == ARD2)
		{
			for (byI=0;byI<PH_NUM;byI++)
				pAlarmArd->CsgArd_2.YC[byI+0] = pAlarmLinkData->U[byI];
		}
		break;
	case 0x0202FF00:
		if (byType == ARD2)
		{
			for (byI=0;byI<PH_NUM;byI++)
				pAlarmArd->CsgArd_2.YC[byI+3] = pAlarmLinkData->I[byI];
		}
		break;
	case 0x0203FF00:
		if (byType == ARD2)
		{
			for (byI=0;byI<(uint8)(PH_NUM+1);byI++)
			{
				if (byI == 0)
					pAlarmArd->CsgArd_2.YC[byI+6] = pAlarmLinkData->P[PH_NUM];
				else
					pAlarmArd->CsgArd_2.YC[byI+6] = pAlarmLinkData->P[byI-1];
			}
		}
		break;
	case 0x0204FF00:
		if (byType == ARD2)
		{
			for (byI=0;byI<(uint8)(PH_NUM+1);byI++)
			{
				if (byI == 0)
					pAlarmArd->CsgArd_2.YC[byI+10] = pAlarmLinkData->Q[PH_NUM];
				else
					pAlarmArd->CsgArd_2.YC[byI+10] = pAlarmLinkData->Q[byI-1];
			}
		}
		break;
	case 0x0205FF00:
 		break;
	case 0x0206FF00:
		if (byType == ARD2)
		{
			for (byI=0;byI<(uint8)(PH_NUM+1);byI++)
			{
				if (byI == 0)
					pAlarmArd->CsgArd_2.YC[byI+14] = pAlarmLinkData->Cos[PH_NUM];
				else
					pAlarmArd->CsgArd_2.YC[byI+14] = pAlarmLinkData->Cos[byI-1];
			}
		}
 		break;
	case 0x020A0100:
	case 0x020A0200:
	case 0x020A0300:
		if (byType == ARD14)
			pAlarmArd->CsgArd_14.U[LHBYTE(dwDI)-1] = pAlarmLinkData->U_Harm[LHBYTE(dwDI)-1];
		break;		
	case 0x020B0100:
	case 0x020B0200:
	case 0x020B0300:
		if (byType == ARD14)
		{
			if (pAlarmLinkData->I_Harm[LHBYTE(dwDI)-1] < 0)
				pAlarmArd->CsgArd_14.I[LHBYTE(dwDI)-1] = (uint32)(0-pAlarmLinkData->I_Harm[LHBYTE(dwDI)-1]);
			else
				pAlarmArd->CsgArd_14.I[LHBYTE(dwDI)-1] = pAlarmLinkData->I_Harm[LHBYTE(dwDI)-1];
		}
		break;
	case 0xE1000101:
	case 0xE1000102:
	case 0xE1000103:
		if (byType == ARD14)
			pAlarmArd->CsgArd_14.U_Max[LLBYTE(dwDI)-1] = pAlarmLinkData->Diff_U_Max[LLBYTE(dwDI)-1];	
		break;
	case 0xE1000104:
		if (byType == ARD14)
			pAlarmArd->CsgArd_14.Freq_Max = pAlarmLinkData->Diff_F_Max;
		break;
	case 0xE1000105:
		if (byType == ARD14)
			pAlarmArd->CsgArd_14.Unbalance_Max = pAlarmLinkData->U_Unbalance_Max;	
		break;
	case 0xE100010D:
		if (byType == ARD14)
			pAlarmArd->CsgArd_14.ShortFlicker = (uint16)(pAlarmLinkData->Flicker_Max[1]/100);
		break;
	case 0xE100010E:
		if (byType == ARD14)
			pAlarmArd->CsgArd_14.LongFlicker = (uint16)(pAlarmLinkData->Flicker_Max[0]/100);
		break;
	case 0xE100010F:
	case 0xE1000110:
	case 0xE1000111:
		if (byType == ARD14)
			pAlarmArd->CsgArd_14.Aberration_Max[LLBYTE(dwDI)%0x0F] = pAlarmLinkData->U_Aberration_Max[LLBYTE(dwDI)%0x0F];
		break;
	default:
		break;
	}
}

//获取事件在状态字中位置
static BOOL Get_MetStat_Offset(uint32 dwDI,uint8 *pOffset,uint8 *pBit)
{
	if(((NULL==pOffset))||(NULL==pBit))
		return FALSE;
	
	switch(dwDI)
	{
	case 0xE2000003: *pOffset = 6; *pBit = 1;	break;//电压逆相序
	case 0xE2000004: *pOffset = 6; *pBit = 3;	break;//电流不平衡
	case 0xE2000005: *pOffset = 6; *pBit = 2;	break;//电压不平衡
	case 0xE2000019: *pOffset = 6; *pBit = 11;	break;//全失压
		
	case 0xE200000D: *pOffset = 3; *pBit = 6;	break;//A相潮流反向		
	case 0xE2000010: *pOffset = 3; *pBit = 4;	break;//A相电流过流
	case 0xE2000013: *pOffset = 3; *pBit = 3;	break;//A相电流失流
	case 0xE2000016: *pOffset = 3; *pBit = 0;	break;//A相电压失压
	case 0xE200001A: *pOffset = 3; *pBit = 2;	break;//A相电压过压
	case 0xE200001D: *pOffset = 3; *pBit = 7;	break;//A相电压断相
		
	case 0xE200000E: *pOffset = 4; *pBit = 6;	break;//B相潮流反向	
	case 0xE2000011: *pOffset = 4; *pBit = 4;	break;//B相电流过流
	case 0xE2000014: *pOffset = 4; *pBit = 3;	break;//B相电流失流		
	case 0xE2000017: *pOffset = 4; *pBit = 0;	break;//B相电压失压
	case 0xE200001B: *pOffset = 4; *pBit = 2;	break;//B相电压过压
	case 0xE200001E: *pOffset = 4; *pBit = 7;	break;//B相电压断相
		
	case 0xE200000F: *pOffset = 5; *pBit = 6;	break;//C相潮流反向	
	case 0xE2000012: *pOffset = 5; *pBit = 4;	break;//C相电流过流
	case 0xE2000015: *pOffset = 5; *pBit = 3;	break;//C相电流失流
	case 0xE2000018: *pOffset = 5; *pBit = 0;	break;//C相电压失压
	case 0xE200001C: *pOffset = 5; *pBit = 2;	break;//C相电压过压
	case 0xE200001F: *pOffset = 5; *pBit = 7;	break;//C相电压断相
	default:	
		return FALSE;
	}	
	return TRUE;
}

BOOL WriteNormalData(uint16 wNo,uint8 byAFN,uint32 dwDI,uint8 *pData,uint16 wLen)
{
	uint16 wI;
	DBC_WRITEDATA_T dbWr;
	DBC_WRITEDATA_RESP_T dbResp;
	BOOL bRc;

	SET_DBC_WriteData_T(&dbWr,wNo,byAFN,dwDI,wLen,pData);
	memset(&dbResp,0,sizeof(dbResp));

	bRc = FALSE;
	if (dataCenter_WriteNormalData(&dbWr,(uint8*)&dbResp,sizeof(dbResp)))
	{
		if (dbResp.arrynum)
		{
			for (wI=0;wI<dbResp.arrynum;wI++)
			{
				if (dbResp.retmsg[0].errmsg)
					break;
			}
			if (wI >= dbResp.arrynum)
				bRc = TRUE;
		}
	}
	return bRc;
}

static void Fresh_MetStat(uint32 dwDI,uint8 bySta)
{
	uint8 byOffset;
	uint8 byBit;
	uint16 *pStat;

	if ((bySta==0) || (bySta==1))
	{
		if (Get_MetStat_Offset(dwDI,&byOffset,&byBit))
		{
			pStat = AlarmData.AlarmLinkData.MetStat;
			if(!!(pStat[byOffset]&(1<<byBit)) != !!bySta)
			{
				if(bySta)
					pStat[byOffset] |= (1<<byBit);
				else
					pStat[byOffset] &= ~(1<<byBit);
				WriteNormalData(0,0x0C,0x040005FF,(uint8 *)pStat,(uint16)(sizeof(AlarmData.AlarmLinkData.MetStat)));
			}
		}
	}
}

void Get_MetStat(uint16 *pStat)
{
	if (pStat)
		memcpy(pStat,AlarmData.AlarmLinkData.MetStat,sizeof(AlarmData.AlarmLinkData.MetStat));	
}

static void WriteAlarmData(uint16 mpno,uint32 dataid,uint32 frztime,uint8 *pBuf,uint16 wlen)
{
	TMeterPara *pPara = pGetPara();
	DBC_INSERTRECORD_T dbIns;

	SET_DBC_InsertRecord_T(&dbIns,mpno,0x13,dataid,frztime,pPara->addr,wlen,pBuf);
	dataCenter_InsertRecord(&dbIns,NULL,0);	
}

static BOOL AlarmMask(uint32 dwDI)
{
	uint8 byNo;
	uint8 byOffset;
	uint8 byFlag;

	if (LLBYTE(dwDI))
	{
		byNo = (uint8)(LLBYTE(dwDI)-1);
		byOffset = (uint8)(byNo/8);
		byFlag = (uint8)(1<<byNo%8);
		if (pGetPara()->AlarmMaskWord[byOffset]&byFlag)
			return TRUE;
	}
	return FALSE;
}

void WriteAlarm(uint32 dwTime,uint32 dwDI,uint8 bySta)
{
	uint8 *pData;
	uint8 byI;
	tCsgAlarm *pAlarm;
	
	//刷新状态字
	Fresh_MetStat(dwDI,(uint8)(bySta==0x5A?1:0));
	if (AlarmMask(dwDI))
	{
		pData = (uint8 *)MemAlloc(sizeof(tCsgAlarm));
		if (pData)
		{
			pAlarm = (tCsgAlarm *)pData;
			
			if (bySta == 0x5A)
				pAlarm->Head.bySta = 1;
			else if (bySta == 0xA5)
				pAlarm->Head.bySta = 0; 
			else
				pAlarm->Head.bySta = 0xFF;
			
			pAlarm->Head.dwTime = dwTime;

			pAlarm->Head.byAlmNo = LLBYTE(dwDI);
			
			switch(dwDI)
			{
			case 0xE2000003:													//电压逆相序
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaReversalVolPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaReversalVolPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000004:													//电流不平衡
			case 0xE2000005:													//电压不平衡
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaReversalVolPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaReversalVolPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);			
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000006:													//零序电流偏大
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaReversalVolPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaReversalVolPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);			
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000007:													//A 相 TV 二次侧短路
			case 0xE2000008:													//B 相 TV 二次侧短路
			case 0xE2000009:													//C 相 TV 二次侧短路
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaLoopTVPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaLoopTVPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);			
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE200000A:													//A 相 TA 二次侧开路
			case 0xE200000B:													//B 相 TA 二次侧开路
			case 0xE200000C:													//C 相 TA 二次侧开路
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaLoopTAPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaLoopTAPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);			
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE200000D:													//A 相潮流反向
			case 0xE200000E:													//B 相潮流反向
			case 0xE200000F:													//C 相潮流反向
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaRePolarityCurPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaRePolarityCurPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);			
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000010:													//A 相电流过流
			case 0xE2000011:													//B 相电流过流
			case 0xE2000012:													//C 相电流过流
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaOverCurPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaOverCurPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);			
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000013:													//A 相电流失流
			case 0xE2000014:													//B 相电流失流
			case 0xE2000015:													//C 相电流失流
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaLoseCurPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaLoseCurPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);			
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000016:													//A 相电压失压
			case 0xE2000017:													//B 相电压失压
			case 0xE2000018:													//C 相电压失压
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaLoseVolPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaLoseVolPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE200001A:													//A 相电压过压
			case 0xE200001B:													//B 相电压过压
			case 0xE200001C:													//C 相电压过压
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaOverVolPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaOverVolPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE200001D:													//A 相电压断相
			case 0xE200001E:													//B 相电压断相
			case 0xE200001F:													//C 相电压断相
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaBreakPhPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaBreakPhPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000020:													//A 相电压畸变
			case 0xE2000021:													//B 相电压畸变
			case 0xE2000022:													//C 相电压畸变
				pAlarm->Head.byType = ARD14;
				for (byI=0;byI<pGetPara()->AlaAberrationVolPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaAberrationVolPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_14)));
				break;	
			case 0xE2000023:													//A 相电流畸变
			case 0xE2000024:													//B 相电流畸变
			case 0xE2000025:													//C 相电流畸变
				pAlarm->Head.byType = ARD14;
				for (byI=0;byI<pGetPara()->AlaAberrationCurPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaAberrationCurPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_14)));
				break;
			case 0xE2000026:													//无功过补偿
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaOverCompensateNegPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaOverCompensateNegPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000027:													//无功欠补偿
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaWeakCompensateNegPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaWeakCompensateNegPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000028:													//超功率定值
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaWeakCompensateNegPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaWeakCompensateNegPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000029:													//负荷过载
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaOverLoadPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaOverLoadPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE200002A:													//超合同容量
				pAlarm->Head.byType = ARD2;
				for (byI=0;byI<pGetPara()->AlaOverCapPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaOverCapPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_2)));
				break;
			case 0xE2000031:													//最大需量手动清零
				pAlarm->Head.byType = ARD7;
				for (byI=0;byI<pGetPara()->AlaDemandPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaDemandPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_7)));
				break;
			case 0xE2000048:													//A 相闪变越限
			case 0xE2000049:													//B 相闪变越限
			case 0xE200004A:													//C 相闪变越限
				pAlarm->Head.byType = ARD14;
				for (byI=0;byI<pGetPara()->AlaFlickOverPara.link_DI_num;byI++)
					GetAlarmLinkData(pGetPara()->AlaFlickOverPara.link_DI[byI],pAlarm->Head.byType,&pAlarm->Ard);
				WriteAlarmData(0,dwDI,dwTime,pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_14)));
				break;
			default:
				break;
			}
			MemFree(pData);
		}
	}
	else
		Trace("AlarmMask:%08X",dwDI);
}

void WriteQualityAlarm(uint64 nTime,uint32 dwDI,uint8 bySta,void *pArd)
{
	uint8 *pData;
	tCsgAlarm *pAlarm;
	TTime tTime;
	
	if (AlarmMask(dwDI))
	{
		pData = (uint8 *)MemAlloc(sizeof(tCsgAlarm));
		if (pData)
		{
			pAlarm = (tCsgAlarm *)pData;
			if (bySta == 0x5A)
				pAlarm->Head.bySta = 1;
			else if (bySta == 0xA5)
				pAlarm->Head.bySta = 0; 
			else
				pAlarm->Head.bySta = 0xFF;
			pAlarm->Head.nTimeMs = nTime;
			pAlarm->Head.byAlmNo = LLBYTE(dwDI);
			switch(dwDI)
			{
			case 0xE2000081:
			case 0xE2000082:
			case 0xE2000083:
				pAlarm->Head.byType = ARD20;
				if (pArd)
				{
					memcpy(&pAlarm->Ard.CsgArd_20,pArd,sizeof(pAlarm->Ard.CsgArd_20));
					MSec2Time(nTime,&tTime);
					WriteAlarmData(0,dwDI,Time2Sec(&tTime),pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_20)));
				}
				break;
			case 0xE2000085:
			case 0xE2000086:
			case 0xE2000087:
				pAlarm->Head.byType = ARD43;
				if (pArd)
				{
					memcpy(&pAlarm->Ard.CsgArd_43,pArd,sizeof(pAlarm->Ard.CsgArd_43));
					MSec2Time(nTime,&tTime);
					WriteAlarmData(0,dwDI,Time2Sec(&tTime),pData,(uint16)(sizeof(tAlarmHead)+sizeof(tCsgArd_43)));
				}
				break;
			default:
				break;
				
			}
			MemFree(pData);
		}
	}
	else
		Trace("AlarmMask:%08X",dwDI);
}

static void LoseVol_Proc(uint32 dwTime)
{
	tAlaLoseVolPara *pPara = &pGetPara()->AlaLoseVolPara;
	tLoseVolData *pLoseVolData;
	tAlarmLinkData *pAlarmLinkData;
	uint16 Vol;
	int32 Cur;
	uint8 byPh;
	BOOL bRc;
	
	if (pPara->U_active_limit == 0)
		pPara->U_active_limit = (uint16)(0.78f*pGetPara()->AcsPara.Un);
	
	if (pPara->U_recover_limit == 0)
		pPara->U_recover_limit = (uint16)(0.85f*pGetPara()->AcsPara.Un);
	
	if (pPara->I_active_limit == 0)
		pPara->I_active_limit = (int32)(0.005f*pGetPara()->AcsPara.Ib);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 60;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 60;

	pLoseVolData = &AlarmData.WorkCondition.LoseVolData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;

	if (pGetPara()->stdVolt == 1000)
	{
#if(MOS_MSVC)
			Trace("U:%u-%u Limit:%u-%u I:%u-%u Limit:%u",
				pAlarmLinkData->U[PH_A],pAlarmLinkData->U[PH_C],
				pPara->U_active_limit,pPara->U_recover_limit,
				pAlarmLinkData->I[PH_A],pAlarmLinkData->I[PH_C],
				pPara->I_active_limit);
#endif
		if ((pAlarmLinkData->U[PH_A]<pPara->U_active_limit) || (pAlarmLinkData->U[PH_C]<pPara->U_active_limit))
		{
			if (pAlarmLinkData->U[PH_A] > pAlarmLinkData->U[PH_C])
			{
				if (abs(pAlarmLinkData->I[PH_C]) > pPara->I_active_limit)
				{
					if (pLoseVolData->dwActiveTime[PH_C] == 0)
					{
						pLoseVolData->dwActiveTime[PH_C] = dwTime;
						almsta_energy(ALMSTAT_LOSSVAL);
					}
					else if ((uint32)(dwTime-pLoseVolData->dwActiveTime[PH_C]) > pPara->Shake_active_time)
					{
						bRc = TRUE;
						if (pLoseVolData->bySta[PH_C] == 0x5A)
							bRc = FALSE;
						if (bRc)
						{
							pLoseVolData->bySta[PH_C] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE2000016+PH_C),pLoseVolData->bySta[PH_C]);
							Trace("C相 失压 发生");
							almsta_start(ALMSTAT_LOSSVAL,PH_C,pLoseVolData->dwActiveTime[PH_C]);
							WriteEventRecord(dwTime,(uint32)(0xE2010004+PH_C),0x5A);
							if (gVars.PowerStatus == OFF)
							{
								SaveWorkCondition();
#if(MOS_LINUX)
								sync();
#endif
							}
						}
					}
				}
				else
					pLoseVolData->dwRecoverTime[PH_A] = 0;
			}
			else if (pAlarmLinkData->U[PH_A] < pAlarmLinkData->U[PH_C])
			{
				if (abs(pAlarmLinkData->I[PH_A]) > pPara->I_active_limit)
				{
					if (pLoseVolData->dwActiveTime[PH_A] == 0)
					{
						pLoseVolData->dwActiveTime[PH_A] = dwTime;
						almsta_energy(ALMSTAT_LOSSVAL);
					}
					else if ((uint32)(dwTime-pLoseVolData->dwActiveTime[PH_A]) > pPara->Shake_active_time)
					{
						bRc = TRUE;
						if (pLoseVolData->bySta[PH_A] == 0x5A)
							bRc = FALSE;
						if (bRc)
						{
							pLoseVolData->bySta[PH_A] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE2000016+PH_A),pLoseVolData->bySta[PH_A]);
							Trace("A相 失压 发生");
							almsta_start(ALMSTAT_LOSSVAL,PH_A,pLoseVolData->dwActiveTime[PH_A]);
							WriteEventRecord(dwTime,(uint32)(0xE2010004+PH_A),0x5A);

							if (gVars.PowerStatus == OFF)
							{
								SaveWorkCondition();
#if(MOS_LINUX)
								sync();
#endif
							}
						}
					}
				}
				else
					pLoseVolData->dwActiveTime[PH_C] = 0;			
			}
			else
			{
				pLoseVolData->dwActiveTime[PH_A] = 0;
				pLoseVolData->dwActiveTime[PH_C] = 0;
			}			
			pLoseVolData->dwRecoverTime[PH_A] = 0;			
			pLoseVolData->dwRecoverTime[PH_C] = 0;			
		}
		else if ((pAlarmLinkData->U[PH_A]>pPara->U_active_limit) && (pAlarmLinkData->U[PH_C]>pPara->U_active_limit))
		{
			for (byPh=0;byPh<PH_NUM;byPh++)
			{
				if (byPh == PH_B)
					continue;			
				
				if (pLoseVolData->dwRecoverTime[byPh] == 0)
					pLoseVolData->dwRecoverTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pLoseVolData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
				{
					bRc = FALSE;
					if (pLoseVolData->bySta[byPh] == 0x5A)
						bRc = TRUE;
					
					if (bRc)
					{	
						pLoseVolData->bySta[byPh] = 0xA5;
						WriteAlarm(dwTime,(uint32)(0xE2000016+byPh),pLoseVolData->bySta[byPh]);					
						
						if (byPh == PH_A)
							Trace("A相 失压 恢复");
						else if (byPh == PH_C)
							Trace("C相 失压 恢复");
						almsta_end(ALMSTAT_LOSSVAL,byPh,pLoseVolData->dwRecoverTime[byPh],0);
						WriteEventRecord(dwTime,(uint32)(0xE2010004+byPh),0xA5);
					}
				}
			}
			pLoseVolData->dwActiveTime[PH_A] = 0;
			pLoseVolData->dwActiveTime[PH_C] = 0;
		}
		else
		{
			pLoseVolData->dwRecoverTime[PH_A] = 0;
			pLoseVolData->dwRecoverTime[PH_C] = 0;
			pLoseVolData->dwActiveTime[PH_A] = 0;
			pLoseVolData->dwActiveTime[PH_C] = 0;
		}
	}
	else
	{
#if(MOS_MSVC)
		Trace("U:%u-%u-%u Limit:%u-%u I:%d-%d-%d Limit:%u",
			pAlarmLinkData->U[PH_A],pAlarmLinkData->U[PH_B],pAlarmLinkData->U[PH_C],
			pPara->U_active_limit,pPara->U_recover_limit,
			pAlarmLinkData->I[PH_A],pAlarmLinkData->I[PH_B],pAlarmLinkData->I[PH_C],
			pPara->I_active_limit);
#endif
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			Vol = pAlarmLinkData->U[byPh];
			Cur = abs(pAlarmLinkData->I[byPh]);
			if (Vol <= pPara->U_active_limit)
			{
				if (Cur > pPara->I_active_limit)
				{
					if (pLoseVolData->dwActiveTime[byPh] == 0)
					{
						pLoseVolData->dwActiveTime[byPh] = dwTime;
						almsta_energy(ALMSTAT_LOSSVAL);
					}
					else if ((uint32)(dwTime-pLoseVolData->dwActiveTime[byPh]) > pPara->Shake_active_time)
					{
						bRc = TRUE;
						if (pLoseVolData->bySta[byPh] == 0x5A)
							bRc = FALSE;
						if (bRc)
						{
							pLoseVolData->bySta[byPh] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE2000016+byPh),pLoseVolData->bySta[byPh]);
							
							if (byPh == PH_A)
								Trace("A相 失压 发生");
							else if (byPh == PH_B)
								Trace("B相 失压 发生");
							else if (byPh == PH_C)
								Trace("C相 失压 发生");
							almsta_start(ALMSTAT_LOSSVAL,byPh,pLoseVolData->dwActiveTime[byPh]);
							WriteEventRecord(dwTime,(uint32)(0xE2010004+byPh),0x5A);

							if (gVars.PowerStatus == OFF)
							{
								SaveWorkCondition();
#if(MOS_LINUX)
								sync();
#endif
							}
						}
					}
				}
				pLoseVolData->dwRecoverTime[byPh] = 0;
			}
			else if (Vol > pPara->U_recover_limit)
			{
				if (pLoseVolData->dwRecoverTime[byPh] == 0)
					pLoseVolData->dwRecoverTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pLoseVolData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
				{
					bRc = FALSE;
					if (pLoseVolData->bySta[byPh] == 0x5A)
						bRc = TRUE;
					
					if (bRc)
					{	
						pLoseVolData->bySta[byPh] = 0xA5;
						WriteAlarm(dwTime,(uint32)(0xE2000016+byPh),pLoseVolData->bySta[byPh]);						
						
						if (byPh == PH_A)
							Trace("A相 失压 恢复");
						else if (byPh == PH_B)
							Trace("B相 失压 恢复");
						else if (byPh == PH_C)
							Trace("C相 失压 恢复");
						almsta_end(ALMSTAT_LOSSVAL,byPh,pLoseVolData->dwRecoverTime[byPh],0);
						WriteEventRecord(dwTime,(uint32)(0xE2010004+byPh),0xA5);
					}
				}
				pLoseVolData->dwActiveTime[byPh] = 0;
			}
			else
			{
				pLoseVolData->dwActiveTime[byPh] = 0;
				pLoseVolData->dwRecoverTime[byPh] = 0;
			}
		}		
	}
}

static void LoseCur_Proc(uint32 dwTime)
{
	tAlaLoseCurPara *pPara = &pGetPara()->AlaLoseCurPara;
	tLoseCurData *pLoseCurData;
	tAlarmLinkData *pAlarmLinkData;
	int32 Cur;
	uint8 byPh;
	uint8 byNum;
	BOOL bRc;
	
	if (pPara->U_active_limit == 0)
		pPara->U_active_limit = (uint16)(0.78f*pGetPara()->AcsPara.Un);
	
	if (pPara->I_active_limit == 0)
		pPara->I_active_limit = (int32)(0.005f*pGetPara()->AcsPara.Ib);
	
	if (pPara->I_recover_limit == 0)
		pPara->I_recover_limit = (int32)(0.05f*pGetPara()->AcsPara.Ib);

	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 60;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 60;
	
	pLoseCurData = &AlarmData.WorkCondition.LoseCurData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
#if(MOS_MSVC)
	Trace("U:%u-%u-%u Limit:%u",pAlarmLinkData->U[0],pAlarmLinkData->U[1],pAlarmLinkData->U[2],pPara->U_active_limit);
#endif
	if ((pAlarmLinkData->U[0]>pPara->U_active_limit) || (pAlarmLinkData->U[1]>pPara->U_active_limit) || (pAlarmLinkData->U[2]>pPara->U_active_limit))
	{
#if(MOS_MSVC)
		Trace("I:%u-%u-%u Limit:%u-%u",pAlarmLinkData->I[0],pAlarmLinkData->I[1],pAlarmLinkData->I[2],pPara->I_active_limit,pPara->I_recover_limit);
#endif
		byNum = 0;
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			if (pGetPara()->stdVolt == 1000)
			{
				if (byPh == PH_B)
					continue;
			}
			Cur = abs(pAlarmLinkData->I[byPh]);
			if (Cur < pPara->I_active_limit)
				byNum ++;
		}
		
		if (byNum == 0)												//三相电流均大于临界电流
		{
			for (byPh=0;byPh<PH_NUM;byPh++)
			{
				if (pGetPara()->stdVolt == 1000)
				{
					if (byPh == PH_B)
						continue;
				}
				Cur = abs(pAlarmLinkData->I[byPh]);
				if (Cur >= pPara->I_recover_limit)					//大于等于返回电流
				{
					if (pLoseCurData->dwRecoverTime[byPh] == 0)
						pLoseCurData->dwRecoverTime[byPh] = dwTime;
					else if ((uint32)(dwTime-pLoseCurData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
					{
						bRc = FALSE;
						if (pLoseCurData->bySta[byPh] == 0x5A)
							bRc = TRUE;
						if (bRc)
						{
							pLoseCurData->bySta[byPh] = 0xA5;
							WriteAlarm(dwTime,(uint32)(0xE2000013+byPh),pLoseCurData->bySta[byPh]);								
							
							if (byPh == PH_A)
								Trace("PhA LoseCur Restore");
							else if (byPh == PH_B)
								Trace("PhB LoseCur Restore");
							else if (byPh == PH_C)
								Trace("PhC LoseCur Restore");

							almsta_end(ALMSTAT_LOSSCUR,byPh,pLoseCurData->dwRecoverTime[byPh],0);

							WriteEventRecord(dwTime,(uint32)(0xE2010007+byPh),0xA5);
						}
					}
				}
				pLoseCurData->dwActiveTime[byPh] = 0;
			}
		}
		else if (byNum < (pGetPara()->stdVolt==1000)?PH_NUM-1:PH_NUM)	//一或两相电流小于临界电流
		{
			for (byPh=0;byPh<PH_NUM;byPh++)
			{
				if (pGetPara()->stdVolt == 1000)
				{
					if (byPh == PH_B)
						continue;
				}
				Cur = abs(pAlarmLinkData->I[byPh]);
				
				if (Cur <= pPara->I_active_limit)						//小于临界电流
				{				
					if (pLoseCurData->dwActiveTime[byPh] == 0)
					{
						pLoseCurData->dwActiveTime[byPh] = dwTime;
						almsta_energy(ALMSTAT_LOSSCUR);
					}
					else if ((uint32)(dwTime-pLoseCurData->dwActiveTime[byPh]) > pPara->Shake_active_time)
					{
						bRc = TRUE;
						if (pLoseCurData->bySta[byPh] == 0x5A)
							bRc = FALSE;
						if (bRc)
						{
							pLoseCurData->bySta[byPh] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE2000013+byPh),pLoseCurData->bySta[byPh]);
							
							if (byPh == PH_A)
								Trace("PhA LoseCur Occur");
							else if (byPh == PH_B)
								Trace("PhB LoseCur Occur");
							else if (byPh == PH_C)
								Trace("PhC LoseCur Occur");
							almsta_start(ALMSTAT_LOSSCUR,byPh,pLoseCurData->dwActiveTime[byPh]);
							WriteEventRecord(dwTime,(uint32)(0xE2010007+byPh),0x5A);
						}
					}
					pLoseCurData->dwRecoverTime[byPh] = 0;
				}
				else if (Cur >= pPara->I_recover_limit)					//大于等于返回电流
				{
					if (pLoseCurData->dwRecoverTime[byPh] == 0)
						pLoseCurData->dwRecoverTime[byPh] = dwTime;
					else if ((uint32)(dwTime-pLoseCurData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
					{
						bRc = FALSE;
						if (pLoseCurData->bySta[byPh] == 0x5A)
							bRc = TRUE;
						if (bRc)
						{
							pLoseCurData->bySta[byPh] = 0xA5;
							WriteAlarm(dwTime,(uint32)(0xE2000013+byPh),pLoseCurData->bySta[byPh]);
							
							if (byPh == PH_A)
								Trace("A相 失流 恢复");
							else if (byPh == PH_B)
								Trace("B相 失流 恢复");
							else if (byPh == PH_C)
								Trace("C相 失流 恢复");
							almsta_end(ALMSTAT_LOSSCUR,byPh,pLoseCurData->dwRecoverTime[byPh],0);
							WriteEventRecord(dwTime,(uint32)(0xE2010007+byPh),0xA5);
						}
					}
					pLoseCurData->dwActiveTime[byPh] = 0;
				}
				else
				{
					pLoseCurData->dwActiveTime[byPh] = 0;
					pLoseCurData->dwRecoverTime[byPh] = 0;
				}
			}
		}
	}		
}

static void BreakPh_Proc(uint32 dwTime)
{
	tAlaBreakPhPara *pPara = &pGetPara()->AlaBreakPhPara;
	tBreakPhData *pBreakPhData;
	tAlarmLinkData *pAlarmLinkData;
	uint8 byPh;
	uint16 Vol;
	int32 Cur;
	BOOL bRc;
	
	if (pPara->U_active_limit == 0)
		pPara->U_active_limit = (uint16)(0.78f*pGetPara()->AcsPara.Un);
	
	if (pPara->U_recover_limit == 0)
		pPara->U_recover_limit = (uint16)(0.85f*pGetPara()->AcsPara.Un);

	if (pPara->I_active_limit == 0)
		pPara->I_active_limit = (int32)(0.005f*pGetPara()->AcsPara.Ib);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 300;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 300;
	
	pBreakPhData = &AlarmData.WorkCondition.BreakPhData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	
	if (pGetPara()->stdVolt == 1000)
	{
#if(MOS_MSVC)
		if ((dwTime%5) == 0)
			Trace("U:%u-%u Limit:%u-%u I:%u-%u Limit:%u",
			pAlarmLinkData->U[PH_A],pAlarmLinkData->U[PH_C],pPara->U_active_limit,pPara->U_recover_limit,
			pAlarmLinkData->I[PH_A],pAlarmLinkData->I[PH_C],pPara->I_active_limit);
#endif
		if ((pAlarmLinkData->U[PH_A]<pPara->U_active_limit) || (pAlarmLinkData->U[PH_C]<pPara->U_active_limit))
		{
			if (pAlarmLinkData->U[PH_A] > pAlarmLinkData->U[PH_C])
			{
				if (abs(pAlarmLinkData->I[PH_C]) < pPara->I_active_limit)
				{
					if (pBreakPhData->dwActiveTime[PH_C] == 0)
					{
						pBreakPhData->dwActiveTime[PH_C] = dwTime;
						almsta_energy(ALMSTAT_LOSSPH);
					}
					else if ((uint32)(dwTime-pBreakPhData->dwActiveTime[PH_C]) > pPara->Shake_active_time)
					{
						bRc = TRUE;
						if (pBreakPhData->bySta[PH_C] == 0x5A)
							bRc = FALSE;
						if (bRc)
						{							
							pBreakPhData->bySta[PH_C] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE200001D+PH_C),pBreakPhData->bySta[PH_C]);
							Trace("C相 断相 发生");
							WriteEventRecord(dwTime,(uint32)(0xE201000B+PH_C),0x5A);
							almsta_start(ALMSTAT_LOSSPH,PH_C,pBreakPhData->dwActiveTime[PH_C]);
							if (gVars.PowerStatus == OFF)
							{
								SaveWorkCondition();
#if(MOS_LINUX)
								sync();
#endif
							}
						}
					}
				}
				else
					pBreakPhData->dwActiveTime[PH_C] = 0;
			}
			else if (pAlarmLinkData->U[PH_A] < pAlarmLinkData->U[PH_C])
			{
				if (abs(pAlarmLinkData->I[PH_A]) < pPara->I_active_limit)
				{
					if (pBreakPhData->dwActiveTime[PH_A] == 0)
					{
						pBreakPhData->dwActiveTime[PH_A] = dwTime;
						almsta_energy(ALMSTAT_LOSSPH);
					}
					else if ((uint32)(dwTime-pBreakPhData->dwActiveTime[PH_A]) > pPara->Shake_active_time)
					{
						bRc = TRUE;
						if (pBreakPhData->bySta[PH_A] == 0x5A)
							bRc = FALSE;
						if (bRc)
						{
							pBreakPhData->bySta[PH_A] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE200001D+PH_A),pBreakPhData->bySta[PH_A]);
							Trace("A相 断相 发生");
							WriteEventRecord(dwTime,(uint32)(0xE201000B+PH_A),0x5A);
							almsta_start(ALMSTAT_LOSSPH,PH_A,pBreakPhData->dwActiveTime[PH_A]);
							if (gVars.PowerStatus == OFF)
							{
								SaveWorkCondition();
#if(MOS_LINUX)
								sync();
#endif
							}
						}
					}
				}
				else
					pBreakPhData->dwActiveTime[PH_A] = 0;
			}
			else
			{
				pBreakPhData->dwActiveTime[PH_A] = 0;
				pBreakPhData->dwActiveTime[PH_C] = 0;
			}
			pBreakPhData->dwRecoverTime[PH_A] = 0;
			pBreakPhData->dwRecoverTime[PH_C] = 0;
		}
		else if ((pAlarmLinkData->U[PH_A]>pPara->U_recover_limit) && (pAlarmLinkData->U[PH_C]>pPara->U_recover_limit))
		{
			for (byPh=0;byPh<PH_NUM;byPh++)
			{
				if (byPh == PH_B)
					continue;
				if (pBreakPhData->dwRecoverTime[byPh] == 0)
					pBreakPhData->dwRecoverTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pBreakPhData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
				{
					bRc = FALSE;
					if (pBreakPhData->bySta[byPh] == 0x5A)
						bRc = TRUE;
					if (bRc)
					{
						pBreakPhData->bySta[byPh] = 0xA5;
						WriteAlarm(dwTime,(uint32)(0xE200001D+byPh),pBreakPhData->bySta[byPh]);							
						
						if (byPh == PH_A)
							Trace("A相 断相 恢复");
						else if (byPh == PH_C)
							Trace("C相 断相 恢复");
						almsta_end(ALMSTAT_LOSSPH,byPh,pBreakPhData->dwRecoverTime[byPh],0);
						
						WriteEventRecord(dwTime,(uint32)(0xE201000B+byPh),0xA5);
					}
				}
			}
			pBreakPhData->dwActiveTime[PH_A] = 0;
			pBreakPhData->dwActiveTime[PH_C] = 0;
		}
		else
		{
			pBreakPhData->dwActiveTime[PH_A] = 0;
			pBreakPhData->dwActiveTime[PH_C] = 0;

			pBreakPhData->dwRecoverTime[PH_A] = 0;
			pBreakPhData->dwRecoverTime[PH_C] = 0;
		}
	}
	else
	{
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			Vol = pAlarmLinkData->U[byPh];
			Cur = abs(pAlarmLinkData->I[byPh]);
			
			if (Vol < pPara->U_active_limit)
			{
				if (Cur < pPara->I_active_limit)
				{
					if (pBreakPhData->dwActiveTime[byPh] == 0)
					{
						pBreakPhData->dwActiveTime[byPh] = dwTime;
						almsta_energy(ALMSTAT_LOSSPH);
					}
					else if ((uint32)(dwTime-pBreakPhData->dwActiveTime[byPh]) > pPara->Shake_active_time)
					{
						bRc = TRUE;
						if (pBreakPhData->bySta[byPh] == 0x5A)
							bRc = FALSE;
						if (bRc)
						{
							pBreakPhData->bySta[byPh] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE200001D+byPh),pBreakPhData->bySta[byPh]);							
							
							if (byPh == PH_A)
								Trace("A相 断相 发生");
							else if (byPh == PH_B)
								Trace("B相 断相 发生");
							else if (byPh == PH_C)
								Trace("C相 断相 发生");
							almsta_start(ALMSTAT_LOSSPH,byPh,pBreakPhData->dwActiveTime[byPh]);	
							WriteEventRecord(dwTime,(uint32)(0xE201000B+byPh),0x5A);
							if (gVars.PowerStatus == OFF)
							{
								SaveWorkCondition();
#if(MOS_LINUX)
								sync();
#endif
							}
						}
					}
				}
				pBreakPhData->dwRecoverTime[byPh] = 0;
			}
			else if (Vol >= pPara->U_recover_limit)
			{
				if (pBreakPhData->dwRecoverTime[byPh] == 0)
					pBreakPhData->dwRecoverTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pBreakPhData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
				{
					bRc = FALSE;
					if (pBreakPhData->bySta[byPh] == 0x5A)
						bRc = TRUE;
					if (bRc)
					{
						pBreakPhData->bySta[byPh] = 0xA5;
						WriteAlarm(dwTime,(uint32)(0xE200001D+byPh),pBreakPhData->bySta[byPh]);						
						
						if (byPh == PH_A)
							Trace("A相 断相 恢复");
						else if (byPh == PH_B)
							Trace("B相 断相 恢复");
						else if (byPh == PH_C)
							Trace("C相 断相 恢复");
						almsta_end(ALMSTAT_LOSSPH,byPh,pBreakPhData->dwRecoverTime[byPh],0);
						
						WriteEventRecord(dwTime,(uint32)(0xE201000B+byPh),0xA5);
					}
				}
				pBreakPhData->dwActiveTime[byPh] = 0;
			}
			else
			{
				pBreakPhData->dwActiveTime[byPh] = 0;
				pBreakPhData->dwRecoverTime[byPh] = 0;
			}
		}
		
	}	
}

static void OverVol_Proc(uint32 dwTime)
{
	tAlaOverVolPara *pPara = &pGetPara()->AlaOverVolPara;
	tOverVolData *pOverVolData;
	tAlarmLinkData *pAlarmLinkData;
	uint16 Vol;
	uint8 byPh;
	BOOL bRc;
	
	if (pPara->U_active_limit == 0)
		pPara->U_active_limit = (uint16)(1.20f*pGetPara()->AcsPara.Un);
	
	if (pPara->U_recover_limit == 0)
		pPara->U_recover_limit = (uint16)(1.05f*pGetPara()->AcsPara.Un);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;
	
	pOverVolData = &AlarmData.WorkCondition.OverVolData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}

		Vol = pAlarmLinkData->U[byPh];		
		if (Vol > pPara->U_active_limit)
		{
			if (pOverVolData->dwActiveTime[byPh] == 0)
				pOverVolData->dwActiveTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pOverVolData->dwActiveTime[byPh]) > pPara->Shake_active_time)
			{
				bRc = TRUE;
				if (pOverVolData->bySta[byPh] == 0x5A)
					bRc = FALSE;
				else
					bRc = TRUE;
				if (bRc)
				{
					pOverVolData->bySta[byPh] = 0x5A;
					WriteAlarm(dwTime,(uint32)(0xE200001A+byPh),pOverVolData->bySta[byPh]);
					
					if (byPh == PH_A)
						Trace("A相 过压 发生");
					else if (byPh == PH_B)
						Trace("B相 过压 发生");
					else if (byPh == PH_C)
						Trace("C相 过压 发生");
				}
			}
			pOverVolData->dwRecoverTime[byPh] = 0;
		}
		else if (Vol < pPara->U_recover_limit)
		{
			if (pOverVolData->dwRecoverTime[byPh] == 0)
				pOverVolData->dwRecoverTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pOverVolData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
			{
				if (pOverVolData->bySta[byPh] == 0x5A)
					bRc = TRUE;
				else
					bRc = FALSE;
				if (bRc)
				{
					pOverVolData->bySta[byPh] = 0xA5;
					WriteAlarm(dwTime,(uint32)(0xE200001A+byPh),pOverVolData->bySta[byPh]);
					
					if (byPh == PH_A)
						Trace("A相 过压 恢复");
					else if (byPh == PH_B)
						Trace("B相 过压 恢复");
					else if (byPh == PH_C)
						Trace("C相 过压 恢复");
				}
			}
			pOverVolData->dwActiveTime[byPh] = 0;
		}
		else
		{
			pOverVolData->dwActiveTime[byPh] = 0;
			pOverVolData->dwRecoverTime[byPh] = 0;
		}
	}
}

static void OverLoad_Proc(uint32 dwTime)
{
	tAlaOverLoadPara *pPara = &pGetPara()->AlaOverLoadPara;
	tOverLoadData *pOverLoadData;
	tAlarmLinkData *pAlarmLinkData;
	BOOL bRc;

	if(pGetPara()->AcsPara.RatedCap == 0)
		return;
	
	if (pPara->S_active_limit == 0)
		pPara->S_active_limit = (int32)(1.20f*pGetPara()->AcsPara.RatedCap);
	
	if (pPara->S_recover_limit == 0)
		pPara->S_recover_limit = (int32)(0.95f*pGetPara()->AcsPara.RatedCap);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;

	pOverLoadData = &AlarmData.WorkCondition.OverLoadData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
#if(MOS_MSVC)
	Trace("S:%d S_Limit:%d-%d",pAlarmLinkData->S[PH_NUM],pPara->S_active_limit,pPara->S_recover_limit);
#endif
	if (pAlarmLinkData->S[PH_NUM] > pPara->S_active_limit)
	{
		if (pOverLoadData->dwActiveTime == 0)
			pOverLoadData->dwActiveTime = dwTime;
		else if ((uint32)(dwTime-pOverLoadData->dwActiveTime) > pPara->Shake_active_time)
		{
			if (pOverLoadData->bySta == 0x5A)
				bRc = FALSE;
			else
				bRc = TRUE;
			if (bRc)
			{
				pOverLoadData->bySta = 0x5A;
				WriteAlarm(dwTime,0xE2000029,pOverLoadData->bySta);
				
				Trace("负荷过载 发生");
			}
		}
		pOverLoadData->dwRecoverTime = 0;
	}
	else if (pAlarmLinkData->S[PH_NUM] < pPara->S_recover_limit)
	{
		if (pOverLoadData->dwRecoverTime == 0)
			pOverLoadData->dwRecoverTime = dwTime;
		else if ((uint32)(dwTime-pOverLoadData->dwRecoverTime) > pPara->Shake_recover_time)
		{
			if (pOverLoadData->bySta == 0x5A)
				bRc = TRUE;
			else
				bRc = FALSE;
			if (bRc)
			{
				pOverLoadData->bySta = 0xA5;
				WriteAlarm(dwTime,0xE2000029,pOverLoadData->bySta);
				
				Trace("负荷过载 恢复");
			}
		}
		pOverLoadData->dwActiveTime = 0;
	}
	else
	{
		pOverLoadData->dwActiveTime = 0;
		pOverLoadData->dwRecoverTime = 0;
	}
}

static void OverCap_Proc(uint32 dwTime)
{
	tAlaOverCapPara *pPara = &pGetPara()->AlaOverCapPara;
	tOverCapData *pOverCapData;
	tAlarmLinkData *pAlarmLinkData;
	BOOL bRc;
	
	if(pGetPara()->AcsPara.DeclareCap == 0)
		return;

	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;

	pOverCapData = &AlarmData.WorkCondition.OverCapData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
#if(MOS_MSVC)
	Trace("S:%d S_Limit:%u",pAlarmLinkData->S[PH_NUM],pGetPara()->AcsPara.DeclareCap);
#endif
	if ((uint32)abs(pAlarmLinkData->S[PH_NUM]) > pGetPara()->AcsPara.DeclareCap)
	{
		if (pOverCapData->dwActiveTime == 0)
			pOverCapData->dwActiveTime = dwTime;
		else if ((uint32)(dwTime-pOverCapData->dwActiveTime) > pPara->Shake_active_time)
		{
			if (pOverCapData->bySta == 0x5A)
				bRc = FALSE;
			else
				bRc = TRUE;
			if (bRc)
			{
				pOverCapData->bySta = 0x5A;
				WriteAlarm(dwTime,0xE200002A,pOverCapData->bySta);
				
				Trace("超合同容量 发生");
			}
		}
		pOverCapData->dwRecoverTime = 0;
	}
	else if ((uint32)abs(pAlarmLinkData->S[PH_NUM]) < pGetPara()->AcsPara.DeclareCap)
	{
		if (pOverCapData->dwRecoverTime == 0)
			pOverCapData->dwRecoverTime = dwTime;
		else if ((uint32)(dwTime-pOverCapData->dwRecoverTime) > pPara->Shake_recover_time)
		{
			if (pOverCapData->bySta == 0x5A)
				bRc = TRUE;
			else
				bRc = FALSE;
			if (bRc)
			{
				pOverCapData->bySta = 0xA5;
				WriteAlarm(dwTime,0xE200002A,pOverCapData->bySta);
				
				Trace("超合同容量 恢复");
			}
		}
		pOverCapData->dwActiveTime = 0;
	}
	else
	{
		pOverCapData->dwActiveTime = 0;
		pOverCapData->dwRecoverTime = 0;
	}
}

static void OverCur_Proc(uint32 dwTime)
{
	tAlaOverCurPara *pPara = &pGetPara()->AlaOverCurPara;
	tOverCurData *pOverCurData;
	tAlarmLinkData *pAlarmLinkData;
	int32 Cur;
	uint8 byPh;
	BOOL bRc;

	if (pPara->I_active_limit == 0)
		pPara->I_active_limit = (int32)(1.3f*pGetPara()->AcsPara.Ib);
	
	if (pPara->I_recover_limit == 0)
		pPara->I_recover_limit = (int32)(1.0f*pGetPara()->AcsPara.Ib);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;

	pOverCurData = &AlarmData.WorkCondition.OverCurData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}

		Cur = abs(pAlarmLinkData->I[byPh]);
#if(MOS_MSVC)
		if ((dwTime%5) == 1)
		{
			if (byPh == 0)
				Trace("A相 电流 :%d limit:%d-%d",Cur,pPara->I_active_limit,pPara->I_recover_limit);
			else if (byPh == 1)
				Trace("B相 电流 :%d limit:%d-%d",Cur,pPara->I_active_limit,pPara->I_recover_limit);
			else if (byPh == 2)
				Trace("C相 电流 :%d limit:%d-%d",Cur,pPara->I_active_limit,pPara->I_recover_limit);			
		}		
#endif
		if (Cur > pPara->I_active_limit)
		{
			if (pOverCurData->dwActiveTime[byPh] == 0)
				pOverCurData->dwActiveTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pOverCurData->dwActiveTime[byPh]) > pPara->Shake_active_time)
			{
				bRc = TRUE;
				if (pOverCurData->bySta[byPh] == 0x5A)
					bRc = FALSE;
				else
					bRc = TRUE;
				if (bRc)
				{
					pOverCurData->bySta[byPh] = 0x5A;
					WriteAlarm(dwTime,(uint32)(0xE2000010+byPh),pOverCurData->bySta[byPh]);
					
					if (byPh == PH_A)
						Trace("A相 过流 发生");
					else if (byPh == PH_B)
						Trace("B相 过流 发生");
					else if (byPh == PH_C)
						Trace("C相 过流 发生");
				}
			}
			pOverCurData->dwRecoverTime[byPh] = 0;
		}
		else if (Cur < pPara->I_recover_limit)
		{
			if (pOverCurData->dwRecoverTime[byPh] == 0)
				pOverCurData->dwRecoverTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pOverCurData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
			{
				if (pOverCurData->bySta[byPh] == 0x5A)
					bRc = TRUE;
				else
					bRc = FALSE;
				if (bRc)
				{
					pOverCurData->bySta[byPh] = 0xA5;
					WriteAlarm(dwTime,(uint32)(0xE2000010+byPh),pOverCurData->bySta[byPh]);
					
					if (byPh == PH_A)
						Trace("A相 过流 恢复");
					else if (byPh == PH_B)
						Trace("B相 过流 恢复");
					else if (byPh == PH_C)
						Trace("C相 过流 恢复");
				}
			}
			pOverCurData->dwActiveTime[byPh] = 0;
		}
		else
		{
			pOverCurData->dwActiveTime[byPh] = 0;
			pOverCurData->dwRecoverTime[byPh] = 0;
		}
	}
}

static uint16 Calc_Ang(uint16 Ang1, uint16 Ang2)
{
	while(Ang1 < Ang2)
	{
		Ang1 += (uint16)(360*Base_Ang_Point);
	}
	return (uint16)(Ang1-Ang2);
}

static void ReversalVol_Proc(uint32 dwTime)
{
	tAlaReversalVolPara *pPara = &pGetPara()->AlaReversalVolPara;
	tReversalVolData *pReversalVolData;
	tAlarmLinkData *pAlarmLinkData;
	uint16 Ang_AB;
	uint16 Ang_CA;
	BOOL bRc;
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 300;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 300;
	
	pReversalVolData = &AlarmData.WorkCondition.ReversalVolData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	
	Ang_AB = Calc_Ang(pAlarmLinkData->Ang_U[PH_B],pAlarmLinkData->Ang_U[PH_A]);
	Ang_CA = Calc_Ang(pAlarmLinkData->Ang_U[PH_C],pAlarmLinkData->Ang_U[PH_A]);

#if(MOS_MSVC)
	Trace("[%u][%u][%u] Ang_AB:%u Limit:[%u-%u] Ang_CA:%u Limit:[%u-%u]",
		pAlarmLinkData->Ang_U[PH_A],
		pAlarmLinkData->Ang_U[PH_B],
		pAlarmLinkData->Ang_U[PH_C],
		Ang_AB,
		(uint16)((120-45)*Base_Ang_Point),
		(uint16)((120+45)*Base_Ang_Point),
		Ang_CA,
		(uint16)((240-45)*Base_Ang_Point),
		(uint16)((240+45)*Base_Ang_Point));
#endif

	if (pGetPara()->stdVolt == 1000)
	{
		if ((Ang_CA<(uint16)((300-18)*Base_Ang_Point)) || (Ang_CA>(uint16)((300+18)*Base_Ang_Point)))
			bRc = TRUE;
		else
			bRc = FALSE;
	}
	else
	{
		if ((Ang_AB<(uint16)((120-45)*Base_Ang_Point)) || (Ang_AB>(uint16)((120+45)*Base_Ang_Point)))
			bRc = TRUE;
		else if ((Ang_CA<(uint16)((240-45)*Base_Ang_Point)) || (Ang_CA>(uint16)((240+45)*Base_Ang_Point)))
			bRc = TRUE;
		else
			bRc = FALSE;
	}
	
	if (bRc)
	{
		if (pReversalVolData->dwActiveTime == 0)
			pReversalVolData->dwActiveTime = dwTime;
		else if ((uint32)(dwTime-pReversalVolData->dwActiveTime) > pPara->Shake_active_time)
		{
			if (pReversalVolData->bySta != 0x5A)
			{
				pReversalVolData->bySta = 0x5A;
				WriteAlarm(dwTime,0xE2000003,pReversalVolData->bySta);
				Trace("电压逆向序 发生");
			}
		}
		pReversalVolData->dwRecoverTime = 0;
	}
	else
	{
		if (pReversalVolData->dwRecoverTime == 0)
			pReversalVolData->dwRecoverTime = dwTime;
		else if ((uint32)(dwTime-pReversalVolData->dwRecoverTime) > pPara->Shake_recover_time)
		{
			if (pReversalVolData->bySta == 0x5A)
			{
				pReversalVolData->bySta = 0xA5;
				WriteAlarm(dwTime,0xE2000003,pReversalVolData->bySta);
				Trace("电压逆向序 恢复");
			}
		}
		pReversalVolData->dwActiveTime = 0;
	}
}

static void RePolarityCur_Proc(uint32 dwTime)
{
	tAlaRePolarityCurPara *pPara = &pGetPara()->AlaRePolarityCurPara;
	tRePolarityCurData *pRePolarityCurData;
	tAlarmLinkData *pAlarmLinkData;
	uint8 byPh;
	BOOL bRc;
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 300;

	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 300;
	
	pRePolarityCurData = &AlarmData.WorkCondition.RePolarityCurData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
			else if (abs(pAlarmLinkData->I[byPh]) > (int32)(0.05f*pGetPara()->AcsPara.Ib))
			{
				if ((pAlarmLinkData->Ang_UI[byPh]>(uint16)((byPh==PH_A?120:60)*Base_Ang_Point)) && (pAlarmLinkData->Ang_UI[byPh]<(uint16)((byPh==PH_A?300:240)*Base_Ang_Point)))
				{
					if (pRePolarityCurData->dwActiveTime[byPh] == 0)
						pRePolarityCurData->dwActiveTime[byPh] = dwTime;
					else if ((uint32)(dwTime-pRePolarityCurData->dwActiveTime[byPh]) > pPara->Shake_active_time)
					{
						if (pRePolarityCurData->bySta[byPh] == 0x5A)
							bRc = FALSE;
						else
							bRc = TRUE;
						
						if (bRc)
						{
							pRePolarityCurData->bySta[byPh] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE200000D+byPh),pRePolarityCurData->bySta[byPh]);
							
							if (byPh == PH_A)
								Trace("A相 潮流反向 发生");
							else if (byPh == PH_B)
								Trace("B相 潮流反向 发生");
							else if (byPh == PH_C)
								Trace("C相 潮流反向 发生");
						}
					}
					pRePolarityCurData->dwRecoverTime[byPh] = 0;
				}
				else
				{
					if (pRePolarityCurData->dwRecoverTime[byPh] == 0)
						pRePolarityCurData->dwRecoverTime[byPh] = dwTime;
					else if ((uint32)(dwTime-pRePolarityCurData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
					{
						if (pRePolarityCurData->bySta[byPh] == 0x5A)
							bRc = TRUE;
						else
							bRc = FALSE;
						
						if (bRc)
						{
							pRePolarityCurData->bySta[byPh] = 0xA5;
							WriteAlarm(dwTime,(uint32)(0xE200000D+byPh),pRePolarityCurData->bySta[byPh]);
							
							if (byPh == PH_A)
								Trace("A相 潮流反向 恢复");
							else if (byPh == PH_B)
								Trace("B相 潮流反向 恢复");
							else if (byPh == PH_C)
								Trace("C相 潮流反向 恢复");
						}
					}
					pRePolarityCurData->dwActiveTime[byPh] = 0;					
				}
			}
			else
			{
				pRePolarityCurData->dwActiveTime[byPh] = 0;
				pRePolarityCurData->dwRecoverTime[byPh] = 0;
			}
		}
		else
		{
			if (abs(pAlarmLinkData->I[byPh]) > (int32)(0.05f*pGetPara()->AcsPara.Ib))
			{
#if(MOS_MSVC)
				if (byPh == 0)
					Trace("A相夹角:%u Limit:%u-%u",pAlarmLinkData->Ang_UI[byPh],(uint16)(90*Base_Ang_Point),(uint16)(270*Base_Ang_Point));
				else if (byPh == 1)
					Trace("B相夹角:%u Limit:%u-%u",pAlarmLinkData->Ang_UI[byPh],(uint16)(90*Base_Ang_Point),(uint16)(270*Base_Ang_Point));
				else if (byPh == 2)
					Trace("C相夹角:%u Limit:%u-%u",pAlarmLinkData->Ang_UI[byPh],(uint16)(90*Base_Ang_Point),(uint16)(270*Base_Ang_Point));
#endif
				if ((pAlarmLinkData->Ang_UI[byPh]>(uint16)(90*Base_Ang_Point)) && (pAlarmLinkData->Ang_UI[byPh]<(uint16)(270*Base_Ang_Point)))
				{
					if (pRePolarityCurData->dwActiveTime[byPh] == 0)
						pRePolarityCurData->dwActiveTime[byPh] = dwTime;
					else if ((uint32)(dwTime-pRePolarityCurData->dwActiveTime[byPh]) > pPara->Shake_active_time)
					{
						if (pRePolarityCurData->bySta[byPh] == 0x5A)
							bRc = FALSE;
						else
							bRc = TRUE;
						
						if (bRc)
						{
							pRePolarityCurData->bySta[byPh] = 0x5A;
							WriteAlarm(dwTime,(uint32)(0xE200000D+byPh),pRePolarityCurData->bySta[byPh]);
							
							if (byPh == PH_A)
								Trace("A相 潮流反向 发生");
							else if (byPh == PH_B)
								Trace("B相 潮流反向 发生");
							else if (byPh == PH_C)
								Trace("C相 潮流反向 发生");
						}
					}
					pRePolarityCurData->dwRecoverTime[byPh] = 0;
				}
				else
				{
					if (pRePolarityCurData->dwRecoverTime[byPh] == 0)
						pRePolarityCurData->dwRecoverTime[byPh] = dwTime;
					else if ((uint32)(dwTime-pRePolarityCurData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
					{
						if (pRePolarityCurData->bySta[byPh] == 0x5A)
							bRc = TRUE;
						else
							bRc = FALSE;
						
						if (bRc)
						{
							pRePolarityCurData->bySta[byPh] = 0xA5;
							WriteAlarm(dwTime,(uint32)(0xE200000D+byPh),pRePolarityCurData->bySta[byPh]);
							
							if (byPh == PH_A)
								Trace("A相 潮流反向 恢复");
							else if (byPh == PH_B)
								Trace("B相 潮流反向 恢复");
							else if (byPh == PH_C)
								Trace("C相 潮流反向 恢复");
						}
					}
					pRePolarityCurData->dwActiveTime[byPh] = 0;					
				}
			}
			else
			{
				pRePolarityCurData->dwActiveTime[byPh] = 0;
				pRePolarityCurData->dwRecoverTime[byPh] = 0;
			}			
		}
	}
}

static void OverCompensateNeg_Proc(uint32 dwTime)
{
	tAlaOverCompensateNegPara *pPara = &pGetPara()->AlaOverCompensateNegPara;
	tOverCompensateNegData *pOverCompensateNegData;
	tAlarmLinkData *pAlarmLinkData;
	uint8 byPh;
	uint8 byCnt;
	uint32 Avg;
	BOOL bRc;
	
	if (pPara->COS_active_limit == 0)
		pPara->COS_active_limit = (uint16)(0.8f*1000);

	if (pPara->COS_recover_limit == 0)
		pPara->COS_recover_limit = (uint16)(0.9f*1000);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;

	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;
	
	pOverCompensateNegData = &AlarmData.WorkCondition.OverCompensateNegData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	Avg = 0;
	byCnt = 0;
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}
		Avg += (uint32)abs(pAlarmLinkData->I[byPh]);
		byCnt += 1;
	}
	Avg /= byCnt;
	
	if (Avg > (uint32)(0.2f*pGetPara()->AcsPara.Ib))
	{
		if ((uint16)abs(pAlarmLinkData->Cos[PH_NUM]) < pPara->COS_active_limit)
		{
			if (pAlarmLinkData->Q[PH_NUM] < 0)
			{
				if (pOverCompensateNegData->dwActiveTime == 0)
					pOverCompensateNegData->dwActiveTime = dwTime;
				else if ((uint32)(dwTime-pOverCompensateNegData->dwActiveTime) > pPara->Shake_active_time)
				{
					if (pOverCompensateNegData->bySta == 0x5A)
						bRc = FALSE;
					else
						bRc = TRUE;
					
					if (bRc)
					{
						pOverCompensateNegData->bySta = 0x5A;
						WriteAlarm(dwTime,0xE2000026,pOverCompensateNegData->bySta);
						Trace("无功过补偿 发生");
					}
				}
			}
			pOverCompensateNegData->dwRecoverTime = 0;
		}
		else if ((uint16)abs(pAlarmLinkData->Cos[PH_NUM]) > pPara->COS_recover_limit)
		{
			if (pOverCompensateNegData->dwRecoverTime == 0)
				pOverCompensateNegData->dwRecoverTime = dwTime;
			else if ((uint32)(dwTime-pOverCompensateNegData->dwRecoverTime) > pPara->Shake_recover_time)
			{
				if (pOverCompensateNegData->bySta == 0x5A)
					bRc = TRUE;
				else
					bRc = FALSE;
				
				if (bRc)
				{
					pOverCompensateNegData->bySta = 0xA5;
					WriteAlarm(dwTime,0xE2000026,pOverCompensateNegData->bySta);
					Trace("无功过补偿 恢复");
				}
			}
			pOverCompensateNegData->dwActiveTime = 0;
		}
		else
		{
			pOverCompensateNegData->dwActiveTime = 0;
			pOverCompensateNegData->dwRecoverTime = 0;
		}
	}
	else
	{
		pOverCompensateNegData->dwActiveTime = 0;
		pOverCompensateNegData->dwRecoverTime = 0;			
	}
}

static void WeakCompensateNeg_Proc(uint32 dwTime)
{
	tAlaWeakCompensateNegPara *pPara = &pGetPara()->AlaWeakCompensateNegPara;
	tWeakCompensateNegData *pWeakCompensateNegData;
	tAlarmLinkData *pAlarmLinkData;
	uint8 byPh;
	uint8 byCnt;
	uint32 Avg;
	BOOL bRc;
	
	if (pPara->COS_active_limit == 0)
		pPara->COS_active_limit = (uint16)(0.8f*1000);
	
	if (pPara->COS_recover_limit == 0)
		pPara->COS_recover_limit = (uint16)(0.9f*1000);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;
	
	pWeakCompensateNegData = &AlarmData.WorkCondition.WeakCompensateNegData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	Avg = 0;
	byCnt = 0;
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}
		Avg += (uint32)abs(pAlarmLinkData->I[byPh]);
		byCnt += 1;
	}
	Avg /= byCnt;

	if (Avg > (uint32)(0.2f*pGetPara()->AcsPara.Ib))
	{
#if(MOS_MSVC)
		Trace("Q:%d Cos:%u Cos_Limit:%u-%u",pAlarmLinkData->Q[PH_NUM],(uint16)abs(pAlarmLinkData->Cos[PH_NUM]),pPara->COS_active_limit,pPara->COS_recover_limit);
#endif
		if ((uint16)abs(pAlarmLinkData->Cos[PH_NUM]) < pPara->COS_active_limit)
		{
			if (pAlarmLinkData->Q[PH_NUM] > 0)
			{
				if (pWeakCompensateNegData->dwActiveTime == 0)
					pWeakCompensateNegData->dwActiveTime = dwTime;
				else if ((uint32)(dwTime-pWeakCompensateNegData->dwActiveTime) > pPara->Shake_active_time)
				{
					if (pWeakCompensateNegData->bySta == 0x5A)
						bRc = FALSE;
					else
						bRc = TRUE;
					
					if (bRc)
					{
						pWeakCompensateNegData->bySta = 0x5A;
						WriteAlarm(dwTime,0xE2000027,pWeakCompensateNegData->bySta);
						Trace("无功欠补偿 发生");
					}
				}
			}
			pWeakCompensateNegData->dwRecoverTime = 0;
		}
		else if ((uint16)abs(pAlarmLinkData->Cos[PH_NUM]) > pPara->COS_recover_limit)
		{
			if (pWeakCompensateNegData->dwRecoverTime == 0)
				pWeakCompensateNegData->dwRecoverTime = dwTime;
			else if ((uint32)(dwTime-pWeakCompensateNegData->dwRecoverTime) > pPara->Shake_recover_time)
			{
				if (pWeakCompensateNegData->bySta == 0x5A)
					bRc = TRUE;
				else
					bRc = FALSE;
				
				if (bRc)
				{
					pWeakCompensateNegData->bySta = 0xA5;
					WriteAlarm(dwTime,0xE2000027,pWeakCompensateNegData->bySta);
					Trace("无功欠补偿 恢复");
				}
			}
			pWeakCompensateNegData->dwActiveTime = 0;
		}
		else
		{
			pWeakCompensateNegData->dwActiveTime = 0;
			pWeakCompensateNegData->dwRecoverTime = 0;
		}
	}
	else
	{
		pWeakCompensateNegData->dwActiveTime = 0;
		pWeakCompensateNegData->dwRecoverTime = 0;
	}
}

static void AberrationVol_Proc(uint32 dwTime)
{
	tAlaAberrationVolPara *pPara = &pGetPara()->AlaAberrationVolPara;
	tAberrationVolData *pAberrationVolData;
	tAlarmLinkData *pAlarmLinkData;
	uint8 byPh;
	uint16 Vol;
	BOOL bRc;
	
	if (pPara->Rate_active_limit == 0)
		pPara->Rate_active_limit = (int16)(0.05f*10000);
	
	if (pPara->Rate_recover_limit == 0)
		pPara->Rate_recover_limit = (int16)(0.03f*10000);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;
	
	pAberrationVolData = &AlarmData.WorkCondition.AberrationVolData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}
		Vol = pAlarmLinkData->U[byPh];
		if ((Vol>(uint16)(0.7f*pGetPara()->AcsPara.Un)) && (Vol<(uint16)(1.3f*pGetPara()->AcsPara.Un)))
		{
#if(MOS_MSVC)
			if ((dwTime%5) == 1)
			{
				if (byPh == 0)
					Trace("A相电压畸变:%u Limit:%u-%u",pAlarmLinkData->U_Aberration[byPh],pPara->Rate_active_limit,pPara->Rate_recover_limit);
				else if (byPh == 1)
					Trace("B相电压畸变:%u Limit:%u-%u",pAlarmLinkData->U_Aberration[byPh],pPara->Rate_active_limit,pPara->Rate_recover_limit);
				else				
					Trace("C相电压畸变:%u Limit:%u-%u",pAlarmLinkData->U_Aberration[byPh],pPara->Rate_active_limit,pPara->Rate_recover_limit);
			}
#endif
			if (pAlarmLinkData->U_Aberration[byPh] > pPara->Rate_active_limit)
			{
				if (pAberrationVolData->dwActiveTime[byPh] == 0)
					pAberrationVolData->dwActiveTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pAberrationVolData->dwActiveTime[byPh]) > pPara->Shake_active_time)
				{
					if (pAberrationVolData->bySta[byPh] == 0x5A)
						bRc = FALSE;
					else
						bRc = TRUE;
					if (bRc)
					{
						pAberrationVolData->bySta[byPh] = 0x5A;
						WriteAlarm(dwTime,(uint32)(0xE2000020+byPh),pAberrationVolData->bySta[byPh]);
						
						if (byPh == PH_A)
							Trace("A相 电压畸变 发生");
						else if (byPh == PH_B)
							Trace("B相 电压畸变 发生");
						else if (byPh == PH_C)
							Trace("C相 电压畸变 发生");
					}
				}
				pAberrationVolData->dwRecoverTime[byPh] = 0;
			}
			else if (pAlarmLinkData->U_Aberration[byPh] < pPara->Rate_recover_limit)
			{
				if (pAberrationVolData->dwRecoverTime[byPh] == 0)
					pAberrationVolData->dwRecoverTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pAberrationVolData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
				{
					if (pAberrationVolData->bySta[byPh] == 0x5A)
						bRc = TRUE;
					else
						bRc = FALSE;
					if (bRc)
					{
						pAberrationVolData->bySta[byPh] = 0xA5;
						WriteAlarm(dwTime,(uint32)(0xE2000020+byPh),pAberrationVolData->bySta[byPh]);
						
						if (byPh == PH_A)
							Trace("A相 电压畸变 恢复");
						else if (byPh == PH_B)
							Trace("B相 电压畸变 恢复");
						else if (byPh == PH_C)
							Trace("C相 电压畸变 恢复");
					}
				}
				pAberrationVolData->dwActiveTime[byPh] = 0;
			}
			else
			{
				pAberrationVolData->dwActiveTime[byPh] = 0;
				pAberrationVolData->dwRecoverTime[byPh] = 0;
			}
		}
		else
		{				
			pAberrationVolData->dwActiveTime[byPh] = 0;
			pAberrationVolData->dwRecoverTime[byPh] = 0;
		}
	}
}

static void AberrationCur_Proc(uint32 dwTime)
{
	tAlaAberrationCurPara *pPara = &pGetPara()->AlaAberrationCurPara;
	tAberrationCurData *pAberrationCurData;
	tAlarmLinkData *pAlarmLinkData;
	uint8 byPh;
	uint8 byCnt;
	uint32 Avg;
	BOOL bRc;
	
	if (pPara->Rate_active_limit == 0)
		pPara->Rate_active_limit = (int16)(0.05f*10000);

	if (pPara->Rate_recover_limit == 0)
		pPara->Rate_recover_limit = (int16)(0.03f*10000);

	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;

	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;
	
	pAberrationCurData = &AlarmData.WorkCondition.AberrationCurData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	Avg = 0;
	byCnt = 0;
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}
		Avg += (uint32)abs(pAlarmLinkData->I[byPh]);
		byCnt += 1;
	}
	Avg /= byCnt;

	if (Avg > (uint32)(0.2f*pGetPara()->AcsPara.Ib))
	{
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			if (pGetPara()->stdVolt == 1000)
			{
				if (byPh == PH_B)
					continue;
			}
#if(MOS_MSVC)				
			if (byPh == 0)
				Trace("I_Aberration:%u Limit:%u-%u",pAlarmLinkData->I_Aberration[byPh],pPara->Rate_active_limit,pPara->Rate_recover_limit);
#endif
			if (pAlarmLinkData->I_Aberration[byPh] > pPara->Rate_active_limit)
			{
				if (pAberrationCurData->dwActiveTime[byPh] == 0)
					pAberrationCurData->dwActiveTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pAberrationCurData->dwActiveTime[byPh]) > pPara->Shake_active_time)
				{
					if (pAberrationCurData->bySta[byPh] == 0x5A)
						bRc = FALSE;
					else
						bRc = TRUE;
					if (bRc)
					{
						pAberrationCurData->bySta[byPh] = 0x5A;
						WriteAlarm(dwTime,(uint32)(0xE2000023+byPh),pAberrationCurData->bySta[byPh]);
						
						if (byPh == PH_A)
							Trace("A相 电流畸变 发生");
						else if (byPh == PH_B)
							Trace("B相 电流畸变 发生");
						else if (byPh == PH_C)
							Trace("C相 电流畸变 发生");
					}
				}
				pAberrationCurData->dwRecoverTime[byPh] = 0;
			}
			else if (pAlarmLinkData->I_Aberration[byPh] < pPara->Rate_recover_limit)
			{
				if (pAberrationCurData->dwRecoverTime[byPh] == 0)
					pAberrationCurData->dwRecoverTime[byPh] = dwTime;
				else if ((uint32)(dwTime-pAberrationCurData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
				{
					if (pAberrationCurData->bySta[byPh] == 0x5A)
						bRc = TRUE;
					else
						bRc = FALSE;
					if (bRc)
					{
						pAberrationCurData->bySta[byPh] = 0xA5;
						WriteAlarm(dwTime,(uint32)(0xE2000023+byPh),pAberrationCurData->bySta[byPh]);
						
						if (byPh == PH_A)
							Trace("A相 电流畸变 恢复");
						else if (byPh == PH_B)
							Trace("B相 电流畸变 恢复");
						else if (byPh == PH_C)
							Trace("C相 电流畸变 恢复");
					}
				}
				pAberrationCurData->dwActiveTime[byPh] = 0;
			}
			else
			{
				pAberrationCurData->dwActiveTime[byPh] = 0;
				pAberrationCurData->dwRecoverTime[byPh] = 0;					
			}
		}
	}
}

static void UnbalanceCur_Proc(uint32 dwTime)
{
tAlaUnbalanceCurPara *pPara = &pGetPara()->AlaUnbalanceCurPara;
tUnbalanceCurData *pUnbalanceCurData;
tAlarmLinkData *pAlarmLinkData;
uint8 byPh;
uint8 byCnt;
uint32 Avg;
BOOL bRc;

	if (pPara->Rate_active_limit == 0)
	{
		if (pGetPara()->stdVolt == 1000)
			pPara->Rate_active_limit = (int16)(0.30f*10000);
		else
			pPara->Rate_active_limit = (int16)(0.50f*10000);
	}
	
	if (pPara->Rate_recover_limit == 0)
	{
		if (pGetPara()->stdVolt == 1000)
			pPara->Rate_recover_limit = (int16)(0.25f*10000);
		else
			pPara->Rate_recover_limit = (int16)(0.40f*10000);
	}
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;

	if (pPara->Rate_active_limit&&pPara->Rate_recover_limit&&pPara->Shake_active_time&&pPara->Shake_recover_time)
	{
		pUnbalanceCurData = &AlarmData.WorkCondition.UnbalanceCurData;
		pAlarmLinkData = &AlarmData.AlarmLinkData;
		Avg = 0;
		byCnt = 0;
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			if (pGetPara()->stdVolt == 1000)
			{
				if (byPh == PH_B)
					continue;
			}			
			Avg += (uint32)abs(pAlarmLinkData->I[byPh]);
			byCnt += 1;
		}
		Avg /= byCnt;

#if(MOS_MSVC)
		Trace("I_Unbalance:%u Limit:%u-%u Avg:%u",pAlarmLinkData->I_Unbalance,pPara->Rate_active_limit,pPara->Rate_recover_limit,Avg);
#endif

		if (Avg > (uint32)(0.2f*pGetPara()->AcsPara.Ib))
		{
			if (pAlarmLinkData->I_Unbalance > pPara->Rate_active_limit)
			{
				if (pUnbalanceCurData->dwActiveTime == 0)
					pUnbalanceCurData->dwActiveTime = dwTime;
				else if ((uint32)(dwTime-pUnbalanceCurData->dwActiveTime) > pPara->Shake_active_time)
				{
					if (pUnbalanceCurData->bySta == 0x5A)
						bRc = FALSE;
					else
						bRc = TRUE;
					if (bRc)
					{
						pUnbalanceCurData->bySta = 0x5A;
						WriteAlarm(dwTime,0xE2000004,pUnbalanceCurData->bySta);

						Trace("电流不平衡 发生");
					}
				}
				pUnbalanceCurData->dwRecoverTime = 0;
			}
			else if (pAlarmLinkData->I_Unbalance < pPara->Rate_recover_limit)
			{
				if (pUnbalanceCurData->dwRecoverTime == 0)
					pUnbalanceCurData->dwRecoverTime = dwTime;
				else if ((uint32)(dwTime-pUnbalanceCurData->dwRecoverTime) > pPara->Shake_recover_time)
				{
					if (pUnbalanceCurData->bySta == 0x5A)
						bRc = TRUE;
					else
						bRc = FALSE;
					if (bRc)
					{
						pUnbalanceCurData->bySta = 0xA5;
						WriteAlarm(dwTime,0xE2000004,pUnbalanceCurData->bySta);

						Trace("电流不平衡 恢复");
					}
				}
				pUnbalanceCurData->dwActiveTime = 0;
			}
			else
			{
				pUnbalanceCurData->dwActiveTime = 0;
				pUnbalanceCurData->dwRecoverTime = 0;					
			}			
		}
		else
		{
			pUnbalanceCurData->dwActiveTime = 0;
			pUnbalanceCurData->dwRecoverTime = 0;
		}
	}
}

static void UnbalanceVol_Proc(uint32 dwTime)
{
	tAlaUnbalanceVolPara *pPara = &pGetPara()->AlaUnbalanceVolPara;
	tUnbalanceVolData *pUnbalanceVolData;
	tAlarmLinkData *pAlarmLinkData;
	uint16 wRate;
	BOOL bRc;
	
	if (pPara->Rate_active_limit == 0)
		pPara->Rate_active_limit = (int16)(1.3f*100);
	
	if (pPara->Rate_recover_limit == 0)
		pPara->Rate_recover_limit = (int16)(1.3f*100);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;
	
	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;
	
	pUnbalanceVolData = &AlarmData.WorkCondition.UnbalanceVolData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;

	if (gUsrCfg.byUsrType == MAR_GUI_ZHOU)
	{
		if (pAlarmLinkData->U_Seq[0])
		{
			wRate = (uint16)(pAlarmLinkData->U_Seq[1]*100/pAlarmLinkData->U_Seq[0]);	//负序电压不平衡度
			wRate *= 100;
		}
		else
			wRate = pAlarmLinkData->U_Unbalance;										//电压不平衡率
	}	
	else
		wRate = pAlarmLinkData->U_Unbalance;											//电压不平衡率

#if(MOS_MSVC)
	if (gUsrCfg.byUsrType == MAR_GUI_ZHOU)
		app_Trace("U_Unbalance:%u[%u-%u] Limit:%u-%u",wRate,pAlarmLinkData->U_Seq[1],pAlarmLinkData->U_Seq[0],pPara->Rate_active_limit,pPara->Rate_recover_limit);
	else
		app_Trace("U_Unbalance:%u Limit:%u-%u",wRate,pPara->Rate_active_limit,pPara->Rate_recover_limit);
#endif

	if (wRate > pPara->Rate_active_limit)
	{
		if (pUnbalanceVolData->dwActiveTime == 0)
			pUnbalanceVolData->dwActiveTime = dwTime;
		else if ((uint32)(dwTime-pUnbalanceVolData->dwActiveTime) > pPara->Shake_active_time)
		{
			if (pUnbalanceVolData->bySta == 0x5A)
				bRc = FALSE;
			else
				bRc = TRUE;

			if (bRc)
			{
				pUnbalanceVolData->bySta = 0x5A;
				WriteAlarm(dwTime,0xE2000005,pUnbalanceVolData->bySta);
				
				Trace("电压不平衡 发生");
			}
		}
		pUnbalanceVolData->dwRecoverTime = 0;
	}
	else if (wRate < pPara->Rate_recover_limit)
	{
		if (pUnbalanceVolData->dwRecoverTime == 0)
			pUnbalanceVolData->dwRecoverTime = dwTime;
		else if ((uint32)(dwTime-pUnbalanceVolData->dwRecoverTime) > pPara->Shake_recover_time)
		{
			if (pUnbalanceVolData->bySta == 0x5A)
				bRc = TRUE;
			else
				bRc = FALSE;
			if (bRc)
			{
				pUnbalanceVolData->bySta = 0xA5;
				WriteAlarm(dwTime,0xE2000005,pUnbalanceVolData->bySta);
				Trace("电压不平衡 恢复");
			}
		}
		pUnbalanceVolData->dwActiveTime = 0;
	}
	else
	{
		pUnbalanceVolData->dwActiveTime = 0;
		pUnbalanceVolData->dwRecoverTime = 0;					
	}
}

static void OverZeroCur_Proc(uint32 dwTime)
{
	tAlaOverZeroCurPara *pPara = &pGetPara()->AlaOverZeroCurPara;
	tAlaOverZeroCurData *pOverZeroCurData;
	tAlarmLinkData *pAlarmLinkData;
	uint32 I;
	int32 nCur;
	BOOL bRc;
	
	if (pPara->I_active_limit == 0)
		pPara->I_active_limit = (int16)(0.25f*pGetPara()->AcsPara.Ib);

	if (pPara->I_recover_limit == 0)
		pPara->I_recover_limit = (int16)(0.15f*pGetPara()->AcsPara.Ib);
	
	if (pPara->Shake_active_time == 0)
		pPara->Shake_active_time = 900;

	if (pPara->Shake_recover_time == 0)
		pPara->Shake_recover_time = 900;
	
	pOverZeroCurData = &AlarmData.WorkCondition.OverZeroCurData;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	
	if (gUsrCfg.byUsrType == MAR_GUI_ZHOU)
		nCur = pAlarmLinkData->I_Seq[2];								//电流零序分量
	else
		nCur = pAlarmLinkData->I_Zero;									//零序电流

	if (nCur < 0)
		I = (uint32)(0-nCur);
	else
		I = (uint32)nCur;

#if(MOS_MSVC)
	app_Trace("ZeroCur:%u Limit:%u-%u",I,pPara->I_active_limit,pPara->I_recover_limit);
#endif
	if (I > pPara->I_active_limit)
	{
		if (pOverZeroCurData->dwActiveTime == 0)
			pOverZeroCurData->dwActiveTime = dwTime;
		else if ((uint32)(dwTime-pOverZeroCurData->dwActiveTime) > pPara->Shake_active_time)
		{
			if (pOverZeroCurData->bySta == 0x5A)
				bRc = FALSE;
			else
				bRc = TRUE;
			if (bRc)
			{
				pOverZeroCurData->bySta = 0x5A;
				WriteAlarm(dwTime,0xE2000006,pOverZeroCurData->bySta);
				
				Trace("零序电流偏大 发生");
			}
		}
		pOverZeroCurData->dwRecoverTime = 0;
	}
	else if (I < pPara->I_recover_limit)
	{
		if (pOverZeroCurData->dwRecoverTime == 0)
			pOverZeroCurData->dwRecoverTime = dwTime;
		else if ((uint32)(dwTime-pOverZeroCurData->dwRecoverTime) > pPara->Shake_recover_time)
		{
			if (pOverZeroCurData->bySta == 0x5A)
				bRc = TRUE;
			else
				bRc = FALSE;
			if (bRc)
			{
				pOverZeroCurData->bySta = 0xA5;
				WriteAlarm(dwTime,0xE2000006,pOverZeroCurData->bySta);
				Trace("零序电流偏大 恢复");
			}
		}
		pOverZeroCurData->dwActiveTime = 0;
	}
	else
	{
		pOverZeroCurData->dwActiveTime = 0;
		pOverZeroCurData->dwRecoverTime = 0;
	}
}

static void LoopTA_Proc(uint32 dwTime)
{
	uint8 byPh;
	BOOL bRc;
	tLoopTAData *pLoopTAData;
	tAlarmLinkData *pAlarmLinkData;
	tAlaLoopTAPara *pPara = &pGetPara()->AlaLoopTAPara;

	pAlarmLinkData = &AlarmData.AlarmLinkData;
	pLoopTAData = &AlarmData.WorkCondition.LoopTAData;

	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}
		if (pAlarmLinkData->Loop_Status[byPh] == LOOP_TA)
		{
			if (pLoopTAData->dwActiveTime[byPh] == 0)
				pLoopTAData->dwActiveTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pLoopTAData->dwActiveTime[byPh]) > pPara->Shake_active_time)
			{
				if (pLoopTAData->bySta[byPh] == 0x5A)
					bRc = FALSE;
				else
					bRc = TRUE;

				if (bRc)
				{
					pLoopTAData->bySta[byPh] = 0x5A;
					WriteAlarm(dwTime,(uint32)(0xE200000A+byPh),pLoopTAData->bySta[byPh]);

					if (byPh == PH_A)
						Trace("A相 TV 二次开路 发生");
					else if (byPh == PH_B)
						Trace("B相 TV 二次开路 发生");
					else if (byPh == PH_C)
						Trace("C相 TV 二次开路 发生");
				}
			}
			pLoopTAData->dwRecoverTime[byPh] = 0;
		}
		else if (pAlarmLinkData->Loop_Status[byPh] == LOOP_NORMAL)
		{
			if (pLoopTAData->dwRecoverTime[byPh] == 0)
				pLoopTAData->dwRecoverTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pLoopTAData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
			{
				if (pLoopTAData->bySta[byPh] == 0x5A)
					bRc = TRUE;
				else
					bRc = FALSE;

				if (bRc)
				{
					pLoopTAData->bySta[byPh] = 0xA5;
					WriteAlarm(dwTime,(uint32)(0xE200000A+byPh),pLoopTAData->bySta[byPh]);

					if (byPh == PH_A)
						Trace("A相 TV 二次开路 恢复");
					else if (byPh == PH_B)
						Trace("B相 TV 二次开路 恢复");
					else if (byPh == PH_C)
						Trace("C相 TV 二次开路 恢复");
				}
			}
			pLoopTAData->dwActiveTime[byPh] = 0;
		}
		else
		{
			pLoopTAData->dwActiveTime[byPh] = 0;
			pLoopTAData->dwRecoverTime[byPh] = 0;
		}
	}
}

static void LoopTV_Proc(uint32 dwTime)
{
	uint8 byPh;
	BOOL bRc;
	tLoopTVData *pLoopTVData;
	tAlarmLinkData *pAlarmLinkData;
	tAlaLoopTVPara *pPara = &pGetPara()->AlaLoopTVPara;

	pAlarmLinkData = &AlarmData.AlarmLinkData;
	pLoopTVData = &AlarmData.WorkCondition.LoopTVData;

#if(MOS_MSVC)
		Trace("Loop_Status:[%u][%u][%u]",pAlarmLinkData->Loop_Status[0],pAlarmLinkData->Loop_Status[1],pAlarmLinkData->Loop_Status[2]);
#endif

	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}
		if (pAlarmLinkData->Loop_Status[byPh] == LOOP_TV)
		{
			if (pLoopTVData->dwActiveTime[byPh] == 0)
				pLoopTVData->dwActiveTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pLoopTVData->dwActiveTime[byPh]) > pPara->Shake_active_time)
			{
				if (pLoopTVData->bySta[byPh] == 0x5A)
					bRc = FALSE;
				else
					bRc = TRUE;

				if (bRc)
				{
					pLoopTVData->bySta[byPh] = 0x5A;
					WriteAlarm(dwTime,(uint32)(0xE2000007+byPh),pLoopTVData->bySta[byPh]);

					if (byPh == PH_A)
						Trace("A相 TV 二次短路 发生");
					else if (byPh == PH_B)
						Trace("B相 TV 二次短路 发生");
					else if (byPh == PH_C)
						Trace("C相 TV 二次短路 发生");
				}
			}
			pLoopTVData->dwRecoverTime[byPh] = 0;
		}
		else if (pAlarmLinkData->Loop_Status[byPh] == LOOP_NORMAL)
		{
			if (pLoopTVData->dwRecoverTime[byPh] == 0)
				pLoopTVData->dwRecoverTime[byPh] = dwTime;
			else if ((uint32)(dwTime-pLoopTVData->dwRecoverTime[byPh]) > pPara->Shake_recover_time)
			{
				if (pLoopTVData->bySta[byPh] == 0x5A)
					bRc = TRUE;
				else
					bRc = FALSE;

				if (bRc)
				{
					pLoopTVData->bySta[byPh] = 0xA5;
					WriteAlarm(dwTime,(uint32)(0xE2000007+byPh),pLoopTVData->bySta[byPh]);

					if (byPh == PH_A)
						Trace("A相 TV 二次短路 恢复");
					else if (byPh == PH_B)
						Trace("B相 TV 二次短路 恢复");
					else if (byPh == PH_C)
						Trace("C相 TV 二次短路 恢复");
				}
			}
			pLoopTVData->dwActiveTime[byPh] = 0;
		}
		else
		{
			pLoopTVData->dwActiveTime[byPh] = 0;
			pLoopTVData->dwRecoverTime[byPh] = 0;
		}
	}
}

static void OverPow_Proc(uint32 dwTime)
{
	uint8 byI;
	uint8 byRate;
	uint32 dwSec;
	uint32 dwLimt;
	uint32 dwVal;
	BOOL bRc;
	tOverPowData *pOverPowData;
	tAlarmLinkData *pAlarmLinkData;
	TPowCtrlPara *pPowCtrlPara;
	tAlaOverPowPara *pOverPowPara;
	TMeterPara *pPara;

	pPara = pGetPara();
	pOverPowPara = &pPara->AlaOverPowPara;
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	pPowCtrlPara = &pPara->PowCtrlPara;
	pOverPowData = &AlarmData.WorkCondition.OverPowData;

	dwSec = (uint32)(dwTime%86400);
	for (byI=0;byI<pPowCtrlPara->bySeg;byI++)
	{
		if (pPowCtrlPara->tSegPara[byI].byType == 1)
		{
			if (dwSec >= pPowCtrlPara->tSegPara[byI].dwTime)
				break;
		}
	}

	if (byI < pPowCtrlPara->bySeg)
	{
		dwLimt = (uint32)(pPowCtrlPara->tSegPara[byI].dwPow*100);
		byRate = (uint8)(pPowCtrlPara->byRate&0x7F);
		if (pPowCtrlPara->byRate&BIT7)
			byRate = (uint8)(100-byRate);
		else
			byRate += 100;
		dwLimt  = (uint32)((dwLimt*byRate)/100);

		dwVal = (uint32)abs(pAlarmLinkData->P[PH_NUM]);
		if (pPara->AcsPara.CT)
			dwVal *= pPara->AcsPara.CT;

		if (pPara->AcsPara.PT)
			dwVal *= pPara->AcsPara.PT;

#if(MOS_MSVC)
		Trace("功率:%d 时段:%u 功率定值:%u",dwVal,byI,dwLimt);
#endif
		if (dwVal > dwLimt)
		{
			if (pOverPowData->dwActiveTime == 0)
				pOverPowData->dwActiveTime = dwTime;
			else if ((uint32)(dwTime-pOverPowData->dwActiveTime) > pOverPowPara->Shake_active_time)
			{
				if (pOverPowData->bySta == 0x5A)
					bRc = FALSE;
				else
					bRc = TRUE;

				if (bRc)
				{
					pOverPowData->bySta = 0x5A;
					WriteAlarm(dwTime,0xE2000028,pOverPowData->bySta);
					Trace("功率超定值 发生");
				}
			}
			pOverPowPara->Shake_recover_time = 0;
		}
		else if (dwVal < dwLimt)
		{
			if (pOverPowData->dwRecoverTime == 0)
				pOverPowData->dwRecoverTime = dwTime;
			else if ((uint32)(dwTime-pOverPowData->dwRecoverTime) > pOverPowPara->Shake_recover_time)
			{
				if (pOverPowData->bySta == 0x5A)
					bRc = TRUE;
				else
					bRc = FALSE;

				if (bRc)
				{
					pOverPowData->bySta = 0xA5;
					WriteAlarm(dwTime,0xE2000028,pOverPowData->bySta);
					Trace("功率超定值 恢复");
				}
			}
			pOverPowData->dwActiveTime = 0;
		}
		else
		{
			pOverPowData->dwActiveTime = 0;
			pOverPowData->dwRecoverTime = 0;
		}
	}
}

static void FlickOver_Proc(uint32 dwTime)
{
	uint8 byPh;
	BOOL bRc;
	tFlickOverData *pFlickOverData;
	tAlarmLinkData *pAlarmLinkData;

	pAlarmLinkData = &AlarmData.AlarmLinkData;
	pFlickOverData = &AlarmData.WorkCondition.FlickOverData;

	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		if (pGetPara()->stdVolt == 1000)
		{
			if (byPh == PH_B)
				continue;
		}
#if(MOS_MSVC)
		if (byPh == PH_A)
			Trace("Flick:%u Limit:%u",pAlarmLinkData->ShortFlick[byPh],pGetPara()->FlickOverPara.UpShort);
#endif
		if (pAlarmLinkData->ShortFlick[byPh] > pGetPara()->FlickOverPara.UpShort)
		{			
			if (pFlickOverData->bySta[byPh] == 0x5A)
				bRc = FALSE;
			else
				bRc = TRUE;
			
			if (bRc)
			{
				pFlickOverData->bySta[byPh] = 0x5A;
				WriteAlarm(dwTime,(uint32)(0xE2000048+byPh),pFlickOverData->bySta[byPh]);
				
				if (byPh == PH_A)
					Trace("A相 闪变越限 发生");
				else if (byPh == PH_B)
					Trace("B相 闪变越限 发生");
				else if (byPh == PH_C)
					Trace("C相 闪变越限 发生");
			}			
		}
		else
		{
			if (pFlickOverData->bySta[byPh] == 0x5A)
				bRc = TRUE;
			else
				bRc = FALSE;
			
			if (bRc)
			{
				pFlickOverData->bySta[byPh] = 0xA5;
				WriteAlarm(dwTime,(uint32)(0xE2000048+byPh),pFlickOverData->bySta[byPh]);
				
				if (byPh == PH_A)
					Trace("A相 闪变越限 恢复");
				else if (byPh == PH_B)
					Trace("B相 闪变越限 恢复");
				else if (byPh == PH_C)
					Trace("C相 闪变越限 恢复");
			}			
		}
	}
}

void Alarm_Pro(uint32 dwTime)
{	
	if (AlarmData.byInit == 0)
	{
		InitWorkCondition();											//工况数据初始化
		AlarmData.byInit = 0x5A;
	}
	InitEventRecord();													//事件记录数据初始化

	FreshLinkData();													//关联数据刷新

	LoseVol_Proc(dwTime);												//失压

	OverVol_Proc(dwTime);												//过电压

	LoseCur_Proc(dwTime);												//失流

	OverCur_Proc(dwTime);												//电流过负荷

	BreakPh_Proc(dwTime);												//断相

	OverLoad_Proc(dwTime);												//负荷过载

	OverCap_Proc(dwTime);												//超合同容量

	ReversalVol_Proc(dwTime);											//电压逆相序

	RePolarityCur_Proc(dwTime);											//电流反极性（潮流反向）

	OverCompensateNeg_Proc(dwTime);										//无功过补偿

	WeakCompensateNeg_Proc(dwTime);										//无功欠补偿

	AberrationVol_Proc(dwTime);											//电压畸变

	AberrationCur_Proc(dwTime);											//电流畸变

	UnbalanceVol_Proc(dwTime);											//电压不平衡

	UnbalanceCur_Proc(dwTime);											//电流不平衡

	OverZeroCur_Proc(dwTime);											//零序电流偏大

	LoopTA_Proc(dwTime);												//TA 二次开路

	LoopTV_Proc(dwTime);												//TV 二次短路

//	OverPow_Proc(dwTime);												//功率超定值

	FlickOver_Proc(dwTime);												//闪变越限
}

void GetEventLinkData(uint32 dwDI,HPARA pValue)
{
tAlarmLinkData *pAlarmLinkData;	
uint32 *pDW;
	
	pAlarmLinkData = &AlarmData.AlarmLinkData;
	switch(dwDI)
	{
	case 0x00010000:
		pDW = (uint32 *)pValue;
		*pDW = pAlarmLinkData->Eng_Active_Pos;
		break;
	case 0x00020000:
		pDW = (uint32 *)pValue;
		*pDW = pAlarmLinkData->Eng_Active_Neg;
		break;
	case 0x00030000:
		pDW = (uint32 *)pValue;
		*pDW = (uint32)pAlarmLinkData->Eng_ReActive_Comb_I;
		break;
	case 0x00040000:
		pDW = (uint32 *)pValue;
		*pDW = (uint32)pAlarmLinkData->Eng_ReActive_Comb_II;
		break;
	default:
		break;
	}
}