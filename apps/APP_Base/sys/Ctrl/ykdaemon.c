///////////////////////////////////////////////////////////////
//	文 件 名 : CtrlDaemon.c
//	文件功能 : 控制模块
//	作    者 : jiangjy
//	创建时间 : 2015年6月18日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "ctrl.h"
#include "Sdistributor.h"
#include "module.h"
#include "dualChannel.h"

//to do 以下未处理
//数据初始化
//参数初始化

#define	STS_IDLE		1			//空闲
#define	STS_ALARM		2			//告警
#define	STS_JUMP		3			//跳闸

static uint32 TIMER_USER=1000;	//1s调用
static uint32 TIMER_CTRL=20;	//20ms
static TfkDaemon *gpfkDaemon=NULL;
extern BOOL ctrlReadLeftDD(DLONG *pnLeftDD);
extern uint8 dualchan_getDevType(uint8 index);
extern BOOL dualchan_getOther(uint8 index,uint8 id,uint32 *data);

#if(MAX_YK_NUM)
/**************************************************************
 *	函 数 名 : ykJumpStatus
 *	函数功能 : 获取遥控跳闸状态
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年12月5日
 *	返 回 值 : BYTE 0-遥控跳闸开关状态，1-控制输出回路开关接入状态量，2-控制输出回路开关接入状态变位标识
 *	参数说明 : void
**************************************************************/
uint16 ykJumpStatus(uint8 type)
{
	TCtrlData *p=pGetCtrlData();
	uint16 status = 0;
	uint8 i;

	if(NULL == p)
		return 0;
	if(type == 0)
	{
		for(i=0;i<MAX_YK_NUM;i++)
		{
			if(p->SwStatus[i].byStatus)
			{
				if((p->SwStatus[i].ykAttr)//遥控
					||(p->SwStatus[i].bekFlag)//购电控
					||(p->SwStatus[i].mekFlag)//月电控
					||(p->SwStatus[i].pkFlag[0])//临时限电
					||(p->SwStatus[i].pkFlag[1])//厂休控
					||(p->SwStatus[i].pkFlag[2])//时段控
					)
				{
//					app_Trace("index %d yk is on",i);
					status	|= (1<<i);
				}
			}
		}
	}
//	app_Trace("---------yk status %x",status);
	return status;
}

uint8 ykAttr_status(uint8 index)
{
	TCtrlData *p=pGetCtrlData();
	if(NULL == p)
		return 0;
	if(index >= MAX_YK_NUM)
		return 0;
	if(p->SwStatus[index].ykAttr)
		return 1;
	return 0;
}

BOOL IsYKJump(void)	
{
	TCtrlData *p=pGetCtrlData();
	uint8 byNo;

	for(byNo=0;byNo<MAX_YK_NUM;byNo++)
	{
		if(p->SwStatus[byNo].ykAttr == 1)
			return TRUE;
	}
	return FALSE;
}

//检测保电
static void _bdDaemon(void)
{
	static uint32 starCount=0;
	TCtrlParam *pCtrl = pGetCtrlParam();
	uint16 autoTime = pCtrl->commParam.autoBdTime*60;
	uint8 linkNet,link;

	if(pCtrl->commParam.bdFlag)
	{//当前为保电状态
		return;
	}
	else if(autoTime)//本参数为0，则表示无自动保电功能
	{//无通信自动保电--是否需要按照最后一次通讯时间来计算
		if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),0,(HPARA)&link,sizeof(uint8)))
			link = e_dist_chl_offline;
		if(!link_getData(MDW2(PORT_SERIAL,MW(0,11)),0,(HPARA)&linkNet,sizeof(uint8)))
			linkNet = e_dist_chl_offline;
//		app_Trace("link status %d %d autoBD %X",link,linkNet,gVars.autoBD);
		if((link != e_dist_chl_online)&&(linkNet != e_dist_chl_online))
		{//都不在线
			uint32 lastTime1=0,lastTime2=0;
			
			link_getData(MDW2(PORT_SERIAL,MW(0,11)),9,(HPARA)&lastTime1,sizeof(lastTime1));
			link_getData(MDW2(PORT_SERIAL,MW(0,12)),9,(HPARA)&lastTime2,sizeof(lastTime2));

			lastTime1 = max(lastTime1,lastTime2);
			if(gVars.autoBD&BIT6)
			{//保电解除
				if(gVars.autoBD&BIT1)
					gVars.autoBD &= ~BIT1;
			}
			else if((gVars.autoBD&BIT1) == 0)
			{
//				app_Trace("lastTime1 %d auto %d diff %d",lastTime1,autoTime,(GetSec()-lastTime1));
				if(((uint32)(GetSec()-lastTime1) > autoTime)&&(lastTime1))
				{
					gVars.autoBD|=BIT1;
//					Trace("terminal off line auto bd on...");
				}
			}
		}
		else 
		{//在线
			if(gVars.autoBD&BIT1)
			{
				gVars.autoBD &= ~BIT1;
				gVars.autoBD &= ~BIT6;
//				Trace("terminal on line auto bd off...");
			}
			else
			{//通过远程设置
				gVars.autoBD &= ~BIT6;
			}
		}
	}

	if(gVars.autoBD&BIT7)
	{//上电期间设置保电解除
		starCount = 15*60;
		gVars.autoBD &= ~BIT7;
	}
	if(starCount < 15*60)
	{//启动默认三分钟保电
		starCount++;
		if((gVars.autoBD & BIT0) == 0)
		{
			gVars.autoBD |= BIT0;
			Trace("power on auto bd on ...");
		}
	}
	else if(gVars.autoBD & BIT0)
	{
		gVars.autoBD &= ~BIT0;
		Trace("power on auto bd off ...");
	}
	if(gVars.autoBD&(BIT0|BIT1))//上电或掉线自保电状态有效，终端默认进入保电状态
	{
		if(sys_setBD())
			pCtrl->commParam.bdFlag = 1;
	}
}

#ifdef FUNC_NEW_BD
static uint16 _yxStatus(uint16 *datas)
{
	uint32 dataid=0xE0000C1F;
	uint32 value;
	uint16 status=0;
	uint8 Buf[15]={0};
	uint8 i;

	sys_CSGxxParaRead(0,dataid,Buf,sizeof(Buf));
	for (i=0;i<MAX_DUALCHAN_NUM;i++)
	{
		if(dualchan_getDevType(i) != DUALCHAN_TYPE_MAX)
		{
			if(dualchan_getOther(i,0,&value))
			{
				if((value&BIT4)==0)//合
					status |= (1<<i);
			}
			*datas |= (1<<i);
		}
		else
		{
			if (Buf[i+1] != 1)
				status |= (1<<i);
		}
	}
	return status;
}

