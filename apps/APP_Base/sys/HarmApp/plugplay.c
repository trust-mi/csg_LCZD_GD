#include "app_base.h"
#include "plugplay.h"
#ifdef PEE_DEEP_APP

extern BOOL router_setParam(uint8 afn,uint32 dataId,uint8 *buf,uint8 len);

static TPlugData gplugData={0};

static TPlugData *pGetPlug(void)
{
	return &gplugData;
}

//初始化
void plug_init(void)
{
	memset(&gplugData,0,sizeof(TPlugData));
	gplugData.inter = 1*60;		//默认拓扑间隔为2分钟
	gplugData.dealId = 0xFFFF;
}

//插入
static BOOL _plug_addFile(uint8 *addr)
{
	TPlugData *p = pGetPlug();
	uint16 i;

	app_Trace("addfile %02X%02X%02X%02X%02X%02X",addr[0],addr[1],addr[2],addr[3],addr[4],addr[5]);
	//查找是否存在
	for (i=0;i<MAX_PLUG_NUM;i++)
	{
		if(p->plugInfo[i].valid)
		{
			if(memcmp(p->plugInfo[i].addr,addr,6) == 0)
				return TRUE;
		}
	}
	
	//查找空闲位置
	for(i=0;i<MAX_PLUG_NUM;i++)
	{
		if(p->plugInfo[i].valid == 0)
		{
			memset(&p->plugInfo[i],0,sizeof(TPlInfo));
			p->plugInfo[i].valid = 1;
			memcpy(p->plugInfo[i].addr,addr,6);
			return TRUE;
		}
	}
	return FALSE;
}

void ondeal_plug_event(uint16 datalen,uint8 *pBuf)
{
	uint8 i,num;
	uint16 len=0;
	
	num = pBuf[0];
	len++;
	for (i=0;i<num;i++)
	{
		InvertBuf(6,&pBuf[len]);
		_plug_addFile(&pBuf[len]);
		len+=6;
	}
}

BOOL ondeal_plugCtrl(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
    switch(dataid)
	{
	case 0xE18000A0: //添加黑名单节点
	case 0xE18000A1: //删除黑名单节点
		{
			uint16 i,step=0,num,group;
			uint8 buf[20*6+1];
			uint32 ccoId;
			uint8 len;

			if(dataid == 0xE18000A0)
				ccoId = 0xE80204A1;
			else
				ccoId = 0xE80204A2;
			num = MW(pData[1],pData[0]);
			pData+=2;
			group = (num+19)/20;
			for (i=0;i<group;i++,step++)
			{
				if(num >= (step+1)*20)
				{
					buf[0] = 20;
					memcpy(&buf[1],pData,6*20);
					len = 6*20+1;
					pData+=6*20;
				}
				else
				{
					buf[0] = (num-step*20);
					memcpy(&buf[1],pData,6*buf[0]);
					len = 6*buf[0]+1;
					pData+=6*buf[0];
				}
				router_setParam(0x04,ccoId,buf,len);
			}
		}
		break;
	case 0xE00012A0: //终端即装即采功能控制
		router_setParam(0x04,0xE80204A0,&pData[0],1);
		break;
	}
	return TRUE;
}

static void _plug_dealFile(uint16 id)
{
	TPlugData *p = pGetPlug();
	
	if(id >= MAX_PLUG_NUM)
		return;
	memset(&p->plugInfo[id],0,sizeof(TPlInfo));
}

static uint16 _plug_getNext(void)
{
	TPlugData *p = pGetPlug();
	uint16 i;
	
	if(p->dealId >= MAX_PLUG_NUM)
		p->dealId = 0;
	for (i=p->dealId;i<MAX_PLUG_NUM;i++)
	{
		if(p->plugInfo[i].valid)
			return i;
	}
	return 0xFFFF;
}

//设置数据
void plug_freshData(uint16 id,uint8 step,HPARA hData)
{
	TPlugData *p = pGetPlug();
	TPlInfo *pInfo;
	
	if(id>=MAX_PLUG_NUM)
		return;
	pInfo = &p->plugInfo[id];
	if(step == 0)
	{//相位信息
		pInfo->phase = *(uint16 *)hData;
	}
	else if(step == 1)
	{//父节点
		memcpy(pInfo->father,hData,6);
	}
	else if(step == 2)
	{//拓扑时间
		pInfo->topoTime = *(uint32 *)hData;
	}
	else if(step == 3)
	{//台区识别情况
		pInfo->status = *(uint8 *)hData;
	}
}

static void _deal_plugAlm(void)
{
	TPlugData *p = pGetPlug();
	TPlInfo *pInfo;

	if(p->dealId>=MAX_PLUG_NUM)
		return;
	pInfo = &p->plugInfo[p->dealId];
	mpCSGWriteAlmARD9A(0x9A,pInfo->addr,pInfo->phase,pInfo->status,pInfo->father,0,0,0);
}

static BOOL _plug_step(void)
{
	TPlugData *p = pGetPlug();
	uint32 nowTime = GetMSecs();

	app_Trace("deal step %d",p->step);
	switch(p->step)
	{
	case 0: //发特征电流
		if(1)
		{//向设备发布特征电流
			p->step++;
		}
		break;
	case 1: //获取结果
		{
			if(1)
			{//收到确认
				p->step++;
				p->lastTopoTime = nowTime;
			}			
		}
		break;
	case 2: //等待
		{
			if((uint32)(nowTime - p->lastTopoTime) > (uint32)(p->inter*1000))
				p->step++;
		}
		break;
	case 3: //获取记录
		{
			//发送 to do set flag
			p->step++;
		}
		break;
	case 4: //解析记录
		{
			//外置设备搜索结果，模组不需要
			p->step++;
		}
		break;
	case 5: //分析结果
		{
			uint8 father[6];
			uint16 phase = 0x0004;
			uint8 status = 0x03;

			//模拟数据
			father[5] = 0xFE;
			father[4] = 0xFE;
			father[3] = 0xFE;
			father[2] = 0xFE;
			father[1] = 0xFE;
			father[0] = 00;
			plug_freshData(p->dealId,1,(HPARA)father);

			plug_freshData(p->dealId,0,(HPARA)&phase);

			plug_freshData(p->dealId,3,(HPARA)&status);
			_deal_plugAlm();
			p->step++;
		}
		break;
	default:
		_plug_dealFile(p->dealId);
		p->step = 0xFF;
		return FALSE;
	}
	return TRUE;
}

//检查
void plug_demo(void)
{
	TPlugData *p = pGetPlug();
	uint8 valid;

	if(!sys_getPlugPlay(&valid))
		return;
	if(valid == 0)
		return;
	if(p->dealId == 0xFFFF)
	{
		p->dealId = _plug_getNext();
		if(p->dealId != 0xFFFF)
		{
			p->step = 0;
			app_Trace("start deal index %d",p->dealId);
		}
	}
	else
	{
		if(!_plug_step())
		{
			p->dealId = _plug_getNext();
			p->step = 0;
		}
	}
}

#endif
