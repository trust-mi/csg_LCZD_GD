///////////////////////////////////////////////////////////////
//	文 件 名 : flexible.c
//	文件功能 : 负荷柔性控制
//	作    者 : 张东
//	创建时间 : 2025年10月06日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "flexible.h"
#include "northFunc.h"

static TFBData gflexible;

extern void csgWriteAlm(uint16 wMPNo,TCsgAlm *pAlm);

static HPARA hGetFleData(void)
{
	return &gflexible.proInfo;
}

static void _load_mpInfo(void)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	uint8 buf[(FLEXIBLE_MP_NUM+1)*2];
	uint16 num,len,i;

	if(sys_CSGxxParaRead(0,0xE0020204,buf,sizeof(buf)))
	{
		num = WBcd2Bin(MW(buf[1],buf[0]));
		num = min(num,FLEXIBLE_MP_NUM);
		len = 2;
		pInfo->moniNum = num;
//		app_Trace("ctrl mp num %d",num);
		for (i=0;i<num;i++)
		{
			pInfo->devInfo[i].valid |= BIT0;
			pInfo->devInfo[i].moniMp = WBcd2Bin(MW(buf[len+1],buf[len]));
			len+=2;
		}
	}
	if(sys_CSGxxParaRead(0,0xE0020205,buf,sizeof(buf)))
	{//监控设备测点
		num = WBcd2Bin(MW(buf[1],buf[0]));
		num = min(num,FLEXIBLE_MP_NUM);
		len = 2;
		pInfo->ctrlNum = num;
//		app_Trace("caiji mp num %d",num);
		for (i=0;i<num;i++)
		{
			pInfo->devInfo[i].valid |= BIT1;
			pInfo->devInfo[i].ctrlMp = WBcd2Bin(MW(buf[len+1],buf[len]));
			len+=2;
		}
	}
}

//初始化
void flexible_init(void)
{
	memset(&gflexible,0,sizeof(gflexible));
	_load_mpInfo();
}

//组南向控制报文
static uint8 _make_ctrlNx(uint8 type,uint8 key,uint32 vTime,uint32 setTime,uint32 value,uint8 *buf)
{
	TTime tTime;
	uint8 len = 0;

	if(type == FLEXIBLE_TYPE_MAX)
	{
		buf[len++] = key;
		//R2保留
		buf[len++] = 0;
	}
	else
	{//N1=5AH代表柔性负荷设备调控命令
		buf[len++] = 0x5A;
		//N2为设备类型(01空调;02充电桩;03基站)
		if(type == FLEXIBLE_TYPE_CP)
			buf[len++] = 0x02;
		else if(type == FLEXIBLE_TYPE_ARI)
			buf[len++] = 0x01;
		else if(type == FLEXIBLE_TYPE_BS)
			buf[len++] = 0x03;
		else
			buf[len++] = key;
	}
	//N3~N8 代表命令有效截止时间
	setTime += vTime;
	Sec2Time(setTime,&tTime);
	buf[len++] = Bin2Bcd(tTime.Sec);
	buf[len++] = Bin2Bcd(tTime.Min);
	buf[len++] = Bin2Bcd(tTime.Hour);
	buf[len++] = Bin2Bcd(tTime.Day);
	buf[len++] = Bin2Bcd(tTime.Mon);
	buf[len++] = Bin2Bcd((uint8)(tTime.wYear-2000));
	
	if(type == FLEXIBLE_TYPE_ARI)
	{//当N2=01时，N9为工作模式参数(数据格式为 NN)，N10~N11 为温度设定点(数据格式为 NNN.N,单位：℃)，
		buf[len++] = key;//空调工作模式为：自动(1)；制冷(2)，除湿(3)，制热(4) ，送风(5)，自动除湿(6)，手动除湿(7)
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
	}
	else if(type == FLEXIBLE_TYPE_CP)
	{//当N2=02时，N9为枪号，N10~N13为限定功率（单位kW，格式NNNN.NNNN）
		buf[len++] = key;
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
		buf[len++] = HLBYTE(value);
		buf[len++] = HHBYTE(value);
	}
	else if(type == FLEXIBLE_TYPE_BS)
	{//当N2=03时，N9~10为蓄电池阈值电压下限(单位V，格式NNN.N)
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
	}
	return len;
}