static uint32 _Swstatus(uint16 yx,uint16 yk)
{
	TCtrlParam *p = pGetCtrlParam();
	uint32 yxstatus,ykstatus;
	uint32 tmpFlag;

	{
		//遥信
		yxstatus = 0;
		//1~4
		tmpFlag = (yx&0x0F);
		tmpFlag = (tmpFlag<<3);
		yxstatus |= tmpFlag;
		//8~15
		tmpFlag = (yx>>4)&0xFF;
		tmpFlag = ((tmpFlag<<8)&0xFF00);
		yxstatus |= tmpFlag;
	}
	{
		//遥控
		ykstatus = 0;
		tmpFlag = (yk&0x0F);
		tmpFlag = (tmpFlag<<3);
		ykstatus |= tmpFlag;

		tmpFlag = (yk>>4)&0xFF;
		tmpFlag = ((tmpFlag<<8)&0xFF00);
		ykstatus |= tmpFlag;

		//保电
		if(p->commParam.bdFlag)
			ykstatus |=BIT7;
	}
	//	Trace("FK type %d status %4X",type,status);
	return MDW2(LOWORD(ykstatus),LOWORD(yxstatus));
}

static void _checkDaemon(void)
{//通信检查 开关状态异常检查
	TSysData *pCfg=pGetSysData();
	TCtrlParam *pCtrl = pGetCtrlParam();
	uint16 autoTime = pCtrl->commParam.autoBdTime*60;
	uint8 linkNet,link,i;

	if(autoTime)
	{
		if(!link_getData(MDW2(PORT_SERIAL,MW(0,12)),0,(HPARA)&link,sizeof(uint8)))
			link = e_dist_chl_offline;
		if(!link_getData(MDW2(PORT_SERIAL,MW(0,11)),0,(HPARA)&linkNet,sizeof(uint8)))
			linkNet = e_dist_chl_offline;
		if((link != e_dist_chl_online)&&(linkNet != e_dist_chl_online))
		{//都不在线
			uint32 lastTime1=0,lastTime2=0;

			link_getData(MDW2(PORT_SERIAL,MW(0,11)),9,(HPARA)&lastTime1,sizeof(lastTime1));
			link_getData(MDW2(PORT_SERIAL,MW(0,12)),9,(HPARA)&lastTime2,sizeof(lastTime2));

			lastTime1 = max(lastTime1,lastTime2);
			if(((uint32)(GetSec()-lastTime1) > autoTime)&&(lastTime1))
			{
				if (pCfg->tCommLoss.byStatus != 0x5A)
				{
					pCfg->tCommLoss.byStatus = 0x5A;
					pCfg->tCommLoss.dwStime = GetSec();
					mpCSGWriteERD17(0x1B,0,pCfg->tCommLoss.dwStime,0);
				}
			}
		}
		else
		{//在线
			if (pCfg->tCommLoss.byStatus == 0x5A)
			{
				pCfg->tCommLoss.byStatus = 0xA5;
				pCfg->tCommLoss.dwEtime = GetSec();
				mpCSGWriteERD17(0x1B,0,pCfg->tCommLoss.dwStime,pCfg->tCommLoss.dwEtime);
			}
		}
	}

	if(pCtrl->commParam.bdFlag)
	{
		pCfg->wSwValid = 0;
		return;
	}

	//开关状态异常
	{
		uint16 yxstatus = 0;
		uint16 ykstatus = ykJumpStatus(0);
		uint16 datas = 0;

		yxstatus = _yxStatus(&datas);
		ykstatus = ~ykstatus;

		Trace("wSwValid %X datas %X yxstatus %02X ykstatus %02X",pCfg->wSwValid,datas,yxstatus,ykstatus);
#if (1) //固定使用老保电结构
		for (i = 0;i < MAX_DUALCHAN_NUM;i++)
		{
			Trace("cur %d status %X",i,pCfg->tSwAbnormol[i].byStatus);
			if((ykstatus & (1 << i)) != (yxstatus & (1 << i)))
			{
				if (!(pCfg->wSwValid & (1 << i)))
					continue;
				if (pCfg->tSwAbnormol[i].byStatus != 0x5A)
				{
					if (pCfg->tSwAbnormol[i].dwTime == 0)
						pCfg->tSwAbnormol[i].dwTime = GetSec();
					if ((uint32)(GetSec() - pCfg->tSwAbnormol[i].dwTime) > 60)
					{
						pCfg->tSwAbnormol[i].byStatus = 0x5A;
						pCfg->tSwAbnormol[i].dwTime = 0;
						Trace("OLD SW %d ON %X %X",i,pCfg->tSwAbnormol[i].swdata,_Swstatus(yxstatus,ykstatus));
						if ((datas & (1 << i)))
							mpCSGWriteAlmARD73(TRUE,0,0x73,(uint8)(i+1),(uint16)dualchan_getMpno(i),pCfg->tSwAbnormol[i].swdata,_Swstatus(yxstatus,ykstatus));
						else
							mpCSGWriteAlmARD73(TRUE,0,0x73,(uint8)(i+1),0,pCfg->tSwAbnormol[i].swdata,_Swstatus(yxstatus,ykstatus));
						pCfg->tSwAbnormol[i].swdata = _Swstatus(yxstatus,ykstatus);
					}
				}
			}
			else
			{
				if (pCfg->tSwAbnormol[i].byStatus == 0x5A)
				{
					if (pCfg->tSwAbnormol[i].dwTime == 0)
						pCfg->tSwAbnormol[i].dwTime = GetSec();
					if ((uint32)(GetSec() - pCfg->tSwAbnormol[i].dwTime) > 60)
					{
						pCfg->tSwAbnormol[i].byStatus = 0xA5;
						pCfg->tSwAbnormol[i].dwTime = 0;
						Trace("OLD SW %d OFF %X %X",i,pCfg->tSwAbnormol[i].swdata,_Swstatus(yxstatus,ykstatus));
						if ((datas & (1 << i)))
							mpCSGWriteAlmARD73(FALSE,0,0x73,(uint8)(i+1),(uint16)dualchan_getMpno(i),pCfg->tSwAbnormol[i].swdata,_Swstatus(yxstatus,ykstatus));
						else
							mpCSGWriteAlmARD73(FALSE,0,0x73,(uint8)(i+1),0,pCfg->tSwAbnormol[i].swdata,_Swstatus(yxstatus,ykstatus));
						pCfg->tSwAbnormol[i].swdata = _Swstatus(yxstatus,ykstatus);
					}
				}
				else
				{
					pCfg->tSwAbnormol[i].swdata = _Swstatus(yxstatus,ykstatus);
					pCfg->tSwAbnormol[i].dwTime = 0;
				}
			}
		}
#else
		Trace("cur status %X",pCfg->tSwAbnormol.byStatus);
		for (i = 0;i < MAX_DUALCHAN_NUM;i++)
		{
			if (!(pCfg->wSwValid & (1 << i)))
				continue;
			if((ykstatus & (1 << i)) != (yxstatus & (1 << i)))
			{
				if (pCfg->tSwAbnormol.byStatus != 0x5A)
				{
					if (pCfg->tSwAbnormol.dwTime == 0)
						pCfg->tSwAbnormol.dwTime = GetSec();
					if ((uint32)(GetSec() - pCfg->tSwAbnormol.dwTime) > 60)
					{
						pCfg->tSwAbnormol.byStatus = 0x5A;
						pCfg->tSwAbnormol.dwTime = 0;
						Trace("SW ON %X %X",pCfg->tSwAbnormol.swdata,_Swstatus(yxstatus,ykstatus));
						mpCSGWriteAlmARD73(TRUE,0,0x73,datas,pCfg->tSwAbnormol.swdata,_Swstatus(yxstatus,ykstatus));
						pCfg->tSwAbnormol.swdata = _Swstatus(yxstatus,ykstatus);
					}
				}
				break;
			}
		}
		
		if (i == MAX_DUALCHAN_NUM)
		{
			if (pCfg->tSwAbnormol.byStatus == 0x5A)
			{
				if (pCfg->tSwAbnormol.dwTime == 0)
					pCfg->tSwAbnormol.dwTime = GetSec();
				if ((uint32)(GetSec() - pCfg->tSwAbnormol.dwTime) > 60)
				{
					pCfg->tSwAbnormol.byStatus = 0xA5;
					pCfg->tSwAbnormol.dwTime = 0;
					Trace("SW OFF %X %X",pCfg->tSwAbnormol.swdata,_Swstatus(yxstatus,ykstatus));
					mpCSGWriteAlmARD73(FALSE,0,0x73,datas,pCfg->tSwAbnormol.swdata,_Swstatus(yxstatus,ykstatus));
					pCfg->tSwAbnormol.swdata = _Swstatus(yxstatus,ykstatus);
				}
			}
			else
			{
				pCfg->tSwAbnormol.swdata = _Swstatus(yxstatus,ykstatus);
				pCfg->tSwAbnormol.dwTime = 0;
			}
		}
#endif
	}
}
#endif

