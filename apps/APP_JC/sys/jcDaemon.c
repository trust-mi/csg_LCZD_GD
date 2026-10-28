///////////////////////////////////////////////////////////////
//	文 件 名 :jcDaemon.c
//	文件功能 : 交采运行监控
//	作    者 : 蒋剑跃
//	创建时间 : 2021年7月24日
//	项目名称 ：Protocol
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "alarm.h"
#include "SdataCenter.h"
#include "app_log.h"
#include "almStat.h"
#ifdef JC_FUNC_PD
#include "jcDataBase.h"

extern void TK_JC_PD(HPARA hPara);
#endif

#define TIMERID_100MS			100
#define TIMERID_300MS			300
#define TIMEDB_1000MS           1000

typedef struct _TJCSta{
	uint8	byAppNo;
	uint32	last_dwSec;
	uint32	_task_jc_last_mins;
}TJCSta;

const DBC_ADDUSERDIC_T UserDic[]={
	{0x0D,0x061109FF,1,90,41,0},
	{0x0D,0x06110AFF,1,90,41,0},
	{0x0D,0xE1008072,1,90,42,0},
	{0x0D,0xE1008073,1,90,42,0},
	{0x0D,0xE1008074,1,90,42,0},
	{0x0D,0xE1008075,1,90,42,0},
	{0x0D,0xE1008076,1,90,42,0},
	{0x0D,0xE1008077,1,90,42,0},
	{0x0D,0xE1008078,1,90,42,0},
	{0x0D,0xE1008079,1,90,42,0},
	{0x0D,0xE100807A,1,90,42,0},
	{0x0D,0xE100C072,1,36,43,0},
	{0x0D,0xE100C073,1,36,43,0},
	{0x0D,0xE100C074,1,36,43,0},
	{0x0D,0xE100C075,1,36,43,0},
	{0x0D,0xE100C076,1,36,43,0},
	{0x0D,0xE100C077,1,36,43,0},
	{0x0D,0xE100C078,1,36,43,0},
	{0x0D,0xE100C079,1,36,43,0},
	{0x0D,0xE100C07A,1,36,43,0},
	{0x0D,0x0181FF01,2048,90,42,0},
	{0x0D,0x0182FF01,2048,90,42,0},
	{0x0D,0x020C01FF,1,90,41,0},
	{0x0D,0x020C02FF,1,90,41,0},
	{0x0D,0x020C03FF,1,90,41,0},
	{0x0D,0x020C04FF,1,90,41,0},
	{0x0D,0x020D01FF,1,90,41,0},
	{0x0D,0x020D02FF,1,90,41,0},
	{0x0D,0x020D03FF,1,90,41,0}
};

const DBC_ADDUSERDIC_T UserDic_YYN[]={
	//云南扩展
	{0x0D,0xE4150000,2048,90,42,0},
	{0x0D,0xE4160000,2048,90,42,0},
	{0x0D,0xE4170000,2048,90,42,0},
	{0x0D,0xE4180000,2048,90,42,0},

	{0x0D,0xE4290000,2048,90,42,0},
	{0x0D,0xE42A0000,2048,90,42,0},
	{0x0D,0xE42B0000,2048,90,42,0},
	{0x0D,0xE42C0000,2048,90,42,0},

	{0x0D,0xE43D0000,2048,90,42,0},
	{0x0D,0xE43E0000,2048,90,42,0},
	{0x0D,0xE43F0000,2048,90,42,0},
	{0x0D,0xE4400000,2048,90,42,0},
};
extern uint8 harm_new;

void ResetStatData(void)
{
	ResetVolStat();
	
	ResetPowStat();
	
	ResetPowFacStat();
	
	ResetPfSecStat();
	
	ResetImbStat();
	
	ResetDiffStat();
	
	ResetCurStat();

	ResetVolFluctuat();

	ResetVolHarmStat();

	ResetCurHarmStat();

	ResetFreqStat();

	ResetFlickStat();

	ResetVolAberStat();
	
	ResetAlmStat();

	ResetQualityStat();
}

static void _Para_Change_Daemon(void)
{//根据收到的数据库消息更新内存中的参数
TJCSta *pApp=(TJCSta *)os_GethApp();
DBC_UPDATEINF_T tNotifyInfo;
int i;
uint8 byType;

	for(i=0;i<512;i++)
	{//每次最多处理512个，避免长时间占用
		if(!userGetNotifyInfo(pApp->byAppNo,&tNotifyInfo))
			break;
		if (tNotifyInfo.dataid == 0xE0000140)
		{
			if (GetNormalData(0,0x04,0xE0000140,&byType,sizeof(uint8)))
			{
				if ((byType==0) || (byType==1))
				{
					ResetWorkCondition();					
					ResetStatData();
					ResetWaveData();
				}
				else if (byType == 7)
					ResetWaveFile();
			}
		}
		else
			paraFresh(tNotifyInfo.dataid);
	}
}

