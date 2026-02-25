///////////////////////////////////////////////////////////////
//	文 件 名 :jcMeterRate.c
//	文件功能 :费率管理
//	作    者 : 电表软件部、孙可
//	创建时间 : 2021年7月19日
//	项目名称 ：Protocol
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"

/* 当前费率 */
uint8 CurrArea, CurrSegment, CurrSegTable,CurrRatioBak;
static uint8 CurrRatio;
//-----------------------------------------------
//函数功能: 判断时区或者时段是否合法
//
//参数: 
//			Type[in]				0：时区表  1：时段表
//          pAreaAndSegment[in]		3字节，当前时区或当前时段
//         
//返回值:  	TRUE/FALSE
//备注: 
//-----------------------------------------------
static BOOL _CheckAreaAndSegment( uint8 Type, uint8 *pAreaAndSegment )
{
uint8 i;

	if( Type == 0 )//时区
	{
		for(i=0; i<3; i++)
		{
			if( pAreaAndSegment[i] == 0x00 )
			{
				return FALSE;
			}
		}
		if( (pAreaAndSegment[2] > OOP_MAX_DAYPERIODS) 
			|| (pAreaAndSegment[1] > 31) 
			|| (pAreaAndSegment[0] > 12) )
		{
			return FALSE;
		}
	}
	else//时段
	{
		if( (pAreaAndSegment[2] > MAX_RATIO) 
			|| (pAreaAndSegment[2] == 0x00) 
			|| (pAreaAndSegment[1] > 59) 
			|| (pAreaAndSegment[0] > 23) )
		{
			return FALSE;
		}
	}
	return TRUE;
}

//-----------------------------------------------
//函数功能: 将时区表或时段表进行排序
//
//参数: 
//			AreaAndSegmentNum[in]	时区表内时区个数 或 时段表内时段个数
//          pAreaAndSegment[in]		时区表或时段表
//         
//返回值:  	无
//备注: 
//-----------------------------------------------
static void _SortAreaAndSegment( uint8 AreaAndSegmentNum, uint8 *pAreaAndSegment )
{
uint8 i,j,i0,i1,i2,j0,j1,j2;
uint8 Temp;

	for(i=0; i<AreaAndSegmentNum; i++)
	{
		for(j=i; j<AreaAndSegmentNum; j++)
		{
			i0 = i*3+0;
			j0 = j*3+0;
			i1 = i*3+1;
			j1 = j*3+1;
			i2 = i*3+2;
			j2 = j*3+2;

			//如果日大于，或日等于但时大于
			if( (pAreaAndSegment[i0] > pAreaAndSegment[j0])
				||((pAreaAndSegment[i0] == pAreaAndSegment[j0])&&(pAreaAndSegment[i1] > pAreaAndSegment[j1])))
			{
				Temp = pAreaAndSegment[i0];
				pAreaAndSegment[i0] = pAreaAndSegment[j0];
				pAreaAndSegment[j0] = Temp;

				Temp = pAreaAndSegment[i1];
				pAreaAndSegment[i1] = pAreaAndSegment[j1];
				pAreaAndSegment[j1] = Temp;

				Temp = pAreaAndSegment[i2];
				pAreaAndSegment[i2] = pAreaAndSegment[j2];
				pAreaAndSegment[j2] = Temp;
			}
		}
	}
}

