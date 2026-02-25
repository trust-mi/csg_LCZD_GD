///////////////////////////////////////////////////////////////
//	文 件 名 :gdw698Para.c
//	文件功能 :698参数接口处理
//	作    者 : 蒋剑跃
//	创建时间 : 2019年10月4日
//	项目名称 ：APP_FK
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "userdb.h"
OOP_PULS_PARA *gpPluseCfg;
OOP_METER_T *gpMeter698=NULL;
OOP_PLAN_NORMAL_T *gpSchGen=NULL;
OOP_PLAN_EVENT_T *gpSchEvent=NULL;
OOP_PLAN_TRANS_T *gpSchTrans=NULL;
OOP_PLAN_REPORT_T *gpSchReport=NULL;
TDataSPCjPara *gpDataSPCjPara=NULL;
OOP_TGSETS_T *gpGrpCfg=NULL;
GB698_GRP_CFG *gpsysGPRPara=NULL;
static TSysPara sysPara={0};
static TDataCjPara *gpdataCjPara=NULL;

BOOL StartRecRead_OAD(uint32 dwOAD,uint32 *pdwNum,uint32 *pdwHandle)
{
CSD csd={0};
uint16 wMax;
	
	if((NULL == pdwNum) || (NULL == pdwHandle))
		return FALSE;
	csd.choice = 0;
	csd.oad.value = dwOAD;
	if ( gdw698_read_RCSD_record_begin(0,0xFFFF,MW(0,0xFF), 0,0, &csd, pdwHandle, &wMax) )
	{
		*pdwNum	= wMax;
		return TRUE;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : RecRead_OAD
//	函数功能 : 以记录方式读取OAD数据
//	处理过程 : 
//	备    注 : 
//	作    者 : 
//	时    间 : 2022年8月19日
//	返 回 值 : BOOL
//	参数说明 : uint32 dwHandle,---数据库句柄
//				uint32 dwOAD,
//				uint8 *pData,
//				uint16 *pwLen !!!!!!!!!!!!!!!输入时为pData的可用最大长度
///////////////////////////////////////////////////////////////
BOOL RecRead_OAD(uint32 dwHandle,uint32 dwOAD,uint8 *pData,uint16 *pwLen)
{
uint8 Buf[1024];
uint16 wLen;

	wLen	= sizeof(Buf);
	if(!gdw698_read_record_step(dwHandle,NULL,Buf,&wLen))
		return FALSE;
	//判断是否有数据
	if((Buf[0] == 0) && (wLen == 1))
		return FALSE;	
	if(get_data_content(dwOAD,Buf,pData,pwLen))
		return TRUE;
	return FALSE;
}

void EndRecRead_OAD(uint32 dwHandle)
{
	gdw698_read_record_stop(dwHandle);
}

void initMPs(uint16 wMPNum)
{
uint32 dwMax,i,dwHandle;
OOP_METER_T Cfg;
uint16 wJ,wLen;

	if(wMPNum)
	{
		gpMeter698	= MemAlloc(wMPNum*sizeof(OOP_METER_T));				
		for(i=0;i<3;i++)
		{
			if(!StartRecRead_OAD(0x60000200,&dwMax,&dwHandle))
			{
				dwMax	= 0;
				os_Sleep(1000);
				continue;
			}	
			else if(dwMax == 0)
			{
				EndRecRead_OAD(dwHandle);			
				os_Sleep(1000);				
				continue;
			}
			for (wJ=1; (wJ<=wMPNum)&&(wJ<=dwMax); wJ++)
			{
				wLen	= sizeof(Cfg);
				if(!RecRead_OAD(dwHandle,0x60000200,(uint8*)&Cfg,&wLen))
					break;
				if((uint16)(Cfg.nIndex-1) >= wMPNum)
					continue;
				memcpy(&gpMeter698[Cfg.nIndex-1],&Cfg,sizeof(OOP_METER_T));
			}
			EndRecRead_OAD(dwHandle);			
		}
	}
}

void initPulseCfg(uint8 byMaxPulseNum)
{
uint8 byPluseNo;

	if(byMaxPulseNum)
	{
		gpPluseCfg  = MemAlloc(byMaxPulseNum*sizeof(OOP_PULS_PARA));
		for (byPluseNo=1; byPluseNo<=byMaxPulseNum; byPluseNo++)
		{
			DB_Read_Normal(0, 0x24000200+(byPluseNo<<16), &gpPluseCfg[byPluseNo-1].addr,sizeof(OOP_OCTETVAR16_T));
			DB_Read_Normal(0, 0x24000300+(byPluseNo<<16), &gpPluseCfg[byPluseNo-1].ptct,sizeof(OOP_PTCT_T));
			DB_Read_Normal(0, 0x24000400+(byPluseNo<<16), &gpPluseCfg[byPluseNo-1].pluset,sizeof(OOP_PULSESETS_T));
		}
	}
}

OOP_METER_T *pGetParaMeter(uint16 wMPNo)
{
	if(((uint16)(wMPNo-1) >= MAX_MP_NUM)
		||(NULL == gpMeter698))
		return NULL;
	return &gpMeter698[wMPNo-1];
}

/**
* @brief 删除一个计量点
* @param[in]  wNo：测量点序号 0xFFFF代表删除所有测量点
* @return 成功返回TRUE；失败返回FALSE
*/
BOOL del_meter_cfg(uint16 wMPNo)
{
	BOOL bRc = DB_Delete_Normal(wMPNo, 0x60000200);
	if(wMPNo==0xFFFF && bRc)
	{
		uint32 size = sizeof(OOP_METER_T)*MAX_MP_NUM;
		memset(gpMeter698,0, size);
	}
	if( (uint16)(wMPNo-1)< MAX_MP_NUM &&(NULL != gpMeter698) && bRc )
		memset(&gpMeter698[wMPNo-1],0,sizeof(OOP_METER_T));
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : add_meter_cfg
//	函数功能 : 添加一个计量点
//	处理过程 :
//	备    注 : (确定只是更新内存还是需要更新内存和数据库)
//	作    者 : 蒋剑跃
//	时    间 : 2021年6月24日
//	返 回 值 : BOOL
//	参数说明 : OOP_METER_T *pCfg,
///////////////////////////////////////////////////////////////
BOOL add_meter_cfg(OOP_METER_T *pCfg)
{
BOOL bRc=FALSE;

	if(((uint16)(pCfg->nIndex-1)< MAX_MP_NUM) &&(NULL != gpMeter698))
	{
		bRc = DB_Write_Normal(pCfg->nIndex, 0x60000200, pCfg, sizeof(OOP_METER_T));
		memcpy(&gpMeter698[pCfg->nIndex-1],pCfg,sizeof(OOP_METER_T));
	}
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetMP698Para
//	函数功能 : 获得单个测量点参数
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月3日
//	返 回 值 : BOOL
//	参数说明 : uint16 wNo,
//				TOad60010200 *pPara
///////////////////////////////////////////////////////////////
BOOL GetMP698Para(uint16 wMPNo,OOP_METER_T *pPara)
{
OOP_METER_T *cfg=pGetParaMeter(wMPNo);

	if (cfg != NULL)
	{
		memcpy(pPara, cfg, sizeof(OOP_METER_T));
		return TRUE;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetMeterProtocol
//	函数功能 : 获得指定序号电表的协议号
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2020年6月27日
//	返 回 值 : uint32
//	参数说明 : uint16 wNo
///////////////////////////////////////////////////////////////
uint32 GetMeterProtocol(uint16 wNo)
{
OOP_METER_T *cfg=pGetParaMeter(wNo);

	if(NULL != cfg)
		return cfg->basic.protocol;
	return 0;
}

TSysPara *pGetSysCfgPara(void)
{
	return &sysPara;
}

void GetSysCfgTSA(TSA *sa)
{
	memcpy(sa, &sysPara.sysAddr, sizeof(TSA));
}

BOOL GetMPAddrEx_698(uint16 wMPNo,TSA *sa)
{
BOOL bRc=FALSE;

	if(wMPNo == TERMINAL)
	{
		TSysPara *pCfg=pGetSysCfgPara();
		memcpy(sa,&pCfg->sysAddr,sizeof(TSA));
		bRc	= TRUE;
	}
	else if((wMPNo >= PULSENO(1))&&(wMPNo<=PULSENO(MAX_PULSE_INPUT)))
	{
		if(NULL != gpPluseCfg)
		{
			OOP_OCTETVAR16_T *pPara = &gpPluseCfg[MP2PulseNo(wMPNo)-1].addr;
			sa->len = min(5,pPara->nNum);
		#if(VER_2022)
			sa->addr[0] = pPara->value[0];
			sa->addr[1] = pPara->value[1];
			sa->addr[2] = pPara->value[2];
			sa->addr[3] = pPara->value[3];
			sa->addr[4] = pPara->value[4];
			sa->addr[5] = pPara->value[5];
		#else	
			sa->addr[5] = pPara->value[0];
			sa->addr[4] = pPara->value[1];
			sa->addr[3] = pPara->value[2];
			sa->addr[2] = pPara->value[3];
			sa->addr[1] = pPara->value[4];
			sa->addr[0] = pPara->value[5];
		#endif	
			bRc	= TRUE;
		}
	}
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : TSA2MPSeqNo
//	函数功能 : 由测量点地址找到测量点序号
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月6日
//	返 回 值 : BOOL
//	参数说明 : TSA *sa,
//				uint16 *pwMPSeqNo
//				uint8 byType-0只有电表
///////////////////////////////////////////////////////////////
BOOL TSA2MPSeqNo(TSA *sa,uint8 byType,uint16 *pwMPSeqNo)
{
uint32 dwNo;

	if(byType && (NULL != gpPluseCfg))
	{
		OOP_OCTETVAR16_T *para;
		TSA sa2={0};
		for(dwNo=0;dwNo<MAX_PULSE_INPUT;dwNo++)
		{
			para = &gpPluseCfg[dwNo].addr;
			if((uint8)(para->nNum))
			{
				GetMPAddrEx_698(PULSENO(dwNo+1),&sa2);
				if(comp_TSA_addr(&sa2,sa) == 0)
				{
					*pwMPSeqNo	= PULSENO(dwNo+1);
					return TRUE;
				}
			}
		}
	}
	if(NULL != gpMeter698)
	{
		for(dwNo=0; dwNo<MAX_MP_NUM; dwNo++)
		{
			if((uint16)(gpMeter698[dwNo].nIndex-1) >= MAX_MP_NUM)
				continue;
			if(comp_TSA_addr(sa,&gpMeter698[dwNo].basic.tsa) == 0)
			{
				*pwMPSeqNo	= gpMeter698[dwNo].nIndex;
				return TRUE;
			}
		}
	}	
	*pwMPSeqNo	= 0;
	return FALSE;
}

BOOL Event_Para_Read(uint32 oad_index,HPARA hPARA)
{
OOP_EVT_OADS_T para;
BOOL bRec = TRUE;
uint16 oi=HIWORD(oad_index);

	memset(&para,0,sizeof(OOP_EVT_OADS_T));
	if(!DB_Read_Normal(0,(oad_index|0x0300),&para,sizeof(OOP_EVT_OADS_T)))
	{//使用默认
		switch(oi)
		{
		case 0x3101://终端版本变更事件
			para.oad[0].value = 0x43002302;
			para.oad[1].value = 0x43004302;
			para.nNum = 2;
			break;
		case 0x3104://终端状态量变位事件
			para.oad[0].value = 0x201E4200;
			para.oad[1].value = 0xF2034201;
			para.oad[2].value = 0xF2034202;
			para.oad[3].value = 0xF2034203;
			para.oad[4].value = 0xF2034204;
//			para.oad[5].value = 0xF2034205;//不需要门节点			
		#if(JZQ_2022)	
			para.nNum = MAX_YX_NUM;
		#else
			para.nNum = (MAX_YX_NUM+1);
		#endif
			break;
		case 0x3105:
		case 0x31A0:
			para.oad[0].value = 0x33130206;
			para.oad[1].value = 0x33130207;
			para.nNum = 2;
			break;
		case 0x3109://消息认证错误记录
			para.oad[0].value = 0x44012201;
			para.nNum = 1;
			break;
		case 0x310B://电能表示度下降
			para.oad[0].value = 0x00102201;
			para.oad[1].value = 0x00108201;
			para.nNum = 2;
			break;
		case 0x310C://电能量超差
			para.oad[0].value = 0x00102201;
			para.oad[1].value = 0x00108201;
			para.nNum = 2;
			break;
		case 0x310D://电能表飞走
			para.oad[0].value = 0x00102201;
			para.oad[1].value = 0x00108201;
			para.nNum = 2;
			break;
		case 0x310E://电能表停走
			para.oad[0].value = 0x00102201;
			para.nNum = 1;
			break;
		case 0x310F://抄表失败
			para.oad[0].value = 0x60412200;
			para.oad[1].value = 0x00102201;
			para.oad[2].value = 0x00302201;
			para.nNum = 3;
			break;
		case 0x3110://终端与主站通信流量超门限
			para.oad[0].value = 0x22004202;
			para.oad[1].value = 0x31100601;
			para.nNum = 2;
			break;
		case 0x3114://对时事件记录
			para.oad[0].value = 0x40002200;
			para.oad[1].value = 0x40008200;
			para.nNum = 2;
			break;
		case 0x3115:
			para.oad[0].value = 0x330A0206;
			para.nNum = 1;
			break;
		case 0x3117:
			para.oad[para.nNum++].value = 0x201E4200;
			{
				uint8 byI;
				for( byI=0; byI<YK_NUM; byI++)
					para.oad[para.nNum++].value = 0xF2054201+byI;
			}
			break;
		case 0x3119://终端电流回路异常事件
			para.oad[0].value = 0x20034200;
			para.oad[1].value = 0x00104201;
			para.nNum = 2;
			break;
		case 0x3198:
			para.oad[0].value = 0x33980206;
			para.oad[1].value = 0x33980207;
			para.nNum = 2;
			break;
		case 0x3199:
			para.oad[0].value = 0x33990206;
			para.oad[1].value = 0x33990207;
			para.nNum = 2;
			break;
		case 0x3200://功控跳闸记录
			para.oad[0].value = 0x20041201;
			para.oad[1].value = 0x810E0200;
			para.oad[2].value = 0x810F0200;
			para.oad[3].value = 0x23012300;
			para.nNum = 4;
			break;
		case 0x3201://电控跳闸记录
			para.oad[0].value = 0x810E0200;
			para.oad[1].value = 0x810F0200;
			para.oad[2].value = 0x81100200;
			para.oad[3].value = 0x23014900;
			para.nNum = 4;
			break;
		case 0x3202://购电参数设置记录
			para.oad[0].value = 0x810C2201;
			para.nNum = 1;
			break;
		case 0x3203:
			para.oad[0].value = 0x810E0200;
			para.oad[1].value = 0x81100200;
			para.nNum = 2;
			break;
		case 0x3000://电能表失压事件
		case 0x3001://电能表欠压事件
		case 0x3002://电能表过压事件
		case 0x3003://电能表断相事件
			para.oad[0].value = 0x00102201;//事件发生时刻正向有功总电能
			para.oad[1].value = 0x00202201;//事件发生时刻反向有功总电能
			para.oad[2].value = 0x00302201;//事件发生时刻组合无功1总电能
			para.oad[3].value = 0x00402201;//事件发生时刻组合无功2总电能
			para.oad[4].value = 0x00112201;//事件发生时刻A相正向有功电能
			para.oad[5].value = 0x00212201;//事件发生时刻A相反向有功电能
			para.oad[6].value = 0x00312201;//事件发生时刻A相组合无功1电能
			para.oad[7].value = 0x00412201;//事件发生时刻A相组合无功2电能
			para.oad[8].value = 0x00122201;//事件发生时刻B相正向有功电能
			para.oad[9].value = 0x00222201;//事件发生时刻B相反向有功电能
			para.oad[10].value = 0x00322201;//事件发生时刻B相组合无功1电能
			para.oad[11].value = 0x00422201;//事件发生时刻B相组合无功2电能
			para.oad[12].value = 0x00132201;//事件发生时刻C相正向有功电能
			para.oad[13].value = 0x00232201;//事件发生时刻C相反向有功电能
			para.oad[14].value = 0x00332201;//事件发生时刻C相组合无功1电能
			para.oad[15].value = 0x00432201;//事件发生时刻C相组合无功2电能
			para.oad[16].value = 0x20002200;//事件发生时刻电压
			para.oad[17].value = 0x20012200;//事件发生时刻电流
			para.oad[18].value = 0x20042200;//事件发生时刻有功功率
			para.oad[19].value = 0x20052200;//事件发生时刻无功功率
			para.oad[20].value = 0x200A2200;//事件发生时刻功率因数
			para.oad[21].value = 0x20296200;//事件发生期间安时值
			para.oad[22].value = 0x00108201;//事件结束后正向有功总电能
			para.oad[23].value = 0x00208201;//事件结束后反向有功总电能
			para.oad[24].value = 0x00308201;//事件结束后组合无功1总电能
			para.oad[25].value = 0x00408201;//事件结束后组合无功2总电能
			para.oad[26].value = 0x00118201;//事件结束后A相正向有功电能
			para.oad[27].value = 0x00218201;//事件结束后A相反向有功电能
			para.oad[28].value = 0x00318201;//事件结束后A相组合无功1电能
			para.oad[29].value = 0x00418201;//事件结束后A相组合无功2电能
			para.oad[30].value = 0x00128201;//事件结束后B相正向有功电能
			para.oad[31].value = 0x00228201;//事件结束后B相反向有功电能
			para.oad[32].value = 0x00328201;//事件结束后B相组合无功1电能
			para.oad[33].value = 0x00428201;//事件结束后B相组合无功2电能
			para.oad[34].value = 0x00138201;//事件结束后C相正向有功电能
			para.oad[35].value = 0x00238201;//事件结束后C相反向有功电能
			para.oad[36].value = 0x00338201;//事件结束后C相组合无功1电能
			para.oad[37].value = 0x00438201;//事件结束后C相组合无功2电能
			para.nNum = 38;
			break;
		case 0x3006: //电能表断流事件
		case 0x3004: //电能表失流事件
		case 0x3005: //电能表过流事件
		case 0x3008: //电能表过载事件
			para.oad[0].value = 0x00102201;//事件发生时刻正向有功总电能
			para.oad[1].value = 0x00202201;//事件发生时刻反向有功总电能
			para.oad[2].value = 0x00302201;//事件发生时刻组合无功1总电能
			para.oad[3].value = 0x00402201;//事件发生时刻组合无功2总电能
			para.oad[4].value = 0x00112201;//事件发生时刻A相正向有功电能
			para.oad[5].value = 0x00212201;//事件发生时刻A相反向有功电能
			para.oad[6].value = 0x00312201;//事件发生时刻A相组合无功1电能
			para.oad[7].value = 0x00412201;//事件发生时刻A相组合无功2电能
			para.oad[8].value = 0x00122201;//事件发生时刻B相正向有功电能
			para.oad[9].value = 0x00222201;//事件发生时刻B相反向有功电能
			para.oad[10].value = 0x00322201;//事件发生时刻B相组合无功1电能
			para.oad[11].value = 0x00422201;//事件发生时刻B相组合无功2电能
			para.oad[12].value = 0x00132201;//事件发生时刻C相正向有功电能
			para.oad[13].value = 0x00232201;//事件发生时刻C相反向有功电能
			para.oad[14].value = 0x00332201;//事件发生时刻C相组合无功1电能
			para.oad[15].value = 0x00432201;//事件发生时刻C相组合无功2电能
			para.oad[16].value = 0x20002200;//事件发生时刻电压
			para.oad[17].value = 0x20012200;//事件发生时刻电流
			para.oad[18].value = 0x20042200;//事件发生时刻有功功率
			para.oad[19].value = 0x20052200;//事件发生时刻无功功率
			para.oad[20].value = 0x200A2200;//事件发生时刻功率因数
			para.oad[21].value = 0x00108201;//事件结束后正向有功总电能
			para.oad[22].value = 0x00208201;//事件结束后反向有功总电能
			para.oad[23].value = 0x00308201;//事件结束后组合无功1总电能
			para.oad[24].value = 0x00408201;//事件结束后组合无功2总电能
			para.oad[25].value = 0x00118201;//事件结束后A相正向有功电能
			para.oad[26].value = 0x00218201;//事件结束后A相反向有功电能
			para.oad[27].value = 0x00318201;//事件结束后A相组合无功1电能
			para.oad[28].value = 0x00418201;//事件结束后A相组合无功2电能
			para.oad[29].value = 0x00128201;//事件结束后B相正向有功电能
			para.oad[30].value = 0x00228201;//事件结束后B相反向有功电能
			para.oad[31].value = 0x00328201;//事件结束后B相组合无功1电能
			para.oad[32].value = 0x00428201;//事件结束后B相组合无功2电能
			para.oad[33].value = 0x00138201;//事件结束后C相正向有功电能
			para.oad[34].value = 0x00238201;//事件结束后C相反向有功电能
			para.oad[35].value = 0x00338201;//事件结束后C相组合无功1电能
			para.oad[36].value = 0x00438201;//事件结束后C相组合无功2电能
			para.nNum = 37;
			break;
// 		case 0x3305:
// 			0x20048201://事件发生后2分钟功率  long64(单位：W，换算-1)，
// 			0x810E0200://控制对象      OI，
// 			0x810F0200://跳闸轮次      bit-string(SIZE(8))，
// 			//功控定值      long64（单位：kW，换算-4），
// 			//跳闸发生前总加有功功率    long64（单位：kW，换算-4），
// 			break;
		default:
			bRec = FALSE;
			break;
		}
	//	if( bRec )
	//		memcpy(hPARA,&para,sizeof(OOP_EVT_OADS_T));
	}
	else
	{
		if(para.nNum>=OOP_MAX_EVT_OADS)
			para.nNum = OOP_MAX_EVT_OADS;
	}
	if(bRec)
		memcpy(hPARA,&para,sizeof(OOP_EVT_OADS_T));
	return bRec;
}

void InitGrps(uint8 byGRPNum)
{
uint8 byGRPNo;

	if(byGRPNum)
	{
		gpGrpCfg	= MemAlloc(byGRPNum*sizeof(OOP_TGSETS_T));
		gpsysGPRPara= MemAlloc(byGRPNum*sizeof(GB698_GRP_CFG));
		for (byGRPNo=1; byGRPNo<=byGRPNum; byGRPNo++)
		{
			if(!DB_Read_Normal(0,0x23000200+(byGRPNo<<16),&gpGrpCfg[byGRPNo-1],sizeof(OOP_TGSETS_T)))
				memset(&gpGrpCfg[byGRPNo-1],0,sizeof(OOP_TGSETS_T));			
			if(gpGrpCfg[byGRPNo-1].nNum > OOP_MAX_TGSETS)
			{//个数异常
				gpGrpCfg[byGRPNo-1].nNum	= 0;
			}
			//从自定义参数中读取到内存
			DB_Read_Normal(MW(0x23,byGRPNo),0x80000000,&gpsysGPRPara[byGRPNo-1].tGRPPara,sizeof(TGRPCtrlPara));
			//从数据中心读取到内存
			DB_Read_Normal(MW(0x23,byGRPNo), 0x81030200, &gpsysGPRPara[byGRPNo-1].para8109,sizeof(OOP_CFGUNIT_8109_T));
			DB_Read_Normal(MW(0x23,byGRPNo), 0x81040200, &gpsysGPRPara[byGRPNo-1].para810A,sizeof(OOP_CFGUNIT_810A_T));
			DB_Read_Normal(MW(0x23,byGRPNo), 0x81050200, &gpsysGPRPara[byGRPNo-1].para810B,sizeof(OOP_CFGUNIT_810B_T));
			DB_Read_Normal(MW(0x23,byGRPNo), 0x81070200, &gpsysGPRPara[byGRPNo-1].para810C,sizeof(OOP_CFGUNIT_810C_T));
			DB_Read_Normal(MW(0x23,byGRPNo), 0x81080200, &gpsysGPRPara[byGRPNo-1].para810D,sizeof(OOP_CFGUNIT_810D_T));
		}
	}
}

GB698_GRP_CFG *pGetGrpCfg(uint8 byGRPNo)
{//内部函数
	if ((uint8)(byGRPNo-1) >= MAX_GRP_NUM)
		return NULL;
	return &gpsysGPRPara[byGRPNo-1];
}

OOP_TGSETS_T *pGetGrpInfo(uint8 byGRPNo)
{
	if ((uint8)(byGRPNo-1) >= MAX_GRP_NUM)
		return NULL;
	return &gpGrpCfg[byGRPNo-1];
}
/*
BOOL grp_IsValid(uint8 byGRPNo)
{//总加组是否有效
	if((uint8)(byGRPNo-1) >= MAX_GRP_NUM)
		return FALSE;
	return ((uint8)(gpGrpCfg[byGRPNo-1].nNum-1)<OOP_MAX_TGSETS);
}
*/
void pulseParaFresh(TDBFreshInfo *pOadInfo)
{
	if(NULL != gpPluseCfg)
	{
		if((uint32)(pOadInfo->oad&0xFF0000FF) == 0x24000000)
		{//脉冲
			if((uint16)(HLBYTE(pOadInfo->oad)-1) < MAX_PULSE_INPUT)
			{
				switch(LHBYTE(pOadInfo->oad))
				{
				case 2:
					if(!DB_Read_Normal(0,pOadInfo->oad,&gpPluseCfg[HLBYTE(pOadInfo->oad)-1].addr,sizeof(OOP_OCTETVAR16_T)))
						memset(&gpPluseCfg[HLBYTE(pOadInfo->oad)-1].addr,0,sizeof(OOP_OCTETVAR16_T));
					break;
				case 3:
					if(!DB_Read_Normal(0,pOadInfo->oad,&gpPluseCfg[HLBYTE(pOadInfo->oad)-1].ptct,sizeof(OOP_PTCT_T)))
						memset(&gpPluseCfg[HLBYTE(pOadInfo->oad)-1].ptct,0,sizeof(OOP_PTCT_T));
					break;
				case 4:
					if(!DB_Read_Normal(0,pOadInfo->oad,&gpPluseCfg[HLBYTE(pOadInfo->oad)-1].pluset,sizeof(OOP_PULSESETS_T)))
						memset(&gpPluseCfg[HLBYTE(pOadInfo->oad)-1].pluset,0,sizeof(OOP_PULSESETS_T));
					break;
				}
			}
		}
	}
}

void freshMeterCfg(TDBFreshInfo *pOadInfo,uint8 byCleaned)
{
OOP_METER_T meterCfg;
uint32 size;

	if(NULL != gpMeter698)
	{
		if((uint16)(pOadInfo->devNo-1) < MAX_MP_NUM)
		{
			if(DB_Read_Normal(pOadInfo->devNo,0x60000200,&meterCfg,sizeof(OOP_METER_T)))
			{	
				memcpy(&gpMeter698[pOadInfo->devNo-1],&meterCfg,sizeof(OOP_METER_T));
			}
			else
				memset(&gpMeter698[pOadInfo->devNo-1],0,sizeof(OOP_METER_T));
		}
		else if(pOadInfo->devNo == 0xFFFF)
		{				
			size = sizeof(OOP_METER_T)*MAX_MP_NUM;
			if( byCleaned )
				memset(gpMeter698,0, size);
		}
	}
}

void defaultParaFreshDaemon(TDBFreshInfo *pOadInfo,uint8 byCleaned)
{
	if(pOadInfo->oad == 0x60000200)
	{//测量点
		freshMeterCfg(pOadInfo,byCleaned);	
	}
	else if((uint32)(pOadInfo->oad&0xFF0000FF) == 0x24000000)
		pulseParaFresh(pOadInfo);
	else if(pOadInfo->oad == 0x80000000)
	{
		if(NULL != gpsysGPRPara)
		{
			if((HIBYTE(pOadInfo->devNo) == 0x23)&&((uint8)(LOBYTE(pOadInfo->devNo)-1)< MAX_GRP_NUM))
			{
				SM_P(MPV_GVARS);
				if(!DB_Read_Normal(pOadInfo->devNo,0x80000000,&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].tGRPPara,sizeof(TGRPCtrlPara)))
					memset(&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].tGRPPara,0,sizeof(TGRPCtrlPara));
				SM_V(MPV_GVARS);
			}
		}
	}
	else if(pOadInfo->oad == 0x81030200)
	{
		if(NULL != gpsysGPRPara)
		{
			if((HIBYTE(pOadInfo->devNo) == 0x23)&&((uint8)(LOBYTE(pOadInfo->devNo)-1)< MAX_GRP_NUM))
			{
				if(!DB_Read_Normal(MW(0x23,LOBYTE(pOadInfo->devNo)),0x81030200,&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para8109,sizeof(OOP_CFGUNIT_8109_T)))
					memset(&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para8109,0,sizeof(OOP_CFGUNIT_8109_T));
			}
		}
	}
	else if(pOadInfo->oad == 0x81040200)
	{
		if(NULL != gpsysGPRPara)
		{
			if((HIBYTE(pOadInfo->devNo) == 0x23)&&((uint8)(LOBYTE(pOadInfo->devNo)-1)< MAX_GRP_NUM))
			{
				if(!DB_Read_Normal(MW(0x23,LOBYTE(pOadInfo->devNo)),0x81040200,&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810A,sizeof(OOP_CFGUNIT_810A_T)))
					memset(&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810A,0,sizeof(OOP_CFGUNIT_810A_T));
			}
		}
	}
	else if(pOadInfo->oad == 0x81050200)
	{
		if(NULL != gpsysGPRPara)
		{
			if((HIBYTE(pOadInfo->devNo) == 0x23)&&((uint8)(LOBYTE(pOadInfo->devNo)-1)< MAX_GRP_NUM))
			{
				if(!DB_Read_Normal(MW(0x23,LOBYTE(pOadInfo->devNo)),0x81050200,&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810B,sizeof(OOP_CFGUNIT_810B_T)))
					memset(&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810B,0,sizeof(OOP_CFGUNIT_810B_T));
			}
		}
	}
	else if(pOadInfo->oad == 0x81070200)
	{
		if(NULL != gpsysGPRPara)
		{
			if((HIBYTE(pOadInfo->devNo) == 0x23)&&((uint8)(LOBYTE(pOadInfo->devNo)-1)< MAX_GRP_NUM))
			{
				if(!DB_Read_Normal(MW(0x23,LOBYTE(pOadInfo->devNo)),0x81070200,&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810C,sizeof(OOP_CFGUNIT_810C_T)))
					memset(&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810C,0,sizeof(OOP_CFGUNIT_810C_T));
			}
		}
	}
	else if(pOadInfo->oad == 0x81080200)
	{
		if(NULL != gpsysGPRPara)
		{
			if((HIBYTE(pOadInfo->devNo) == 0x23)&&((uint8)(LOBYTE(pOadInfo->devNo)-1)< MAX_GRP_NUM))
			{
				if(!DB_Read_Normal(MW(0x23,LOBYTE(pOadInfo->devNo)),0x81080200,&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810D,sizeof(OOP_CFGUNIT_810D_T)))
					memset(&gpsysGPRPara[LOBYTE(pOadInfo->devNo)-1].para810D,0,sizeof(OOP_CFGUNIT_810D_T));
			}
		}
	}
	else if(((pOadInfo->oad&0xFF00FFFF) == 0x23000200)
		&&(HLBYTE(pOadInfo->oad) <= MAX_GRP_NUM)
		&&HLBYTE(pOadInfo->oad))
	{
		if(NULL != gpGrpCfg)
		{
			if(!DB_Read_Normal(0,pOadInfo->oad,&gpGrpCfg[HLBYTE(pOadInfo->oad)-1],sizeof(OOP_TGSETS_T)))
				memset(&gpGrpCfg[HLBYTE(pOadInfo->oad)-1],0,sizeof(OOP_TGSETS_T));			
		}
	}
	else if(pOadInfo->oad == 0x310F0600)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			DB_Read_Normal(0,0x310F0600,&pDataCjPara->cfg310F,sizeof(OOP_EVTCFG_310F_T));
	}
	else if(pOadInfo->oad == 0x311C0600)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			DB_Read_Normal(0,0x311C0600,&pDataCjPara->by311CPara,sizeof(uint8));
	}
	else if(pOadInfo->oad == 0x311C0900)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			DB_Read_Normal(0,0x311C0900,&pDataCjPara->by311CEnable,sizeof(uint8));
	}
	else if(pOadInfo->oad == 0x60020800)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			DB_Read_Normal(0,0x60020800,&pDataCjPara->SeachMeterPara,sizeof(OOP_SEARCHPARAM_T));
	}
	else if(pOadInfo->oad == 0x60020900)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			DB_Read_Normal(0,0x60020900,&pDataCjPara->SeachMeterPara2,sizeof(OOP_TIMINGSEARCH_T));
	}
	else if(pOadInfo->oad == 0xF1010F00)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			DB_Read_Normal(0,0xF1010F00, &pDataCjPara->byMacCheck,1);
	}
	else if(pOadInfo->oad == 0xF2090600)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			DB_Read_Normal(0,0xF2090600,&pDataCjPara->freshPLCIntel,sizeof(OOP_TI_T));
	}
	else if(pOadInfo->oad == 0xF2090900)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			pDataCjPara->chanleChang = DB_Read_Normal(0,0xF2090900, &pDataCjPara->byHPLCChanle,1);
	}
	else if(pOadInfo->oad == 0xF2090B00)
	{
		TDataCjPara *pDataCjPara=pGetDataCjPara();
		if(NULL != pDataCjPara)
			pDataCjPara->areaDentify_switch = DB_Read_Normal(0, 0xF2090B00, &pDataCjPara->byHPLCArea, 1);
	}
	else if(pOadInfo->oad == 0x40010200)
	{
		TSysPara *pSyspara=pGetSysCfgPara();
	#if(VER_2022)
		OOP_OCTETVAR16_T addr;
		if(NULL != pSyspara)
		{
			if(pOadInfo->byLogicNo == 0)
			{				
				DB_Read_Normal(0,0x40010200,&addr,sizeof(OOP_OCTETVAR16_T));
				gdw698OCTETVAR16_TSA(&addr,&pSyspara->sysAddr,TD12);
			}
			else
			{
				Dbase_ReadNormal(pOadInfo->byLogicNo,0,0x40010200,&addr,sizeof(OOP_OCTETVAR16_T));
				gdw698OCTETVAR16_TSA(&addr,&pSyspara->MeterAddr,TD12);
			}
		}
	#else
		if(NULL != pSyspara)
		{
			if(pOadInfo->byLogicNo == 0)
				DB_Read_Normal(0,0x40010200,&pSyspara->sysAddr,sizeof(OOP_TSA_T));
			else
				Dbase_ReadNormal(pOadInfo->byLogicNo,0,0x40010200,&pSyspara->MeterAddr,sizeof(OOP_TSA_T));
		}
	#endif	
	}
	else if(pOadInfo->oad ==0x40180200)
	{
		OOP_RATETARIFF_T ratepara;
		memset(&ratepara,0,sizeof(OOP_RATETARIFF_T));
		Dbase_ReadNormal(pOadInfo->byLogicNo,0,0x40180200,&ratepara,sizeof(OOP_RATETARIFF_T));
		freshRatePrice(&ratepara);
	}