static BOOL GetEkAlmSw(TfkDaemon *pfkDaemon,uint8 byEKType,uint8 byMaskLC,uint8 *pbyAlmSwNo)
{
	uint8 byNo;

	for(byNo=0;byNo<MAX_YK_NUM;byNo++)
	{
		if(check_bdSta())
		{//保电状态
			TCtrlData *p=pGetCtrlData();

			if((p->ekSta.byBEKVSwStatus&(1<<byNo)) == 0)
			{
				if(byMaskLC & (1<<byNo))
				{
					*pbyAlmSwNo	= (uint8)(byNo+1);
					return TRUE;
				}
			}
		}
		else if(byEKType == CTRL_BEK)
		{
			if(pfkDaemon->pSwStatus[byNo].bekFlag == 0)
			{
				if(byMaskLC & (1<<byNo))
				{
					*pbyAlmSwNo	= (uint8)(byNo+1);
					return TRUE;
				}
			}
		}
		else if(byEKType == CTRL_MEK)
		{
			if(pfkDaemon->pSwStatus[byNo].mekFlag == 0)
			{
				if(byMaskLC & (1<<byNo))
				{
					*pbyAlmSwNo	= (uint8)(byNo+1);
					return TRUE;
				}
			}
		}
	}
	return FALSE;
}

static BOOL _ykDaemon(TfkDaemon *pfkDaemon,uint8 bySwitchNo)
{
	TCtrlParam *pCtrl = pGetCtrlParam();
	uint8 bySwNo=bySwitchNo;
	TYkInfo *pYk=&pfkDaemon->Yk[bySwNo-1];
	uint32 dwTime;
	uint32 nowTime=GetMSecs();
	TTime Time;
	BOOL bRc=FALSE;
	uint32 data[2];

	dwTime	= ((uint32)(nowTime - pYk->dwTime))/1000;
	if((uint8)(bySwNo-1) >= MAX_YK_NUM)
	{
		return FALSE;
	}
//	app_Trace("YK switch %d alm %d %d",bySwitchNo,dwTime,pCtrl->commParam.wMins_YKAlm*60);
	if(dwTime >= (uint32)(pCtrl->commParam.wMins_YKAlm*60))
	{
		bRc	= TRUE;
		AlmInfoWrite((uint8)(CTRL_YK|0x80),NULL,0);	//关闭告警显示
		GetTime(&Time);
		sys_AddSta(5,1);					//增加遥控跳闸次数
		data[0] = bySwNo;
		mpReadAI(0,6,(int32*)&data[1]);
		popInfoWrite(12,data,60);//遥控结果
		pfkDaemon->pSwStatus[bySwNo-1].ykAttr	= 1;
		pfkDaemon->pSwStatus[bySwNo-1].jumpTime = nowTime;
		pfkDaemon->pSwStatus[bySwNo-1].ykAckTime = nowTime;
		//执行遥控
		if(pfkDaemon->pSwStatus[bySwNo-1].byStatus == 0)
			pfkDaemon->pSwStatus[bySwNo-1].ykStep	= 0;
		pfkDaemon->pSwStatus[bySwNo-1].byStatus	= 1;
		pfkDaemon->ykSwStatus &= ~(1<<(bySwNo-1));
		
//		csg_SetYkOut(bySwNo,1);
		ctrl_setData((uint8)(bySwNo-1),1,TRUE,TRUE);
		mpCSGWriteCtrlEvent(0,0);
	}
	else
	{//液晶显示告警信息
		uint32 Para[4]={0};
		//跳闸轮次投入
		Para[0]	= pCtrl->commParam.wMins_YKAlm*60-dwTime;
		Para[1]	= bySwNo;
		Para[3] = pCtrl->commParam.wMins_YKAlm*60;
		AlmInfoWrite(CTRL_YK,Para,1);
	}
	return bRc;
}

