///////////////////////////////////////////////////////////
//	文 件 名 : moduleFunc.c
//	文件功能 : 模组功能
//	作    者 : 张东
//	创建时间 : 2025年07月10日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 模组、连接状态周期维护
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include "usrtime.h"
#include "app_base.h"
#include "app_log.h"
#include "ctrl.h"
#include "module.h"
#include "moduleDaemon.h"
#include "moduleDevice.h"

//校验模组及路由共用帧格式，不依赖当前通信上下文
uint32 module_CheckFrame(HPARA hBuf,uint32 dwLen,uint32 bufSize)
{
	uint8 *pBuf=(uint8 *)hBuf;
	TFrame_Head *pHead=(TFrame_Head *)pBuf;
	TFrame_Tail *pTail;
	uint32 dwRc,dwFmLen;
	uint8 byCheck;

	if(dwLen < 12)
		return FM_LESS;
	dwRc = SearchHead1(hBuf,dwLen,0,0x68);
	if(dwRc)
		return FM_ERR | dwRc;
	//检验帧长度是否合格
	dwFmLen = pHead->len;
	if(dwFmLen >= bufSize)
		return FM_ERR | 1;
	if(dwFmLen > dwLen)
		return FM_LESS;
	//传输方向判断
	if((pHead->ctrl & BIT7) == 0)
		return FM_ERR | 1;
	if(dwFmLen < 12)
		return FM_ERR | 1;
	pTail	= (TFrame_Tail*)&pBuf[dwFmLen-2];
	if(0x16 != pTail->tail)
		return FM_ERR | 1;
	byCheck = CheckSum(&pHead->ctrl,dwFmLen-5);
	if(byCheck != pTail->check)
	{
		Trace("check %x %x",byCheck ,pTail->check);
		return FM_ERR | dwFmLen;
	}
	return FM_OK | dwFmLen;
}

static uint32 module_SearchOneFrame(HPARA hBuf,uint32 dwLen,BOOL bFroce)
{
	return module_CheckFrame(hBuf,dwLen,GetRx()->BufSize);
}

/*************************************************************
*	函 数 名 : make_frame
*	函数功能 : 组模组报文
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2023年9月27日
*	返 回 值 : void
*	参数说明 : uint8 afn, uint32 fn, uint8 *pData, uint32 len
*************************************************************/
static void make_frame(uint8 afn, uint32 fn, uint8 *pData, uint32 len)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	TCommIO *pTx=GetTx();
	TFrame_Head *pHead=(TFrame_Head *)pTx->Buf;
	TFrame_Data *pFinfo=(TFrame_Data *)&pHead[1];
	uint8 *pBuf=NULL;

	pHead->head	= 0x68;
	pHead->ctrl	= 0;
	pHead->len = sizeof(TFrame_Head);
	pBuf=(uint8 *)(pFinfo+1);
	pHead->len+=sizeof(TFrame_Data);
	//控制码操作
	switch(afn)
	{
	case 0x00:	//确认否认
		pFinfo->seq	= pMod->segRxNo;
		break;
	default:	//下行主动
		pHead->ctrl	|= FRAME_CTRL_PRM;
		pFinfo->seq	= ++pMod->segTxNo;				//发送序号++
		break;
	}
	pFinfo->afn = afn;
	pFinfo->di = fn;
	if(pData != NULL)
		memcpy(pBuf,pData,len);
	pHead->len		+= (uint16)(len+2);
	pBuf[len] = CheckSum(&pHead->ctrl,pHead->len-5);
	pBuf[len+1] = 0x16;
	pTx->ReadPtr	= 0;
	pTx->WritePtr	= pHead->len;
	pMod->lastTxFn  = fn;
//	Trace("Tx: AFN %02X Fn %08X Seq %03d",afn,fn,pMod->segTxNo);
}

