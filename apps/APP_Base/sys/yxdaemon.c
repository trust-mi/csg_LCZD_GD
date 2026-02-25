 ///////////////////////////////////////////////////////////////
//	文 件 名 : yxdaemon.c
//	文件功能 :
//	作    者 :
//	创建时间 : 2014年9月26日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "module.h"
#include "app_log.h"
#include "usrmqtt.h"
#include "mapi/MServer.h"

#define YX_DOOR_DEV	 "/dev/pulse"
#define IOCTL_CMD_GET_RAW 	( _IOR('P', 0x30, uint32_t) )
static int gYxnfd = -1;
static uint32 dwTimer_50=50;

extern void csgWriteAlm(uint16 wMPNo,TCsgAlm *pAlm);

#ifdef FUNC_DATASHARE
static void _check_app_onLine(void)
{
	static uint8 status = 0;
	THead head;
	
	if(status == 0)
	{
		if(mqtt_isConnect())
		{
			memset(&head,0,sizeof(THead));
			head.base.funCode = FC_REP_ONLINE;
			push_base_message(&head,0,NULL,BASE_ERR_SUCCESS);
			status = 1;
		}
	}
} 

void yx_pd_getStatus(TYxShark *pInfo)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	
	memcpy(pInfo,&pCfg->yxInfo.pdInfo,sizeof(TYxShark));
}

void yx_funcSet(uint8 index,uint8 func)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	
	if (index > 5)
		return;
	if(pCfg->yxInfo.yxFunc[index].valid == 0)
		pCfg->yxInfo.yxFunc[index].change = 1;
	else if(pCfg->yxInfo.yxFunc[index].nowFunc != func)
		pCfg->yxInfo.yxFunc[index].change = 1;
	pCfg->yxInfo.yxFunc[index].oldFunc = pCfg->yxInfo.yxFunc[index].nowFunc;
	pCfg->yxInfo.yxFunc[index].nowFunc = func;
	pCfg->yxInfo.yxFunc[index].valid = 1;
}

BOOL yx_funcChange(uint8 index)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	
	if (index > 5)
		return FALSE;
	if(pCfg->yxInfo.yxFunc[index].valid == 0)
		return FALSE;
	if(pCfg->yxInfo.yxFunc[index].change == 1)
	{
		pCfg->yxInfo.yxFunc[index].change = 0;
		return TRUE;
	}
	return FALSE;
}

BOOL yx_funcGet(uint8 index,uint8 *nowFunc,uint8 *oldFunc)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	
	if (index > 5)
		return FALSE;
	if(pCfg->yxInfo.yxFunc[index].valid)
	{
		if(nowFunc)
			*nowFunc = pCfg->yxInfo.yxFunc[index].nowFunc;
		if(oldFunc)
			*oldFunc = pCfg->yxInfo.yxFunc[index].oldFunc;
		return TRUE;
	}
	return FALSE;
}

void yx_mcReset(uint8 id)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	
	if (id > MAX_YX_INPUT)
		return ;
	pCfg->yxInfo.pdInfo.mcCount[id] = 0;
	return ;
}
#endif

void yx_dataInit(void)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	uint8 i;
	
	//本体状态
	pCfg->yxInfo.yxValid = 0;
	pCfg->yxInfo.yxStatus = 0;

	//初始化计量遥信状态
//	memset(pCfg->yxInfo.jlInfo.yxLastTime,0,sizeof(pCfg->yxInfo.jlInfo.yxLastTime));
	pCfg->yxInfo.jlInfo.yxChangeFlag = 0;
//	pCfg->yxInfo.jlInfo.yxShakeValid &= BIT0;
//	pCfg->yxInfo.jlInfo.yxshakeSta &= BIT0;	
	for (i=0;i<MAX_YX_INPUT;i++)
	{
		if(Time2Sec(&pCfg->yxInfo.jlInfo.tTime[i]) == 0)
			GetTime(&pCfg->yxInfo.jlInfo.tTime[i]);
		pCfg->yxInfo.jlInfo.yxLastTime[i] = GetMSecs();
#ifdef FUNC_DATASHARE
		if(Time2Sec(&pCfg->yxInfo.pdInfo.tTime[i]) == 0)
			GetTime(&pCfg->yxInfo.pdInfo.tTime[i]);
		pCfg->yxInfo.pdInfo.yxLastTime[i] = GetMSecs();
#endif
	}

	//整体状态
	pCfg->yxInfo.sysYxValid = 0;
	pCfg->yxInfo.sysShakeSta &= BIT0;//门节点遥信状态启动初始为合	
}