static void _mEkDaemon(TfkDaemon *pfkDaemon)
{
	TCtrlParam *pCtrl = pGetCtrlParam();
	TCtrlData *p=pGetCtrlData();
	DLONG nAlmVal,nFixVal,nDD=0;
	uint32 now = GetSec();
	uint32 nowTime = GetMSecs();
	uint8 i,lcNo=0;
	uint32 delay=60;//缺省1分钟
	uint32 para[5];

	if((pCtrl->ekParam.byFlag_EK&BIT0) == 0)
		p->ekSta.monStatus = 0xFF;
	ctrlReadMEKData(0,&nDD);
	switch(p->ekSta.monStatus)
	{
	case STS_IDLE:
		for(i=0;i<MAX_YK_NUM;i++)
		{
			if(pCtrl->ekParam.flag_MEKSw&(1<<i))
			{
				if(p->SwStatus[i].mekFlag == 0)
				{//本轮次未跳闸
					break;
				}
				else
					lcNo++;
			}
		}
		p->ekSta.mEKSwNo = i;
		ctrl_ekAlmVal(CTRL_MEK,lcNo,&nAlmVal);
		ctrl_ekFixVal(CTRL_MEK,lcNo,&nFixVal);
//		printf("----- mon ek %d alm %d fix %d no %d %d -----\n",(int)nDD,(int)nAlmVal,(int)nFixVal,p->ekSta.mEKSwNo,lcNo);
		if(nDD < nAlmVal)
		{//小于告警值
			p->ekSta.mEkAlmTime = now;
			p->ekSta.mEkAlm &= ~BIT0;
			return;
		}
		else if(nDD < nFixVal)
		{//
//			printf("----- mon ek no %d delay %d -----\n",lcNo,(now-p->ekSta.mEkAlmTime));
			if((uint32)(now-p->ekSta.mEkAlmTime) <= delay)
			{
				para[0] = (uint32)nDD;
				para[1] = (uint32)nAlmVal;
				para[2] = p->ekSta.mEKSwNo+1;
				para[3] = (delay + p->ekSta.mEkAlmTime - now);
				para[4] = 0;//告警
				AlmInfoWrite(CTRL_MEK,para,1);
			}
			else
				AlmInfoWrite(CTRL_MEK|BIT7,NULL,0);
			return;
		}
//		printf("----- mon ek alm start -----\n");
		p->ekSta.mEkAlm |= BIT0;
		p->ekSta.monStatus	= STS_ALARM;
		p->ekSta.mEkOverTime = GetSec();
		break;
	case STS_ALARM:
		for(i=0;i<MAX_YK_NUM;i++)
		{
			if(pCtrl->ekParam.flag_MEKSw&(1<<i))
			{
				if(p->SwStatus[i].mekFlag==0)
				{//本轮次未跳闸
					break;
				}
				else
					lcNo++;
			}
		}
		p->ekSta.mEKSwNo = i;
		ctrl_ekFixVal(CTRL_MEK,lcNo,&nFixVal);
		if((nDD >= nFixVal)&&nFixVal)
		{
			if(pCtrl->ekParam.flag_MEKSw&(1<<p->ekSta.mEKSwNo))
			{
				delay	= pCtrl->commParam.wMins_YKAlm*60;
				if(delay == 0)//缺省1分钟
					delay = 60;
				Trace("lc %d alm delay %d",p->ekSta.mEKSwNo,now - p->ekSta.mEkOverTime);
				if((uint32)(now-p->ekSta.mEkOverTime) > delay)
				{
					uint32 data;
					AlmInfoWrite(CTRL_MEK|BIT7,NULL,0);
					if(pfkDaemon->pSwStatus[p->ekSta.mEKSwNo].byStatus == 0)
					{
						pfkDaemon->pSwStatus[p->ekSta.mEKSwNo].ykStep	= 0;
						pfkDaemon->pSwStatus[p->ekSta.mEKSwNo].byStatus	= 1;
						pfkDaemon->pSwStatus[p->ekSta.mEKSwNo].jumpTime= nowTime;
					}

					pfkDaemon->pSwStatus[p->ekSta.mEKSwNo].mekFlag = 1;
					data = MDW(CTRL_MEK,(uint8)(p->ekSta.mEKSwNo+1),0,0);
					popInfoWrite(14,&data,60);
					p->ekSta.monStatus = 0xFF;
					p->ekSta.mEkAlm &= ~BIT0;
					ctrl_setData(p->ekSta.mEKSwNo,1,FALSE,TRUE);
				}
				else
				{
					para[0] = (uint32)nDD;
					para[1] = (uint32)nFixVal;
					para[2] = p->ekSta.mEKSwNo+1;
					para[3] = (delay + p->ekSta.mEkOverTime - now);;
					para[4] = 1;
					AlmInfoWrite(CTRL_MEK,para,2);
				}
			}
			else
			{
				if(pCtrl->ekParam.flag_MEKSw)
				{//全部都跳完
					p->ekSta.mEkAlm &= ~BIT0;
				}
			}
		}
		else
		{
			if((nDD < nFixVal)||(nFixVal == 0))
			{
				p->ekSta.monStatus	= STS_IDLE;
				p->ekSta.mEkAlm &= ~BIT0;
			}
			else
			{
				AlmInfoWrite(CTRL_MEK | 0x80,NULL,0);
			}
		}
		break;
	default:
		p->ekSta.monStatus	= STS_IDLE;
		p->ekSta.mEkAlm		&= ~BIT0;
		break;
	}
}