/*************************************************************
*	函 数 名 : _switchTostatus
*	函数功能 : 状态切换
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2023年8月5日
*	返 回 值 : void
*	参数说明 : uint8 status
*************************************************************/
static void _switchTostatus(uint8 status)
{
	TMDevice *pMod = (TMDevice *)GethGy();

//	Trace("-----------------------switch %d to %d-----------------------",pMod->proc , status);
	pMod->proc_Step = 0;
	pMod->proc = status;
	pMod->lastOperTime = 0;
	if(status == MDEVIC_PROC_INIT)
		pMod->ctrlFunTh = 0xFF;
}

static uint8 *deal_frameInfo(uint8 *pBuf,uint8 *afn,uint32 *di,uint8 *rxCtrl,uint8 *segRxNo,uint8 *dataLen)
{
	TFrame_Head *pHead = NULL;
	TFrame_Data *pInfo = NULL;

	CHECKPTR(pBuf,NULL);
	pHead = (TFrame_Head *)pBuf;
	pInfo = (TFrame_Data *)(pHead+1);

	if(afn)
		*afn = pInfo->afn;
	if(di)
		*di = pInfo->di;
	if(rxCtrl)
		*rxCtrl = pHead->ctrl;
	if(segRxNo)
		*segRxNo = pInfo->seq;
	if(dataLen)
		*dataLen = pHead->len-6-sizeof(TFrame_Data);
	return (uint8 *)(pInfo+1);
}

static void _switch_time(TTime *tTime,uint8 *buf)
{
	tTime->wYear = (uint16)(2000+Bcd2Bin(buf[7]));
	tTime->Mon = Bcd2Bin(buf[6]);
	tTime->Day = Bcd2Bin(buf[5]);
	tTime->Hour= Bcd2Bin(buf[4]);
	tTime->Min = Bcd2Bin(buf[3]);
	tTime->Sec = Bcd2Bin(buf[2]);
	tTime->wMSec = WBcd2Bin(MW(buf[1],buf[0]));
//	app_Trace("time %d-%d-%d %d:%d:%d.%d",tTime->wYear,tTime->Mon,tTime->Day,tTime->Hour,tTime->Min,tTime->Sec,tTime->wMSec);
}	

//遥信脉冲管理
static void _parse_yxPulse_manage(uint32 fn,uint8 *pBuf)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(fn)
	{
	case 0xEC004101: //最近一次遥信变位
		{
			TMDEC004101_H *pYx = (TMDEC004101_H *)pBuf;
			TMDEC004101_B *pMc = (TMDEC004101_B *)(pYx+1);
			TCsgYxSta yx;
			TCsgMcData mc;
			uint8 i;

			memset(&yx,0,sizeof(yx));
			for (i=0;i<pYx->validnum;i++)
			{
				yx.valid |= (1<<i);
			}
			yx.status = pYx->status;
			yx.changeCount = DWBcd2Bin(pYx->changeCount);
			yx.change = pYx->changeSta;
			_switch_time(&yx.chTime,pYx->changeTime);
			module_freshData(pMod->slot,0,0,(HPARA)&yx);
//			Trace("yx count %d change %d status %x changeSta %x",pYx->validnum,pYx->changeCount,pYx->status,pYx->changeSta);
			
			//脉冲
			for (i=0;i<6;i++,pMc++)
			{
				mc.mcCount = pMc->cumCount;
				mc.mcSec = pMc->cumSec;
				mc.mcSec *= 1000;
				mc.mcSec += pMc->cumMsec;
				mc.mcInterCount = pMc->cycCount;
				mc.mcInterMsec = pMc->cycMsec;
				module_freshData(pMod->slot,1,i,(HPARA)&mc);
			}
		}
		break;
	case 0xEC004102: //最近10次
		{
			TMDEC004102_H *pYx = (TMDEC004102_H *)pBuf;
			TMDEC004102_B *pInfo=(TMDEC004102_B *)(pYx+1);
			TCsgYxSta yx;
			uint8 i;

			pInfo+=9;
			memset(&yx,0,sizeof(TCsgYxSta));
			for (i=0;i<10;i++,pInfo--)
			{
				yx.change = pInfo->changeSta;
				yx.status = pInfo->status;
				_switch_time(&yx.chTime,pInfo->changeTime);
				module_freshData(pMod->slot,0,0,(HPARA)&yx);
			}
//			Trace("yx count %d change %d ",pYx->validnum,pYx->changeCount);
		}
		break;
	case 0xEC004103: //防抖时间
		{
			uint16 shakeTime = MW(pBuf[1],pBuf[0]);

//			Trace("shake time %04X",shakeTime);
			if(shakeTime == pMod->shakeTime)
				pMod->proc_Step++;
		}
		break;
	case 0xEC004105:
		{
#ifdef FUNC_DATASHARE
			uint8 func;

			if(yx_funcGet((uint8)(pMod->slot+1),&func,NULL))
			{
				if(func == pBuf[0])//相同则跳过设置
					pMod->proc_Step++;
			}
#else
			if(pBuf[0] == 0)//默认为遥信
				pMod->proc_Step++;
#endif
		}
		break;
	}
	pMod->proc_Step++;
}