static BOOL _flexible_alm(uint16 mpno,uint32 fn)
{
	TCsgAlm Alm;

	if((fn == 0xE0001100)||(fn == 0xE0001101)
		||(fn == 0xE0001105)||(fn == 0xE0001106))
	{
		memset(&Alm,0,sizeof(TCsgAlm));
		Alm.Head.byStatus	= 1;
		Alm.Head.dwTime		= GetSec();
		Alm.Head.wMPNo		= mpno;
		Alm.Head.byType		= 12;
		Alm.Head.byAlmNo		= 0x3C;
		Alm.Ard.Ard12.wStatus	= 0;
		csgWriteAlm(mpno,&Alm);
		return TRUE;
	}
	return FALSE;
}

static void _flexible_event(uint16 mpno,uint32 fn)
{
	uint8 type;
	
	if((fn == 0xE0001100)||(fn == 0xE0001105)) //拉闸
		type = 0;
	else if((fn == 0xE0001101)||(fn == 0xE0001106)) //合闸
		type = 1;
	else if(fn == 0xE0001102) //保电
		type = 2;
	else if(fn == 0xE0001103)//保电解除
		type = 3;
	else
		return;
	mpCSGWriteCtrlEvent(mpno,type);
}

//执行任务
static BOOL _flexible_parseCtrl(uint16 mpno,uint32 fn,uint8 *buf)
{
	uint8 data[32];
	uint32 dataId = 0,hash,value;
	uint16 dataLen;
	uint8 addr[6],type,key=0,vTime=0;
	int iRc;
	
	//1、对比地址
	if(csg_mp_info(mpno,addr,NULL,NULL))
	{
		if(memcmp(addr,buf,6))
			return FALSE;
	}
	else
		return FALSE;
	switch(fn)
	{
	case 0xE0001211: //空调遥控设置制冷温值
		if(!csg_mp_checkAttr(mpno,FLEXIBLE_ATTR_ARI))
			return FALSE;
		dataId = 0x08000401;
		type = FLEXIBLE_TYPE_ARI;
		key = 0; //空调时为0
		value = (MDW(0,0,buf[15],buf[14]));
		break;
	case 0xE0001212: //空调遥控设置制热温值
		if(!csg_mp_checkAttr(mpno,FLEXIBLE_ATTR_ARI))
			return FALSE;
		dataId = 0x08000402;
		type = FLEXIBLE_TYPE_ARI;
		key = 0; //空调时为0
		value = MDW(0,0,buf[15],buf[14]);
		break;
	case 0xE0001214: //充电桩设置限制功率值
		if(!csg_mp_checkAttr(mpno,FLEXIBLE_ATTR_CP))
			return FALSE;
		dataId = 0x08050000;
		type = FLEXIBLE_TYPE_CP;
		value = MDW(buf[17],buf[16],buf[15],buf[14]);
		key = buf[18];
		break;
	case 0xE0001105:
	case 0xE0001100:
		dataId = 0xFFFFFFFF;
		type = FLEXIBLE_TYPE_MAX;
		key = 0x1A;
		vTime = Bcd2Bin(buf[14]);
		break;
	case 0xE0001106:
	case 0xE0001101:
		dataId = 0xFFFFFFFF;
		type = FLEXIBLE_TYPE_MAX;
		if(buf[15])
			key = 0x1C;
		else
			key = 0x1B;
		vTime = Bcd2Bin(buf[14]);
		break;
	case 0xE0001102:
		dataId = 0xFFFFFFFF;
		type = FLEXIBLE_TYPE_MAX;
		key = 0x3A;
		vTime = Bcd2Bin(buf[14]);
		break;
	case 0xE0001103:
		dataId = 0xFFFFFFFF;
		type = FLEXIBLE_TYPE_MAX;
		key = 0x3B;
		vTime = Bcd2Bin(buf[14]);
		break;
	default:
		return FALSE;
	}
	memcpy(data,&buf[6],8);
	InvertBuf(4,data);
	dataLen = 8;
	dataLen += _make_ctrlNx(type,key,(uint32)(vTime*60),GetSec(),value,&data[dataLen]);
	iRc = north_send(mpno,dataId,0,data,dataLen,&hash);
	if(iRc == 0)
	{//等待3秒
		TNorthInfo northInfo;
		
		make_ctrl_info(&northInfo,NORTH_TYPE_FLEXIBLE,mpno,0);
		if(north_revc(&northInfo,hash,FLEXIBLE_DELAY_TIME,NULL) == 0)
		{
			_flexible_event(mpno,fn);
			return TRUE;
		}
		else
			return _flexible_alm(mpno,fn);
	}
	return FALSE;
}