static void _pkDaemon(TfkDaemon *pfkDaemon)
{
	static BOOL bAlarm=FALSE;
	TCtrlParam *pCtrl = pGetCtrlParam();
	TCtrlData *p=pGetCtrlData();
	uint32 nowTime = GetMSecs();
	uint8 pkType=0;
	uint32 dwSec,dwAlm,dwRc=0,dwDelay;
	uint32 Para[10]={0};
	int64 nFixVal=0,nPower = 0;
	uint8 byNo,byJ;
	uint8 byBreakLC=0;
	uint8 byMaskLC;

	byMaskLC = pCtrl->pkParam.byFlag_PKSw;
	if(pCtrl->pkParam.byFlag_PK&BIT0)
	{
		ctrlReadPQ(0,&nPower);
		if(!ctrl_pkFixVal(&pkType,&nFixVal,&dwRc))
		{
			if(p->pkSta.type == CTRL_TMPK)
			{//时段控
				popInfoWrite(17,NULL,60);
			}
			p->pkSta.status = 0xFF;
			p->pkSta.type = 0xFF;
			p->pkSta.almStatus	= 0;
			return;
		}
		else if(pkType != p->pkSta.type)//功控类型变化
		{
			p->pkSta.status = 0xFF;
		}
	}
	else
		p->pkSta.status = 0xFF;
//	printf("PK type %d now %d fixval %lld status %x time %x\n",pkType,nPower,nFixVal,p->pkSta.status,LLBYTE(dwRc));
	switch(p->pkSta.status)
	{
	case STS_IDLE:
		if(nPower >= nFixVal)
		{
			p->pkSta.almStatus = (1<<(7-pkType));
			p->pkSta.status = STS_ALARM;
			p->pkSta.almTime = GetMSecs()-1100;
			bAlarm = TRUE;
//			Trace("pk alm ------------ ");
		}
		else
		{
			p->pkSta.almStatus	= 0;
			bAlarm = FALSE;
			//恢复处理
			for(byNo=0;byNo<MAX_YK_NUM;byNo++)
			{
				if(byMaskLC & (1<<(byNo)))
				{
					if(p->SwStatus[byNo].pkFlag[pkType-CTRL_XDPK])
					{//判断该轮次是否该恢复
						Para[3]	= ((uint32)(GetMSecs()-p->pkSta.almTime))/1000;
						dwDelay	= pCtrl->pkParam.dwSecs_PKResume;
						if(dwDelay == 0)//缺省10分钟
							dwDelay	= 600;
//						app_Trace("pk index %d restore delay %d ------------",byNo,(uint32)(GetMSecs()-p->pkSta.almTime)/1000);
						if((uint32)(GetMSecs()-p->pkSta.almTime)/1000 >= dwDelay)
						{
							p->SwStatus[byNo].pkFlag[pkType-CTRL_XDPK] = 0;
						}
					}
				}
			}
		}
		break;
	case STS_ALARM:
		if(nPower < nFixVal)
		{
			AlmInfoWrite((uint8)(pkType|0x80),NULL,0);	//关闭告警显示
			p->pkSta.almTime = GetMSecs();
			p->pkSta.status = STS_IDLE;
			bAlarm = FALSE;
			return;
		}
		if(byMaskLC == 0)
		{//没有投入轮次的情况下只告警,5分钟告警1次
			dwSec = ((uint32)(GetMSecs()-p->pkSta.almTime))/1000;
			dwAlm = 60;
			if((dwSec < dwAlm) && bAlarm)
			{
				bAlarm = FALSE;
				p->pkSta.almStatus	= (uint8)(1<<(7-pkType));
				Para[0]	= (uint32)(nPower/1000);
				Para[1]	= (uint32)(nFixVal/1000);
				Para[2]	= 0;
				Para[3]	= 0;
				AlmInfoWrite(pkType,Para,2);
			}
			else if(dwSec > 300)
			{
				p->pkSta.status = STS_IDLE;
			}
			return;
		}
		for(byNo=0;byNo<MAX_YK_NUM;byNo++)
		{
			if( byMaskLC&(1<<byNo))
			{
				if((pfkDaemon->pSwStatus[byNo].byStatus == 0)
					||(pfkDaemon->pSwStatus[byNo].byStatus && (pfkDaemon->pSwStatus[byNo].pkFlag[pkType-CTRL_XDPK] == 0)))
				{
					p->pkSta.almStatus	= (uint8)(1<<(7-pkType));
					Para[0]	= (uint32)(nPower/1000);
					Para[1]	= (uint32)(nFixVal/1000);
					Para[2]	= byNo+1;
					Para[3]	= ((uint32)(GetMSecs()-p->pkSta.almTime))/1000;

					if(pCtrl->pkParam.dwSecs_PKJumpAlm == 0)
						dwDelay = 3*60;
					else
						dwDelay = pCtrl->pkParam.dwSecs_PKJumpAlm;
					if(dwDelay < Para[3])
						Para[3]	= 0;
					else
						Para[3]	= dwDelay - Para[3];
//					app_Trace("ctrl index %d delay %d",byNo+1,Para[3]);
					if(Para[3] == 0)
					{
						uint32 data;

						AlmInfoWrite((uint8)(pkType|0x80),NULL,0);	//关闭告警显示
						p->pkSta.almStatus	= 0;
						for(byJ=0;byJ<byNo;byJ++)
						{
							if( byMaskLC & (1<<byJ))
							{
								if(pfkDaemon->pSwStatus[byJ].pkFlag[pkType-CTRL_XDPK] == 0)
								{
									pfkDaemon->pSwStatus[byJ].pkFlag[pkType-CTRL_XDPK] = 1;
									if(pkType == CTRL_TMPK)
										pfkDaemon->pSwStatus[byJ].TMNo	= LHBYTE(dwRc);
								}
							}
						}
						pfkDaemon->pSwStatus[byNo].nPKFix		= nFixVal;
						pfkDaemon->pSwStatus[byNo].nJumpPower	= nPower;
						data = MDW(pkType,(uint8)(byNo+1),0,0);
						popInfoWrite(15,&data,180);
						if(pfkDaemon->pSwStatus[byNo].byStatus == 0)
							pfkDaemon->pSwStatus[byNo].ykStep = 0;
						pfkDaemon->pSwStatus[byNo].byStatus	= 1;
						pfkDaemon->pSwStatus[byNo].TMNo	= LHBYTE(dwRc);
						pfkDaemon->pSwStatus[byNo].jumpTime	= nowTime;
						pfkDaemon->pSwStatus[byNo].pkFlag[pkType-CTRL_XDPK] = 1;
						p->pkSta.status = STS_JUMP;
						p->pkSta.jumpTime	= GetMSecs();
						ctrl_setData(byNo,1,FALSE,TRUE);
					}
					else
					{
 						AlmInfoWrite(pkType,Para,1);
					}
					return;
				}
				else if(pfkDaemon->pSwStatus[byNo].byStatus && (pfkDaemon->pSwStatus[byNo].pkFlag[pkType-CTRL_XDPK]))
				{
					byBreakLC += 1;
				}
			}
			else
				byBreakLC += 1;
		}//for(byNo=0;byNo<MAX_YK_NUM;byNo++)
		if((byBreakLC >= byNo) && (p->pkSta.almStatus & (1<<(7-pkType))))
		{
			p->pkSta.almStatus	= 0;
		}
		break;
	case STS_JUMP://跳闸不在做延时
	default:
		p->pkSta.status	= STS_IDLE;
		p->pkSta.almStatus	= 0;
		p->pkSta.type	= pkType;
		break;
	}
}