//-----------------------------------------------
//函数功能: 搜索时区表和时段表的公共函数
//
//参数: 
//			Type[in]				0：时区表  1：时段表
//          Num[in]					时区数或时段表数
//			pPara[in]				参数          
//返回值:  	返回搜索到的时段表号或费率数
//备注: 
//-----------------------------------------------
static uint8 _SearchTabel( uint8 Type, uint8 Num, uint8 *pBuf)
{
uint8 CurrValue,j,k;
uint16 i,l,wDateTime;
uint8 DateBuf[4];
uint8 *p;

	p = (uint8 *)pBuf;
	l = FALSE;
	j = Num;

	//--------把非法的时段或时区去掉
	k = 0;
	for(i = 0; i < j; i++)
	{
		if( _CheckAreaAndSegment( Type, &p[i*3] ) == FALSE )
		{
			continue;
		}
		else
		{
			memcpy( &p[k*3], &p[i*3], 3 );
			k++;
		}
	}

	//--------排序
	j = k;
	_SortAreaAndSegment( j, p );

	//--------获取当前月日时分
	api_GetRtcDateTime(DATETIME_MMDDhhmm,DateBuf);	
	if( Type == 0 )//时区表--月日
	{
		wDateTime = DateBuf[0];
		wDateTime <<= 8;
		wDateTime += DateBuf[1];
	}
	else//时段表--时分
	{
		wDateTime = DateBuf[2];
		wDateTime <<= 8;
		wDateTime += DateBuf[3];
	}

	//-------搜当前时段表号或者费率号 CurrValue
	i = p[0];
	i <<= 8;
	i += p[1];

	//当前日期/时间还没到第一时区/时段
	if( wDateTime < i )//处理掉最后一个时区
	{
		l = TRUE;
	}
	//当前日期/时间已经到第一时区/时段
	else
	{
		i = p[3*j-3];
		i <<= 8;
		i += p[3*j-2];
		//当前日期/时间已经到最后一时区/时段
		if( wDateTime >= i )
		{
			l = TRUE;
		}
	}

	//如果当前日期/时间没到第一时区/时段，已经到最后一时区/时段
	if( l == TRUE )
	{
		//k取最后一时区/时段的时段表号或费率数
		k = p[3*j-1];
		//CurrValue 取 时区数/时段表数
		CurrValue = j;
	}
	else
	{
		//搜索整个表
		p += 3;//因为小于第一个时区的情况前面已经判断了

		for(i=1; i<j; i++)//因为前面已经处理了一个时区，所以这里应少判一个时区
		{
			l = p[0];
			l <<= 8;
			l += p[1];
			if( wDateTime < l )
			{
				//当前日期/时间没到这个时区/时段
				//k取上一个时区/时段的时段表号或费率数
				p -= 3;
				k = p[2];
				l = TRUE;

				break;
			}

			p += 3;
		}

		//没找到时区，取第一个时区的时段表号
		if( l == FALSE )
		{
			k = p[2];
			CurrValue = 1;
		}
		else
		{
			CurrValue = (uint8)i;
		}
	}

	//判断当前时段表号与备份时段表号是否一致
	//判断当前费率号与备份费率号是否一致
	if( Type == 0 )//时区表 
	{
		if( CurrValue != CurrArea )
		{
			CurrArea = CurrValue;
		}
	}
	else//时段表 
	{
		if( CurrSegment != CurrValue )
		{
			CurrSegment = CurrValue;
		}
	}
	return k;
}