//本体遥信状态初始化
void yx_fdInit(void)
{
	if(gYxnfd > 0)
	{
		close(gYxnfd);
		gYxnfd = -1;
	}
	gYxnfd = open(YX_DOOR_DEV, O_RDWR);
	if(gYxnfd < 0)
	{
#if MOS_LINUX
		Trace("yx node open fail");
#endif
		return;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sysYxRead
//	函数功能 : 读取终端本体两路遥信+门节点状态
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月24日
//	返 回 值 : uint8  BIT0-门节点 BIT1-遥信1 BIT2-遥信2
//	参数说明 : void
///////////////////////////////////////////////////////////////
static void _yx_getStatus(void)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	static uint32 lastStatus = 0;
	uint8 state = 0;
	
	if(gYxnfd)
	{
#if(!MOS_MSVC)
		if(IsACSupply())//停电保持原来的状态
			lastStatus = ioctl(gYxnfd, IOCTL_CMD_GET_RAW);
		if(lastStatus & BIT2)
			state |= BIT0;
		if(lastStatus & BIT1)
			state |= BIT1;
		if(lastStatus & BIT0)
			state |= BIT2;
		pCfg->yxInfo.yxValid = 0x07;
#endif
	}
	else
		pCfg->yxInfo.yxValid = 0;
	
	//计算次数
#ifdef FUNC_DATASHARE
	{
		uint8 i;
		uint8 change = pCfg->yxInfo.yxStatus ^ state;
		if(pCfg->yxInfo.yxFunc[0].valid)
		{
			for (i=1;i<=2;i++)
			{
				if((pCfg->yxInfo.yxFunc[0].nowFunc&(1<<(i-1)))
					&&(change & (1<<i))
					&&((state&(1<<i)) == 0))//分开始计数
				{
					pCfg->yxInfo.pdInfo.mcCount[i]++;
//					app_Trace("index %d count %d",i,pCfg->yxInfo.pdInfo.mcCount[i]);
				}
			}
		}
	}
#endif
	pCfg->yxInfo.yxStatus = state;
}

//台体设置参数，重新初始化门节点状态
void fresh_door(uint8 status)
{
	TCsgCfg *pCfg=pGetCsgCfg();

	if(status == 0)
	{//常开
		if(pCfg->yxInfo.yxStatus&BIT0)//合
		{
			pCfg->yxInfo.jlInfo.yxLastTime[0] = GetMSecs();
			pCfg->yxInfo.jlInfo.yxshakeSta |= BIT0;
		}
	}
	else
	{//常闭
		if((pCfg->yxInfo.yxStatus&BIT0)==0)//分
		{
			pCfg->yxInfo.jlInfo.yxLastTime[0] = GetMSecs();
			pCfg->yxInfo.jlInfo.yxshakeSta &= ~BIT0;
		}
	}
}

//本体遥信防抖计算
static void _deal_shake(uint8 valid,uint8 status,uint32 shakeTime,TYxShark *pInfo)
{
	uint32 nowTime=GetMSecs();
	uint8 i,flag;
	
	for(i=0;i<MAX_YX_INPUT;i++)
	{
		flag = (1<<i);
		if(valid&flag)
		{//遥信有效
			if(pInfo->yxShakeValid & flag)
			{//上次状态有效
				if((status&flag) == (pInfo->yxshakeSta&flag))
				{//状态发生变化,这个地方有点绕，相同则是不同
					if((uint32)(nowTime-pInfo->yxLastTime[i]) > shakeTime)
					{//防抖时间到
						if(status&flag)//合
							pInfo->yxshakeSta &= ~flag;
						else//分
							pInfo->yxshakeSta |= flag;
						pInfo->yxChangeFlag |= flag;
						GetTime(&pInfo->tTime[i]);
//						app_Trace("index %d change value %X change %X shake %d",i,pInfo->yxshakeSta,pInfo->yxChangeFlag,shakeTime);
					}
				}
				else
					pInfo->yxLastTime[i] = nowTime;
			}
			else
			{//上次无效，刷新本次状态
				pInfo->yxShakeValid |= flag;

				pInfo->yxLastTime[i] = nowTime;
				if(status&flag)
					pInfo->yxshakeSta &= ~flag;
				else
					pInfo->yxshakeSta |= flag;
			}
		}
		else
			pInfo->yxShakeValid &= ~flag;
	}
//	app_Trace("valid %02X yx %02X shake %02X change %02X",pCfg->yxInfo.yxValid,pCfg->yxInfo.yxStatus,pCfg->yxInfo.yxshakeSta,pCfg->yxInfo.yxChangeFlag);
}

static void _yx_shake(void)
{
	TCsgCfg *pCfg=pGetCsgCfg();

	_deal_shake(pCfg->yxInfo.yxValid,pCfg->yxInfo.yxStatus,YX_SHAKE_TIME,&pCfg->yxInfo.jlInfo);
#ifdef FUNC_DATASHARE
	{
		uint8 valid = pCfg->yxInfo.yxValid;
		uint8 i;

		if(pCfg->yxInfo.yxFunc[0].valid)
		{
			for (i=0;i<2;i++)
			{
				if((pCfg->yxInfo.yxFunc[0].nowFunc&(1<<i)))
					valid &= ~(1<<(i+1));
			}
		}
		_deal_shake(valid,pCfg->yxInfo.yxStatus,PD_SHAKE_TIME,&pCfg->yxInfo.pdInfo);
	}
#endif
}

//本地与模组汇总
static void _yx_collect(void)
{
	TCsgCfg *pCfg=pGetCsgCfg();
	uint32 valid=0,data=0;
	uint32 yxAttr = sys_CSGGetYXType();

	//当前状态
	valid = module_yxData(FALSE,&data);
	pCfg->yxInfo.sysYxValid = (valid<<3) | (pCfg->yxInfo.yxValid&0x07);
	pCfg->yxInfo.sysShakeSta = (data<<3) | (pCfg->yxInfo.jlInfo.yxshakeSta&0x07);
	pCfg->yxInfo.sysShakeSta ^= yxAttr;//更换当前状态
	sys_CSGWriteYX(pCfg->yxInfo.sysYxValid,pCfg->yxInfo.sysShakeSta);
//	app_Trace("yx valid %08X status %08X type %08X",pCfg->yxInfo.jlInfo.yxshakeSta,pCfg->yxInfo.sysShakeSta,yxAttr);
}

static void _yx_change(void)
{
	static uint32 lastTime = 0;
	TCsgCfg *p=pGetCsgCfg();
	TCsgAlm Alm={0};
	uint32 change,flag;
	uint32 nowTime=GetSec();
	uint8 i;

	if(lastTime == nowTime)
		return;
	lastTime = nowTime;
	change = (module_yxChange()<<3) | p->yxInfo.jlInfo.yxChangeFlag;
	p->yxInfo.jlInfo.yxChangeFlag = 0;
	for (i=0;i<32;i++)
	{
		flag = (1<<i);
		if(i > 14)//遥信变位，在规约层最大14
			continue;
		if(change & flag)
		{
			if(i == 0)
			{//门节点
				mpCSGWriteAlmARD2(0,1,nowTime,(uint8)(!(p->yxInfo.sysShakeSta & flag)));
			}
			else
			{//遥信事件
				memset(&Alm,0,sizeof(TCsgAlm));
				Alm.Head.byStatus	= 1;//台体测试必须为1//(uint8)(!(p->yxInfo.sysShakeSta & flag));
				Alm.Head.dwTime		= nowTime;
				Alm.Head.wMPNo		= 0;
				Alm.Head.byType		= 9;
				Alm.Head.byAlmNo	= 0x39;
				Alm.Ard.Ard9.valid		= p->yxInfo.sysYxValid;
				Alm.Ard.Ard9.dwOldYX	= p->yxInfo.sysShakeSta^change;
				Alm.Ard.Ard9.dwNewStatus= p->yxInfo.sysShakeSta;
				csgWriteAlm(0,&Alm);
				break;
			}
		}
	}
}

#ifdef FUNC_DATASHARE

uint8 yx_change_num(void)
{
	TCsgCfg *p=pGetCsgCfg();
	uint8 num=0,i;

	for (i=1;i<=2;i++)
	{
		if(p->yxInfo.pdInfo.yxChangeFlag&(1<<i))
			num++;
	}
	return num;
}

void yx_staClear(void)
{
	TCsgCfg *p=pGetCsgCfg();

	p->yxInfo.pdInfo.yxChangeFlag = 0;
}

static void _pd_change(void)
{
	if((yx_change_num()+module_yxPdChange())!=0)
	{
		THead head;
		
		memset(&head,0,sizeof(THead));
		head.base.funCode = FC_REP_YXCHAGE;
		push_base_message(&head,0,NULL,BASE_ERR_SUCCESS);
	}
}

//遥信功能变化，则清楚原来计数
static void _pd_funcChange(void)
{
	uint8 nowFunc,oldFunc,change,i;

	if(yx_funcChange(0))
	{
		if(yx_funcGet(0,&nowFunc,&oldFunc))
		{
			change = nowFunc ^ oldFunc;
			for (i=0;i<2;i++)
			{
				if(change&(1<<i))
				{
					yx_mcReset((uint8)(i+1));//从1开始
				}
			}
		}
	}
}
#endif

//遥信处理
static void sysYXDaemon(void)
{
	if(gYxnfd < 0)
	{//异常防护
		yx_fdInit();
		return;
	}
#ifdef FUNC_DATASHARE
	//上线检查
	_check_app_onLine();
	//检查遥信功能
	_pd_funcChange();
#endif
	//刷新本地遥信
	_yx_getStatus();
	//刷新本地防抖
	_yx_shake();
	//遥信变位判断
	_yx_collect();
	//遥信变位
	_yx_change();
#ifdef FUNC_DATASHARE
	_pd_change();
#endif
}

//获取本地遥信状态
uint32 yx_sysStatus(uint32 *data)
{
	TCsgCfg *pCfg=pGetCsgCfg();

	if(data)
		*data = pCfg->yxInfo.sysShakeSta;
	return pCfg->yxInfo.sysYxValid;
}

static void _OnTimeOut(uint32 dwTimerID)
{
	//遥信数据
	sysYXDaemon();
}

static BOOL _Init(HPARA hArg)
{
	yx_fdInit();
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_OnTimeOut);
	os_SetTimer(dwTimer_50,50);
	return TRUE;
}

void TK_YX(HPARA hArg)
{
    StdTaskEntry(_Init,hArg,0);
}


