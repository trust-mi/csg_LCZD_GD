///////////////////////////////////////////////////////////
//	文 件 名 : moduleInfo.c
//	文件功能 : 系统基础数据
//	作    者 : 张东
//	创建时间 : 2025年07月10日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 模组、连接状态周期维护
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include "Flat_MZH.h"
#include "Sdistributor.h"
#include "Sdnlink.h"
#include "Suplink.h"
#include "usrfunc.h"
#include "module.h"
#include "app_base.h"
#include "Smapmanager.h"
extern void module_status_chg_callback(uint16 type,HPARA hData);
extern void ondeal_deepen_application(uint32 funId,uint32 arg1,HPARA hData);
extern void SystemReset(char *Msg);

static TCsgModuleInfo	gModuleInfo;
static TCsgUpLink		gUpLink;

//功能模组信息
static HPARA hGetModuleIdInfo(uint8 index)
{
	if(index >= MAX_MODULE_NUM)
		return NULL;
	return (HPARA)&gModuleInfo.module[index];
}

static HPARA hGetModuleIdData(uint8 index)
{
	if(index >= MAX_MODULE_NUM)
		return NULL;
	if(index == (MAX_MODULE_NUM-1))
		return (HPARA)&gModuleInfo.batData;
	else
		return (HPARA)&gModuleInfo.data[index];
}

//刷新模组信息
static void _module_freshInfo(uint8 index,HPARA hInfo)
{
	TCsgModule *pFun = (TCsgModule *)hGetModuleIdInfo(index);
	TCsgMInfo *pInfo;
	BOOL bChange=FALSE;

	if(pFun)
	{
		pInfo = (TCsgMInfo *)hInfo;

		if((pFun->flag&BIT1)&&(index != 5))
		{
			if(memcmp(pFun->info.id,pInfo->id,sizeof(pFun->info.id))&&(strlen(pFun->info.id))&&(strlen(pInfo->id)))
			{
				app_Trace("old id %s",pFun->info.id);
				app_Trace("new id %s",pInfo->id);
				bChange = TRUE;
			}
		}
		if((bChange)&&CSGEventIsRec(0x21))
		{
			mpCSGWriteERD15(0x21,(uint8)(index+1),(HPARA)&pFun->info,(HPARA)hInfo);
		}
		memcpy(&pFun->info,hInfo,sizeof(pFun->info));
		pFun->flag |= BIT1;

		if(bChange)
		{
			Trace("model - change-----");
		}
		if((bChange)&&CSGAlmIsCheck(0x62))
		{//生成事件
			MODULE_SLOT_T2 mInfos[5];
			uint8 i;

            memset(mInfos,0,sizeof(MODULE_SLOT_T2)*5);
			for (i=0;i<5;i++)
			{
				pFun = (TCsgModule *)hGetModuleIdInfo(i);

				if(pFun)
				{
					pInfo = &pFun->info;

					memcpy(mInfos[i].szFac,pInfo->factory,min(sizeof(mInfos[i].szFac),sizeof(pInfo->factory)));
					memcpy(mInfos[i].szSoftVer,pInfo->ver,min(sizeof(mInfos[i].szSoftVer),sizeof(pInfo->ver)));
					memcpy(mInfos[i].szSoftVerTime,pInfo->verDate,min(sizeof(mInfos[i].szSoftVerTime),sizeof(pInfo->verDate)));
					memcpy(mInfos[i].szModuleType,pInfo->type,min(sizeof(mInfos[i].szModuleType),sizeof(pInfo->type)));
					memcpy(mInfos[i].szAssetNum,pInfo->id,min(sizeof(mInfos[i].szAssetNum),sizeof(pInfo->id)));
				}
			}
			mpCSGWriteAlmARD30(0,0x62,1,(uint8*)mInfos);
		}
	}
}

//刷新模组数据
void module_freshData(uint8 index,uint8 id,uint8 no,HPARA hData)
{
	HPARA hMData = hGetModuleIdData(index);
	uint8 type = module_getType(index);

	if(NULL == hMData)
		return;
	switch(type)
	{
	case MODULE_TYPE_YX:
		{
			TCsgMData *pData = (TCsgMData *)hMData;

			if(id == 0)
			{//状态
				TCsgYxSta *pInfo = (TCsgYxSta *)hData;
				uint8 change,i;

				pData->yxData.now.valid = pInfo->valid;
				pData->yxData.now.changeCount = pInfo->changeCount;
//				app_Trace("yx change %x %x",pData->yxData.now.change,pInfo->change);
				change = (pData->yxData.now.status ^ pInfo->status);
				pData->yxData.now.status = pInfo->status;

				//change = (pData->yxData.now.change ^ pInfo->change);
				pData->yxData.now.change = pInfo->change;
				if((pData->yxData.valid & (1<<id)) == 0)
				{//初始化
					TTime tTime;

					if(Time2Sec(&pInfo->chTime))
						memcpy(&tTime,&pInfo->chTime,sizeof(TTime));
					else
						GetTime(&tTime);
					for (i=0;i<6;i++)
						memcpy(&pData->yxData.now.chTime[i],&tTime,sizeof(TTime));
				}
				else
				{
					for (i=0;i<6;i++)
					{
						if(pInfo->change)//优先使用设备中的数据
							change = pInfo->change;
						if(change&(1<<i))
							memcpy(&pData->yxData.now.chTime[i],&pInfo->chTime,sizeof(TTime));
					}
				}
			}
			else if(id == 1)
			{//刷新mc
#ifdef FUNC_DATASHARE
				TCsgMcData *pInfo = (TCsgMcData *)hData;
				uint8 func;

				if(no < 6)
				{
					if(yx_funcGet((uint8)(index+1),&func,NULL))
					{
//						app_Trace("func %x id %d",func,no);
						if(func&(1<<no))
						{
							pData->yxData.now.mcData[no].mcCount+=pInfo->mcCount;
							pData->yxData.now.mcData[no].mcSec+=pInfo->mcSec;
							pData->yxData.now.mcData[no].mcInterCount = pInfo->mcInterCount;
							pData->yxData.now.mcData[no].mcInterMsec = pInfo->mcInterMsec;

//							app_Trace("slot %d index %d count %d",index+1,id,pData->yxData.now.mcData[no].mcCount);
						}
					}
				}
#endif
			}
			else if(id == 2)
			{//清楚MC
#ifdef FUNC_DATASHARE
				if(no < 6)
					memset(&pData->yxData.now.mcData[no],0,sizeof(TCsgMcData));
//				app_Trace("slot %d index %d clear",index,no);
#endif
			}
			else
				break;
			pData->yxData.valid |= (1<<id);
		}
		break;
	case MODULE_TYPE_CTRL:
		{
			TCsgMData *pData = (TCsgMData *)hMData;
//			char szTmp[16];

//			snprintf(szTmp,16,"set %08X",hMData);

//			TraceHex("szTmp",hData,sizeof(TMYkSta));
			if(id == 0)
				memcpy(&pData->ykData.get,hData,sizeof(TMYkSta));
			else if(id == 1)
				memcpy(&pData->ykData.set,hData,sizeof(TMYkSta));
			else if(id == 2)
				pData->ykData.hlStatus = *(uint16 *)hData;
			else
				break;
			pData->ykData.valid |= (1<<id);
		}
		break;
	case MODULE_TYPE_MNL:
		{
			TCsgMData *pData = (TCsgMData *)hMData;

			if(id<MAX_MNL_NUM)
				memcpy(&pData->mnlData.info[id],hData,sizeof(TCsgMnlInfo));
			else
				break;
			pData->mnlData.valid |= (1<<id);
		}
		break;
	case MODULE_TYPE_BAT:
		{
			TCapData *pData = (TCapData *)hMData;
			if(id == 0)
				memcpy(&pData->info,hData,sizeof(TCapInfo));
			else if(id == 1)
				memcpy(&pData->now,hData,sizeof(TCapNow));
			else if(id == 2)
				memcpy(&pData->status,hData,sizeof(TCapSta));
			else if (id == 3)
				memcpy(&pData->remain,hData,sizeof(TCapRem));
			else
				break;
			pData->valid |= (1<<id);
		}
		break;
	}
}

