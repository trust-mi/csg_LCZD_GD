 ///////////////////////////////////////////////////////////////
//	文 件 名 : pdShare.c
//	文件功能 : 配电数据共享
//	作    者 : WANG.YL
//	创建时间 : 2025年11月14日
//	项目名称 : 
//	操作系统 : 
//	备    注 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "pdshare.h"
#include "module.h"
#ifdef FUNC_DATASHARE

extern void csg_dbasebuf_2_structdata(uint8 byType,uint8 *pBuf,uint32 datalen,HPARA hData);
extern BOOL db_WriteFrozenData(uint16 mpno,uint32 timestamp,uint32 dataCount,char** dataName,double *dataValue,uint8 frozentype);
extern BOOL db_WriteRealData(uint16 mpno,char** dataName, uint8 datatype,double* value,char **datastring ,int count, uint8 quality,char* time);

#define MAX_NUM 50

#define DCMETER BIT0
#define DCCCO   BIT1
#define DCSTA   BIT2
#define DCADC   BIT3

#define DCMETERDESC "metering"
#define DCCCODESC   "plccco"
#define DCSTADESC   "plcsta"

#define DCMETERADDR "900000000000"

#define DCMETERPORT "plc"
#define DCCCOPORT   "plc"
#define DCSTAPORT	"plc"

static uint8 modelflag = 0;
uint8 regflag = 0;	//0-meter 1-sta 2-cco 3-000
uint8 guidflag = 0; //0-meter 1-sta 2-cco
uint8 checkflag = 0;//0-devsta 1-real

#define MAX_DELNUM 256
typedef struct{
	uint16 rptr;
	uint16 wptr;
	uint8 addr[MAX_DELNUM][6];
	uint8 isNet[MAX_DELNUM];
	uint8 port[MAX_DELNUM];
}TDellist;

TDellist dellist= {0};
	
void set_pdshare_model(void)
{
	if ((modelflag&DCMETER) == 0)
	{
		if (dataCenter_setModel(DCMETERMODEL,Model_Meter,ArraySize(Model_Meter)))
			modelflag |= DCMETER;
		return;
	}
	if ((modelflag&DCCCO) == 0)
	{
		if (dataCenter_setModel(DCCCOMODEL,Model_CCO,ArraySize(Model_CCO)))
			modelflag |= DCCCO;
		return;
	}
	if ((modelflag&DCSTA) == 0)
	{
		if (dataCenter_setModel(DCSTAMODEL,Model_STA,ArraySize(Model_STA)))
			modelflag |= DCSTA;
		return;
	}
}

void del_pdshare_model(BOOL isMeter)
{
	DBC_DelModel pDelModel[3];
	
	snprintf(pDelModel[0].name,sizeof(pDelModel[0].name),"%s",DCMETERMODEL);
	snprintf(pDelModel[1].name,sizeof(pDelModel[1].name),"%s",DCSTAMODEL);
	snprintf(pDelModel[2].name,sizeof(pDelModel[2].name),"%s",DCCCOMODEL);
	
	if (isMeter)
		dataCenter_delModel(pDelModel,2);
	else
		dataCenter_delModel(pDelModel,3);
}

