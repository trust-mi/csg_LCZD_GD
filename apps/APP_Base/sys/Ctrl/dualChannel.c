///////////////////////////////////////////////////////////////
//	文 件 名 : dualChannel.c
//	文件功能 : 双路控制
//	作    者 : 张东
//	创建时间 : 2025年10月06日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "dualChannel.h"
#include "module.h"
#include "ctrl.h"
#include "northFunc.h"
#include "ctrlBase.h"

static TDCInfo gdcInfo;

static HPARA hGetDcInfo(uint8 index,uint8 type)
{
	if(index>=MAX_DUALCHAN_NUM)
		return NULL;
	if(type == 0)
		return &gdcInfo.dcCtrl[index];
	else if(type == 1)
		return &gdcInfo.dcData[index];
	return NULL;
}

void dualchan_init(void)
{
	uint8 i;

	memset(&gdcInfo,0,sizeof(gdcInfo));
	for(i=0;i<MAX_DUALCHAN_NUM;i++)
		gdcInfo.dcCtrl[i].dealType = 0xFF;
}

//获取设备类型
uint8 dualchan_getDevType(uint8 index)
{
	if(index >= MAX_DUALCHAN_NUM)
		return DUALCHAN_TYPE_MAX;
	//智能断路器
	if(csg_mp_checkAttr((uint16)(DUALCHAN_START_MCCB + index),DUALCHAN_ATTR_MCCB))
		return DUALCHAN_TYPE_MCCB;
	//1v1分支
	if(csg_mp_checkAttr((uint16)(DUALCHAN_START_FZ11 + index*10),DUALCHAN_ATTR_FZZZ))
		return DUALCHAN_TYPE_FZ11;
	//1v4分支
	if(csg_mp_checkAttr((uint16)(DUALCHAN_START_FZ14 + index*10),DUALCHAN_ATTR_FZZZ))
		return DUALCHAN_TYPE_FZ14;
	return DUALCHAN_TYPE_MAX;
}

//获取第一个测点号
uint16 dualchan_getMpno(uint8 index)
{
	uint8 devType = dualchan_getDevType(index);
	switch(devType)
	{
	case DUALCHAN_TYPE_MCCB:
		return (uint16)(DUALCHAN_START_MCCB + index);
	case DUALCHAN_TYPE_FZ11:
		return (uint16)(DUALCHAN_START_FZ11 + index*10);
	case DUALCHAN_TYPE_FZ14:
		return (uint16)(DUALCHAN_START_FZ14 + index*10);
	default:
		return 0xFFFF;
	}
}

//设置端口状态
static uint8 _dualchan_setCtrl(uint8 index,uint8 type,uint8 flag,uint8 mode)
{
	TDCCtrl *pCtrl = (TDCCtrl *)hGetDcInfo(index,0);
	uint16 with;
	uint8 model=0;

	if(NULL == pCtrl)
		return 1;
	Trace("dual channel ctrl type %d index %d flag %d",type,index,flag);
	if(type == 0)
	{
		if(!sys_GetCtrlWith(&model,&with))
		{
			model = 0;
			with = 300;
		}
		if(model == 1)
			return 2;
		pCtrl->ctrl.mode = mode;
		pCtrl->ctrl.valid = 1;
		pCtrl->ctrl.flag = flag;
		pCtrl->ctrl.with = with;
		pCtrl->ctrl.hash = 0xFFFFFFFF;
		pCtrl->ctrl.step = 0;
		pCtrl->ctrl.retry = 0;
		pCtrl->ctrl.result = 0;
	}
	else
	{
		if(!sys_GetDxJcWith(&with))
			with = 100;
		pCtrl->check.mode = mode;
		pCtrl->check.valid = 1;
		pCtrl->check.flag = flag;
		pCtrl->check.with = with;
		pCtrl->check.hash = 0xFFFFFFFF;
		pCtrl->check.step = 0;
		pCtrl->check.retry = 0;
		pCtrl->ctrl.result = 0;
	}
	return 0;
}

//设置告警标志
static void _dualchan_freshAlm(uint8 index,uint8 flag)
{
	TDCData *pData = (TDCData *)hGetDcInfo(index,1);

	if(NULL == pData)
		return;
	pData->almFlag|=flag;
}

//检查告警标志
static BOOL _dualchan_checkAlm(uint8 index,uint8 flag)
{
	TDCData *pData = (TDCData *)hGetDcInfo(index,1);
	
	if(NULL == pData)
		return FALSE;
	return (pData->almFlag&flag) != 0;
}