static void _bEKDaemon(TfkDaemon *pfkDaemon)
{
	TCtrlParam *pCtrl = pGetCtrlParam();
	TCtrlData *p=pGetCtrlData();
	DLONG nFixVal,nDD,nAlmDD;
	uint32 Para[6]={0};
	uint32 nowTime = GetMSecs();
	uint32 now = GetSec();
	uint8 byAlmSwNo,byNo;
	uint8 byMaskLC;

	byMaskLC = pCtrl->ekParam.flag_BEKSw;
	if((pCtrl->ekParam.byFlag_EK&BIT1) == 0)
		p->ekSta.buyStatus = 0xFF;
	if(!ctrlReadLeftDD(&nDD))
		return ;
	switch(p->ekSta.buyStatus)
	{
	case STS_IDLE:
		if(check_bdSta())
		{//保电投入
			for(byNo=0;byNo<MAX_YK_NUM;byNo++)
			{
				if(p->ekSta.byBEKVSwStatus & (1<<(MAX_YK_NUM-byNo-1)))
				{
					ctrl_ekFixVal(CTRL_BEK,0,&nFixVal);
					if(nDD > nFixVal)
						p->ekSta.byBEKVSwStatus &= ~(1<<(MAX_YK_NUM-byNo-1));
					else
						break;
				}
			}
		}
		p->ekSta.bEkAlm = 0;
		if(!ctrl_ekAlmVal(CTRL_BEK,0,&nAlmDD))
			nAlmDD	= 0;
		printf("----- left dd is %lld alm %lld-----\n",nDD,nAlmDD);
		if(nDD >= nAlmDD)
			return;
		if(!GetEkAlmSw(pfkDaemon,CTRL_BEK,(uint8)pCtrl->ekParam.flag_BEKSw,&byAlmSwNo))
			byAlmSwNo	= 0;
		if(byAlmSwNo == 0)
			return;
		p->ekSta.buyStatus = STS_ALARM;
		p->ekSta.bEkAlm = 1;
		p->ekSta.bEkAlmTime = now;
		break;
	case STS_ALARM:
		if(!ctrl_ekAlmVal(CTRL_BEK,0,&nAlmDD))
			nAlmDD	= 0;
		if(nDD >= nAlmDD)
		{
			p->ekSta.buyStatus = STS_IDLE;
			return;
		}
		if(!ctrl_ekFixVal(CTRL_BEK,0,&nFixVal))
		{
			p->ekSta.buyStatus = STS_IDLE;
			return;
		}
		printf("----- left dd is %lld alm %lld fix %lld -----\n",nDD,nAlmDD,nFixVal);
		if(!GetEkAlmSw(pfkDaemon,CTRL_BEK,(uint8)pCtrl->ekParam.flag_BEKSw,&byAlmSwNo))
			byAlmSwNo = 0;
		if(byAlmSwNo == 0)
			return;
		if(nDD > nFixVal)
		{
//			printf("mek delay %d \n",(now-p->ekSta.bEkAlmTime));
			if((uint32)(now-p->ekSta.bEkAlmTime) < 180)
			{
				Para[0]	= (uint32)(nDD);//kwh
				Para[1]	= (uint32)(nAlmDD);
				Para[2]	= byAlmSwNo;
				AlmInfoWrite(CTRL_BEK,Para,1);
			}
			else
			{
				p->ekSta.bEkAlm = 0;
//				p->ekSta.buyStatus = 0xFF;
			}
			return;
		}
		for(byNo=0;byNo<(byAlmSwNo-1);byNo++)
		{
			if((byMaskLC & (1<<byNo)) == 0)
				continue;
			p->ekSta.byBEKVSwStatus	|= (1<<byNo);
			if(!check_bdSta())
				pfkDaemon->pSwStatus[byNo].bekFlag = 1;
		}
		if(!check_bdSta())
		{
			uint32 data;

			byNo	= byAlmSwNo-1;
			AlmInfoWrite(CTRL_BEK | 0x80,NULL,0);	//关闭告警
			data = MDW(CTRL_BEK,byAlmSwNo,0,0);
			popInfoWrite(14,&data,60);
			if(pfkDaemon->pSwStatus[byNo].byStatus == 0)
			{
				pfkDaemon->pSwStatus[byNo].ykStep	= 0;
				pfkDaemon->pSwStatus[byNo].byStatus	= 1;
				pfkDaemon->pSwStatus[byNo].jumpTime	= nowTime;
				ctrl_setData(byNo,1,FALSE,TRUE);
			}
			pfkDaemon->pSwStatus[byNo].bekFlag = 1;
			p->ekSta.bEkAlm = 0;
		}
		else
			p->ekSta.byBEKVSwStatus	|= (1<<(byAlmSwNo-1));
		p->ekSta.buyStatus	= STS_IDLE;//..否则第二轮没有告警
		break;
	default:
		p->ekSta.buyStatus	= STS_IDLE;
		p->ekSta.bEkAlm		&= ~BIT1;
		break;
	}
}

static void _swDaemon(TfkDaemon *pfkDaemon)
{//1秒钟检测1次
	TSwStatus *p=&pfkDaemon->pSwStatus[MAX_YK_NUM-1];
	TCtrlParam *pCtrl = pGetCtrlParam();
	uint32 dwRc,Tmp[4]={0};
	int64 nPower = 0;
	int64 nFixVal = 0;
	DLONG nDD,nEKFixVal;
	uint8 byI,byK,bySwNo,byPKType=0;
	uint8 byMaskLC;

	for(byI=0;byI<MAX_YK_NUM;byI++,p--)
	{
		bySwNo	= MAX_YK_NUM-byI;
		if(p->byStatus == 0)
		{//开关非跳闸状态
			continue;
		}
		if(p->ykAttr)
		{//遥控还有效
		}
		else if((pfkDaemon->swValid & (1<<(bySwNo-1))) == 0)
		{//检查功控/电控轮次是否有效
			memset(p,0,sizeof(TSwStatus));
			continue;
		}
		//月电控
		byMaskLC = pCtrl->ekParam.flag_MEKSw;
		if(p->mekFlag)
		{//检查月电控跳闸标识
			if((pCtrl->ekParam.byFlag_EK&BIT0)&&(ctrl_ekFixVal(CTRL_MEK,(uint8)(bySwNo-1),&nEKFixVal)))
			{
				ctrlReadMEKData(0,&nDD);
				if((nDD < nEKFixVal)||(!(byMaskLC & (1<<(bySwNo-1)))))
					p->mekFlag = 0;
			}
			else
				p->mekFlag = 0;
		}

		//够电控
		byMaskLC = pCtrl->ekParam.flag_BEKSw;
		if(p->bekFlag)
		{//检查购电控跳闸标识
			if((pCtrl->ekParam.byFlag_EK&BIT1)&&(ctrl_ekFixVal(CTRL_BEK,0,&nEKFixVal)))
			{
				if(ctrlReadLeftDD(&nDD))
				{
					if((nDD > nEKFixVal)||(!(byMaskLC & (1<<(bySwNo-1)))))
					{
						printf("----- check ek lc %d set flag -----\n",bySwNo);
						p->bekFlag = 0;
					}
				}
			}
			else
				p->bekFlag = 0;
		}

		memset(Tmp,0,sizeof(Tmp));
		//功控
		if((p->pkFlag[0])||(p->pkFlag[1])||(p->pkFlag[2])||(p->pkFlag[3]))
		{//以前发生过跳闸
			BOOL bRc;

			ctrlReadPQ(0,&nPower);
			bRc	= ctrl_pkFixVal(&byPKType,&nFixVal,&dwRc);
			byMaskLC = pCtrl->pkParam.byFlag_PKSw;
			if((!bRc) || ((byMaskLC & (1<<(bySwNo-1))) == 0))
			{
				p->pkFlag[0]	= 0;
				p->pkFlag[1]	= 0;
				p->pkFlag[2]	= 0;
				p->pkFlag[3]	= 0;
			}
			else
			{
				for(byK=CTRL_XDPK;byK<=CTRL_TMPK;byK++)
				{
					if((byPKType != byK)&&(p->pkFlag[byK-CTRL_XDPK]))
					{//控制类型变更，重新初始化状态
						p->pkFlag[byK-CTRL_XDPK]	= 0;
					}
				}
				if(byPKType == CTRL_TMPK)
				{
					if((LHBYTE(dwRc) != p->TMNo)||(LLBYTE(dwRc) == 0))
					{
						uint32 data = MDW(byPKType,bySwNo,0,0);

						p->pkFlag[byPKType-CTRL_XDPK] = 0;
						if(LHBYTE(dwRc) != p->TMNo)
							popInfoWrite(15,&data,60);
					}
				}
				if(nPower < nFixVal)
					Tmp[byPKType-CTRL_XDPK]	= 0;
			}
		}
		if((p->bekFlag==0)&&(p->mekFlag==0)&&(p->ykAttr == 0)
			&&(p->pkFlag[0]==0)&&(p->pkFlag[1]==0)&&(p->pkFlag[2]==0)&&(p->pkFlag[3]==0))
		{//置开关状态为闭合
			p->byStatus	= 0;
		}
		else if(p->pkFlag[0] || p->pkFlag[1] || p->pkFlag[2] || p->pkFlag[3])
		{//检查
			if((p->pkFlag[0] == Tmp[0]) && (p->pkFlag[1] == Tmp[1])
				&& (p->pkFlag[2] == Tmp[2]) && (p->pkFlag[3] == Tmp[3]))
			{//在所有功率均小于定值时不再输出跳闸信号
				p->disConJump	= 1;
			}
			else
			{
				p->disConJump	= 0;
			}
		}
	}
}