BOOL set_pdshare_dev(uint8 type,uint32 num,char addr[][14], uint8 *devtype, uint8 *port, char *nodeID,char* productID)
{
	DBC_Register dev_reg[MAX_NUM] = { 0 };
	uint32 byI;

	if(NULL == addr)
		return FALSE;

	for (byI=0;byI<min(MAX_NUM,num);byI++)
	{
		if (type == DCMETER)
		{
			strncpy(dev_reg[byI].name, DCMETERMODEL, sizeof(dev_reg[byI].name) - 1);
			strncpy(dev_reg[byI].desc, DCMETERDESC, sizeof(dev_reg[byI].desc) - 1);
			if (port)
			{
				if(port[byI] != 0x1F)
					snprintf(dev_reg[byI].port,32,"RS485_%d",port[byI]+1);
				else
					sprintf(dev_reg[byI].port, DCMETERPORT);
			}
			else
				sprintf(dev_reg[byI].port, DCMETERPORT);
		}
		else if (type == DCCCO)
		{
			strncpy(dev_reg[byI].name, DCCCOMODEL, sizeof(dev_reg[byI].name) - 1);
			strncpy(dev_reg[byI].desc, DCCCODESC, sizeof(dev_reg[byI].desc) - 1);
			strncpy(dev_reg[byI].port, DCCCOPORT, sizeof(dev_reg[byI].port) - 1);
		}
		else if (type == DCSTA)
		{
			strncpy(dev_reg[byI].name, DCSTAMODEL, sizeof(dev_reg[byI].name) - 1);
			strncpy(dev_reg[byI].desc, DCSTADESC, sizeof(dev_reg[byI].desc) - 1);
			strncpy(dev_reg[byI].port, DCSTAPORT, sizeof(dev_reg[byI].port) - 1);
		}
		strncpy(dev_reg[byI].addr, addr[byI], 12);
		sprintf(dev_reg[byI].manuID, "XXX");
		sprintf(dev_reg[byI].manuName, "XXX");
		sprintf(dev_reg[byI].ProType, "XXX");
		if (type == DCMETER)
		{
			if (devtype)
			{
				if (devtype[byI] == 3)
					sprintf(dev_reg[byI].deviceType, "TpMETER");
				else if (devtype[byI] == 2)
					sprintf(dev_reg[byI].deviceType, "MfMETER");
				else
					sprintf(dev_reg[byI].deviceType, "SpMETER");
			}
			else
				sprintf(dev_reg[byI].deviceType, "SpMETER");
		}
		else
		{
			sprintf(dev_reg[byI].deviceType, "XX");
		}
		dev_reg[byI].isReport = 0x01;
		sprintf(dev_reg[byI].nodeID, "%s", "");
		sprintf(dev_reg[byI].productID, "%s", "");
	}
	
	return dataCenter_setRegister(&dev_reg,min(MAX_NUM,num));
}

BOOL get_sharedev_guid(uint8 type,uint32 num,char addr[][14],char *out,uint16 *len,uint8 *port)
{
	DBC_Guid info[MAX_NUM] = { 0 };
	BOOL bRc = FALSE;
	uint32 byI;
	
	for (byI=0;byI<min(MAX_NUM,num);byI++)
	{
		if (type == DCMETER)
		{
			strncpy(info[byI].name, DCMETERMODEL, sizeof(info[byI].name) - 1);
			strncpy(info[byI].desc, DCMETERDESC, sizeof(info[byI].desc) - 1);
			if (port)
			{
				if(port[byI] != 0x1F)
					snprintf(info[byI].port,32,"RS485_%d",port[byI]+1);
				else
					sprintf(info[byI].port, DCMETERPORT);
			}
			else
				sprintf(info[byI].port, DCMETERPORT);
		}
		else if (type == DCCCO)
		{
			strncpy(info[byI].name, DCCCOMODEL, sizeof(info[byI].name) - 1);
			strncpy(info[byI].desc, DCCCODESC, sizeof(info[byI].desc) - 1);
			strncpy(info[byI].port, DCCCOPORT, sizeof(info[byI].port) - 1);
		}
		else if (type == DCSTA)
		{
			strncpy(info[byI].name, DCSTAMODEL, sizeof(info[byI].name) - 1);
			strncpy(info[byI].desc, DCSTADESC, sizeof(info[byI].desc) - 1);
			strncpy(info[byI].port, DCSTAPORT, sizeof(info[byI].port) - 1);
		}
		else if (type == DCADC)
		{//JC交采
			strncpy(info[byI].name, DCADCMODEL, sizeof(info[byI].name) - 1);
			strncpy(info[byI].desc, DCMETERDESC, sizeof(info[byI].desc) - 1);
			strncpy(info[byI].port, "rs485_0", sizeof(info[byI].port) - 1);
		}
		
		strncpy(info[byI].addr, addr[byI], sizeof(info[byI].addr) - 1);
	}
	
	bRc = dataCenter_getGuid(info,min(MAX_NUM,num), out,len);
	return bRc;
}

