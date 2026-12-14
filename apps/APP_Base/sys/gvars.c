#include "app_base.h"
#include "gy.h"
#include <stdio.h>
#include "app_log.h"
#include "base_master.h"
#include "./CSG2019/CSG2019.h"
#include "SdataCenter.h"
#include "module.h"

TVars	gVars;
THisBuf *pHisBuf=NULL;
HPARA _PV_Hisbuf=NULL;
extern TPort 	*gpPorts;					//全系统Ports配制表
static uint8 wPortNum = 0;

extern void JCSetRealStatus(uint8 phase,uint8 status,BOOL isRevPhase);
extern uint32 sys_GetDataIdOffset(uint8 type,uint32 dataid);
extern void ctrlInit(void);
extern void yx_dataInit(void);
extern void init_safeMonitor(void);
extern void ccoInfoInit(void);
extern void clear_meterdev_flag(void);
extern void diffAlarmJcInit(uint8 id,uint32 dataId);
extern void AddDefaultTask(uint8 type,BOOL bTaskValid);
#ifdef FUNC_LVTS
extern void init_Fz_meterParam(void);
#endif

#define MAX_MSG_TASK_NUM		8
typedef struct _TSysUrgentMsgCtrl{
	uint32  dwTasksNum;
	uint32	TasksList2[MAX_MSG_TASK_NUM];
}TSysUrgentMsgCtrl;

const DBC_ADDUSERDIC_T  user_dic_afn04[]={
	{0x04,0xEFFFFFFD,1,1,1,0},
	{0x04,0xE0000040,1,1,1,0},
	{0x04,0xEFFFFFE8,1,1,1,0},
	{0x04,0xEFFFFFF6,1,1,1,0},
#ifdef FUNC_COMPRESS
	{0x04,0xE000123C,1,1,2,0},
#endif
	{0x04,0xE0000190,1,1,2,0},
	{0x04,0xE0000191,1,1,2,0},
	{0x04,0xE0000192,1,1,2,0},
	{0x04,0xE0000193,1,1,2,0},
	{0x04,0xE0000194,1,1,2,0},
	{0x04,0xE0000195,1,1,2,0},
	{0x04,0xE0000196,1,1,2,0},
	{0x04,0xE0000197,1,1,2,0},
	{0x04,0xE1800040,1,1,2,0},
	{0x04,0xE000FF00,CSG_MAX_MP_NUM,1,4,0},
	{0x04,0xE080FF00,CSG_MAX_MP_NUM,1,4,0},
#ifdef PEE_DEEP_APP
	{0x04,0xE00012A0,1,1,2,0},
	{0x04,0xE18000A0,1,1,2,0},
	{0x04,0xE18000A1,1,1,2,0},
#endif
	{0x04,0xE0800210,1,1,2,0},
	{0x04,0xE0800211,1,1,2,0},
	{0x04,0xE0800212,1,1,2,0},
	{0x04,0xE0800213,1,1,2,0},
	{0x04,0xE0800214,1,1,2,0},
	{0x04,0xE0800215,1,1,2,0},
	{0x04,0xE0800216,1,1,2,0},
	{0x04,0xE0800217,1,1,2,0},
	{0x04,0xE0800218,1,1,2,0},
#ifdef FUNC_CURDROP
	{0x04,0xE00001A0,1,1,2,0},
#endif
};

const DBC_ADDUSERDIC_T  user_dic_afn0d[]={
	{0x0D,0x06120900,CSG_MAX_MP_NUM,90,41,0},
	{0x0D,0x05600001,CSG_MAX_MP_NUM,90,41,0},
//云南光伏
#ifdef	PV_CTRL
	{0x0D,0x02E601FF,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E602FF,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E603FF,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E604FF,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E605FF,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F01,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F02,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F03,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F04,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F05,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F06,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F07,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F08,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F09,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F0A,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F0B,CSG_MAX_MP_NUM,30,41,0},
	{0x0D,0x02E60F0C,CSG_MAX_MP_NUM,30,41,0},
#endif
	//电碳日冻结
	{0x0D,0xE1008080,CSG_MAX_MP_NUM,90,42,0},
	{0x0D,0x05E10401,CSG_MAX_MP_NUM,90,42,0},
	//负荷辨识
	{0x0D,0x05E80001,CSG_MAX_MP_NUM,90,42,0},
	{0x0D,0x06E80101,CSG_MAX_MP_NUM,90,41,0},
	{0x0D,0x06E80001,CSG_MAX_MP_NUM,90,41,0},
	{0x0D,0x02E00002,CSG_MAX_MP_NUM,90,41,0},
	{0x0D,0x02E80002,CSG_MAX_MP_NUM,90,41,0},
};

const DBC_ADDUSERDIC_T  user_dic_acmeter[]={
	{0x0D,0x0181FF01,CSG_MAX_MP_NUM,90,42,0},
	{0x0D,0x0182FF01,CSG_MAX_MP_NUM,90,42,0},
};

extern void TK_BaseMaster(HPARA hArg);
extern void TK_CSG2019(HPARA hArg);
extern void jlInit(void);
extern TCsgCfg *pGetCsgCfg(void);
extern BOOL sys_GetDataIdInfo(uint32 dataid,TFunction_dataset *pDataSet);
extern BOOL sys_MemParaWrite(uint16 mNo,uint32 dataid,TFunction_dataset *pds,HPARA hPARA,uint16 wlen);
extern BOOL InitCSGTaskData(void);
extern BOOL InitTaskRunInfo(void);
extern void DefTaskCheck(BOOL bInit);
extern void sys_AddSta(uint32 dwNo,uint32 dwInc);
extern void TK_mdeviceTask(HPARA hArg);
extern void init_terCfg(uint16 *stdVol,uint16 *stdCur,uint16 *pulse);
extern void _init_taskcfg_E1009D00(void);
extern void _init_taskcfg_sgz_jzq(void);
extern void _init_twoway_interact_task(void);

#ifdef SOFTWARE_PLAT_EULER
#define HWCLK_SYNC_EXE "/data/ac_hwclk_sync/ac_hwclk_sync start"
#else
#define HWCLK_SYNC_EXE "/usr/local/system/ac_hwclk_sync/ac_hwclk_sync start"
#endif


void Init_vars(void)
{//初始化全局变量的初始值
	uint16 rateI=0,pluse=0,volt;

	gpPorts		= MemAlloc(MAX_VPORT_NUM*sizeof(TPort));
	memset(&gVars,0,sizeof(TVars));
#if(MOS_LINUX)
	{//等待luncherd启动
		uint8 waitcnt = 0;
		while(1)
		{
			if (access("/dev/ac0", F_OK) == 0)
				break;
			os_Sleep(500);
			waitcnt++;
			if(waitcnt >= 6)
				break;
		}
	}
	system(HWCLK_SYNC_EXE);
	os_Sleep(500);
#endif
	gVars.dwStartUpTime = GetSec();
	gVars.byUserType = MAR_STANDARD;
	//初始化终端参数
	init_terCfg(&volt,&rateI,&pluse);
	if(volt == 570)
		volt = 577;
	app_Trace("volt %d rateI %d pluse %d",volt,rateI,pluse);
	gVars.ACSCfg.wStdVolt = volt?volt:2200;
	gVars.ACSCfg.wRate_I = rateI?rateI:1;
	gVars.ACSCfg.wConst = pluse?pluse:5000;
}

