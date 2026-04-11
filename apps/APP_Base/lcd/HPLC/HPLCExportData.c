///////////////////////////////////////////////////////////////
//	文 件 名 : HPLCExportData
//	文件功能 : 数据导出
//	作    者 : 终端软件
//	创建时间 : 
//	项目名称 :
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "sysPara.h"
#include "csgFunc.h"
#include "usrfunc.h"
extern BOOL mpReadCurvData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwID,HPARA hData);
extern void _app_lcd_screen_refresh(void);

enum _export_type{
	EXDATA_TYPE_AREA,	//台区识别
	EXDATA_TYPE_PHASE,	//相位识别
	EXDATA_TYPE_CURVE,	//负荷记录
	EXDATA_TYPE_ASSET,	//资产管理
	EXDATA_TYPE_ALL,	//所有
};

typedef struct{
	uint8	type;		//类型
	TTime	sTime;		//起始时间
	TTime	eTime;		//结束时间
	uint8	num;		//数据个数
	uint32	*diList;	//数据列表
}TExport;

static void _exportData(HPARA hUser);

const WIN_STRUCT g_wsExData[]=
{
	{CT_FIXED_MENU, 0 ,0,0, "台区识别信息",		NULL, _exportData,	NULL, EXDATA_TYPE_AREA},
	{CT_FIXED_MENU, 0 ,0,0, "相位识别信息",		NULL, _exportData,	NULL, EXDATA_TYPE_PHASE},
	{CT_FIXED_MENU, 0 ,0,0, "模块负荷曲线",		NULL, _exportData,	NULL, EXDATA_TYPE_CURVE},
	{CT_FIXED_MENU, 0 ,0,0, "模块资产管理",		NULL, _exportData,	NULL, EXDATA_TYPE_ASSET},
	{CT_FIXED_MENU, 0 ,0,0, "导出以上所有",		NULL, _exportData,	NULL, EXDATA_TYPE_ALL},
};

void exportPlcData(HPARA hPara)
{
	TWin *pWin = WinOpenOnDesk();
	TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsExData, ArraySize(g_wsExData), 1 );
	WinOnActive(pWin);
}

static BOOL _addString(char *pRoot, const char *data, uint16 dataLen, uint16 totalLen)
{
	uint16 len = (uint16)strlen(data);
	
	if (pRoot == NULL || data == NULL)
		return FALSE;
	if ((dataLen + len) > totalLen)
		return FALSE;
	if (dataLen)
		strncat(pRoot, data, dataLen);
	return TRUE;
}