//指控方案
BOOL ondeal_flexibleCtrl(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	switch(dataid)
	{
	case 0xE0001211: 
	case 0xE0001212: 
	case 0xE0001214:

	case 0xE0001100:
	case 0xE0001101:
	case 0xE0001102:
	case 0xE0001103:
	case 0xE0001105:
	case 0xE0001106:
		return _flexible_parseCtrl(mNo,dataid,pData);
	}
	return TRUE;
}

//获取任务数据
static BOOL _flexible_getTask(uint8 type,TFBTask *pTask)
{
	uint32 dataId;
	uint8 buf[15];

	if(type == FLEXIBLE_TYPE_CP)
		dataId = 0xE0020201;
	else if(type == FLEXIBLE_TYPE_ARI)
		dataId = 0xE0020202;
	else if(type == FLEXIBLE_TYPE_BS)
		dataId = 0xE0020203;
	else
		return FALSE;
	if(sys_CSGxxParaRead(0,dataId,buf,15))
	{
		pTask->valid = buf[0];
		pTask->msds = MW(Bcd2Bin(buf[2]),Bcd2Bin(buf[1]));
		pTask->mede = MW(Bcd2Bin(buf[4]),Bcd2Bin(buf[3]));
		memcpy(pTask->info,&buf[5],5);
		pTask->hhmm = MW(Bcd2Bin(buf[11]),Bcd2Bin(buf[10]));
		pTask->aTime= MW(Bcd2Bin(buf[13]),Bcd2Bin(buf[12]));
		return TRUE;
	}
	return FALSE;
}

static void _flexible_stopTask(uint8 ctrlType)
{
	uint32 dataId;
	uint8 buf[15];
	
	if(ctrlType == FLEXIBLE_TYPE_CP)
		dataId = 0xE0020201;
	else if(ctrlType == FLEXIBLE_TYPE_ARI)
		dataId = 0xE0020202;
	else if(ctrlType == FLEXIBLE_TYPE_BS)
		dataId = 0xE0020203;
	else
		return ;
	app_Trace("task %d finish ",ctrlType);
	if(sys_CSGxxParaRead(0,dataId,buf,15))
	{
		buf[0] = 0;
		sys_CSGxxParaWrite(0,dataId,buf,14);
	}
}

static BOOL _flexible_inter(TFBInfo *pInfo,uint8 *Info,uint16 hhmm)
{
	uint32 monDay=MDW(Info[3],Info[2],Info[1],Info[0]);
	TTime tTime,lastTime;
	uint32 nowTime;
	uint16 nowhm;
	uint8 TI=Info[4];
	uint8 N0=Info[0];
	uint8 week;
	
	GetTime(&tTime);
	nowTime = Time2Min(&tTime)/1440;
	nowhm = MW(tTime.Hour,tTime.Min);
	Min2Time(pInfo->lastTime,&lastTime);
	if(TI == 4)
	{//日
		if((uint32)(nowTime-pInfo->lastTime/1440) >= N0)
		{
			if(nowhm>=hhmm)
				return TRUE;
		}
	}
	else if(TI == 5)
	{//月
		if((monDay&(1<<(tTime.Day-1)))&&((tTime.wYear*12+tTime.Mon)!=(lastTime.wYear*12+lastTime.Mon)))
		{
			if(nowhm >= hhmm)
				return TRUE;
		}
	}
	else if(TI == 6)
	{//周
		week = GetWeek(&tTime);
		if((N0&(1<<week))&&(week!=GetWeek(&lastTime)))
		{
			if(nowhm>=hhmm)
				return TRUE;
		}
	}
	return FALSE;
}