BOOL module_getData(uint8 index,uint8 id,HPARA hData)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);
	HPARA hMData = hGetModuleIdData(index);
	uint8 type = module_getType(index);

	if(NULL == hMData)
		return FALSE;
	if(pModule->status == 0)
		return FALSE;
	switch(type)
	{
	case MODULE_TYPE_YX:
		{
			TCsgMData *pData = (TCsgMData *)hMData;

			if((pData->yxData.valid&(1<<id)) == 0)
				return FALSE;
			if(id == 0)
				memcpy(hData,&pData->yxData.now,sizeof(pData->yxData.now));
			else
				return FALSE;
		}
		break;
	case MODULE_TYPE_CTRL:
		{
			TCsgMData *pData = (TCsgMData *)hMData;

			if((pData->ykData.valid&(1<<id)) == 0)
				return FALSE;
			if(id == 0)
				memcpy(hData,&pData->ykData.get,sizeof(TMYkSta));
			else if(id == 1)
				memcpy(hData,&pData->ykData.set,sizeof(TMYkSta));
			else if(id == 2)
				*(uint16 *)hData = pData->ykData.hlStatus;
			else
				return FALSE;
		}
		break;
	case MODULE_TYPE_MNL:
		{
			TCsgMData *pData = (TCsgMData *)hMData;

			if((pData->mnlData.valid&(1<<id)) == 0)
				return FALSE;
			if(id>=MAX_MNL_NUM)
				return FALSE;
			memcpy(hData,&pData->mnlData.info[id],sizeof(TCsgMnlInfo));
		}
		break;
	case MODULE_TYPE_BAT:
		{
			TCapData *pData = (TCapData *)hMData;

			if((pData->valid&(1<<id)) == 0)
				return FALSE;
			if(id == 0)
				memcpy(hData,&pData->info,sizeof(TCapInfo));
			else if(id == 1)
				memcpy(hData,&pData->now,sizeof(TCapNow));
			else if(id == 2)
				memcpy(hData,&pData->status,sizeof(TCapSta));
			else if(id == 3)
				memcpy(hData,&pData->remain,sizeof(TCapRem));
			else
				return FALSE;
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

void module_ctrlSw(BOOL bAdd,uint8 index,uint8 type)
{
	TCsgMData *pData1,*pData2;
	int i,j,k;

	if(index >= MAX_MODULE_NUM)
		return;
//	app_Trace("index %d %s --------------",index,bAdd?"add":"move");
	if(bAdd)
	{
		k = index;
		for(i=index+1;i<MAX_MODULE_NUM;i++)
		{
			if((gModuleInfo.module[i].flag&BIT0) == 0)
				continue;
			for (j=0;j<MAX_CHANNEL_NUM;j++)
			{
				if(gModuleInfo.module[i].channel[j].func == type)
				{
					pData1 = (TCsgMData *)hGetModuleIdData((uint8)k);
					pData2 = (TCsgMData *)hGetModuleIdData((uint8)i);
					
					if((pData2)&&(pData1))
					{
						memcpy(&pData1->ykData.set,&pData2->ykData.set,sizeof(TMYkSta));
						pData1->ykData.valid |= (1<<1);
						memset(&pData2->ykData.set,0,sizeof(TMYkSta));
						app_Trace("----ctrl move %d to %d yk %x led %x",i,k,pData1->ykData.set.yk,pData1->ykData.set.led);
						k = i;
					}
					break;
				}
			}
		}
	}
	else
	{
		k=index;
		for(i=(MAX_MODULE_NUM-1);i >= index;i--)
		{
			if((gModuleInfo.module[i].flag&BIT0) == 0)
				continue;
			for (j=0;j<MAX_CHANNEL_NUM;j++)
			{
				if(gModuleInfo.module[i].channel[j].func == type)
				{
					k = i;
					break;
				}
			}
			if(j != MAX_CHANNEL_NUM)
				break;
		}
//		app_Trace("max fun th %d",k);
		if(k==index)
			return;
		for(i=(k-1);i >= index;i--)
		{
			if((gModuleInfo.module[i].flag&BIT0) == 0)
				continue;
			for (j=0;j<MAX_CHANNEL_NUM;j++)
			{
				if(gModuleInfo.module[i].channel[j].func == type)
				{
					pData1 = (TCsgMData *)hGetModuleIdData((uint8)k);
					pData2 = (TCsgMData *)hGetModuleIdData((uint8)i);
					
					if((pData2)&&(pData1))
					{
						memcpy(&pData1->ykData.set,&pData2->ykData.set,sizeof(TMYkSta));
						pData1->ykData.valid |= (1<<1);
						memset(&pData2->ykData.set,0,sizeof(TMYkSta));
						app_Trace("----ctrl move %d to %d",i,k);
						k = i;
					}
					break;
				}
			}
		}
	}
}

//获取当前改功能模组是第几个
uint8 module_getFunTh(uint8 type,uint8 index)
{
	uint8 i,j,num=0;

	if(index >= MAX_MODULE_NUM)
		return 0xFF;
	for (i=0;i<index;i++)
	{
		if((gModuleInfo.module[i].flag&BIT0) == 0)
			continue;
		for (j=0;j<MAX_CHANNEL_NUM;j++)
		{
			if(gModuleInfo.module[i].channel[j].func == type)
			{
				num++;
				break;
			}
		}
	}
	return num;
}

//刷新模组状态
void _module_freshSta(uint8 index,uint8 status)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);

	if(pModule)
	{
		pModule->status  = status;
		if((pModule->flag&BIT0) == 0)
		{
			pModule->check = pModule->status;
			pModule->flag |= BIT0;
		}
//		pModule->lastTime = GetRSecs();
	}
}