//遥信脉冲上报
static void _parse_yxPulse_notify(uint32 fn,uint8 *pBuf)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	TMDEC054201 *pYx = (TMDEC054201 *)pBuf;
	TCsgYxSta yx;
	uint8 i;
	uint8 buf[2]={0};

	memset(&yx,0,sizeof(yx));
	for (i=0;i<pYx->validnum;i++)
	{
		yx.valid|=(1<<i);
	}
	yx.status = pYx->status;
	yx.changeCount = DWBcd2Bin(pYx->changeCount);
	yx.change = pYx->changeSta;
	_switch_time(&yx.chTime,pYx->changeTime);
	module_freshData(pMod->slot,0,0,(HPARA)&yx);
//	Trace("report yx count %d change %d status %x changeSta %x",pYx->validnum,pYx->changeCount,pYx->status,pYx->changeSta);
	make_frame(0,0xEC010001,buf,2);
}

//遥控输出管理
static void _parse_ctrl_manage(uint32 fn,uint8 *pBuf,uint8 dataLen)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(fn)
	{
	case 0xEC004302: //查询
		{
			TMDEC024301 *p = (TMDEC024301 *)pBuf;
			BOOL bSet = FALSE;
			uint8 model;
			uint16 with=300;
			uint8 i;
			
			if(sys_GetCtrlWith(&model,&with))
			{
				if(model)
					model = 0x07;
				if(p->model!=model)
					bSet = TRUE;
				if(model == 0)
				{
					for (i=0;i<3;i++)
					{
						if(p->with[i]!=with)
							break;
					}
					if(i != 3)
						bSet = TRUE;
				}
			}
			if(!bSet)
			{
				pMod->proc_Step++;
			}
		}
		break;
	case 0xEC004303:
		{
			uint16 status = MW(pBuf[1],pBuf[0]);

			module_freshData(pMod->slot,2,0,(HPARA)&status);
		}
		break;
	case 0xEC004305:
		{
			TMYkSta status;

//			app_Trace("------data len %d------",dataLen);
			if(dataLen==4)
			{
				status.yk = MW(pBuf[1],pBuf[0]);
				status.led = MW(pBuf[3],pBuf[2]);
				pMod->ctrlFrame = 0;
			}
			else
			{
				status.yk = pBuf[0];
				status.led = MW(pBuf[2],pBuf[1]);
				pMod->ctrlFrame = 1;
			}
			module_freshData(pMod->slot,0,0,(HPARA)&status);
			pMod->nextFlag = 0;
		}
		break;
	}
	if(pMod->step_ignore==0)
		pMod->proc_Step++;
	else
		pMod->step_ignore=0;
}

//模拟量采集管理
static void _parse_analog_manage(uint32 fn,uint8 *pBuf)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	if(fn == 0xEC004401)
	{
		TMDEC004401_H *pHead = (TMDEC004401_H *)pBuf;
		TMDEC004401_B *pBody = (TMDEC004401_B *)(pHead+1);
		TCsgMnlInfo info;
		uint8 i;

		for (i=0;i<pHead->num;i++,pBody++)
		{
			memset(&info,0,sizeof(TCsgMnlInfo));
			info.value = pBody->value;
			info.rate = pBody->rate;
			info.unit = pBody->unit;
			module_freshData(pMod->slot,i,0,(HPARA)&info);
		}
	}
}