//检查任务是否需要执行
static BOOL _flexible_exec(TFBTask *pTask)
{	
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	TTime tTime;
	uint16 nowhm;

	if(pTask->valid == 0)
		return FALSE;
	GetTime(&tTime);
	nowhm = MW(tTime.Hour,tTime.Min);
	if(((pTask->msds > pTask->mede)&&((nowhm >= pTask->msds)||(nowhm <= pTask->mede)))
		||((pTask->msds < pTask->mede)&&((nowhm >= pTask->msds)&&(nowhm <= pTask->mede)))
		)
	{
		if(pInfo->lastTime == 0)
			return TRUE;
		else if(_flexible_inter(pInfo,pTask->info,pTask->hhmm))
			return TRUE;
	}
	else if(pTask->msds == pTask->mede)
	{
		if(nowhm >= pTask->hhmm)
			return TRUE;
	}
	return FALSE;
}


//刷新数据
void flexible_setData(uint16 index,uint8 id,uint32 value)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();

	if(NULL == pInfo)
		return;
	if((id >= FLEXIBLE_DATA_NUM)||(index >= FLEXIBLE_MP_NUM))
		return;
	pInfo->devInfo[index].data[id] = value;
	pInfo->devInfo[index].dataValid[id/8] |= (1<<(id%8));
	app_Trace("ctrl index %d id %d data %d",index,id,value);
}

