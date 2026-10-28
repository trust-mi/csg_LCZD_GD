///////////////////////////////////////////////////////////////
//	文 件 名 : sysPara.c
//	文件功能 : 终端通用参数接口
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : APPS
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "../../CSG2019/CSG2019.h"
#include "SdataCenter.h"
#include "csgFunc.h"

extern uint32 sys_GetDataIdOffset(uint8 type,uint32 dataid);
extern uint16 sys_GetDataIdSize(uint32 dataid);
extern uint32 sys_GetOffsetInDataSet(uint32 dataid, uint32 *pSetid);
extern BOOL sys_GetDataIdInfo(uint32 dataid,TFunction_dataset *pDataSet);
extern uint16 sys_get_exact_len(uint32 dataid,uint8 *pData);
extern void task_get_csgxxtask_cfg(uint16 wNo,TCSGXTaskCfg *pcfg);
extern void task_ClearAllMemInfo(void);
extern uint8 sys_get_metpara_num(void);
extern uint32 sys_get_metpara_id(uint8 index);
extern void SetInitDispStatus(void);
extern BOOL ondeal_CSGSetMeterPara(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len);

typedef struct _TCachePara{
	uint32  dataid;
	uint32  visitcount;
}TCachePara;

static TCachePara _cache_syspara[1200]={0}; /* 系统参数cache列表 */
static unsigned char _cache_metpara[CSG_MAX_MP_NUM]={0}; /* 测量点参数cache列表 */
static unsigned char _update_metpara[CSG_MAX_MP_NUM]={0};/* 测量点参数更新列表  */

TCsgCfg g_sys_csg_para;

TOTPCfg g_sys_otp_cfg;

TCsgCfg *pGetCsgCfg(void)
{
    return &g_sys_csg_para;
}

TOTPCfg *pGetOTPCfg(void)
{
	return &g_sys_otp_cfg;
}

void cache_add_dataid(uint8 paratype,uint16 mpno,uint32 dataid)
{//把dataid添加到cache列表中
    uint32 i,size=ArraySize(_cache_syspara);
	uint32 sindex = size;
	
	if(paratype == PARA_MET0)
	{
		if((mpno < ArraySize(_cache_metpara)) && (dataid == 0))
		{
			_cache_metpara[mpno] = 1;
		}
	}
	else
	{
		for(i=0; i<size; i++)
		{
			if(_cache_syspara[i].dataid == dataid)
				return;
			else if(_cache_syspara[i].dataid == 0)
			{
				if(sindex >= size)
					sindex = i;
			}
		}
		if(sindex >= size) /* cache is full */
		{
			for(i=0; i<size; i++)
			{
				/* visitcount -= 10, equal to 0, reset */
				if(_cache_syspara[i].visitcount < 10)
				{
					_cache_syspara[i].dataid = 0;
					_cache_syspara[i].visitcount = 0;
					sindex = i;
				}
				else
				{
					_cache_syspara[i].visitcount -= 10;
				}
			}
		}
		
		if(sindex < size)
		{
			_cache_syspara[sindex].dataid = dataid;
			_cache_syspara[sindex].visitcount = 1;
		}
	}
}

void cache_remove_dataid(uint8 paratype,uint16 mpno,uint32 dataid)
{//从cache队列中移除dataid
	uint32 i,size=ArraySize(_cache_syspara);
	if(paratype == PARA_MET0)
	{
		if(mpno < ArraySize(_cache_metpara))
		{
			_cache_metpara[mpno] = 0;
		}
	}
	else
	{
		for(i=0; i<size; i++)
		{
			if(_cache_syspara[i].dataid == dataid)
			{
				_cache_syspara[i].dataid = 0;
				_cache_syspara[i].visitcount = 0;
				break;
			}
		}
	}	
}

BOOL cache_is_exist_dataid(uint8 paratype,uint16 mpno,uint32 dataid)
{
	uint32 i,size=0;
	
	if(paratype == PARA_MET0)
	{
		if(mpno < ArraySize(_cache_metpara))
		{
			if(_cache_metpara[mpno] == 1)
				return TRUE;
		}
	}
	else
	{
		size = ArraySize(_cache_syspara);
		for(i=0; i<size; i++)
		{
			if(_cache_syspara[i].dataid == dataid)
			{
				_cache_syspara[i].visitcount++;
				return TRUE;
			}
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_MemParaRead
//	函数功能 : 内存存放参数读接口
//	处理过程 :
//	备    注 : 依据csg_func_dataset结构里的定义执行
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : BOOL
//	参数说明 : mNo 测量点号 dataid 数据id
///////////////////////////////////////////////////////////////
BOOL sys_MemParaRead(uint16 mNo,uint32 dataid,TFunction_dataset *pds,HPARA hPARA)
{
	TCsgCfg *pSysPara=pGetCsgCfg();
	uint32 dwOffset=sys_GetDataIdOffset(pds->data_type,dataid);
	uint16 wSize=((pds->data_size==INVALID_LEN) ? pds->data_maxsize : pds->data_size);
	uint32 headlen,len = 0;

	if(0xFFFFFFFF == dwOffset)
		return FALSE;
	if(!cache_is_exist_dataid(pds->data_type,mNo,dataid))
		return FALSE;
	if(pds->data_type == PARA_SYS0)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->BaseBuffer))
			return FALSE;
		memcpy(hPARA,&pSysPara->BaseBuffer[dwOffset],wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK0)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->paraTskBuff))
			return FALSE;
		memcpy(hPARA,&pSysPara->paraTskBuff[dwOffset],wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK1)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->commTskBuff))
			return FALSE;
		if(pds->data_size == INVALID_LEN)
		{
			if(pSysPara->commTskBuff[dwOffset] == dt_octet_str)
			{
				headlen = 1;
				headlen += get_length_buffer(&pSysPara->commTskBuff[dwOffset+1],&len);
				memcpy(hPARA,&pSysPara->commTskBuff[dwOffset],headlen+len);
			}
			//else
			//	return FALSE;
		}
		else
			memcpy(hPARA,&pSysPara->commTskBuff[dwOffset],wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK2)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->tranTskBuff))
			return FALSE;
		memcpy(hPARA,&pSysPara->tranTskBuff[dwOffset],wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK3)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->metrTskBuff))
			return FALSE;
		memcpy(hPARA,&pSysPara->metrTskBuff[dwOffset],wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK4)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->pushTskBuff))
			return FALSE;
		memcpy(hPARA,&pSysPara->pushTskBuff[dwOffset],wSize);
		return TRUE;
	}
    else if(pds->data_type == PARA_EVNT)
	{
		if(mNo > 32)
			return FALSE;
		memcpy(hPARA,&pSysPara->allEvntBuff[mNo*pds->data_maxsize],wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_MET0)
	{
		if(mNo >= CSG_MAX_MP_NUM)
			return FALSE;
		memcpy(hPARA,&pSysPara->metCfgs[mNo].mpinfo[dwOffset],wSize);
		return TRUE;
	}
	return FALSE;
}

BOOL sys_MemParaWrite(uint16 mNo,uint32 dataid,TFunction_dataset *pds,HPARA hPARA,uint16 wlen)
{
	TCsgCfg *pSysPara=pGetCsgCfg();
	uint32 dwOffset=sys_GetDataIdOffset(pds->data_type,dataid);
	uint16 wSize=((pds->data_size==INVALID_LEN) ? wlen : pds->data_size);

	if(0xFFFFFFFF == dwOffset)
		return FALSE;
	cache_add_dataid(pds->data_type,mNo,dataid);
	if(wlen == 0)
		return FALSE;
	if(pds->data_type == PARA_SYS0)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->BaseBuffer))
			return FALSE;
		memcpy(&pSysPara->BaseBuffer[dwOffset],hPARA,wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK0)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->paraTskBuff))
			return FALSE;
		memcpy(&pSysPara->paraTskBuff[dwOffset],hPARA,wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK1)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->commTskBuff))
			return FALSE;
		memcpy(&pSysPara->commTskBuff[dwOffset],hPARA,wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK2)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->tranTskBuff))
			return FALSE;
		memcpy(&pSysPara->tranTskBuff[dwOffset],hPARA,wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK3)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->metrTskBuff))
			return FALSE;
		memcpy(&pSysPara->metrTskBuff[dwOffset],hPARA,wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_TSK4)
	{
		if((uint32)(dwOffset+wSize) > sizeof(pSysPara->pushTskBuff))
			return FALSE;
		memcpy(&pSysPara->pushTskBuff[dwOffset],hPARA,wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_EVNT)
	{
		if(mNo > 32)
			return FALSE;
		memcpy(&pSysPara->allEvntBuff[mNo*pds->data_maxsize],hPARA,wSize);
		return TRUE;
	}
	else if(pds->data_type == PARA_MET0)
	{
		if(mNo >= CSG_MAX_MP_NUM)
			return FALSE;
		memcpy(&pSysPara->metCfgs[mNo].mpinfo[dwOffset],hPARA,wSize);
		return TRUE;
	}
	return FALSE;
}

static void _load_all_metpara(uint16 mpno,TFunction_dataset *pds)
{//从数据库加载指定测量点所有参数
	DBC_READDATA_T dbRds[DBC_MAX_READ_NUM]={0};
	uint32 dataid;
	uint8 i,j,paranum,readnum=0;
	uint8 Buf[1024] = {0};
	
	paranum = sys_get_metpara_num();
	
	for(i=0; i<paranum; i++)
	{
		dataid = sys_get_metpara_id((uint8)(i+1));
		SET_DBC_ReadData_T(&dbRds[readnum],mpno,0x04,dataid);
		readnum++;
		if((readnum >= DBC_MAX_READ_NUM) || (i == (paranum-1)))
		{
			if(dataCenter_mult_ReadNormalData(&dbRds[0],readnum,Buf,sizeof(Buf)))
			{
				DBC_READDATA_RESP_T *presp = (DBC_READDATA_RESP_T *)Buf;
				DBC_NORMDATA_RESP_T *pNormal = (DBC_NORMDATA_RESP_T *)&presp->dataitem;
				for(j=0; j<presp->arrynum; j++)
				{
					if(pNormal->datalen)
					{
						sys_MemParaWrite(mpno,pNormal->dataid,pds,pNormal->databuf,pNormal->datalen);
						pNormal = (DBC_NORMDATA_RESP_T *)((uint8*)pNormal + sizeof(DBC_NORMDATA_RESP_T) + pNormal->datalen - 1);
					}
					else
						pNormal = (DBC_NORMDATA_RESP_T *)((uint8*)pNormal + sizeof(DBC_NORMDATA_RESP_T));
				}
			}	
			readnum = 0;
		}
	}
	cache_add_dataid(PARA_MET0,mpno,0);
}

uint8 sys_metparaWrite(uint16 mNo,uint32 dataid,uint8 *pData)
{//写特定测量点参数到内存(E080000F,E080001F)
TCsgCfg *pSysPara=pGetCsgCfg();
TFunction_dataset ds;
uint32 offset_0 = sys_GetDataIdOffset(PARA_MET0,0xE080000F);
uint32 offset_1 = sys_GetDataIdOffset(PARA_MET0,0xE080001F);
uint32 dwOffset = 0;
uint8 Buf[512] = {0};

	if( !sys_GetDataIdInfo(dataid,&ds) )
		return EDC_NO_DATA_ITEM;
	if(dataid >= 0xE0800010)
		dwOffset = offset_1 + sys_GetOffsetInDataSet(dataid,NULL);
	else
		dwOffset = offset_0 + sys_GetOffsetInDataSet(dataid,NULL);
	if(dwOffset < sizeof(pSysPara->metCfgs[0].mpinfo))
	{
		cache_add_dataid(PARA_MET0,mNo,0);
		
		if((dataid==0xE080000F) || ((dataid >= 0xE0800002) && (dataid <= 0xE080000D)))
		{//整体或者分项设置时
			memcpy(Buf,&pSysPara->metCfgs[mNo].mpinfo[offset_0],sizeof(TCSG_E080000F));
			memcpy(&Buf[dwOffset-offset_0],pData,ds.data_size);
			if(FALSE == syschk_MeterRepeat(mNo,dataid,Buf))
				return EDC_ILLEGAL_SETTING;
			ondeal_CSGSetMeterPara(mNo,0xE080000F,Buf,ds.data_size);
		}
		memcpy(&pSysPara->metCfgs[mNo].mpinfo[dwOffset],pData,ds.data_size);
		_update_metpara[mNo] = 1;
		return EDC_OK;
	}
	return EDC_ILLEGAL_SETTING;
}

void chk_metpara_update(void)
{//把内存测量点参数更新到数据库
uint8 Buf[256] = {0};
uint8 Buf2[256] = {0};
uint16 i;
uint32 dataId;
TFunction_dataset ds;
DBC_WRITEDATA_T dbWrArry[2];

	for(i=0; i<CSG_MAX_MP_NUM; i++)
	{
		if(_update_metpara[i] == 1)
		{
			_update_metpara[i] = 0;
			memset(Buf,0,sizeof(Buf));
			memset(Buf2,0,sizeof(Buf2));
			//write to db
			dataId = 0xE080000F;
			sys_GetDataIdInfo(dataId,&ds);
			sys_MemParaRead(i,dataId,&ds,Buf);
			dbWrArry[0].metid     = i;
			dbWrArry[0].afn       = 0x04;
			dbWrArry[0].dataid    = dataId;
			dbWrArry[0].datalen   = ds.data_size;
			dbWrArry[0].pdatabuff = Buf;

			dataId = 0xE080001F;
			sys_GetDataIdInfo(dataId,&ds);
			sys_MemParaRead(i,dataId,&ds,Buf2);
			dbWrArry[1].metid     = i;
			dbWrArry[1].afn       = 0x04;
			dbWrArry[1].dataid    = dataId;
			dbWrArry[1].datalen   = ds.data_size;
			dbWrArry[1].pdatabuff = Buf2;

			dataCenter_mult_WriteNormalData(&dbWrArry[0],2,NULL,0);
			//clear cache
			cache_remove_dataid(PARA_MET0,i,0);
		}
	}
}

void task_check_clear_startup(void)
{//清除上次采集任务时间（终端上电开机执行一次）
TCsgCfg *pSysPara=pGetCsgCfg();
TCSGXTaskCfg cfg;
int ptnum=0;
int i,no;
	
	if(NULL == pSysPara)
		return;
	ptnum = ArraySize(pSysPara->OldTaskTime);
	for(i=1; i<=MASTER_CJ_TASK_NUM; i++)
	{
		memset(&cfg,0,sizeof(cfg));
		task_get_csgxxtask_cfg((uint16)i,&cfg);
		if(!cfg.byIsValid)
			continue;
//		if(cfg.byPeriodUnit==2 && cfg.byPeriod==1)
		{
			for(no=0; no<ptnum; no++)
				pSysPara->OldTaskTime[no][i] = 0;
		}
	}
}