//电池管理
static void _parse_battery_manage(uint32 fn,uint8 *pBuf)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(fn)
	{
	case 0xEC004501: //查询电池基本信息
		{
			TMDEC004501 *p = (TMDEC004501 *)pBuf;
			TCapInfo info;

			memset(&info,0,sizeof(TCapInfo));
			memcpy(info.chip,p->chip,sizeof(p->chip));
			memcpy(info.type,p->type,sizeof(p->type));
			info.cycles = p->cycles;
			info.rateCap = p->rateCap;
			info.voltage = p->voltage;
			module_freshData(pMod->slot,0,0,(HPARA)&info);
		}
		break;
	case 0xEC004502: //查询电池当前信息
		{
			TMDEC004502 *p = (TMDEC004502 *)pBuf;
			TCapNow now;

			memset(&now,0,sizeof(now));
			now.capacity = p->capacity;
			now.power	= p->power;
			now.status = p->status;
			now.voltage = p->voltage;
			now.current = p->current;
			now.temper = p->temper;
			now.chargTime.wYear = (uint16)(p->cTime[0]+2000);
			now.chargTime.Mon = p->cTime[1];
			now.chargTime.Day = p->cTime[2];
			now.chargTime.Hour = p->cTime[3];
			now.chargTime.Min = p->cTime[4];
			now.chargTime.Sec = p->cTime[5];
			now.chargCount = p->chargCount;
			now.dischTime.wYear = (uint16)(p->dTime[0]+2000);
			now.dischTime.Mon= p->dTime[1];
			now.dischTime.Day = p->dTime[2];
			now.dischTime.Hour = p->dTime[3];
			now.dischTime.Min = p->dTime[4];
			now.dischTime.Sec = p->dTime[5];
			now.dischCount= p->dischCount;
			module_freshData(pMod->slot,1,0,(HPARA)&now);
			sys_WriteAI(1,(uint16)(p->voltage*10));
		}
		break;
	case 0xEC004503: //查询电池状态字
		{
			TMDEC004503 *p = (TMDEC004503 *)pBuf;
			TCapSta status;

			memset(&status,0,sizeof(TCapSta));
			status.errCount = p->errCount;
			status.flag = p->flag;
			status.word = p->word;
			module_freshData(pMod->slot,2,0,(HPARA)&status);
		}
		break;
	case 0xEC004520: //查询放电剩余时间
		{
			TMDEC004520 *p = (TMDEC004520 *)pBuf;
			TCapRem remain;
			
			memset(&remain,0,sizeof(TCapRem));
			remain.remaintime = p->remaintime;
//			Trace("bat remain time %d",remain.remaintime);
			module_freshData(pMod->slot,3,0,(HPARA)&remain);
		}
		break;
	}
	pMod->proc_Step++;
}

//电池异常上报
static void _parse_battery_notify(uint32 fn,uint8 *pBuf)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	uint8 buf[2]={0};

	if(0xEC004601 == fn)
	{
		TMDEC004601 *p = (TMDEC004601 *)pBuf;
		TCapSta status;
		TCapNow now;

		memset(&status,0,sizeof(TCapSta));
		status.errCount = p->errCount;
		status.flag = p->flag;
		status.word = p->word;
		module_getData(pMod->slot,1,(HPARA)&now);
#ifndef FUNC_CURDROP
		mpCSGWriteAlmARD33(0,0x56,1,(uint16)(now.capacity*10),1);
#endif
		module_freshData(pMod->slot,2,0,(HPARA)&status);
	}
	else
		app_Trace("module notify fn %08X",fn);
	make_frame(0,0xEC010001,buf,2);
}

static void _parse_ack(uint32 fn,uint8 *pBuf)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	if(fn == 0xEC010001)
	{
		pMod->proc_Step++;
	}
	else
	{
//		app_Trace("module tx %08X return error",pMod->lastTxFn);
		pMod->proc_Step++;
	}
}