//读取数据
BOOL flexible_getData(uint16 index,uint8 id,uint32 *value)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	
	if((NULL == pInfo)||(NULL == value))
		return FALSE;
	if((id >= FLEXIBLE_DATA_NUM)||(index >= FLEXIBLE_MP_NUM))
		return FALSE;
	*value = pInfo->devInfo[index].data[id];
	return ((pInfo->devInfo[index].dataValid[id/8] & (1<<(id%8))) != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : 读取设备状态
//	函数功能 : 保存测量点当前电量数据
//	处理过程 :
//	备    注 : 
//	作    者 : 张东
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : TFBInfo *pInfo,
//				uint8 model 0-监控设备，1-调控设备
//				uint8 type 监控设备 0-
//						   调控设备 0-开机状态，1-工作模式
///////////////////////////////////////////////////////////////
//获取空调开机0-开机状态，1-工作模式,2-最高，3-最低，4-当前温度
static int _step_ctrlDev_air(uint8 ctrlType,TFBInfo *pInfo,uint8 id)
{
	uint16 minStep = pInfo->ctrlNum;
	uint32 dataId,value;

	for (;pInfo->step_b < minStep;pInfo->step_b++)
	{
		if(id == 0)
			dataId = 0x08000201;
		else
		{
			//1.先判断有无开机
			if(flexible_getData(pInfo->step_b,0,&value))
			{
				if(value != 1)
					continue;
			}
			if(id == 1)
				dataId = 0x08000301;
			else if((id == 2)||(id == 3))
			{//查看工作模式
				if(flexible_getData(pInfo->step_b,1,&value))
				{
					if(value == 2) 
					{//制冷
						if(id == 2)	//最高制冷温度
							dataId = 0x08000501;
						else			//最低制冷温度
							dataId = 0x08000502;
					}
					else if(value == 4)
					{//制热
						if(id == 2)	//最高制热温度
							dataId = 0x08000503;
						else		//最低制热温度
							dataId = 0x08000504;
					}
					else //其他模式
						continue;
				}	
			}
			else if(id == 4)
			{
				if(flexible_getData(pInfo->step_b,1,&value))
				{
					if(value == 2) 
					{//制冷设置温度
						dataId = 0x08000401;
					}
					else if(value == 4)
					{//制热设置温度
						dataId = 0x08000402;
					}
					else //其他模式
						continue;
				}
			}
			else 
				continue;
		}
		if(pInfo->devInfo[pInfo->step_b].valid&BIT1)
		{//调控设备
			if(north_send(pInfo->devInfo[pInfo->step_b].ctrlMp,dataId,0,NULL,0,&pInfo->hash) == 0)
			{//等待3秒
				TNorthInfo northInfo;
				
				make_ctrl_info(&northInfo,NORTH_TYPE_FLEXIBLE,pInfo->devInfo[pInfo->step_b].ctrlMp,pInfo->step_b);
				north_revc(&northInfo,pInfo->hash,FLEXIBLE_DELAY_TIME,NULL);
			}
			pInfo->step_b++;
			break;
		}
	}
	if(pInfo->step_b >= minStep)
		return -1;
	return 0;
}

static int _step_moniDev_air(uint8 ctrlType,TFBInfo *pInfo,uint8 id)
{
	uint16 minStep = pInfo->moniNum;
	uint32 dataId;
	
	for (;pInfo->step_b<minStep;pInfo->step_b++)
	{
		if(id == 0)	//功率
			dataId = 0x02030000;
		else
			continue;
		if(pInfo->devInfo[pInfo->step_b].valid&BIT0)
		{//调控设备
			if(north_send(pInfo->devInfo[pInfo->step_b].moniMp,dataId,0,NULL,0,&pInfo->hash) == 0)
			{//等待3秒
				TNorthInfo northInfo;
				
				make_ctrl_info(&northInfo,NORTH_TYPE_FLEXIBLE,pInfo->devInfo[pInfo->step_b].moniMp,pInfo->step_b);
				north_revc(&northInfo,pInfo->hash,FLEXIBLE_DELAY_TIME,NULL);
			}
			pInfo->step_b++;
			break;
		}
	}
	if(pInfo->step_b >= minStep)
		return -1;
	return 0;
}

//0-调控设备，1-监测设备
static BOOL _deal_composite(uint8 ctrlType,TFBInfo *pInfo,uint8 devType,uint8 index)
{
	BOOL bNext=FALSE;
	
	switch(ctrlType)
	{
	case FLEXIBLE_TYPE_ARI:
		if(devType == FLEXIBLE_DEVTYPE_CTRL)
		{
			if(_step_ctrlDev_air(ctrlType,pInfo,index) < 0)
				bNext = TRUE;
		}
		else
		{
			if(_step_moniDev_air(ctrlType,pInfo,index) < 0)
				bNext = TRUE;
		}
		break;
	default:
		bNext = TRUE;
		break;
	}
	if(bNext)
	{
		pInfo->step_a++;
		pInfo->step_b=0;
		return TRUE;
	}
	return FALSE;
}

BOOL flexible_checkDev(uint16 mpno)
{
	if(csg_mp_checkAttr(mpno,FLEXIBLE_ATTR_PV))
		return TRUE;
	if(csg_mp_checkAttr(mpno,FLEXIBLE_ATTR_CP))
		return TRUE;
	if(csg_mp_checkAttr(mpno,FLEXIBLE_ATTR_ARI))
		return TRUE;
	if(csg_mp_checkAttr(mpno,FLEXIBLE_ATTR_BS))
		return TRUE;
	return FALSE;
}

uint32 flexible_getPower(void)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	uint32 value,nowPower = 0;
	uint16 ct,pt;
	uint16 i;
	
	for (i=0;i<pInfo->moniNum;i++)
	{
		if(flexible_getData(i,6,&value))
		{
			if(!csg_mp_ctpt(pInfo->devInfo[i].moniMp,&ct,&pt))
			{
				ct = pt = 1;
			}
			ct = max(1,ct);
			pt = max(1,pt);
			nowPower += (value*ct*pt);
		}
	}
	app_Trace("get power %d",nowPower);
	return nowPower;
}

//汇总当前功率
static BOOL _flexible_power(uint8 ctrlType,TFBInfo *pInfo)
{
	uint32 nowPower = 0;

	nowPower = flexible_getPower();
	app_Trace("collcet power %d init %d",nowPower,pInfo->initPower);
	if(pInfo->powerValid == 0)
	{
		pInfo->initPower = nowPower;
		pInfo->powerValid = 1;
	}
	else
	{
		uint32 diff = 0;
		uint8 buf[5];

		if(sys_CSGxxParaRead(0,0xE0020106,buf,sizeof(buf)))
			diff = DWBcd2Bin(MDW(buf[3],buf[2],buf[1],buf[0]));	
		if(pInfo->initPower > nowPower)
		{
			if((pInfo->initPower - nowPower) >= diff)
				return TRUE;
		}
		else//越调功率越高，直接返回失败
			return FALSE;
	}
	return FALSE;
}