static void InitHisBuf(void)
{
	uint32 dwHisbufSize=0;

	if(dwHisbufSize < sizeof(TSysDData))
		dwHisbufSize = sizeof(TSysDData);
	if(dwHisbufSize < sizeof(TSysMData))
		dwHisbufSize = sizeof(TSysMData);

	if(dwHisbufSize < 0x2000)
		dwHisbufSize = 0x2000;
	dwHisbufSize += 256;
	pHisBuf	= (THisBuf*)MemAlloc(dwHisbufSize);
	_PV_Hisbuf = os_SEMInit();
}

BOOL GetFileFullName(char *szfileName,char *szFullName)
{
	strcat(szFullName,FOLDER_DATA_PATH);
	strcat(szFullName,FOLDER_DATA_NAME"/");
	if(strstr(szfileName,".inf") != 0)
	{
		strcat(szFullName,FOLDER_DATA_TASK_NAME"/");
	}
#if(MOS_LINUX)
	if( access(szFullName,0)==-1 )
#endif
	{
		mkdir(FOLDER_DATA_PATH,777);
		mkdir(szFullName,777);
	}
	strcat(szFullName,szfileName);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : InitSysPara
//	函数功能 : 从参数文件中将参数更新回来
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月24日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void InitSysPara(void)
{
	char iszName[120]={0};
	TFileInfo FI;
	TFileRead FR;
	TCsgCfg *pSysPara = pGetCsgCfg();
	uint32 dwFileLen=sizeof(TCsgCfg);

	dwFileLen = (dwFileLen/(128*1024) + 1)*(128*1024); //128K倍数
	GetFileFullName(FILE_SYSPARA,iszName);
	if(!FileGetInfo(iszName,&FI))
		FI.FileLen	= 0;
	if(FI.FileLen != dwFileLen)
		CreateFixed(iszName,dwFileLen);

	FR.iszName	= iszName;
	FR.idwOffset= 0;
	FR.ipvBuf	= pSysPara;
	FR.idwBufLen= sizeof(TCsgCfg);
	FileRead(&FR);
	if((pSysPara->dwImagicB != 0x12345678)
		||(pSysPara->dwImagicE != 0x87654321))
	{
		memset(pSysPara,0,sizeof(TCsgCfg));
	}
	yx_dataInit();
}

void saveSysPara(void)
{//将数据保存到文件中
	TFileWrite FW;
	char iszName[120]={0};
	uint32 dwFileLen = sizeof(TCsgCfg);
	TCsgCfg *pSysPara = pGetCsgCfg();

	GetFileFullName(FILE_SYSPARA,iszName);
	pSysPara->dwImagicB = 0x12345678;
	pSysPara->dwImagicE = 0x87654321;
	FW.iszName	= iszName;
	FW.idwOffset= 0;
	FW.ipvBuf	= pSysPara;
	FW.idwBufLen= dwFileLen;
	FileWrite(&FW);
}

void InitOTPCfg(void)
{
	char iszName[120]={0};
	TFileInfo FI;
	TFileRead FR;
	TOTPCfg *pCfg = pGetOTPCfg();
	uint32 dwFileLen=sizeof(TOTPCfg);

	dwFileLen = (dwFileLen/(128*1024) + 1)*(128*1024); //128K倍数
	GetFileFullName(FILE_OTP_CFG,iszName);
	if(!FileGetInfo(iszName,&FI))
		FI.FileLen	= 0;
	if(FI.FileLen != dwFileLen)
		CreateFixed(iszName,dwFileLen);

	FR.iszName	= iszName;
	FR.idwOffset= 0;
	FR.ipvBuf	= pCfg;
	FR.idwBufLen= sizeof(TOTPCfg);
	FileRead(&FR);
	if((pCfg->dwImagicB != 0x12345678)
		||(pCfg->dwImagicE != 0x87654321))
	{
		memset(pCfg,0,sizeof(TOTPCfg));
	}
	else
	{
		//初始化资产号是否存在数据中心
		uint8 buf[25];
		BOOL bSet=TRUE;

		memset(buf,0,sizeof(buf));
		if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0000B03,(uint8 *)buf,sizeof(buf)))
		{
			if((memcmp(pCfg->sys_assetnumer,buf,sizeof(pCfg->sys_assetnumer)) == 0)&&(strlen((char *)buf) == sizeof(pCfg->sys_assetnumer)))
				bSet = FALSE;
		}
		if(bSet)
			db_WriteNormalData(0,0x04,0xE0000B03,pCfg->sys_assetnumer,sizeof(pCfg->sys_assetnumer));
	}
}

void saveOTPCfg(void)
{//将数据保存到文件中
	TFileWrite FW;
	char iszName[120]={0};
	uint32 dwFileLen = sizeof(TOTPCfg);
	TOTPCfg *pCfg = pGetOTPCfg();

	GetFileFullName(FILE_OTP_CFG,iszName);
	pCfg->dwImagicB = 0x12345678;
	pCfg->dwImagicE = 0x87654321;
	FW.iszName	= iszName;
	FW.idwOffset= 0;
	FW.ipvBuf	= pCfg;
	FW.idwBufLen= dwFileLen;
	FileWrite(&FW);
}


static void _load_dbc_normal_Real(DBC_READDATA_T *pdbRd)
{//加载实时数据
	uint8 Buf[2048];
	uint16 maxlen = sizeof(Buf);
	uint8  data[14];
	memset(Buf,0,sizeof(Buf));
	
	if(dataCenter_ReadNormalData(pdbRd,Buf,maxlen))
	{
		DBC_READDATA_RESP_T *pNormal = (DBC_READDATA_RESP_T *)Buf;
		if (pNormal->arrynum)
		{
			switch(pdbRd->dataid)
			{
			case 0x040005FF:
				if (pNormal->dataitem.datalen < 14)
					return;
				memcpy(data,pNormal->dataitem.databuf,min(sizeof(data),pNormal->dataitem.datalen));
				//A相
				JCSetRealStatus(BIT0,data[6],FALSE);
				//B相
				JCSetRealStatus(BIT1,data[8],FALSE);
				//C相
				JCSetRealStatus(BIT2,data[10],FALSE);
				//逆相序
				JCSetRealStatus(0,data[12],TRUE);
				break;
			default:
				break;
			}
		}
	}
}