// 	else if(pOadInfo->oad == 0x40300200)
// 	{
// 		TDataCjPara *pDataCjPara=pGetDataCjPara();
// 		DB_Read_Normal(0,0x40300200,&pDataCjPara->voltagePara,sizeof(OOP_VOLTPARAM_T));
// 	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_GetMPCfg
//	函数功能 : 获得指定(序号)读取测量点(部分基本信息)
//	处理过程 :
//	备    注 :
//	作    者 : wangbw
//	时    间 : 2015年12月30日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPSeq, 序号
//			   TMetCfg_Base 测量点(部分基本信息)
///////////////////////////////////////////////////////////////
BOOL sys_GetMPCfg(uint16 wMPSeq,TMetCfg_Base *pCfg)
{
OOP_METER_T *pMetercfg=pGetParaMeter(wMPSeq);

	if(NULL != pMetercfg)
	{
		if(pMetercfg->nIndex == wMPSeq)
		{
			pCfg->wMPNo		= wMPSeq;
			pCfg->byUserType	= pMetercfg->basic.userType;
			pCfg->byProtocolNo	= pMetercfg->basic.protocol;
			memcpy(&pCfg->meter_addr,&pMetercfg->basic.tsa,sizeof(TSA));
			memcpy(&pCfg->cll_addr,&pMetercfg->extend.add,sizeof(TSA));
			pCfg->byBaud	= pMetercfg->basic.baud;
			pCfg->dwPortOAD = pMetercfg->basic.port.value;
			return TRUE;
		}
		else
			pCfg->wMPNo = 0;
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetMPCfg
//	函数功能 : 获得指定(地址)测量点(基本信息)
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2022年3月30日
//	返 回 值 : BOOL
//	参数说明 : 
///////////////////////////////////////////////////////////////
BOOL GetMPCfg(TSA *psa,OOP_METER_BASIC_T *pBasicCfg)
{
OOP_METER_T *pMetercfg=NULL;
uint16 wI;

	for(wI=1;wI<=MAX_MP_NUM;wI++)
	{
		pMetercfg = pGetParaMeter(wI);
		if(pMetercfg==NULL)
			continue;
		if(!pMetercfg->nIndex)
			continue;
		if(memcmp(&psa->addr[0],&pMetercfg->basic.tsa.addr[0],(psa->len+1))==0)
		{
			memcpy(pBasicCfg,&pMetercfg->basic,sizeof(OOP_METER_BASIC_T));
			return TRUE;
		}
	}
	return FALSE;
}

BOOL GetMPAddr(uint16 wMPSeqNo,TSA *sa)
{
TMetCfg_Base Cfg;

	if(sys_GetMPCfg(wMPSeqNo,&Cfg))
	{
		memcpy(sa,&Cfg.meter_addr,sizeof(TSA));
		return TRUE;
	}
	return FALSE;
}

void del_safemode(OI oii)
{
TSUp698Para *pSUp698Para=pGetSUp698Para();
uint16 i,j,num=0;
BOOL bRc=FALSE;

	if (pSUp698Para->safeCfg.nNum > OOP_MAX_SECURITYOBJ)
		pSUp698Para->safeCfg.nNum = OOP_MAX_SECURITYOBJ;
	num = pSUp698Para->safeCfg.nNum;
	for (i=0; i<num; i++)
	{//查找是否存在
		if(pSUp698Para->safeCfg.mode[i].object == oii)
		{
			bRc = TRUE;
			for (j=i+1; j<num; j++)
			{
				memcpy(&pSUp698Para->safeCfg.mode[j-1],&pSUp698Para->safeCfg.mode[j],sizeof(SECURITYMODE));
			}
			pSUp698Para->safeCfg.nNum--;
			break;
		}
	}
	if (bRc)
		DB_Write_Normal(0,0xF1010300, &pSUp698Para->safeCfg,sizeof(OOP_SCURITYMODE_T));
}

void add_safemode(SECURITYMODE *psafemode)
{
TSUp698Para *pSUp698Para=pGetSUp698Para();
uint16 i;
BOOL bRc=FALSE;
OOP_SCURITYMODE_T cfg={0};

	if(NULL == pSUp698Para)
		return;
	if (pSUp698Para->safeCfg.nNum > OOP_MAX_SECURITYOBJ)
		pSUp698Para->safeCfg.nNum = OOP_MAX_SECURITYOBJ;
	for (i=0; i<pSUp698Para->safeCfg.nNum; i++)
	{//先查找是否已存在
		if(pSUp698Para->safeCfg.mode[i].object == psafemode->object)
		{
			bRc = TRUE;
			memcpy(&pSUp698Para->safeCfg.mode[i],psafemode,sizeof(SECURITYMODE));
			break;
		}
	}
	//未找到
	if (bRc == FALSE)
	{
		if (pSUp698Para->safeCfg.nNum < OOP_MAX_SECURITYOBJ)
		{
			memcpy(&pSUp698Para->safeCfg.mode[cfg.nNum],psafemode,sizeof(SECURITYMODE));
			pSUp698Para->safeCfg.nNum++;
			bRc = TRUE;
		}
	}
	if (bRc)
		DB_Write_Normal(0,0xF1010300, &pSUp698Para->safeCfg,sizeof(OOP_SCURITYMODE_T));
}

BOOL MP_IsValid(uint16 wMPNo)
{//测量点是否有效
OOP_METER_T *pCfg=pGetParaMeter(wMPNo);

	if (NULL != pCfg)
		return (pCfg->nIndex == wMPNo);
	return FALSE;
}

TDataCjPara *pGetDataCjPara(void)
{
	return gpdataCjPara;
}

static void _InitReadMeterSPPara(TDataSPCjPara *pDataSPCjPara,uint8 byUser)
{
	pDataSPCjPara->byMonData = BIT1;
	pDataSPCjPara->singleCURVDI	= 0x06100101;
	pDataSPCjPara->byCjZBEvent	= 1;			//通过载波定时抄读事件
	if(byUser==MAR_STANDARD)
	{
		pDataSPCjPara->singleCURVDI	= 0x061001FF;
		pDataSPCjPara->byCjOffset_0	= 1;		//向前推一个周期
		pDataSPCjPara->curve_Frz_real = BIT1;
	}
	else
	{
		if((byUser==MAR_ZHE_JIANG) || (byUser==MAR_HE_NAN)
			||(byUser==MAR_SI_CHUAN)||(byUser==MAR_AN_HUI))
			pDataSPCjPara->byCjOffset_0	= 1;//向前推一个周期
		else
			pDataSPCjPara->byCjOffset_0	= 0;//采集当前周期
		//
		pDataSPCjPara->byFrz_Day = BIT1;
		if(byUser==MAR_HE_NAN)
		{
			pDataSPCjPara->byMonData = BIT0;
			pDataSPCjPara->byFrz_Day |= BIT0;
		}
		else if(byUser==MAR_HU_BEI)
		{
			pDataSPCjPara->byFrz_Day |= BIT2;
			pDataSPCjPara->byBCFrzDays = 7;
		}
		else if(byUser==MAR_XI_ZANG)
		{
			pDataSPCjPara->byFrz_Day |= BIT0;
		}
		else if(byUser==MAR_XB_SHAN_XI)
		{
			pDataSPCjPara->byCjExtFunc |= BIT0;
		}
		if((byUser==MAR_SHAN_DONG)||(byUser==MAR_CHONG_QING))
			pDataSPCjPara->curve_Frz_real = BIT0;
		if(byUser==MAR_JIANG_SU)
		{
			pDataSPCjPara->wFrz_JSR_DataS = 0xFFFB;//结算日数据源是否来自于终端冻结(BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结)
			pDataSPCjPara->curve_Frz_real = BIT1;
		}
		if(byUser==MAR_SHAN_DONG)
		{
			//1分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
			pDataSPCjPara->wCurv_MIN1_DataS	= 0xFFFF;		//所有表来自终端冻结
			//5分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
			pDataSPCjPara->wCurv_MIN5_DataS	= 0xFFFF;		//所有表来自终端冻结
			//15分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
			pDataSPCjPara->wCurv_MIN15_DataS=  ( 1<<(1-1) );//交采（规约号1） 来自于终端冻结
			//60分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
			pDataSPCjPara->wCurv_HOUR_DataS=  ( 1<<(1-1));	//交采（规约号1） 来自于终端冻结
			//禁止通过载波定时抄读事件
			pDataSPCjPara->byEvent3011 = 1;
		}
		if(byUser==MAR_LIAO_NING)
		{
			pDataSPCjPara->byEventFunc = BIT0|BIT1;
			pDataSPCjPara->byFrz_Day |= BIT0|BIT2;
			pDataSPCjPara->byBCFrzDays = 1;
			pDataSPCjPara->wCurv_MIN5_DataS	= 0xFFFF;
			pDataSPCjPara->curve_Frz_real = BIT1;
		}
		if(byUser == MAR_JI_LIN)
		{
			pDataSPCjPara->curve_Frz_real = BIT1;//BIT0:分钟冻结遥测量来自实时转存;BIT1:表内无电能曲线时实时转
			pDataSPCjPara->byMonData = BIT0;//645月冻结来源 BIT0: 月末日冻结,BIT1:结算日
//..			pDataSPCjPara->byFrz_Day |= BIT0;//BIT0:日冻结时标不对时,用实时转存,BIT1:时标不对时,不存储,BIT2:交采是否需要补存日冻结
		}
		if(byUser==MAR_NING_XIA)
		{					
			pDataSPCjPara->byMonData = BIT1;
			pDataSPCjPara->byFrz_Day = BIT1;
			pDataSPCjPara->curve_Frz_real = BIT1;	//表内没有时实时转
		}
		else if(byUser==MAR_JIANG_XI)
		{
		#if(defined _USE_SERIALMANAGER)//集中器抄不到实时转
			pDataSPCjPara->byFrz_Day = BIT0 | BIT1;//采用BIT0时定时转存
		#endif
		}
		else if(byUser==MAR_AN_HUI)
		{
			pDataSPCjPara->byEventFunc = BIT0|BIT1;
		}
		else if(byUser == MAR_HEI_LONG_JIANG)
		{
			pDataSPCjPara->byEventFunc = BIT0 | BIT1;
			pDataSPCjPara->curve_Frz_real = BIT1;//BIT0:分钟冻结遥测量来自实时转存;BIT		
			pDataSPCjPara->singleCURVDI = 0x061001FF;
//..		pDataSPCjPara->byFrz_Day |= BIT1;//BIT0:日冻结时标不对时,用实时转存,BIT1:时标不对时,不对时,不存储,BIT2:交采是否需要补存日冻结			
		}
		else if(byUser==MAR_XIN_JIANG)
		{
			pDataSPCjPara->wCurv_MIN15_DataS = (1<<1);
			pDataSPCjPara->wCurv_HOUR_DataS=  (1<<1);
		}
	}
}

BOOL IsRealToFrz(uint8 byTaskType,uint8 byProcolNo)
{//该任务的规约数据是否来自于实时转
TDataSPCjPara *pDataSPCjPara=pGetDataSPCjPara();
uint8 byOffset=(uint8)(byProcolNo-1);

	if(((byTaskType == TT_FRZ_DAY)&&(pDataSPCjPara->wFRZ_DAY_DataS & (1<<byOffset)))
		||((byTaskType == TT_CURV_HOUR)&&(pDataSPCjPara->wCurv_HOUR_DataS & (1<<byOffset)))
		||((byTaskType == TT_CURV_15MIN)&&(pDataSPCjPara->wCurv_MIN15_DataS & (1<<byOffset)))
		||((byTaskType == TT_CURV_1MIN)&&(pDataSPCjPara->wCurv_MIN1_DataS & (1<<byOffset)))
		||((byTaskType == TT_CURV_5MIN)&&(pDataSPCjPara->wCurv_MIN5_DataS & (1<<byOffset)))
		||((byTaskType == TT_FRZ_JSR) && (pDataSPCjPara->wFrz_JSR_DataS & (1<<byOffset))))
		return TRUE;	
	return FALSE;
}

static void _initDataCjPara(void)
{
TDataCjPara *pDataCjPara;
uint8 *pBuf;
uint32 i,calSum=0xDF620301;
BOOL bRc=FALSE;
TUsrCfg_6203 cfg={0};

	gpdataCjPara	= MemAlloc(sizeof(TDataCjPara));
	gpDataSPCjPara	= MemAlloc(sizeof(TDataSPCjPara));
	pDataCjPara		= gpdataCjPara;
	pDataCjPara->MPFail	= MemAlloc(MAX_MP_NUM*sizeof(uint8));
	pDataCjPara->failTimes	= MemAlloc(MAX_MP_NUM*sizeof(uint8));
	
	DB_Read_Normal(0,0x310f0600,&pDataCjPara->cfg310F,sizeof(OOP_EVTCFG_310F_T));

	DB_Read_Normal(0,0x311C0900,&pDataCjPara->by311CEnable,sizeof(uint8));
	DB_Read_Normal(0,0x311C0600,&pDataCjPara->by311CPara,sizeof(uint8));
	DB_Read_Normal(0,0x60020800,&pDataCjPara->SeachMeterPara,sizeof(OOP_SEARCHPARAM_T));
	DB_Read_Normal(0,0x60020900,&pDataCjPara->SeachMeterPara2,sizeof(OOP_TIMINGSEARCH_T));
	DB_Read_Normal(0,0xF2090600,&pDataCjPara->freshPLCIntel,sizeof(OOP_TI_T));
	if(!DB_Read_Normal(0,0xF1010F00,&pDataCjPara->byMacCheck,1))
		pDataCjPara->byMacCheck	= 1;
	pDataCjPara->chanleChang = DB_Read_Normal(0,0xF2090900,&pDataCjPara->byHPLCChanle,1);
	pDataCjPara->areaDentify_switch = DB_Read_Normal(0, 0xF2090B00, &pDataCjPara->byHPLCArea, 1);
	//特殊专用配置参数初始化
	bRc	= DB_Read_Normal(0,0x62030001,gpDataSPCjPara,sizeof(TDataSPCjPara));
	if(bRc)
	{
		pBuf	= (uint8*)gpDataSPCjPara;
		pBuf	+= 4;
		for(i=0;i<sizeof(TDataSPCjPara)-8;i++)
			calSum	+= pBuf[i];
		if(gpDataSPCjPara->crc != calSum)
			bRc	= FALSE;
	}
	if(!bRc)
	{//没有或者错误
		bRc	= DB_Read_Normal(0,0xDFDF6203,&cfg,sizeof(cfg));
		if(!bRc)
			cfg.byUsrType	= MAR_STANDARD;
		_InitReadMeterSPPara(gpDataSPCjPara,cfg.byUsrType);
	}
}

void initSCH(uint16 wGenSchNum,uint16 wEventSchNum,uint16 wTranSchNum,uint16 wRePortSchNum)
{
uint32 dwMax,dwNum=0;
uint16 wJ,i;

	if(wTranSchNum)
	{
		gpSchTrans	= MemAlloc(wTranSchNum*sizeof(OOP_PLAN_TRANS_T));
		dwMax = gdw698_get_storage_num(0x60180200);
		if(dwMax)
			os_Sleep(1000);
		for(i=0;i<3;i++)
		{
			dwNum = 0;
			dwMax = gdw698_get_storage_num(0x60180200);
			for (wJ=1; (wJ<=wTranSchNum)&&(dwNum<dwMax); wJ++)
			{
				if (DB_Read_Normal(wJ, 0x60180200, &gpSchTrans[wJ-1],sizeof(OOP_PLAN_TRANS_T)))
				{
					if ((gpSchTrans[wJ-1].planID >= 1) && (gpSchTrans[wJ-1].planID <= wTranSchNum))
					{
						dwNum += 1;
					}
					else
						gpSchTrans[wJ-1].planID	= 0;
				}
				else
					gpSchTrans[wJ-1].planID	= 0;
			}
			if(dwNum == dwMax)
				break;
			Trace("init%d trans plan[%d]_real[%d]",i,dwMax,dwNum);
			os_Sleep(1000);
		}		
	}
	if(wEventSchNum)
	{
		gpSchEvent	= MemAlloc(wEventSchNum*sizeof(OOP_PLAN_EVENT_T));
		dwMax = gdw698_get_storage_num(0x60160200);
		if(dwMax == 0)
			os_Sleep(1000);
		for(i=0;i<3;i++)
		{
			dwNum = 0;
			dwMax = gdw698_get_storage_num(0x60160200);
			for (wJ=1;(wJ<=wEventSchNum)&&(dwNum<dwMax); wJ++)
			{
				if (DB_Read_Normal(wJ, 0x60160200, &gpSchEvent[wJ-1],sizeof(OOP_PLAN_EVENT_T)))
				{
					if ((gpSchEvent[wJ-1].planID >= 1) && (gpSchEvent[wJ-1].planID <= wEventSchNum))
					{
						dwNum += 1;
					}
					else
						gpSchEvent[wJ-1].planID	= 0;
				}
				else
					gpSchEvent[wJ-1].planID	= 0;
			}
			if(dwNum == dwMax)
				break;
			Trace("init%d event plan[%d]_real[%d]",i,dwMax,dwNum);
			os_Sleep(1000);
		}	
	}	
	if(wGenSchNum)
	{
		_initDataCjPara();
		gpSchGen	= MemAlloc(wGenSchNum*sizeof(OOP_PLAN_NORMAL_T));
		dwMax	= gdw698_get_storage_num(0x60140200);
		if(dwMax == 0)
			os_Sleep(1000);
		for(i=0;i<3;i++)
		{
			dwNum	= 0;
			dwMax	= gdw698_get_storage_num(0x60140200);
			for (wJ=1;(wJ<=wGenSchNum)&&(dwNum<dwMax);wJ++)
			{
				if (DB_Read_Normal(wJ, 0x60140200, &gpSchGen[wJ-1],sizeof(OOP_PLAN_NORMAL_T)))
				{
					if ((gpSchGen[wJ-1].planID >= 1)
						&& (gpSchGen[wJ-1].planID <= wGenSchNum))
					{
						dwNum += 1;
					}
					else
						gpSchGen[wJ-1].planID	= 0;
				}
				else
					gpSchGen[wJ-1].planID	= 0;
			}
			if(dwNum == dwMax)
				break;
			Trace("init%d general plan[%d]_real[%d]",i,dwMax,dwNum);
			os_Sleep(1000);
		}		
	}	
	if(wRePortSchNum)
	{
		gpSchReport = MemAlloc(wRePortSchNum*sizeof(OOP_PLAN_REPORT_T));
		for(i=0;i<3;i++)
		{		
			dwNum = 0;
			dwMax = gdw698_get_storage_num(0x601C0200);
			for (wJ=1; (wJ<=wRePortSchNum)&&(dwNum<dwMax); wJ++)
			{
				if (DB_Read_Normal(wJ, 0x601C0200, &gpSchReport[wJ-1],sizeof(OOP_PLAN_REPORT_T)))
				{
					if ((gpSchReport[wJ-1].planID >= 1) && (gpSchReport[wJ-1].planID <= wRePortSchNum))
					{
						dwNum += 1;
					}
					else
						gpSchReport[wJ-1].planID	= 0;
				}
				else
					gpSchReport[wJ-1].planID	= 0;
				
			}
			if(dwNum == dwMax)
				break;
			Trace("init%d report plan[%d]_real[%d]",i,dwMax,dwNum);
			os_Sleep(1000);
		}		
	}
}

OOP_PLAN_NORMAL_T *pGetGenSch(uint8 scheme_no)
{
	if(((uint8)(scheme_no-1) < MAX_SCH_GENERAL)&&(NULL != gpSchGen))
	{
		return &gpSchGen[scheme_no-1];
	}
	return NULL;
}

BOOL add_sch698_gen(OOP_PLAN_NORMAL_T *psch)
{
	if(((uint16)(psch->planID-1) < MAX_SCH_GENERAL)&&(NULL != gpSchGen))
		memcpy(&gpSchGen[psch->planID-1],psch,sizeof(OOP_PLAN_NORMAL_T) );
	return DB_Write_Normal(psch->planID, 0x60140200, psch, sizeof(OOP_PLAN_NORMAL_T));
}

BOOL del_sch698_gen(uint16 scheme_no)
{
	return DB_Delete_Normal(scheme_no, 0x60140200);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_gen_sch_No_CSDD
//	函数功能 :
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月16日
//	返 回 值 : BOOL
//	参数说明 : uint8 bySchNo,
//				uint16 wNo,
//				CSD *pCSD
///////////////////////////////////////////////////////////////
BOOL get_gen_sch_No_CSDD(uint8 bySchNo,uint16 wNo,CSD *pCSD)
{
OOP_PLAN_NORMAL_T *pSch;

	pSch	= pGetGenSch(bySchNo);
	if(NULL != pSch)
	{
		if(wNo < pSch->recdCol.num)
		{
			memcpy(pCSD, &pSch->recdCol.csd[wNo], sizeof(CSD));
			return TRUE;
		}
	}
	return FALSE;
}

BOOL read_sch698_gen(uint8 scheme_no,OOP_PLAN_NORMAL_T *schinfo)
{
OOP_PLAN_NORMAL_T *sch = pGetGenSch(scheme_no);

	if (sch != NULL)
	{
		memcpy(schinfo, sch, sizeof(OOP_PLAN_NORMAL_T));
		return (sch->planID == scheme_no);
	}
	return FALSE;
}

OOP_PLAN_EVENT_T *_pGetEventSch(uint8 scheme_no)
{
    if(((uint16)(scheme_no-1) < MAX_SCH_EVENT)&&(NULL != gpSchEvent))
	{
		return &gpSchEvent[scheme_no-1];
	}
	return NULL;
}

BOOL add_sch698_event(OOP_PLAN_EVENT_T *psch)
{
	if(((uint16)(psch->planID-1) < MAX_SCH_EVENT)&&(NULL != gpSchEvent))
		memcpy(&gpSchEvent[psch->planID-1],psch,sizeof(OOP_PLAN_EVENT_T) );
 	return DB_Write_Normal(psch->planID, 0x60160200, psch, sizeof(OOP_PLAN_EVENT_T));
}

BOOL del_sch698_event(uint8 scheme_no)
{
	return DB_Delete_Normal(scheme_no, 0x60160200);
}

BOOL read_sch698_event(uint8 scheme_no,OOP_PLAN_EVENT_T *schinfo)
{
OOP_PLAN_EVENT_T *pEventSch=_pGetEventSch(scheme_no);

	if(NULL != pEventSch)
	{
		memcpy(schinfo,pEventSch,sizeof(OOP_PLAN_EVENT_T));
		return (schinfo->planID == scheme_no);
	}
	return FALSE;
}

BOOL set_event_up_status(uint8 sch_no,uint8 status)
{
OOP_PLAN_EVENT_T cfg;

	if (read_sch698_event(sch_no, &cfg))
	{
		cfg.bReport = status;
		return add_sch698_event(&cfg);
	}
	return FALSE;
}

BOOL set_event_up_channal(uint8 sch_no,OOP_PLAN_EVENT_CHANNEL_T *pChannel)
{
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : get_event_sch_No_ROAD
//	函数功能 : 获得指定事件方案的第wNo个ROAD
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月18日
//	返 回 值 : BOOL
//	参数说明 : uint8 bySchNo,
//				uint16 wNo,
//				ROAD *pRoad
///////////////////////////////////////////////////////////////
OOP_ROAD_T* get_event_sch_No_ROAD(uint8 bySchNo,uint16 wNo)
{
OOP_PLAN_EVENT_T *pSch;
uint16 wNum,wI;

	pSch	= _pGetEventSch(bySchNo);
	if(NULL != pSch)
	{
		wNum=(uint16)(pSch->events.nNum);
		for(wI=0;wI<wNum;wI++)
		{
			if(wNo == wI)
				return &pSch->events.cols[wI];
		}
	}
	return NULL;
}

BOOL oadIsInEventSch(uint16 wNo,uint32 oad)
{
OOP_PLAN_EVENT_T *pSch;
uint16 wSchNo = 0;
uint8 byClass = 0;
TSUp698Para *pUpPara=pGetSUp698Para();
TMetCfg_Base cfg;

	if( oi2class(HIWORD(oad),&byClass) )
	{
		if((byClass!=24) && (byClass!=7))
			return	FALSE;
	}
	if(!sys_GetMPCfg(wNo,&cfg))
		return FALSE;
	if( (pUpPara->byUpOADFlag&BIT0) && (oad==0x30110200) && HIWORD(cfg.dwPortOAD)==0xF209 )
		return TRUE;
	for (wSchNo=1;wSchNo<=MAX_SCH_EVENT;wSchNo++)
	{
		pSch	= _pGetEventSch((uint8)wSchNo);
		if(NULL != pSch)
		{
			uint16 wNum=(uint16)(pSch->events.nNum),wI;
			if( pSch->planID == 0 )
				continue;
			if( !pSch->bReport )
				continue;
			if( !AddrIsInMSP(&cfg.meter_addr,&pSch->ms) )
				continue;
			if((pSch->nType == 1) || (pSch->nType == 3))
				return TRUE;
			for(wI=0;wI<wNum;wI++)
			{
				if( pSch->events.cols[wI].oadMain.value == oad )
					return TRUE;
			}
		}
	}
	/*if(HIWORD(cfg.dwPortOAD) == 0xF209)
	{//载波表停上电通过
		if(oad == 0x30110200)
			return TRUE;
	}*/
	return FALSE;
}

OOP_PLAN_TRANS_T *_pGetTransSch(uint8 scheme_no)
{
    if(((uint16)(scheme_no-1)  >= MAX_SCH_TRANS)||(NULL == gpSchTrans))
		return NULL;
	if(gpSchTrans[scheme_no-1].planID == scheme_no)
	{
		return &gpSchTrans[scheme_no-1];
	}
	return NULL;
}

BOOL add_sch698_trans(OOP_PLAN_TRANS_T *psch)
{
BOOL bResult=FALSE;

	if((uint16)(psch->planID-1) >= MAX_SCH_TRANS)
		return FALSE;
	if (DB_Write_Normal(psch->planID, 0x60180200, psch, sizeof(OOP_PLAN_TRANS_T)))
	{
		bResult = TRUE;
		memcpy(&gpSchTrans[psch->planID-1],psch,sizeof(OOP_PLAN_TRANS_T));
	}
	return bResult;
}

#if(VER_2022)
BOOL add_meter_secerit(OOP_PLAN_ENCRYPT_T *schinfo)
{
BOOL bResult=FALSE;

	if((uint16)(schinfo->planID-1) >= 255)
		return FALSE;
	if (DB_Write_Normal(schinfo->planID, 0x601E0200, schinfo, sizeof(OOP_PLAN_ENCRYPT_T)))
	{
		bResult = TRUE;
		DB_Delete_Normal(schinfo->planID,0x60200200); 
		//.memcpy(&gpSchGen[schinfo->planID-1],schinfo,sizeof(OOP_PLAN_ENCRYPT_T));
	}
	return bResult;
}
#else
BOOL add_meter_secerit(OOP_PLAN_METER_SEC_T *schinfo)
{
BOOL bResult=FALSE;

	if((uint16)(schinfo->planID-1) >= MAX_SCH_GENERAL)
		return FALSE;
	if (DB_Write_Normal(schinfo->planID, 0x601E0200, schinfo, sizeof(OOP_PLAN_METER_SEC_T)))
	{
		bResult = TRUE;
		memcpy(&gpSchGen[schinfo->planID-1],schinfo,sizeof(OOP_PLAN_METER_SEC_T));
	}
	return bResult;
}
#endif

BOOL del_sch698_trans(uint8 scheme_no,TSA *psa)
{
BOOL bResult=FALSE;
int32 i= 0,j = 0;

	if(psa==NULL)
	{
		if (DB_Delete_Normal(scheme_no, 0x60180200))
		{
			bResult = TRUE;
		}
		return bResult;
	}	
 	if(((uint16)(scheme_no-1) >= MAX_SCH_TRANS)||(NULL == gpSchTrans))
		return FALSE;
	if(gpSchTrans[scheme_no-1].planID == scheme_no)
	{
		//删除地址
		for(i=0;i<gpSchTrans[scheme_no-1].value.nNum;i++)
		{
			if( comp_TSA_addr(psa,&gpSchTrans[scheme_no-1].value.info[i].addr)==0 )
			{
				for (j=i+1;j<gpSchTrans[scheme_no-1].value.nNum;j++)
					memcpy(&gpSchTrans[scheme_no-1].value.info[j-1],&gpSchTrans[scheme_no-1].value.info[j],sizeof(OOP_TRANS_INFO_T));
				if(gpSchTrans[scheme_no-1].value.nNum)
					gpSchTrans[scheme_no-1].value.nNum--;
				break;
			}
		}
	}
	return bResult;
}

BOOL read_sch698_trans(uint8 scheme_no,OOP_PLAN_TRANS_T *schinfo)
{
OOP_PLAN_TRANS_T *sch = _pGetTransSch(scheme_no);

	if (sch != NULL)
	{
		if(sch->planID==0) return FALSE;
		memcpy(schinfo, sch, sizeof(OOP_PLAN_TRANS_T));
		return TRUE;
	}
	return FALSE;
}

BOOL oadIsInTransSch(uint16 wNo,uint32 oad)
{
OOP_PLAN_TRANS_T *pSch;
uint16 wSchNo = LLBYTE(oad);
TSA sa;

	GetMPAddr(wNo,&sa);
	pSch	= _pGetTransSch((uint8)wSchNo);
	if(NULL != pSch)
	{
		uint16 wNum=pSch->value.nNum,wI;
		for(wI=0;wI<wNum;wI++)
		{
			if( comp_TSA_addr(&sa,&pSch->value.info[wI].addr) )
				continue;
			if( pSch->value.info[wI].flag.bReport )
				return TRUE;
		}
	}
	return FALSE;
}

OOP_PLAN_REPORT_T *pGetReportSch(uint8 scheme_no)
{
	if(((uint16)(scheme_no-1) < MAX_SCH_REPORT)&&(NULL != gpSchReport))
	{
		return &gpSchReport[scheme_no-1];
	}
	return NULL;
}

BOOL add_sch698_report(OOP_PLAN_REPORT_T *psch)
{
BOOL bResult=FALSE;

	if((uint16)(psch->planID-1) >= MAX_SCH_REPORT)
		return FALSE;
	if (DB_Write_Normal(psch->planID, 0x601C0200, psch, sizeof(OOP_PLAN_REPORT_T)))
	{
		bResult = TRUE;
		if(NULL != gpSchReport)
			memcpy(&gpSchReport[psch->planID-1],psch,sizeof(OOP_PLAN_REPORT_T));
	}
	return bResult;
}

BOOL del_sch698_report(uint8 scheme_no)
{
BOOL bResult=FALSE;

	if(scheme_no == 0)
		return FALSE;
	if (DB_Delete_Normal(scheme_no, 0x601C0200))
	{
		bResult = TRUE;
		if((NULL != gpSchReport)&&(scheme_no <= MAX_SCH_REPORT))
			memset(&gpSchReport[scheme_no-1],0,sizeof(OOP_PLAN_REPORT_T));
	}
	return bResult;
}

BOOL read_sch698_report(uint8 scheme_no,OOP_PLAN_REPORT_T *schinfo)
{
OOP_PLAN_REPORT_T *sch = pGetReportSch(scheme_no);

	if (sch != NULL)
	{
		memcpy(schinfo, sch, sizeof(OOP_PLAN_REPORT_T));
		return TRUE;
	}
	return FALSE;
}

BOOL GetschInfo(uint8 bytaskType,uint8 byShemeNo,uint8 *psch698)
{
uint16 wJ;

	if(byShemeNo==0) return FALSE;
	if(bytaskType == TT_DATA_CJ)
	{
		if(NULL != gpSchGen)
		{
			for (wJ=1; wJ<=MAX_SCH_GENERAL; wJ++)
			{
				if(gpSchGen[wJ-1].planID == byShemeNo)
				{
					memcpy(psch698,(uint8 *)&gpSchGen[wJ-1],sizeof(OOP_PLAN_NORMAL_T));
					return TRUE;
				}				
			}
		}
	}
	else if(bytaskType == TT_EVENT_CJ)
	{
		if(NULL != gpSchEvent)
		{
			for (wJ=1; wJ<=MAX_SCH_EVENT; wJ++)
			{
				if(gpSchEvent[wJ-1].planID == byShemeNo)
				{
					memcpy(psch698,(uint8 *)&gpSchEvent[wJ-1],sizeof(OOP_PLAN_EVENT_T));
					return TRUE;
				}				
			}
		}
	}
	else if(bytaskType == TT_TRANS_CJ)
	{
		if(NULL != gpSchTrans)
		{
			for (wJ=1; wJ<=MAX_SCH_TRANS; wJ++)
			{
				if(gpSchTrans[wJ-1].planID == byShemeNo)
				{
					memcpy(psch698,(uint8 *)&gpSchTrans[wJ-1],sizeof(OOP_PLAN_EVENT_T));
					return TRUE;
				}				
			}
		}
	}
	else if(bytaskType == TT_REPORT)
	{
		if(NULL != gpSchReport)
		{
			for (wJ=1; wJ<=MAX_SCH_REPORT; wJ++)
			{
				if(gpSchReport[wJ-1].planID == byShemeNo)
				{
					memcpy(psch698,(uint8 *)&gpSchReport[wJ-1],sizeof(OOP_PLAN_REPORT_T));
					return TRUE;
				}				
			}
		}
	}
	return FALSE;
}

void chinaInfoWrite(uint8 byType,uint8 byBNo,uint32 dwTime,BOOL bRead,char *pszInfo, uint8 byLen )
{
}

uint16 GetMeterNumOfMSP(MSP *ms)
{
TMetCfg_Base Cfg;
uint16 wNum=0,wNo,i,byValid;

	for(wNo=1;wNo<MAX_MP_NUM;wNo++)
	{
		if(!sys_GetMPCfg(wNo,&Cfg))
			continue;
		if( (HIWORD(Cfg.dwPortOAD)!=0xF201)
			&& (HIWORD(Cfg.dwPortOAD)!=0xF208)
			&& (HIWORD(Cfg.dwPortOAD)!=0xF209)&&(HIWORD(Cfg.dwPortOAD)!=0xF20B))
			continue;

		switch(ms->choice)
		{
		case 1:	//全部用户地址
			wNum++;
			break;
		case 2: //一组用户类型
			for(i=0;i<ms->mst.size;i++)
			{
				if(Cfg.byUserType == ms->mst.type[i])
				{
					wNum++;
					break;
				}
			}
			break;
		case 3: //一组用户地址
			for(i=0;i<ms->msa.size;i++)
			{
				if(comp_TSA_addr(&Cfg.meter_addr,&ms->msa.add[i]) == 0)
				{
					wNum++;
					break;
				}
			}
			break;
		case 4: //一组配置序号
			for(i=0;i<ms->msi.size;i++)
			{
				if(wNo == ms->msi.idx[i])
				{
					wNum++;
					break;
				}
			}
			break;
		case 5: //一组用户类型区间
			for(i=0;i<ms->msrt.size;i++)
			{
				byValid	= 0;
				switch(ms->msrt.region[i].nType)
				{
				case 0: //前闭后开    （0），
					if((Cfg.byUserType >= ms->msrt.region[i].start) && (Cfg.byUserType < ms->msrt.region[i].end))
						byValid	= 1;
					break;
				case 1: //前开后闭    （1），
					if((Cfg.byUserType > ms->msrt.region[i].start) && (Cfg.byUserType <= ms->msrt.region[i].end))
						byValid	= 1;
					break;
				case 2: //前闭后闭    （2），
					if((Cfg.byUserType >= ms->msrt.region[i].start) && (Cfg.byUserType <= ms->msrt.region[i].end))
						byValid	= 1;
					break;
				case 3: // 前开后开    （3）
					if((Cfg.byUserType > ms->msrt.region[i].start) && (Cfg.byUserType < ms->msrt.region[i].end))
						byValid	= 1;
					break;
				}
				if(byValid)
				{
					wNum++;
					break;
				}
			}
			break;
		case 6: //一组用户地址区间
			for(i=0;i<ms->msra.size;i++)
			{
				byValid	= 0;
				switch(ms->msra.region[i].nType)
				{
				case 0: //前闭后开    （0），
					if((comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].start) >= 0)  && (comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].end) < 0))
						byValid	= 1;
					break;
				case 1: //前开后闭    （1），
					if((comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].start) > 0)  && (comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].end) <= 0))
						byValid	= 1;
					break;
				case 2: //前闭后闭    （2），
					if((comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].start) >= 0)  && (comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].end) <= 0))
						byValid	= 1;
					break;
				case 3: // 前开后开    （3）
					if((comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].start) > 0)  && (comp_TSA_addr(&Cfg.meter_addr, &ms->msra.region[i].end) < 0))
						byValid	= 1;
					break;
				}
				if(byValid)
				{
					wNum++;
					break;
				}
			}
			break;
		case 7: //一组配置序号区间
			for(i=0;i<ms->msri.size;i++)
			{
				byValid	= 0;
				switch(ms->msri.region[i].nType)
				{
				case 0: //前闭后开    （0），
					if((wNo >= ms->msri.region[i].start) && (wNo < ms->msri.region[i].end))
						byValid	= 1;
					break;
				case 1: //前开后闭    （1），
					if((wNo > ms->msri.region[i].start) && (wNo <= ms->msri.region[i].end))
						byValid	= 1;
					break;
				case 2: //前闭后闭    （2），
					if((wNo >= ms->msri.region[i].start) && (wNo <= ms->msri.region[i].end))
						byValid	= 1;
					break;
				case 3: // 前开后开    （3）
					if((wNo > ms->msri.region[i].start) && (wNo < ms->msri.region[i].end))
						byValid	= 1;
					break;
				}
				if(byValid)
				{
					wNum++;
					break;
				}
			}
			break;
		case 8: //一组设备类型
			for(i=0;i<ms->msdt.size;i++)
			{
				OOP_METER_T tpara;
				uint16 j = 0;
				BOOL bfined = FALSE;
				if( !GetMeterCfg(&Cfg.meter_addr,&tpara) )
					break;
				for(j=0;j<tpara.annex.nNum;j++)
				{
					if( tpara.annex.annexObj[j].oad.value == 0x40360200 && (ms->msdt.type[i] == 
						MW(tpara.annex.annexObj[j].value[0],tpara.annex.annexObj[j].value[1])) )
					bfined = TRUE;
					break;
				}	
				if(bfined)
				{
					wNum++;
					break;
				}
			}
			break;
		case 9: //特定逻辑地址
			for(i=0;i<ms->msv.size;i++)
			{				
				if(ms->msv.vxd[i]==Cfg.meter_addr.vxd )
				{
					wNum++;
					break;
				}
			}
			break;
		case 10: //特定通讯协议
			if(Cfg.byProtocolNo == ms->proto)
			{
				wNum++;
				break;
			}
			break;
		}
	}
	return wNum;
}