BOOL set_sharedev_delreg(uint8 type,uint32 num,char** addr)
{
	DBC_Delreg info[MAX_NUM] = { 0 };
	BOOL bRc = FALSE;
	uint32 byI;
	
	for (byI=0;byI<min(MAX_NUM,num);byI++)
	{
		if (type == DCMETER)
		{
			strncpy(info[byI].name, DCMETERMODEL, sizeof(info[byI].name) - 1);
			strncpy(info[byI].desc, DCMETERDESC, sizeof(info[byI].desc) - 1);
			strncpy(info[byI].port, DCMETERPORT, sizeof(info[byI].port) - 1);
		}
		else if (type == DCCCO)
		{
			strncpy(info[byI].name, DCCCOMODEL, sizeof(info[byI].name) - 1);
			strncpy(info[byI].desc, DCCCODESC, sizeof(info[byI].desc) - 1);
			strncpy(info[byI].port, DCCCOPORT, sizeof(info[byI].port) - 1);
		}
		else if (type == DCSTA)
		{
			strncpy(info[byI].name, DCSTAMODEL, sizeof(info[byI].name) - 1);
			strncpy(info[byI].desc, DCSTADESC, sizeof(info[byI].desc) - 1);
			strncpy(info[byI].port, DCSTAPORT, sizeof(info[byI].port) - 1);
		}
		
		sprintf(info[byI].addr, "%s", addr[byI]);
	}
	
	bRc = dataCenter_repDelRegister(info,min(MAX_NUM,num));
	return bRc;
}

void write_frozen_data(uint16 mpno, uint32 frozentime, uint32 id, uint8 *pBuf, uint16 wlen)
{
    uint8 byI;
	uint8 valid = 0;
	int32 raw_value = 0;
    DATA_SET_UNION uDataSet;
    double val[5] = {0};
    const FROZEN_DATA_CONFIG *config = NULL;
    
	if(!sys_dataShare())
		return;
//	log_trace("write frozen %X",id);
    for (byI= 0;byI < ArraySize(frozen_config); byI++) 
	{
        if (frozen_config[byI].id == id)
		{
            config = &frozen_config[byI];
            break;
        }
    }
    
    if (config == NULL)
        return;
  
    memset((uint8*)&uDataSet, 0, sizeof(uDataSet));
    
    csg_dbasebuf_2_structdata(config->data_type, pBuf, wlen, &uDataSet);
    
    for (byI = 0; byI < config->item_count; byI++) 
	{
		switch (config->data_type) 
		{
		case MTP_AI_VOL:
		case MTP_RR_VOL:
			valid = uDataSet.dvt.validflag & (1 << byI);
			raw_value = uDataSet.dvt.vol_val[byI];
			break;
		case MTP_RR_CUR:
		case MTP_RR_I0:
		case MTP_AI_CUR:
		case MTP_AI_I0:
			valid = uDataSet.dct.validflag & (1 << byI);
			raw_value = uDataSet.dct.curr_val[byI];
			break;
		case MTP_RR_PWR:
		case MTP_AI_PWR:
			valid = uDataSet.dpt.validflag & (1 << byI);
			raw_value = uDataSet.dpt.pwr_val[byI];
			break;
		case MTP_RR_PF:
		case MTP_AI_PF:
			valid = uDataSet.dft.validflag & (1 << byI);
			raw_value = uDataSet.dft.factor_val[byI];
			break;
		case MTP_CI:
		case MTP_DCI:
			valid = uDataSet.ent.validflag & (1 << byI);
			raw_value = uDataSet.ent.dd[byI];
			break;
		default:
			valid = 0;
			raw_value = 0;
			break;
		}
    
		if (valid) 
		{
			val[byI] = (double)raw_value / config->divisor;
		} 
		else 
		{
			val[byI] = 0.0;
		}
	}
	if (config->data_type == MTP_DCI)
		db_WriteFrozenData(mpno, frozentime, config->item_count, (char**)config->names, val, 1);
	else
		db_WriteFrozenData(mpno, frozentime, config->item_count, (char**)config->names, val, 0);
}