static void _parse_data_proc(uint8 afn,uint32 fn,uint8 *pBuf,uint8 dataLen)
{
	switch(afn)
	{
	case 0x00: _parse_ack(fn,pBuf);break;
	case 0x41: _parse_yxPulse_manage(fn,pBuf);break;
	case 0x42: _parse_yxPulse_notify(fn,pBuf);break;
	case 0x43: _parse_ctrl_manage(fn,pBuf,dataLen);break;
	case 0x44: _parse_analog_manage(fn,pBuf);break;
	case 0x45: _parse_battery_manage(fn,pBuf);break;
	case 0x46: _parse_battery_notify(fn,pBuf);break;
	}
}

static void module_RxMonitor(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	TCommIO *pRx=GetRx();
	uint32 di;
	uint8 afn,rxCtrl,segRxNo,dataLen;
	uint8 *pBuf = NULL;

	pMod->lastRxTime = GetMSecs();
	pBuf = deal_frameInfo(&pRx->Buf[pRx->ReadPtr],&afn,&di,&rxCtrl,&segRxNo,&dataLen);
	CHECKPTR0(pBuf);
	pMod->rxCtrl = rxCtrl;
	pMod->segRxNo = segRxNo;

	pMod->lastRxAfn = afn;
	pMod->lastRxFn = di;
	if(pMod->lastRxAfn != 0)//非确认帧
		pMod->segTxNo = pMod->segRxNo;
//	Trace("Rx: AFN %02X Fn %08X seg %03d",pMod->lastRxAfn,pMod->lastRxFn,pMod->segRxNo);
	_parse_data_proc(pMod->lastRxAfn,pMod->lastRxFn,pBuf,dataLen);
}

static uint8 _yx_init(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(pMod->proc_Step)
	{
	default:
		pMod->proc_Step = 0;
	case 0: //查询最近10次遥信记录
		make_frame(0x41,0xEC004102,NULL,0);
		break;
	case 1:
		return 0;
	}
	return 1;
}

static uint8 _yx_paraSync(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(pMod->proc_Step)
	{
	default:
		pMod->proc_Step = 0;
	case 0: //查询通道配置
		make_frame(0x41,0xEC004105,NULL,0);
		break;
	case 1: //设置通道配置
		{
			uint8 buf[2];
#ifdef FUNC_DATASHARE
			if(!yx_funcGet((uint8)(pMod->slot+1),&buf[0],NULL))
				buf[0] = 0;
//			app_Trace("slot %d set %x",pMod->slot+1,buf[0]);
#else
			//当前上行不支持通道配置，暂时默认遥信
			buf[0] = 0;
#endif
			make_frame(0x41,0xEC024106,buf,1);
		}
		break;
	case 2: //查询防抖时间
		make_frame(0x41,0xEC004103,NULL,0);
		break;
	case 3: //设置防抖时间
		{
			uint8 buf[2];

			//上行规约暂时不支持设置，默认为
			buf[0] = LOBYTE(pMod->shakeTime);
			buf[1] = HIBYTE(pMod->shakeTime);
			make_frame(0x41,0xEC024104,buf,2);
		}
		break;
	case 4:
		pMod->lastOperTime = 0;
		return 0;
	}
	return 1;
}

static void _yx_idle(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	uint32 nowTime = GetMSecs();
	uint8 interTime = 60;

#ifdef FUNC_DATASHARE
	{
		uint8 func;

		if(yx_funcGet((uint8)(pMod->slot+1),&func,NULL))
		{//有脉冲时，10秒读一次
			if(func)
				interTime = 10;
		}
	}
#endif
	if(((uint32)(nowTime - pMod->lastOperTime) >= (uint32)(interTime*1000))||(pMod->lastOperTime == 0))
	{//遥信1分钟查询一次
		make_frame(0x41,0xEC004101,NULL,0);
		pMod->lastOperTime = nowTime;
	}
}