void task_clear_all(void)
{//清除任务所有参数及运行信息
	TCsgCfg *pSysPara=pGetCsgCfg();
	
	if(pSysPara)
	{
		memset(pSysPara->commTskBuff,0,sizeof(pSysPara->commTskBuff));
		memset(pSysPara->tranTskBuff,0,sizeof(pSysPara->tranTskBuff));
		memset(pSysPara->metrTskBuff,0,sizeof(pSysPara->metrTskBuff));
		memset(pSysPara->pushTskBuff,0,sizeof(pSysPara->pushTskBuff));
	}
	task_ClearAllMemInfo();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : clear_taskcfg_factory
//	函数功能 : 清除厂家扩展的任务配置
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年9月5日
//	返 回 值 :
//	参数说明 : void
///////////////////////////////////////////////////////////////
void clear_taskcfg_factory(void)
{
	TCSG_E0000200 ChlCfg;
	DBC_WRITEDATA_T dbWrArry[20];
	uint32 dataId=0;
	uint8 i;
	
	//有效抄表通道定义
    ChlCfg.meterReadBaseTime.byYear = 0x00;
	ChlCfg.meterReadBaseTime.byMon  = 0x00;
	ChlCfg.meterReadBaseTime.byDay  = 0x00;
	ChlCfg.meterReadBaseTime.byHour = 0x00;
	ChlCfg.meterReadBaseTime.byMin  = 0x00;
	ChlCfg.meterReadPeriod = 0;
	ChlCfg.meterReadPeriodUnit = 0;
    for(i=0; i<20; i++)
	{
		dataId = (uint32)((0xE000020A)+i);
		dbWrArry[i].metid     = 0;
		dbWrArry[i].afn       = 0x04;
		dbWrArry[i].dataid    = dataId;
		dbWrArry[i].datalen   = sizeof(ChlCfg);
		dbWrArry[i].pdatabuff = (uint8*)&ChlCfg;
	}
	dataCenter_mult_WriteNormalData(&dbWrArry[0],20,NULL,0);
	
    //clear cache , read from sys.dbc again
	for(i=0; i<20; i++)
	{
		dataId = (uint32)((0xE000020A)+i);
		cache_remove_dataid(PARA_SYS0,0,dataId);
	}
}

uint32 sys_add_dataHead(uint8 *pData,uint32 datalen,uint32 wMaxLen)
{
	uint8 Buf[6] = {0};
	uint8 Headlen = 0;

	Buf[Headlen++] = dt_octet_str;
	Headlen += gdw698Buf_Num(&Buf[Headlen],&datalen,TD21);
	if((Headlen+datalen) <= wMaxLen)
	{
		uint32 i;
		for(i=0;i<datalen;i++)
		{
			pData[datalen-i-1+Headlen] = pData[datalen-i-1];
		}
		//memcpy(&pData[Headlen],pData,datalen);
		memcpy(pData,Buf,Headlen);
	}
	return (uint32)(Headlen + datalen);
}

uint32 sys_remove_dataHead(uint8 *pData,uint32 datalen,uint32 wMaxLen)
{
    if(pData[0] == dt_octet_str)
	{
		uint32 Headlen=1,len;

		Headlen	+= get_length_buffer(&pData[1],&len);
		if(len < wMaxLen)
		{
		//	memcpy(pData,&pData[Headlen],len);
			memmove(pData,&pData[Headlen],len);
			return len;
		}
	}
	return datalen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_CSGxxParaWrite
//	函数功能 : 南网规约通用参数写接口
//	处理过程 :
//	备    注 : 依据csg_func_dataset结构里的定义执行
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : uint8 错误代码
//	参数说明 : mNo 测量点号 dataid 数据id pData 输入数据 wMaxLen
///////////////////////////////////////////////////////////////
uint8 sys_CSGxxParaWrite(uint16 mNo,uint32 dataid,uint8 *pData,uint32 wMaxLen)
{
	TFunction_dataset ds;
	uint32 dwId = dataid;
	uint32 dwSize,dwOffset,dwSubSize;
	uint8 Buf[8192];
	BOOL bSub = FALSE;

	//0、先查表获取数据ID信息
    if( !sys_GetDataIdInfo(dwId,&ds) )
		return EDC_NO_DATA_ITEM;
	//0.1、数据不可写,直接返回
	if( !ds.w_enable )
		return EDC_ILLEGAL_SETTING;

	//1、获取长度和偏移
	if(ds.data_offset == 0)
		dwOffset = 0;
	else
	{//1.1、属于数据集的,对其整体读写
		bSub = TRUE;
		dwSubSize= ds.data_size;
		dwOffset = sys_GetOffsetInDataSet(dwId,&dwId);
		if((dwSubSize == INVALID_LEN) || (dwOffset == 0xFFFFFFFF))
		{
			Trace("para_write offset err %x %x",dwSubSize,dwOffset);
			return EDC_NO_DATA_ITEM;
		}
		if(!sys_GetDataIdInfo(dwId,&ds))
			return EDC_NO_DATA_ITEM;
	}
	if(ds.data_size == INVALID_LEN)
		dwSize = sys_get_exact_len(dataid,pData);
	else
		dwSize = ds.data_size;
	if(dwSize > sizeof(Buf))
	{
		Trace("para_write len err %d %d",dwSize,sizeof(Buf));
		return EDC_VERIFY_FAILURE;
	}
	//2、和内存中数据比较，相同则直接返回
	memset(Buf,0,sizeof(Buf));
	if( !sys_MemParaRead(mNo,dwId,&ds,Buf) )
	{
		if(ds.data_type == PARA_MET0)
		{
			_load_all_metpara(mNo,&ds);
			sys_MemParaRead(mNo,dwId,&ds,Buf);
		}
		else if(bSub)
		{
			DBC_READDATA_RESP_T *pNormal = (DBC_READDATA_RESP_T *)Buf;
			DBC_READDATA_T dbRd;
			
			SET_DBC_ReadData_T(&dbRd,mNo,0x04,dwId);
			if(!dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
				memset(Buf,0,sizeof(Buf));
            else
			{
				if(pNormal->dataitem.datalen) 
				{
					memcpy(Buf,pNormal->dataitem.databuf,pNormal->dataitem.datalen);
				}
				else
				{
					memset(Buf,0,sizeof(Buf));
				}
			}		
		}	
	}
	if(ds.data_size == INVALID_LEN)
		sys_remove_dataHead(Buf,dwSize,sizeof(Buf));
	if(bSub)
	{
//		if(memcmp(&Buf[dwOffset],pData,dwSubSize) == 0)
//			return EDC_OK;
		memcpy(&Buf[dwOffset],pData,dwSubSize);
	}
	else
	{
//		if(memcmp(&Buf[dwOffset],pData,dwSize) == 0)
//			return EDC_OK;
		memcpy(&Buf[dwOffset],pData,dwSize);
	}
	//3、数据有效性检查
	if(ds.func_chk_valid)
	{
		if(TRUE != ds.func_chk_valid(mNo,dwId,Buf))
			return EDC_ILLEGAL_SETTING;
		if((ds.data_type == PARA_EVNT) && (ds.data_size == INVALID_LEN))
			dwSize = sys_get_exact_len(ds.data_sid,Buf);	
	}
	//4、数据处理
	if(ds.func_on_event)
	{
		if(TRUE != ds.func_on_event(mNo,dwId,Buf,dwSize))
			return EDC_ILLEGAL_SETTING;
	}
	//5、写数据
	if(ds.data_size == INVALID_LEN)
		dwSize = sys_add_dataHead(Buf,dwSize,sizeof(Buf));
	{
		int iRc = -1;
		
		if (dwId == 0xE00008FF)
			return EDC_OK;

		iRc = db_WriteNormalData(mNo,0x04,dwId,Buf,(uint16)dwSize);
#ifdef	PV_CTRL
		if(HIWORD(dwId) == 0x04E6)
		{//云南光伏参数
			iRc = 0;
		}	
#endif
		if(iRc < 0)
			return EDC_ILLEGAL_SETTING;
		else if((iRc>0)&&(ds.r_enable))//可读需要判断是否更新成功，不可读无需关心。---测量点控制参数数据中心不可写
			return EDC_ILLEGAL_SETTING;
		sys_MemParaWrite(mNo,dwId,&ds,(HPARA)Buf,(uint16)dwSize);
	}
	return EDC_OK;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_CSGxxParaRead
//	函数功能 : 南网规约通用参数读接口
//	处理过程 :
//	备    注 : 依据csg_func_dataset结构里的定义执行
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : uint8
//	参数说明 : mNo 测量点号 dataid 数据id pData 输出数据（数据格式顺序同规约中定义的一致）
///////////////////////////////////////////////////////////////
uint8 sys_CSGxxParaRead(uint16 mNo,uint32 dataid,uint8 *pData,uint32 size)
{
	TFunction_dataset ds;
    uint32 dwId = dataid;
	uint32 dwSize,dwOffset,dwSubSize,dwDataLen=0;
	uint8 Buf[8192];
	BOOL bSub = FALSE;

    if(!sys_GetDataIdInfo(dataid,&ds))
		return CSG_PARAM_FAIL;
	//1、获取长度和偏移
	if(ds.data_offset == 0)
		dwOffset = 0;
	else
	{//1.1、属于数据集的,对其整体读写
		bSub = TRUE;
		dwSubSize= ds.data_size;
		dwOffset = sys_GetOffsetInDataSet(dwId,&dwId);
		if((dwSubSize == INVALID_LEN) || (dwOffset == 0xFFFFFFFF))
		{
			Trace("para_read offset err %x %x",dwSubSize,dwOffset);
			return CSG_PARAM_FAIL;
		}
		if(!sys_GetDataIdInfo(dwId,&ds))
			return CSG_PARAM_FAIL;		
	}
	if(ds.data_size == INVALID_LEN)
		dwSize = ds.data_maxsize;
	else
		dwSize = ds.data_size;
	if(dwSize > sizeof(Buf))
	{
		Trace("para_read len err %d %d",dwSize,sizeof(Buf));
		return CSG_PARAM_FAIL;
	}
	//2、读参数（先读内存数据，失败再读取数据库）
	memset(Buf,0,sizeof(Buf));
	if( !sys_MemParaRead(mNo,dwId,&ds,Buf) )
	{
		DBC_READDATA_RESP_T *pNormal = (DBC_READDATA_RESP_T *)Buf;
		DBC_READDATA_T dbRd;
		{//测量点参数先加载一遍
			if(ds.data_type == PARA_MET0)
				_load_all_metpara(mNo,&ds);
		}
		SET_DBC_ReadData_T(&dbRd,mNo,0x04,dwId);
		if(!dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
			return CSG_PARAM_FAIL;
		if(pNormal->arrynum == 0)
			return CSG_PARAM_FAIL;
		sys_MemParaWrite(mNo,pNormal->dataitem.dataid,&ds,pNormal->dataitem.databuf,pNormal->dataitem.datalen);
		if(pNormal->dataitem.datalen) 
		{
			//sys_MemParaWrite(0,pNormal->dataitem.dataid,&ds,pNormal->dataitem.databuf,pNormal->dataitem.datalen);
			memcpy(Buf,pNormal->dataitem.databuf,pNormal->dataitem.datalen);
		}
		else
		{
			memset(Buf,0,sizeof(Buf));
			//return CSG_PARAM_DBC;
		}
	}
	if(ds.data_size == INVALID_LEN)
		dwSize = sys_remove_dataHead(Buf,dwSize,sizeof(Buf));
	else
		dwSize = ((bSub) ? dwSubSize : dwSize);
	dwDataLen  = min(dwSize,size);
	if(pData)
		memcpy(pData,&Buf[dwOffset],dwDataLen);
	if(!ds.r_enable)
		return CSG_PARAM_ONLYW;
	return CSG_PARAM_SUCCESS;
}

BOOL sys_TerminalAddrReadEx(uint8 *pAddr,uint8 bReverse)
{
	uint8 Buf[10]={0};
	
	if(!sys_CSGxxParaRead(0,0xE0000120,&Buf[3],3))
		return FALSE;
	if(!sys_CSGxxParaRead(0,0xE0000121,&Buf[0],3))
		return FALSE;
	memcpy(&pAddr[0],Buf,6);
	if(!bReverse) //正序
		InvertBuf(6,pAddr);
	return TRUE;
}

BOOL sys_TerminalAddrRead(uint32 *pCity,uint32 *pAddr)
{
	uint8 Buf[10]={0};

	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE0000120,Buf,sizeof(Buf)))
		return FALSE;
    *pCity = MDW(0,Buf[2],Buf[1],Buf[0]);
	memset(Buf,0,sizeof(Buf));
	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE0000121,Buf,sizeof(Buf)))
		return FALSE;
	*pAddr = MDW(0,Buf[2],Buf[1],Buf[0]);
	return TRUE;
}

BOOL sys_TerminalAddrWrite(uint32 *pCity,uint32 *pAddr)
{
	if(EDC_OK != sys_CSGxxParaWrite(0,0xE0000120,(uint8*)pCity,3))
		return FALSE;
	if(EDC_OK != sys_CSGxxParaWrite(0,0xE0000121,(uint8*)pAddr,3))
		return FALSE;
	return TRUE;
}

BOOL sys_HeartTickRead(uint8 *pHeart)
{
	uint8 ht = 0;
	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE0000107,(uint8*)&ht,1))
		return FALSE;
	*pHeart = Bcd2Bin(ht);
	return TRUE;
}

BOOL sys_tickTime(uint8 *valid)
{
	uint8 Buf[2]={0};
#if(MUSER == MAR_GUI_ZHOU)	
	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE0001210,Buf,sizeof(Buf)))
		return FALSE;
#else
	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE0001003,Buf,sizeof(Buf)))
		return FALSE;
#endif
	if(valid)
		*valid = Buf[0];
	return TRUE;
}

BOOL sys_downCommTime(uint32 *delay)
{
	TCSG_E080020F *pParam;
	uint8 Buf[10]={0};
	
	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE080020F,Buf,sizeof(Buf)))
		return FALSE;
	pParam = (TCSG_E080020F *)Buf;
	*delay = DWBcd2Bin(pParam->dwDelayTime);
	return TRUE;
}

BOOL sys_broadcastSub(TBTSubsec *p)
{
	uint8 buf[16];

	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE0000134,buf,sizeof(buf)))
		return FALSE;
	p->blockFlag = Bcd2Bin(buf[0]);
	p->blockCount = Bcd2Bin(buf[1]);
	p->blockBroadInter = Bcd2Bin(buf[2]);
	p->blockInter = Bcd2Bin(buf[3]);
	
	p->sTime.Sec = Bcd2Bin(buf[4]);
	p->sTime.Min = Bcd2Bin(buf[5]);
	p->sTime.Hour = Bcd2Bin(buf[6]);
	p->sTime.Day = Bcd2Bin(buf[7]);
	p->sTime.Mon = Bcd2Bin(buf[8]);
	p->sTime.wYear = Bcd2Bin(buf[9])+2000;

	p->eTime.Sec = Bcd2Bin(buf[10]);
	p->eTime.Min = Bcd2Bin(buf[11]);
	p->eTime.Hour = Bcd2Bin(buf[12]);
	p->eTime.Day = Bcd2Bin(buf[13]);
	p->eTime.Mon = Bcd2Bin(buf[14]);
	p->eTime.wYear = Bcd2Bin(buf[15])+2000;
	return TRUE;
}

void sys_CSGGetVer(uint16 *pVer)
{
	*pVer = 0x0120;
}