//-----------------------------------------------
//函数功能: 检测时段表，每分钟调用一次
//
//参数: 
//                    
//返回值:  	无
//备注: 搜索当前节假日表，周休日字，时区表，时段表，找到当前时段  
//本函数移植了 电表软件部的代码
//-----------------------------------------------
void api_CheckTimeTable(void)
{
uint16 i, j, k;
uint8 DateBuf[4];
uint8 * p;
uint8 Array[OOP_MAX_DAYPERIOD*3];
uint8 SegTable;
TMeterPara *pPara=pGetPara();
	
	//时段表号
	k = 0xff00;
	//公共假日处理
	{
		j = pPara->holiDayCfg.nNum;					//公共假日数
	
		if( (j==0xff) || (j==0xffff) )				//安徽要求：公共假日数设置为FF，表示不采用
		{
			j = 0;
		}
	
		if( j != 0 )
		{				
			if( j > OOP_MAX_PUBHOLIDAY )//如果大于最大假日数按最大的处理
			{
				j = OOP_MAX_PUBHOLIDAY;
				//给出错信息
			}
			
			//读公共假日表
			//每项格式为-----年(2字节)：月：日：星期 时段标号（3、2、1、0）
			for(i = 0; i < OOP_MAX_PUBHOLIDAY; i ++)
			{
				/* 兼容电表代码的格式 */
				PUBHOLIDAY *pHoliday = &pPara->holiDayCfg.holiday[i];
				Array[i * 6 + 0] = LOBYTE(pHoliday->date.year);
				Array[i * 6 + 1] = LOBYTE(pHoliday->date.year);
				Array[i * 6 + 2] = pHoliday->date.month;
				Array[i * 6 + 3] = pHoliday->date.mday;
				Array[i * 6 + 4] = pHoliday->date.wday;
				Array[i * 6 + 5] = pHoliday->meterNum;
			}
			p = Array;
	
			//判断是否为公共假日
			api_GetRtcDateTime(DATETIME_20YYMMDD,DateBuf);
			for(i=0; i<j; i++)
			{
				//比较年月日
				if( memcmp( DateBuf, p, 4 ) == 0 )
				{
					k = p[5];
	
					if( k == 0 )
					{
						k = 0xff00;
						continue;
					}
					else
					{
						break;
					}
				}
				
				p += 6;
			}
		}
	}

	//没找到节假日
	//周休日处理
	if( k == 0xff00 )
	{
		//周休日处理 星期天为0
		//判断是否为周休日
		api_GetRtcDateTime( DATETIME_WW, (uint8*)&j );
		if( ((pPara->sunny>>j) & 0x01) == 0 )
		{
			k = pPara->WeekHolidaySegNo;

			if( k == 0 )
			{
				k = 0xff00;
			}
		}
	}

	//没找到周休日
	//时区处理
	if( k == 0xff00)
	{
		//读年时区数
		j = pPara->zoneCfg.nNum;

		/* 这里使用了我公司电表软件部的相关代码,格式要还原成电表代码的格式 */
		for(i = 0; i < OOP_MAX_TIMEZONE; i ++)
		{
			Array[i * 3 + 0] = pPara->zoneCfg.period[i].mon;
			Array[i * 3 + 1] = pPara->zoneCfg.period[i].day;
			Array[i * 3 + 2] = pPara->zoneCfg.period[i].meterNum;
		}
		if( (j == 0) || (j > OOP_MAX_TIMEZONE) )//为零或大于最大时区数均取第一时区
		{
			k = pPara->zoneCfg.period[0].meterNum;
			CurrArea = 1;
		}
		else
		{
			k = _SearchTabel( 0, (uint8)j, Array );
		}
	}

	//时段处理
	j = pPara->periodPara.dPeriod;
	if( (j == 0) || (j > OOP_MAX_DAYPERIOD) )//如果时段数为0或大于最大时段个数，则置为最大时段个数
	{
		j = OOP_MAX_DAYPERIOD;
	}

	//读时段表
	if( (k==0)||(k>pPara->periodPara.dPeriodMet) )//OOP_MAX_DAYPERIODS) )//时段表号为0或大于最大时段表数时取第一时段表
	{
		k = 0;
	}
	else
	{
		k -= 1;
	}
	//当前时段表号
	SegTable = k + 1;
	if(CurrSegTable != SegTable)
	{	/* RN2026只做了一套时段表,如果交采APP上时段表发生变化.应同步至RN2026 */
		CurrSegTable = SegTable;
	}

	/* 这里使用了我公司电表软件部的相关代码,格式要还原成电表代码的格式 */
	for(i = 0; i < OOP_MAX_DAYPERIOD; i ++)
	{
		Array[i * 3 + 0] = pPara->dayPeriodCfg.dPeriod[k].period[i].hour;
		Array[i * 3 + 1] = pPara->dayPeriodCfg.dPeriod[k].period[i].min;
		Array[i * 3 + 2] = pPara->dayPeriodCfg.dPeriod[k].period[i].rateNO;
	}

	k = _SearchTabel( 1, (uint8)j, Array );

	//费率处理
// 	j = pPara->periodPara.rate;
// 	if( (k==0) || (k > OOP_MAX_RATES) || (k>j) )//如果费率号为0或大于最大费率数则当费率1处理
// 	{
// 		k = RATE_3_PING;//缺省认为是平时段
// 	}

	if( CurrRatio != k )
	{
		//切换费率
		CurrRatio	= (uint8)k;
		CurrRatioBak= (uint8)k;
	}
}

//-----------------------------------------------
//函数功能: 判断切换时间
//
//参数: 
//			byType[in]				
//				0--两套时区表切换冻结 
//				1--两套日时段表切换冻结 
//				2--两套分时费率切换冻结 
//				3--两套梯度切换冻结 
//				4--保留
//         
//返回值:  	TRUE/FALSE
//备注: 
//-----------------------------------------------
static BOOL JudgeTableSwitch(uint8 byType)
{
TMeterPara *pPara = pGetPara();
uint32 dwSwitchTime;

	if(byType == SWITCH_FREEZE_BY_TWO_TIM_ZONE)
	{
		dwSwitchTime = api_CalcInTimeRelativeMin(&pPara->TwoTimeAreaSwTime);
	}
	else if(byType == SWITCH_FREEZE_BY_TWO_DAY_PERIOD)
	{
		dwSwitchTime = api_CalcInTimeRelativeMin(&pPara->TwoDayTimSegSwTime);
	}
	else
	{
		return FALSE;
	}
	
	//如果切换时间为0，应该是切换过，也可能初始化为0，没切换过，则不切换
	if( (dwSwitchTime == 0) || ((dwSwitchTime > 0x60000000)) )
	{        
		return FALSE;
	}
	//如果切换时间没到，则不切换
	if( g_RelativeMin < dwSwitchTime )
	{		
		return FALSE;
	}
	else
	{/* 切换时间已过 */		
		return TRUE;	
	}
}