//刷新模组通道信息
static void _module_freshChannelInfo(uint8 index,uint8 channel,HPARA hInfo)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);

	if(channel>=MAX_CHANNEL_NUM)
		return;
	if(pModule)
		memcpy(&pModule->channel[channel],hInfo,sizeof(TCsgMChan));
}

//刷新模组通道数量
static void _module_freshChannelNum(uint8 index,uint8 num)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);

	if(pModule)
		pModule->chanNum = min(num,MAX_CHANNEL_NUM);
}

//刷新模组USB信息
static void _module_freshUsbmod(uint8 index,MAP_USB_MODINFO_T *pInfo)
{
	TCsgMInfo funInfo;
	TCsgMChan channel;
	uint8 j;

	if(NULL == pInfo)
		return;
	memcpy(funInfo.id,pInfo->id,sizeof(funInfo.id));
	memcpy(funInfo.factory,pInfo->verdorid,sizeof(funInfo.factory));
	memcpy(funInfo.chip,pInfo->chipid,sizeof(funInfo.chip));
	StrToArray(pInfo->ver,funInfo.ver,sizeof(funInfo.ver),NULL);
	StrToArray(pInfo->verDate,funInfo.verDate,sizeof(funInfo.verDate),NULL);
	memcpy(funInfo.type,pInfo->typd,sizeof(funInfo.type));
	_module_freshInfo(index,(HPARA)&funInfo);
	_module_freshChannelNum(index,pInfo->modnum);
	for (j=0;j<pInfo->modnum;j++)
	{
		channel.func = pInfo->modinf[j].func;
		snprintf(channel.halName,sizeof(channel.halName),"%s",pInfo->modinf[j].halname);
		_module_freshChannelInfo(index,j,(HPARA)&channel);
	}
	if((pInfo->modnum)&&(channel.func == MODULE_TYPE_CTRL))
	{//刷新控制数据
		module_ctrlSw(TRUE,index,MODULE_TYPE_CTRL);
	}
}

static void _module_init(uint8 index)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);
	TCsgMData *pData = (TCsgMData *)hGetModuleIdData(index);
	uint8 i;

	if(NULL == pModule)
		return;
	for (i=0;i<pModule->chanNum;i++)
	{
		if(pModule->channel[i].func == MODULE_TYPE_CTRL)
		{
			module_ctrlSw(FALSE,index,MODULE_TYPE_CTRL);
			break;
		}
	}
	pModule->chanNum = 0;
	memset(pModule->channel,0,sizeof(pModule->channel));

	if((pData)&&(index != (MAX_MODULE_NUM-1)))
		memset(pData,0,sizeof(TCsgMData));
	if(module_getType(index) == MODULE_TYPE_BAT)
	{
		memset(&gModuleInfo.batData,0,sizeof(TCapData));
		sys_WriteAI(1,0);
	}
}

//初始化进行一次
static void _module_checkInit(uint32 nowRun)
{
	TCsgModule *pModule = NULL;
	uint8 index;

	for (index=0;index<MAX_MODULE_NUM;index++)
	{
		pModule = (TCsgModule *)hGetModuleIdInfo(index);
		if(NULL == pModule)
			continue;
		if(pModule->flag&BIT0)
			continue;
		if((uint32)(nowRun - pModule->lastTime) > 2)
		{
			MAP_SLOTINFO_RESP_T slotInfo;

//			Trace("check fun module %d ",i);
			memset(&slotInfo,0,sizeof(MAP_SLOTINFO_RESP_T));
			if(mapmanager_GetSlotInfo((uint8)(index+1),(uint8 *)&slotInfo,sizeof(MAP_SLOTINFO_RESP_T)))
			{
				if(slotInfo.slotstatus == 0)
					_module_freshUsbmod(index,&slotInfo.usbmod);
				else
					_module_init(index);
				_module_freshSta(index,(uint8)(slotInfo.slotstatus?0:1));
				pModule->flag |= BIT1;
//				Trace("check module %d init finish ...",i);
			}
			pModule->lastTime = nowRun;
		}
	}
}

//查询模组状态
uint8 module_getStatus(uint8 index)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);

	if(pModule)
		return pModule->status;
	return 0;
}

//获取模块类型
uint8 module_getType(uint8 index)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);
	uint8 i;

	if(NULL == pModule)
		return 0xFF;
	for (i=0;i<pModule->chanNum;i++)
	{
		if(pModule->channel[i].func == MODULE_TYPE_FUNCTRL)
			continue;
		if((pModule->chanNum == 4)&&(pModule->channel[i].func == MODULE_TYPE_RS485))
			return pModule->channel[pModule->chanNum-1].func;
		return pModule->channel[i].func;
	}
	return 0xFF;
}

//检查模组是否为需求模组:遥信、遥控、电池、模拟
BOOL module_baseUseType(uint8 type)
{
	if((MODULE_TYPE_YX == type)
		||(MODULE_TYPE_CTRL == type)
		||(MODULE_TYPE_BAT == type)
		||(MODULE_TYPE_MNL == type))
		return TRUE;
	return FALSE;
}

//获取模块hal节点名称
BOOL module_getHalName(uint8 index,uint8 *name)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);
	uint8 i;

#if(MOS_MSVC)
	return FALSE;