BOOL syschk_IPPortRepeat(uint16 mNo,uint32 dwDI,uint8 *pData)
{//只判断以太网与4G参数是否相同，主要涉及路由问题，相同IP不应在不同类型端口上
	TCSG_E000010F *pcfg=(TCSG_E000010F *)pData;
	uint16 flag = 0;

	
	if((pcfg->masteraddr.mAddr.IpPort.dwIP)
		&&((pcfg->masteraddr.comtype==2)||(pcfg->masteraddr.comtype==4)))
		flag |= BIT0;
	if((pcfg->masteraddr_1bak.mAddr.IpPort.dwIP)
		&&((pcfg->masteraddr_1bak.comtype==2)||(pcfg->masteraddr_1bak.comtype==4)))
		flag |= BIT1;
	if((pcfg->masteraddr_2bak.mAddr.IpPort.dwIP)
		&&((pcfg->masteraddr_2bak.comtype==2)||(pcfg->masteraddr_2bak.comtype==4)))
		flag |= BIT2;
	//1、主与备1比较
	if((flag & BIT0) && (flag & BIT1))
	{
		if(pcfg->masteraddr.mAddr.IpPort.dwIP == pcfg->masteraddr_1bak.mAddr.IpPort.dwIP)
		{
			if(pcfg->masteraddr.comtype != pcfg->masteraddr_1bak.comtype)
				return FALSE;
		}
	}
	//2、主与备2比较
	if((flag & BIT0) && (flag & BIT2))
	{
		if(pcfg->masteraddr.mAddr.IpPort.dwIP == pcfg->masteraddr_2bak.mAddr.IpPort.dwIP)
		{
			if(pcfg->masteraddr.comtype!=pcfg->masteraddr_2bak.comtype)
				return FALSE;
		}
	}
	//3、备1与备2比较
	if((flag & BIT1) && (flag & BIT2))
	{
		if(pcfg->masteraddr_1bak.mAddr.IpPort.dwIP == pcfg->masteraddr_2bak.mAddr.IpPort.dwIP)
		{
			if(pcfg->masteraddr_1bak.comtype != pcfg->masteraddr_2bak.comtype)
				return FALSE;
		}
	}
    return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : syschk_MeterRepeat
//	函数功能 : 检查测量点参数，地址是否重复
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : BOOL TRUE-存在重复测量点地址
//	参数说明 : mNo 测量点号 dataid 数据id
///////////////////////////////////////////////////////////////
BOOL syschk_MeterRepeat(uint16 mNo,uint32 dwDI,uint8 *pData)
{
	TCSG_E080000F *pcfg=(TCSG_E080000F *)pData;
	CSG_METER_T *p_mp;
	uint16 i;

	for(i=1;i<CSG_MAX_MP_NUM;i++)
	{
		p_mp = pGetMeter(i);
		if(p_mp->cfg.basic.nvalid == 0)
			continue;
		if(mNo == i)
			continue;
		if(memcmp(p_mp->cfg.basic.addr.szaddr,pcfg->addr.szaddr,6) == 0)
		{//全部为0时，不做判断
			if(!check_dataSame(p_mp->cfg.basic.addr.szaddr,6,0))
				return FALSE;
		}
	}
    return TRUE;
}

BOOL syschk_AllEvent(uint16 mNo,uint32 dwDI,uint8 *pData)
{//检查电能表数据分级参数
	TCSG_E000FF00 *pcfg=(TCSG_E000FF00 *)pData;
	TCSG_E000FF00 *pOld=NULL;
	uint8 Buf[512]={0};
	uint8 i,j;

	if((mNo < MIN_EVENT_LEVEL) || (mNo > MAX_EVENT_LEVEL))
		return FALSE;
	//因该参数要保留原来的设置，要读取原参数进行合并处理
	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(mNo,0xE000FF00,Buf,sizeof(Buf)))
		memset(Buf,0,sizeof(Buf));
	pOld = (TCSG_E000FF00 *)Buf;
	pOld->num = Bcd2Bin(pOld->num);
	pcfg->num = Bcd2Bin(pcfg->num);
    for(i=0; i<pcfg->num; i++)
	{
		for(j=0; j<pOld->num; j++)
		{
			if(pOld->event_t[j].dataId == pcfg->event_t[i].dataId)
			{
				pOld->event_t[j].cj_unit  = pcfg->event_t[i].cj_unit;
				pOld->event_t[j].cj_cycle = pcfg->event_t[i].cj_cycle;
				break;
			}
		}
		if(j >= pOld->num)
		{//原队列没有，则添加
			pOld->event_t[pOld->num].dataId   = pcfg->event_t[i].dataId;
			pOld->event_t[pOld->num].cj_unit  = pcfg->event_t[i].cj_unit;
			pOld->event_t[pOld->num].cj_cycle = pcfg->event_t[i].cj_cycle;
			pOld->num++;
		}
		if(pOld->num >= 80)
		{//保护
			break;
		}
	}
    //删除周期单位为“0”的数据
	for(i=0; i<pOld->num; i++)
	{
		if(pOld->event_t[i].cj_unit == 0)
		{
			for(j=i+1; j<pOld->num; j++)
			{
				if(pOld->event_t[j].cj_unit != 0)
				{
					memcpy(&pOld->event_t[i],&pOld->event_t[j],sizeof(ALL_EVENT_T));
					pOld->event_t[j].cj_unit = 0;
					break;
				}
			}
		}
	}
	for(i=0; i<pOld->num; i++)
	{
		if(pOld->event_t[i].cj_unit == 0)
			break;
	}
	pOld->num = Bin2Bcd(i);
    //将合并后的数据拷贝回去
	memcpy(pData,Buf,sys_get_exact_len(0xE000FF00,Buf));
    return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_GetValidTaskNum
//	函数功能 : 获取有效的任务参数数量
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年1月12日
//	返 回 值 : uint8
//	参数说明 : task_type 1-普通 2-中继 3-表端 4-推送
///////////////////////////////////////////////////////////////
uint8 sys_GetValidTaskNum(uint8 task_type,uint8 *pOutFlag)
{
	TCSG_CommTaskPara *pCommTask=NULL;
	uint8 i,Buf[512]={0};
	uint8 validnum = 0;
	uint32 dataid=0xE0000301;

	if(task_type == 1)
		dataid = 0xE0000301;
	else if(task_type == 2)
		dataid = 0xE0000401;
	else if(task_type == 3)
		dataid = 0xE0001501;
	else if(task_type == 4)
		dataid = 0xE0001601;
	else
		return 0;

	for(i=0; i<254; i++)
	{
		sys_CSGxxParaRead(0,dataid,Buf,sizeof(Buf));
		pCommTask = (TCSG_CommTaskPara *)Buf;
		if(pCommTask->byIsValid)
		{
			validnum++;
			if(pOutFlag)
				SetDot(pOutFlag,i,255);	
		}
		pCommTask->byIsValid = 0;
		dataid++;
	}
	return validnum;
}

uint8 sys_GetValidCfgChannel(uint8 *pOutFlag)
{
	uint8 cfgBuf[512]={0};
	uint8 chlBuf[512]={0};
	uint8 i,validnum = 0;
	uint32 cfg_dataid=0xE0000230;
	uint32 chl_dataid=0xE0000200;
	
	for(i=0; i<33; i++)
	{
		sys_CSGxxParaRead(0,cfg_dataid,cfgBuf,sizeof(cfgBuf));
		sys_CSGxxParaRead(0,chl_dataid,chlBuf,sizeof(chlBuf));
		if(cfgBuf[0] && chlBuf[6])
		{
			validnum++;
			if(pOutFlag)
				SetDot(pOutFlag,i,40);
		}
		memset(cfgBuf,0,sizeof(cfgBuf));
		memset(chlBuf,0,sizeof(chlBuf));
		chl_dataid++;
		cfg_dataid++;
	}
	return validnum;
}

BOOL CSGAlmIsCheck(uint8 byAlmNo)
{//是否需要判断
	uint8 byTmp=(uint8)(byAlmNo-1);
	uint8 AlmMask[33]={0};

	sys_CSGGetAlmMask(BIT1,AlmMask,sizeof(AlmMask));
	return ((AlmMask[byTmp/8] & (1<<(byTmp&0x07))) != 0);
}

BOOL CSGEventIsRec(uint8 byAlmNo)
{//是否需要记录
	uint8 byTmp=(uint8)(byAlmNo-1);
	uint8 EventMask[33]={0};

	sys_CSGGetAlmMask(BIT2,EventMask,sizeof(EventMask));
	return ((EventMask[byTmp/8] & (1<<(byTmp&0x07))) != 0);
}

BOOL CSGAlmIsUp(uint8 byAlmNo)
{//是否需要主动上报
	uint8 byTmp=(uint8)(byAlmNo-1);
	uint8 AlmUpMask[33]={0};

	sys_CSGGetAlmMask(BIT0,AlmUpMask,sizeof(AlmUpMask));
	return ((AlmUpMask[byTmp/8] & (1<<(byTmp&0x07))) != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_CSGGetAlmMask
//	函数功能 : 获取南网告警屏蔽字
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年3月28日
//	返 回 值 : BOOL
//	参数说明 : uint16 wFlag, BIT0-告警上报屏蔽，BIT1-告警判断屏蔽字，BIT2-告警记录屏蔽字
//				uint8 *pMask
///////////////////////////////////////////////////////////////
BOOL sys_CSGGetAlmMask(uint16 wFlag,uint8 *pMask,uint32 size)
{
	uint8 byI=0;

	if(wFlag & BIT0)
	{
		sys_CSGxxParaRead(0,0xE0000150,pMask,size);
		byI++;
	}
	if(wFlag & BIT1)
	{
		sys_CSGxxParaRead(0,0xE0000151,&pMask[byI*32],(size-byI*32));
		byI++;
	}
	if(wFlag & BIT2)
	{
		sys_CSGxxParaRead(0,0xE0000152,&pMask[byI*32],(size-byI*32));
		byI++;
	}
	if(byI == 0)
		return FALSE;
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_CSGGetYXType
//	函数功能 : 获取遥信配置类型
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年11月1日
//	返 回 值 : uint16
//	参数说明 : void
///////////////////////////////////////////////////////////////
uint16 sys_CSGGetYXType(void)
{
	uint8 i,Buf[30] = {0};
	uint16 wType = 0;

	if(CSG_PARAM_SUCCESS != sys_CSGxxParaRead(0,0xE0000C0F,Buf,sizeof(Buf)))
		return 0;
	for(i=0;i<=0x0E;i++)
	{
		if(Buf[i])
			wType |= (1<<i);
	}
	return wType;
}

void sys_CSGWriteYX(uint32 valid,uint32 status)
{//写遥信状态到规约缓冲区
	TFunction_dataset ds;
	uint32 dataid=0xE0000C1F;
	uint8 i,Buf[15]={0};

    if(!sys_GetDataIdInfo(dataid,&ds))
		return;
	memset(Buf,0,sizeof(Buf));
	for(i=0; i<=0x0E; i++)
	{
		if(valid&(1<<i))
		{
			if(status & (1<<i))
				Buf[i] = 1;
		}
		else
		{//无效默认为1-分
			Buf[i] = 0xFF;
		}
	}
	sys_MemParaWrite(0,dataid,&ds,Buf,ds.data_size);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_CSGGetThreshold
//	函数功能 : 配置阀值参数
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年3月28日
//	返 回 值 : BOOL
//	参数说明 : uint16 wFlag,
//			BIT0-过载判断时间 BIT1-过载恢复判断时间,BIT2-失压失流判断时间
//			BIT3-失压失流恢复判断时间,BIT4-电压逆相序判断时间,BIT5-电压逆相序恢复判断时间
//			BIT6-电流反极性判断时间,BIT7-电流反极性恢复判断时间,BIT8-电表时钟异常阀值
//			BIT9-电能表飞走阀值(缺省为10倍),BIT10-电表停走阀值(0.1KWh),BIT11-剩余金额不足阀值
//				uint32 *pThreshold
///////////////////////////////////////////////////////////////
BOOL sys_CSGGetThreshold(CSG_THRESHOLD_T *pTh)
{
	TCSG_E000018F Para;

	memset(&Para,0,sizeof(TCSG_E000018F));
	sys_CSGxxParaRead(0,0xE000018F,(uint8*)&Para,sizeof(TCSG_E000018F));
	pTh->th_upMin           = Bcd2Bin( (uint8)(Para.threshold_upMin ? Para.threshold_upMin : 15) );
	pTh->th_upResmin        = Bcd2Bin( (uint8)(Para.threshold_upResmin ? Para.threshold_upResmin : 15) );
	pTh->th_dwnMin          = Bcd2Bin( (uint8)(Para.threshold_dwnMin ? Para.threshold_dwnMin : 1) );
	pTh->th_dwnResMin       = Bcd2Bin( (uint8)(Para.threshold_dwnResMin ? Para.threshold_dwnResMin :1) );
	pTh->th_vErrMin         = Bcd2Bin( (uint8)(Para.threshold_vErrMin ? Para.threshold_vErrMin : 15) );
	pTh->th_vErrResMin      = Bcd2Bin( (uint8)(Para.threshold_vErrResMin ? Para.threshold_vErrResMin : 15) );
	pTh->th_cPolarErrMin    = Bcd2Bin( (uint8)(Para.threshold_cPolarErrMin ? Para.threshold_cPolarErrMin : 15) );
	pTh->th_cPolarErrResMin = Bcd2Bin( (uint8)(Para.threshold_cPolarErrResMin ? Para.threshold_cPolarErrResMin : 15) );
	pTh->th_timeErrMin      = Bcd2Bin( (uint8)(Para.threshold_timeErrMin ? Para.threshold_timeErrMin : 10) );
	pTh->th_flyErr          = Bcd2Bin( Para.threshold_flyErr );
	pTh->th_ddStop          = WBcd2Bin( Para.threshold_ddStop );
	pTh->th_ddAlm           = DWBcd2Bin( MDW(0,Para.threshold_ddAlm.szRemainMoney[2],Para.threshold_ddAlm.szRemainMoney[1],Para.threshold_ddAlm.szRemainMoney[0]) );
    return TRUE;
}

uint32 sys_CSGGetMonFlow(void)
{
	TCSG_E000018F Para;

	memset(&Para,0,sizeof(TCSG_E000018F));
	sys_CSGxxParaRead(0,0xE000018F,(uint8*)&Para,sizeof(TCSG_E000018F));

    return DWBcd2Bin( MDW(0,Para.threshold_monflow.szMonFlow[2],Para.threshold_monflow.szMonFlow[1],Para.threshold_monflow.szMonFlow[0]) );
}

BOOL sys_CSGGetEnergyQualityPara(uint16 wNo,uint16 *pMask)
{
	TCSG_E080010F Para;

	memset(&Para,0,sizeof(TCSG_E080010F));
	sys_CSGxxParaRead(0,0xE080010F,(uint8*)&Para,sizeof(TCSG_E080010F));
	if(wNo == 0)
		pMask[0] = Para.threshold_IUnbalOn;
	else if(wNo == 1)
		pMask[0] = Para.threshold_IUnbalOff;
	else if(wNo == 2)
		pMask[0] = Para.threshold_VMaxHg;
	else if(wNo == 3)
		pMask[0] = Para.threshold_VMinHg;
	else if(wNo == 4)
		pMask[0] = Para.threshold_IExLoad;
	else if(wNo == 5)
		pMask[0] = Para.threshold_PExLoadOn;
	else if(wNo == 6)
		pMask[0] = Para.threshold_PExLoadOff;
	else if(wNo == 7)
		pMask[0] = Para.threshold_I0AlmOn;
	else if(wNo == 8)
		pMask[0] = Para.threshold_I0AlmOff;
	else if(wNo == 9)
		pMask[0] = Para.threshold_IExLoadOff;
	else if(wNo == 10)
		pMask[0] = Para.threshold_VUnbalOn;
	else if(wNo == 11)
		pMask[0] = Para.threshold_VUnbalOff;
	else if(wNo == 12)
	{
		pMask[0] = Para.threshold_sysldx.wYC[0];
		pMask[1] = Para.threshold_sysldx.wYC[1];
		pMask[2] = Para.threshold_sysldx.wYC[2];
		pMask[3] = Para.threshold_sysldx.wYC[3];
	}
	return TRUE;
}

BOOL sys_IsPortEsamEnable(uint8 ptno)
{//通道加密状态是否开启
	uint8 Buf[5] = {0};
	uint32 dataid = 0xE000011E;
	
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,dataid,Buf,4))
	{
		if(ptno==PORT_N01_NO || ptno==PORT_N02_NO)
		{
			if(Buf[0]==0x01)
				return TRUE;
		}
		else
		{
			if(Buf[1]==0x01)
				return TRUE;
		}
	}
	return FALSE;
}

BOOL sys_IsMeterPwrRptEnable(void)
{//是否开启了电表停上电事件上报
	uint8 Buf[2] = {0};
	uint32 dataid = 0xE0001205;

	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,dataid,Buf,sizeof(Buf)))
	{
		if(Buf[0] == 0)
			return FALSE;
	}
	return TRUE;
}

BOOL sys_IsPrecisetimeEnable(void)
{//是否允许精准校时
	uint8 Buf[6] = {0};
	uint32 dataid = 0xE0001206;
	
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,dataid,Buf,1))
	{
		if(Buf[0] == 1)
			return TRUE;
	}
	return FALSE;
}

BOOL sys_IsBcEnable(void)
{//是否开启补采（广东）
	uint8 Buf[6] = {0};
	uint32 dataid = 0xE0800032;
	
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,dataid,Buf,sizeof(Buf)))
	{
		if(Buf[0] == 0)
			return FALSE;
	}
	return TRUE;
}

BOOL sys_IsMinuteDataEnable(void)
{//是否开启分钟曲线主动上报功能
	uint8 Buf[6] = {0};
	uint32 dataid = 0xE000120B;
	
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,dataid,Buf,sizeof(Buf)))
	{
		if(Buf[0] == 0)
			return FALSE;
	}
	return TRUE;
}

BOOL sys_CSGGetSysAlmPara(uint8 id,uint8 *pBuf,uint32 size)
{
	uint32 dataid = 0xE0000190+id;
	
	if(id > 7)
		return FALSE;
	return (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,dataid,pBuf,size));
}

BOOL sys_CSGGetEnergyQualityPara2(uint16 wNo,uint16 *pMask)
{
	uint16 paraArry[10] = {0};
	uint32 dataid = 0xE0800200;

	if(wNo > 0x0E)
		return FALSE;
	dataid += wNo;
	sys_CSGxxParaRead(0,dataid,(uint8*)&paraArry[0],sizeof(uint16)*10);
	if(wNo == 5) //功率因数区段定值
	{
		memcpy((uint8*)pMask,(uint8*)&paraArry[0],18);
	}
	else
		pMask[0] = paraArry[0];

	return TRUE;
}

BOOL sys_CSGGetIdaPara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin,uint8 *pDuration)
{//获取台区识别配置参数
	TCSG_E0001200 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0001200,(uint8 *)&xPara,sizeof(xPara)))
	{
		*pOnOff = xPara.bySta;
		*pDay   = Bcd2Bin(xPara.tStartTime.byDay);
		*pHour  = Bcd2Bin(xPara.tStartTime.byHour);
		*pMin   = Bcd2Bin(xPara.tStartTime.byMin);
		*pDuration = Bcd2Bin(xPara.byDelay);
		return TRUE;
	}
	return FALSE;
}

BOOL sys_CSGGetPhasePara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin,uint8 *pDuration)
{//获取相位识别配置参数
	TCSG_E0001200 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0001201,(uint8 *)&xPara,sizeof(xPara)))
	{
		*pOnOff = xPara.bySta;
		*pDay   = Bcd2Bin(xPara.tStartTime.byDay);
		*pHour  = Bcd2Bin(xPara.tStartTime.byHour);
		*pMin   = Bcd2Bin(xPara.tStartTime.byMin);
		*pDuration = Bcd2Bin(xPara.byDelay);
		return TRUE;
	}
	return FALSE;
}

BOOL sys_CSGGetSearchPara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin,uint8 *pDuration)
{//获取搜表配置参数
	TCSG_E0001202 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0001202,(uint8 *)&xPara,sizeof(xPara)))
	{
		*pOnOff = xPara.bySta;
		*pDay   = Bcd2Bin(xPara.tStartTime.byDay);
		*pHour  = Bcd2Bin(xPara.tStartTime.byHour);
		*pMin   = Bcd2Bin(xPara.tStartTime.byMin);
		*pDuration = Bcd2Bin(xPara.byDelay);
		return TRUE;
	}
	return FALSE;
}

BOOL sys_CSGGetAssetPara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin)
{//获取资产管理配置参数
	TCSG_E000120A xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE000120A,(uint8 *)&xPara,sizeof(xPara)))
	{
		*pOnOff = xPara.bySta;
		*pDay   = Bcd2Bin(xPara.tStartTime.byDay);
		*pHour  = Bcd2Bin(xPara.tStartTime.byHour);
		*pMin   = Bcd2Bin(xPara.tStartTime.byMin);
		return TRUE;
	}
	return FALSE;
}

BOOL sys_GetPortCJCfg(uint8 pno,uint8 *pUnit,uint8 *pPeriod)
{//获取端口抄表配置参数
	TCSG_E0000200 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,(uint32)(0xE0000200+pno),(uint8 *)&xPara,sizeof(xPara)))
	{
		*pUnit = xPara.meterReadPeriodUnit;
		*pPeriod = xPara.meterReadPeriod;
		return TRUE;
	}
	return FALSE;
}


BOOL sys_GetDxjcTime(uint16 *value)
{//获取断线检测时间
	TCSG_E0000E30 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0000E30,(uint8 *)&xPara,sizeof(xPara)))
	{
		*value = WBcd2Bin(xPara);
		return TRUE;
	}
	return FALSE;
}