static int _deal_ctrlPower(uint8 ctrlType,TFBInfo *pInfo)
{
	uint16 minStep = min(pInfo->ctrlNum,pInfo->moniNum);
	uint32 model,upper,value,dataId,hash;
	uint16 temStep,setTemp,dataLen;
	uint8 data[32];
	int iRc;
	
	if(sys_CSGxxParaRead(0,0xE0020102,data,sizeof(data)))
		temStep = WBcd2Bin(MW(data[1],data[0]));
	else
		return -1;
	for (;pInfo->step_b<minStep;pInfo->step_b++)
	{
		//1.获取模式
		if(!flexible_getData(pInfo->step_b,1,&model))
			continue;
		if(model == 2) //制冷
		{
			if(!flexible_getData(pInfo->step_b,2,&upper))
			{
				if(flexible_getData(pInfo->step_b,5,&upper))
					upper += 30;//范围无效时，最多可调3摄氏度
				else
					continue;
			}
			dataId = 0x08000401;
		}
		else if(model == 4) //制热
		{
			if(!flexible_getData(pInfo->step_b,3,&upper))
			{//当读不到空调的温度可调范围时
				if(flexible_getData(pInfo->step_b,5,&upper))
					upper -= 30;//范围无效时，最多可调3摄氏度
				else
					continue;
			}
			dataId = 0x08000402;
		}
		else
			continue;
		//获取当前温度
		if(flexible_getData(pInfo->step_b,4,&value))
		{
			if(model == 2) //制冷
			{
				if(value > upper)
					continue;
				setTemp = (uint16)(value+temStep);
				setTemp = min(setTemp,upper);
			}
			else
			{
				if(value < upper)
					continue;
				setTemp = (uint16)(value-temStep);
				setTemp = max(setTemp,upper);
			}
		}
		else
			continue;
		//
		app_Trace("set temper is %d",setTemp);
		memset(data,0,sizeof(data));
		data[3] = 3;
		dataLen = 8;
		setTemp  = WBin2Bcd(setTemp);
		dataLen += _make_ctrlNx(ctrlType,0,(uint32)(15*60),GetSec(),setTemp,&data[dataLen]);
		iRc = north_send(pInfo->devInfo[pInfo->step_b].ctrlMp,dataId,0,data,dataLen,&hash);
		if(iRc == 0)
		{//等待3秒
			TNorthInfo northInfo;
			
			make_ctrl_info(&northInfo,NORTH_TYPE_FLEXIBLE,pInfo->devInfo[pInfo->step_b].ctrlMp,pInfo->step_b);
			if(north_revc(&northInfo,hash,FLEXIBLE_DELAY_TIME,NULL) != 0)
			{
				app_Trace("flexible ctrl fail !!!");
				return -1;
			}
		}
		pInfo->step_c++;
	}
	if(pInfo->step_b >= minStep)
	{
		if(pInfo->step_c == 0)
			return -1; //没有可调节的设备
		pInfo->step_a++;
		pInfo->step_b=0;
	}
	return 1;
}

//处理调节频率
static BOOL _deal_ctrlFre(TFBInfo *pInfo)
{
	uint32 nowTime=GetMSecs();
	uint16 temFre;
	uint8 buf[3];

	if(sys_CSGxxParaRead(0,0xE0020101,buf,sizeof(buf)))
	{
		temFre = WBcd2Bin(MW(buf[1],buf[0]));
		if((uint32)(nowTime - pInfo->operTime) >= (uint32)(temFre*1000))
			return TRUE;
	}
	return FALSE;
}

//初始化数据
static void _flexible_initMpData(void)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	uint16 i;
	
	if(NULL == pInfo)
		return;
	for (i=0;i<FLEXIBLE_MP_NUM;i++)
	{
		memset(pInfo->devInfo[i].dataValid,0,sizeof(pInfo->devInfo[i].dataValid));
	}
}

//过程信息
static BOOL _flexible_step(uint8 ctrlType,uint16 actTime)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	uint32 nowTime=GetMSecs();

	if(pInfo->step_a != 0)
	{//超出执行持续时间，直接结束
		if((uint32)(nowTime-pInfo->operTime) >= (uint32)(actTime*60*1000))
			pInfo->step_a = 0xFF;
	}
