///////////////////////////////////////////////////////////////
//	文 件 名 :jcdatabase.c
//	文件功能 :交采向数据中心更新遥测（ASN、JSON两种方式)
//	作    者 : 王文旭\吴阳
//	创建时间 : 2021年12月6日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "jcDataBase.h"
#ifdef JC_FUNC_PD
#include "SdataCenter.h"
#include <time.h>
#include "cJSON.h"

static uint32 dwTimer_1s=1000;

#define JSON_WRITE_MAX_COUNT		1024	//JSON实时数据一次最多允许写入的个数

static TPDInfo gpdInfo;

typedef struct{
	char	name[16];		//名称
	char	unit[6];		//单位
	uint8	type;			//数据类型
	uint8   index;			//索引
	uint8	iclass;
}TModelMap;

TModelMap g_model_map[] = {
	{"tgUa",		"V",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_VOL_WORDx3},
	{"tgUb",		"V",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_VOL_WORDx3},
	{"tgUc",		"V",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_VOL_WORDx3},
	{"tg3U0",		"V",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_VOL_SEQ_WORDx3},
	{"tg3U1",		"V",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_VOL_SEQ_WORDx3},
	{"tg3U2",		"V",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_VOL_SEQ_WORDx3},
	{"tgIa",		"A",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_CUR_INTx3},
	{"tgIb",		"A",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_CUR_INTx3},
	{"tgIc",		"A",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_CUR_INTx3},
	{"tgI0",		"A",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_CUR_I0_INTx1},
	{"tg3I0",		"A",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_CUR_ZERO_INTx1},
	{"tgHza",		"Hz",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_FREQ_WORDx1},
	{"tgHzb",		"Hz",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_FREQ_WORDx1},
	{"tgHzc",		"Hz",	DATA_TYPE_YC,	3, JC_DBASE_MMXU_FREQ_WORDx1},
	{"tgHz",		"Hz",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_FREQ_WORDx1},

	{"tgPa",		"kW",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_P_INTx4},
	{"tgPb",		"kW",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_P_INTx4},
	{"tgPc",		"kW",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_P_INTx4},
	{"tgP",			"kW",	DATA_TYPE_YC,	3, JC_DBASE_MMXU_P_INTx4},

	{"tgQa",		"kVar",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_Q_INTx4},
	{"tgQb",		"kVar",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_Q_INTx4},
	{"tgQc",		"kVar",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_Q_INTx4},
	{"tgQ",			"kVar", DATA_TYPE_YC,	3, JC_DBASE_MMXU_Q_INTx4},

	{"tgSa",		"kVA",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_S_INTx4},
	{"tgSb",		"kVA",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_S_INTx4},
	{"tgSc",		"kVA",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_S_INTx4},
	{"tgS",			"kVA",	DATA_TYPE_YC,	3, JC_DBASE_MMXU_S_INTx4},

	{"tgPFa",		"",		DATA_TYPE_YC,	0, JC_DBASE_MMXU_PF_SHORTx4},
	{"tgPFb",		"",		DATA_TYPE_YC,	1, JC_DBASE_MMXU_PF_SHORTx4},
	{"tgPFc",		"",		DATA_TYPE_YC,	2, JC_DBASE_MMXU_PF_SHORTx4},
	{"tgPF",		"",		DATA_TYPE_YC,	3, JC_DBASE_MMXU_PF_SHORTx4},

	{"tgPhaseAngUa","°",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_ANG_U_WORDx3},
	{"tgPhaseAngUb","°",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_ANG_U_WORDx3},
	{"tgPhaseAngUc","°",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_ANG_U_WORDx3},
	{"tgPhaseAngIa","°",	DATA_TYPE_YC,	0, JC_DBASE_MMXU_ANG_I_WORDx3},
	{"tgPhaseAngIb","°",	DATA_TYPE_YC,	1, JC_DBASE_MMXU_ANG_I_WORDx3},
	{"tgPhaseAngIc","°",	DATA_TYPE_YC,	2, JC_DBASE_MMXU_ANG_I_WORDx3},
	{"tgUaHRBase",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_U_ABERRATION_WORDx3},
	{"tgUbHRBase",	"%",	DATA_TYPE_YC,	1, JC_DBASE_HARM_U_ABERRATION_WORDx3},
	{"tgUcHRBase",	"%",	DATA_TYPE_YC,	2, JC_DBASE_HARM_U_ABERRATION_WORDx3},
	{"tgIaHRBase",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_I_ABERRATION_WORDx3},
	{"tgIbHRBase",	"%",	DATA_TYPE_YC,	1, JC_DBASE_HARM_I_ABERRATION_WORDx3},
	{"tgIcHRBase",	"%",	DATA_TYPE_YC,	2, JC_DBASE_HARM_I_ABERRATION_WORDx3},
	{"tgUaHR%02d",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_UA_PERCENT_WORDx41},
	{"tgUbHR%02d",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_UB_PERCENT_WORDx41},
	{"tgUcHR%02d",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_UC_PERCENT_WORDx41},
	{"tgIaHR%02d",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_IA_PERCENT_WORDx41},
	{"tgIbHR%02d",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_IB_PERCENT_WORDx41},
	{"tgIcHR%02d",	"%",	DATA_TYPE_YC,	0, JC_DBASE_HARM_IC_PERCENT_WORDx41},
	{"tgSupWh",		"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5},
	{"tgSupWh1",	"kWh",	DATA_TYPE_YM,	1, JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5},
	{"tgSupWh2",	"kWh",	DATA_TYPE_YM,	2, JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5},
	{"tgSupWh3",	"kWh",	DATA_TYPE_YM,	3, JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5},
	{"tgSupWh4",	"kWh",	DATA_TYPE_YM,	4, JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5},
	{"tgSupWhA",	"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5},
	{"tgSupWhB",	"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_POS_B_DLONGx5},
	{"tgSupWhC",	"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_POS_C_DLONGx5},
	{"tgSupVarh",	"kVar", DATA_TYPE_YM,	0, JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5},
	{"tgSupVarh1",	"kVar", DATA_TYPE_YM,	1, JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5},
	{"tgSupVarh2",	"kVar", DATA_TYPE_YM,	2, JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5},
	{"tgSupVarh3",	"kVar", DATA_TYPE_YM,	3, JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5},
	{"tgSupVarh4",	"kVar", DATA_TYPE_YM,	4, JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5},
	{"tgRtlWh",		"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5},
	{"tgRtlWh1",	"kWh",	DATA_TYPE_YM,	1, JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5},
	{"tgRtlWh2",	"kWh",	DATA_TYPE_YM,	2, JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5},
	{"tgRtlWh3",	"kWh",	DATA_TYPE_YM,	3, JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5},
	{"tgRtlWh4",	"kWh",	DATA_TYPE_YM,	4, JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5},
	{"tgRtlWhA",	"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_NEG_A_DLONGx5},
	{"tgRtlWhB",	"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_NEG_B_DLONGx5},
	{"tgRtlWhC",	"kWh",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_ACTIVE_NEG_C_DLONGx5},
	{"tgRtlVarh",	"kVar", DATA_TYPE_YM,	0, JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5},
	{"tgRtlVarh1",	"kVar", DATA_TYPE_YM,	1, JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5},
	{"tgRtlVarh2",	"kVar", DATA_TYPE_YM,	2, JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5},
	{"tgRtlVarh3",	"kVar", DATA_TYPE_YM,	3, JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5},
	{"tgRtlVarh4",	"kVar", DATA_TYPE_YM,	4, JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5},
	{"tgIVarh",		"kVar",	DATA_TYPE_YM,	0, JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5},
	{"tgIVarh1",	"kVar",	DATA_TYPE_YM,	1, JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5},
	{"tgIVarh2",	"kVar",	DATA_TYPE_YM,	2, JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5},
	{"tgIVarh3",	"kVar",	DATA_TYPE_YM,	3, JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5},
	{"tgIVarh4",	"kVar",	DATA_TYPE_YM,	4, JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5},
	{"tgIIVarh",	"kVar", DATA_TYPE_YM,	0, JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5},
	{"tgIIVarh1",	"kVar", DATA_TYPE_YM,	1, JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5},
	{"tgIIVarh2",	"kVar", DATA_TYPE_YM,	2, JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5},
	{"tgIIVarh3",	"kVar", DATA_TYPE_YM,	3, JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5},
	{"tgIIVarh4",	"kVar", DATA_TYPE_YM,	4, JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5},
	{"tgIIIVarh",	"kVar", DATA_TYPE_YM,	0, JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5},
	{"tgIIIVarh1",	"kVar", DATA_TYPE_YM,	1, JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5},
	{"tgIIIVarh2",	"kVar", DATA_TYPE_YM,	2, JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5},
	{"tgIIIVarh3",	"kVar", DATA_TYPE_YM,	3, JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5},
	{"tgIIIVarh4",	"kVar", DATA_TYPE_YM,	4, JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5},
	{"tgIVVarh",	"kVar", DATA_TYPE_YM,	0, JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5},
	{"tgIVVarh1",	"kVar", DATA_TYPE_YM,	1, JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5},
	{"tgIVVarh2",	"kVar", DATA_TYPE_YM,	2, JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5},
	{"tgIVVarh3",	"kVar", DATA_TYPE_YM,	3, JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5},
	{"tgIVVarh4",	"kVar", DATA_TYPE_YM,	4, JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5},

	{"tgMaxDmdSupW","kW",	DATA_TYPE_XL,	0, JC_DBASE_DEMAND_ACTIVE_POS_T_tOneXLDBx5},
	{"tgMaxDmdSupWTm","kW",	DATA_TYPE_XL,	1, JC_DBASE_DEMAND_ACTIVE_POS_T_tOneXLDBx5},
	{"tgMaxDmdRevW","kW",	DATA_TYPE_XL,	0, JC_DBASE_DEMAND_ACTIVE_NEG_T_tOneXLDBx5},
	{"tgMaxDmdRevWTm","kW",	DATA_TYPE_XL,	1, JC_DBASE_DEMAND_ACTIVE_NEG_T_tOneXLDBx5},
};

//初始化配电数据
static void _pd_init(void)
{
	uint32 nowTime = GetSec();
	memset(&gpdInfo,0,sizeof(TPDInfo));

	gpdInfo.fresh[DATA_TYPE_YX].inter = 60;
	gpdInfo.fresh[DATA_TYPE_YX].lastTime = nowTime;
	gpdInfo.fresh[DATA_TYPE_YC].inter = 60;
	gpdInfo.fresh[DATA_TYPE_YC].lastTime = nowTime;
	gpdInfo.fresh[DATA_TYPE_YM].inter = 60*5;
	gpdInfo.fresh[DATA_TYPE_YM].lastTime = nowTime;
	gpdInfo.fresh[DATA_TYPE_ALL].inter = 60*15;
	gpdInfo.fresh[DATA_TYPE_ALL].lastTime = nowTime;
	gpdInfo.fresh[DATA_TYPE_MIN].inter = 60*15;
	gpdInfo.fresh[DATA_TYPE_MIN].lastTime = nowTime;
	gpdInfo.fresh[DATA_TYPE_ONLINE].inter = 60*5;

	gpdInfo.fresh[DATA_TYPE_DAY].inter = 60*1440;
	gpdInfo.fresh[DATA_TYPE_DAY].lastTime = nowTime;
}

//获取数据
static TPDInfo *pGetPdInfo(void)
{
	return &gpdInfo;
}

/*************************************************************
*	函 数 名 : pGet_json_file
*	函数功能 : 读取并解析json
*	处理过程 : 此函数返回在使用完毕后需要释放
*	备    注 :
*	作    者 : 张东
*	时    间 : 2023年8月4日
*	返 回 值 : HPARA
*	参数说明 : char *patch
*************************************************************/
static HPARA pGet_json_file(char *patch)
{
	TGetFileLen fileLen;
	TFileRead ReadFile;
	cJSON *pRoot=NULL;
	char *pFile = NULL;
	char *pOffset=NULL;

	//获取文件大小
	fileLen.iszName = patch;
	if(!GetFileLen(&fileLen))
	{
		Trace("get %s file len failed",patch);
		return NULL;
	}
	pFile = MemAlloc(fileLen.odwLen+1);
	if(NULL == pFile)
		return NULL;
	ReadFile.idwOffset=0;
	ReadFile.idwBufLen = fileLen.odwLen;
	ReadFile.ipvBuf = pFile;
	ReadFile.iszName = patch;
	if(FileRead(&ReadFile) == 0)
	{
		pOffset = strstr(pFile, "{");	//查找到JSON的开始位置
		if (NULL != pOffset)
		{
			pRoot = cJSON_Parse(pOffset);
			if(NULL == pRoot)
				Trace("get json file %s error",patch);
		}
	}
	MemFree(pFile);
	return (HPARA)pRoot;
}

//配电数据初始化
static void _load_regInfo(void)
{
	TPDInfo *p = pGetPdInfo();
	cJSON *pRoot = (cJSON *)pGet_json_file(JC_MODEL_PATH);
	BOOL bDefault=TRUE;
	TRegister *pInfo;

	pInfo = &p->regInfo;
	if(pRoot)
	{
		cJSON *pModel,*pAddr,*pPort,*pDesc;

		pModel= cJSON_GetObjectItem(pRoot,"model");
		pAddr = cJSON_GetObjectItem(pRoot,"addr");
		pPort = cJSON_GetObjectItem(pRoot,"port");
		pDesc = cJSON_GetObjectItem(pRoot,"desc");
		if(cJSON_IsString(pModel)&&cJSON_IsString(pAddr)
			&&cJSON_IsString(pPort)&&cJSON_IsString(pDesc))
		{
			bDefault = FALSE;
			snprintf(pInfo->name,sizeof(pInfo->name),"%s",pModel->valuestring);
			snprintf(pInfo->port,sizeof(pInfo->port),"%s",pPort->valuestring);
			snprintf(pInfo->addr,sizeof(pInfo->addr),"%s",pAddr->valuestring);
			snprintf(pInfo->desc,sizeof(pInfo->desc),"%s",pDesc->valuestring);
		}
		cJSON_Delete(pRoot);
	}
	if(bDefault)
	{
		snprintf(pInfo->name,sizeof(pInfo->name),"DC_ADC_frozen");
		snprintf(pInfo->port,sizeof(pInfo->port),"rs485_0");
		snprintf(pInfo->addr,sizeof(pInfo->addr),"000000000000");
		snprintf(pInfo->desc,sizeof(pInfo->desc),"metering");
		Trace("use default param ...");
	}
}

//设置模型
static BOOL _dbc_setModel(void)
{
	TPDInfo *p = pGetPdInfo();
	DBC_Model * pList = NULL;
	uint32 count,i,num=0;
	BOOL ret = TRUE;

	count = ArraySize(g_model_map);
	pList = MemAlloc(sizeof(DBC_Model) * count);	//暂时设置为1024个
	if(NULL == pList)
		return FALSE;
	for(i=0;i<count;i++)
	{
		//属性名中含有n的要给n赋值
		if((g_model_map[i].iclass >= JC_DBASE_HARM_IA_Harm_INTx41)
			&& (g_model_map[i].iclass <= JC_DBASE_HARM_IC_PERCENT_WORDx41))
		{
			continue;
			/*
			for(j = 0 ; j < HAMONIC_ANYSIS_NUM ; j++)
			{
				sprintf(pList[num].name, g_model_map[i].name, j + 2);
				strncpy(pList[num].unit, g_model_map[i].unit, sizeof(pList[num].unit) - 1);
				num++;
			}*/
		}
		else
		{
			strncpy(pList[num].name, g_model_map[i].name, sizeof(pList[num].name) - 1);
			strncpy(pList[num].unit, g_model_map[i].unit, sizeof(pList[num].unit) - 1);
			num++;
		}
	}

	for(i = 0 ; i < num; i++)
	{
		pList[i].type = MODEL_TYPE_FLOAT;
		pList[i].deadzone = 0.05;	//死区值暂定统一设置0.05
		pList[i].ratio = 1.0;		//系数默认1
		pList[i].isReport = 0x01;	//上报物联平台
	}
	if(!dataCenter_setModel(p->regInfo.name,pList, num))
	{
		Trace("register model[%s] failed",p->regInfo.name);
		ret = FALSE;
	}

	if(pList)
		MemFree(pList);
	return ret;
}

//设备注册
static BOOL _dbc_register(void)
{
	TPDInfo *p = pGetPdInfo();
	DBC_Register dev_reg = { 0 };

	strncpy(dev_reg.name, p->regInfo.name, sizeof(dev_reg.name) - 1);
	strncpy(dev_reg.port, p->regInfo.port, sizeof(dev_reg.port) - 1);
	strncpy(dev_reg.addr, p->regInfo.addr, sizeof(dev_reg.addr) - 1);
	strncpy(dev_reg.desc, p->regInfo.desc, sizeof(dev_reg.desc) - 1);
	sprintf(dev_reg.manuID, "XXX");
	sprintf(dev_reg.manuName, "XXX");
	sprintf(dev_reg.ProType, "XXX");
	sprintf(dev_reg.deviceType, "JIAO CAI");
	dev_reg.isReport = 0x01;
	sprintf(dev_reg.nodeID, "STTU");
	sprintf(dev_reg.productID, "XXX");

	return dataCenter_setRegister(&dev_reg,1);
}

//获取GIUD
static BOOL _dbc_getGuid(void)
{
	TPDInfo *p = pGetPdInfo();
	DBC_Guid info = { 0 };
	BOOL bRc = FALSE;
	uint16 len = 128;
	TGuid *pGuidArray;
	char pBuf[128];

	strncpy(info.name, p->regInfo.name, sizeof(info.name) - 1);
	strncpy(info.port, p->regInfo.port, sizeof(info.port) - 1);
	strncpy(info.addr, p->regInfo.addr, sizeof(info.addr) - 1);
	strncpy(info.desc, p->regInfo.desc, sizeof(info.desc) - 1);

	bRc = dataCenter_getGuid(&info,1, pBuf,&len);
	pGuidArray = (TGuid*)(pBuf + sizeof(DBC_Rxguid));
	memcpy(p->guid,pGuidArray->guid,sizeof(p->guid));
	return bRc;
}

static BOOL _flag_check(uint8 flag)
{
	TPDInfo *p = pGetPdInfo();

//	app_Trace("status %02X flag %d",p->status,flag);
	return ((p->status&(1<<flag)) != 0);
}

static void _flag_set(uint8 flag)
{
	TPDInfo *p = pGetPdInfo();

//	app_Trace("status set %02X flag %d",p->status,flag);
	p->status |= (1<<flag);
}

#if 0
static void _flag_clear(uint8 flag)
{
	TPDInfo *p = pGetPdInfo();

	p->status &= ~(1<<flag);
}
#endif

static BOOL _dbc_check(void)
{
	if(!_flag_check(PD_STATUS_LOAD))
	{
		_load_regInfo();
		_flag_set(PD_STATUS_LOAD);
	}
	else if(!_flag_check(PD_STATUS_MODEL))
	{
		if(_dbc_setModel())
			_flag_set(PD_STATUS_MODEL);
	}
	else if(!_flag_check(PD_STATUS_REGISTER))
	{
		if(_dbc_register())
			_flag_set(PD_STATUS_REGISTER);
	}
	else if(!_flag_check(PD_STATUS_GUID))
	{
		if(_dbc_getGuid())
			_flag_set(PD_STATUS_GUID);
	}
	else
		return TRUE;
	return FALSE;
}

BOOL _get_mmxu_value(uint8 iclass,uint8 no, double* pData)
{
	tJCDat_CLASS_MMXU Dbase_mmxu;
	BOOL bRc = FALSE;

	if(NULL == pData)
		return FALSE;

	switch(iclass)
	{
	case JC_DBASE_MMXU_FREQ_WORDx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_FREQ_WORDx1, (void *)&Dbase_mmxu.Freq, NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.Freq * 0.01;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_VOL_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_WORDx3, (void *)&Dbase_mmxu.Vol[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_mmxu.Vol[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_VOL_SEQ_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_SEQ_WORDx3, (void *)&Dbase_mmxu.Vol_Seq[0], NULL);
		if(no < SEQUENCE_MAX)
		{
			*pData = Dbase_mmxu.Vol_Seq[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_VOL_LINE_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_LINE_WORDx3, (void *)&Dbase_mmxu.Vol_Line[0], NULL);
		if(no < LINE_NUM_3)
		{
			*pData = Dbase_mmxu.Vol_Line[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_CUR_INTx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_INTx3, (void *)&Dbase_mmxu.Cur[0], NULL);
		if(no < (PH_NUM+1))
		{
			*pData = Dbase_mmxu.Cur[no] * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_CUR_SEQ_INTx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_SEQ_INTx3, (void *)&Dbase_mmxu.Cur_Seq[0], NULL);
		if(no < SEQUENCE_MAX)
		{
			*pData = Dbase_mmxu.Cur_Seq[no] * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_CUR_I0_INTx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_I0_INTx1, (void *)&Dbase_mmxu.Cur[3], NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.Cur[3] * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_CUR_ZERO_INTx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_ZERO_INTx1, (void *)&Dbase_mmxu.Cur_ZERO, NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.Cur_ZERO * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_P_INTx4:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_P_INTx4, (void *)&Dbase_mmxu.P[0], NULL);
		if(no < (PH_NUM + 1))
		{
			*pData = Dbase_mmxu.P[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_Q_INTx4:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_Q_INTx4, (void *)&Dbase_mmxu.Q[0], NULL);
		if(no < (PH_NUM + 1))
		{
			*pData = Dbase_mmxu.Q[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_S_INTx4:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_S_INTx4, (void *)&Dbase_mmxu.S[0], NULL);
		if(no < (PH_NUM + 1))
		{
			*pData = Dbase_mmxu.S[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_PF_SHORTx4:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_PF_SHORTx4, (void *)&Dbase_mmxu.Cos[0], NULL);
		if(no < (PH_NUM + 1))
		{
			*pData = Dbase_mmxu.Cos[no] * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_ANG_U_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_U_WORDx3, (void *)&Dbase_mmxu.Ang_U[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_mmxu.Ang_U[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_ANG_I_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_I_WORDx3, (void *)&Dbase_mmxu.Ang_I[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_mmxu.Ang_I[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_ANG_UI_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_UI_WORDx3, (void *)&Dbase_mmxu.Ang_UI[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_mmxu.Ang_UI[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_U_UNBALANCE_WORDx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_U_UNBALANCE_WORDx1, (void *)&Dbase_mmxu.U_unbalance, NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.U_unbalance * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_I_UNBALANCE_WORDx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_I_UNBALANCE_WORDx1, (void *)&Dbase_mmxu.I_unbalance, NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.I_unbalance * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_LOADRATIO_WORDx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_LOADRATIO_WORDx1, (void *)&Dbase_mmxu.LoadRatio, NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.LoadRatio * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_TEMP_SHORTx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_TEMP_SHORTx1, (void *)&Dbase_mmxu.Temperture, NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.Temperture;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_BATV_SHORTx1:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_BATV_SHORTx1, (void *)&Dbase_mmxu.Batv, NULL);
		if(no < 1)
		{
			*pData = Dbase_mmxu.Batv;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_MMXU_METERWORD_WORDx7:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_METERWORD_WORDx7, (void *)&Dbase_mmxu.MeterWord[0], NULL);
		if(no < ArraySize(Dbase_mmxu.MeterWord))
		{
			*pData = Dbase_mmxu.MeterWord[no];
			bRc = TRUE;
		}
		break;
	default:
		return FALSE;
	}
	return bRc;
}

static BOOL _get_harm_value(uint8 iclass,uint8 no, double* pData)
{
	tJCDat_CLASS_HARM Dbase_HARM;
	BOOL bRc = FALSE;

	if(NULL == pData)
		return FALSE;

	switch(iclass)
	{
	case JC_DBASE_HARM_UBASE_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UBASE_WORDx3, (void *)&Dbase_HARM.U_base[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_HARM.U_base[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IBASE_INTx3:
		 Get_Data_From_JC_Dbase(JC_DBASE_HARM_IBASE_INTx3, (void *)&Dbase_HARM.I_base[0], NULL);
		 if(no < PH_NUM)
		 {
			 *pData = Dbase_HARM.I_base[no] * 0.001;
			 bRc = TRUE;
		 }
		break;
	case JC_DBASE_HARM_UBASE_ANG_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UBASE_ANG_WORDx3, (void *)&Dbase_HARM.Base_U_Ang[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_HARM.Base_U_Ang[no] * 0.01;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IBASE_ANG_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_IBASE_ANG_WORDx3, (void *)&Dbase_HARM.Base_I_Ang[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_HARM.Base_I_Ang[no] * 0.01;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_Q_BASE_INTx3:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_Q_BASE_INTx3, (void *)&Dbase_HARM.Q_Base[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_HARM.Q_Base[no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IA_Harm_INTx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_IA_Harm_INTx41, (void *)&Dbase_HARM.I_Harm[PH_A][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.I_Harm[PH_A][no] * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IB_Harm_INTx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_IB_Harm_INTx41, (void *)&Dbase_HARM.I_Harm[PH_B][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.I_Harm[PH_B][no] * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IC_Harm_INTx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_IC_Harm_INTx41, (void *)&Dbase_HARM.I_Harm[PH_C][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.I_Harm[PH_C][no] * 0.001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_UA_Harm_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UA_Harm_WORDx41, (void *)&Dbase_HARM.U_Harm[PH_A][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.U_Harm[PH_A][no]  * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_UB_Harm_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UB_Harm_WORDx41, (void *)&Dbase_HARM.U_Harm[PH_B][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.U_Harm[PH_B][no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_UC_Harm_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UC_Harm_WORDx41, (void *)&Dbase_HARM.U_Harm[PH_C][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.U_Harm[PH_C][no] * 0.1;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_UA_PERCENT_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UA_PERCENT_WORDx41, (void *)&Dbase_HARM.Harm_U_percent[PH_A][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.Harm_U_percent[PH_A][no] * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_UB_PERCENT_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UB_PERCENT_WORDx41, (void *)&Dbase_HARM.Harm_U_percent[PH_B][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.Harm_U_percent[PH_B][no] * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_UC_PERCENT_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UC_PERCENT_WORDx41, (void *)&Dbase_HARM.Harm_U_percent[PH_C][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.Harm_U_percent[PH_C][no] * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IA_PERCENT_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_IA_PERCENT_WORDx41, (void *)&Dbase_HARM.Harm_I_percent[PH_A][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.Harm_I_percent[PH_A][no] * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IB_PERCENT_WORDx41:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_IB_PERCENT_WORDx41, (void *)&Dbase_HARM.Harm_I_percent[PH_B][0], NULL);
		if(no < HAMONIC_ANYSIS_NUM)
		{
			*pData = Dbase_HARM.Harm_I_percent[PH_B][no] * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_IC_PERCENT_WORDx41:
		 Get_Data_From_JC_Dbase(JC_DBASE_HARM_IC_PERCENT_WORDx41, (void *)&Dbase_HARM.Harm_I_percent[PH_C][0], NULL);
		 if(no < HAMONIC_ANYSIS_NUM)
		 {
			 *pData = Dbase_HARM.Harm_I_percent[PH_C][no] * 0.0001;
			 bRc = TRUE;
		 }
		break;
	case JC_DBASE_HARM_U_ABERRATION_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_U_ABERRATION_WORDx3, (void *)&Dbase_HARM.U_Aberration[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_HARM.U_Aberration[no] * 0.0001;
			bRc = TRUE;
		}
		break;
	case JC_DBASE_HARM_I_ABERRATION_WORDx3:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_I_ABERRATION_WORDx3, (void *)&Dbase_HARM.I_Aberration[0], NULL);
		if(no < PH_NUM)
		{
			*pData = Dbase_HARM.I_Aberration[no] * 0.0001;
			bRc = TRUE;
		}
		break;
	}
	return bRc;
}

static BOOL _get_energy_value(uint8 iclass,uint8 no, double* pData)
{
	DLONG dlVal[OOP_FULL_RATES];
	BOOL bRet = FALSE;

	//电能量需要5个double类型的存储空间
	if((NULL == pData) || (no >= OOP_FULL_RATES))
		return FALSE;
	/* 从交采本地数据库读取数据 */
	bRet = Get_Data_From_JC_Dbase(iclass, (void *)dlVal, NULL);
	*pData = dlVal[no] * 0.0001;
	return bRet;
}

static BOOL _get_demand_value(uint8 iclass,uint8 no, double* pData)
{
	tOneXLDB TmpDemand[OOP_FULL_RATES];
	BOOL bRet = FALSE;
	uint8 type,index;

	if(NULL == pData)
		return FALSE;
	type = no/2;
	index= no%2;
	if(type >= OOP_FULL_RATES)
		return FALSE;
	bRet = Get_Data_From_JC_Dbase(iclass, (void *)TmpDemand, NULL);
	if(index == 0)
		*pData = TmpDemand[type].XL_max * 0.0001;
	else
		*pData = TmpDemand[type].tim_sec;
	return bRet;
}


static BOOL _get_model_value(uint8 iclass,uint8 index,double *value)
{
	BOOL bRc = FALSE;

	if((iclass >= JC_DBASE_MMXU_FREQ_WORDx1) && (iclass <= JC_DBASE_MMXU_METERWORD_WORDx7))
		bRc = _get_mmxu_value(iclass,index, value);
	else if((iclass >= JC_DBASE_HARM_UBASE_WORDx3) && (iclass <= JC_DBASE_HARM_I_ABERRATION_WORDx3))
		bRc = _get_harm_value(iclass,index, value);
	else if((iclass >= JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5) && (iclass <= JC_DBASE_ENERGY_HARM_ACTIVE_NEG_T_DLONGx5))
		bRc = _get_energy_value(iclass,index, value);
	else if((iclass >= JC_DBASE_DEMAND_RT_XL_P_INTx1) && (iclass <= JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_T_tOneXLDBx1))
		bRc = _get_demand_value(iclass,index, value);
	return bRc;
}

#if 0
static void _make_real_all(HPARA hBody)
{
	cJSON *pItem,*pBody;
	uint32 count,i,j;
	double value;
	TTime tTime;
	char timestamp[32],szTmp[16];

	if(NULL == hBody)
		return;
	pBody = (cJSON *)hBody;
	GetTime(&tTime);
	snprintf(timestamp,sizeof(timestamp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", tTime.wYear, tTime.Mon, tTime.Day, \
		tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec);
	count = ArraySize(g_model_map);
	for(i=0;i<count;i++)
	{
		//属性名中含有n的要给n赋值
		if((g_model_map[i].iclass >= JC_DBASE_HARM_IA_Harm_INTx41)
			&& (g_model_map[i].iclass <= JC_DBASE_HARM_IC_PERCENT_WORDx41))
		{
			continue;
			/*
			for(j = 0 ; j < HAMONIC_ANYSIS_NUM ; j++)
			{
				if(!_get_model_value(g_model_map[i].iclass,g_model_map[i].index+j,&value))
					continue;
				pItem = cJSON_CreateObject();
				if(NULL == pItem)
					continue;
				cJSON_AddItemToArray(pBody,pItem);
				sprintf(szTmp, g_model_map[i].name, j + 2);
				cJSON_AddStringToObject(pItem, "name", szTmp);
				snprintf(szTmp,64, "%.4f", value);
				cJSON_AddStringToObject(pItem, "val", szTmp);
				cJSON_AddStringToObject(pItem, "quality", "0");
				cJSON_AddStringToObject(pItem, "index", "0");
				cJSON_AddStringToObject(pItem, "timestamp", timestamp);
			}
			*/
		}
		else
		{
			if(!_get_model_value(g_model_map[i].iclass,g_model_map[i].index,&value))
				continue;
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pBody,pItem);
			cJSON_AddStringToObject(pItem, "name", g_model_map[i].name);
			snprintf(szTmp,sizeof(szTmp),"%.4f", value);
			cJSON_AddStringToObject(pItem, "val", szTmp);
			cJSON_AddStringToObject(pItem, "quality", "0");
			cJSON_AddStringToObject(pItem, "index", "0");
			cJSON_AddStringToObject(pItem, "timestamp", timestamp);
		}
	}
}

static void _dbc_fresh_all(void)
{
	TPDInfo *p=pGetPdInfo();

	dataCenter_setRealEx(p->regInfo.name,p->guid,_make_real_all);
}

static void _make_real_yc(HPARA hBody)
{
	cJSON *pItem,*pBody;
	uint32 count,i,j;
	double value;
	TTime tTime;
	char timestamp[32],szTmp[16];

	if(NULL == hBody)
		return;
	pBody = (cJSON *)hBody;
	GetTime(&tTime);
	snprintf(timestamp,sizeof(timestamp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", tTime.wYear, tTime.Mon, tTime.Day, \
		tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec);
	count = ArraySize(g_model_map);
	for(i=0;i<count;i++)
	{
		if(g_model_map[i].type != DATA_TYPE_YC)
			continue;
		if((g_model_map[i].iclass >= JC_DBASE_HARM_IA_Harm_INTx41)
			&& (g_model_map[i].iclass <= JC_DBASE_HARM_IC_PERCENT_WORDx41))
			continue;
		if(!_get_model_value(g_model_map[i].iclass,g_model_map[i].index,&value))
			continue;
		pItem = cJSON_CreateObject();
		if(NULL == pItem)
			continue;
		cJSON_AddItemToArray(pBody,pItem);
		cJSON_AddStringToObject(pItem, "name", g_model_map[i].name);
		snprintf(szTmp,sizeof(szTmp), "%.4f", value);
		cJSON_AddStringToObject(pItem, "val", szTmp);
		cJSON_AddStringToObject(pItem, "quality", "0");
		cJSON_AddStringToObject(pItem, "index", "0");
		cJSON_AddStringToObject(pItem, "timestamp", timestamp);
	}
}

static void _dbc_fresh_yc(void)
{
	TPDInfo *p=pGetPdInfo();

	dataCenter_setRealEx(p->regInfo.name,p->guid,_make_real_yc);
}
#endif

static void _make_frozen_min(HPARA hBody)
{
	TPDInfo *p = pGetPdInfo();
	cJSON *pItem,*pBody,*pData,*pValue;
	uint32 count,i;
	double value;
	TTime tTime;
	char timestamp[32],szTmp[16];

	if(NULL == hBody)
		return;
	pBody = (cJSON *)hBody;
	Sec2Time(p->fresh[DATA_TYPE_MIN].lastTime,&tTime);
	snprintf(timestamp,sizeof(timestamp),"%04d-%02d-%02dT%02d:%02d:00.000+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min);
	pItem = cJSON_CreateObject();
	if(NULL == pItem)
		return;
	cJSON_AddItemToArray(pBody,pItem);
	cJSON_AddStringToObject(pItem,"timestamp",timestamp);
	cJSON_AddStringToObject(pItem,"timestartgather",timestamp);
	cJSON_AddStringToObject(pItem,"timeendgather",timestamp);
	cJSON_AddStringToObject(pItem,"additionalcheck","");
	pData = cJSON_CreateArray();
	if(NULL == pData)
		return;
	cJSON_AddItemToObject(pItem,"body",pData);
	count = ArraySize(g_model_map);
	for(i=0;i<count;i++)
	{
		if((g_model_map[i].type == DATA_TYPE_YX)||(g_model_map[i].type == DATA_TYPE_XL))
			continue;
		if((g_model_map[i].iclass >= JC_DBASE_HARM_IA_Harm_INTx41)
			&& (g_model_map[i].iclass <= JC_DBASE_HARM_IC_PERCENT_WORDx41))
		{
			continue;
/*			for(j = 0 ; j < HAMONIC_ANYSIS_NUM ; j++)
			{
				if(!_get_model_value(g_model_map[i].iclass,g_model_map[i].index+j,&value))
					continue;
				pValue = cJSON_CreateObject();
				if(NULL == pItem)
					continue;
				cJSON_AddItemToArray(pData,pValue);
				sprintf(szTmp, g_model_map[i].name, j + 2);
				cJSON_AddStringToObject(pValue, "name", szTmp);
				snprintf(szTmp,64, "%.4f", value);
				cJSON_AddStringToObject(pValue, "val", szTmp);
			}*/
		}
		else
		{
			if(!_get_model_value(g_model_map[i].iclass,g_model_map[i].index,&value))
				continue;
			pValue = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pData,pValue);
			cJSON_AddStringToObject(pValue, "name", g_model_map[i].name);
			snprintf(szTmp,sizeof(szTmp), "%.4f", value);
			cJSON_AddStringToObject(pValue, "val", szTmp);
		}
	}
}

static void _dbc_frozen_min(void)
{
	TPDInfo *p=pGetPdInfo();

	dataCenter_setFrozenEx(p->regInfo.name,p->guid,"min",_make_frozen_min);
	dataCenter_brdUpdateFrozenEx(p->regInfo.name,p->guid,"min",_make_frozen_min);
}

static void _make_frozen_day(HPARA hBody)
{
	TPDInfo *p = pGetPdInfo();
	cJSON *pItem,*pBody,*pData,*pValue;
	uint32 count,i;
	double value;
	TTime tTime;
	char szTmp[32];

	if(NULL == hBody)
		return;
	pBody = (cJSON *)hBody;
	Sec2Time(p->fresh[DATA_TYPE_DAY].lastTime,&tTime);
	snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02dT%02d:%02d:00.000+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min);
	pItem = cJSON_CreateObject();
	if(NULL == pItem)
		return;
	cJSON_AddItemToArray(pBody,pItem);
	cJSON_AddStringToObject(pItem,"timestamp",szTmp);
	cJSON_AddStringToObject(pItem,"timestartgather",szTmp);
	cJSON_AddStringToObject(pItem,"timeendgather",szTmp);
	cJSON_AddStringToObject(pItem,"additionalcheck","");
	pData = cJSON_CreateArray();
	if(NULL == pData)
		return;
	cJSON_AddItemToObject(pItem,"body",pData);
	count = ArraySize(g_model_map);
	for(i=0;i<count;i++)
	{
		//日共享数据，仅存遥脉数据
		if((g_model_map[i].type != DATA_TYPE_YM)&&(g_model_map[i].type != DATA_TYPE_XL))
			continue;
		if(!_get_model_value(g_model_map[i].iclass,g_model_map[i].index,&value))
			continue;
		pValue = cJSON_CreateObject();
		if(NULL == pItem)
			continue;
		cJSON_AddItemToArray(pData,pValue);
		cJSON_AddStringToObject(pValue, "name", g_model_map[i].name);
		if((g_model_map[i].type == DATA_TYPE_YM)
			||((g_model_map[i].type == DATA_TYPE_XL)&&((g_model_map[i].index%2) == 0)))
		{
			snprintf(szTmp,sizeof(szTmp),"%.4f", value);
		}
		else
		{
			Sec2Time((uint32)value,&tTime);
			snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02dT%02d:%02d:00.000+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min);
		}
		cJSON_AddStringToObject(pValue, "val", szTmp);
	}
}

static void _dbc_frozen_day(void)
{
	TPDInfo *p=pGetPdInfo();

	dataCenter_setFrozenEx(p->regInfo.name,p->guid,"day",_make_frozen_day);
	dataCenter_brdUpdateFrozenEx(p->regInfo.name,p->guid,"day",_make_frozen_day);
}

static void _rep_devOnline(void)
{
	TPDInfo *p = pGetPdInfo();
	DBC_Devstatus devInfo;
	TTime tTime;

	GetTime(&tTime);
	memset(&devInfo,0,sizeof(DBC_Devstatus));
	memcpy(devInfo.guid,p->guid,sizeof(devInfo.guid));
	memcpy(devInfo.model,p->regInfo.name,sizeof(devInfo.model));
	devInfo.dataValue = 1;
	snprintf(devInfo.timestamp,sizeof(devInfo.timestamp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec);
	dataCenter_brdDevstatus((HPARA)&devInfo,1);
	return;
}

static void _dbc_send(uint8 type)
{
	switch(type)
	{
	case DATA_TYPE_YX:
	case DATA_TYPE_YC:
	case DATA_TYPE_YM:
	case DATA_TYPE_ALL:							break;
	case DATA_TYPE_ONLINE:	_rep_devOnline();	break;
	case DATA_TYPE_MIN:		_dbc_frozen_min();	break;
	case DATA_TYPE_DAY:		_dbc_frozen_day();	break;
	}
}

//数据中心数据刷新
static void _dbc_fresh(void)
{
	TPDInfo *p = pGetPdInfo();
	uint32 nowTime = GetSec();
	uint8 i;

	for (i=0;i<DATA_TYPE_MAX;i++)
	{
		if(p->fresh[i].inter)
		{
			if(p->fresh[i].lastTime == 0)
				p->fresh[i].lastTime = nowTime;
			else if((p->fresh[i].lastTime/p->fresh[i].inter)
				!= (nowTime/p->fresh[i].inter))
			{
				p->fresh[i].lastTime = (nowTime/p->fresh[i].inter)*p->fresh[i].inter;
				_dbc_send(i);
			}
		}
	}
}

static void _onTimeOut(uint32 dwTimerID)
{
	if(_dbc_check())
		_dbc_fresh();
}

static BOOL _init_pd(HPARA hPara)
{
	_pd_init();
	os_OnCommand(MCMD_ONTIMEOUT, _onTimeOut);
	os_SetTimer(dwTimer_1s, dwTimer_1s);
	return TRUE;
}

//配电数据接口
void TK_JC_PD(HPARA hPara)
{
	StdTaskEntry(_init_pd,hPara,0);
}
#endif