BOOL sys_GetYkTime(uint16 *value)
{//获取遥控信号允许时间
	TCSG_E0000E31 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0000E31,(uint8 *)&xPara,sizeof(xPara)))
	{
		*value = WBcd2Bin(xPara);
		return TRUE;
	}
	return FALSE;
}

#ifdef FUNC_CURDROP
BOOL sys_curDrop(uint8 *thresHold,uint8 *time,uint32 *lastRange)
{
	TCSG_E00001A0 xPara;
	
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE00001A0,(uint8 *)&xPara,sizeof(xPara)))
	{
		if(thresHold)
			*thresHold = Bcd2Bin(xPara.curRange);
		if(time)
			*time = Bcd2Bin(xPara.curTime);
		if(lastRange)
			*lastRange = DWBcd2Bin( MDW(0,xPara.lastRange[2],xPara.lastRange[1],xPara.lastRange[0]) );
		return TRUE;
	}
	return FALSE;
}
#endif // FUNC_CURDROP


BOOL sys_GetDxjcCfg(uint8 *valid,uint16 *hhmm,uint8 *inter)
{//获取断线检测时间
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
	TCSG_E0001210 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0001210,(uint8 *)&xPara,sizeof(xPara)))
#else
	TCSG_E0001208 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0001208,(uint8 *)&xPara,sizeof(xPara)))
#endif
	{
		*valid = xPara.valid;
		*hhmm = xPara.hhmm;
		*inter = Bcd2Bin(xPara.inter);
		return TRUE;
	}
	return FALSE;
}

BOOL sys_GetCtrlWith(uint8 *model,uint16 *with)
{//获取控制脉冲脉宽
	uint8 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0000E33,&xPara,sizeof(xPara)))
	{	
		if(xPara == 0xFF)
		{
			*model = 1;
			*with = 0;
		}
		else
		{
			*model = 0;
			if(xPara == 1)
				*with = 1000;
			else if(xPara == 2)
				*with = 3000;
			else if(xPara == 3)
				*with = 5000;
			else
				*with = 300;
		}
		return TRUE;
	}
	return FALSE;
}

BOOL sys_GetDxJcWith(uint16 *with)
{//获取断线检测脉冲脉宽
	uint8 xPara;
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0000E34,&xPara,sizeof(xPara)))
	{	
		*with = 100;
	}
	else
		*with = 100;
	return TRUE;
}

//获取端口授权参数
BOOL sys_GetPortMonitor(uint8 *rs485,uint8 *bt,uint8 *ssh)
{
	TCSG_E0001302 xPara;

	if(CSG_PARAM_FAIL != sys_CSGxxParaRead(0,0xE0001302,(uint8 *)&xPara,sizeof(xPara)))
	{
		if(rs485)
			*rs485 = xPara.rs485;
		if(bt)
			*bt = xPara.bt;
		if(ssh)
			*ssh = xPara.ssh;
		return TRUE;
	}
	return FALSE;
}

//获取告警发生时间
BOOL sys_getOccurTime(uint8 *mins)
{
	TCSG_E0000180 xPara;
	
	if(CSG_PARAM_FAIL != sys_CSGxxParaRead(0,0xE0000180,(uint8 *)&xPara,sizeof(xPara)))
	{
		if(mins)
			*mins = (uint8)xPara;
		return TRUE;
	}
	return FALSE;
}

BOOL sys_getRecoverTime(uint8 *mins)
{
	TCSG_E0000181 xPara;
	
	if(CSG_PARAM_FAIL != sys_CSGxxParaRead(0,0xE0000181,(uint8 *)&xPara,sizeof(xPara)))
	{
		if(mins)
			*mins = (uint8)xPara;
		return TRUE;
	}
	return FALSE;
}

BOOL sys_dataShare(void)
{
	TCSG_EFFFFFF6 xPara;
	
	if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xEFFFFFF6,(uint8 *)&xPara,sizeof(xPara)))
		return xPara == 0;
	return TRUE;
}

//获取即装即采开启状态
#ifdef PEE_DEEP_APP
BOOL sys_getPlugPlay(uint8 *value)
{
	TCSG_E00012A0 xPara;

	if(CSG_PARAM_FAIL != sys_CSGxxParaRead(0,0xE00012A0,(uint8 *)&xPara,sizeof(xPara)))
	{
		if(value)
			*value = xPara.value;
		return TRUE;
	}
	return FALSE;
}
#endif

static void _initSys_base(uint8 byType)
{
	if(byType == 0)
	{
		TCsgCfg *pSysPara = pGetCsgCfg();
		memset((uint8*)&pSysPara->metCfgs[0].nIndex,0,sizeof(pSysPara->metCfgs));
		memset((uint8*)pSysPara->commTskBuff,0,sizeof(pSysPara->commTskBuff));
		memset((uint8*)pSysPara->metrTskBuff,0,sizeof(pSysPara->metrTskBuff));
		memset((uint8*)pSysPara->tranTskBuff,0,sizeof(pSysPara->tranTskBuff));
		memset((uint8*)pSysPara->pushTskBuff,0,sizeof(pSysPara->pushTskBuff));
		memset((uint8*)pSysPara->BaseBuffer,0,sizeof(pSysPara->BaseBuffer));		
		memset((uint8*)pSysPara->allEvntBuff,0,sizeof(pSysPara->allEvntBuff));
		memset(_cache_syspara,0,sizeof(_cache_syspara));
	}
}

///////////////////////////////////////////////////////////////
//- 为缩短参数设置时间，从规约写接口改为直接调用数据库写接口
///////////////////////////////////////////////////////////////
static uint8 _make_setParam_body(DBC_WRITEDATA_T *pInfo,uint16 meteid,uint8 afn,uint32 dataid,uint8 *cache,uint16 len)
{
	if(pInfo)
	{
		pInfo->metid = meteid;
		pInfo->afn = afn;
		pInfo->dataid = dataid;
		pInfo->pdatabuff = cache;
		pInfo->datalen = len;
		return 1;
	}
	return 0;
}

static void _InitSysParas_standard(void)
{//初始化系统参数
	BOOL bRc = FALSE;
	DBC_WRITEDATA_T dbWrArry[16];
	uint8 i,arrynum = 0;
	uint8 Buffer[256] = {0};

	for(i=0; i<ArraySize(dbWrArry); i++)
	{
		dbWrArry[i].metid = 0;
		dbWrArry[i].afn   = 0x04;
	}
	
	{//A.2通信参数
		TCSG_E000010F *hPara = (TCSG_E000010F *)Buffer;
		if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE000010F,Buffer,sizeof(Buffer)))
		{
			if(hPara->apn.szapn[0] == 0)
			{
				memset(hPara->apn.szapn,0,sizeof(hPara->apn.szapn));
				DF_sprintf((char*)hPara->apn.szapn,"CMNET");
				bRc = TRUE;
			}
			if(hPara->apnname.usrname[0] == 0)
			{
				memset(hPara->apnname.usrname,0,sizeof(hPara->apnname.usrname));
				DF_sprintf((char*)hPara->apnname.usrname,"CMNET");
				bRc = TRUE;
			}
			if(hPara->apnpwd.usrpwd[0] == 0)
			{
				memset(hPara->apnpwd.usrpwd,0,sizeof(hPara->apnpwd.usrpwd));
				DF_sprintf((char*)hPara->apnpwd.usrpwd,"CMNET");
				bRc = TRUE;
			}
			if(hPara->heart_cycle == 0)
			{
				hPara->heart_cycle = 0x15;
				bRc = TRUE;
			}
			if(hPara->redial_interv == 0)
			{
				hPara->redial_interv = 0x10;
				bRc = TRUE;
			}
			if(hPara->redial_num == 0)
			{
				hPara->redial_num = 0x99;
				bRc = TRUE;
			}
			if(bRc)
				sys_CSGxxParaWrite(0,0xE000010F,Buffer,sizeof(TCSG_E000010F));
		}
		if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE0000110,Buffer,sizeof(Buffer)))
		{
			if(Buffer[0] == 0)
			{
				Buffer[0] = 0xFF;
				sys_CSGxxParaWrite(0,0xE0000110,Buffer,1);
			}
		}
	}
	
	{//A.5 告警屏蔽
		TCSG_E0000150 t0;
		TCSG_E0000151 t1;
		TCSG_E0000152 t2;

		arrynum = 0;
		memset(t0.byArrZDSBMask,0xFF,sizeof(TCSG_E0000150));
		t0.byArrZDSBMask[1]  = 0x7F;
		t0.byArrZDSBMask[2]  = 0xFC;
		t0.byArrZDSBMask[3]  = 0x7F;
		t0.byArrZDSBMask[4]  = 0x00;
		t0.byArrZDSBMask[5]  = 0xFC;
		t0.byArrZDSBMask[31] = 0x7F;
		
		memset(t1.byArrJugeMask,0xFF,sizeof(TCSG_E0000151));
		t1.byArrJugeMask[31] = 0x7F;
		
		memset(t2.byArrRecordMask,0xFF,sizeof(TCSG_E0000152));
		t2.byArrRecordMask[31] = 0x7F;
		//
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000150,(uint8*)&t0,sizeof(TCSG_E0000150));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000151,(uint8*)&t1,sizeof(TCSG_E0000151));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000152,(uint8*)&t2,sizeof(TCSG_E0000152));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	{//A.8 阈值参数
		TCSG_E000018F t0;
		arrynum = 0;
		
		t0.threshold_upMin                  = 0x15;
		t0.threshold_upResmin               = 0x15;
		t0.threshold_dwnMin                 = 1;
		t0.threshold_dwnResMin              = 1;
		t0.threshold_vErrMin                = 0x15;
		t0.threshold_vErrResMin             = 0x15;
		t0.threshold_cPolarErrMin           = 0x15;
		t0.threshold_cPolarErrResMin        = 0x15;
		t0.threshold_timeErrMin             = 0x10;
		t0.threshold_flyErr                 = 0x10;
		t0.threshold_ddStop                 = MW(0x00,0x10);
		t0.threshold_ddAlm.szRemainMoney[0] = 0;
		t0.threshold_ddAlm.szRemainMoney[1] = 0x20;
		t0.threshold_ddAlm.szRemainMoney[2] = 0;
		t0.threshold_monflow.szMonFlow[0]   = 0x40;
		t0.threshold_monflow.szMonFlow[1]   = 0x02;
		t0.threshold_monflow.szMonFlow[2]   = 0x01;

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000018F,(uint8*)&t0,sizeof(TCSG_E000018F));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	} 
	{//A.11运算量参数 
		TCSG_E0000900 t0; //终端组合有功统计标志
		arrynum = 0;
		
		t0.byAcPowSFlag    = 0x05;
		t0.byReacPowSFlag  = 0x41;
		t0.byReac2PowSFlag = 0x14;
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000900,(uint8*)&t0,sizeof(TCSG_E0000900));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	} 
	
	{//A.12端口参数~只初始化本体加1个模组共7路
		TCSG_E0000A01 t0;
		
		t0.byFF = 00;	//端口功能-485抄表
		t0.byBB = 4;	//通信波特率--1200
		t0.byPP = 1;	//校验方式--偶校验
		t0.byDD = 8;	//数据位-8
		t0.bySS = 0;	//停止位-1
		
		arrynum = 0;
		for(i=0; i<7; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000A00+i,(uint8*)&t0,sizeof(TCSG_E0000A01));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	
	{//A.14负控参数

		TCSG_E0000C40 t0;
		TCSG_E0000C66 t1;
		TCSG_E0000C67 t2;
		TCSG_E0000C68 t3;
		TCSG_E0000E30 t4;
		TCSG_E0000E31 t5;
		TCSG_E0000E32 t6;
		TCSG_E0000E04 t7;			
		uint8 j=0;

		arrynum = 0;

		//遥控拉闸时间
		t0.whhmm  = 0;
		//超过设定值跳闸的过负荷持续时间
		t1.byHour = 0;
		t1.byMin  = 0x10;
		t1.bySec  = 0;	
		//超过设定值跳闸的过负荷持续时间
		t2.byHour = 0;
		t2.byMin  = 0x10;
		t2.bySec  = 0;
		//拉闸命令告警延时
		t3 = 0;
		//断线检测允许时间
		t4 = MW(00,0x30);
		//遥控信号允许时间
		t5 = MW(00,0x30);
		//连续无通信保电判定时间
		t6 = MW(00,0x30);
		//电能费率时段和费率数
		t7.count = 4;
		for (i=0;i<((8-0)*2);i++)
			t7.rate[j++] = 3;//谷
		for (i=0;i<((10-8)*2);i++)
			t7.rate[j++] = 2;//平
		for (i=0;i<((11-10)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((12-11)*2);i++)
			t7.rate[j++] = 0;//尖
		for (i=0;i<((14-12)*2);i++)
			t7.rate[j++] = 2;//平
		for (i=0;i<((15-14)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((17-15)*2);i++)
			t7.rate[j++] = 0;//尖
		for (i=0;i<((19-17)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((24-19)*2);i++)
			t7.rate[j++] = 2;//平
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C40,(uint8*)&t0,sizeof(TCSG_E0000C40));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C66,(uint8*)&t1,sizeof(TCSG_E0000C66));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C67,(uint8*)&t2,sizeof(TCSG_E0000C67));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C68,(uint8*)&t3,sizeof(TCSG_E0000C68));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E30,(uint8*)&t4,sizeof(TCSG_E0000E30));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E31,(uint8*)&t5,sizeof(TCSG_E0000E31));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E32,(uint8*)&t6,sizeof(TCSG_E0000E32));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E04,(uint8*)&t7,sizeof(TCSG_E0000E04));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	
	{//A.17 功能控制参数
		TCSG_E0001200 t0;
		TCSG_E0001203 t1;
		TCSG_E0001206 t2;
		TCSG_E0001208 t3;

		arrynum = 0;
		
		t0.bySta = 0;
		t0.tStartTime.byDay  = 0;
		t0.tStartTime.byHour = 0x20;
		t0.tStartTime.byMin  = 0;
		t0.byDelay = 2;
        t1.bySta   = 0;
		t1.byDelay = 2;		
		t2.bySta = 1;
		t3.valid = 1;
		t3.hhmm = MW(0x15,0x00);
		t3.inter = 0x60;

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001200,(uint8*)&t0,sizeof(TCSG_E0001200));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001201,(uint8*)&t0,sizeof(TCSG_E0001201));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001202,(uint8*)&t0,sizeof(TCSG_E0001202));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001204,(uint8*)&t0,sizeof(TCSG_E0001204));	
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001203,(uint8*)&t1,sizeof(TCSG_E0001203));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001206,(uint8*)&t2,sizeof(TCSG_E0001206));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001207,(uint8*)&t2,sizeof(TCSG_E0001207));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001208,(uint8*)&t3,sizeof(TCSG_E0001208));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	
	{//B.2 电能质量监测参数
		TCSG_E080010F t0;
		TCSG_E0800205 t1;
		uint16 xPara[20]={0};
		arrynum = 0;
		
		t0.threshold_IUnbalOn = MW(0x50,0x00);
		t0.threshold_IUnbalOff = MW(0x30,0x00);
		t0.threshold_VMaxHg    = MW(0x01,0x07);
		t0.threshold_VMinHg    = MW(0x00,0x93);
		t0.threshold_IExLoad   = MW(0x01,0x30);
		t0.threshold_PExLoadOn = MW(0x01,0x20);
		t0.threshold_PExLoadOff= MW(0x00,0x95);
		t0.threshold_I0AlmOn   = MW(0x25,0x00);
		t0.threshold_I0AlmOff  = MW(0x15,0x00);
		t0.threshold_IExLoadOff= MW(0x01,0x00);
		t0.threshold_VUnbalOn  = MW(0x04,0x00);
		t0.threshold_VUnbalOff = MW(0x02,0x00);
		t0.threshold_sysldx.wYC[0] = MW(0x78,0x00);
		t0.threshold_sysldx.wYC[1] = MW(0x85,0x00);
		t0.threshold_sysldx.wYC[2] = MW(0x00,0x50);
		t0.threshold_sysldx.wYC[3] = MW(0x05,0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080010F,(uint8*)&t0,sizeof(TCSG_E080010F));

		xPara[0] = MW(0x10,0x00); //0xE0800200
		xPara[1] = MW(0x10,0x00);
		xPara[2] = MW(0x03,0x00);
		xPara[3] = MW(0x03,0x00);
		for(i=0; i<4; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800200+i,(uint8*)&xPara[i],sizeof(uint16));
		
		t1.byPwValue[0] = MW(0x08,0x00);
		t1.byPwValue[1] = MW(0x08,0x50);
		t1.byPwValue[2] = MW(0x09,0x00);
		t1.byPwValue[3] = MW(0x10,0x00);
		t1.byPwValue[4] = MW(0x10,0x00);
		t1.byPwValue[5] = MW(0x10,0x00);
		t1.byPwValue[6] = MW(0x10,0x00);
		t1.byPwValue[7] = MW(0x10,0x00);
		t1.byPwValue[8] = MW(0x10,0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800205,(uint8*)&t1,sizeof(TCSG_E0800205));
		
		xPara[6] = 0x19;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800206,(uint8*)&xPara[6],sizeof(TCSG_E0800206));
		
		xPara[7]  = MW(0x30,0x00); //TCSG_E0800207
		xPara[8]  = MW(0x22,0x00);
		xPara[9]  = MW(0x10,0x00);
		xPara[10] = MW(0x10,0x00);
		xPara[11] = MW(0x01,0x00);
		xPara[12] = MW(0x01,0x00);
		xPara[13] = MW(0x08,0x00);
		xPara[14] = MW(0x09,0x00);
		for(i=0; i<8; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800207+i,(uint8*)&xPara[7+i],sizeof(uint16));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
}