//	app_Trace("flexible step %d",pInfo->step_a);
	switch(pInfo->step_a)
	{
	case 0:	//初始化
		pInfo->flexibleFlag = 1;
		pInfo->operTime = nowTime;
		pInfo->step_a++;
		pInfo->powerValid = 0;
		pInfo->step_b = 0;
		//初始化数据
		_flexible_initMpData();
	case 1: //获取空调状态
		_deal_composite(ctrlType,pInfo,FLEXIBLE_DEVTYPE_CTRL,0);
		break;
	case 2: //获取空调模式
		_deal_composite(ctrlType,pInfo,FLEXIBLE_DEVTYPE_CTRL,1);
		break;
	case 3: //获取调节最高
		_deal_composite(ctrlType,pInfo,FLEXIBLE_DEVTYPE_CTRL,2);
		break;
	case 4: //获取调节最低
		_deal_composite(ctrlType,pInfo,FLEXIBLE_DEVTYPE_CTRL,3);
		break;
	case 5: //获取当前功率
		if(_deal_composite(ctrlType,pInfo,FLEXIBLE_DEVTYPE_MONI,0))
		{
			if(_flexible_power(ctrlType,pInfo))
				pInfo->step_a = 0xFF;
		}
		break;
	case 6: //获取当前温度
		_deal_composite(ctrlType,pInfo,FLEXIBLE_DEVTYPE_CTRL,4);
		pInfo->step_c = 0;
		break;
	case 7: //设置温度
		if(_deal_ctrlPower(ctrlType,pInfo) < 0)
			pInfo->step_a = 0xFF;
		pInfo->operTime = GetMSecs();
		break;
	case 8: //延时等待
		if(_deal_ctrlFre(pInfo))
			pInfo->step_a = 5;
		break;
	default:
		//刷新时间
		pInfo->lastTime = nowTime;
		pInfo->step_a = 0;
		pInfo->flexibleFlag = 0;
		return TRUE;
	}
	return FALSE;
}

//处理监控测点参数
BOOL ondeal_flexibleMp(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	uint16 num,mpno;
	uint16 i,dataLen;
	BOOL bChange = FALSE;

	if(dataid == 0xE0020204)
	{
		num = WBcd2Bin(MW(pData[1],pData[0]));
		num = min(num,FLEXIBLE_MP_NUM);
		dataLen = 2;
		if(pInfo->moniNum != num)
			bChange  =TRUE;
		pInfo->moniNum = num;
		for (i=0;i<num;i++)
		{
			pInfo->devInfo[i].valid |= BIT0;
			mpno = WBcd2Bin(MW(pData[dataLen+1],pData[dataLen]));
			if(mpno != pInfo->devInfo[i].ctrlMp)
				bChange = TRUE;
			pInfo->devInfo[i].moniMp = mpno;
			dataLen+=2;
		}
	}
	else if(dataid == 0xE0020205)
	{//监控设备测点
		num = WBcd2Bin(MW(pData[1],pData[0]));
		num = min(num,FLEXIBLE_MP_NUM);
		dataLen = 2;
		pInfo->ctrlNum = num;
		for (i=0;i<num;i++)
		{
			pInfo->devInfo[i].valid |= BIT1;
			mpno = WBcd2Bin(MW(pData[dataLen+1],pData[dataLen]));
			pInfo->devInfo[i].ctrlMp = mpno;
			dataLen+=2;
		}
		//只要设置就刷新一边数据
		if(pInfo->ctrlNum)
			pInfo->mpFlag |= BIT1;
	}
	if(bChange)
	{//变更则清楚所有测点数据
		memset(pInfo->devInfo,0,sizeof(pInfo->devInfo));
	}
	return TRUE;
}