#endif

	CHECKPTR(pModule,FALSE);
	//当前base使用的模组都是有2个通道
	if(pModule->chanNum != 2)
		return FALSE;
	for (i=0;i<pModule->chanNum;i++)
	{
		//检查不是控制通道
		if(pModule->channel[i].func == MODULE_TYPE_FUNCTRL)
			continue;
		//是否为base管理模组
		if(!module_baseUseType(pModule->channel[i].func))
			break;
		sprintf((char*)name,"uart_acm%d_%d",index+1,1);
		Trace("hal name is %s(%s)",name,pModule->channel[i].halName);
		return TRUE;
	}
	return FALSE;
}

uint8 module_getFunIndex(uint8 func,uint8 th)
{
	uint8 i,j,num=0;

	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		if((gModuleInfo.module[i].flag&BIT0) == 0)
			continue;
		for (j=0;j<MAX_CHANNEL_NUM;j++)
		{
			if(gModuleInfo.module[i].channel[j].func == func)
			{
				num++;
				break;
			}
		}
		if(num == th)
			return i;
	}
	return 0xFF;
}

BOOL module_getIndexInfo(uint8 index,uint8 id,HPARA hData,uint32 len)
{
	TCsgModule *pModule = (TCsgModule *)hGetModuleIdInfo(index);
	TCsgMInfo *pInfo=NULL;

	if(NULL == pModule)
		return FALSE;
	if(pModule->status == 0)
		return FALSE;
	pInfo = &pModule->info;
	switch(id)
	{
	case 0: //厂商代码
		memcpy(hData,pInfo->factory,min(len,sizeof(pInfo->factory)));
		break;
	case 1: //版本
		memcpy(hData,pInfo->ver,min(len,sizeof(pInfo->ver)));
		break;
	case 2: //版本日期
		memcpy(hData,pInfo->verDate,min(len,sizeof(pInfo->verDate)));
		break;
	case 3: //模块型号
		memcpy(hData,pInfo->type,min(len,sizeof(pInfo->type)));
		break;
	case 4: //芯片型号
		memcpy(hData,pInfo->chip,min(len,sizeof(pInfo->chip)));
		break;
	case 5: //id
		memcpy(hData,pInfo->id,min(len,sizeof(pInfo->id)));
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

//模块事件
static void _module_checkStatus(uint32 nowTime)
{
	TCsgModule *pModule = NULL;
	uint8 i;

	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		pModule = (TCsgModule *)hGetModuleIdInfo(i);

		if(NULL == pModule)
			continue;
		if((pModule->flag&BIT0) == 0)
			continue;
		if((pModule->check != pModule->status)&&((uint32)(nowTime - pModule->lastTime) > 10*60))
		{//功能有要求，但是协议无对应事件
			//模块状态变更
		}
	}
}

//控制模组
void module_setCtrlWith(uint8 index,uint8 model,uint16 with)
{
	TMCtrlData *pData = &gModuleInfo.ctrlData;
	BOOL bChange = FALSE;

	if(index >= MAX_YK_NUM)
		return;
	if(pData->ctrlInfo[index].valid&MODULE_CTRL_VALID)
	{
		if((pData->ctrlInfo[index].with != with)||(pData->ctrlInfo[index].model != model))
			bChange = TRUE;
	}
	else
	{
		pData->ctrlInfo[index].valid |= MODULE_CTRL_VALID;
		bChange = TRUE;
	}
	if(bChange)
	{
		pData->ctrlInfo[index].valid |= MODULE_CTRL_VALID;
		pData->ctrlInfo[index].valid |= MODULE_CTRL_WITH;
		pData->ctrlInfo[index].with = with;
		pData->ctrlInfo[index].model = model;
	}
}

//控制模组数据
void module_setCtrlData(uint8 index,uint8 flag,uint8 model,uint16 with)
{
	TMCtrlData *pData = &gModuleInfo.ctrlData;

	if(index >= MAX_YK_NUM)
		return;
//	Trace("module index %d set flag %d model %d with %d",index,flag,model,with);
	module_setCtrlWith(index,model,with);
	pData->ctrlInfo[index].valid |= MODULE_CTRL_CTRL;
	pData->ctrlInfo[index].flag = flag;
}

BOOL module_getCtrlOut(uint8 index,uint8 *flag)
{
	TMCtrlData *pData = &gModuleInfo.ctrlData;

	if(index >= MAX_YK_NUM)
		return FALSE;
	if(NULL == flag)
		return FALSE;
	if(pData->ctrlInfo[index].valid&MODULE_CTRL_CTRL)
	{
		*flag  = pData->ctrlInfo[index].flag;
		//数据取完，当前状态置无效
		pData->ctrlInfo[index].valid &= ~MODULE_CTRL_CTRL;
		return TRUE;
	}
	return FALSE;
}

BOOL module_checkCtrlWith(uint8 index,uint8 num)
{
	TMCtrlData *pData = &gModuleInfo.ctrlData;
	uint8 i;

	for (i=index;i<min(MAX_YK_NUM,index+num);i++)
	{
		if(pData->ctrlInfo[i].valid&MODULE_CTRL_WITH)
			return TRUE;
	}
	return FALSE;
}

BOOL module_getCtrlWith(uint8 index,uint8 *model,uint16 *with)
{
	TMCtrlData *pData = &gModuleInfo.ctrlData;

	if(index >= MAX_YK_NUM)
		return FALSE;
	if(pData->ctrlInfo[index].valid&MODULE_CTRL_VALID)
	{
		if(model)
			*model = pData->ctrlInfo[index].model;
		if(with)
			*with = pData->ctrlInfo[index].with;
		//数据取完，当前状态置无效
		pData->ctrlInfo[index].valid &= ~MODULE_CTRL_WITH;
		return TRUE;
	}
	return FALSE;
}

//电池模组状态维护
void module_setBatCtrl(uint8 index,uint8 type,uint8 flag)
{
	TCapData *pData = (TCapData *)hGetModuleIdData(index);

	if(index != (MAX_MODULE_NUM-1))
		return;
	if(type >= MODULE_BAT_MAX)
		return;
	pData->ctrl[type].type = type;
	pData->ctrl[type].flag = flag;
	pData->ctrl[type].valid = 1;
	app_Trace("set bat type %d flag %d",type,flag);
}

BOOL module_getBatCtrl(uint8 index,uint8 *type,uint8 *flag)
{
	TCapData *pData = (TCapData *)hGetModuleIdData(index);
	uint8 i;

	if(index != (MAX_MODULE_NUM-1))
		return FALSE;
	if(NULL == pData)
		return FALSE;
	if((NULL == flag)||(NULL == type))
		return FALSE;
	for (i=0;i<MODULE_BAT_MAX;i++)
	{
		pData->ctrlStep %= MODULE_BAT_MAX;
		if(pData->ctrl[pData->ctrlStep].valid)
		{
			*type = pData->ctrl[pData->ctrlStep].type;
			*flag = pData->ctrl[pData->ctrlStep].flag;
			pData->ctrl[pData->ctrlStep].valid = 0;
			pData->ctrlStep++;
			return TRUE;
		}
		pData->ctrlStep++;
	}
	return FALSE;
}

//获取模组有效状态，可用于判断当前遥信个数
uint32 module_yxChange(void)
{
	TCsgModule *pModule = NULL;
	TCsgMData *pData = NULL;
	uint32 change = 0;
	uint8 i,j,k,num=0,tmp;

	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		pModule = (TCsgModule *)hGetModuleIdInfo(i);
		pData = (TCsgMData *)hGetModuleIdData(i);

		if(NULL == pModule)
			continue;
		if((pModule->flag&BIT0) == 0)
			continue;
		for (j=0;j<pModule->chanNum;j++)
		{
			tmp = 0;
			if(pModule->channel[j].func == MODULE_TYPE_YX)
			{
//				app_Trace("module %d change %02X",i,pData->yxData.bw.change);
				for(k=0;k<6;k++)
				{
					if(pData->yxData.bw.valid&(1<<k))
						tmp++;
					if(pData->yxData.bw.change&(1<<k))
					{
						change |= (1<<(num*6+k));
						pData->yxData.bw.change &= ~(1<<k);
					}
				}
				//无效不计算
				if(tmp)
					num++;
				break;
			}
		}
	}
	return change;
}