static void _InitSysParas_ShenZhen(void)
{
	BOOL bRc = FALSE;
	DBC_WRITEDATA_T dbWrArry[32];
	uint8 i,arrynum = 0;
	uint8 Buffer[256] = {0};
	
	for(i=0; i<ArraySize(dbWrArry); i++)
	{
		dbWrArry[i].metid = 0;
		dbWrArry[i].afn   = 0x04;
	}
	
	{//A.2通信参数
		TCSG_E000010F *hPara = (TCSG_E000010F *)Buffer;
		if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE000010F,Buffer,sizeof(Buffer)))
		{
			if(hPara->heart_cycle != 0x07)
			{
				hPara->heart_cycle = 0x07;
				bRc = TRUE;
			}
		}
		if (bRc)
		{
			sys_CSGxxParaWrite(0,0xE000010F,Buffer,sizeof(TCSG_E000010F));
		}
	}
	//告警屏蔽参数
	{
		TCSG_E0000150 t0;
		TCSG_E0000151 t1;
		TCSG_E0000152 t2;
		arrynum=0;

		memset(t0.byArrZDSBMask,0xFF,sizeof(TCSG_E0000150));
#if(APP_SEL == APP_FK)
		t0.byArrZDSBMask[0] = 0xF7;
		t0.byArrZDSBMask[3] = 0x7F;
		t0.byArrZDSBMask[4] = 0x00;
		t0.byArrZDSBMask[5] = 0x7D;
		t0.byArrZDSBMask[6] = 0x3F;
		t0.byArrZDSBMask[7] = 0xFE;
		t0.byArrZDSBMask[8] = 0xFB;
		t0.byArrZDSBMask[9] = 0xF7;
#else
		t0.byArrZDSBMask[0] = 0xF7;
		t0.byArrZDSBMask[3] = 0x7F;
		t0.byArrZDSBMask[4] = 0x00;
		t0.byArrZDSBMask[5] = 0xFD;
		t0.byArrZDSBMask[7] = 0xFE;
		t0.byArrZDSBMask[9] = 0xF7;
#endif
		t0.byArrZDSBMask[31] = 0x7F;
		memset(t1.byArrJugeMask, 0xFF, sizeof(TCSG_E0000151));
		t1.byArrJugeMask[31] = 0x7F;
		memset(t2.byArrRecordMask, 0xFF, sizeof(TCSG_E0000152));
		t2.byArrRecordMask[31] = 0x7F;
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000150,(uint8*)&t0,sizeof(TCSG_E0000150));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000151,(uint8*)&t1,sizeof(TCSG_E0000151));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000152,(uint8*)&t2,sizeof(TCSG_E0000152));	
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	//阈值参数
	{
		TCSG_E000018F t0;
#if(APP_SEL == APP_FK)
		TCSG_E0000E32 t2;
#endif
		arrynum = 0;
		
		t0.threshold_upMin                  = 0x15;
		t0.threshold_upResmin               = 0x15;
		t0.threshold_dwnMin                 = 1;
		t0.threshold_dwnResMin              = 1;
		t0.threshold_vErrMin                = 0x15;
		t0.threshold_vErrResMin             = 0x15;
		t0.threshold_cPolarErrMin           = 0x15;
		t0.threshold_cPolarErrResMin        = 0x15;
		t0.threshold_timeErrMin             = 0x10;
		t0.threshold_flyErr                 = 0x10;
		t0.threshold_ddStop                 = MW(0x00,0x10);
		t0.threshold_ddAlm.szRemainMoney[0] = 0;
		t0.threshold_ddAlm.szRemainMoney[1] = 0x20;
		t0.threshold_ddAlm.szRemainMoney[2] = 0;
		t0.threshold_monflow.szMonFlow[0]   = 0x40;
		t0.threshold_monflow.szMonFlow[1]   = 0x02;
		t0.threshold_monflow.szMonFlow[2]   = 0x01;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000018F,(uint8*)&t0,sizeof(TCSG_E000018F));
		
#if(APP_SEL == APP_FK)
		t2 = MW(0x00,0x30);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E32,(uint8*)&t2,sizeof(TCSG_E0000E32));
#endif
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	//电能质量检测参数
	{
		TCSG_E080010F t0;
		TCSG_E0800205 t1;
		uint16 xPara[20]={0};
		arrynum = 0;
		
		if(GetJCType() == 0x34)
		{
			t0.threshold_IUnbalOn = MW(0x50,0x00);
			t0.threshold_IUnbalOff = MW(0x30,0x00);
		}
		else
		{
			t0.threshold_IUnbalOn = MW(0x30,0x00);
			t0.threshold_IUnbalOff = MW(0x20,0x00);
		}
		t0.threshold_VMaxHg    = MW(0x01,0x07);
		t0.threshold_VMinHg    = MW(0x00,0x93);
		t0.threshold_IExLoad   = MW(0x01,0x30);
		t0.threshold_PExLoadOn = MW(0x01,0x20);
		t0.threshold_PExLoadOff= MW(0x00,0x95);
		t0.threshold_I0AlmOn   = MW(0x25,0x00);
		t0.threshold_I0AlmOff  = MW(0x15,0x00);
		t0.threshold_IExLoadOff= MW(0x01,0x00);
		t0.threshold_VUnbalOn  = MW(0x04,0x00);
		t0.threshold_VUnbalOff = MW(0x02,0x00);
		t0.threshold_sysldx.wYC[0] = MW(0x78,0x00);
		t0.threshold_sysldx.wYC[1] = MW(0x85,0x00);
		t0.threshold_sysldx.wYC[2] = MW(0x00,0x50);
		t0.threshold_sysldx.wYC[3] = MW(0x05,0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080010F,(uint8*)&t0,sizeof(TCSG_E080010F));
		
		xPara[0] = MW(0x10,0x00); 
		xPara[1] = MW(0x10,0x00);
		xPara[2] = MW(0x03,0x00); 
		xPara[3] = MW(0x03,0x00);
		for(i=0; i<4; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800200+i,(uint8*)&xPara[i],sizeof(uint16));
		
		t1.byPwValue[0] = MW(0x08,0x00);
		t1.byPwValue[1] = MW(0x08,0x50);
		t1.byPwValue[2] = MW(0x09,0x00);
		t1.byPwValue[3] = MW(0x10,0x00);
		t1.byPwValue[4] = MW(0x10,0x00);
		t1.byPwValue[5] = MW(0x10,0x00);
		t1.byPwValue[6] = MW(0x10,0x00);
		t1.byPwValue[7] = MW(0x10,0x00);
		t1.byPwValue[8] = MW(0x10,0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800205,(uint8*)&t1,sizeof(TCSG_E0800205));
		
		xPara[4] = 0x19;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800206,(uint8*)&xPara[4],sizeof(TCSG_E0800206));
		
		xPara[5] = MW(0x30,0x00);
		xPara[6] = MW(0x22,0x00);
		xPara[7] = MW(0x10,0x00);
		xPara[8] = MW(0x10,0x00);
		xPara[9] = MW(0x01,0x00);
		xPara[10] = MW(0x01,0x00);
		for(i=0; i<6; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800207+i,(uint8*)&xPara[i+5],sizeof(uint16));	
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
#if(APP_SEL == APP_JZQ)
	//功能控制参数
	{
		TCSG_E0001200 t0;
		TCSG_E0001201 t1;
		TCSG_E0001202 t2;
		TCSG_E0001203 t3;
		TCSG_E0001205 t5;
		TCSG_E0001206 t6;
		TCSG_E0001207 t7;
		TCSG_E000120A tA;
		
		arrynum = 0;
		//关闭台区户变关系
        t0.bySta   = 0;
		t0.byDelay = 2;
		t0.tStartTime.byDay = 0x00;
		t0.tStartTime.byHour= 0x20;
		t0.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001200,(uint8*)&t0,sizeof(TCSG_E0001200));
		//关闭相位识别
		t1.bySta   = 0;
		t1.byDelay = 2;
		t1.tStartTime.byDay = 0x00;
		t1.tStartTime.byHour= 0x20;
		t1.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001201,(uint8*)&t1,sizeof(TCSG_E0001201));
        //关闭定时搜表
		t2.bySta   = 0;
		t2.byDelay = 2;
		t2.tStartTime.byDay = 0x00;
		t2.tStartTime.byHour= 0x20;
		t2.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001202,(uint8*)&t2,sizeof(TCSG_E0001202));
		
		t3.bySta = 0;
		t3.byDelay = 2;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001203,(uint8*)&t3,sizeof(TCSG_E0001203));
		//开启电能表停电/上电告警功能
		t5.bySta = 1; 
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001205,(uint8*)&t5,sizeof(TCSG_E0001205));

		//关闭精准校时功能
		t6.bySta = 0; 
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001206,(uint8*)&t6,sizeof(TCSG_E0001206));
		//开启模块负荷曲线采集
		t7.bySta = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001207,(uint8*)&t7,sizeof(TCSG_E0001207));
		//开启资产管理
		tA.bySta = 1;
		tA.tStartTime.byDay = 0;
		tA.tStartTime.byHour= 0x18;
		tA.tStartTime.byMin = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000120A,(uint8*)&tA,sizeof(TCSG_E000120A));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
#endif
	{//B.2 电能质量监测参数
		uint16 xPara[20]={0};
		
		arrynum = 0;
		xPara[0] = MW(0x08,0x00); //0xE0800200
		xPara[1] = MW(0x09,0x00);
		for(i=0; i<2; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080020D+i,(uint8*)&xPara[i],sizeof(uint16));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{//A.18 安全维护参数
		TCSG_E0001300 t0;
		TCSG_E0000E04 t7;
		uint8 j=0;

		arrynum=0;		
		memset(t0.LcdPassWord,0x31,sizeof(TCSG_E0001300));
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001300,(uint8*)&t0,sizeof(TCSG_E0001300));
		
		t7.count = 4;
		for (i=0;i<((8-0)*2);i++)
			t7.rate[j++] = 3;//谷
		for (i=0;i<((10-8)*2);i++)
			t7.rate[j++] = 2;//平
		for (i=0;i<((11-10)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((12-11)*2);i++)
			t7.rate[j++] = 0;//尖
		for (i=0;i<((14-12)*2);i++)
			t7.rate[j++] = 2;//平
		for (i=0;i<((15-14)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((17-15)*2);i++)
			t7.rate[j++] = 0;//尖
		for (i=0;i<((19-17)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((24-19)*2);i++)
			t7.rate[j++] = 2;//平
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E04,(uint8*)&t7,sizeof(TCSG_E0000E04));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{
		TCSG_E0000900 t0;	//终端组合有功统计标志
		TCSG_E0000160 t1;	//月冻结电量
		TCSG_E1800040 t2;	//需量周期

		arrynum = 0;
		t0.byAcPowSFlag    = 0x05;
		t0.byReacPowSFlag  = 0x41;
		t0.byReac2PowSFlag = 0x14;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000900,(uint8*)&t0,sizeof(TCSG_E0000900));

		//月冻结电量
		t1.byDay = 1;
		t1.byHour = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000160,(uint8*)&t1,sizeof(TCSG_E0000160));

		//需量滑差时间
		t2.demand_cycle = 0x15;
		t2.slidtime = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE1800040,(uint8*)&t2,sizeof(TCSG_E1800040));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
#if(APP_SEL == APP_JZQ)
	{//B.1 测量点参数
		
		//写全事件采集参数
        uint8 daylist[] = {0x06,0x01,0x00,0x01,0x19,0x01,0x03,0x01,0x00,0x02,0x19,0x01,0x03,0x01,0x00,0x03,0x19,0x01,0x03,0x00,0x0D,0x30,0x03,0x01,0x03,0x00,0x01,0x30,0x03,0x01,0x03,0x00,0x00,0x11,0x03,0x01,0x03};
		uint8 monlist[] = {0x20,0x00,0x0E,0x30,0x03,0x01,0x04,0x01,0x00,0x01,0x10,0x01,0x04,0x01,0x00,0x02,0x10,0x01,0x04,0x01,0x00,0x03,0x10,0x01,0x04,0x01,0x00,0x01,0x11,0x01,0x04,0x01,0x00,0x02,0x11,0x01,0x04,
			0x01,0x00,0x03,0x11,0x01,0x04,0x01,0x00,0x01,0x12,0x01,0x04,0x01,0x00,0x02,0x12,0x01,0x04,0x01,0x00,0x03,0x12,0x01,0x04,0x01,0x00,0x00,0x16,0x01,0x04,0x00,0x04,0x30,0x03,0x01,0x04,
			0x01,0x00,0x01,0x18,0x01,0x04,0x01,0x00,0x02,0x18,0x01,0x04,0x01,0x00,0x03,0x18,0x01,0x04,0x01,0x00,0x01,0x13,0x01,0x04,0x01,0x00,0x02,0x13,0x01,0x04,0x01,0x00,0x03,0x13,0x01,0x04,
			0x00,0x00,0x05,0x03,0x01,0x04,0x01,0x00,0x00,0x14,0x01,0x04};
		uint8 InvalidBuf[] = {0x09,0x07,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
		
        //1-32级分类参数无效
		arrynum = 0;
		for(i=1; i<=32; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],i,0x04,0xE000FF00,InvalidBuf,sizeof(InvalidBuf));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
		//写默认
		sys_CSGxxParaWrite(1,0xE000FF00,daylist,sizeof(daylist));
        sys_CSGxxParaWrite(2,0xE000FF00,monlist,sizeof(monlist));
	}
#endif
	{//轮显设置
		SetInitDispStatus();
	}

#if(APP_SEL == APP_FK)
	{
		TCSG_E0800214 t4;	
		TCSG_E0800215 t5;
		TCSG_E0800216 t6;	
		TCSG_E0800217 t7;	
		TCSG_E0800218 t8;	
		arrynum = 0;
	
		t4 = 0x10;
		t5 = 0x05;
		t6 = 0x05;
		t7 = 0x05;
		t8 = 0x05;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800214,(uint8 *)&t4,sizeof(TCSG_E0800214));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800215,(uint8 *)&t5,sizeof(TCSG_E0800215));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800216,(uint8 *)&t6,sizeof(TCSG_E0800216));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800217,(uint8 *)&t7,sizeof(TCSG_E0800217));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800218,(uint8 *)&t8,sizeof(TCSG_E0800218));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);		
	}
#endif
}