static void _load_dbc_normal_para(DBC_READDATA_T *pdbRd)
{//加载普通型参数
	TFunction_dataset ds;
	uint8 Buf[2048];
    uint32 dataid=0;
	uint16 maxlen = sizeof(Buf);

	memset(Buf,0,sizeof(Buf));

	dataid = pdbRd->dataid;

	if( !sys_GetDataIdInfo(dataid,&ds) )
		return;

	if(dataCenter_ReadNormalData(pdbRd,Buf,maxlen))
	{
		DBC_READDATA_RESP_T *pNormal = (DBC_READDATA_RESP_T *)Buf;
		if(pNormal->arrynum)
			sys_MemParaWrite(0,pNormal->dataitem.dataid,&ds,pNormal->dataitem.databuf,pNormal->dataitem.datalen);
	}
}

static void _load_dbc_record_para(DBC_READRECORDBEGIN_T *pdbRecord)
{//加载记录型参数
	TFunction_dataset ds;
	uint8 Buf[2048];
    uint32 i,id,dataid=0;
	uint16 maxlen = sizeof(Buf);

	if(pdbRecord->choice == 5)
		dataid = pdbRecord->tm_from;
	else
	{
		if(pdbRecord->idnum == 0)
			return;
		dataid = pdbRecord->dataids[0];
	}
	if( !sys_GetDataIdInfo(dataid,&ds) )
		return;

	maxlen = sizeof(Buf);
	memset(Buf,0,maxlen);
	if(DBC_ERR_SUCCESS == dataCenter_ReadRecordBegin(pdbRecord,Buf,&maxlen))
	{
		DBC_READRECORDBEGIN_RESP_T *pRecord = (DBC_READRECORDBEGIN_RESP_T *)Buf;
		DBC_READRECORDSTEP_T *pstep = (DBC_READRECORDSTEP_T *)Buf;
		DBC_RECORD_RESP_T *pItem = &pRecord->dataitem;

		if(pRecord->dbhandle[0])
		{
			char szHandle[20] = {0};
			uint16 totalnum = pRecord->recordcount;
			uint16 currtnum = pRecord->currentnum;
			uint8 *pNextBuf=NULL;

			for(i=0; i<pRecord->arrynum; i++)
			{
				sys_MemParaWrite(pItem->metid,pItem->dataid,&ds,pItem->databuf,pItem->datalen);
				pNextBuf = (uint8*)((pItem->datalen) ? (&pItem->databuf + pItem->datalen) : (&pItem->databuf + 1));
				pItem = (DBC_RECORD_RESP_T *)pNextBuf;
			}
			memcpy(szHandle,pRecord->dbhandle,sizeof(pRecord->dbhandle));
			while(currtnum < totalnum)
			{
				maxlen = sizeof(Buf);
				memset(Buf,0,maxlen);
				pItem = &pstep->dataitem;
				if(DBC_ERR_SUCCESS != dataCenter_ReadRecordStep(szHandle,Buf,&maxlen))
					break;
				currtnum += pstep->arrynum;
				for(i=0; i<pstep->arrynum; i++)
				{
					sys_MemParaWrite(pItem->metid,pItem->dataid,&ds,pItem->databuf,pItem->datalen);
					pNextBuf = (uint8*)((pItem->datalen) ? (&pItem->databuf + pItem->datalen) : (&pItem->databuf + 1));
					pItem = (DBC_RECORD_RESP_T *)pNextBuf;
				}
				if(pstep->arrynum == 0)
					break;
			}
			dataCenter_ReadRecordEnd(szHandle,Buf,maxlen);

			{//
				if(pdbRecord->choice == 5)
				{
					id = pdbRecord->tm_from;
					for(;id<pdbRecord->tm_to;id++)
					{
						cache_add_dataid(ds.data_type,0,id);
					}
				}
				else
					cache_add_dataid(ds.data_type,0,dataid);
			}
		}
	}
	else
	{//未设置过参数
		if(pdbRecord->choice == 5)
		{
			id = pdbRecord->tm_from;
			for(;id<pdbRecord->tm_to;id++)
			{
				cache_add_dataid(ds.data_type,0,id);
			}
		}
		else
			cache_add_dataid(ds.data_type,0,dataid);
	}
}

static void _load_dbc_jc_para(void)
{//加载交采测量点参数
	DBC_READDATA_T dbRd;
	uint32 paraIds[]={0xE000018F,0xE080010F,0xE0800200,0xE0800201,0xE0800202,0xE0800203,0xE0800205,0xE0800206,0xE0800207,0xE0800208,0xE0800209,0xE080020A, \
		0xE080020B,0xE080020C,0xE080020D,0xE080020E};
	uint8 i;
	for(i=0; i<ArraySize(paraIds); i++)
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,paraIds[i]);
		_load_dbc_normal_para(&dbRd);
	}	
}

///////////////////////////////////////////////////////////////
//	函 数 名 : LoadDbasePara
//	函数功能 : 从数据库中将部分参数更新回来
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月24日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void LoadDbasePara(void)
{
	DBC_READDATA_T dbRd;
	DBC_READRECORDBEGIN_T dbRec;
	
	//1、加载地址、通讯参数
	SET_DBC_ReadData_T(&dbRd,0,0x04,0xE000012F);
	_load_dbc_normal_para(&dbRd);
	SET_DBC_ReadData_T(&dbRd,0,0x04,0xE000010F);
	_load_dbc_normal_para(&dbRd);
	//TODO
    SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000150);
	_load_dbc_normal_para(&dbRd); 
	SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000151);
	_load_dbc_normal_para(&dbRd);
	SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000152);
	_load_dbc_normal_para(&dbRd);
	//2、加载测量点参数
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,4,0,CSG_MAX_MP_NUM,0,0xE080000F);
	_load_dbc_record_para(&dbRec);
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,4,0,CSG_MAX_MP_NUM,0,0xE080001F);
	_load_dbc_record_para(&dbRec);
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,4,0,CSG_MAX_MP_NUM,0,0xE080002F);
	_load_dbc_record_para(&dbRec);
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,4,0,CSG_MAX_MP_NUM,0,0xE0800050);
	_load_dbc_record_para(&dbRec);
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,4,0,CSG_MAX_MP_NUM,0,0xE0800051);
	_load_dbc_record_para(&dbRec);
	//3、加载任务参数（普通、中继、表端）
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,5,0xE0000301,0xE00003FE,0,0);
	_load_dbc_record_para(&dbRec);
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,5,0xE0000401,0xE00004FE,0,0);
	_load_dbc_record_para(&dbRec);
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,5,0xE0001501,0xE00015FE,0,0);
	_load_dbc_record_para(&dbRec);
	//4、加载抄表通道配置参数
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,5,0xE0000200,0xE0000220,0,0);
	_load_dbc_record_para(&dbRec);
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,5,0xE0000230,0xE0000250,0,0);
	_load_dbc_record_para(&dbRec);
	//5、加载电能表数据分级参数
	SET_DBC_ReadRecord_T(&dbRec,0,0x04,4,1,33,0,0xE000FF00);
	_load_dbc_record_para(&dbRec);
	//6、加载交采测量点参数
    _load_dbc_jc_para();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : LoadDbaseReal