void write_real_nmdata(void)
{
	TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
	static uint16 mpno = 0;
	uint16 byI,num = 0,devnum = 0;
	char data[3][33] = {0};
	char *dataname[] = {"tgModlAssetNum", "tgManuCode", "tgModlSWVer"};
	char *datastring[3] = {0};
	uint8 index;

	for (byI=0;byI<3;byI++)
	{
		datastring[byI] = data[byI];
	}
	
	for (byI=mpno;byI<CSG_MAX_MP_NUM;byI++)
	{
		if (csg_mp_IsValid(byI))
		{
			if (byI == 0)
			{
				index = module_getFunIndex(MODULE_TYPE_LOCAL,1);
				if(0xFF != index)
				{	
					module_getIndexInfo(index,5,data[num++],25);
					module_getIndexInfo(index,0,data[num++],3);
					module_getIndexInfo(index,1,data[num++],3);
				}
			}
			else
			{
				memcpy(data[num++],pNodeInfo->tNodeArry[byI].szAssetCode,32);
#if EN_ZLOG
				log_trace("%s %s",pNodeInfo->tNodeArry[byI].szAssetCode,data[num-1]);
#endif
				memcpy(data[num++],pNodeInfo->tNodeArry[byI].szFac,2);
				memcpy(data[num++],pNodeInfo->tNodeArry[byI].byVer,2);
			}
			db_WriteRealData(byI,dataname,1,NULL,datastring,num,0,NULL);
			num = 0;
			devnum++;
			if (devnum > 10)//最多10条
			{
				mpno = byI+1;
				return;
			}	
		}
	}
	if (byI == CSG_MAX_MP_NUM)
	{
		mpno = 0;
		checkflag |= BIT1;
	}
}

void write_soe(uint16 mpno,uint8 type,uint8 status)
{
	DBC_Soe soeInfo = {0};
	TTime time;

	if(!sys_dataShare())
		return;

	GetTime(&time);
	csg_mp_GetGuid(mpno,NULL,soeInfo.guid);
	if (mpno == 0)
	{
		strncpy(soeInfo.model, DCADCMODEL, sizeof(soeInfo.model) - 1);
	}
	else
	{
		strncpy(soeInfo.model, DCMETERMODEL, sizeof(soeInfo.model) - 1);
	}
	soeInfo.ishappen = status;
	sprintf(soeInfo.timestamp, "%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", time.wYear, time.Mon, time.Day, time.Hour, time.Min, time.Sec, time.wMSec);
	if (type == 0)
	{//停上电
		memcpy(soeInfo.eventname,"tgPowerCutAlarm",32);
	}
	else if (type == 1)
	{
		memcpy(soeInfo.eventname,"tgPowerOnAlarm",32);
	}
	dataCenter_setSoe((HPARA)&soeInfo);
	dataCenter_brdUpdatesoe((HPARA)&soeInfo);
}

void check_meter_register(void)
{
	CSG_METER_T *p_mp;
	char addr[MAX_NUM][14];
	char devtype[MAX_NUM] = {0};
	char port[MAX_NUM] = {0};
	char staaddr[MAX_NUM][14];
	uint8 p_addr[6];
	uint8 num = 0,stanum = 0;
	uint16 byI;
	BOOL isRegistered,isNetworkDevice,isNetworkRegistered;
	
	for (byI = 1; byI < CSG_MAX_MP_NUM; byI++) 
	{
		p_mp = pGetMeter(byI);
		isRegistered = (p_mp->cfg.pdinfo.flag & BIT0) == 0;
		isNetworkDevice = (p_mp->cfg.basic.nport == 0x1F);
		isNetworkRegistered = ((p_mp->cfg.pdinfo.flag & BIT2) == 0);
		if (p_mp->cfg.basic.nvalid) 
		{
			if(check_dataSame(p_mp->cfg.basic.addr.szaddr,6,0))
				continue;
			memcpy(p_addr, p_mp->cfg.basic.addr.szaddr, 6);
			InvertBuf(6, p_addr);
			if (isRegistered) 
			{
				devtype[num] = p_mp->cfg.basic.ntype;
				port[num] = p_mp->cfg.basic.nport;
				Oct2Str(p_addr, 6, addr[num++], 13);
				//注册及广播
				p_mp->cfg.pdinfo.flag |= BIT7;
				p_mp->cfg.pdinfo.flag |= BIT6;
				if (isNetworkDevice && isNetworkRegistered) 
					Oct2Str(p_addr, 6, staaddr[stanum++], 13);
			} 
			else if (isNetworkDevice && isNetworkRegistered) 
				Oct2Str(p_addr, 6, staaddr[stanum++], 13);
		}
		else
			p_mp->cfg.pdinfo.flag = 0;
		if (num >= MAX_NUM || stanum >= MAX_NUM)
			break;
	}
	if((num == 0) && (stanum == 0))
	{
		regflag |= 0x03;
		return;
	}
	if (num)
	{
		if (set_pdshare_dev(DCMETER,num,addr,devtype,port,NULL,NULL))
		{
			for (byI=1;byI<CSG_MAX_MP_NUM;byI++)
			{
				p_mp = pGetMeter(byI);
				if (p_mp->cfg.basic.nvalid && ((p_mp->cfg.pdinfo.flag&BIT0) == 0))
				{
					p_mp->cfg.pdinfo.flag |= BIT0;
					num--;
					if (num == 0)
						break;
				}
			}
		}
		return;
	}
	if (stanum)
	{
		if (set_pdshare_dev(DCSTA,stanum,staaddr,NULL,NULL,NULL,NULL))
		{
			for (byI=1;byI<CSG_MAX_MP_NUM;byI++)
			{
				p_mp = pGetMeter(byI);
				if (p_mp->cfg.basic.nvalid && ((p_mp->cfg.pdinfo.flag&BIT2) == 0))
				{
					if(p_mp->cfg.basic.nport == 0x1F)
					{
						p_mp->cfg.pdinfo.flag |= BIT2;
						stanum--;
						if (stanum == 0)
							break;
					}

				}
			}
		}
		return;
	}
}