static void _InitSysParas_GuiZhou(void)
{
	BOOL bRc = FALSE;
	DBC_WRITEDATA_T dbWrArry[16];
	uint8 i,arrynum = 0;
	uint8 Buffer[256] = {0};

	for(i=0; i<ArraySize(dbWrArry); i++)
	{
		dbWrArry[i].metid = 0;
		dbWrArry[i].afn   = 0x04;
	}

	{//A.2通信参数
		TCSG_E000010F *hPara = (TCSG_E000010F *)Buffer;
		if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE000010F,Buffer,sizeof(Buffer)))
		{
			if(hPara->heart_cycle != 0x05)
			{
				hPara->heart_cycle = 0x05;
				bRc = TRUE;
			}
			if (hPara->redial_interv != 0x10)
			{
				hPara->redial_interv = 0x10;
				bRc = TRUE;
			}
			if (hPara->redial_num != 0x99)
			{
				hPara->redial_num = 0x99;
				bRc = TRUE;
			}
		}
		if (bRc)
		{
			sys_CSGxxParaWrite(0,0xE000010F,Buffer,sizeof(TCSG_E000010F));
		}
	}
	{//A.5 告警屏蔽
		TCSG_E0000150 t0;
		TCSG_E0000151 t1;

		arrynum = 0;
		memset(t0.byArrZDSBMask,0x00,sizeof(TCSG_E0000150));
		t0.byArrZDSBMask[0] = 0x3D;
		t0.byArrZDSBMask[1] = 0xF0;
		t0.byArrZDSBMask[2] = 0xFF;
		t0.byArrZDSBMask[3] = 0xFF;
		t0.byArrZDSBMask[4] = 0x83;
		t0.byArrZDSBMask[5] = 0xFB;
		t0.byArrZDSBMask[6] = 0xFF;
		t0.byArrZDSBMask[7] = 0x23;
		t0.byArrZDSBMask[9] = 0x30;
		t0.byArrZDSBMask[10] = 0x20;
		memset(t1.byArrJugeMask, 0x00, sizeof(TCSG_E0000151));
		t1.byArrJugeMask[0] = 0x3D;
		t1.byArrJugeMask[1] = 0xF0;
		t1.byArrJugeMask[2] = 0xFF;
		t1.byArrJugeMask[3] = 0xFF;
		t1.byArrJugeMask[4] = 0xFF;
		t1.byArrJugeMask[5] = 0xFB;
		t1.byArrJugeMask[6] = 0xFF;
		t1.byArrJugeMask[7] = 0x23;
		t1.byArrJugeMask[8] = 0x80;
		t1.byArrJugeMask[9] = 0x3B;
		t1.byArrJugeMask[10] = 0xE0;
		t1.byArrJugeMask[11] = 0x80;
		t1.byArrJugeMask[12] = 0x5F;

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000150,(uint8*)&t0,sizeof(TCSG_E0000150));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000151,(uint8*)&t1,sizeof(TCSG_E0000151));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	
	{//A.8 阈值参数
		TCSG_E000018F t0;
		
		arrynum = 0;
		t0.threshold_upMin                  = 0x15;
		t0.threshold_upResmin               = 0x15;
		t0.threshold_dwnMin                 = 1;
		t0.threshold_dwnResMin              = 1;
		t0.threshold_vErrMin                = 0x15;
		t0.threshold_vErrResMin             = 0x15;
		t0.threshold_cPolarErrMin           = 0x15;
		t0.threshold_cPolarErrResMin        = 0x15;
		t0.threshold_timeErrMin             = 0x10;
		t0.threshold_flyErr                 = 0x10;
		t0.threshold_ddStop                 = MW(0x00,0x10);
		t0.threshold_ddAlm.szRemainMoney[0] = 0;
		t0.threshold_ddAlm.szRemainMoney[1] = 0x20;
		t0.threshold_ddAlm.szRemainMoney[2] = 0;
		t0.threshold_monflow.szMonFlow[0]   = 0x40;
		t0.threshold_monflow.szMonFlow[1]   = 0x02;
		t0.threshold_monflow.szMonFlow[2]   = 0x01;
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000018F,(uint8*)&t0,sizeof(TCSG_E000018F));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{//A.12 端口参数
		TCSG_E0000A01 t0,t1;

		t0.byFF = 00;	//端口功能-485抄表
		t0.byBB = 0x20;	//通信波特率--9600
		t0.byPP = 1;	//校验方式--偶校验
		t0.byDD = 8;	//数据位-8
		t0.bySS = 0;	//停止位-1

		arrynum = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000A00,(uint8*)&t0,sizeof(TCSG_E0000A01));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000A01,(uint8*)&t0,sizeof(TCSG_E0000A01));

		t1.byFF = 03;	//端口功能-485上传
		t1.byBB = 0x20;	//通信波特率--9600
		t1.byPP = 1;	//校验方式--偶校验
		t1.byDD = 8;	//数据位-8
		t1.bySS = 0;	//停止位-1

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000A02,(uint8*)&t1,sizeof(TCSG_E0000A01));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{//A.14负控参数

		TCSG_E0000C40 t0;
		TCSG_E0000C66 t1;
		TCSG_E0000C67 t2;
		TCSG_E0000C68 t3;
		TCSG_E0000E30 t4;
		TCSG_E0000E31 t5;
		TCSG_E0000E32 t6;
		TCSG_E0000E04 t7;			
		uint8 j=0;

		arrynum = 0;
		t0.whhmm = 0;


		t1.byHour = 0;
		t1.byMin  = 0x10;
		t1.bySec  = 0;


		t2.byHour = 0;
		t2.byMin  = 0x10;
		t2.bySec  = 0;


		t3 = 0;
	//断线检测允许时间

		t4 = MW(00,0x30);


		t5 = MW(00,0x30);


		t6 = MW(00,0x30);


		t7.count = 4;
		for (i=0;i<((8-0)*2);i++)
			t7.rate[j++] = 3;//谷
		for (i=0;i<((10-8)*2);i++)
			t7.rate[j++] = 2;//平
		for (i=0;i<((11-10)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((12-11)*2);i++)
			t7.rate[j++] = 0;//尖
		for (i=0;i<((14-12)*2);i++)
			t7.rate[j++] = 2;//平
		for (i=0;i<((15-14)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((17-15)*2);i++)
			t7.rate[j++] = 0;//尖
		for (i=0;i<((19-17)*2);i++)
			t7.rate[j++] = 1;//峰
		for (i=0;i<((24-19)*2);i++)
			t7.rate[j++] = 2;//平

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C40,(uint8*)&t0,sizeof(TCSG_E0000C40));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C66,(uint8*)&t1,sizeof(TCSG_E0000C66));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C67,(uint8*)&t2,sizeof(TCSG_E0000C67));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C68,(uint8*)&t3,sizeof(TCSG_E0000C68));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E30,(uint8*)&t4,sizeof(TCSG_E0000E30));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E31,(uint8*)&t5,sizeof(TCSG_E0000E31));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E32,(uint8*)&t6,sizeof(TCSG_E0000E32));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E04,(uint8*)&t7,sizeof(TCSG_E0000E04));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	{//A.17 功能控制参数
		TCSG_E0001200 t0;
		TCSG_E0001203 t1;
		TCSG_E0001205 t2;
		TCSG_E0001206 t3;
		TCSG_E0001208 t4;

		arrynum = 0;
		t0.bySta = 0;
		t0.tStartTime.byDay  = 0;
		t0.tStartTime.byHour = 0x20;
		t0.tStartTime.byMin  = 0;
		t0.byDelay = 2;


        t1.bySta   = 0;
		t1.byDelay = 2;

		t2.bySta = 1;

		t3.bySta = 1;

		t4.valid = 1;
		t4.hhmm = MW(0x15,0x00);
		t4.inter = 0x60;

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001200,(uint8*)&t0,sizeof(TCSG_E0001200));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001201,(uint8*)&t0,sizeof(TCSG_E0001201));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001202,(uint8*)&t0,sizeof(TCSG_E0001202));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001204,(uint8*)&t0,sizeof(TCSG_E0001204));	
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001203,(uint8*)&t1,sizeof(TCSG_E0001203));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001205,(uint8*)&t2,sizeof(TCSG_E0001205));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001206,(uint8*)&t3,sizeof(TCSG_E0001206));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001207,(uint8*)&t3,sizeof(TCSG_E0001207));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001208,(uint8*)&t4,sizeof(TCSG_E0001208));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	{//默认密码
		TCSG_E0001300 t0;
		arrynum  =0;
		memset(t0.LcdPassWord,0x31,sizeof(TCSG_E0001300));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001300,(uint8*)&t0,sizeof(TCSG_E0001300));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{//B.2 电能质量监测参数
		TCSG_E080010F t0;
		TCSG_E0800205 t1;
		uint16 xPara[20]={0};
		arrynum = 0;
		
		if(GetJCType() == 0x34)
		{
			t0.threshold_IUnbalOn = MW(0x50,0x00);
			t0.threshold_IUnbalOff = MW(0x30,0x00);
		}
		else
		{
			t0.threshold_IUnbalOn = MW(0x30,0x00);
			t0.threshold_IUnbalOff = MW(0x20,0x00);
		}
		t0.threshold_VMaxHg    = MW(0x01,0x07);
		t0.threshold_VMinHg    = MW(0x00,0x93);
		t0.threshold_IExLoad   = MW(0x01,0x30);
		t0.threshold_PExLoadOn = MW(0x01,0x20);
		t0.threshold_PExLoadOff= MW(0x00,0x95);
		t0.threshold_I0AlmOn   = MW(0x25,0x00);
		t0.threshold_I0AlmOff  = MW(0x15,0x00);
		t0.threshold_IExLoadOff= MW(0x01,0x00);
		t0.threshold_VUnbalOn  = MW(0x04,0x00);
		t0.threshold_VUnbalOff = MW(0x02,0x00);
		t0.threshold_sysldx.wYC[0] = MW(0x78,0x00);
		t0.threshold_sysldx.wYC[1] = MW(0x85,0x00);
		t0.threshold_sysldx.wYC[2] = MW(0x00,0x50);
		t0.threshold_sysldx.wYC[3] = MW(0x05,0x00);
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080010F,(uint8*)&t0,sizeof(TCSG_E080010F));
		
		xPara[0] = MW(0x10,0x00); //0xE0800200
		xPara[1] = MW(0x10,0x00);
		xPara[2] = MW(0x03,0x00);
		xPara[3] = MW(0x03,0x00);
		for(i=0; i<4; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800200+i,(uint8*)&xPara[i],sizeof(uint16));
		
		t1.byPwValue[0] = MW(0x08,0x00);
		t1.byPwValue[1] = MW(0x08,0x50);
		t1.byPwValue[2] = MW(0x09,0x00);
		t1.byPwValue[3] = MW(0x10,0x00);
		t1.byPwValue[4] = MW(0x10,0x00);
		t1.byPwValue[5] = MW(0x10,0x00);
		t1.byPwValue[6] = MW(0x10,0x00);
		t1.byPwValue[7] = MW(0x10,0x00);
		t1.byPwValue[8] = MW(0x10,0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800205,(uint8*)&t1,sizeof(TCSG_E0800205));
		
		xPara[6] = 0x19;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800206,(uint8*)&xPara[6],sizeof(TCSG_E0800206));
		
		xPara[7]  = MW(0x30,0x00); //TCSG_E0800207
		xPara[8]  = MW(0x22,0x00);
		xPara[9]  = MW(0x10,0x00);
		xPara[10] = MW(0x10,0x00);
		xPara[11] = MW(0x01,0x00);
		xPara[12] = MW(0x01,0x00);
		xPara[13] = MW(0x08,0x00);
		xPara[14] = MW(0x09,0x00);
		for(i=0; i<8; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800207+i,(uint8*)&xPara[7+i],sizeof(uint16));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

#if(APP_SEL == APP_FK)
	{
		TCSG_E0800210 t0;
		TCSG_E0800211 t1;
		TCSG_E0800212 t2;
		TCSG_E0800213 t3;
		TCSG_E0800214 t4;	
		TCSG_E0800215 t5;
		TCSG_E0800216 t6;	
		TCSG_E0800217 t7;	
		TCSG_E0800218 t8;	
		arrynum = 0;
		
		t0 = MW(0x09,0x00);
		t1 = MW(0x14,0x00);
		t2 = MW(0x01,0x00);
		t3 = MW(0x00,0x20);
		t4 = 0x10;
		t5 = 0x05;
		t6 = 0x05;
		t7 = 0x05;
		t8 = 0x05;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800210,(uint8 *)&t0,sizeof(TCSG_E0800210));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800211,(uint8 *)&t1,sizeof(TCSG_E0800211));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800212,(uint8 *)&t2,sizeof(TCSG_E0800212));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800213,(uint8 *)&t3,sizeof(TCSG_E0800213));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800214,(uint8 *)&t4,sizeof(TCSG_E0800214));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800215,(uint8 *)&t5,sizeof(TCSG_E0800215));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800216,(uint8 *)&t6,sizeof(TCSG_E0800216));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800217,(uint8 *)&t7,sizeof(TCSG_E0800217));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800218,(uint8 *)&t8,sizeof(TCSG_E0800218));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);		
	}
#endif
}

static void _safe_portCtrl(void)
{
	updata_safeMonitor(SER_MONITOR_SSH,0,0,0,TRUE,FALSE,FALSE);//SSH
	updata_safeMonitor(SER_MONITOR_MQTT,0,0,0,TRUE,FALSE,FALSE);//MQTT
	updata_safeMonitor(SER_MONITOR_MAX,23,0,0,TRUE,FALSE,FALSE);//telnet
}

static void _InitSysParas_GuangDong(void)
{
	BOOL bRc = FALSE;
	DBC_WRITEDATA_T dbWrArry[16];
	uint8 i,arrynum = 0;
	uint8 Buffer[256] = {0};

	_safe_portCtrl();
	{//A.2通信参数
		TCSG_E000010F* hPara = (TCSG_E000010F*)Buffer;
		if (CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0, 0xE000010F, Buffer, sizeof(Buffer)))
		{
			if (hPara->heart_cycle != 0x05)
			{
				hPara->heart_cycle = 0x05;
				bRc = TRUE;
			}
			if (hPara->redial_interv != 0x10)
			{
				hPara->redial_interv = 0x10;
				bRc = TRUE;
			}
			if (hPara->redial_num != 0x99)
			{
				hPara->redial_num = 0x99;
				bRc = TRUE;
			}
			if (hPara->isudp != 0)
			{
				hPara->isudp = 0;
				bRc = TRUE;
			}
			if (hPara->compresstype != 0)
			{
				hPara->compresstype = 0;
				bRc = TRUE;
			}
		}
		if (bRc)
			sys_CSGxxParaWrite(0, 0xE000010F, Buffer, sizeof(TCSG_E000010F));
	}
	{//A.5 告警屏蔽
		TCSG_E0000150 t0;
		TCSG_E0000151 t1;
		TCSG_E0000152 t2;
		arrynum = 0;
		memset(t0.byArrZDSBMask,0xFF,sizeof(TCSG_E0000150));
		t0.byArrZDSBMask[1]    = 0x7F;
		t0.byArrZDSBMask[2]    = 0xFC;
		t0.byArrZDSBMask[3]    = 0x7F;
		t0.byArrZDSBMask[4]    = 0x00;
		t0.byArrZDSBMask[5]    = 0xFC;
		t0.byArrZDSBMask[31]   = 0x7F;
		memset(t1.byArrJugeMask, 0xFF, sizeof(TCSG_E0000151));
		t1.byArrJugeMask[31]   = 0x7F;

		memset(t2.byArrRecordMask,0xFF,sizeof(TCSG_E0000152));
		t2.byArrRecordMask[31] = 0x7F;

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000150,(uint8*)&t0,sizeof(TCSG_E0000150));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000151,(uint8*)&t1,sizeof(TCSG_E0000151));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000152,(uint8*)&t2,sizeof(TCSG_E0000152));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{//A.8 阈值参数
		TCSG_E000018F t0;
		arrynum = 0;
		
		t0.threshold_upMin                  = 0x15;
		t0.threshold_upResmin               = 0x15;
		t0.threshold_dwnMin                 = 1;
		t0.threshold_dwnResMin              = 1;
		t0.threshold_vErrMin                = 0x15;
		t0.threshold_vErrResMin             = 0x15;
		t0.threshold_cPolarErrMin           = 0x15;
		t0.threshold_cPolarErrResMin        = 0x15;
		t0.threshold_timeErrMin             = 0x10;
		t0.threshold_flyErr                 = 0x10;
		t0.threshold_ddStop                 = MW(0x00,0x10);
		t0.threshold_ddAlm.szRemainMoney[0] = 0;
		t0.threshold_ddAlm.szRemainMoney[1] = 0x20;
		t0.threshold_ddAlm.szRemainMoney[2] = 0;
		t0.threshold_monflow.szMonFlow[0]   = 0x40;
		t0.threshold_monflow.szMonFlow[1]   = 0x02;
		t0.threshold_monflow.szMonFlow[2]   = 0x01;
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000018F,(uint8*)&t0,sizeof(TCSG_E000018F));
		
#if(MUSER == MAR_GUANG_ZHOU && APP_SEL == APP_JZQ)
		{
			TCSG_E00001A0 t2;
			t2.curRange = 0x95;
			t2.curTime = 0x01;
			t2.lastRange[0] = 0;
			t2.lastRange[1] = 0x02;
			t2.lastRange[2] = 0;
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE00001A0,(uint8*)&t2,sizeof(TCSG_E00001A0));
		}
#endif
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	//电能质量检测参数
	{
		TCSG_E080010F t0;
		TCSG_E0800205 t1;
		uint16 xPara[20] = { 0 };
		arrynum = 0;
		if(GetJCType() == 0x33)
		{
			t0.threshold_IUnbalOn = MW(0x30, 0x00);
			t0.threshold_IUnbalOff = MW(0x20, 0x00);
		}
		else
		{
			t0.threshold_IUnbalOn = MW(0x50, 0x00);
			t0.threshold_IUnbalOff = MW(0x30, 0x00);
		}
		t0.threshold_VMaxHg = MW(0x01, 0x07);
		t0.threshold_VMinHg = MW(0x00, 0x93);
		t0.threshold_IExLoad = MW(0x01, 0x30);
		t0.threshold_PExLoadOn = MW(0x01, 0x20);
		t0.threshold_PExLoadOff = MW(0x00, 0x95);
		t0.threshold_I0AlmOn = MW(0x25, 0x00);
		t0.threshold_I0AlmOff = MW(0x15, 0x00);
		t0.threshold_IExLoadOff = MW(0x01, 0x00);
		t0.threshold_VUnbalOn = MW(0x04, 0x00);
		t0.threshold_VUnbalOff = MW(0x02, 0x00);
		t0.threshold_sysldx.wYC[0] = MW(0x78, 0x00);
		t0.threshold_sysldx.wYC[1] = MW(0x85, 0x00);
		t0.threshold_sysldx.wYC[2] = MW(0x00, 0x50);
		t0.threshold_sysldx.wYC[3] = MW(0x05, 0x00);

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080010F,(uint8*)&t0,sizeof(TCSG_E080010F));

		xPara[0] = MW(0x10, 0x00);
		xPara[1] = MW(0x10, 0x00);
		xPara[2] = MW(0x03, 0x00);
		xPara[3] = MW(0x03, 0x00);
		for (i = 0; i < 4; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800200 + i,(uint8*)&xPara[i],sizeof(uint16));

		t1.byPwValue[0] = MW(0x08, 0x00);
		t1.byPwValue[1] = MW(0x08, 0x50);
		t1.byPwValue[2] = MW(0x09, 0x00);
#if (APP_SEL == APP_FK)
		t1.byPwValue[3] = MW(0x00, 0x00);
		t1.byPwValue[4] = MW(0x00, 0x00);
		t1.byPwValue[5] = MW(0x00, 0x00);
		t1.byPwValue[6] = MW(0x00, 0x00);
		t1.byPwValue[7] = MW(0x00, 0x00);
		t1.byPwValue[8] = MW(0x00, 0x00);
#else
		t1.byPwValue[3] = MW(0x10, 0x00);
		t1.byPwValue[4] = MW(0x10, 0x00);
		t1.byPwValue[5] = MW(0x10, 0x00);
		t1.byPwValue[6] = MW(0x10, 0x00);
		t1.byPwValue[7] = MW(0x10, 0x00);
		t1.byPwValue[8] = MW(0x10, 0x00);