static void _checkCtrl(TfkDaemon *pApp)
{
	uint8 i;//,ackData,clrData=0;
	TCtrlParam *p=pGetCtrlParam();
	uint32 nowTime=GetMSecs();
	BOOL bYk = TRUE,bCtrl=FALSE;

	//保电状态下不做开关补跳检查
	for(i=0;i<MAX_YK_NUM;i++)
	{
		if(pApp->pSwStatus[i].byStatus)
		{
			bYk = TRUE;
			bCtrl = FALSE;
			if(pApp->Yk[i].bValid)
			{//遥控状态
				if((pApp->pSwStatus[i].bekFlag)//购电控
					||(pApp->pSwStatus[i].mekFlag)//月电控
					||(pApp->pSwStatus[i].pkFlag[0])//临时限电
					||(pApp->pSwStatus[i].pkFlag[1])//厂休控
					||(pApp->pSwStatus[i].pkFlag[2]))//时段控
				{
					bCtrl = TRUE;
				}
				if(pApp->pSwStatus[i].ykAttr)
				{//遥控状态
					if(p->commParam.wMins_YKTime)
					{//遥控有效，且有允许合闸时间
						if((uint32)(nowTime - pApp->pSwStatus[i].ykAckTime) >= (uint32)(p->commParam.wMins_YKTime*60*1000))
						{//允许合闸
							app_Trace("index %d yun xv he zha ...",i);
							pApp->pSwStatus[i].ykAttr = 0;
							if(!bCtrl)//没有其他控制
								pApp->pSwStatus[i].byStatus = 0;
							pApp->ykSwStatus	&= ~(1<<i);
						}
					}
				}
				else
					bYk = FALSE;
			}
			else
				bYk = FALSE;
			if((uint32)(nowTime-pApp->pSwStatus[i].jumpTime) >= 60000)
			{
//				Trace("yk no %d time %d - %d = %d",i,nowTime,pApp->pSwStatus[i].jumpTime,nowTime-pApp->pSwStatus[i].jumpTime);
				pApp->pSwStatus[i].jumpTime = nowTime;
				if(pApp->pSwStatus[i].disConJump)
					pApp->pSwStatus[i].disConJump= 0;
				else
				{
					if(check_bdSta())
						continue;//预防一下，防止保电状态下跳闸
					ctrl_setData(i,1,bYk,FALSE);
				}
			}
// 			else
// 				continue;
			if(pApp->lastCtrlData[i] != 0x5A)
				pApp->lastCtrlData[i] = 0x5A;
		}
		else
		{
			if(pApp->lastCtrlData[i] == 0x5A)
			{//需要清除
				ctrl_setData(i,0,bYk,FALSE);
				pApp->lastCtrlData[i] = 0xA5;
			}
		}
	}
}

static void _ctrlDaemon(void)
{
	TfkDaemon *pfkDaemon	= (TfkDaemon *)os_GethApp();
	TCtrlParam *pCtrl = pGetCtrlParam();
	uint8 i;
	uint32 swValid=0;

	//1.保电检查
	if(check_bdSta())
	{//保电状态下清空开关数据
		TCtrlData *p= pGetCtrlData();

		pfkDaemon->ykSwStatus = 0;
		for (i=0;i<MAX_YK_NUM;i++)
		{
			if(pfkDaemon->pSwStatus[i].byStatus)
			{
				pfkDaemon->pSwStatus[i].byStatus = 0;
				pfkDaemon->pSwStatus[i].ykAttr = 0;
				pfkDaemon->pSwStatus[i].pkFlag[0] = 0;
				pfkDaemon->pSwStatus[i].pkFlag[1] = 0;
				pfkDaemon->pSwStatus[i].pkFlag[2] = 0;
				pfkDaemon->pSwStatus[i].pkFlag[3] = 0;
				pfkDaemon->pSwStatus[i].bekFlag = 0;
				pfkDaemon->pSwStatus[i].mekFlag = 0;
			}
		}
		p->pkSta.status = 0;
		p->ekSta.monStatus = 0;
		p->ekSta.buyStatus = 0;
	}
	else
	{//2.遥控执行
		for(i=0;i<MAX_YK_NUM;i++)
		{
			if(!pfkDaemon->Yk[i].bValid)
				continue;
			if(pfkDaemon->ykSwStatus & (1<<i))
			{
				if(_ykDaemon(pfkDaemon,(uint8)(i+1)))
					pfkDaemon->ykSwStatus &= ~(1<<i);
			}
		}
		//3.月电控+攻控
		swValid |= pCtrl->ekParam.flag_MEKSw;
		_mEkDaemon(pfkDaemon);
		swValid |= pCtrl->pkParam.byFlag_PKSw;
		_pkDaemon(pfkDaemon);
	}
	//4.购电控
	if(ctrl_valid(CTRL_EK)&&(pCtrl->ekParam.byFlag_EK&BIT1))
	{
		swValid |= pCtrl->ekParam.flag_BEKSw;
		_bEKDaemon(pfkDaemon);
	}
	//5、开关状态复归检查
	pfkDaemon->swValid	= swValid;
	_swDaemon(pfkDaemon);
}