static void _deal_yxPulse(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

#ifdef FUNC_DATASHARE
	if(pMod->proc != MDEVIC_PROC_INIT)
	{
		if(yx_funcChange((uint8)(pMod->slot+1)))
		{//脉冲类型变化
			uint8 func,change,i;

			if(yx_funcGet((uint8)(pMod->slot+1),&pMod->yxFunc,&func))
			{
				change = pMod->yxFunc ^ func;
				for (i=0;i<8;i++)
				{
					if(change&(1<<i))
					{//清楚原来MC计数
						module_freshData(pMod->slot,2,i,NULL);
					}
				}
			}
			_switchTostatus(MDEVIC_PROC_PARASYN);
		}
	}
#endif
	switch(pMod->proc)
	{
	case MDEVIC_PROC_INIT:
		if(_yx_init()==0)
			_switchTostatus(MDEVIC_PROC_PARASYN);
		break;
	case MDEVIC_PROC_PARASYN:
		if(_yx_paraSync()==0)
			_switchTostatus(MDEVIC_PROC_IDLE);
		break;
	case MDEVIC_PROC_IDLE:
		_yx_idle();
		break;
	}
}

static uint8 _ctrl_paraSync(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(pMod->proc_Step)
	{
	default:
		pMod->proc_Step = 0;
	case 0: //查询遥控开关输出模式
		{
			make_frame(0x43,0xEC004302,NULL,0);
			//控制模组返回数据有问题
			pMod->proc_Step++;
			pMod->step_ignore=1;
		}
		break;
	case 1: //设置遥控开关输出模式
		{
			TMDEC024301 data;
			uint8 model=0;
			uint16 with=300;
			uint8 i;

			sys_GetCtrlWith(&model,&with);
			//当前上行不支持通道配置，暂时默认遥信
			memset(&data,0,sizeof(TMDEC024301));
			if(model)
			{
				data.model = 0x07;
			}
			else
			{
				data.model = 0;
				for (i=0;i<8;i++)
					data.with[i] = with;
			}
			make_frame(0x43,0xEC024301,(uint8 *)&data,sizeof(TMDEC024301));
		}
		break;
	case 2://查询查询控制回路状态
		make_frame(0x43,0xEC004303,NULL,0);
		break;
	case 3: //查询控制输出状态
		make_frame(0x43,0xEC004305,NULL,0);
		break;
	case 4:
		pMod->step_ignore=0;
		pMod->lastOperTime = 0;
		return 0;
	}
	return 1;
}