static BOOL _makeFileHead(uint8 type,char *fileName,TTime *tTime,TTime *sTime,TTime *eTime)
{
	TFileWrite fwInfo;
	char szTmp[300];

	if((NULL == fileName)||(NULL == tTime))
		return FALSE;
	memset(&fwInfo,0,sizeof(TFileWrite));
	fwInfo.iszName = fileName;
	fwInfo.ipvBuf = szTmp;
	//1.基本信息
	if(type == EXDATA_TYPE_AREA)
		snprintf(szTmp,sizeof(szTmp),"台区识别信息\n");
	else if(type == EXDATA_TYPE_PHASE)
		snprintf(szTmp,sizeof(szTmp),"相位识别信息\n");
	else if(type == EXDATA_TYPE_CURVE)
		snprintf(szTmp,sizeof(szTmp),"模块负荷曲线\n");
	else if(type == EXDATA_TYPE_ASSET)
		snprintf(szTmp,sizeof(szTmp),"模块资产管理\n");
	else
		return FALSE;
	fwInfo.idwBufLen = strlen(szTmp);
	FileAWrite(&fwInfo);

	//2.导入时间
	snprintf(szTmp,sizeof(szTmp),"导出时间,%04d-%02d-%02d %02d:%02d:%02d\n",tTime->wYear,tTime->Mon,tTime->Day,tTime->Hour,tTime->Min,tTime->Sec);
	fwInfo.idwBufLen = strlen(szTmp);
	FileAWrite(&fwInfo);
	
	//3.时间区间
	if(type == 2)
	{
		snprintf(szTmp,sizeof(szTmp),"开始时间,%04d-%02d-%02d %02d:%02d:%02d\n",sTime->wYear,sTime->Mon,sTime->Day,sTime->Hour,sTime->Min,sTime->Sec);
		fwInfo.idwBufLen = strlen(szTmp);
		FileAWrite(&fwInfo);

		snprintf(szTmp,sizeof(szTmp),"结束时间,%04d-%02d-%02d %02d:%02d:%02d\n",eTime->wYear,eTime->Mon,eTime->Day,eTime->Hour,eTime->Min,eTime->Sec);
		fwInfo.idwBufLen = strlen(szTmp);
		FileAWrite(&fwInfo);
	}

	//4.列表信息
	if(type == EXDATA_TYPE_AREA)
		snprintf(szTmp,sizeof(szTmp),"测量点号,电能表地址,台区识别结果\n");
	else if(type == EXDATA_TYPE_PHASE)
		snprintf(szTmp,sizeof(szTmp),"序号,测量点号,电能表地址,相序特征,相线特征,相线标识,电表类型,规约类型\n");
	else if(type == EXDATA_TYPE_CURVE)
		snprintf(szTmp,sizeof(szTmp),"序号,测量点号,从节点地址,时间,电压(V),电流(A),有功功率(kW),无功功率(kvar),功率因数,正反有无功电量(kWh),象限无功电量(kvarh),有无功需量(kW/kvar)\n");
	else if(type == EXDATA_TYPE_ASSET)
		snprintf(szTmp,sizeof(szTmp),"序号,测量点号,电能表地址,通讯模块资产编号,厂商代码,软件版本信息(模块),	\
		Bootloader版本号,芯片厂商代码,固件发布日期(模块),模块出厂MAC地址,硬件版本号(模块),硬件发布日期(模块),	\
		软件版本号(芯片),软件发布日期(芯片),硬件版本号(芯片),硬件发布日期(芯片),应用程序版本号\n");
	fwInfo.idwBufLen = strlen(szTmp);
	FileAWrite(&fwInfo);
	return TRUE;
}


static int _export_areaIdent(char *path)
{//台区识别
	IdaResult_T *pIda = pGetIdaResult();
	TFileWrite fwInfo;
	char szTmp[32];
	char result[12];
	uint16 i,mpno;
	uint8 addr[6],port;

	memset(&fwInfo,0,sizeof(TFileWrite));
	fwInfo.iszName = path;
	fwInfo.ipvBuf = szTmp;
	
	if(pIda->ida_result_l.wAreaNum)
	{
		for (i=0;i<pIda->ida_result_l.wAreaNum;i++)
		{
			if(csg_MPAddr2No(pIda->ida_result_l.AreaResult[i].CommAddr,&mpno))
			{
				if(pIda->ida_result_l.AreaResult[i].byResult == 0)
					snprintf(result,sizeof(result),"本台区");
				else if(pIda->ida_result_l.AreaResult[i].byResult == 1)
					snprintf(result,sizeof(result),"非本台区");
				else if(pIda->ida_result_l.AreaResult[i].byResult == 2)
					snprintf(result,sizeof(result),"无法通信");
				else if(pIda->ida_result_l.AreaResult[i].byResult == 3)
					snprintf(result,sizeof(result),"未知");
				else if(pIda->ida_result_l.AreaResult[i].byResult == 4)
					snprintf(result,sizeof(result),"不支持");
				else
					snprintf(result,sizeof(result),"保留");
				memcpy(addr,pIda->ida_result_l.AreaResult[i].CommAddr,6);
				snprintf(szTmp,sizeof(szTmp),"%04d,%02X%02X%02X%02X%02X%02X,%s\n",mpno,addr[5],addr[4],addr[3],addr[2],addr[1],addr[0],result);
				fwInfo.idwBufLen = strlen(szTmp);
				FileAWrite(&fwInfo);
			}
		}
		for (i=0;i<pIda->ida_result_n.wAreaNum;i++)
		{
			if(csg_MPAddr2No(pIda->ida_result_n.AreaResult[i].CommAddr,&mpno))
			{
				snprintf(result,sizeof(result),"非本台区");
				memcpy(addr,pIda->ida_result_n.AreaResult[i].CommAddr,6);
				snprintf(szTmp,sizeof(szTmp),"%04d,%02X%02X%02X%02X%02X%02X,%s\n",mpno,addr[5],addr[4],addr[3],addr[2],addr[1],addr[0],result);
				fwInfo.idwBufLen = strlen(szTmp);
				FileAWrite(&fwInfo);
			}
		}
	}
	else
	{
		for (i=1;i<CSG_MAX_MP_NUM;i++)
		{
			if(csg_mp_info(i,addr,NULL,&port))
			{
				if((port == 0x1F)||(port == 0x20))
				{//载波和微功率才有深化应用
					mpno = i;
					snprintf(result,sizeof(result),"保留");
					snprintf(szTmp,sizeof(szTmp),"%04d,%02X%02X%02X%02X%02X%02X,%s\n",mpno,addr[5],addr[4],addr[3],addr[2],addr[1],addr[0],result);
					fwInfo.idwBufLen = strlen(szTmp);
					FileAWrite(&fwInfo);
				}
			}
		}
	}
	return 0;
}