uint16 GetAllMeterSum(void)
{
uint16 wNum=0,wI;

	if(NULL != gpMeter698)
	{
		for(wI=0;wI<MAX_MP_NUM;wI++)
		{
			if(gpMeter698[wI].nIndex
				&& (gpMeter698[wI].nIndex <= MAX_MP_NUM))
				wNum++;
		}
	}
	return wNum;
}

uint32 GetMetersOfPort(uint32 portOad)
{
uint32 dwNum=0,dwI,dwOAD=0;

	if(NULL != gpMeter698)
	{
		for(dwI=0;dwI<MAX_MP_NUM;dwI++)
		{
			if( gpMeter698[dwI].basic.port.value == 0xF2080200 ) //兼容误设置
				dwOAD = 0xF2080201;
			else if( gpMeter698[dwI].basic.port.value >= 0xF20B0202
				&& gpMeter698[dwI].basic.port.value <= 0xF20B0208) //兼容误设置
				dwOAD = 0xF20B0200;
			else
				dwOAD = gpMeter698[dwI].basic.port.value;
			if(gpMeter698[dwI].nIndex
				&& (gpMeter698[dwI].nIndex <= MAX_MP_NUM)
				&& (dwOAD == portOad))
				dwNum++;
		}
	}
	return dwNum;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetMetersOfPort_Pro
//	函数功能 : 获得指定端口指定协议的电表个数
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2022年9月15日
//	返 回 值 : uint32
//	参数说明 : uint32 portOad,
//				uint8 byProNo
///////////////////////////////////////////////////////////////
uint32 GetMetersOfPort_Pro(uint32 portOad,uint8 byProNo)
{
uint32 dwNum=0,dwI,dwOAD=0;

	if(NULL != gpMeter698)
	{
		for(dwI=0;dwI<MAX_MP_NUM;dwI++)
		{
			if( gpMeter698[dwI].basic.port.value == 0xF2080200 ) //兼容误设置
				dwOAD = 0xF2080201;
			else if( gpMeter698[dwI].basic.port.value >= 0xF20B0202
				&& gpMeter698[dwI].basic.port.value <= 0xF20B0208) //兼容误设置
				dwOAD = 0xF20B0200;
			else
				dwOAD = gpMeter698[dwI].basic.port.value;
			if(gpMeter698[dwI].nIndex
				&& (gpMeter698[dwI].nIndex <= MAX_MP_NUM)
				&& (dwOAD == portOad))
			{
				if(gpMeter698[dwI].basic.protocol == byProNo)
					dwNum++;
			}	
		}
	}
	return dwNum;
}

uint16 GetJCMPNo(void)
{
uint32 dwNo;

	if(NULL != gpMeter698)
	{
		for(dwNo=0; dwNo<MAX_MP_NUM; dwNo++)
		{
			if(HIWORD(gpMeter698[dwNo].basic.port.value) == 0xF208)
			{
				return gpMeter698[dwNo].nIndex;
			}
		}
	}
	return 0xFFFF;
}

uint8 get_scheme_num(uint8 sch_type)
{
uint8 byNum=0;

	switch(sch_type)
	{
	case TT_DATA_CJ://普通
		byNum = (uint8)gdw698_get_storage_num(0x60140200);
		break;
	case TT_EVENT_CJ://事件
		byNum = (uint8)gdw698_get_storage_num(0x60160200);
		break;
	case TT_TRANS_CJ:
		byNum = (uint8)gdw698_get_storage_num(0x60180200);
		break;
	case TT_REPORT://上报
		byNum = (uint8)gdw698_get_storage_num(0x601C0200);
		break;
	case TT_TRANS_METER://上报
		byNum = (uint8)gdw698_get_storage_num(0x601E0200);
		break;
	}
	return byNum;
}

BOOL mp_GetBaseCfg(uint16 wMPNo,uint32 dwNo,uint32 *pData)
{
	*pData	= 0;
	switch(dwNo)
	{
	case 0: //电压互感器倍率
		if((wMPNo >= PULSENO(1))&&(NULL != gpPluseCfg))
		{
			OOP_PTCT_T *para=NULL;
			uint8 byPulseNo=(uint8)MP2PulseNo(wMPNo);
			if(byPulseNo <= MAX_PULSE_INPUT)
			{
				para = &gpPluseCfg[byPulseNo-1].ptct;
				*pData	= para->pt;
			}
		}
		else
		{
			OOP_METER_T *pPara=pGetParaMeter(wMPNo);
			if(NULL != pPara)
				*pData	= pPara->extend.PT;
		}
		if((*pData) == 0)
			*pData	= 1;
		break;
	case 1: //电流互感器倍率
		if(wMPNo >= PULSENO(1))
		{
			OOP_PTCT_T *para = NULL;
			uint8 byPulseNo=(uint8)MP2PulseNo(wMPNo);
			if(byPulseNo <= MAX_PULSE_INPUT)
			{
				para = &gpPluseCfg[byPulseNo-1].ptct;
				*pData	= para->ct;
			}
		}
		else
		{
			OOP_METER_T *pPara=pGetParaMeter(wMPNo);
			if(NULL != pPara)
				*pData	= pPara->extend.CT;
		}
		if((*pData) == 0)
			*pData	= 1;
		break;
	case 2: //0.01V 额定电压
		if(wMPNo < TERMINAL)
		{
			OOP_METER_T *pPara=pGetParaMeter(wMPNo);
			if(NULL != pPara)
				*pData	= pPara->basic.stVolt*10;
		}
		if((*pData) == 0)
			*pData	= 2200*10;
		break;
	case 3: //0.001A额定电流
		if(wMPNo < TERMINAL)
		{
			OOP_METER_T *pPara=pGetParaMeter(wMPNo);
			if(NULL != pPara)
			{
				if(pPara->basic.stAmp == 0)
					*pData = 5000;
				else
					*pData	= pPara->basic.stAmp*100;
			}
		}
		else
			*pData	= 5000;
		break;
	case 4: //0.1w额定负荷
		if(wMPNo < TERMINAL)
		{
			OOP_METER_T *pPara=pGetParaMeter(wMPNo);
			if(NULL != pPara)
				*pData	= (pPara->basic.stVolt*pPara->basic.stAmp)/10;
		}
		else
			*pData	= (3300*2200)/22;
		break;
	case 5:
 		if(wMPNo < TERMINAL)
 		{
			OOP_METER_T *pPara=pGetParaMeter(wMPNo);
			if(NULL != pPara)
			{
				switch(pPara->basic.pwrType)
				{
				case 2: *pData	= 3;	break;
				default:
				case 3:	*pData	= 4;	break;
				case 1: *pData	= 1;	break;
				}
			}
			else
				*pData	= 4;
 		}
		break;
	}
	return TRUE;
}

void GetProDefaultSerCfg(uint8 byDrvNo,ComDCB *pSerCfg)
{//获得通信协议基本的串口配置信息
	memset(pSerCfg,0,sizeof(ComDCB));
	pSerCfg->stopbits	= 1;
	switch(byDrvNo)
	{
	case 1: //645_1997
		pSerCfg->databits	= 8;
		pSerCfg->parity		= 2;//0x20;
		pSerCfg->baud		= 2;
		break;
	default:
	case 2://645_2007
		pSerCfg->databits	= 8;
		pSerCfg->parity		= 2;//.0x20;
		pSerCfg->baud		= 3;
		break;
	case 3: //698.45
		pSerCfg->databits	= 8;
		pSerCfg->parity		= 2;//.0x20;
		pSerCfg->baud		= 4;
		break;
	case 6://..安徽兰吉尔 兰吉尔446规约
		pSerCfg->databits	= 7;
		pSerCfg->parity		= 2;//.0x20|0x40;
		pSerCfg->baud		= 2;
		break;
	case 5://..安徽ABB
		pSerCfg->databits	= 8;
		pSerCfg->parity		= 0;//.0x40;//无校验
		pSerCfg->baud		= 4;
		break;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : MetCfg2SerCfg
//	函数功能 : 提取表配置中的串口配置
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年12月25日
//	返 回 值 : void
//	参数说明 : TMetCfg_Base *pMetCfg,
//				TSerCfg *pSerCfg
///////////////////////////////////////////////////////////////
void MetCfg2SerCfg(TMetCfg_Base *pMetCfg,ComDCB *pSerCfg)
{//根据测量点的基本配置信息得到具体的端口配置信息
	GetProDefaultSerCfg(pMetCfg->byProtocolNo,pSerCfg);
	pSerCfg->baud = pMetCfg->byBaud;
}

BOOL ComDCB2SerCfg(ComDCB *pComDCBCfg,TSerialCfg *pCfg)
{
	memset(pCfg,0,sizeof(TSerialCfg));
	switch(pComDCBCfg->baud)
	{
	case 0: pCfg->dwBaud	= 300;	break;
	case 1: pCfg->dwBaud	= 600;	break;
	case 2: pCfg->dwBaud	= 1200;	break;
	default:
	case 3: pCfg->dwBaud	= 2400;	break;
	case 4: pCfg->dwBaud	= 4800;	break;
	case 5: pCfg->dwBaud	= 7200;	break;
	case 6: pCfg->dwBaud	= 9600;	break;
	case 7: pCfg->dwBaud	= 19200;break;
	case 8: pCfg->dwBaud	= 38400;break;
	case 9: pCfg->dwBaud	= 57600;break;
	case 10: pCfg->dwBaud	= 115200;break;
	case 11:  pCfg->dwBaud	= 230400;break; 
	case 12:  pCfg->dwBaud	= 460800;break; 
	case 13:  pCfg->dwBaud	= 10000;break; 
	case 14:  pCfg->dwBaud	= 25000;break;
	case 15:  pCfg->dwBaud	= 50000;break;
	case 16:  pCfg->dwBaud	= 125000;break;
	case 17:  pCfg->dwBaud	= 250000;break;
	case 18:  pCfg->dwBaud	= 500000;break;
	case 19:  pCfg->dwBaud	= 1000000;break;
	}
	if(pComDCBCfg->parity == 2)
		pCfg->dwFlags		= 0x60;
	else if(pComDCBCfg->parity == 1)
		pCfg->dwFlags		= 0x50;
	else
		pCfg->dwFlags		= 0x40;
	pCfg->byCharSize	= pComDCBCfg->databits;
	return TRUE;
}

BOOL GetSerCfgofMeter(OOP_METER_T *pmeterCfg,TSerialCfg *pCfg)
{//提取表配置中的端口配置
	memset(pCfg,0,sizeof(TSerialCfg));
	switch(pmeterCfg->basic.protocol)
	{
	case 1: //645_1997
		pCfg->byCharSize	= 8;
		pCfg->dwFlags		= 0x60;
		pCfg->dwBaud		= 1200;
		break;
	default:
	case 2://645_2007
	case 4://cjt188
	case 48://山东多表集抄规约
		pCfg->byCharSize	= 8;
		pCfg->dwFlags		= 0x60;
		pCfg->dwBaud		= 2400;
		break;
	case 3: //698.45
		pCfg->byCharSize	= 8;
		pCfg->dwFlags		= 0x60;
		pCfg->dwBaud		= 9600;
		break;
	case 13:
	case 201://dlms MK6E
		pCfg->byCharSize	= 8;
		pCfg->dwFlags		= 0x40;
		pCfg->dwBaud		= 9600;
		break;
	case 46:
		pCfg->byCharSize	= 8;
		pCfg->dwFlags		= 0x40;
		pCfg->dwBaud		= 2400;
		break;
	case 5://MODBUS
	case 55:
		pCfg->byCharSize	= 8;
		pCfg->dwFlags		= 0x40;//无校验
		pCfg->dwBaud		= 9600;
		break;
	case 202://
	//	pCfg->byCharSize	= 7;
	//	pCfg->dwFlags		= 0x60;
		pCfg->byCharSize	= 8;
		pCfg->dwFlags		= 0x40;//无校验
		pCfg->dwBaud		= 300;
		break;
	}
	switch(pmeterCfg->basic.baud)
	{
	case 0: pCfg->dwBaud		= 300;	break;
	case 1: pCfg->dwBaud		= 600;	break;
	case 2: pCfg->dwBaud		= 1200;	break;
	case 3: pCfg->dwBaud		= 2400;	break;
	case 4: pCfg->dwBaud		= 4800;	break;
	case 5: pCfg->dwBaud		= 7200;	break;
	case 6: pCfg->dwBaud		= 9600;	break;
	case 7: pCfg->dwBaud		= 19200;break;
	case 8: pCfg->dwBaud		= 38400;break;
	case 9: pCfg->dwBaud		= 57600;break;
	case 10: pCfg->dwBaud		= 115200;break;
	case 11:  pCfg->dwBaud		= 230400;break; 
	case 12:  pCfg->dwBaud		= 460800;break; 
	case 13:  pCfg->dwBaud		= 10000;break; 
	case 14:  pCfg->dwBaud		= 25000;break;
	case 15:  pCfg->dwBaud		= 50000;break;
	case 16:  pCfg->dwBaud		= 125000;break;
	case 17:  pCfg->dwBaud		= 250000;break;
	case 18:  pCfg->dwBaud		= 500000;break;
	case 19:  pCfg->dwBaud		= 1000000;break;
	}
	//蓝牙通信参数(端口号(借用字符位数)、地址（借用波特率、标识）)
	if(HIWORD(pmeterCfg->basic.port.value)==0xF20B)
	{
		pCfg->byCharSize = LLBYTE(pmeterCfg->basic.port.value);
		pCfg->dwBaud	= MDW(0xC1,0,pmeterCfg->basic.tsa.addr[0],pmeterCfg->basic.tsa.addr[1]);
		pCfg->dwFlags	= MDW(pmeterCfg->basic.tsa.addr[2],pmeterCfg->basic.tsa.addr[3],pmeterCfg->basic.tsa.addr[4],pmeterCfg->basic.tsa.addr[5]);
	}
	return TRUE;
}

OOP_PULS_PARA *pGetPulsePara(uint8 byPulseNo)
{
	if(((uint8)(byPulseNo-1) >= MAX_PULSE_INPUT) || (NULL == gpPluseCfg))
		return NULL;
	return &gpPluseCfg[byPulseNo-1];
}

OOP_PULSESETS_T *pGetPulseCfg(uint8 byPulseNo)
{
OOP_PULS_PARA *pPara=pGetPulsePara(byPulseNo);

	if(NULL != pPara)
		return &(pPara->pluset);
	return NULL;
}

TDataSPCjPara *pGetDataSPCjPara(void)
{
	return gpDataSPCjPara;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Checkwhether_SGCMTest
//	函数功能 : 检查当前方案和任务是否是台体的主动上报和负荷曲线补抄
//	处理过程 : 如果是台体就抄上周期，如果是现场的，则根据实际要求
//	备    注 : 兼顾分钟冻结的抄当前周期和上1个周期
//	作    者 : myk
//	时    间 : 2023年2月10日
//	返 回 值 : 
//	参数说明 : 
///////////////////////////////////////////////////////////////
BOOL Checkwhether_SGCMTest(void)
{
OOP_PLAN_NORMAL_T cjSch={0};
OOP_TASK_T *pTaskCfg=NULL;
CSD csdd;
uint16 wI,wFreq1,wFreq2;
uint16 wTaskNum,wCJNum;
uint8 byMaskFlag=0;

	wCJNum	= get_scheme_num(TT_DATA_CJ);
	wTaskNum	= (uint16)gdw698_get_storage_num(0x60120200);
	if(wTaskNum != 2)
		return FALSE;
	if((wCJNum!=1) && (wCJNum!=2))
		return FALSE;
	if(wCJNum==1)
	{//主动上报项目
		for(wI=1;wI<=wTaskNum;wI++)
		{
			pTaskCfg = pGet698NoTaskCfg((uint8)wI);
			if (NULL == pTaskCfg)
				continue;
			if(pTaskCfg->planType==TT_REPORT)
				continue;
			wFreq1 = TI2Mins(&pTaskCfg->acqFreq);
			if(!read_sch698_gen(pTaskCfg->planID,&cjSch))
				continue;
			if(get_gen_sch_No_CSDD(cjSch.planID,0,&csdd))
			{
				wFreq2 = TI2Mins(&cjSch.recdRow.ti);
				if((csdd.road.oadMain.value==0x50020200)&&(cjSch.recdRow.choice==3)&&(wFreq2==15)&&(wFreq1==180))
					return TRUE;
			}
		}
	}
	else if(wCJNum==2)
	{//负荷曲线数据补抄
		for(wI=1;wI<=wTaskNum;wI++)
		{
			pTaskCfg = pGet698NoTaskCfg((uint8)wI);
			if(NULL==pTaskCfg)
				continue;
			if(pTaskCfg->planType != TT_DATA_CJ)
				continue;
			wFreq1 = TI2Mins(&pTaskCfg->acqFreq);
			if(!read_sch698_gen(pTaskCfg->planID,&cjSch))
				continue;
			if(get_gen_sch_No_CSDD(cjSch.planID,0,&csdd))
			{
				wFreq2 = TI2Mins(&cjSch.recdRow.ti);
				if((csdd.road.oadMain.value==0x50020200)&&((cjSch.recdRow.choice==3)||(cjSch.recdRow.choice==4))&&(wFreq2==15)&&(wFreq1==60))
					byMaskFlag |= (1<<(wI-1));
			}
		}
		if(byMaskFlag==0x3)
			return TRUE;
	}
	else
		return FALSE;
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : get_datasch_save_time
//	函数功能 : 根据任务的启动时间、方案号及存贮时标计算出数据的存贮事件
//	处理过程 :
//	备    注 :
//	作    者 : WBW
//	时    间 : 2021年7月8日
//	返 回 值 : uint32（秒）
//	参数说明 : uint32 startTimesec,
//				uint8 byschno,
//				uint8 bysch_saveflag
///////////////////////////////////////////////////////////////
uint32 get_datasch_save_time(uint32 startTimesec,OOP_PLAN_NORMAL_T *pSch,uint8 bysch_saveflag)
{
uint32 dwTime=startTimesec;
uint32 dwTimeSec=startTimesec;
uint8 byLast=1;
CSD csdd;
TTime tTime;

	if(!get_gen_sch_No_CSDD(pSch->planID,0,&csdd))
		return dwTime;
	if(csdd.choice)
	{
		if((csdd.road.oadMain.value == 0x50040200) || (csdd.road.oadMain.value == 0x50050200))
		{
			if(bysch_saveflag == 4)//上日0点0分
			{
				byLast	= 2;
				dwTime	= (dwTimeSec/60/1440-byLast+1)*1440*60;
			}
			else if(bysch_saveflag == 3)//上日23点59分
			{
				byLast	= 2;
				dwTime	= ((dwTimeSec/60/1440-byLast+1)*1440+1439)*60;
			}
			else
				dwTime	= (dwTimeSec/60/1440-byLast+1)*1440*60;

		}
		else if((csdd.road.oadMain.value == 0x50060200))
		{
			dwTime	= (dwTimeSec/60/1440)*1440;
			Min2Time(dwTime,&tTime);
			tTime.Day	= 1;
			dwTime = Time2Min(&tTime)*60;
			if(bysch_saveflag == 7)
				dwTime = dwTime - 60;
			if(GetUserType()==MAR_ZHE_JIANG)
			{//月冻结任务执行频率每日,存储时标同日冻结
				if(bysch_saveflag == 4)//上日0点0分
				{
					byLast	= 2;
					dwTime	= (dwTimeSec/60/1440-byLast+1)*1440*60;
				}
				else if(bysch_saveflag == 3)//上日23点59分
				{
					byLast	= 2;
					dwTime	= ((dwTimeSec/60/1440-byLast+1)*1440+1439)*60;
				}
				else if(bysch_saveflag == 2 ||bysch_saveflag == 1)
					dwTime	= (dwTimeSec/60/1440-byLast+1)*1440*60;
			}
		}
		else if(csdd.road.oadMain.value == 0x50020200)
		{
			TDataSPCjPara *pDataSPCjPara=pGetDataSPCjPara();

			if(NULL != pDataSPCjPara)
			{
				if((pDataSPCjPara->byCjOffset_0 && pSch->recdRow.choice)/*||Checkwhether_SGCMTest()*/)
					dwTime = dwTimeSec-TI2Secs(&pSch->recdRow.ti);
			}
			else
				dwTime = dwTimeSec-TI2Secs(&pSch->recdRow.ti);
		}
	}
	return dwTime;
}

BOOL IsDayFrzCjSch(OOP_PLAN_NORMAL_T *pPlanCfg,uint32 *pFirstOAD)
{
	if(pPlanCfg->recdRow.choice == 0)
	{//3.1实时数据
		if(pPlanCfg->recdCol.csd[0].choice)
		{//实时转冻结
			if(pPlanCfg->recdCol.csd[0].road.oadMain.value == 0x50040200)
			{
				if(NULL != pFirstOAD)
				{
					*pFirstOAD	= pPlanCfg->recdCol.csd[0].road.oadCols.oad[0].value;
				}
				return TRUE;
			}
		}
	}
	else if(pPlanCfg->recdCol.csd[0].road.oadMain.value == 0x50040200)
	{
		if(NULL != pFirstOAD && pPlanCfg->recdCol.csd[0].road.oadCols.nNum )
		{//找到第一个非0x20210200数据项(因为采用0x20210200时该数据项有无法代表数据抄收回来了{比如实时转冻结})
			uint32 i;
			for(i=0;i<pPlanCfg->recdCol.csd[0].road.oadCols.nNum;i++)
			{
				if(pPlanCfg->recdCol.csd[0].road.oadCols.oad[i].value!=0x20210200)
				{
					*pFirstOAD	= pPlanCfg->recdCol.csd[0].road.oadCols.oad[i].value;
					break;
				}
			}
			if(i>=pPlanCfg->recdCol.csd[0].road.oadCols.nNum)//如果只有一个0x20210200就返回0x20210200
				*pFirstOAD	= pPlanCfg->recdCol.csd[0].road.oadCols.oad[0].value;
		}
		return TRUE;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Get_grpsaveTime
//	函数功能 : 取存储时标
//	处理过程 : 遍历方案,寻找suboad
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 : uint32
//	参数说明 : uint32 timesecs  当日零点的秒数
///////////////////////////////////////////////////////////////
uint32 Get_grpsaveTime(uint32 timesecs,uint32 mainoad,uint32 suboad)
{
uint16 wNo;
OOP_PLAN_NORMAL_T *pPlan;
uint8 i,j,byFlag=0xFF;
uint32 dwTemp;
TTime time2;

	for(wNo=1;wNo<=MAX_SCH_GENERAL;wNo++)
	{
		pPlan	= pGetGenSch((uint8)wNo);
		if(NULL == pPlan)
			continue;
		if(pPlan->recdRow.choice)
		{
			for(i=0;i<pPlan->recdCol.num;i++)
			{
				if(pPlan->recdCol.csd[i].road.oadMain.value == mainoad)
				{
					for(j=0;j<pPlan->recdCol.csd[i].road.oadCols.nNum;j++)
					{
						if(pPlan->recdCol.csd[i].road.oadCols.oad[j].value == suboad)
						{
							byFlag = pPlan->tmFlag;
							break;
						}
					}
				}
			}
		}
	}
	if(byFlag==0xFF)
		dwTemp = timesecs;
	else
	{
		dwTemp = timesecs/60;
		switch(byFlag)
		{
		case 3://上日23:59
			dwTemp	= (dwTemp/1440-1)*1440+1439;
			break;
		case 4://上日00:00
			dwTemp	= (dwTemp/1440-1)*1440;
			break;
		case 5://当月1日00:00
			Min2Time(dwTemp,&time2);
			time2.Day = 1;
			dwTemp = Time2Min(&time2);
			break;
		default:
			dwTemp = timesecs/60;
			break;
		}
		dwTemp *= 60;
	}
	return dwTemp;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : schCfgFreshDaemon
//	函数功能 : 方案配置更新
//	处理过程 : 根据数据库发来的消息更新内存中数据
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年7月30日
//	返 回 值 : void
//	参数说明 : TDBFreshInfo *pOadInfo
///////////////////////////////////////////////////////////////
void schCfgFreshDaemon(TDBFreshInfo *pOadInfo)
{//
OOP_PLAN_NORMAL_T schCfg;
OOP_PLAN_EVENT_T eventSch;
OOP_PLAN_TRANS_T tranCfg;
OOP_PLAN_REPORT_T reportCfg;
uint32 size;

	if(pOadInfo->oad == 0x60140200)
	{//普通采集方案
		if(NULL != gpSchGen)
		{
			if((uint16)(pOadInfo->devNo-1) < MAX_SCH_GENERAL)
			{
				if (DB_Read_Normal(pOadInfo->devNo, 0x60140200, &schCfg,sizeof(OOP_PLAN_NORMAL_T)))
					memcpy(&gpSchGen[pOadInfo->devNo-1],&schCfg,sizeof(OOP_PLAN_NORMAL_T));
				else
					memset(&gpSchGen[pOadInfo->devNo-1],0,sizeof(OOP_PLAN_NORMAL_T));
			}
			else if(pOadInfo->devNo == 0xFFFF)
			{
				size = MAX_SCH_GENERAL *sizeof(OOP_PLAN_NORMAL_T);
				memset(gpSchGen,0, size);
			}
		}
	}
	else if(pOadInfo->oad == 0x60160200)
	{//事件采集方案
		if(NULL != gpSchEvent)
		{
			if((uint16)(pOadInfo->devNo-1) < MAX_SCH_EVENT)
			{
				if (DB_Read_Normal(pOadInfo->devNo, 0x60160200, &eventSch,sizeof(OOP_PLAN_EVENT_T)))
					memcpy(&gpSchEvent[pOadInfo->devNo-1],&eventSch,sizeof(OOP_PLAN_EVENT_T));
				else
					memset(&gpSchEvent[pOadInfo->devNo-1],0,sizeof(OOP_PLAN_EVENT_T));
			}
			else if(pOadInfo->devNo == 0xFFFF)
			{
				size = MAX_SCH_EVENT*sizeof(OOP_PLAN_EVENT_T);
				memset(gpSchEvent,0, size);
			}
		}
	}
	else if(pOadInfo->oad == 0x60180200)
	{//透明采集方案
		if(NULL != gpSchTrans)
		{
			if((uint16)(pOadInfo->devNo-1) < MAX_SCH_TRANS)
			{
				if (DB_Read_Normal(pOadInfo->devNo, 0x60180200, &tranCfg,sizeof(OOP_PLAN_TRANS_T)))
					memcpy(&gpSchTrans[pOadInfo->devNo-1],&tranCfg,sizeof(OOP_PLAN_TRANS_T));
				else
					memset(&gpSchTrans[pOadInfo->devNo-1],0,sizeof(OOP_PLAN_TRANS_T));
			}
			else if(pOadInfo->devNo == 0xFFFF)
			{
				size = MAX_SCH_TRANS*sizeof(OOP_PLAN_TRANS_T);
				memset(gpSchTrans,0, size);
			}
		}
	}
	else if(pOadInfo->oad == 0x601C0200)
	{//更新上报方案集
		if(NULL != gpSchReport)
		{
			if((uint16)(pOadInfo->devNo-1) < MAX_SCH_REPORT)
			{
				if (DB_Read_Normal(pOadInfo->devNo, 0x601C0200, &reportCfg,sizeof(OOP_PLAN_REPORT_T)))
					memcpy(&gpSchReport[pOadInfo->devNo-1],&reportCfg,sizeof(OOP_PLAN_REPORT_T));
				else
					memset(&gpSchReport[pOadInfo->devNo-1],0,sizeof(OOP_PLAN_REPORT_T));
			}
			else if(pOadInfo->devNo == 0xFFFF)
			{
				size = MAX_SCH_TRANS*sizeof(OOP_PLAN_REPORT_T);
				memset(gpSchReport,0, size);
			}
		}
	}	
}

void upDateMeterInfo(OOP_TSA_T *ptsaMet,OOP_TSA_T *ptsaCll)
{
uint8 byI=0;
uint16 wMPSeq=0;
OOP_METER_T *pmeterpara;

	if(!Addr_IsValid(ptsaMet))
		return;
	if(TSA2MPSeqNo(ptsaMet,0,&wMPSeq))
	{
		pmeterpara = pGetParaMeter(wMPSeq);
		if(pmeterpara != NULL)
		{
			pmeterpara->extend.add.len = ptsaCll->len;
			for( byI=0; byI<(ptsaCll->len+1); byI++ )
				pmeterpara->extend.add.addr[byI] = ptsaCll->addr[byI];
		}
	}
}

BOOL GetMeterCfg(TSA *sa,OOP_METER_T *pPara)
{
uint32 dwNo;

	if(NULL != gpMeter698)
	{
		for(dwNo=0; dwNo<MAX_MP_NUM; dwNo++)
		{
			if(comp_TSA_addr(sa,&gpMeter698[dwNo].basic.tsa) == 0)
			{
				memcpy(pPara, &gpMeter698[dwNo], sizeof(OOP_METER_T));
				return TRUE;
			}
		}
	}
	return FALSE;
}