void check_meter_guid(void)
{
	CSG_METER_T *p_mp;
	char addr[MAX_NUM][14];
	char staaddr[MAX_NUM][14];
	char pBuf[MAX_NUM*100];
	char port[MAX_NUM] = {0};
	uint8 p_addr[6];
	uint8 num = 0,stanum = 0;
	uint16 byI,len = MAX_NUM*100;
	DBC_Rxguid *pRx;
	TGuid *pGuidArray;

	for (byI=1;byI<CSG_MAX_MP_NUM;byI++)
	{
		p_mp = pGetMeter(byI);
		if (p_mp->cfg.basic.nvalid)
		{
			if ((p_mp->cfg.pdinfo.flag&BIT0) && ((p_mp->cfg.pdinfo.flag&BIT1) == 0))
			{
				port[num] = p_mp->cfg.basic.nport;
				memcpy(p_addr,p_mp->cfg.basic.addr.szaddr,6);
				InvertBuf(6,p_addr);
				Oct2Str(p_addr,6,addr[num++],13);
			}
			if ((p_mp->cfg.pdinfo.flag&BIT2) && ((p_mp->cfg.pdinfo.flag&BIT3) == 0))
			{
				memcpy(p_addr,p_mp->cfg.basic.addr.szaddr,6);
				InvertBuf(6,p_addr);
				Oct2Str(p_addr,6,staaddr[stanum++],13);
			}
			if (num >= MAX_NUM || stanum >= MAX_NUM)
				break;
		}
	}
	if ((num == 0) && (stanum == 0))
	{
		guidflag |= 0x03;
		return;
	}
	if (num)
	{
		if (get_sharedev_guid(DCMETER,num,addr,pBuf,&len,port))
		{
			pRx = (DBC_Rxguid *)pBuf;
			pGuidArray = (TGuid*)(pBuf + sizeof(DBC_Rxguid));
			pRx->item = pGuidArray;
			for (byI=0;byI<pRx->Count;byI++)
			{
				Str2Oct(pRx->item[byI].addr,p_addr,6);
				InvertBuf(6,p_addr);
				csg_mp_SetGuid(p_addr,pRx->item[byI].guid,64,FALSE);
			}
		}
		return;
	}
	if (stanum)
	{
		if (get_sharedev_guid(DCSTA,stanum,staaddr,pBuf,&len,NULL))
		{
			pRx = (DBC_Rxguid *)pBuf;
			pGuidArray = (TGuid*)(pBuf + sizeof(DBC_Rxguid));
			pRx->item = pGuidArray;
			for (byI=0;byI<pRx->Count;byI++)
			{
				Str2Oct(pRx->item[byI].addr,p_addr,6);
				InvertBuf(6,p_addr);
				csg_mp_SetStaGuid(p_addr,pRx->item[byI].guid,64,FALSE);
			}
		}
		return;
	}
}

static void check_cco_register(void)
{	
	char addr[1][14];
	strncpy(addr[0], DCMETERADDR, sizeof(addr[0]) - 1);
	if (set_pdshare_dev(DCCCO,1,addr,NULL,NULL,NULL,NULL))
		regflag |= BIT2;
}