#endif
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800205,(uint8*)&t1,sizeof(TCSG_E0800205));

		xPara[4] = 0x19;//参数确认书19
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800206,(uint8*)&xPara[4],sizeof(TCSG_E0800206));

		xPara[5] = MW(0x30, 0x00);
		xPara[6] = MW(0x22, 0x00);
		xPara[7] = MW(0x10, 0x00);
		xPara[8] = MW(0x10, 0x00);
		xPara[9] = MW(0x01, 0x00);
		xPara[10] = MW(0x01, 0x00);
		for (i = 0; i < 6; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800207 + i,(uint8*)&xPara[i + 5],sizeof(uint16));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
	{//A.18 安全维护参数
		TCSG_E0001300 t0;
		TCSG_E0000E04 t7;
		uint8 j = 0;

		memset(t0.LcdPassWord, 0x31, sizeof(TCSG_E0001300));
		arrynum = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001300,(uint8*)&t0,sizeof(TCSG_E0001300));

		//电能费率时段和费率数
		t7.count = 4;
		for (i = 0; i < ((8 - 0) * 2); i++)
			t7.rate[j++] = 3;//谷
		for (i = 0; i < ((10 - 8) * 2); i++)
			t7.rate[j++] = 2;//平
		for (i = 0; i < ((11 - 10) * 2); i++)
			t7.rate[j++] = 1;//峰
		for (i = 0; i < ((12 - 11) * 2); i++)
			t7.rate[j++] = 0;//尖
		for (i = 0; i < ((14 - 12) * 2); i++)
			t7.rate[j++] = 2;//平
		for (i = 0; i < ((15 - 14) * 2); i++)
			t7.rate[j++] = 1;//峰
		for (i = 0; i < ((17 - 15) * 2); i++)
			t7.rate[j++] = 0;//尖
		for (i = 0; i < ((19 - 17) * 2); i++)
			t7.rate[j++] = 1;//峰
		for (i = 0; i < ((24 - 19) * 2); i++)
			t7.rate[j++] = 2;//平
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E04,(uint8*)&t7,sizeof(TCSG_E0000E04));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
	{
		TCSG_E0000900 t0;	//终端组合有功统计标志
		TCSG_E0000160 t1;	//月冻结电量
		TCSG_E1800040 t2;	//需量周期

		arrynum = 0;
		t0.byAcPowSFlag = 0x05;
		t0.byReacPowSFlag = 0x41;
		t0.byReac2PowSFlag = 0x14;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000900,(uint8*)&t0,sizeof(TCSG_E0000900));

		//月冻结电量
		t1.byDay = 1;
		t1.byHour = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000160,(uint8*)&t1,sizeof(TCSG_E0000160));

		//需量滑差时间
		t2.slidtime = 0x01;
		t2.demand_cycle = 0x15;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE1800040,(uint8*)&t2,sizeof(TCSG_E1800040));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
	//功能控制参数
	{
		TCSG_E0001200 t0;
		TCSG_E0001201 t1;
		TCSG_E0001202 t2;
		TCSG_E0001203 t3;
		TCSG_E0001205 t5;
		TCSG_E0001206 t6;
		TCSG_E0001207 t7;
		TCSG_E000120A tA;
		TCSG_E0800032 tbc;
		TCSG_E000120C tctl;

		arrynum = 0;
		//关闭台区户变关系
		t0.bySta = 0;
		t0.byDelay = 2;
		t0.tStartTime.byDay = 0x00;
		t0.tStartTime.byHour = 0x20;
		t0.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001200,(uint8*)&t0,sizeof(TCSG_E0001200));

		//关闭相位识别
		t1.bySta = 0;
		t1.byDelay = 2;
		t1.tStartTime.byDay = 0x00;
		t1.tStartTime.byHour = 0x20;
		t1.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001201,(uint8*)&t1,sizeof(TCSG_E0001201));
		//关闭定时搜表
		t2.bySta = 0;
		t2.byDelay = 2;
		t2.tStartTime.byDay = 0x00;
		t2.tStartTime.byHour = 0x20;
		t2.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001202,(uint8*)&t2,sizeof(TCSG_E0001202));

		t3.bySta = 0;
		t3.byDelay = 2;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001203,(uint8*)&t3,sizeof(TCSG_E0001203));

		//开启电能表停电/上电告警功能
		t5.bySta = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001205,(uint8*)&t5,sizeof(TCSG_E0001205));

		//关闭精准校时功能
		t6.bySta = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001206,(uint8*)&t6,sizeof(TCSG_E0001206));

		//开启模块负荷曲线采集
		t7.bySta = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001207,(uint8*)&t7,sizeof(TCSG_E0001207));

		//开启资产管理
		tA.bySta = 1;
		tA.tStartTime.byDay = 0x01;
		tA.tStartTime.byHour = 0x18;
		tA.tStartTime.byMin = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000120A,(uint8*)&tA,sizeof(TCSG_E000120A));

		//曲线补采
		tbc.bc_fun = 1;
		tbc.bb_cycle = MW(0,0x15);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800032,(uint8*)&tbc,sizeof(TCSG_E0800032));

		//曲线采集完整率保障模式功能控制参数
		tctl.data_yy = 0x01;
		tctl.func_zz = 0x01;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000120C,(uint8*)&tctl,sizeof(TCSG_E000120C));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
#if(APP_SEL == APP_FK)
	{
		TCSG_E0800210 t0;
		TCSG_E0800211 t1;
		TCSG_E0800212 t2;
		TCSG_E0800213 t3;
		TCSG_E0800214 t4;	
		TCSG_E0800215 t5;
		TCSG_E0800216 t6;	
		TCSG_E0800217 t7;	
		TCSG_E0800218 t8;
		TCSG_E0000E32 t9;
		arrynum = 0;
		
		t0 = MW(0x09,0x00);
		t1 = MW(0x14,0x00);
		t2 = MW(0x01,0x00);
		t3 = MW(0x00,0x20);
		t4 = 0x10;
		t5 = 0x05;
		t6 = 0x05;
		t7 = 0x05;
		t8 = 0x05;
		//连续无通信保电判定时间
		t9 = MW(00,0x30);

		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800210,(uint8 *)&t0,sizeof(TCSG_E0800210));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800211,(uint8 *)&t1,sizeof(TCSG_E0800211));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800212,(uint8 *)&t2,sizeof(TCSG_E0800212));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800213,(uint8 *)&t3,sizeof(TCSG_E0800213));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800214,(uint8 *)&t4,sizeof(TCSG_E0800214));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800215,(uint8 *)&t5,sizeof(TCSG_E0800215));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800216,(uint8 *)&t6,sizeof(TCSG_E0800216));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800217,(uint8 *)&t7,sizeof(TCSG_E0800217));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800218,(uint8 *)&t8,sizeof(TCSG_E0800218));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E32,(uint8 *)&t9,sizeof(TCSG_E0000E32));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);		
	}
#endif
	//广东要求关闭端口，主要有ssh的22与35520，telnet-22，MQTT-1883
//	_safe_portCtrl();
	{//轮显设置
		SetInitDispStatus();
	}
}

static void _InitSysParas_YunNan(void)
{
	BOOL bRc = FALSE;
	DBC_WRITEDATA_T dbWrArry[16];
	uint8 i,arrynum = 0;
	uint8 Buffer[256] = {0};

	{//A.2通信参数
		TCSG_E000010F *hPara = (TCSG_E000010F *)Buffer;
		if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE000010F,Buffer,sizeof(Buffer)))
		{
			if (hPara->heart_cycle != 0x05)
			{
                hPara->heart_cycle = 0x05;
				bRc = TRUE;
			}
			if (hPara->redial_interv != 0x10)
			{
				hPara->redial_interv = 0x10;
				bRc = TRUE;
			}
			if (hPara->redial_num != 0x99)
			{
				hPara->redial_num = 0x99;
				bRc = TRUE;
			}
            if (hPara->isudp != 0)
			{
				hPara->isudp = 0;
				bRc = TRUE;
			}
            if (hPara->compresstype != 0)
			{
				hPara->compresstype = 0;
				bRc = TRUE;
			}
		}
		if (bRc)
		{
			sys_CSGxxParaWrite(0,0xE000010F,Buffer,sizeof(TCSG_E000010F));
		}
	}
	{//A.5 告警屏蔽_专变
		TCSG_E0000150 t0;
		TCSG_E0000151 t1;
		TCSG_E0000152 t2;

		arrynum = 0;
		memset(t0.byArrZDSBMask,0x00,sizeof(TCSG_E0000150));
		memset(t1.byArrJugeMask, 0x00, sizeof(TCSG_E0000151));
		memset(t2.byArrRecordMask,0x00,sizeof(TCSG_E0000152));
		if(APP_SEL == APP_FK)
		{
			t0.byArrZDSBMask[5]  = 0x02;
			t0.byArrZDSBMask[6]  = 0x0E;
			t0.byArrZDSBMask[7]  = 0x20;
			t0.byArrZDSBMask[9]  = 0x30;
			t0.byArrZDSBMask[16]  = 0x7F;//电能质量
			t0.byArrZDSBMask[28] = 0x09;
			t1.byArrJugeMask[5]  = 0x02;
			t1.byArrJugeMask[6]  = 0x0E;
			t1.byArrJugeMask[7]  = 0x20;
			t1.byArrJugeMask[9]  = 0x30;
			t1.byArrJugeMask[16]  = 0x7F;
			t1.byArrJugeMask[28] = 0x09;
		}
		else
		{
			t0.byArrZDSBMask[3]  = 0x70;
			t0.byArrZDSBMask[5]  = 0x02;
			t0.byArrZDSBMask[6]  = 0x0E;
			t0.byArrZDSBMask[7]  = 0x20;
			t0.byArrZDSBMask[9]  = 0x38;
			t0.byArrZDSBMask[16] = 0x7F;///电能质量
			t0.byArrZDSBMask[28] = 0x1B;
			t1.byArrJugeMask[3]  = 0x70;
			t1.byArrJugeMask[5]  = 0x02;
			t1.byArrJugeMask[6]  = 0x0E;
			t1.byArrJugeMask[7]  = 0x20;
			t1.byArrJugeMask[9]  = 0x38;
			t1.byArrJugeMask[16] = 0x7F;
			t1.byArrJugeMask[28] = 0x1B;
		}
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000150,(uint8*)&t0,sizeof(TCSG_E0000150));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000151,(uint8*)&t1,sizeof(TCSG_E0000151));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000152,(uint8*)&t2,sizeof(TCSG_E0000152));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{//A.8 阈值参数
		TCSG_E000018F t0;
		
		arrynum = 0;
		t0.threshold_upMin = 0x15;
		t0.threshold_upResmin = 0x15;
		t0.threshold_dwnMin = 1;
		t0.threshold_dwnResMin = 1;
		t0.threshold_vErrMin = 0x15;
		t0.threshold_vErrResMin = 0x15;
		t0.threshold_cPolarErrMin = 0x15;
		t0.threshold_cPolarErrResMin = 0x15;
		t0.threshold_timeErrMin = 0x10;
		t0.threshold_flyErr = 0x10;
		t0.threshold_ddStop = MW(0x00, 0x10);
		t0.threshold_ddAlm.szRemainMoney[0] = 0;
		t0.threshold_ddAlm.szRemainMoney[1] = 0x20;
		t0.threshold_ddAlm.szRemainMoney[2] = 0;
		t0.threshold_monflow.szMonFlow[0] = 0x40;
		t0.threshold_monflow.szMonFlow[1] = 0x02;
		t0.threshold_monflow.szMonFlow[2] = 0x01;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000018F,(uint8*)&t0,sizeof(TCSG_E000018F));

		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	} 
	{//B.2 电能质量监测参数
		TCSG_E080010F t0;
		TCSG_E0800205 t1;
		uint16 xPara[20] = { 0 };
		arrynum = 0;
		
		if(GetJCType() == 0x34)
		{//三相四线
			t0.threshold_IUnbalOn = MW(0x50, 0x00);
			t0.threshold_IUnbalOff = MW(0x40, 0x00);
		}
		else
		{//三相三
			t0.threshold_IUnbalOn = MW(0x30, 0x00);
			t0.threshold_IUnbalOff = MW(0x25, 0x00);
		}
		t0.threshold_VMaxHg = MW(0x01, 0x07);
		t0.threshold_VMinHg = MW(0x00, 0x93);
		t0.threshold_IExLoad = MW(0x01, 0x30);
		t0.threshold_PExLoadOn = MW(0x01, 0x20);
		t0.threshold_PExLoadOff = MW(0x00, 0x95);
		t0.threshold_I0AlmOn = MW(0x25, 0x00);
		t0.threshold_I0AlmOff = MW(0x15, 0x00);
		t0.threshold_IExLoadOff = MW(0x01, 0x00);
		t0.threshold_VUnbalOn = MW(0x04, 0x00);
		t0.threshold_VUnbalOff = MW(0x02, 0x00);
		t0.threshold_sysldx.wYC[0] = MW(0x78, 0x00);
		t0.threshold_sysldx.wYC[1] = MW(0x85, 0x00);
		t0.threshold_sysldx.wYC[2] = MW(0x00, 0x50);
		t0.threshold_sysldx.wYC[3] = MW(0x05, 0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080010F,(uint8*)&t0,sizeof(TCSG_E080010F));
		
		xPara[0] = MW(0x05, 0x00);
		xPara[1] = MW(0x05, 0x00);
		xPara[2] = MW(0x03, 0x00);
		xPara[3] = MW(0x03, 0x00);
		for (i = 0; i < 4; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800200 + i,(uint8*)&xPara[i],sizeof(uint16));
		
		t1.byPwValue[0] = MW(0x08, 0x00);
		t1.byPwValue[1] = MW(0x08, 0x50);
		t1.byPwValue[2] = MW(0x09, 0x00);
		t1.byPwValue[3] = MW(0x10, 0x00);
		t1.byPwValue[4] = MW(0x10, 0x00);
		t1.byPwValue[5] = MW(0x10, 0x00);
		t1.byPwValue[6] = MW(0x10, 0x00);
		t1.byPwValue[7] = MW(0x10, 0x00);
		t1.byPwValue[8] = MW(0x10, 0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800205,(uint8*)&t1,sizeof(TCSG_E0800205));

		xPara[4] = 0x19;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800206,(uint8*)&xPara[4],sizeof(TCSG_E0800206));
		
		xPara[5] = MW(0x30, 0x00);
		xPara[6] = MW(0x22, 0x00);
		xPara[7] = MW(0x10, 0x00);
		xPara[8] = MW(0x10, 0x00);
		xPara[9] = MW(0x01, 0x00);
		xPara[10] = MW(0x01, 0x00);
		for (i = 0; i < 6; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800207 + i,(uint8*)&xPara[i + 5],sizeof(uint16));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
	{//A.18 安全维护参数
		TCSG_E0001300 t0;
		TCSG_E0000E04 t7;
		uint8 j = 0;
		
		memset(t0.LcdPassWord, 0x31, sizeof(TCSG_E0001300));
		
		arrynum = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001300,(uint8*)&t0,sizeof(TCSG_E0001300));
		
		t7.count = 4;
		for (i = 0; i < ((2 - 0) * 2); i++)
			t7.rate[j++] = 2;//平
		for (i = 0; i < ((6 - 2) * 2); i++)
			t7.rate[j++] = 3;//谷
		for (i = 0; i < ((7 - 6) * 2); i++)
			t7.rate[j++] = 2;//平
		for (i = 0; i < ((9 - 7) * 2); i++)
			t7.rate[j++] = 1;//峰
		for (i = 0; i < ((12 - 9) * 2); i++)
			t7.rate[j++] = 2;//平
		for (i = 0; i < ((16 - 12) * 2); i++)
			t7.rate[j++] = 3;//谷
		for (i = 0; i < ((18 - 16) * 2); i++)
			t7.rate[j++] = 2;//平
		for (i = 0; i < ((24 - 18) * 2); i++)
			t7.rate[j++] = 1;//峰
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E04,(uint8*)&t7,sizeof(TCSG_E0000E04));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
	{
		TCSG_E0000900 t0;	//终端组合有功统计标志
		TCSG_E0000160 t1;	//月冻结电量
		TCSG_E1800040 t2;	//需量周期
		
		arrynum = 0;
		t0.byAcPowSFlag = 0x05;
		t0.byReacPowSFlag = 0x41;
		t0.byReac2PowSFlag = 0x14;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000900,(uint8*)&t0,sizeof(TCSG_E0000900));
		
		//月冻结电量
		t1.byDay = 1;
		t1.byHour = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000160,(uint8*)&t1,sizeof(TCSG_E0000160));
		
		//需量滑差时间
		t2.slidtime = 0x01;
		t2.demand_cycle = 0x15;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE1800040,(uint8*)&t2,sizeof(TCSG_E1800040));	
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
	//功能控制参数
	{
		TCSG_E0001200 t0;
		TCSG_E0001201 t1;
		TCSG_E0001202 t2;
		TCSG_E0001203 t3;
		TCSG_E0001205 t5;
		TCSG_E0001206 t6;
		TCSG_E0001207 t7;
		TCSG_E000120A tA;
		
		arrynum = 0;
		//关闭台区户变关系
		t0.bySta = 0;
		t0.byDelay = 2;
		t0.tStartTime.byDay = 0x00;
		t0.tStartTime.byHour = 0x20;
		t0.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001200,(uint8*)&t0,sizeof(TCSG_E0001200));
		//开启相位识别
		t1.bySta = 1;
		t1.byDelay = 1;
		t1.tStartTime.byDay = 0x01;
		t1.tStartTime.byHour = 0x18;
		t1.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001201,(uint8*)&t1,sizeof(TCSG_E0001201));
		//关闭定时搜表
		t2.bySta = 0;
		t2.byDelay = 2;
		t2.tStartTime.byDay = 0x00;
		t2.tStartTime.byHour = 0x20;
		t2.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001202,(uint8*)&t2,sizeof(TCSG_E0001202));	
		t3.bySta = 0;
		t3.byDelay = 2;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001203,(uint8*)&t3,sizeof(TCSG_E0001203));
		//开启电能表停电/上电告警功能
		t5.bySta = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001205,(uint8*)&t5,sizeof(TCSG_E0001205));
		//关闭精准校时功能
		t6.bySta = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001206,(uint8*)&t6,sizeof(TCSG_E0001206));
		//开启模块负荷曲线采集
		t7.bySta = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001207,(uint8*)&t7,sizeof(TCSG_E0001207));
		//开启资产管理
		tA.bySta = 1;
		tA.tStartTime.byDay = 0x01;
		tA.tStartTime.byHour = 0x18;
		tA.tStartTime.byMin = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000120A,(uint8*)&tA,sizeof(TCSG_E000120A));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
	{//B.2 电能质量监测参数
		uint16 xPara[20]={0};
		
		arrynum = 0;
		xPara[0] = MW(0x08,0x00); //0xE0800200
		xPara[1] = MW(0x09,0x00);
		for(i=0; i<2; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080020D+i,(uint8*)&xPara[i],sizeof(uint16));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{//轮显设置
		SetInitDispStatus();
	}
	{//A.14负控参数
		
		TCSG_E0000C40 t0;
		TCSG_E0000C66 t1;
		TCSG_E0000C67 t2;
		TCSG_E0000C68 t3;
		TCSG_E0000E30 t4;
		TCSG_E0000E31 t5;
		TCSG_E0000E32 t6;		
		
		arrynum = 0;
		
		//遥控拉闸时间
		t0.whhmm  = 0;
		//超过设定值跳闸的过负荷持续时间
		t1.byHour = 0;
		t1.byMin  = 0x10;
		t1.bySec  = 0;	
		//超过设定值跳闸的过负荷持续时间
		t2.byHour = 0;
		t2.byMin  = 0x10;
		t2.bySec  = 0;
		//拉闸命令告警延时
		t3 = 0;
		//断线检测允许时间
		t4 = MW(00,0x30);
		//遥控信号允许时间
		t5 = MW(00,0x30);
		//连续无通信保电判定时间
		t6 = MW(00,0x30);
		
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C40,(uint8*)&t0,sizeof(TCSG_E0000C40));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C66,(uint8*)&t1,sizeof(TCSG_E0000C66));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C67,(uint8*)&t2,sizeof(TCSG_E0000C67));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000C68,(uint8*)&t3,sizeof(TCSG_E0000C68));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E30,(uint8*)&t4,sizeof(TCSG_E0000E30));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E31,(uint8*)&t5,sizeof(TCSG_E0000E31));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E32,(uint8*)&t6,sizeof(TCSG_E0000E32));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}
	{
		TCSG_E0800210 t0;
		TCSG_E0800211 t1;
		TCSG_E0800212 t2;
		TCSG_E0800213 t3;
		TCSG_E0800214 t4;	
		TCSG_E0800215 t5;
		TCSG_E0800216 t6;	
		TCSG_E0800217 t7;	
		TCSG_E0800218 t8;	
		arrynum = 0;
		
		t0 = MW(0x09,0x00);
		t1 = MW(0x14,0x00);
		t2 = MW(0x01,0x00);
		t3 = MW(0x00,0x20);
		t4 = 0x10;
		t5 = 0x05;
		t6 = 0x05;
		t7 = 0x05;
		t8 = 0x05;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800210,(uint8 *)&t0,sizeof(TCSG_E0800210));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800211,(uint8 *)&t1,sizeof(TCSG_E0800211));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800212,(uint8 *)&t2,sizeof(TCSG_E0800212));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800213,(uint8 *)&t3,sizeof(TCSG_E0800213));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800214,(uint8 *)&t4,sizeof(TCSG_E0800214));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800215,(uint8 *)&t5,sizeof(TCSG_E0800215));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800216,(uint8 *)&t6,sizeof(TCSG_E0800216));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800217,(uint8 *)&t7,sizeof(TCSG_E0800217));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800218,(uint8 *)&t8,sizeof(TCSG_E0800218));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);		
	}
}