static void _fkDaemon(uint32 dwTimeID)
{
	TfkDaemon *pfkDaemon	= (TfkDaemon *)os_GethApp();

	if(dwTimeID == TIMER_USER)
	{//1秒定时任务（处理控制相关）
		#ifdef FUNC_NEW_BD
		_checkDaemon();
		#else
		_bdDaemon();
		#endif
		_ctrlDaemon();
	}
	else
	{//检查端口状态
		_checkCtrl(pfkDaemon);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _IsUnderEnergyCtrl
//	函数功能 : 判断该轮次是否正在执行电控
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2022年10月29日
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
static BOOL _IsUnderEnergyCtrl(TfkDaemon *pfkDaemon,uint8 bySwitchNo)
{
	TCtrlParam *p = pGetCtrlParam();

	if(check_bdSta())
		return FALSE;
	if(!ctrl_valid(CTRL_EK))
		return FALSE;
	if(p->ekParam.byFlag_EK&BIT1)
	{//购电控单元有效且投入
		if(p->ekParam.flag_BEKSw&(1<<bySwitchNo))
		{
			if(pfkDaemon->pSwStatus[bySwitchNo].bekFlag)
				return TRUE;
		}
	}
	else if(p->ekParam.byFlag_EK&BIT0)
	{//月电控
		if(p->ekParam.flag_MEKSw&(1<<bySwitchNo))
		{
			if(pfkDaemon->pSwStatus[bySwitchNo].mekFlag)
				return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _IsUnderPowerCtrl
//	函数功能 : 判断该轮次是否正在执行功控
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2022年10月29日
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
static BOOL _IsUnderPowerCtrl(TfkDaemon *pfkDaemon,uint8 bySwitchNo)
{
	TCtrlParam *p = pGetCtrlParam();
	uint8 byType;
	uint32 dwRc;
	int64 nFixVal;

	if(check_bdSta())
		return FALSE;
	if(!ctrl_valid(CTRL_PK))
		return FALSE;

	if(p->pkParam.byFlag_PK&0xF)
	{
		if(ctrl_pkFixVal(&byType,&nFixVal,&dwRc))
		{
			if(p->pkParam.byFlag_PKSw&(1<<bySwitchNo))
			{
				if(pfkDaemon->pSwStatus[bySwitchNo].pkFlag[byType-CTRL_XDPK])
					return TRUE;
			}
		}
	}
	return FALSE;
}

static BOOL _IsUnderPKEK(TfkDaemon *pfkDaemon,uint8 bySwitchNo)
{
	BOOL bRc1=FALSE;
	BOOL bRc2 = FALSE;

	bRc1 = _IsUnderEnergyCtrl(pfkDaemon,bySwitchNo);
	bRc2 = _IsUnderPowerCtrl(pfkDaemon,bySwitchNo);
	if(bRc1 || bRc2)
		return TRUE;
	else
		return FALSE;
}

static void _fkOnMessage(void)
{
TfkDaemon *pfkDaemon;
TMsg msg;
uint8 bySwNo;
uint32 data;

	while(os_msgRec(&msg))
	{
		switch(msg.dwMsgID)
		{
		case MSG_CTRL_OPEN: //遥控跳闸
			bySwNo   = (uint8)((msg.adwArgs[0]&0x7F)-1);
			if(bySwNo < MAX_YK_NUM)
			{
				pfkDaemon		= (TfkDaemon *)os_GethApp();
				if((pfkDaemon->ykSwStatus & (1<<bySwNo)) == 0)
				{
					pfkDaemon->ykSwStatus |= 1<<bySwNo;
					pfkDaemon->Yk[bySwNo].dwTime= GetMSecs();
					pfkDaemon->Yk[bySwNo].bValid = TRUE;
				}
			}
			break;
		case MSG_CTRL_CLOSE: //遥控合闸
			bySwNo   = (uint8)(msg.adwArgs[0]-1);
			if(bySwNo < MAX_YK_NUM)
			{
				pfkDaemon		= (TfkDaemon *)os_GethApp();
				if(pfkDaemon->pSwStatus[bySwNo].byStatus&&(!_IsUnderPKEK(pfkDaemon,bySwNo)))
				{
					pfkDaemon->ykSwStatus	&= ~(1<<bySwNo);
					pfkDaemon->pSwStatus[bySwNo].ykAttr	= 0;
					pfkDaemon->pSwStatus[bySwNo].byStatus	= 0;
					pfkDaemon->pSwStatus[bySwNo].ykStep	= 0;
					pfkDaemon->Yk[bySwNo].dwTime= GetMSecs();
					mpCSGWriteCtrlEvent(0,1);
				}
				else
				{
					pfkDaemon->ykSwStatus	&= ~(1<<bySwNo);
					pfkDaemon->pSwStatus[bySwNo].ykAttr	= 0;
				}
			}
			data = bySwNo+1;
			popInfoWrite(13,&data,180);
			ctrl_setData(bySwNo,0,TRUE,TRUE);
			pfkDaemon->lastCtrlData[bySwNo] = 0xA5;
			break;
		}
	}
}

static BOOL _CtrlInit(HPARA hArg)
{
	TCtrlData *p=pGetCtrlData();
	TfkDaemon *pfkDaemon;
	uint8 i;

	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_fkDaemon);
	os_OnCommand(MCMD_ONMESSAGE, _fkOnMessage);
	os_SetTimer(TIMER_USER,TIMER_USER);//1秒一次
	os_SetTimer(TIMER_CTRL,TIMER_CTRL);//20ms秒一次
	pfkDaemon	= (TfkDaemon *)os_GethApp();

	pfkDaemon->pSwStatus = p->SwStatus;
	gpfkDaemon = pfkDaemon;

	//初始化开关状态
	for(i=0;i<MAX_YK_NUM;i++)
	{
		if(pfkDaemon->pSwStatus[i].byStatus&&(!check_bdSta()))
			pfkDaemon->lastCtrlData[i] = 0x5A;
		else
			pfkDaemon->lastCtrlData[i] = 0xA5;
	}
	#ifndef FUNC_NEW_BD
	_bdDaemon();
	#endif
	return TRUE;
}

void TK_Ctrl(HPARA hArg)
{
    StdTaskEntry(_CtrlInit,0, sizeof(TfkDaemon));
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_ClrYK
//	函数功能 : 遥控合闸
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年9月23日
//	返 回 值 : BOOL
//	参数说明 : uint8 bySwNo
///////////////////////////////////////////////////////////////
BOOL sys_ClrYK(uint8 bySwNo)
{
#if(MAX_YK_NUM)
	TMsg msg;
	uint8 lcNo = switchSw2Lc(bySwNo);

	if(lcNo > MAX_YK_NUM)
		return FALSE;
	msg.dwSTKID = (size_t)os_GethTask();
	msg.dwMsgID = MSG_CTRL_CLOSE;
	msg.adwArgs[0] = lcNo;
	return os_msgPost(os_GethTaskByName(NAME_TASK_CTRL), &msg);
#else
	return FALSE;
#endif
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_SetYK
//	函数功能 : 遥控跳闸
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2016年11月30日
//	返 回 值 : BOOL
//	参数说明 : uint8 bySwNo,
///////////////////////////////////////////////////////////////
BOOL sys_SetYK(uint8 bySwNo)
{
#if(MAX_YK_NUM)
	TMsg msg;
	uint8 lcNo = switchSw2Lc(bySwNo);

	if(lcNo > MAX_YK_NUM)
		return FALSE;
	//保电状态不接收
	if(check_bdSta())
		return FALSE;
	msg.dwSTKID = (size_t)os_GethTask();
	msg.dwMsgID = MSG_CTRL_OPEN;
	msg.adwArgs[0] = lcNo;
	return os_msgPost(os_GethTaskByName(NAME_TASK_CTRL), &msg);
#else
	return FALSE;
#endif
}
#endif