static void check_cco_guid(void)
{
	DBC_Rxguid *pRx;
	char pBuf[2028];
	uint16 len = 2048,byI;
	uint8 p_addr[6];
	char addr[1][14];
	strncpy(addr[0], DCMETERADDR, sizeof(addr[0]) - 1);
	if (get_sharedev_guid(DCCCO,1,addr,pBuf,&len,NULL))
	{
		pRx = (DBC_Rxguid *)pBuf;
		for (byI=0;byI<pRx->Count;byI++)
		{
			csg_mp_SetStaGuid(p_addr,pRx->item[byI].guid,64,TRUE);
			guidflag |= BIT2;
		}
	}
}

static void check_jc_guid(void)
{
	DBC_Rxguid *pRx;
	char pBuf[2028];
	uint16 len = 2048,byI;
	uint8 p_addr[6];
	char addr[1][14];
	strncpy(addr[0], "000000000000", sizeof(addr[0]) - 1);
	if (get_sharedev_guid(DCADC,1,addr,pBuf,&len,NULL))
	{
		pRx = (DBC_Rxguid *)pBuf;
		for (byI=0;byI<pRx->Count;byI++)
		{
			csg_mp_SetGuid(p_addr,pRx->item[byI].guid,64,TRUE);
			guidflag |= BIT3;
		}
	}
}
static void check_stadev_status(void)
{
	CSG_METER_T *p_mp;
	uint8 num = 0;
	static uint16 byI = 0;
	DBC_Devstatus pDev[MAX_NUM];
	TTime tTime;

	GetTime(&tTime);
	for (;byI<CSG_MAX_MP_NUM;byI++)
	{
		p_mp = pGetMeter(byI);
		if (p_mp->cfg.basic.nvalid)
		{
			if ((p_mp->cfg.pdinfo.flag&BIT3))
			{
				if(strlen(p_mp->cfg.pdinfo.staguid) == 0)
					continue;
				if (byI == 0)
				{
					strncpy(pDev[num].model, DCCCOMODEL, sizeof(pDev[num].model) - 1);
				}
				else
				{
					strncpy(pDev[num].model, DCSTAMODEL, sizeof(pDev[num].model) - 1);
				}
				memcpy(pDev[num].guid,p_mp->cfg.pdinfo.staguid,64);
				pDev[num].dataValue = (p_mp->cfg.pdinfo.flag & BIT7) ? 1 : 0;
//				app_Trace("check_stadev_status mp %d %s online %X %p",byI,pDev[num].guid,p_mp->cfg.pdinfo.flag,p_mp);
				sprintf(pDev[num].timestamp, "%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec);
				num++;
			}
			if (num >= MAX_NUM)
				break;
		}
	}
	if (byI == CSG_MAX_MP_NUM)
	{
		checkflag |= BIT0;
		byI = 0;
		//return;
	}
	if (num > 0)
	{
		dataCenter_brdDevstatus((HPARA)pDev,num);
	}
	return;
}

static void check_meterdev_status(void)
{
	CSG_METER_T *p_mp;
	uint8 num = 0;
	static uint16 byI = 1;
	DBC_Devstatus pDev[MAX_NUM];
	TTime tTime;
	
	GetTime(&tTime);
	for (;byI<CSG_MAX_MP_NUM;byI++)
	{
		p_mp = pGetMeter(byI);
		if (p_mp->cfg.basic.nvalid)
		{
			if ((p_mp->cfg.pdinfo.flag&BIT1))
			{
				strncpy(pDev[num].model, DCMETERMODEL, sizeof(pDev[num].model) - 1);
				memcpy(pDev[num].guid,p_mp->cfg.pdinfo.guid,64);
				pDev[num].dataValue = (p_mp->cfg.pdinfo.flag & BIT7) ? 1 : 0;
				sprintf(pDev[num].timestamp, "%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec);
				num++;
			}
			if (num >= MAX_NUM)
				break;
		}
	}
	if (byI == CSG_MAX_MP_NUM)
	{
		checkflag |= BIT2;
		byI = 1;
		//return;
	}
	if (num > 0)
	{
		dataCenter_brdDevstatus((HPARA)pDev,num);
	}
	return;
}

//清除子设备所有标志
void clear_meterdev_flag(void)
{
	CSG_METER_T *p_mp;
	uint16 byI = 1;

	for (;byI<CSG_MAX_MP_NUM;byI++)
	{
		p_mp = pGetMeter(byI);
		if (p_mp->cfg.basic.nvalid)
		{
			p_mp->cfg.pdinfo.flag = 0;
		}
	}
	return;
}

void add_del_dev(uint8 *addr,uint8 isNet,uint8 port)
{
    if (addr == NULL)
        return;
    if (((dellist.wptr + 1) % MAX_DELNUM) == dellist.rptr) 
	{
        dellist.rptr = (dellist.rptr + 1) % MAX_DELNUM;
    }
    memcpy(dellist.addr[dellist.wptr], addr, 6);
	InvertBuf(6,(uint8*)dellist.addr[dellist.wptr]);
	dellist.isNet[dellist.wptr] = isNet;
	dellist.port[dellist.wptr] = port;
    dellist.wptr = (dellist.wptr + 1) % MAX_DELNUM;
}

int get_del_count(void)
{
    if (dellist.wptr >= dellist.rptr) {
        return dellist.wptr - dellist.rptr;
    } else {
        return MAX_DELNUM - dellist.rptr + dellist.wptr;
    }
}

int get_del_dev(char *addr,uint8 *isNet,uint8 *port)
{
    if (addr == NULL) 
        return -1;
    
    if (dellist.rptr == dellist.wptr) 
        return 0; 
    memcpy(addr, dellist.addr[dellist.rptr], 6);  
	*isNet = dellist.isNet[dellist.rptr];
	*port = dellist.port[dellist.rptr];
    dellist.rptr = (dellist.rptr + 1) % MAX_DELNUM;
    return 1; 
}

static void check_dev_delreg(void)
{
	DBC_Delreg pDel[MAX_NUM];
	uint16 byI;
	char addr[6];
	uint8 isNet = 0,num = 0,port = 0;

	if (dellist.rptr == dellist.wptr)
		return;

	for (byI=0;byI<get_del_count();byI++)
	{
		get_del_dev(addr,&isNet,&port);
		strncpy(pDel[num].name, DCMETERMODEL, sizeof(pDel[num].name) - 1);
		strncpy(pDel[num].desc, DCMETERDESC, sizeof(pDel[num].desc) - 1);
		if(port != 0x1F)
			snprintf(pDel[num].port,128,"RS485_%d",port+1);
		else
			sprintf(pDel[num].port, DCMETERPORT);
		Oct2Str((uint8*)addr,6,pDel[num].addr,13);
		num++;
		if (isNet)
		{
			strncpy(pDel[num].name, DCSTAMODEL, sizeof(pDel[num].name) - 1);
			strncpy(pDel[num].desc, DCSTADESC, sizeof(pDel[num].desc) - 1);
			strncpy(pDel[num].port, DCSTAPORT, sizeof(pDel[num].port) - 1);
			Oct2Str((uint8*)addr,6,pDel[num].addr,13);
			num++;
		}
		if (num >= (MAX_NUM-1))
			break;
	}
	dataCenter_repDelRegister((HPARA)pDel,num);
}

void checkDBPdDev(void)
{
	static uint32 Sec = 0;
	
	if(!sys_dataShare())
		return;
	if ((GetSec()-Sec)>300)
	{
		Sec = GetSec();
		checkflag &= ~BIT0;
		checkflag &= ~BIT1;
		checkflag &= ~BIT2;
	}
	//模型设置
	if ((modelflag & 0x07) != 0x07)
	{
		set_pdshare_model();
		return;
	}
	//cco注册
	if ((regflag & BIT2) == 0)
	{
		check_cco_register();
		return;
	}
	//ccoguid
	if ((guidflag & BIT2) == 0)
	{
		check_cco_guid();
		return;
	}
	if ((guidflag & BIT3) == 0)
	{
		check_jc_guid();
		return;
	}
	//设备注册
	if ((regflag & 0x03) != 0x03)
	{
		check_meter_register();
		return;
	}
	//设备guid
	if ((guidflag & 0x03) != 0x03)
	{
		check_meter_guid();
		return;
	}
	//设置设备状态
	if ((checkflag & BIT0) == 0)
	{
		check_stadev_status();
		return;
	}
	if ((checkflag & BIT1) == 0)
	{	
		write_real_nmdata();
		return;
	}
	if ((checkflag & BIT2) == 0)
	{	
		check_meterdev_status();
		return;
	}
	if ((regflag & BIT3) == 0)
	{//防护之前有0地址注册
		uint8 addr[6] = {0};
		add_del_dev(addr,FALSE,0x1F);
		regflag |= BIT3;
	}
	//取消注册
	{
		check_dev_delreg();
		return;
	}
}
#endif