static void _ctrl_idle(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	TMYkSta status;
	uint32 nowTime = GetMSecs();
	uint8 flag,funTh=0,i=0,index;
	BOOL bCtrl = FALSE,bModuleChange=FALSE;
	uint8 ykStatus = 0,sysModel;
	uint16 sysWith=300;

	funTh = module_getFunTh(MODULE_TYPE_CTRL,pMod->slot);
	if(pMod->ctrlFunTh != funTh)
		bModuleChange = TRUE;
//	app_Trace("change %d %d ",pMod->ctrlFunTh,funTh);
	pMod->ctrlFunTh = funTh;
	if(funTh == 0xFF)
		return;
	index = funTh*MAX_MODULEYK_NUM;
	if(!sys_GetCtrlWith(&sysModel,&sysWith))
	{
		sysModel = 0;
		sysWith = 300;
	}
	//1.更改输出模式
	if(module_checkCtrlWith(index,MAX_MODULEYK_NUM))
	{
		TMDEC024301 data;
		uint16 with;
		uint8 i,model;
		
		memset(&data,0,sizeof(TMDEC024301));
		for (i=0;i<3;i++)
		{
			if(module_getCtrlWith((uint8)(i+index),&model,&with))
			{
				if(model)
					data.model |= (1<<i);
				data.with[i] = with;
			}
			else
			{
				if(sysModel)
					data.model |= (1<<i);
				data.with[i] = sysWith;
			}
		}
		make_frame(0x43,0xEC024301,(uint8 *)&data,sizeof(TMDEC024301));
		return;
	}
	//2.遥控输出
	memset(&status,0,sizeof(status));
	module_getData(pMod->slot,1,(HPARA)&status);
//	Trace("module ctrl yk %04X led %04X %d",status.yk,status.led,bModuleChange);
	for (i=0;i<MAX_MODULEYK_NUM;i++)
	{
		//获取遥控状态
		if(module_getCtrlOut((uint8)(index+i),&flag))
		{
			if(flag)
			{
				status.yk |= (1<<i);
				status.led |= (1<<(i*2));
				ykStatus |= (1<<i);
			}
			else
			{
				status.yk &=  ~(1<<i);
				status.led &= ~(1<<(i*2));
			}
			bCtrl  = TRUE;
		}
	}
	if((bCtrl)||(bModuleChange))
	{
		uint8 buf[4];
		uint8 len = 0;
		uint16 useStatus = ykStatus;

		if(sysModel)//电平
			useStatus = status.yk;
		if(pMod->ctrlFrame)
		{
			buf[len++] = (uint8)useStatus;
		}
		else
		{
			buf[len++] = LOBYTE(useStatus);
			buf[len++] = HIBYTE(useStatus);
		}
		buf[len++] = LOBYTE(status.led);
		buf[len++] = HIBYTE(status.led);
		Trace("module ctrl set yk %04X(%04X) led %04X model %d",status.yk,ykStatus,status.led,sysModel);
		make_frame(0x43,0xEC024304,(HPARA)buf,len);
		module_freshData(pMod->slot,1,0,(HPARA)&status);
		pMod->lastOperTime = nowTime;
		pMod->nextFlag = 1;
	}
	else
	{
		if(pMod->nextFlag)
		{
			if((uint32)(nowTime - pMod->lastOperTime) > 1000)
			{//查询控制开关输出状态
				make_frame(0x43,0xEC004305,NULL,0);
				pMod->lastOperTime = nowTime;
				pMod->nextFlag = 0;
			}
		}
		else
		{
			if(((uint32)(nowTime - pMod->lastOperTime) > 60*1000)||(pMod->lastOperTime == 0))
			{//查询控制回路状态-暂时先屏蔽
//				make_frame(0x43,0xEC004303,NULL,0);
				pMod->lastOperTime = nowTime;
			}
		}
	}
}

static void _deal_ctrl(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(pMod->proc)
	{
	case MDEVIC_PROC_INIT:
	case MDEVIC_PROC_PARASYN:
		if(_ctrl_paraSync()==0)
			_switchTostatus(MDEVIC_PROC_IDLE);
		break;
	case MDEVIC_PROC_IDLE:
		_ctrl_idle();
		break;
	}
}

//电池初始化
static uint8 _bat_init(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(pMod->proc_Step)
	{
	default:
		pMod->proc_Step = 0;
	case 0: //查询电池基本信息
		make_frame(0x45,0xEC004501,NULL,0);
		break;
	case 1:
		return 0;
	}
	return 1;
}

//查询电池状态
static uint8 _bat_status(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(pMod->proc_Step)
	{
	default:
		pMod->proc_Step = 0;
	case 0: //查询电池基本信息
		make_frame(0x45,0xEC004502,NULL,0);
		break;
	case 1: //查询电池状态字
		//回复格式错误，现在回复确认---王文旭修改
		make_frame(0x45,0xEC004503,NULL,0);
		break;
	case 2:
		pMod->lastOperTime = 0;
		return 0;
	}
	return 1;
}

//电池空闲
static void _bat_idle(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	uint32 nowTime = GetMSecs();
	uint8 flag,type;
	uint8 buf[2];

	if(module_getBatCtrl(pMod->slot,&type,&flag))
	{
		buf[0] = flag;

		if(type == 0)//电池输出控制
			make_frame(0x45,0xEC024504,buf,1);
		else//电池维护管理
			make_frame(0x45,0xEC024505,buf,1);
	}
	else
	{
		if(((uint32)(nowTime-pMod->lastOperTime) > 60*1000)||(pMod->lastOperTime == 0))
		{//1分钟查询一次电池状态
			make_frame(0x45,0xEC004502,NULL,0);
			pMod->lastOperTime = nowTime;
		}
		else 
		{
			if(IsACSupply())
				pMod->tmpFlag = 1;
			else if(pMod->tmpFlag)
			{//停电刷新一次
//				make_frame(0x45,0xEC004520,NULL,0);
				pMod->tmpFlag = 0;
			}
		}
	}
}