static int _export_phaseIdent(char *path)
{//相位识别
	TPhaseInfoCtrl *pPhaseInfo = pGetPhaseInfoCtrl();
	TFileWrite fwInfo;
	char szData[128];
	char szTmp[20];
	uint16 i,mpno,index=1;
	uint8 addr[6],phase,info,tmp;

	char *SequenceTZ[]={"ABC(正常)","ACB(逆相序)","BAC(逆相序)","BCA(逆相序)","CAB(逆相序)","CBA(逆相序)","零火反接","保留"};
	char *LineTZ[]={"支持识别","不支持识别","不确定","保留"};
	char *MPType[]={"采集器","单相电表","三相电表","采集器电表"};
	char *MPProtocol[]={"未知规约","645-97","645-07","CJ/T188","保留"};

	memset(&fwInfo,0,sizeof(TFileWrite));
	fwInfo.iszName = path;
	fwInfo.ipvBuf = szData;
	
	if(pPhaseInfo->nodeNum)
	{
		for(i=0;i<pPhaseInfo->nodeNum;i++)
		{
			memcpy(addr,pPhaseInfo->phaseArray[i].nodeAddr,6);
			InvertBuf(6,addr);
			memset(szData,0,sizeof(szData));
			if(csg_MPAddr2No(addr,&mpno))
			{
				phase = pPhaseInfo->phaseArray[i].nodePhase[0];
				info = pPhaseInfo->phaseArray[i].nodePhase[1];
//				app_Trace("mp %d phase %x info %x",mpno,phase,info);
				//序号,测量点号,电能表地址,相序特征,相线特征,相线标识,电表类型,规约类型
				//序号
				snprintf(szTmp,sizeof(szTmp),"%04d,",index);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//测量点号
				snprintf(szTmp,sizeof(szTmp),"%04d,",mpno);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//电能表地址
				snprintf(szTmp,sizeof(szTmp),"%02X%02X%02X%02X%02X%02X,",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//相序特征
				tmp = (phase&0xE0)>>5;
				snprintf(szTmp,sizeof(szTmp),"%s,",SequenceTZ[tmp]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//相线特征
				tmp = (phase&0x18)>>3;
				snprintf(szTmp,sizeof(szTmp),"%s,",LineTZ[tmp]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//相线标识
				tmp = phase&0x07;
				snprintf(szTmp,sizeof(szTmp),"%d,",tmp);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//电表类型
				tmp = (info&0xC0)>>6;
				snprintf(szTmp,sizeof(szTmp),"%s,",MPType[tmp]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//规约类型
				tmp = info&0x07;
				if(tmp>=4)
					tmp = 4;
				snprintf(szTmp,sizeof(szTmp),"%s\n",MPProtocol[tmp]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));

//				printf("phase %s",szData);
				fwInfo.idwBufLen = strlen(szData);
				FileAWrite(&fwInfo);
				index++;
			}
		}
	}
/*	else
	{
		uint8 port;
		for (i=1;i<CSG_MAX_MP_NUM;i++)
		{
			if(csg_mp_info(i,addr,NULL,&port))
			{
				memset(szData,0,sizeof(szData));
				if((port == 0x1F)||(port == 0x20))
				{//载波和微功率才有深化应用
					phase = 0x07;
					info = 0x82;
					//序号,测量点号,电能表地址,相序特征,相线特征,相线标识,电表类型,规约类型
					//序号
					snprintf(szTmp,sizeof(szTmp),"%04d,",index);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					//测量点号
					snprintf(szTmp,sizeof(szTmp),"%04d,",i);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					//电能表地址
					snprintf(szTmp,sizeof(szTmp),"%02X%02X%02X%02X%02X%02X,",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					//相序特征
					tmp = (phase&0xE0)>>5;
					snprintf(szTmp,sizeof(szTmp),"%s,",SequenceTZ[tmp]);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					//相线特征
					tmp = (phase&0x18)>>3;
					snprintf(szTmp,sizeof(szTmp),"%s,",LineTZ[tmp]);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					//相线标识
					tmp = phase&0x07;
					snprintf(szTmp,sizeof(szTmp),"%d,",tmp);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					//电表类型
					tmp = (info&0xC0)>>6;
					snprintf(szTmp,sizeof(szTmp),"%s,",MPType[tmp]);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					//规约类型
					tmp = info&0x07;
					if(tmp>=4)
						tmp = 4;
					snprintf(szTmp,sizeof(szTmp),"%s\n",MPProtocol[tmp]);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));

					fwInfo.idwBufLen = strlen(szData);
					FileAWrite(&fwInfo);
					index++;
				}
			}
		}
	}*/
	return 0;
}

static int _export_loadCurve(char *path,TTime *sTime,TTime *eTime)
{//模块负荷曲线
	TFileWrite fwInfo;
	DATA_SET_UNION uDataSet;
	char szData[500];
	char szTmp[20];
	TTime tTime;
	BOOL bNet = FALSE;
	uint32 sMins,eMins,dealMins,value,index=1;
	uint16 i,j,k,inter=15,num,plcNum,maxPoint;
	uint8 addr[6],port;

	memset(&fwInfo,0,sizeof(TFileWrite));
	fwInfo.iszName = path;
	fwInfo.ipvBuf = szData;
	
	sMins = (uint32)((Time2Min(sTime)+14)/15*15);
	eMins = Time2Min(eTime);
	
	num = (uint16)((eMins-sMins)/inter);
	if(num > 96)
		num = 96;
	plcNum = csg_mp_GetNumInPort(0x1F,NULL);
	//1600 = 300/0.1875 --最大5分钟
	if(plcNum == 0)
		return 0;
	maxPoint = (1600/plcNum);
	if(maxPoint == 0)
	{
		num = 1;
		sMins = eMins-num*inter;
	}
	else if(maxPoint < num)
	{
		num = maxPoint;
		sMins = eMins-num*inter;
	}
	for (i=0;i<num;i++)
	{
		dealMins = sMins+inter*i;
		Min2Time(dealMins,&tTime);
//		printf("deal %04d-%02d-%02d %02d:%02d\n",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min);
		for (j=1;j<CSG_MAX_MP_NUM;j++)
		{
			if(csg_mp_info(j,addr,NULL,&port))
			{
				memset(szData,0,sizeof(szData));
				if((port == 0x1F)||(port == 0x20))
				{//载波和微功率才有深化应用
					//序号
					snprintf(szTmp,sizeof(szTmp),"%04d,",index);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));

					//测量点号
					snprintf(szTmp,sizeof(szTmp),"%04d,",j);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));

					//电能表地址
					snprintf(szTmp,sizeof(szTmp),"%02X%02X%02X%02X%02X%02X,",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
					
					//时间
					snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02d %02d:%02d,",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min);
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));

					if(!cache_checkIn(j,0x0D,0x061201FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061201FF,2,0);
					//电压(V)
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_VOL,&tTime,0x061201FF,(HPARA)&uDataSet))
					{
						for (k = 0;k < 3;k++)
						{
							if (uDataSet.dvt.validflag & (1<<k))
							{
								value = (uint16)uDataSet.dvt.vol_val[k];
								snprintf(szTmp,sizeof(szTmp),"%c:%d.%d ",'A'+k,value/10, value%10);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,",",1,sizeof(szData));
					
					//电流(A)
					if(!cache_checkIn(j,0x0D,0x061202FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061202FF,2,0);
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_CUR,&tTime,0x061202FF,(HPARA)&uDataSet))
					{
						for (k = 0;k < 3;k++)
						{
							bNet = FALSE;
							if (uDataSet.dct.validflag & (1<<k))
							{
								if ((int32)uDataSet.dct.curr_val[k] < 0)
								{
									value = (uint32)(0-uDataSet.dct.curr_val[k]);
									bNet = TRUE;
								}
								else
									value = (uint32)uDataSet.dct.curr_val[k];
								if(bNet)
									snprintf(szTmp,sizeof(szTmp),"%c:-%d.%03d ",'A'+k,value/1000, value%1000);
								else
									snprintf(szTmp,sizeof(szTmp),"%c:%d.%03d ",'A'+k,value/1000, value%1000);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,",",1,sizeof(szData));

					//有功功率(kW)
					if(!cache_checkIn(j,0x0D,0x061203FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061203FF,2,0);
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_PWR,&tTime,0x061203FF,(HPARA)&uDataSet))
					{
						for (k = 0;k < 4;k++)
						{
							bNet = FALSE;
							if (uDataSet.dpt.validflag & (1<<k))
							{
								if(uDataSet.dpt.pwr_val[k] < 0)
								{
									bNet = TRUE;
									value = (uint32)(0-uDataSet.dpt.pwr_val[k]);
								}
								else
									value = (uint32)uDataSet.dpt.pwr_val[k];
								if(k == 0)
									snprintf(szTmp,sizeof(szTmp),"总:%s%d.%04d ",bNet?"-":"",value/10000, value%10000);
								else
									snprintf(szTmp,sizeof(szTmp),"%c:%s%d.%04d ",'A'+k-1,bNet?"-":"",value/10000, value%10000);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,",",1,sizeof(szData));

					//无功功率(kvar)
					if(!cache_checkIn(j,0x0D,0x061204FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061204FF,2,0);
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_PWR,&tTime,0x061204FF,(HPARA)&uDataSet))
					{
						for (k = 0;k < 4;k++)
						{
							bNet = FALSE;
							if (uDataSet.dpt.validflag & (1<<k))
							{
								if(uDataSet.dpt.pwr_val[k] < 0)
								{
									bNet = TRUE;
									value = (uint32)(0-uDataSet.dpt.pwr_val[k]);
								}
								else
									value = (uint32)uDataSet.dpt.pwr_val[k];
								if(k == 0)
									snprintf(szTmp,sizeof(szTmp),"总:%s%d.%04d ",bNet?"-":"",value/10000, value%10000);
								else
									snprintf(szTmp,sizeof(szTmp),"%c:%s%d.%04d ",'A'+k-1,bNet?"-":"",value/10000, value%10000);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,",",1,sizeof(szData));

					//功率因数
					if(!cache_checkIn(j,0x0D,0x061205FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061205FF,2,0);
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_PF,&tTime,0x061205FF,(HPARA)&uDataSet))
					{				
						for (k = 0;k < 4;k++)
						{
							bNet=FALSE;
							if (uDataSet.dft.validflag & (1<<k))
							{
								if(uDataSet.dft.factor_val[k]<0)
								{
									bNet = TRUE;
									value = (uint32)(0-uDataSet.dft.factor_val[k]);
								}
								else
									value = (uint32)uDataSet.dft.factor_val[k];
								if(k == 0)
									snprintf(szTmp,sizeof(szTmp),"总:%s%d.%03d ",bNet?"-":"",value/1000, value%1000);
								else
									snprintf(szTmp,sizeof(szTmp),"%c:%s%d.%03d ",'A'+k-1,bNet?"-":"",value/1000, value%1000);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,",",1,sizeof(szData));		
					//正反有无功电量(kWh)
					if(!cache_checkIn(j,0x0D,0x061206FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061206FF,2,0);
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_EN4,&tTime,0x061206FF,(HPARA)&uDataSet))
					{
						char *engName[] = {"正有","反有","正无","反无"};
						
						for (k = 0;k < 4;k++)
						{
							if (uDataSet.den4t.validflag & (1<<k))
							{
								value = uDataSet.den4t.data[k];
								snprintf(szTmp,sizeof(szTmp),"%s:%d.%02d ",engName[k],value/100, value%100);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,",",1,sizeof(szData));		
					//象限无功电量(kvarh)
					if(!cache_checkIn(j,0x0D,0x061207FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061207FF,2,0);
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_EN4,&tTime,0x061207FF,(HPARA)&uDataSet))
					{
						char *engName[] = {"一","二","三","四"};
						
						for (k = 0;k < 4;k++)
						{
							if (uDataSet.den4t.validflag & (1<<k))
							{
								value = uDataSet.den4t.data[k];
								snprintf(szTmp,sizeof(szTmp),"%s象限:%d.%02d ",engName[k],value/100, value%100);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,",",1,sizeof(szData));

					//有无功需量(kW/kvar)
					if(!cache_checkIn(j,0x0D,0x061208FF,dealMins*60))
						readRecord(j,dealMins*60,(dealMins+inter)*60,0x0D,0x061208FF,2,0);
					memset(&uDataSet,0,sizeof(uDataSet));
					if(mpReadCurvData(j,MTP_AI_PWR,&tTime,0x061208FF,(HPARA)&uDataSet))
					{
						for (k = 0;k < 2;k++)
						{
							bNet = FALSE;
							if (uDataSet.dpt.validflag & (1<<k))
							{
								if(uDataSet.dpt.pwr_val[k]<0)
								{
									bNet=TRUE;
									value=(uint32)(0-uDataSet.dpt.pwr_val[k]);
								}
								else
									value = (uint32)uDataSet.dpt.pwr_val[k];
								if(k == 0)
									snprintf(szTmp,sizeof(szTmp),"有功:%s%d.%04d ",bNet?"-":"",value/10000, value%10000);
								else
									snprintf(szTmp,sizeof(szTmp),"无功:%s%d.%04d ",bNet?"-":"",value/10000, value%10000);
								_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							}
						}
					}
					_addString(szData,"\n",1,sizeof(szData));
					
//					printf("curve %s",szData);
//					app_Trace("--------------------");
					fwInfo.idwBufLen = strlen(szData);
					FileAWrite(&fwInfo);
					index++;
				}
			}
		}
	}
	return 0;
}


static int _export_assetManager(char *path)
{//模块资产管理
	TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
	TSNodeInfo *pInfo;
	TFileWrite fwInfo;
	uint16 i,index=1;
	uint8 addr[6],port;
	char szData[300];
	char szTmp[32];
	

	memset(&fwInfo,0,sizeof(TFileWrite));
	fwInfo.iszName = path;
	fwInfo.ipvBuf = szData;

	for (i=0;i<CSG_MAX_MP_NUM;i++)
	{
		if(pNodeInfo->vaildflag[i] == 0)
			continue;
		pInfo = &pNodeInfo->tNodeArry[i];
		if(csg_mp_info(i,addr,NULL,&port)||(i==0))
		{
			memset(szData,0,sizeof(szData));
			if((port == 0x1F)||(port == 0x20)||(i==0))
			{
				//序号
				snprintf(szTmp,sizeof(szTmp),"%04d,",index);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//测量点号
				snprintf(szTmp,sizeof(szTmp),"%04d,",i);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				//电能表地址
				snprintf(szTmp,sizeof(szTmp),"%02X%02X%02X%02X%02X%02X,",addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
							
				//通讯模块资产编号
				memset(szTmp,0,sizeof(szTmp));
				memcpy(szTmp,pInfo->szAssetCode,24);
				if(strlen(szTmp) == 24)
					_addString(szData,szTmp,strlen(szTmp),sizeof(szData));

				//厂商代码
				if(strlen(pInfo->szFac))
					snprintf(szTmp,sizeof(szTmp),",%c%c,",pInfo->szFac[0],pInfo->szFac[1]);
				else
					snprintf(szTmp,sizeof(szTmp),",,");
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));

				//软件版本信息（模块）
				snprintf(szTmp,sizeof(szTmp),"%02X%02X,",pInfo->byVer[1],pInfo->byVer[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//Bootloader版本号
				snprintf(szTmp,sizeof(szTmp),"%X,",pInfo->bybootVer);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//芯片厂商代码
				if(strlen(pInfo->szChip))
					snprintf(szTmp,sizeof(szTmp),"%c%c,",pInfo->szChip[0],pInfo->szChip[1]);
				else
					snprintf(szTmp,sizeof(szTmp),",");
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//固件发布日期(模块)
				snprintf(szTmp,sizeof(szTmp),"%02d-%02d-%02d,",pInfo->bySVerTime_M[2],pInfo->bySVerTime_M[1],pInfo->bySVerTime_M[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//模块出厂MAC地址
				snprintf(szTmp,sizeof(szTmp),"%02X%02X%02X%02X%02X%02X,",pInfo->byMainAddr_M[5],pInfo->byMainAddr_M[4],pInfo->byMainAddr_M[3], \
					pInfo->byMainAddr_M[2],pInfo->byMainAddr_M[1],pInfo->byMainAddr_M[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//硬件版本号(模块)
				snprintf(szTmp,sizeof(szTmp),"%02X%02X,",pInfo->byHVer_M[1],pInfo->byHVer_M[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//硬件发布日期（模块）
				snprintf(szTmp,sizeof(szTmp),"%02d-%02d-%02d,",pInfo->byHVerTime_M[2],pInfo->byHVerTime_M[1],pInfo->byHVerTime_M[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//软件版本号(芯片)
				snprintf(szTmp,sizeof(szTmp),"%02X%02X,",pInfo->bySVer_C[1],pInfo->bySVer_C[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//软件发布日期（芯片)
				snprintf(szTmp,sizeof(szTmp),"%02d-%02d-%02d,",pInfo->bySVerTime_C[2],pInfo->bySVerTime_C[1],pInfo->bySVerTime_C[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//硬件版本号(芯片)
				snprintf(szTmp,sizeof(szTmp),"%02X%02X,",pInfo->byHVer_C[1],pInfo->byHVer_C[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//硬件发布日期(芯片)
				snprintf(szTmp,sizeof(szTmp),"%02d-%02d-%02d,",pInfo->byHVerTime_C[2],pInfo->byHVerTime_C[1],pInfo->byHVerTime_C[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
				//应用程序版本号
				snprintf(szTmp,sizeof(szTmp),"%02X%02X\n",pInfo->byYVer[1],pInfo->byYVer[0]);
				_addString(szData,szTmp,strlen(szTmp),sizeof(szData));
				
//				printf("asset %s",szData);
				fwInfo.idwBufLen = strlen(szData);
				FileAWrite(&fwInfo);
				index++;
			}
		}
	}

	return 0;
}

static BOOL _deal_exportData(uint8 type,TTime *tTime,TTime *sTime,TTime *eTime)
{
	char tmpPath[64];
	char fileName[36];
	int iRc = -1;

	switch(type)
	{
	case EXDATA_TYPE_AREA:	//台区识别
		snprintf(fileName,sizeof(fileName),"areaIdentify_%04d%02d%02d%02d%02d%02d.csv",tTime->wYear,tTime->Mon,tTime->Day,tTime->Hour,tTime->Min,tTime->Sec);
		snprintf(tmpPath,sizeof(tmpPath),"/tmp/hplc/%s",fileName);
		if(_makeFileHead(type,tmpPath,tTime,NULL,NULL))
			iRc = _export_areaIdent(tmpPath);
		break;
	case EXDATA_TYPE_PHASE: //相位识别
		snprintf(fileName,sizeof(fileName),"phaseIdentify_%04d%02d%02d%02d%02d%02d.csv",tTime->wYear,tTime->Mon,tTime->Day,tTime->Hour,tTime->Min,tTime->Sec);
		snprintf(tmpPath,sizeof(tmpPath),"/tmp/hplc/%s",fileName);
		if(_makeFileHead(type,tmpPath,tTime,NULL,NULL))
			iRc = _export_phaseIdent(tmpPath);
		break;
	case EXDATA_TYPE_CURVE: //模块负荷曲线
		snprintf(fileName,sizeof(fileName),"loadCurve_%04d%02d%02d%02d%02d%02d.csv",tTime->wYear,tTime->Mon,tTime->Day,tTime->Hour,tTime->Min,tTime->Sec);
		snprintf(tmpPath,sizeof(tmpPath),"/tmp/hplc/%s",fileName);
		if(_makeFileHead(type,tmpPath,tTime,sTime,eTime))
			iRc = _export_loadCurve(tmpPath,sTime,eTime);
		break;
	case EXDATA_TYPE_ASSET: //模块资产管理
		snprintf(fileName,sizeof(fileName),"assetsManage_%04d%02d%02d%02d%02d%02d.csv",tTime->wYear,tTime->Mon,tTime->Day,tTime->Hour,tTime->Min,tTime->Sec);
		snprintf(tmpPath,sizeof(tmpPath),"/tmp/hplc/%s",fileName);
		if(_makeFileHead(type,tmpPath,tTime,NULL,NULL))
			iRc = _export_assetManager(tmpPath);
		break;
	}
	
	if(iRc == 0)
	{
		uint32 dwAddr[2]= {0};
		char usbPath[32];
		char usbDir[64];
		char destPath[128];
		char szTmp[200];
		
		if(deal_usb_patch(usbPath,sizeof(usbPath)))
		{
			if (sys_TerminalAddrRead(&dwAddr[0],&dwAddr[1]))
				snprintf(usbDir,sizeof(usbDir),"%s/%06X%06X/HPLC",usbPath,dwAddr[0],dwAddr[1]);
			else
				snprintf(usbDir,sizeof(usbDir),"%s/XXXXXXXXXXXX/HPLC",usbPath);
			CreatAppDir(usbDir);
			snprintf(destPath,sizeof(destPath),"%s/%s",usbDir,fileName);
			snprintf(szTmp,sizeof(szTmp),"mv %s %s",tmpPath,destPath);
#if(MOS_LINUX)
			system(szTmp);
#endif
			return TRUE;
		}
	}
	return FALSE;
}

void _exportData(HPARA hUser)
{
#if(MOS_LINUX)
	uint8 type=(uint8)(size_t)hUser;
	TTime tTime;
	uint8 count = 0;

	if(!check_usb_mount())
	{
		MsgBox(NULL, "U盘未挂载...");
		return;
	}
	CreatAppDir("/tmp/hplc");
	GetTime(&tTime);
	MsgBox(NULL, "开始导出...");
#if (MOS_LINUX)
	_app_lcd_screen_refresh();
#endif

	if((type == EXDATA_TYPE_AREA)||(type == EXDATA_TYPE_ALL))
	{//台区识别
		if(_deal_exportData(EXDATA_TYPE_AREA,&tTime,NULL,NULL))
			count++;
	}
	if((type == EXDATA_TYPE_PHASE)||(type == EXDATA_TYPE_ALL))
	{//相位识别
		if(_deal_exportData(EXDATA_TYPE_PHASE,&tTime,NULL,NULL))
			count++;
	}
	if((type == EXDATA_TYPE_CURVE)||(type == EXDATA_TYPE_ALL))
	{//模块负荷曲线
		TTime sTime,eTime;
		uint32 mins;

		mins = Time2Min(&tTime)/15*15;
		Min2Time(mins,&eTime);
		mins -= 1440;
		Min2Time(mins,&sTime);
		if(_deal_exportData(EXDATA_TYPE_CURVE,&tTime,&sTime,&eTime))
			count++;
	}
	if((type == EXDATA_TYPE_ASSET)||(type == EXDATA_TYPE_ALL))
	{//模块资产管理
		if(_deal_exportData(EXDATA_TYPE_ASSET,&tTime,NULL,NULL))
			count++;
	}
	if(count)
	{
#if (MOS_LINUX)
		sync();
#endif
		MsgBox(NULL, "数据导出成功!");
	}
	else
		MsgBox(NULL, "数据导出失败!");
	os_Sleep(2000);
	WinClose();
#endif
}