//获取模组状态数据 true为当前遥信状态  false为防抖之后状态
uint32 module_yxData(BOOL bNow,uint32 *data)
{
	TCsgModule *pModule = NULL;
	TCsgMData *pData = NULL;
	uint32 valid = 0,value=0;
	uint8 i,j,k,num=0,tmp;

	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		pModule = (TCsgModule *)hGetModuleIdInfo(i);
		pData = (TCsgMData *)hGetModuleIdData(i);

		if(NULL == pModule)
			continue;
		if((pModule->flag&BIT0) == 0)
			continue;
		for (j=0;j<pModule->chanNum;j++)
		{
			tmp = 0;
			if(pModule->channel[j].func == MODULE_TYPE_YX)
			{
				for(k=0;k<6;k++)
				{
					if(bNow)
					{
						if(pData->yxData.now.valid & (1<<k))
						{
							valid |= (1<<(num*6+k));
							tmp++;
						}
						if(pData->yxData.now.status & (1<<k))
							value |= (1<<(num*6+k));
					}
					else
					{
						if(pData->yxData.bw.valid&(1<<k))
						{
							valid |= (1<<(num*6+k));
							tmp++;
						}
						if(pData->yxData.bw.shakeSta &(1<<k))
							value |= (1<<(num*6+k));
					}
				}
				//从模式类型被识别到遥信有效这段时间不计算在内
				if(tmp)
					num++;
				break;
			}
		}
	}
	*data  = value;
	return valid;
}

#ifdef FUNC_DATASHARE
BOOL module_yxPdData(uint8 index,TCsgYxBw *pInfo)
{
	TCsgModule *pModule = NULL;
	TCsgMData *pData = NULL;

	pModule = (TCsgModule *)hGetModuleIdInfo(index);
	pData = (TCsgMData *)hGetModuleIdData(index);

	if(NULL == pModule)
		return FALSE;
	if((pModule->flag&BIT0) == 0)
		return FALSE;
	memcpy(pInfo,&pData->yxData.pd,sizeof(TCsgYxBw));
	return TRUE;
}

BOOL module_yxMcData(uint8 index,uint8 no,uint32 *mcCount)
{
	TCsgModule *pModule = NULL;
	TCsgMData *pData = NULL;

	pModule = (TCsgModule *)hGetModuleIdInfo(index);
	pData = (TCsgMData *)hGetModuleIdData(index);

	if(NULL == pModule)
		return FALSE;
	if((pModule->flag&BIT0) == 0)
		return FALSE;
	if(no >= 6)
		return FALSE;
	if(mcCount)
		*mcCount = pData->yxData.now.mcData[no].mcCount;
	return TRUE;
}

uint8 module_yxPdChange(void)
{
	TCsgModule *pModule = NULL;
	TCsgMData *pData = NULL;
	uint8 i,j,k,num=0;

	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		pModule = (TCsgModule *)hGetModuleIdInfo(i);
		pData = (TCsgMData *)hGetModuleIdData(i);

		if(NULL == pModule)
			continue;
		if((pModule->flag&BIT0) == 0)
			continue;
		for (j=0;j<pModule->chanNum;j++)
		{
			if(pModule->channel[j].func == MODULE_TYPE_YX)
			{
				for(k=0;k<6;k++)
				{
					if((pData->yxData.pd.valid&(1<<k))&&(pData->yxData.pd.change&(1<<k)))
						num++;
				}
				break;
			}
		}
	}
	return num;
}

void module_ycClearChange(uint8 index)
{
	TCsgModule *pModule = hGetModuleIdInfo(index);
	TCsgMData *pData = hGetModuleIdData(index);
	uint8 j;

	if(NULL == pModule)
		return;
	if((pModule->flag&BIT0) == 0)
		return;
	for (j=0;j<pModule->chanNum;j++)
	{
		if(pModule->channel[j].func == MODULE_TYPE_YX)
		{
			pData->yxData.pd.change = 0;
			break;
		}
	}
}
#endif