static void _deal_bat(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();

	switch(pMod->proc)
	{
	case MDEVIC_PROC_INIT:
		if(_bat_init()==0)
			_switchTostatus(MDEVIC_PROC_STATUS);
		break;
	case MDEVIC_PROC_STATUS:
		if(_bat_status()==0)
			_switchTostatus(MDEVIC_PROC_IDLE);
		break;
	case MDEVIC_PROC_IDLE:
		_bat_idle();
		break;
	}
}

static void _deal_analog(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	uint32 nowTime = GetMSecs();

	if((uint32)(nowTime - pMod->lastOperTime)>(10*1000))
	{
		pMod->lastOperTime = nowTime;
		make_frame(0x44,0xEC004401,NULL,0);
	}
}

static BOOL module_TxMonitor(void)
{
	TMDevice *pMod = (TMDevice *)GethGy();
	uint8 type = module_getType(pMod->slot);

	switch(type)
	{
	case MODULE_TYPE_YX:
		_deal_yxPulse();
		break;
	case MODULE_TYPE_CTRL:
		_deal_ctrl();
		break;
	case MODULE_TYPE_BAT:
		_deal_bat();
		break;
	case MODULE_TYPE_MNL:
		_deal_analog();
		break;
	default:
		pMod->ctrlFunTh = 0xFF;
		return FALSE;
	}
	return TRUE;
}

static BOOL module_Init(HPARA hArg)
{//初始化
	TMDevice *pMod=(TMDevice *)GethGy();
	TModProxy *pMap=os_GethApp();

	memset(pMod,0,sizeof(TMDevice));

	//默认参数
	pMod->slot = pMap->slotPort;
	pMod->shakeTime = 10;
	pMod->idleInter = 1000*60;
	pMod->yxFunc = 0;
	pMod->ctrlFunTh = 0xFF;
#ifdef FUNC_DATASHARE
	yx_funcGet((uint8)(pMod->slot+1),&pMod->yxFunc,NULL);
#endif
#if(MOS_MSVC)
	pMod->proc = MDEVIC_PROC_INIT;
#else
	_switchTostatus(MDEVIC_PROC_INIT);
#endif
	return TRUE;
}

static BOOL module_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 100;
	pCfg->wCommIdleTime	= 50;
	pCfg->dwRxDelayMax	= MAX_MODULE_RXDELAY;	//最长等待时间
	pCfg->dwAPPSize	= sizeof(TMDevice);
	return TRUE;
}

/*************************************************************
*	函 数 名 : module_FreshCfg
*	函数功能 : 状态刷新
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2023年8月5日
*	返 回 值 : void
*	参数说明 : HPARA insert,HPARA hdata1,HPARA hdata2
*************************************************************/
static void module_FreshCfg(HPARA hType,HPARA hdata1,HPARA hdata2)
{
	uint8 byTye = *(uint8 *)hType;

	if(NULL == hType)
		return;
	if(byTye==0)
	{//
	}
	else
	{//set : data1-状态切换
		_switchTostatus(MDEVIC_PROC_INIT);
	}
}

void gy_dev_mdevice(HPARA hPara)
{
	TSGyInfo *pGyInfo=(TSGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)module_GetGyCfg;
	pGyInfo->fInit		= (FB_H)module_Init;
	pGyInfo->fRxMonitor	= (FV_V)module_RxMonitor;
	pGyInfo->fSearchOneFrame = module_SearchOneFrame;
	pGyInfo->fTxMonitor	= (FB_V)module_TxMonitor;
	pGyInfo->fFreshCfg	 = (FV_HHH)module_FreshCfg;
}