static void _InitSysParas_HaiNan(void)
{
	DBC_WRITEDATA_T dbWrArry[32];
	uint8 i,arrynum = 0;
	uint8 Buffer[256] = {0};
	BOOL bRc = FALSE;

	//4.1 告警屏蔽
	{
		TCSG_E0000150 t0;
		TCSG_E0000151 t1;
		TCSG_E0000152 t2;
		arrynum=0;
		
		memset(t0.byArrZDSBMask,0,sizeof(TCSG_E0000150));
		t0.byArrZDSBMask[0] = 0x3D;
		t0.byArrZDSBMask[1] = 0xF0;
		t0.byArrZDSBMask[2] = 0xFF;
		t0.byArrZDSBMask[3] = 0xFF;
		t0.byArrZDSBMask[4] = 0x83;
		t0.byArrZDSBMask[5] = 0xF9;
		t0.byArrZDSBMask[6] = 0xFF;
		t0.byArrZDSBMask[7] = 0x3B;
		t0.byArrZDSBMask[8] = 0x00;
		t0.byArrZDSBMask[9] = 0x38;
		t0.byArrZDSBMask[10] = 0xA0;
		t0.byArrZDSBMask[11] = 0x00;
		t0.byArrZDSBMask[12] = 0x0A;

		memset(t1.byArrJugeMask, 0, sizeof(TCSG_E0000151));
		t1.byArrJugeMask[0] = 0x3D;
		t1.byArrJugeMask[1] = 0xF0;
		t1.byArrJugeMask[2] = 0xFF;
		t1.byArrJugeMask[3] = 0xFF;
		t1.byArrJugeMask[4] = 0xFF;
		t1.byArrJugeMask[5] = 0xFB;
		t1.byArrJugeMask[6] = 0xFF;
		t1.byArrJugeMask[7] = 0x3B;
		t1.byArrJugeMask[8] = 0x80;
		t1.byArrJugeMask[9] = 0x3B;
		t1.byArrJugeMask[10] = 0xE0;
		t1.byArrJugeMask[11] = 0x80;
		t1.byArrJugeMask[12] = 0x1F;

		memset(t2.byArrRecordMask, 0, sizeof(TCSG_E0000152));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000150,(uint8*)&t0,sizeof(TCSG_E0000150));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000151,(uint8*)&t1,sizeof(TCSG_E0000151));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000152,(uint8*)&t2,sizeof(TCSG_E0000152));	
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	{//4.2心跳周期 && 4.4通信参数 
		TCSG_E000010F *hPara = (TCSG_E000010F *)Buffer;
		if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(0,0xE000010F,Buffer,sizeof(Buffer)))
		{
			if(hPara->heart_cycle != 0x05)
			{
				hPara->heart_cycle = 0x05;
				bRc = TRUE;
			}
			if(hPara->redial_interv != 0x10)
			{
				hPara->redial_interv = 0x10;
				bRc = TRUE;
			}
			if(hPara->redial_num != 0x03)
			{
				hPara->redial_num = 0x03;
				bRc = TRUE;
			}
			if(hPara->isudp != 0)
			{
				hPara->isudp = 0;
				bRc = TRUE;
			}
			if(hPara->compresstype != 0)
			{
				hPara->compresstype = 0;
				bRc = TRUE;
			}
		}
		if (bRc)
		{
			sys_CSGxxParaWrite(0,0xE000010F,Buffer,sizeof(TCSG_E000010F));
		}
	}
	
	//4.5 阈值参数
	{
		TCSG_E000018F t0;
		
		arrynum = 0;
		t0.threshold_upMin = 0x15;
		t0.threshold_upResmin = 0x15;
		t0.threshold_dwnMin = 1;
		t0.threshold_dwnResMin = 1;
		t0.threshold_vErrMin = 0x15;
		t0.threshold_vErrResMin = 0x15;
		t0.threshold_cPolarErrMin = 0x15;
		t0.threshold_cPolarErrResMin = 0x15;
		t0.threshold_timeErrMin = 0x10;
		t0.threshold_flyErr = 0x10;
		t0.threshold_ddStop = MW(0x00, 0x10);
		t0.threshold_ddAlm.szRemainMoney[0] = 0;
		t0.threshold_ddAlm.szRemainMoney[1] = 0x20;
		t0.threshold_ddAlm.szRemainMoney[2] = 0;
		t0.threshold_monflow.szMonFlow[0] = 0x00;
		t0.threshold_monflow.szMonFlow[1] = 0x72;
		t0.threshold_monflow.szMonFlow[2] = 0x30;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000018F,(uint8*)&t0,sizeof(TCSG_E000018F));
		
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	//4.6 电能质量监测参数
	{
		TCSG_E080010F t0;
		TCSG_E0800205 t1;
		uint16 xPara[20]={0};
		arrynum = 0;
		
		if(GetJCType() == 0x34)
		{
			t0.threshold_IUnbalOn = MW(0x50,0x00);
			t0.threshold_IUnbalOff = MW(0x40,0x00);
		}
		else
		{
			t0.threshold_IUnbalOn = MW(0x30,0x00);
			t0.threshold_IUnbalOff = MW(0x25,0x00);
		}
		t0.threshold_VMaxHg    = MW(0x01,0x07);
		t0.threshold_VMinHg    = MW(0x00,0x93);
		t0.threshold_IExLoad   = MW(0x01,0x30);
		t0.threshold_PExLoadOn = MW(0x01,0x20);
		t0.threshold_PExLoadOff= MW(0x00,0x95);
		t0.threshold_I0AlmOn   = MW(0x25,0x00);
		t0.threshold_I0AlmOff  = MW(0x15,0x00);
		t0.threshold_IExLoadOff= MW(0x01,0x00);
		t0.threshold_VUnbalOn  = MW(0x01,0x30);
		t0.threshold_VUnbalOff = MW(0x01,0x30);
		t0.threshold_sysldx.wYC[0] = MW(0x78,0x00);
		t0.threshold_sysldx.wYC[1] = MW(0x85,0x00);
		t0.threshold_sysldx.wYC[2] = MW(0x00,0x50);
		t0.threshold_sysldx.wYC[3] = MW(0x05,0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080010F,(uint8*)&t0,sizeof(TCSG_E080010F));
		
		xPara[0] = MW(0x05,0x00); 
		xPara[1] = MW(0x05,0x00);
		xPara[2] = MW(0x03,0x00); 
		xPara[3] = MW(0x03,0x00);
		for(i=0; i<4; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800200+i,(uint8*)&xPara[i],sizeof(uint16));
		
		memset(&t1,0,sizeof(t1));
		t1.byPwValue[0] = MW(0x08,0x00);
		t1.byPwValue[1] = MW(0x08,0x50);
		t1.byPwValue[2] = MW(0x09,0x00);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800205,(uint8*)&t1,sizeof(TCSG_E0800205));
		
		xPara[4] = 0x19;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800206,(uint8*)&xPara[4],sizeof(TCSG_E0800206));
		
		xPara[5] = MW(0x30,0x00);
		xPara[6] = MW(0x22,0x00);
		xPara[7] = MW(0x05,0x00);
		xPara[8] = MW(0x05,0x00);
		xPara[9] = MW(0x01,0x00);
		xPara[10] = MW(0x01,0x00);
		xPara[11] = MW(0x08,0x00);
		xPara[12] = MW(0x09,0x00);
		for(i=0; i<8; i++)
			arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0800207+i,(uint8*)&xPara[i+5],sizeof(uint16));	
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	//4.7 时钟管理默认参数
	{
		uint8 t0;
		TCSG_E080020F t1;

		//终端心跳是否带时标
		arrynum = 0;
		t0 = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001003,(uint8*)&t0,sizeof(uint8));

		//通道通信时间超时阈值
		t1.dwDelayTime = MDW(0x00,0x00,0x00,0x30);
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE080020F,(uint8*)&t1,sizeof(TCSG_E080020F));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	//4.8 深化应用默认参数
	{
		TCSG_E0001200 t0;
		TCSG_E0001201 t1;
		TCSG_E0001202 t2;
		TCSG_E0001203 t3;
		TCSG_E0001205 t5;
		TCSG_E0001206 t6;
		TCSG_E0001207 t7;
		TCSG_E000120A tA;

		arrynum = 0;

		//台区户变关系
        t0.bySta   = 1;
		t0.byDelay = 4;
		t0.tStartTime.byDay = 0x00;
		t0.tStartTime.byHour= 0x08;
		t0.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001200,(uint8*)&t0,sizeof(TCSG_E0001200));

		//相位识别
		t1.bySta   = 1;
		t1.byDelay = 4;
		t1.tStartTime.byDay = 0x00;
		t1.tStartTime.byHour= 0x08;
		t1.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001201,(uint8*)&t1,sizeof(TCSG_E0001201));

		//定时搜表
		t2.bySta   = 0;
		t2.byDelay = 2;
		t2.tStartTime.byDay = 0x00;
		t2.tStartTime.byHour= 0x20;
		t2.tStartTime.byMin = 0x00;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001202,(uint8*)&t2,sizeof(TCSG_E0001202));

		//手动搜表
		t3.bySta = 0;
		t3.byDelay = 2;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001203,(uint8*)&t3,sizeof(TCSG_E0001203));

		//开启电能表停电/上电告警功能
		t5.bySta = 1; 
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001205,(uint8*)&t5,sizeof(TCSG_E0001205));

		//精准校时
		t6.bySta = 1; 
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001206,(uint8*)&t6,sizeof(TCSG_E0001206));

		//模块负荷曲线
		t7.bySta = 1;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001207,(uint8*)&t7,sizeof(TCSG_E0001207));

		//资产管理
		tA.bySta = 1;
		tA.tStartTime.byDay = 0;
		tA.tStartTime.byHour= 0x18;
		tA.tStartTime.byMin = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE000120A,(uint8*)&tA,sizeof(TCSG_E000120A));
		dataCenter_mult_WriteNormalData(&dbWrArry[0],arrynum,NULL,0);
	}

	//3.8 分时电能计量要求
	{
		uint8 j;
		TCSG_E0001300 t0;
		TCSG_E0000E04 t4;		
		
		j = 0;
		arrynum = 0;
		
		memset(t0.LcdPassWord,0x31,sizeof(TCSG_E0001300));
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0001300,(uint8*)&t0,sizeof(TCSG_E0001300));

		memset(&t4,0,sizeof(TCSG_E0000E04));
		t4.count = 4;
		for (i = 0; i < ((7 - 0) * 2); i++)
			t4.rate[j++] = 3;//谷
		for (i = 0; i < ((10 - 7) * 2); i++)
			t4.rate[j++] = 2;//平
		for (i = 0; i < ((12 - 10) * 2); i++)
			t4.rate[j++] = 1;//峰
		for (i = 0; i < ((16 - 12) * 2); i++)
			t4.rate[j++] = 2;//平
		for (i = 0; i < ((22 - 16) * 2); i++)
			t4.rate[j++] = 1;//峰
		for (i = 0; i < ((23 - 22) * 2); i++)
			t4.rate[j++] = 2;//平
		for (i = 0; i < ((24 - 23) * 2); i++)
			t4.rate[j++] = 3;//谷
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000E04,(uint8*)&t4,sizeof(TCSG_E0000E04));
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}

	//计量参数
	{
		TCSG_E0000900 t0;	
		TCSG_E0000160 t1;
		TCSG_E1800040 t2;
		
		arrynum = 0;

		//终端组合有功统计标志
		t0.byAcPowSFlag = 0x05;
		t0.byReacPowSFlag = 0x41;
		t0.byReac2PowSFlag = 0x14;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000900,(uint8*)&t0,sizeof(TCSG_E0000900));
		
		//月冻结电量
		t1.byDay = 1;
		t1.byHour = 0;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE0000160,(uint8*)&t1,sizeof(TCSG_E0000160));
		
		//需量周期、滑差时间
		t2.slidtime = 0x01;
		t2.demand_cycle = 0x15;
		arrynum += _make_setParam_body(&dbWrArry[arrynum],0,0x04,0xE1800040,(uint8*)&t2,sizeof(TCSG_E1800040));	
		dataCenter_mult_WriteNormalData(&dbWrArry[0], arrynum, NULL, 0);
	}
}

void InitSysParas(uint8 byType)
{
	_initSys_base(byType);
	
	switch(MUSER)
	{
	case MAR_GUANG_ZHOU:
	case MAR_GUANG_DONG:
		_InitSysParas_GuangDong();
		break;
	case MAR_GUI_ZHOU:
		_InitSysParas_GuiZhou();
		break;
	case MAR_HAI_NAN:
		_InitSysParas_HaiNan();
		break;
	case MAR_GUANG_XI:
	default:
		_InitSysParas_standard();
		break;
	case MAR_SHEN_ZHEN:
		_InitSysParas_ShenZhen();
		break;
	case MAR_YUN_NAN:
		_InitSysParas_YunNan();
		break;
	}
}