//遥信状态检查
static void _cycle_module_yx(void)
{
	TCsgModule *pModule = NULL;
	TCsgMData *pData = NULL;
	uint32 nowTime = GetMSecs();
	uint8 i,j,k;
	uint8 flag;

	for (i=0;i<MAX_MODULE_NUM;i++)
	{
		pModule = (TCsgModule *)hGetModuleIdInfo(i);
		pData = (TCsgMData *)hGetModuleIdData(i);

		if(NULL == pModule)
			continue;
		if((pModule->flag&BIT0) == 0)
			continue;
		for (j=0;j<pModule->chanNum;j++)
		{
			if(pModule->channel[j].func == MODULE_TYPE_YX)
			{
				for(k=0;k<6;k++)
				{//最多6路遥信
					flag = (1<<k);
					if(pData->yxData.now.valid&flag)
					{//遥信有效
						if(pData->yxData.bw.valid&flag)
						{//上次变位状态有效
							if((pData->yxData.now.status&flag) != (pData->yxData.bw.shakeSta&flag))
							{//状态发生变化
								if((uint32)(nowTime - pData->yxData.bw.lastTime[k]) > YX_SHAKE_TIME)
								{//防抖时间到
									pData->yxData.bw.lastTime[k] = nowTime;
									if(pData->yxData.now.status&flag)
										pData->yxData.bw.shakeSta |= flag;
									else
										pData->yxData.bw.shakeSta &= ~flag;
									pData->yxData.bw.change |= flag;
//									app_Trace("-----module %d change %02X",i,pData->yxData.bw.change);
								}
							}
							else
								pData->yxData.bw.lastTime[k] = nowTime;
						}
						else
						{//上次无效，刷新本次状态
							pData->yxData.bw.valid |= flag;
							pData->yxData.bw.lastTime[k] = nowTime;
							pData->yxData.bw.change &= ~flag;
							if(pData->yxData.now.status & flag)
								pData->yxData.bw.shakeSta |= flag;
							else
								pData->yxData.bw.shakeSta &= ~flag;
						}
#ifdef FUNC_DATASHARE
						if(pData->yxData.pd.valid&flag)
						{//上次变位状态有效
							if((pData->yxData.now.status&flag) != (pData->yxData.pd.shakeSta&flag))
							{//状态发生变化
								if((uint32)(nowTime-pData->yxData.pd.lastTime[k]) > PD_SHAKE_TIME)
								{//防抖时间到
									pData->yxData.pd.lastTime[k] = nowTime;
									if(pData->yxData.now.status&flag)
										pData->yxData.pd.shakeSta |= flag;
									else
										pData->yxData.pd.shakeSta &= ~flag;
									pData->yxData.pd.change |= flag;
//									app_Trace("slot %d index %d change ",i,k);
									GetTime(&pData->yxData.pd.tTime[k]);
								}
							}
							else
							{
								pData->yxData.pd.lastTime[k] = nowTime;
							}
						}
						else
						{//上次无效，刷新本次状态
							pData->yxData.pd.valid |= flag;
							pData->yxData.pd.lastTime[k] = nowTime;
							pData->yxData.pd.change &= ~flag;
							if(pData->yxData.now.status & flag)
								pData->yxData.pd.shakeSta |= flag;
							else
								pData->yxData.pd.shakeSta &= ~flag;
							memcpy(&pData->yxData.pd.tTime[k],&pData->yxData.now.chTime[k],sizeof(TTime));
						}
#endif
					}
					else
					{
						pData->yxData.bw.valid &= ~flag;
#ifdef FUNC_DATASHARE
						pData->yxData.pd.valid &= ~flag;
#endif
					}
				}
				break;
			}
		}
	}
}

//模组链接通道
static HPARA hGetLink(uint8 id)
{
	if(id>=MAX_LINK_NUM)
		return NULL;
	return (HPARA)&gUpLink.link[id];
}

//设置默认上行通道
static void _default_linkId(uint32 channel)
{
	TCsgLink *pLink;
	uint8 i;

	for (i=0;i<MAX_LINK_NUM;i++)
	{
		pLink = hGetLink(i);
		if(NULL == pLink)
			continue;
		if((pLink->flag&BIT0) == 0)
		{
			pLink->channel = channel;
			pLink->flag |= BIT0;
			pLink->lastDetailTime = 0;
			pLink->status = e_dist_chl_null;
//			app_Trace("link register %X",channel);
			return;
		}
	}
}

//获取指定通道的链接信息
static HPARA hGetLinkChannel(uint32 channel)
{
	TCsgLink *pLink;
	uint8 i;

	for (i=0;i<MAX_LINK_NUM;i++)
	{
		pLink = hGetLink(i);
		if(NULL == pLink)
			continue;
		if((pLink->flag&BIT0)&&(pLink->channel == channel))
			return (HPARA)pLink;
	}
	return NULL;
}

//连接初始化
static void _check_link_init(uint32 nowTime)
{
	static uint32 lastTime=0;
	DIST_GETSTATE_RESP_T resp;
	uint8 i;

	if((gUpLink.flag&BIT0) == 0)
	{
		if((uint32)(nowTime - lastTime) >= 2)
		{//2秒刷一次
			if(distrib_GetState((uint8 *)&resp,sizeof(DIST_GETSTATE_RESP_T)))
			{
				for(i=0;i<resp.portnum;i++)
				{
					TCsgLink *pLink = (TCsgLink *)hGetLinkChannel(resp.infolist[i].portid);

//					app_Trace("link id %X ....",resp.infolist[i].portid);
					if(NULL == pLink)
						continue;
					pLink->encrypt = resp.infolist[i].encrypt;
					pLink->status = resp.infolist[i].state;
					pLink->flag |= BIT1;
//					Trace("%d link %X status %x....",i,resp.infolist[i].portid,resp.infolist[i].state);
				}
				gUpLink.flag|=BIT0;
//				Trace("link init finish ....");
			}
		}
	}
}

static void _cycle_module_data(uint32 nowTime)
{
	//模块遥信数据
	_cycle_module_yx();
}

static void _fresh_net_traffic(uint8 num,UPL_TRAFFIC_T *traffic)
{
	TCsgLink *pLink;
	uint32 channel;
	uint8 i;

	for (i=0;i<num;i++,traffic++)
	{
		if(traffic->channel == MW('N',1))
			channel = MDW2(PORT_SERIAL,MW(0,11));
		else if(traffic->channel == MW('N',2))
			channel = MDW2(PORT_SERIAL,MW(0,12));
		else
			continue;
		pLink = hGetLinkChannel(channel);
		if(NULL == pLink)
			continue;
		pLink->traffic.nowDay = traffic->nowDayFlow;
		pLink->traffic.nowMon = traffic->nowMonFlow;
		pLink->traffic.lastDay = traffic->LastDayFlow;
		pLink->traffic.lastMon = traffic->LastMonFlow;

#if 0 //暂时实验自身统计
		if(pLink->type == e_dist_type_wireless)
		{
			traCfg = sys_CSGGetMonFlow();
			traCfg *= 1000;
			if((pLink->traffic.nowMon >= traCfg)
				&&traCfg)
			{
				if((p->byAlmStatus & BIT0) == 0)
				{
					p->byAlmStatus |= BIT0;
					mpCSGWriteAlmARD10(0,0x3A,pLink->traffic.nowMon);
				}
			}
			else
				p->byAlmStatus &= ~BIT0;
		}
#endif
	}
}