//	函数功能 : 从数据库中将状态字取出
//	处理过程 :
//	备    注 :
//	作    者 : 
//	时    间 : 
//	返 回 值 : 
//	参数说明 : 
///////////////////////////////////////////////////////////////
void LoadDbaseReal(void)
{
	DBC_READDATA_T dbRd;

	//1、加载状态字
	SET_DBC_ReadData_T(&dbRd,0,0x0C,0x040005FF);
	_load_dbc_normal_Real(&dbRd);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : InitDiffPara
//	函数功能 : 差动配置参数初始化
//	处理过程 :
//	备    注 :
//	作    者 : ZhangShun
//	时    间 : 2025年03月15日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void InitDiffPara(void)
{
	DBC_READDATA_T dbRds[DBC_MAX_READ_NUM]={0};
	uint8 *pData;
	uint8 byI;
	uint8 i,j,readnum=0;
	uint32 dataid;
	TCsgCfg *pSysPara;
	TCSG_E0000800 *pCSG_E0000800;
	TCSG_E0000801 *pCSG_E0000801;
	TCSG_E00008FE *pCSG_E00008FE;

	pData = MemAlloc(4096);
	if (pData)
	{
		pSysPara = pGetCsgCfg();
		memset(&pSysPara->DiffCfg,0,sizeof(TDiffCfg));
		if (sys_CSGxxParaRead(0,0xE0000800,pData,4096) == CSG_PARAM_SUCCESS)
		{
			pCSG_E0000800 = (TCSG_E0000800 *)pData;
			pSysPara->DiffCfg.byNum = pCSG_E0000800->num;
		}
		if (sys_CSGxxParaRead(0,0xE00008FE,pData,4096) == CSG_PARAM_SUCCESS)
		{
			pCSG_E00008FE = (TCSG_E00008FE *)pData;
			memcpy(pSysPara->DiffCfg.byTag,pCSG_E00008FE->arrDiffTag,sizeof(pSysPara->DiffCfg.byTag));
		}
		for(i=0; i<MAX_DIFF_NUM; i++)
		{
			dataid = 0xE0000801 + i;
			SET_DBC_ReadData_T(&dbRds[readnum],0,0x04,dataid);
			readnum++;
			if((readnum >= DBC_MAX_READ_NUM) || (i == (MAX_DIFF_NUM-1)))
			{
				if(dataCenter_mult_ReadNormalData(&dbRds[0],readnum,pData,4096))
				{
					DBC_READDATA_RESP_T *presp = (DBC_READDATA_RESP_T *)pData;
					DBC_NORMDATA_RESP_T *pNormal = (DBC_NORMDATA_RESP_T *)&presp->dataitem;
					for(j=0; j<presp->arrynum; j++)
					{
						if(pNormal->datalen)
						{
							pCSG_E0000801 = (TCSG_E0000801 *)pNormal->databuf;
							byI = LLBYTE(pNormal->dataid) - 1;
							if (byI < ArraySize(pSysPara->DiffCfg.DiffRule))
							{
								pSysPara->DiffCfg.DiffRule[byI].dwDI = pCSG_E0000801->dwDI;
								pSysPara->DiffCfg.DiffRule[byI].wMPNo[0] = WBcd2Bin(pCSG_E0000801->wMPNo[0]);
								pSysPara->DiffCfg.DiffRule[byI].wMPNo[1] = WBcd2Bin(pCSG_E0000801->wMPNo[1]);
								pSysPara->DiffCfg.DiffRule[byI].dwMM = (uint32)(Bcd2Bin(pCSG_E0000801->arrDifAlmAbs[0])+Bcd2Bin(pCSG_E0000801->arrDifAlmAbs[1])*100+Bcd2Bin(pCSG_E0000801->arrDifAlmAbs[2])*10000);
								pSysPara->DiffCfg.DiffRule[byI].wRR = WBcd2Bin(pCSG_E0000801->wDiffRateAlmThreshold);
								pSysPara->DiffCfg.DiffRule[byI].wSS = WBcd2Bin(pCSG_E0000801->wDiffRateAlmRecThreshold);
								diffAlarmJcInit(byI,pSysPara->DiffCfg.DiffRule[byI].dwDI);
							}
							pNormal = (DBC_NORMDATA_RESP_T *)((uint8*)pNormal + sizeof(DBC_NORMDATA_RESP_T) + pNormal->datalen - 1);
						}
						else
							pNormal = (DBC_NORMDATA_RESP_T *)((uint8*)pNormal + sizeof(DBC_NORMDATA_RESP_T));
					}
				}	
				readnum = 0;
			}
		}
		MemFree(pData);
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : InitOverLoadPara
//	函数功能 : 负荷过载参数初始化
//	处理过程 :
//	备    注 :
//	作    者 : Wangyl
//	时    间 : 2026年01月21日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void InitOverLoadPara(void)
{
	uint8 *pData;
	TCsgCfg *pSysPara;
	TCSG_E0000180 *pCSG_E0000180;
	TCSG_E0000181 *pCSG_E0000181;
	TCSG_E0800105 *pCSG_E0800105;
	TCSG_E0800106 *pCSG_E0800106;

	pData = MemAlloc(4096);
	if (pData)
	{
		pSysPara = pGetCsgCfg();
		if (sys_CSGxxParaRead(0,0xE0000180,pData,4096) == CSG_PARAM_SUCCESS)
		{
			pCSG_E0000180 = (TCSG_E0000180 *)pData;
			pSysPara->OverLoadCfg.active_time = Bcd2Bin(*pCSG_E0000180);
		}
		else
			pSysPara->OverLoadCfg.active_time = 0;

		if (sys_CSGxxParaRead(0,0xE0000181,pData,4096) == CSG_PARAM_SUCCESS)
		{
			pCSG_E0000181 = (TCSG_E0000181 *)pData;
			pSysPara->OverLoadCfg.recover_time = Bcd2Bin(*pCSG_E0000181);
		}
		else
			pSysPara->OverLoadCfg.recover_time = 0;

		if (sys_CSGxxParaRead(0,0xE0800105,pData,4096) == CSG_PARAM_SUCCESS)
		{
			pCSG_E0800105 = (TCSG_E0800105 *)pData;
			pSysPara->OverLoadCfg.active_limit= WBcd2Bin(*pCSG_E0800105);
		}
		else
			pSysPara->OverLoadCfg.active_limit = 0;

		if (sys_CSGxxParaRead(0,0xE0800106,pData,4096) == CSG_PARAM_SUCCESS)
		{
			pCSG_E0800106 = (TCSG_E0800106 *)pData;
			pSysPara->OverLoadCfg.recover_limit = WBcd2Bin(*pCSG_E0800106);
		}
		else
			pSysPara->OverLoadCfg.recover_limit = 0;

		MemFree(pData);
	}
}

#ifdef FUNC_VPP
static void _user_dicVpp_unit(uint8 step,uint8 afn)
{
	DBC_ADDUSERDIC_T userDic[35];
	uint8 size=0;
	uint8 i,maxIndex;
	uint32 dataId=0;

	if(step == 0)
	{
		i=0;
		maxIndex = 29;
		dataId = 0x02250100;
	}
	else if(step == 1)
	{
		i=0;
		maxIndex = 34;
		dataId = 0x02250200;
	}
	else if(step == 2)
	{
		i=0;
		maxIndex = 34;
		dataId = 0x02250300;
	}
	else if(step == 3)
	{
		i=0;
		maxIndex = 34;
		dataId = 0x02250700;
	}
	else
		return;
	if(maxIndex>ArraySize(userDic))
	{
		app_Trace("user dir data place over max");
		return;
	}
	for (;i<maxIndex;i++)
	{
		userDic[i].afn = afn;
		userDic[i].dataid = dataId+i;
		userDic[i].maxmetidnum = CSG_MAX_MP_NUM;
		if(afn == 0x0C)
		{
			userDic[i].maxsavenum = 1;
			userDic[i].idclass = 30;
		}
		else
		{
			userDic[i].maxsavenum = 90;
			userDic[i].idclass = 41;
		}
		userDic[i].exattr=0;
		size++;
	}
	dataCenter_AddUserDic(userDic,size,NULL,0);
}

static void _user_dicVpp_block(void)
{
	DBC_ADDUSERDIC_T userDic[6];
	uint8 i;

	for (i=0;i<6;i++)
	{
		userDic[i].afn = 0x0D;
		userDic[i].dataid = 0x022502FF+i*0x100;
		userDic[i].maxmetidnum = CSG_MAX_MP_NUM;
		userDic[i].maxsavenum = 90;
		userDic[i].idclass = 41;
		userDic[i].exattr=0;
	}
	dataCenter_AddUserDic(userDic,7,NULL,0);
}

static void _user_dir(void)
{
	uint8 i;

	for (i=0;i<4;i++)
	{
		_user_dicVpp_unit(i,0x0D);
	}
	for (i=1;i<4;i++)
	{
		_user_dicVpp_unit(i,0x0C);
	}
	_user_dicVpp_block();
}

#endif

#ifdef FUNC_FLEXIBLE_CTRL
static void _flexible_ari(void)
{
	DBC_ADDUSERDIC_T userDic[10];
	uint8 i,index=0;
	
	for (i=0;i<2;i++)
	{
		userDic[index].afn = 0x0D;
		userDic[index].dataid = 0x08000201+i*0x10;
		userDic[index].maxmetidnum = CSG_MAX_MP_NUM;
		userDic[index].maxsavenum = 90;
		userDic[index].idclass = 41;
		userDic[index].exattr=0;
		index++;
	}

	for (i=0;i<7;i++)
	{
		userDic[index].afn = 0x0D;
		userDic[index].dataid = 0x08000401+i;
		userDic[index].maxmetidnum = CSG_MAX_MP_NUM;
		userDic[index].maxsavenum = 90;
		userDic[index].idclass = 41;
		userDic[index].exattr=0;
		index++;
	}
	dataCenter_AddUserDic(userDic,index,NULL,0);
}

static void _flexible_cn(void)
{
	DBC_ADDUSERDIC_T userDic[11];
	uint8 i,index=0;
	
	for (i=0;i<4;i++)
	{
		userDic[index].afn = 0x0D;
		userDic[index].dataid = 0x00E00001+i;
		userDic[index].maxmetidnum = CSG_MAX_MP_NUM;
		userDic[index].maxsavenum = 90;
		userDic[index].idclass = 41;
		userDic[index].exattr=0;
		index++;
	}
	
	for (i=0;i<2;i++)
	{
		userDic[index].afn = 0x0D;
		userDic[index].dataid = 0x00E00201+i;
		userDic[index].maxmetidnum = CSG_MAX_MP_NUM;
		userDic[index].maxsavenum = 90;
		userDic[index].idclass = 41;
		userDic[index].exattr=0;
		index++;
	}

	for (i=0;i<3;i++)
	{
		userDic[index].afn = 0x0D;
		userDic[index].dataid = 0x00E00205+i;
		userDic[index].maxmetidnum = CSG_MAX_MP_NUM;
		userDic[index].maxsavenum = 90;
		userDic[index].idclass = 41;
		userDic[index].exattr=0;
		index++;
	}
	for (i=0;i<2;i++)
	{
		userDic[index].afn = 0x0D;
		userDic[index].dataid = 0x00E00102+i*2;
		userDic[index].maxmetidnum = CSG_MAX_MP_NUM;
		userDic[index].maxsavenum = 90;
		userDic[index].idclass = 41;
		userDic[index].exattr=0;
		index++;
	}
	dataCenter_AddUserDic(userDic,index,NULL,0);
}
#endif

static void _default_userDic(void)
{
	dataCenter_AddUserDic(user_dic_afn04,(uint8)ArraySize(user_dic_afn04),NULL,0);
	dataCenter_AddUserDic(user_dic_afn0d,(uint8)ArraySize(user_dic_afn0d),NULL,0);
//	dataCenter_AddUserDic(user_dic_acmeter,(uint8)ArraySize(user_dic_acmeter),NULL,0);
#ifdef FUNC_VPP
	_user_dir();
#endif
#ifdef FUNC_FLEXIBLE_CTRL
	_flexible_ari();
	_flexible_cn();
#endif
}

void VerCheck(void)
{//版本变更检查
	DBC_WRITEDATA_T dbWr;
	DBC_READDATA_T dbRd;
	DBC_READDATA_RESP_T *pNormal;
	uint8 verbuf_old[64] = {0};
	uint8 verbuf_new[6] = {0};
	BOOL bRc = FALSE;
    uint32 dwVersion = (uint32)ASCII2INTEX(APP_VERSION,strlen(APP_VERSION));
	
	memcpy(verbuf_new,(uint8*)&dwVersion,sizeof(uint32));
	SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000B01);
    if( dataCenter_ReadNormalData(&dbRd, verbuf_old, sizeof(verbuf_old)) )
	{
		pNormal = (DBC_READDATA_RESP_T *)verbuf_old;
		if(pNormal->dataitem.datalen != 6)
			bRc = TRUE;
		else if(memcmp(pNormal->dataitem.databuf,verbuf_new,6) != 0)
			bRc = TRUE;
	}
	else
		bRc = TRUE;
	if(bRc)
	{//变更
#if(MUSER == MAR_YUN_NAN)
		InitTaskParas(FALSE);
		os_Sleep(100);
		InitTaskParas(FALSE);
#elif (MUSER == MAR_SHEN_ZHEN)
		{
#if(APP_SEL == APP_JZQ)
			DBC_WRITEDATA_T dbWrArry[2];
			TCSG_E0800032 tbc;
			TCSG_E000120C tctl;
			uint8 arrynum=0;

			tbc.bc_fun = 1;
			tbc.bb_cycle = MW(0,0x15);
			dbWrArry[arrynum].metid = 0;
			dbWrArry[arrynum].afn = 0x04;
			dbWrArry[arrynum].dataid = 0xE0800032;
			dbWrArry[arrynum].datalen = sizeof(TCSG_E0800032);
			dbWrArry[arrynum].pdatabuff = (uint8*)&tbc;
			arrynum++;

			//曲线采集完整率保障模式功能控制参数
			tctl.data_yy = 0x01;
			tctl.func_zz = 0x01;
			dbWrArry[arrynum].metid = 0;
			dbWrArry[arrynum].afn = 0x04;
			dbWrArry[arrynum].dataid = 0xE000120C;
			dbWrArry[arrynum].datalen = sizeof(TCSG_E000120C);
			dbWrArry[arrynum].pdatabuff = (uint8*)&tctl;
			arrynum++;
			dataCenter_mult_WriteNormalData(dbWrArry,arrynum,NULL,0);
#elif(APP_SEL == APP_FK)
			if(0x010040 == dwVersion)
			{//更新删除		
				AddDefaultTask(0,FALSE);
				AddDefaultTask(1,FALSE);
				AddDefaultTask(2,FALSE);
				AddDefaultTask(3,FALSE);
				app_Trace("delete default task !!");
			}
#endif
			app_Trace("version change !!!");
		}
#elif (MUSER == MAR_GUANG_ZHOU)
#if(APP_SEL == APP_JZQ)
		if (0x010080 == dwVersion)
		{
			TCSG_E00001A0 t2;
			t2.curRange = 0x95;
			t2.curTime = 0x01;
			t2.lastRange[0] = 0;
			t2.lastRange[1] = 0x02;
			t2.lastRange[2] = 0;
			sys_CSGxxParaWrite(0,0xE00001A0,(uint8*)&t2,sizeof(TCSG_E00001A0));
		}
#ifdef FUNC_LVTS
		if (0x010090 == dwVersion)
		{//初始化分支测量点
			init_Fz_meterParam();
		}
#endif
#elif(APP_SEL == APP_FK)
		if (0x010090 == dwVersion)
		{//广州更新1分钟任务参数
			_init_taskcfg_guangzhou();
		}
#endif
#endif

#if(APP_SEL == APP_STTU)
#if(MUSER == MAR_GUANG_DONG)
		if(0x010030 == dwVersion)
		{//数据共享导致数据中心异常，此处关闭数据共享
			uint8 dataShare = 1;

			SET_DBC_WriteData_T(&dbWr,0,4,0xEFFFFFF6,1,&dataShare);
			dataCenter_WriteNormalData(&dbWr,NULL,0);
		}

// #ifdef FUNC_TWOWAY_INTERACTION
// 		_init_twoway_interact_task();//双向互动任务
// #endif
		/*if(0x010050 == dwVersion)
		{//广东现场临时测试使用
			_init_taskcfg_E1009D00();
		}*/
#endif
#endif

#ifdef FUNC_DATASHARE //清模型，清设备注册标志
		del_pdshare_model(FALSE);
		clear_meterdev_flag();
#endif

	SET_DBC_WriteData_T(&dbWr,0,4,0xE0000B01,6,verbuf_new);
	dataCenter_WriteNormalData(&dbWr,NULL,0);
	app_Trace("Version change to %d",dwVersion);
	}
}

static void _system_check(void)
{
	//版本变更检查
	VerCheck();
	//重置部分任务时间，重新执行
    task_check_clear_startup();  
	{//删除文件（老程序创建，已不使用）
		char szName[120]={0};
		
		GetFileFullName("taskrun.dat",szName);
		if(FileIsExist(szName))
			FileDelete(szName);
	}
}

void InitSystem(void)
{
	TCsgCfg *pSys=pGetCsgCfg();
	uint32 dwOffset=0;

	InitHisBuf();
//	InitSysData(); //放到前面初始化
	InitAlm();
	//检查参数缓冲区大小
    dwOffset = sys_GetDataIdOffset(PARA_SYS0,UNLIGAL_DI);
	if(dwOffset >= (uint32)(sizeof(pSys->BaseBuffer) - 2048))
	{
		app_Trace("buffer len warning %d / %d !!!",dwOffset,sizeof(pSys->BaseBuffer)); 
	}
	//加载文件参数
	InitSysPara();
	InitOTPCfg();
	//加载数据库参数
	LoadDbasePara();
	//测量点数据初始化
	mpDataInit();
	ccoInfoInit();
	InitCSGTaskData();
	InitTaskRunInfo();
	ctrlInit();
	//初始化实时数据
	LoadDbaseReal();
	//检查默认配置任务
	DefTaskCheck(TRUE);
	//添加默认字典
	_default_userDic();
	//加载差动配置参数
	InitDiffPara();
	//加载负荷过载参数
	InitOverLoadPara();
	//系统启动过程中，一些必要检查
	_system_check();
	//端口授权
	init_safeMonitor();
}

static int _AddPort(uint32 dwPortID,UCommInfo *pComInfo)
{
int nPortNo=(int)wPortNum;
TPort *pPort;

	if(NULL == gpPorts)
		return -1;
	if(wPortNum >= MAX_VPORT_NUM )
		return -1;
	pPort	= &gpPorts[wPortNum];
	wPortNum++;
	pPort->wPortType= HIWORD(dwPortID);
	pPort->wPortNo	= LOWORD(dwPortID);
	memcpy(&pPort->Info,pComInfo,sizeof(UCommInfo));
	return nPortNo;
}

uint8 GetGlobalPortIndex(uint32 dwPortID)
{
	uint8 i;
	for(i=0; i<MAX_VPORT_NUM; i++)
	{
		if((gpPorts[i].wPortType == HIWORD(dwPortID))
			&& (gpPorts[i].wPortNo == LOWORD(dwPortID)))
		{
			return i;
		}
	}
	return 0xFF;
}

static BOOL _GetDeviceCfg(uint32 dwDevID,TDeviceCfg *pCfg)
{
	return FALSE;
}

static uint32 _GetRealDevNum(uint32 dwPortID)
{//根据端口ID获得该端口下所挂设备的个数
	return 1;
}

static BOOL _GetRealDev(uint32 dwPortID,uint32 dwNo,uint32 *pdwDevID)
{//根据端口ID获得该端口下第dwNo个设备信息
	return FALSE;
}

void installRS485Tasks(void)
{//485端口安装采集任务
	TTKI tki;
	uint32 dwPortID;
	TPort *pPort;
	UCommInfo info;
	TMasterPara *pPara;
	int nPortNo;
	uint8 i;
	char szName[32]={0};
	uint8 Rs485NoArry[]={1,2,4,5,6,7};

	for(i=0;i<ArraySize(Rs485NoArry);i++)
	{
		memset(&info,0,sizeof(info));
		dwPortID	= MDW2(PORT_SERIAL,Rs485NoArry[i]);
		info.Serial.byCharSize	= 8;
		info.Serial.dwBaud		= 9600;
		info.Serial.dwFlags		= 0x20;
#if(!MOS_MSVC)
		info.Serial.byType		= MT_UART_MANG;
#endif
#if(MOS_MSVC)
		info.Serial.byType = MT_UART_MANG;
#endif
		info.Serial.fGetSerDevName = NULL;
		info.Serial.byMode = MODE_MASTER; //主模式
		nPortNo		= _AddPort(dwPortID,&info);
		if(nPortNo >= 0)
		{
			tki.bNoDetached	= NO;
			tki.ifTaskEntry	= (FV_H)TK_BaseMaster;
			tki.iPri		= TP_NORMAL;
			tki.idwStackSize= 0x30000;
			tki.iArg		= (HPARA)(size_t)nPortNo;
			sprintf(szName,"Master%d",Rs485NoArry[i]);
			tki.iszName		= szName;
			pPara	= MemAlloc(sizeof(TMasterPara));
			// 			pPara->wUsrType		= gVars.byUsrType;
			pPara->fGetGyInfo	= (FB_DH)GetMGyInfo;
			pPara->fGetDeviceCfg= (FB_DH)_GetDeviceCfg;
			pPara->fGetRealDevNum= _GetRealDevNum;
			pPara->fGetRealDev	= (FB_DDH)_GetRealDev;
			// 			pPara->wMaxDevNum	= MAX_MP_RS485;
			pPort	= pGetPort((uint8)nPortNo);
			pPort->hPara	= pPara;
			os_tkInstall(&tki);
		}
	}
}

void installPlcTasks(void)
{//载波端口安装采集任务
	TTKI tki;
	uint32 dwPortID;
	TPort *pPort;
	UCommInfo info;
	TMasterPara *pPara;
	int nPortNo;
	char szName[32]={0};

	dwPortID	= MDW2(PORT_SERIAL,PORT_PLC_NO);
	memset(&info,0,sizeof(info));
	info.Serial.byCharSize	= 8;
	info.Serial.dwBaud		= 9600;
	info.Serial.dwFlags		= 0x20;
#if(!MOS_MSVC)
	info.Serial.byType		= MT_UART_MANG;
#endif
#if(MOS_MSVC)
	info.Serial.byType = MT_UART_MANG;
#endif
	info.Serial.fGetSerDevName = NULL;
	info.Serial.byMode = MODE_MASTER; //主模式
	nPortNo		= _AddPort(dwPortID,&info);
	if(nPortNo >= 0)
	{
		tki.bNoDetached	= NO;
		tki.ifTaskEntry	= (FV_H)TK_BaseMaster;
		tki.iPri		= TP_NORMAL;
		tki.idwStackSize= 0x30000;
		tki.iArg		= (HPARA)(size_t)nPortNo;
		sprintf(szName,"Master%d",PORT_PLC_NO);
		tki.iszName		= szName;
		pPara	= MemAlloc(sizeof(TMasterPara));
		// 			pPara->wUsrType		= gVars.byUsrType;
		pPara->fGetGyInfo	= (FB_DH)GetMGyInfo;
		pPara->fGetDeviceCfg= (FB_DH)_GetDeviceCfg;
		pPara->fGetRealDevNum= _GetRealDevNum;
		pPara->fGetRealDev	= (FB_DDH)_GetRealDev;
		// 			pPara->wMaxDevNum	= MAX_MP_RS485;
		pPort	= pGetPort((uint8)nPortNo);
		pPort->hPara	= pPara;
		os_tkInstall(&tki);
	}
}

#ifdef FUNC_LVTS
void installFZTasks(void)
{//分支端口安装采集任务
	TTKI tki;
	uint32 dwPortID;
	TPort *pPort;
	UCommInfo info;
	TMasterPara *pPara;
	int nPortNo;
	uint8 i;
	char szName[32]={0};
	uint8 FZNoArry[]={PORT_FZ1_NO,PORT_FZ2_NO,PORT_FZ3_NO};

	for(i=0;i<ArraySize(FZNoArry);i++)
	{
		memset(&info,0,sizeof(info));
		dwPortID	= MDW2(PORT_SERIAL,FZNoArry[i]);
		info.Serial.byCharSize	= 8;
		info.Serial.dwBaud		= 9600;
		info.Serial.dwFlags		= 0x20;
#if(!MOS_MSVC)
		info.Serial.byType		= MT_UART_MANG;
#else
		info.Serial.byType = MT_UART_MANG;
#endif
		info.Serial.fGetSerDevName = NULL;
		info.Serial.byMode = MODE_MASTER; //主模式
		nPortNo		= _AddPort(dwPortID,&info);
		if(nPortNo >= 0)
		{
			tki.bNoDetached	= NO;
			tki.ifTaskEntry	= (FV_H)TK_BaseMaster;
			tki.iPri		= TP_NORMAL;
			tki.idwStackSize= 0x30000;
			tki.iArg		= (HPARA)(size_t)nPortNo;
			sprintf(szName,"Master%d",FZNoArry[i]);
			tki.iszName		= szName;
			pPara	= MemAlloc(sizeof(TMasterPara));
			// 			pPara->wUsrType		= gVars.byUsrType;
			pPara->fGetGyInfo	= (FB_DH)GetMGyInfo;
			pPara->fGetDeviceCfg= (FB_DH)_GetDeviceCfg;
			pPara->fGetRealDevNum= _GetRealDevNum;
			pPara->fGetRealDev	= (FB_DDH)_GetRealDev;
			// 			pPara->wMaxDevNum	= MAX_MP_RS485;
			pPort	= pGetPort((uint8)nPortNo);
			pPort->hPara	= pPara;
			os_tkInstall(&tki);
		}
	}
}
#endif

void _installMasterTasks(void)
{
	installRS485Tasks();
	installPlcTasks();
#ifdef FUNC_LVTS
	installFZTasks();
#endif
}

static BOOL _GetRS232DevName(uint32 dwPortNo,HPARA hName)
{
#if(MOS_MSVC)
	sprintf((char*)hName,"/dev/ttyS7");
#else
	sprintf((char*)hName,"uart232");
#endif
	return TRUE;
}

static void _InitSlavePara(TPort *pPort,TSlavePara *pPara)
{
	memset(pPara,0,sizeof(TSlavePara));
	pPara->fGetGyInfo	= (FB_DH)GetSGyInfo;
	if((pPort->wPortNo == PORT_N01_NO) || (pPort->wPortNo == PORT_N02_NO))
	{//拨号网络
		pPara->fAddSta	= (FV_DD)sys_AddSta;
	}
}

static void _startSlaveTask(char *szTaskName,HPARA hPara)
{
	TTKI tki={0};

	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_CSG2019;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x40000;
	tki.iArg		= hPara;
	tki.iszName		= szTaskName;
	os_tkInstall(&tki);
}

void _installSlaveTasks(void)
{
	uint32 dwPortID;
	TSlavePara *pPara;
	TPort *pPort;
	UCommInfo info;
	int i,nPortNo;

	//启动终端RS485-3维护口
	dwPortID	= MDW2(PORT_SERIAL,PORT_RS3_NO);
	memset(&info,0,sizeof(info));
	info.Serial.byType		= MT_UART_MANG;
	info.Serial.byCharSize	= 8;
	info.Serial.dwBaud		= 9600;
	info.Serial.dwFlags		= 0x20;
	info.Serial.fGetSerDevName = (FB_DH)_GetRS232DevName;
	info.Serial.byMode = MODE_SLAVE; //从模式
	nPortNo		= _AddPort(dwPortID,&info);
	if(nPortNo >= 0)
	{
		pPara	= MemAlloc(sizeof(TSlavePara));
		pPort	= pGetPort((uint8)nPortNo);
		pPort->hPara	= pPara;
		_InitSlavePara(pPort,pPara);
		{
			pPara->gyNum		= 2;
			pPara->gyTab[0]		= 2;//
			pPara->gyTab[1]		= 0;
		}
		pPara->dwTickPeriod	= 0;
		pPara->byRetryNum	= 0;
		pPara->EnUp			= 0;
		_startSlaveTask("Slave485",(HPARA)(size_t)nPortNo);
	}
	//启动蓝牙口
	for(i=0; i<2; i++)
	{
		dwPortID	= MDW2(PORT_SERIAL,9+i);
		memset(&info,0,sizeof(info));
		info.Serial.byType		= MT_UART_MANG;
		info.Serial.byCharSize	= 8;
		info.Serial.dwBaud		= 9600;
		info.Serial.dwFlags		= 0x20;
		info.Serial.fGetSerDevName = NULL;
		info.Serial.byMode = MODE_SLAVE; //从模式
		nPortNo		= _AddPort(dwPortID,&info);
		if(nPortNo >= 0)
		{
			pPara	= MemAlloc(sizeof(TSlavePara));
			pPort	= pGetPort((uint8)nPortNo);
			pPort->hPara	= pPara;
			_InitSlavePara(pPort,pPara);
			{
				pPara->gyNum		= 2;
				pPara->gyTab[0]		= 2;//
				pPara->gyTab[1]		= 0;
			}
			pPara->dwTickPeriod	= 0;
			pPara->byRetryNum	= 0;
			pPara->EnUp			= 0;
			_startSlaveTask("SlaveBLE",(HPARA)(size_t)nPortNo);
		}
	}
	//启动上行端口1
	dwPortID	= MDW2(PORT_SERIAL,11);
	memset(&info,0,sizeof(info));
	info.Serial.byType		= MT_UART_MANG;
	info.Serial.byCharSize	= 8;
	info.Serial.dwBaud		= 9600;
	info.Serial.dwFlags		= 0x20;
	info.Serial.fGetSerDevName = NULL;
	info.Serial.byMode = MODE_SLAVE; //从模式
	nPortNo		= _AddPort(dwPortID,&info);
	if(nPortNo >= 0)
	{
		pPara	= MemAlloc(sizeof(TSlavePara));
		pPort	= pGetPort((uint8)nPortNo);
		pPort->hPara	= pPara;
		_InitSlavePara(pPort,pPara);
		{
			pPara->gyNum		= 2;
			pPara->gyTab[0]		= 2;//
			pPara->gyTab[1]		= 0;
		}
		pPara->dwTickPeriod	= 0;
		pPara->byRetryNum	= 0;
		pPara->EnUp			= 0;
		_startSlaveTask("SlaveN1",(HPARA)(size_t)nPortNo);
	}

	//启动上行端口2
	dwPortID	= MDW2(PORT_SERIAL,12);
	memset(&info,0,sizeof(info));
	info.Serial.byType		= MT_UART_MANG;
	info.Serial.byCharSize	= 8;
	info.Serial.dwBaud		= 9600;
	info.Serial.dwFlags		= 0x20;
	info.Serial.fGetSerDevName = NULL;
	info.Serial.byMode = MODE_SLAVE; //从模式
	nPortNo		= _AddPort(dwPortID,&info);
	if(nPortNo >= 0)
	{
		pPara	= MemAlloc(sizeof(TSlavePara));
		pPort	= pGetPort((uint8)nPortNo);
		pPort->hPara	= pPara;
		_InitSlavePara(pPort,pPara);
		{
			pPara->gyNum		= 2;
			pPara->gyTab[0]		= 2;//
			pPara->gyTab[1]		= 0;
		}
		pPara->dwTickPeriod	= 0;
		pPara->byRetryNum	= 0;
		pPara->EnUp			= 0;
		_startSlaveTask("SlaveN2",(HPARA)(size_t)nPortNo);
	}
}


/*************************************************************
*	函 数 名 : mdeviceTask
*	函数功能 : 添加模组任务
*	处理过程 :
*	备    注 :
*	作    者 : crazy
*	时    间 : 2024年8月25日
*	返 回 值 : BOOL
*	参数说明 : uint8 index,uint8 *name
*************************************************************/
void mdeviceTask(char *taskName,HPARA hPara)
{
	TTKI tki;

	memset(&tki,0,sizeof(TTKI));
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_mdeviceTask;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x2000;
	tki.iArg		= hPara;
	tki.iszName		= taskName;
	os_tkInstall(&tki);
}

/*************************************************************
*	函 数 名 : _mdevice_dataName
*	函数功能 : 获取数据通道名称
*	处理过程 :
*	备    注 :
*	作    者 : crazy
*	时    间 : 2024年8月25日
*	返 回 值 : BOOL
*	参数说明 : uint8 index,uint8 *name
*************************************************************/
static BOOL _mdevice_dataName(uint8 index,uint8 *name)
{
	if(index<13)
		return FALSE;
	index -= 13;
	return module_getHalName(index,name);
}
/*************************************************************
*	函 数 名 : Init_mdeviceTask
*	函数功能 : 初始化模组任务
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2022年1月8日
*	返 回 值 : void
*	参数说明 : void
*************************************************************/
void Init_mdeviceTask(void)
{
	UCommInfo ComInfo;
	TMasterPara *pPara;
	uint32 dwPortID;
	uint32 nPortNo;
	TPort *pPort;
	char szName[11];
	uint16 i;

	memset(&ComInfo,0,sizeof(UCommInfo));
	ComInfo.Serial.byCharSize	= 8;
	ComInfo.Serial.dwBaud		= 115200;
	ComInfo.Serial.dwFlags		= 0x20;
	ComInfo.Serial.byType		= MT_485;
	ComInfo.Serial.fGetSerDevName = (FB_DH)_mdevice_dataName;
	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		dwPortID	= MDW2(PORT_SERIAL, MW(0,13+i));
		nPortNo		= _AddPort(dwPortID,&ComInfo);
		if(nPortNo >= 0)
		{
			pPara	= MemAlloc(sizeof(TMasterPara));
			pPort	= pGetPort((uint8)nPortNo);
			pPort->hPara	= (HPARA)pPara;
			snprintf(szName,11,"module%d",i+1);
			mdeviceTask(szName,(HPARA)(size_t)nPortNo);
		}
	}
}