//清楚告警标志
static void _dualchan_clearAlm(uint8 index,uint8 flag)
{
	TDCData *pData = (TDCData *)hGetDcInfo(index,1);
	
	if(NULL == pData)
		return;
	pData->almFlag &= ~flag;
}

//清除断线检测
static void _dualchan_clearCheck(void)
{
	TDCCtrl *pCtrl = NULL;
	uint8 i;

	for (i=0;i<MAX_DUALCHAN_NUM;i++)
	{
		pCtrl = (TDCCtrl *)hGetDcInfo(i,0);
		if(pCtrl->check.mode == 0)
		{
			pCtrl->check.valid = 0;
			pCtrl->check.step = 0;
		}
	}
}

//检查状态
static BOOL _dualchan_checkCtrl(uint8 index,uint8 type)
{
	TDCCtrl *pCtrl = hGetDcInfo(index,0);
	
	if(NULL == pCtrl)
		return FALSE;
	if(type == 0)
		return pCtrl->ctrl.valid != 0;
	else
		return pCtrl->check.valid != 0;
}

//检查状态
static void _dualchan_clearCtrl(uint8 index,uint8 type)
{
	TDCCtrl *pCtrl = hGetDcInfo(index,0);
	
	if(NULL == pCtrl)
		return ;
	if(type == 0)
		pCtrl->ctrl.valid = 0;
	else
		pCtrl->check.valid = 0;
}

//获取当前数据
static void _dualchan_getCtrl(uint8 index,uint8 type,uint8 *flag,uint16 *with)
{
	TDCCtrl *pCtrl = hGetDcInfo(index,0);
	
	if(NULL == pCtrl)
		return ;
	if(type == 0)
	{
		if(flag)
			*flag = pCtrl->ctrl.flag;
		if(with)
			*with = pCtrl->ctrl.with;
	}
	else
	{
		if(flag)
			*flag = pCtrl->check.flag;
		if(with)
			*with = pCtrl->check.with;
	}
}

#if 0
//获取当前执行的类型
static uint8 _dualchan_getDealtype(uint8 index)
{
	TDCCtrl *pCtrl = hGetDcInfo(index,0);

	if(pCtrl->dealType < DUALCHAN_DEAL_MAX)
		return pCtrl->dealType;
	return 0xFF;
}
#endif

static void _dualchan_setDealtype(uint8 index,uint8 type)
{
	TDCCtrl *pCtrl = hGetDcInfo(index,0);
	
	pCtrl->dealType = type;
}

void dualchan_setOther(uint8 index,uint8 id,uint32 data)
{
	uint16 mpno = dualchan_getMpno(index);

	if(id == 0)
	{
		mpWriteMeterData(mpno,12,data);//状态字3
	}
}

BOOL dualchan_getOther(uint8 index,uint8 id,uint32 *data)
{
	uint16 mpno = dualchan_getMpno(index);
	
	if(id == 0)
		return mpReadMeterData(mpno,12,data);//状态字3
	return FALSE;
}

void dualchan_setData(uint8 index,uint8 id,uint32 data)
{
	TDCData *pData = hGetDcInfo(index,1);

	if(id >= MAX_DCDATA_NUM)
		return;
	pData->data[id]=data;
	pData->valid |= (1<<id);
	Trace("dual chan set %d value %d",id,data);
}

BOOL dualchan_getData(uint8 index,uint8 id,uint32 *data)
{
	TDCData *pData = hGetDcInfo(index,1);
	
	if(id>=MAX_DCDATA_NUM)
		return FALSE;
	if(pData->valid&(1<<id))
	{
		*data = pData->data[id];
		return TRUE;
	}
	return FALSE;
}

uint32 dualchan_yxStatus(void)
{
	uint32 status=0;
	uint32 value;
	uint8 i;

	for (i=0;i<MAX_DUALCHAN_NUM;i++)
	{
		if(dualchan_getDevType(i) != DUALCHAN_TYPE_MAX)
		{
			if(dualchan_getOther(i,0,&value))
			{
				if((value&BIT4)==0)
					status |= (1<<i);
			}
		}
		else //不存在默认为合
			status |= (1<<i);

	}
	return status;
}

uint8 dualchan_result(uint8 index)
{
	uint8 devType,data=0;
	uint32 res=0,status=0;

	devType = dualchan_getDevType(index);
	if(DUALCHAN_TYPE_MAX == devType)
		return 0;
	dualchan_getData(index,0,&res);
	dualchan_getData(index,1,&status);
	data = (uint8)(res<<4);
	if(DUALCHAN_TYPE_FZ14 == devType)
	{
		if(status == 1)
			data |= 0x0F;
	}
	else 
		data |= (uint8)status;
	return data;
}