static void _cycle_link_data(uint32 nowTime)
{
	DIST_STATEDETAILS_RESP_T cDetail;
	TCsgLink *pLink;
	uint8 i;

	for (i=0;i<MAX_LINK_NUM;i++)
	{
		pLink = hGetLink(i);
		if(NULL == pLink)
			continue;
//		app_Trace("link %d flag %x",i,pLink->flag);
		if((pLink->flag&BIT1)==0)
			continue;
		if((uint32)(nowTime-pLink->lastDetailTime) > 60)//60秒检查一次
		{//查询信号强度等信息
			memset(&cDetail,0,sizeof(DIST_STATEDETAILS_RESP_T));

			if(distrib_GetStateDetails(pLink->channel,(uint8 *)&cDetail,sizeof(DIST_STATEDETAILS_RESP_T)))
			{
				pLink->type = cDetail.sock_type;
				pLink->status = cDetail.state;//当前通道状态
				pLink->encrypt = cDetail.encrypt;
				pLink->mode = cDetail.workmode;
				if(pLink->type == e_dist_type_wireless)
				{
					pLink->info.ispInfo = cDetail.wireless_isp;
					pLink->info.generation = cDetail.wireless_generation;
					pLink->info.intensity = cDetail.wireless_signal;

					pLink->info.simCard = cDetail.wireless_simcard;
					pLink->info.ip = cDetail.sock_ip;

					memcpy(pLink->info.imsi,cDetail.wireless_imsi,sizeof(pLink->info.imsi));

//					app_Trace("sim now %s old %s",pLink->info.iccid,cDetail.wireless_iccid);
					if((strlen(pLink->info.iccid))
						&&(strlen(pLink->info.iccid) == strlen(cDetail.wireless_iccid))
						&&(strcmp(pLink->info.iccid,cDetail.wireless_iccid)))
					{//sim卡更换
						mpCSGWriteAlmARD27(0,0x57,cDetail.wireless_imei,sizeof(cDetail.wireless_imei),cDetail.wireless_iccid,sizeof(cDetail.wireless_iccid),1);
					}
					if(strlen(cDetail.wireless_iccid) == 20)//数据有效时进行覆盖
						memcpy(pLink->info.iccid,cDetail.wireless_iccid,sizeof(pLink->info.iccid));
					memcpy(pLink->info.imei,cDetail.wireless_imei,sizeof(pLink->info.imei));
					memcpy(pLink->info.phone,cDetail.wireless_phone,sizeof(pLink->info.phone));
					memcpy(pLink->info.ver,cDetail.wireless_moduleVer,sizeof(pLink->info.ver));
				}
				else if(e_dist_type_wired == pLink->type)
				{
					pLink->info.simCard = cDetail.wired_cable;
				}
				else
					pLink->info.simCard  = e_dist_cable_inserted;
			}
			pLink->lastDetailTime = nowTime;
		}
	}
	if((uint32)(nowTime - gUpLink.lastFlowlTime) > 60)
	{
		UPL_TRAFFIC_T traffic[2];
		uint16 channel[2];

		channel[0] = MW('N',1);
		channel[1] = MW('N',2);
		if(clluplink_getTraffic(2,channel,(uint8 *)&traffic,(uint16)sizeof(traffic)))
			_fresh_net_traffic(2,traffic);
		gUpLink.lastFlowlTime = nowTime;
	}
}

BOOL link_getData(uint32 channel,uint8 id,HPARA hData,uint32 len)
{
	TCsgLink *pLink = hGetLinkChannel(channel);

	if(NULL == pLink)
		return FALSE;
	switch(id)
	{
	case 0:	//通道状态
		*(uint8 *)hData = pLink->status;
		return TRUE;
	case 1: //网络模式
		if(pLink->type == e_dist_type_wireless)
			*(uint8 *)hData = pLink->info.generation;
		else
			*(uint8 *)hData = e_dist_net_nul;
		return TRUE;
	case 2: //信号强度
		if(pLink->type == e_dist_type_wireless)
			*(uint8 *)hData = pLink->info.intensity;
		else
			*(uint8 *)hData = 0;
		return TRUE;
	case 3: //ip地址
		if(pLink->type == e_dist_type_wireless)
			*(uint32 *)hData = pLink->info.ip;
		else
			*(uint32 *)hData = 0;
		return TRUE;
	case 4: //运营商
		if(pLink->type == e_dist_type_wireless)
			*(uint8 *)hData = pLink->info.ispInfo;
		else
			*(uint8 *)hData = 0;
		return TRUE;
	case 5: //IMSI
		if(pLink->type == e_dist_type_wireless)
			memcpy(hData,pLink->info.imsi,min(len,sizeof(pLink->info.imsi)));
		return TRUE;
	case 6: //iccid
		if(pLink->type == e_dist_type_wireless)
			memcpy(hData,pLink->info.iccid,min(len,sizeof(pLink->info.iccid)));
		return TRUE;
	case 7: //imei
		if(pLink->type == e_dist_type_wireless)
			memcpy(hData,pLink->info.imei,min(len,sizeof(pLink->info.imei)));
		return TRUE;
	case 8: //phone
		if(pLink->type == e_dist_type_wireless)
			memcpy(hData,pLink->info.phone,min(len,sizeof(pLink->info.phone)));
		return TRUE;
	case 9:
		*(uint32 *)hData = pLink->lastCommTime;
		return TRUE;
	}
	return FALSE;
}

void link_setData(uint32 channel,uint8 id,HPARA hData,uint32 len)
{
	TCsgLink *pLink = hGetLinkChannel(channel);

	if(NULL == pLink)
		return ;
	switch(id)
	{
	case 9:
		pLink->lastCommTime = *(uint32 *)hData;
		break;
	}
}

//获取流量
BOOL link_getTraffic(uint32 channel,uint8 id,HPARA hData,uint32 len)
{
	TCsgLink *pLink = hGetLinkChannel(channel);

	if(NULL == pLink)
		return FALSE;
	switch(id)
	{
	case 0:	*(uint32 *)hData = pLink->traffic.nowDay;break;
	case 1:	*(uint32 *)hData = pLink->traffic.lastDay;break;
	case 2:	*(uint32 *)hData = pLink->traffic.nowMon;break;
	case 3:	*(uint32 *)hData = pLink->traffic.lastMon;break;
	default: return FALSE;
	}
	return TRUE;
}