//初始化测点参数
static void _flexible_initmp(TFBInfo *pInfo)
{
	uint8 buf[FLEXIBLE_MP_NUM*2+1];
	uint16 num;
	uint16 i,len;
	
	memset(pInfo->devInfo,0,sizeof(pInfo->devInfo));
	//1.读监控设备列表
	if(sys_CSGxxParaRead(0,0xE0020204,buf,sizeof(buf)))
	{
		num = WBcd2Bin(MW(buf[1],buf[0]));
		num = min(num,FLEXIBLE_MP_NUM);
		len = 2;
		pInfo->moniNum = num;
		for (i=0;i<num;i++)
		{
			pInfo->devInfo[i].valid |= BIT0;
			pInfo->devInfo[i].moniMp = WBcd2Bin(MW(buf[len+1],buf[len]));
			len+=2;
		}
	}
	//2.读取监控设备
	if(sys_CSGxxParaRead(0,0xE0020205,buf,sizeof(buf)))
	{
		num = WBcd2Bin(MW(buf[1],buf[0]));
		num = min(num,FLEXIBLE_MP_NUM);
		len = 2;
		pInfo->ctrlNum = num;
		for (i=0;i<num;i++)
		{
			pInfo->devInfo[i].valid |= BIT1;
			pInfo->devInfo[i].ctrlMp = WBcd2Bin(MW(buf[len+1],buf[len]));
			len+=2;
		}
	}
}

void flexible_getReanPower(void)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();
	uint32 dataId;
	uint16 i;

	app_Trace("mp no %d ",pInfo->moniNum);
	for (i=0;i < pInfo->moniNum;i++)
	{
		dataId = 0x02030000;
		if(pInfo->devInfo[i].valid&BIT0)
		{//调控设备
			if(north_send(pInfo->devInfo[i].moniMp,dataId,0,NULL,0,&pInfo->mpHash) == 0)
			{//等待3秒
				TNorthInfo northInfo;
				
				make_ctrl_info(&northInfo,NORTH_TYPE_FLEXIBLE,pInfo->devInfo[i].moniMp,i);
				north_revc(&northInfo,pInfo->mpHash,FLEXIBLE_DELAY_TIME,NULL);
			}
			else
				break;
		}
	}
}

#if 0
//加载所有测点功率
static BOOL _load_moniDev_power(TFBInfo *pInfo)
{
	uint32 dataId;
	
	for (;pInfo->mpStep < pInfo->moniNum;pInfo->mpStep++)
	{
		dataId = 0x02030000;
		if(pInfo->devInfo[pInfo->mpStep].valid&BIT0)
		{//调控设备
			if(north_send(pInfo->devInfo[pInfo->mpStep].moniMp,dataId,0,NULL,0,&pInfo->mpHash) == 0)
			{//等待3秒
				TNorthInfo northInfo;
				
				make_ctrl_info(&northInfo,NORTH_TYPE_FLEXIBLE,pInfo->devInfo[pInfo->mpStep].moniMp,pInfo->step_b);
				north_revc(&northInfo,pInfo->mpHash,FLEXIBLE_DELAY_TIME,NULL);
			}
			pInfo->mpStep++;
			break;
		}
	}
	if(pInfo->mpStep >= pInfo->moniNum)
	{
		pInfo->mpStep = 0;
		return TRUE;
	}
	return FALSE;
}
#endif

//读取功率
static BOOL _flexible_initPower(void)
{
	TFBInfo *pInfo = (TFBInfo *)hGetFleData();

	if((pInfo->mpFlag & BIT0) == 0)
	{
		_flexible_initmp(pInfo);
		pInfo->mpFlag |= BIT0;
		pInfo->mpFlag |= BIT1;
	}
#if 0
	if((pInfo->mpFlag&BIT1)&&(pInfo->flexibleFlag==0))
	{//先加载一次功率,且在非调控过程中
		if(_load_moniDev_power(pInfo))
			pInfo->mpFlag &= ~BIT1;
		else
			return FALSE;
	}
#endif
	return TRUE;
}

void flexible_daemon(void)
{
	TFBTask fbTask;
	uint8 i;
	
	//查询
	if(_flexible_initPower())
	{
		for (i=0;i<FLEXIBLE_TYPE_MAX;i++)
		{
			if(_flexible_getTask(i,&fbTask))
			{
				if(_flexible_exec(&fbTask))
				{//有效
					if(_flexible_step(i,fbTask.aTime))
					{//任务设置为无效
						_flexible_stopTask(i);
					}
					break;
				}
			}
		}
	}
}