static void _dualchan_wirteRes(void)
{
	uint8 buf[14];
	uint8 i;

	memset(buf,0,MAX_DUALCHAN_NUM);
	for (i=0;i<MAX_DUALCHAN_NUM;i++)
	{
		buf[i] = dualchan_result(i);
	}
	sys_CSGxxParaWrite(0,0xE0000E2F,buf,sizeof(buf));
}

//开启测试模式
uint8 dualchan_lcdTest(uint8 index,uint8 type)
{
	return _dualchan_setCtrl(index,type,1,1);
}

//获取状态
BOOL dualchan_getStep(uint8 index,uint8 type,char *info,uint8 len)
{
	TDCCtrl *pCtrl = hGetDcInfo(index,0);
	TDCNode *p = NULL;
	uint16 mpno;
	
	mpno = dualchan_getMpno(index);
	if(0xFFFF == mpno)
	{
		snprintf(info,len,"控制通道%d设备不存在",index);
		return FALSE;
	}
	if(type == DUALCHAN_DEAL_CTRL)
		p = &pCtrl->ctrl;
	else if(type == DUALCHAN_DEAL_DX)
		p = &pCtrl->check;
	else
		return FALSE;
	if(!_dualchan_checkCtrl(index,type))
	{
		if (p->result == 2)
		{
			snprintf(info,len,"485异常");
		}
		else if (p->result == 1)
		{
			snprintf(info,len,"控制失败/线路异常");
		}
		else
		{
			snprintf(info,len,"控制成功/线路正常");
		}
		return FALSE;
	}
	switch(p->step)
	{
	case 0:
		snprintf(info,len,"测点指令控制");
		break;
	case 1:
		snprintf(info,len,"输出脉冲");
		break;
	case 2:
		snprintf(info,len,"读取状态字");
		break;
	case 3:
		snprintf(info,len,"判断状态");
		break;
	case 4:
		snprintf(info,len,"获取事件信息");
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

static void _dualchan_step(uint8 index,uint8 type)
{
	TDCCtrl *pCtrl = hGetDcInfo(index,0);
	TDCNode *p = NULL;
	uint32 dataId;
	uint32 nowTime = GetMSecs();
	uint16 mpno;
	int iRc;

	mpno = dualchan_getMpno(index);
	//1.设备有效性检查
	if(0xFFFF == mpno)
		return ;
	//2.当前控制是否有效
	if(!_dualchan_checkCtrl(index,type))
		return ;//当前控制无效
	//3.初始化参数
	if(type == DUALCHAN_DEAL_CTRL)
		p = &pCtrl->ctrl;
	else if(type == DUALCHAN_DEAL_DX)
		p = &pCtrl->check;
	else
		return ;
	Trace("index %d type %d step %d",index,type,p->step);
	switch(p->step)
	{
	case 0:	//向测点发送数据
		{
			uint16 value=0;
			uint8 buf[10]={0};

			if(type == DUALCHAN_DEAL_CTRL)
			{
				if(!sys_GetYkTime(&value))
					value = 30;
				dataId = 0x04001402;
			}
			else
			{
				if(!sys_GetDxjcTime(&value))
					value = 30;
				dataId = 0x04001401;
			}
			if (value == 0)
				value = 30;
			
			value = WBin2Bcd(value);
			buf[8] = LOBYTE(value);
			buf[9] = HIBYTE(value);

			iRc = north_send(mpno,dataId,5,buf,10,&p->hash);
			if(iRc == 0)
			{
				TNorthInfo northInfo;

				make_ctrl_info(&northInfo,NORTH_TYPE_DUALCHAN,mpno,(uint16)index);
				iRc = north_revc(&northInfo,p->hash,DUALCHAN_DELAY_TIME,NULL);
				if(iRc == 0)
				{
					p->step++;
					p->operTime = nowTime;
				}
				else
					p->retry++;
			}
			else
				p->step = 0xFF;
			if((type == DUALCHAN_DEAL_DX)&&(p->retry >= 3))
			{
				dualchan_setData(index,0,1);
				if(!_dualchan_checkAlm(index,DUALCHAN_ALM_TOHLDX))
				{
					_dualchan_freshAlm(index,DUALCHAN_ALM_TOHLDX);
					mpCSGWriteAlmARD37(0x67);
				}
				p->step = 0xFF;
			}
			else if((type == DUALCHAN_DEAL_CTRL)&&(p->retry >= 2))
			{
				//产生拉闸失败
				if(!_dualchan_checkAlm(index,DUALCHAN_ALM_TOLHFAIL))
				{
					_dualchan_freshAlm(index,DUALCHAN_ALM_TOLHFAIL);
					mpCSGWriteAlmARD12(mpno,0x3C);
				}
				p->step = 0xFF;
			}
		}
		break;
	case 1: //发送遥控跳闸
		{
			uint16 with;
			uint8 flag;

			if((uint32)(nowTime - p->operTime) >= 2*1000)
			{//等待2秒
				_dualchan_getCtrl(index,type,&flag,&with);
				module_setCtrlData(index,flag,0,with);
				p->step++;
				p->operTime = GetMSecs();
			}

			if(type == DUALCHAN_DEAL_CTRL)
			{
				if(_dualchan_checkAlm(index,DUALCHAN_ALM_TOLHFAIL))
					_dualchan_clearAlm(index,DUALCHAN_ALM_TOLHFAIL);
			}
			else if(type == DUALCHAN_DEAL_DX)
			{
				if(_dualchan_checkAlm(index,DUALCHAN_ALM_TOHLDX))
					_dualchan_clearAlm(index,DUALCHAN_ALM_TOHLDX);
			}
		}
		break;
	case 2: //读取主动上报状态字
		{
			if((uint32)(nowTime - p->operTime) > 2*1000)
			{//6
				if(type == DUALCHAN_DEAL_CTRL)
					dataId = 0x04000503;//状态字3
				else
					dataId = 0x04001501;//主动上报状态字
				iRc = north_send(mpno,dataId,5,NULL,0,&p->hash);
				if(iRc == 0)
				{
					TNorthInfo northInfo;

					make_ctrl_info(&northInfo,NORTH_TYPE_DUALCHAN,mpno,(uint16)index);
					iRc = north_revc(&northInfo,p->hash,DUALCHAN_DELAY_TIME,NULL);
					if(iRc == 0)
						p->operTime = nowTime;
					p->step ++ ;
				}
				else
					p->step = 0xFF;
			}
		}
		break;
	case 3: //获取状态
		{
			uint32 status;

			if(type == DUALCHAN_DEAL_CTRL)
			{
				if(dualchan_getOther(index,0,&status))
				{
					if(status&BIT4)
					{
						p->result = 0;
						_dualchan_clearAlm(index,DUALCHAN_ALM_LHFAIL);
					}
					else
					{
						p->result = 1;
						if(!_dualchan_checkAlm(index,DUALCHAN_ALM_LHFAIL))
						{
							_dualchan_freshAlm(index,DUALCHAN_ALM_LHFAIL);
							mpCSGWriteAlmARD12(mpno,0x3C);
						}
					}
				}
			}
			else
			{//断线  1
				if(dualchan_getData(index,1,&status))
				{
					if(status)
					{
						p->result = 1;
						if(!_dualchan_checkAlm(index,DUALCHAN_ALM_HLDX))
						{
							_dualchan_freshAlm(index,DUALCHAN_ALM_HLDX);
							mpCSGWriteAlmARD37(0x67);
						}
					}
					else
					{
						p->result = 0;
						_dualchan_clearAlm(index,DUALCHAN_ALM_HLDX);
					}
				}
			}
			p->step++;
		}
		break;
	case 4:	//读取产生事件的附加数据
		{
			if(type == DUALCHAN_DEAL_CTRL)
			{
				iRc = north_send(mpno,0x0203FF00,5,NULL,0,&p->hash);
				if(iRc == 0)
				{
					TNorthInfo northInfo;

					make_ctrl_info(&northInfo,NORTH_TYPE_DUALCHAN,mpno,(uint16)index);
					iRc = north_revc(&northInfo,p->hash,DUALCHAN_DELAY_TIME,NULL);
					if(iRc == 0)
						p->operTime = nowTime;
				}
			}
			p->step += 1;
		}
		break;
	case 5: //产生负荷控制事件
		if(type == DUALCHAN_DEAL_CTRL)
		{
			int value[4];
			uint8 i;

			for(i=0;i<4;i++)
				dualchan_getData(index,(uint8)(3+i),(uint32 *)&value[i]);
			if(!_dualchan_checkAlm(index,DUALCHAN_ALM_FHCTRL))
			{
				_dualchan_freshAlm(index,DUALCHAN_ALM_FHCTRL);
				mpCSGWriteAlmARD38(mpno,0x68,value);
			}
		}
		p->step++;
		break;
	default:
		//刷新系统数据
		_dualchan_wirteRes();
		_dualchan_setDealtype(index,0xFF);
		_dualchan_clearCtrl(index,type);
		if (p->step == 0xFF)
			p->result = 2;
		p->mode = 0; //回复为非测试模式
		p->step = 0;
	}
}


#if 0
//周期采集数据
static void _dualchan_getData(uint8 index)
{
	TDCData *pData = hGetDcInfo(index,1);
	TNorthInfo northInfo;
	uint32 nowTime = GetMSecs();
	uint16 mpno;
	int iRc;

	if(NULL == pData)
		return;
	if(DUALCHAN_TYPE_MAX == dualchan_getDevType(index))
		return;
	mpno = dualchan_getMpno(index);
	if(pData->cjStep == 1)
	{//采集中
		if((uint32)(nowTime - pData->lastCjTime)>(6*1000))
		{//超时
			pData->cjStep = 0;
		}
		else
		{
			make_ctrl_info(&northInfo,NORTH_TYPE_DUALCHAN,mpno,0);
			if(north_revc(&northInfo,pData->hash,0,NULL) <= 0)
				pData->cjStep = 0;
		}
	}
	else if((uint32)(nowTime - pData->lastCjTime) > (uint32)(60*1000))
	{//1分钟
		mpno = dualchan_getMpno(index);
		iRc = north_send(mpno,0x04000503,5,NULL,0,&pData->hash);
		if(iRc == 0)
			pData->cjStep = 1;
		pData->lastCjTime = nowTime;
	}
}
#endif

//
static void _dualchan_daemon(void)
{
	uint8 i;

	for (i=0;i<MAX_DUALCHAN_NUM;i++)
	{
		if(_dualchan_checkCtrl(i,DUALCHAN_DEAL_CTRL))
		{
			_dualchan_step(i,DUALCHAN_DEAL_CTRL);
		}
		if(_dualchan_checkCtrl(i,DUALCHAN_DEAL_DX))
		{
			_dualchan_step(i,DUALCHAN_DEAL_DX);
		}
#if 0
		//先通过任务进行采集，此处屏蔽
//		_dualchan_getData(i);
#endif
	}
}

static void _dualchan_dx(uint8 inter)
{
	TDCData *pData = NULL;
	uint32 nowTime = GetMSecs();
	uint8 devType,i;

	for (i=0;i<MAX_DUALCHAN_NUM;i++)
	{
		devType = dualchan_getDevType(i);
		if(DUALCHAN_TYPE_MAX == devType)
			continue;
		if(_dualchan_checkCtrl(i,1))
			continue;
		pData = hGetDcInfo(i,1);
		if((uint32)(nowTime - pData->lastTime) > (uint32)(inter*60*1000))
		{
			_dualchan_setCtrl(i,1,1,0);
			pData->lastTime = nowTime; 
		}
	}
}

void dualchan_daemon(void)
{
	TCtrlParam *pCtrl = pGetCtrlParam();
	TTime tTime;
	uint16 hhmm;
	uint8 valid,inter;
	
	if(pCtrl->commParam.bdFlag)
	{//保电状态，不进行断线检查,清楚所有有效标志
		_dualchan_clearCheck();
	}
	else
	{
		if(sys_GetDxjcCfg(&valid,&hhmm,&inter))
		{
			if(valid)
			{
				GetTime(&tTime);
				if(MW(tTime.Hour,tTime.Min) >= hhmm)
				{
					if(inter == 0)
						inter = 60;
					_dualchan_dx(inter);
				}
			}
		}
	}
	_dualchan_daemon();
}

//遥控检查
void ctrl_setData(uint8 index,uint8 flag,BOOL bYk,BOOL bInit)
{
#ifdef FUNC_NEW_BD
	TSysData *pData=pGetSysData();
#endif
	uint16 with=300;
	uint8 devType = dualchan_getDevType(index);
	uint8 model=0;
	
	sys_GetCtrlWith(&model,&with);
	#ifdef FUNC_NEW_BD
	pData->wSwValid |= (uint8)(1<<index);
	#endif
	Trace("ctrl index %d type %02X dev type %d",index,model,devType);
	if((DUALCHAN_TYPE_MAX == devType)||(model == 1)||(flag == 0)||(bYk == FALSE))
	{//电平模式下不参与双路控,合闸，非遥控
		module_setCtrlData(index,flag,model,with);
	}
	else
	{//双路控
		if(bInit)
		{
			_dualchan_freshAlm(index,DUALCHAN_ALM_FHCTRL);
			_dualchan_freshAlm(index,DUALCHAN_ALM_LHFAIL);
		}
		_dualchan_setCtrl(index,0,flag,0);
	}
}