static void _dnlink_fun_callback(uint32 funId,uint32 arg1,HPARA hData)
{
	ondeal_deepen_application(funId,arg1,hData);
}

static void _dist_fun_callback(uint32 funId,HPARA hData)
{
	uint8 i;

	if(funId == DIST_FID_RPT_STACHG)
	{//端口主动上报
		DIST_GETSTATE_RESP_T *pResp = (DIST_GETSTATE_RESP_T*)hData;

		for(i=0; i<pResp->portnum; i++)
		{
			TCsgLink *pLink = hGetLinkChannel(pResp->infolist[i].portid);

			if(NULL == pLink)
				continue;
			pLink->status = pResp->infolist[i].state;
			pLink->mode = pResp->infolist[i].mode;
			pLink->flag |= BIT1;
//			Trace("channel %08X statue %d mode %d",pLink->channel,pLink->status,pLink->mode);
		}
	}
}

static void _map_func_callback(uint16 funId,HPARA hData)
{
//	Trace("--------------_map_func_callback--------------");
	if(funId == MAPM_FID_RPT_LINKCHG)
	{
		MAP_LINKCHG_RESP_T *p = (MAP_LINKCHG_RESP_T*)hData;

//		Trace("map %d status %d",p->modindex,p->linkstat);
		if(p->linkstat == 0)//接入
			_module_freshUsbmod((uint8)(p->modindex-1),&p->usbmod);
		else
			_module_init((uint8)(p->modindex-1));
		_module_freshSta((uint8)(p->modindex-1),(uint8)(p->linkstat?0:1));
	}
}


static void _onLine_deamo(uint32 nowTime)
{
	static uint32 lastTime=0;
	TCsgLink *pLink;
	uint8 i,flag = 0;

	if(lastTime == 0)
		lastTime = nowTime;
	//1分钟进一次
	if((uint32)(nowTime - lastTime) < 60)
		return;
	lastTime = nowTime;
	for (i=0;i<MAX_LINK_NUM;i++)
	{
		pLink = hGetLink(i);
		if(NULL == pLink)
			continue;
		if(pLink->flag&BIT0)
		{
			if(PORT_N02_NO == LLBYTE(pLink->channel))
			{//只有sim插入再判断
				if(pLink->info.simCard != e_dist_cable_inserted)
					return;
			}
		}
	}

	for (i=0;i<MAX_LINK_NUM;i++)
	{
		pLink = hGetLink(i);
		if(NULL == pLink)
			continue;
		if(pLink->flag&BIT0)
		{
			if(pLink->lastInfo.lastTime == pLink->lastCommTime)
			{
				pLink->lastInfo.count++;
			}
			else
			{
				pLink->lastInfo.lastTime = pLink->lastCommTime;
				pLink->lastInfo.count = 0;
			}
			if(pLink->lastInfo.count > (8*60))//8小时
				flag |= (1<<i);
		}
	}
	if(flag == 0x07)
	{
		SystemReset("offLine");
	}
}

//模组定时器
static void _model_onTimeOut(void)
{
	uint32 nowTime=GetRSecs();
	//模组初始化
	_module_checkInit(nowTime);
	//模块周期数据查询
	_cycle_module_data(nowTime);
	//通道状态
	_check_link_init(nowTime);
	//通道数据检查
	_cycle_link_data(nowTime);
	//模组状态检查
	_module_checkStatus(nowTime);
	//
	_onLine_deamo(nowTime);
}

void localModule_getAsset(uint8 id,HPARA hData,uint8 len)
{
	uint32 city,addr,flag=0;
	uint8 temAddr[6];
	uint8 buf[512]={0};

	sys_TerminalAddrRead(&city,&addr);
	temAddr[5] = LLBYTE(addr);
	temAddr[4] = LHBYTE(addr);
	temAddr[3] = HLBYTE(addr);
	temAddr[2] = LLBYTE(city);
	temAddr[1] = LHBYTE(city);
	temAddr[0] = HLBYTE(city);
	flag |= (1<<id);
	if(clldnlink_GetAsset(temAddr,flag,buf,sizeof(buf)))
	{
		DNC_GETASSET_RESP_T *presp =(DNC_GETASSET_RESP_T*)buf;

		switch(id)
		{
		case 0x00: *(uint16 *)hData = presp->factory;break;
		case 0x01: *(uint16 *)hData = presp->module_soft_ver;break;
		case 0x02: *(uint8 *)hData = presp->bootversion;break;
		case 0x05: *(uint16 *)hData = presp->chipfactory;break;
		case 0x06: *(uint32 *)hData = presp->module_fireware_time;break;
		case 0x08: break;
		case 0x09: *(uint32 *)hData = presp->module_hard_time;break;
		case 0x0A: *(uint16 *)hData = presp->module_hard_ver;break;
		case 0x0B: *(uint16 *)hData = presp->chip_soft_ver;break;
		case 0x0C: *(uint32 *)hData = presp->chip_soft_time;break;
		case 0x0D: *(uint16 *)hData = presp->chip_hard_ver;break;
		case 0x0E: *(uint32 *)hData = presp->chip_hard_time;break;
		case 0x0F: *(uint16 *)hData = presp->app_ver;break;
		case 0x10: memcpy(hData,presp->asset_no,min(len,strlen(presp->asset_no)));break;
		}
	}
}

static void _OnTimeOut(uint32 dwTimerID)
{
	_model_onTimeOut();
}

static BOOL _Init(HPARA hArg)
{
	mapmanager_Register_callbackfun((FV_WH)_map_func_callback);
	distributor_register_callbackfun((FB_DH)_dist_fun_callback);
	clldnlink_register_callbackfun((FV_DDH)_dnlink_fun_callback);
	memset(&gModuleInfo,0,sizeof(gModuleInfo));
	memset(&gUpLink,0,sizeof(gUpLink));
	//todo 后面移到创建任务处
	_default_linkId(MDW2(PORT_SERIAL,MW(0,PORT_RS3_NO)));
	_default_linkId(MDW2(PORT_SERIAL,MW(0,PORT_N01_NO)));
	_default_linkId(MDW2(PORT_SERIAL,MW(0,PORT_N02_NO)));
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_OnTimeOut);
	os_SetTimer(111,1000);
	return TRUE;
}

void TK_MODSTA(HPARA hArg)
{
    StdTaskEntry(_Init,0, 0);
}