static void _OnTimeOut(void)
{
TJCSta *pApp=(TJCSta *)os_GethApp();
TTime ttim;
uint32 dwSec;
	
	GetTime(&ttim);
	dwSec	= Time2Sec(&ttim);
	if(dwSec != pApp->last_dwSec)
	{
		pApp->last_dwSec  = dwSec;
		//1、参数刷新监控
		_Para_Change_Daemon();
		
		/*2、 掉电监视(依据:系统管理器的紧急掉电/系统复位事件) */
		Power_Off_Daemon();
		
		//x.1---时间更新管理---
		
		g_RelativeMin = dwSec/60;
		//x.2 秒任务->费率处理
		Task_Rate_Pro();
		
		//3、实时数据(需量、统计数据)
		/* 秒任务->需量计算 */
		Task_Demand_Run(dwSec);
		/* 秒任务->电压合格率计算 */
		Task_VolStat(dwSec);
		/* 秒任务->电流极值统计 */
		Task_CurStat(dwSec);
		/* 秒任务->功率极值统计 */
		Task_PowStat(dwSec);
		/* 秒任务->功率因数极值统计 */
		Task_PowFacStat(dwSec);
		/* 秒任务->偏差统计 */
		Task_DiffStat(dwSec);
		/* 秒任务->不平衡度越限统计 */
		Task_ImbStat(dwSec);
		/* 秒任务->功率因数区段统计 */
		Task_PfSecStat(dwSec);
		/* 秒任务->电压波动计算与统计 */
		Task_VolFluctuat(dwSec);
		/* 秒任务->电压谐波含有率统计 */
		Task_VolHarmStat(dwSec);
		/* 秒任务->电流谐波含有率统计 */
		Task_CurHarmStat(dwSec);
		/* 秒任务->频率越限统计 */
		Task_FreqStat(dwSec);
		/* 秒任务->闪变越限统计 */
		Task_FlickStat(dwSec);
		/* 秒任务->电压畸变率越限统计 */
		Task_VolAberStat(dwSec);
		/* 秒任务->电能质量统计 */
		Task_QualityStat(dwSec);
		/* 秒任务->故障统计 */
		Task_almStat(dwSec);
		
		//4、告警
		Alarm_Pro(dwSec);

		//5、冻结数据(曲线、日冻结（电量、需量）、月冻结（电量、需量）)
		jcFreezeDaemon();
		if(pApp->_task_jc_last_mins != g_RelativeMin)
		{/* 期间需量功能 */
			pApp->_task_jc_last_mins = g_RelativeMin;
			Task_Demand_InterVal_Freeze();
            Task_LongFlick();
		}
		check_log_timeout(FALSE);
	}	
}

static void _OnMessge(void)
{
TMsg msg;

	while(os_msgRec(&msg))
	{
/*		switch(msg.dwMsgID)
		{
		case MMSG_INIT://数据区初始化 msg.adwArgs[0]非0为出厂初始化
			if(((msg.adwArgs[1] < 2) && (msg.adwArgs[2] == 3))||msg.adwArgs[0])
			{//终端设备
				//1)清事件数据
				InitJCData();	
				//2)初始化电压合格率数据
				api_ClearVRunTimeNow(VOL_STAT_CLEAR_TYPE_MON);
				api_ClearVRunTimeNow(VOL_STAT_CLEAR_TYPE_DAY);					
			}
			break;
		case MMSG_URGENTEVENT:
			//1、紧急停电；2、系统停电；3、复位; 5、对时(msg.adwArgs[0])
			if(msg.adwArgs[0] == 1 || msg.adwArgs[0] == 2)
				gVars.PowerStatus	= OFF;
			else if(msg.adwArgs[0] == 4)//系统上电
				gVars.PowerStatus	= ON;		
			break;
		} */
	}
}

static void UpDateDbcDic(void)
{
	dataCenter_AddUserDic(UserDic,(uint8)ArraySize(UserDic),NULL,0);
	if(gUsrCfg.byUsrType == MAR_YUN_NAN)
		dataCenter_AddUserDic(UserDic_YYN,(uint8)ArraySize(UserDic_YYN),NULL,0);
}

static BOOL InitSetSubscribe(void)
{
	DBC_SETSUBSCRIBE_T para;
	
	para.num = 1;
	para.params[0].metid = 0;
	para.params[0].classnum = 4;
	para.params[0].idclass[0] = 1;
	para.params[0].idclass[1] = 2;
	para.params[0].idclass[2] = 4;
	para.params[0].idclass[3] = 5;
	return dataCenter_SetSubscribe(&para,NULL,0);	
}

static BOOL _pthread_Daemon_Init(HPARA hPara)
{
TJCSta* pApp = (TJCSta*)os_GethApp();

	/* 创建线程定时器 */
	os_OnCommand(MCMD_ONTIMEOUT, _OnTimeOut);
	os_OnCommand(MCMD_ONMESSAGE, _OnMessge);
	os_SetTimer(TIMERID_100MS,100);

	if (InitSetSubscribe())
		pApp->byAppNo = acquire_DBC_user((uint32)_OnTimeOut);

	UpDateDbcDic();

	//需要紧急事件消息
	pApp->_task_jc_last_mins = g_RelativeMin;
	//需要数据库初始化消息
//	dbCenter_startMsg(2,0);
	return TRUE;
}

static void _TK_JC_STA(HPARA hPara)
{
	StdTaskEntry(_pthread_Daemon_Init,hPara,sizeof(TJCSta));
}

void initJC_Sta(void)
{
TTKI tki={0};
uint8 i;
	//为了上电时补存(gVars.jcCOMMErrStatus 为1时无法存贮)
	for(i=0;i<10;i++)
	{
		if(gVars.jcCOMMErrStatus == 0)
			break;
		os_Sleep(1000);
	}
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)_TK_JC_STA;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "cj_Stat";
	os_tkInstall(&tki);

#ifdef JC_FUNC_PD
	tki.ifTaskEntry = (FV_H)TK_JC_PD;
	tki.iszName		= "cj_JSON";
	os_tkInstall(&tki);
#endif
}