//-----------------------------------------------
//函数功能: 读出备用套数值切换到当前套
//
//参数: 	Type[in] 0--时区表  1--时段表
//                    
//返回值:  	TRUE/FALSE
//
//备注:   
//-----------------------------------------------
static BOOL CopyBackupToCurrent( uint16 Type )
{
TMeterPara *pPara = pGetPara();
	
	if( Type == SWITCH_FREEZE_BY_TWO_TIM_ZONE )
	{
		memcpy(&pPara->zoneCfg, &pPara->zoneCfg_back, sizeof(OOP_TIMEZONE_T));
		memset(&pPara->TwoTimeAreaSwTime,0,sizeof(OOP_DATETIME_S_T));
		pPara->TwoTimeAreaSwTime.second = 0xFF;	
		//Dbase_WriteNormal(LOGICNO_JC,MPNO_JC, OAD_G_TIMEZONE_LIST_NOW, &pPara->zoneCfg, sizeof(OOP_TIMEZONE_T)); //需要时改写为南网接口
		//Dbase_WriteNormal(LOGICNO_JC,MPNO_JC, OAD_G_TWO_TIMEZONE_SW_TIM, &pPara->TwoTimeAreaSwTime, sizeof(OOP_DATETIME_S_T));
	}
	else if( Type == SWITCH_FREEZE_BY_TWO_DAY_PERIOD )
	{
		memcpy(&pPara->dayPeriodCfg, &pPara->dayPeriodCfg_back, sizeof(OOP_DAYPERIOD_T));
		memset(&pPara->TwoDayTimSegSwTime,0,sizeof(OOP_DATETIME_S_T));
		pPara->TwoDayTimSegSwTime.second = 0xFF;	
		//Dbase_WriteNormal(LOGICNO_JC,MPNO_JC, OAD_G_DAYTI_LIST_NOW, &pPara->dayPeriodCfg, sizeof(OOP_DAYPERIOD_T)); //需要时改写为南网接口
		//Dbase_WriteNormal(LOGICNO_JC,MPNO_JC, OAD_G_TWO_DAYTI_SW_TIM, &pPara->TwoDayTimSegSwTime, sizeof(OOP_DATETIME_S_T));
	}
	else
	{
		return FALSE;
	}          	
	return TRUE;
}

//-----------------------------------------------
//函数功能: 每分钟判断切换时间
//
//参数: 	无
//			
//返回值:  	无
//备注: 每分钟调用一次，只置冻结标志，并不冻结数据，冻结数据后面再做，冻结时再把标志清掉
//
//-----------------------------------------------
void ProcTableSwitchTask(void)
{/* 时区或时段切换时,需冻结的对象 */	
const uint16 SwitchFreezeOI[SWITCH_FREEZE_MAX] = {0x5008,0x5009};//.{ eFREEZE_TIME_ZONE_CHG, eFREEZE_DAY_TIMETABLE_CHG };
uint8 i;

	for( i=0; i< ArraySize(SwitchFreezeOI); i++ )
	{
		if( JudgeTableSwitch(i) )
		{
			/* 拷贝备用套->当前套 */
			CopyBackupToCurrent( i ); 

			/* 置冻结标志 */
			api_SetFreezeFlag( SwitchFreezeOI[i], 0 );
		}
	}	
}

uint8 Get_rate_now(void)
{/*	获取当前费率  */
	return CurrRatio;
}

void Task_Rate_Pro(void)
{/*	费率任务(秒任务) */
static uint32 last_rate_check_min = 0;
	
	/* 时区/时段切换检查 */
	ProcTableSwitchTask();
	/* 产生局部分钟任务 */
	if(last_rate_check_min == g_RelativeMin)
		return;
	
	last_rate_check_min = g_RelativeMin;
	/* 检查时间表 */
	api_CheckTimeTable();
}


