///////////////////////////////////////////////////////////////
//	文 件 名 :CSG2019AFN13.c
//	文件功能 :
//	作    者 :YBJ
//	创建时间 :2015.3.16
//	项目名称 :
//	操作系统 :Linux
//	备    注 :CSPG代表南方电网(China Southern Power Grid )，P代表规约。
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
const TDI2Size afn13DI2Size[] = {
	{0xE2000001,sizeof(TCSG_E2000001)},        //计量装置门开闭
	{0xE2000002,sizeof(TCSG_E2000002)},        //电流反极性
	{0xE2000003,sizeof(TCSG_E2000003)},        //电压逆相序
	{0xE2000004,sizeof(TCSG_E2000004)},        //电流不平衡
	{0xE2000005,sizeof(TCSG_E2000005)},        //电压不平衡
	{0xE2000006,sizeof(TCSG_E2000006)},        //零序电流偏大
	{0xE2000007,sizeof(TCSG_E2000007)},        //A相TA二次侧短路
	{0xE2000008,sizeof(TCSG_E2000008)},        //B相TA二次侧短路
	{0xE2000009,sizeof(TCSG_E2000009)},        //C相TA二次侧短路
	{0xE200000A,sizeof(TCSG_E200000A)},        //A相TA二次侧开路
	{0xE200000B,sizeof(TCSG_E200000B)},        //B相TA二次侧开路
	{0xE200000C,sizeof(TCSG_E200000C)},        //C相TA二次侧开路
	{0xE200000D,sizeof(TCSG_E200000D)},        //A相潮流反向
	{0xE200000E,sizeof(TCSG_E200000E)},        //B相潮流反向
	{0xE200000F,sizeof(TCSG_E200000F)},        //C相潮流反向
	{0xE2000010,sizeof(TCSG_E2000010)},        //A相电流过流
	{0xE2000011,sizeof(TCSG_E2000011)},        //B相电流过流
	{0xE2000012,sizeof(TCSG_E2000012)},        //C相电流过流
	{0xE2000013,sizeof(TCSG_E2000013)},        //A相电流失流
	{0xE2000014,sizeof(TCSG_E2000014)},        //B相电流失流
	{0xE2000015,sizeof(TCSG_E2000015)},        //C相电流失流
	{0xE2000016,sizeof(TCSG_E2000016)},        //A相电压失压
	{0xE2000017,sizeof(TCSG_E2000017)},        //B相电压失压
	{0xE2000018,sizeof(TCSG_E2000018)},        //C相电压失压
	{0xE2000019,sizeof(TCSG_E2000019)},        //全失压
	{0xE200001A,sizeof(TCSG_E200001A)},        //A相电压过压
	{0xE200001B,sizeof(TCSG_E200001B)},        //B相电压过压
	{0xE200001C,sizeof(TCSG_E200001C)},        //C相电压过压
	{0xE200001D,sizeof(TCSG_E200001D)},        //A相电压断相
	{0xE200001E,sizeof(TCSG_E200001E)},        //B相电压断相
	{0xE200001F,sizeof(TCSG_E200001F)},        //C相电压断相
	{0xE2000020,sizeof(TCSG_E2000020)},        //A相电压畸变
	{0xE2000021,sizeof(TCSG_E2000021)},        //B相电压畸变
	{0xE2000022,sizeof(TCSG_E2000022)},        //C相电压畸变
	{0xE2000023,sizeof(TCSG_E2000023)},        //A相电流畸变
	{0xE2000024,sizeof(TCSG_E2000024)},        //B相电流畸变
	{0xE2000025,sizeof(TCSG_E2000025)},        //C相电流畸变
	{0xE2000026,sizeof(TCSG_E2000026)},        //无功过补偿
	{0xE2000027,sizeof(TCSG_E2000027)},        //无功欠补偿
	{0xE2000028,sizeof(TCSG_E2000028)},        //功率超定值
	{0xE2000029,sizeof(TCSG_E2000029)},        //负荷过载
	{0xE200002A,sizeof(TCSG_E200002A)},        //超合同容量用电
	{0xE200002B,sizeof(TCSG_E200002B)},        //剩余电费不足
	{0xE200002C,sizeof(TCSG_E200002C)},        //示度下降
	{0xE200002D,sizeof(TCSG_E200002D)},        //电能表飞走
	{0xE200002E,sizeof(TCSG_E200002E)},        //电能表停走
	{0xE200002F,sizeof(TCSG_E200002F)},        //电能表通讯失败
	{0xE2000030,sizeof(TCSG_E2000030)},        //差动告警
	{0xE2000031,sizeof(TCSG_E2000031)},        //最大需量手动复零
	{0xE2000032,sizeof(TCSG_E2000032)},        //时钟电池电压过低
	{0xE2000033,sizeof(TCSG_E2000033)},        //设备掉电
	{0xE2000034,sizeof(TCSG_E2000034)},        //设备上电
	{0xE2000035,sizeof(TCSG_E2000035)},        //电能表编程时间更改
	{0xE2000036,sizeof(TCSG_E2000036)},        //电能表时段或费率更改
	{0xE2000037,sizeof(TCSG_E2000037)},        //电能表脉冲常数更改
	{0xE2000038,sizeof(TCSG_E2000038)},        //计量互感器倍率更改
	{0xE2000039,sizeof(TCSG_E2000039)},        //遥信变位
	{0xE200003A,sizeof(TCSG_E200003A)},        //月通信流量越限
	{0xE200003B,sizeof(TCSG_E200003B)},        //继电器变位
	{0xE200003C,sizeof(TCSG_E200003C)},        //电能表拉合闸失败
	{0xE200003D,sizeof(TCSG_E200003D)},        //抄表失败
	{0xE200003E,sizeof(TCSG_E200003E)},        //电能表时钟异常
	{0xE200003F,sizeof(TCSG_E200003F)},        //电能表校时失败
	{0xE2000040,sizeof(TCSG_E2000040)},        //电能表A、B、C相失压总次数
	{0xE2000041,sizeof(TCSG_E2000041)},        //电能表A、B、C相失流总次数
	{0xE2000042,sizeof(TCSG_E2000042)},        //电能表A、B、C相潮流反向总次数
	{0xE2000043,sizeof(TCSG_E2000043)},        //电能表编程总次数
	{0xE2000044,sizeof(TCSG_E2000044)},        //A相电压偏差越限
	{0xE2000045,sizeof(TCSG_E2000045)},        //B相电压偏差越限
	{0xE2000046,sizeof(TCSG_E2000046)},        //C相电压偏差越限
	{0xE2000047,sizeof(TCSG_E2000047)},        //频率偏差越限
	{0xE2000048,sizeof(TCSG_E2000048)},        //A相闪变越限
	{0xE2000049,sizeof(TCSG_E2000049)},        //B相闪变越限
	{0xE200004A,sizeof(TCSG_E200004A)},        //C相闪变越限
	{0xE200004B,sizeof(TCSG_E200004B)},        //电压不平衡越限
	{0xE200004C,VAR_PARA(sizeof(TCSG_E200004C)-1)}, //发现未知电表
	{0xE200004D,sizeof(TCSG_E200004D)},        //表端钮盒开启告警
	{0xE200004E,sizeof(TCSG_E200004E)},        //表盖开启告警
	{0xE2000056,sizeof(TCSG_E2000056)},	  	   //备用电池欠压告警
	{0xE2000058,sizeof(TCSG_E2000058)},		   //电能表载波模块更换告警
	{0xE2000060,sizeof(TCSG_E2000060)},        //安全监测告警
	{0xE2000061,sizeof(TCSG_E2000061)},        //测量点参数变更
	{0xE2000062,sizeof(TCSG_E2000062)},        //终端模块更换告警
	{0xE2000064,sizeof(TCSG_E2000064)},        //电能表计量芯片故障
	{0xE2000057,sizeof(TCSG_E2000057)},	       //终端远程模块更换告警
	{0xE20000A1,sizeof(TCSG_E20000A1)},        //停电告警 电瓶车充电告警
	{0xE2000070,sizeof(TCSG_E2000070)},        //操作系统异常告警
	{0xE2000071,sizeof(TCSG_E2000071)},        //微应用异常告警
	#ifdef FUNC_NEW_BD
	{0xE2000073,sizeof(TCSG_E2000073)},        //开关状态异常
	#endif
	{0xE200007A,sizeof(TCSG_E200007A)},        //电流逆相序告警
	{0xE200007B,sizeof(TCSG_E200007B)},        //零线电流异常告警
	{0xE2000081,sizeof(TCSG_E2000081)},        //A相电能质量告警
	{0xE2000082,sizeof(TCSG_E2000082)},        //B相电能质量告警
	{0xE2000083,sizeof(TCSG_E2000083)},        //C相电能质量告警
	{0xE2000084,sizeof(TCSG_E2000084)},        //电表管理单元透传上送告警
	{0xE2000085,sizeof(TCSG_E2000085)},        //A相暂态电压异常告警
	{0xE2000086,sizeof(TCSG_E2000086)},        //B相暂态电压异常告警
	{0xE2000087,sizeof(TCSG_E2000087)},        //C相暂态电压异常告警
#ifdef PEE_DEEP_APP
	{0xE200009A,sizeof(TCSG_E200009A)},        //入网设备台区识别告警
#endif
#ifdef FUNC_CURDROP
	{0xE20000A2,sizeof(TCSG_E20000A2)},        //电流骤降
#endif
	{0xE20000FC,sizeof(TCSG_E20000FC)},        //节点停电
	{0xE20010FF,DI_SETS(0,0x1,0x4E)},
	{0xE200FFFF,DI_SETS(1,0x1,0x4E)},		   //前面有个数据集所以跳跃1.
	{UNLIGAL_DI,0}
};
static uint8 Buf[4096];
uint32 GetAfn13DISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	uint32 AttachSize = 0;
	if (NULL == pShBase)
	{
		return (uint32)(GetDISize(afn13DI2Size,dwDI)+((dwDI == 0xE200004C)?20*sizeof(TSMeter):0));		//最大化需求
	}
	//获得变长部分长度
	switch(dwDI)
	{
	case 0xE200004C:
	case 0xE2000084:
	case 0xE20000FC:
		AttachSize = GetAttachSize();
		break;
	default: 
		AttachSize = 0;
		break;
	}
	return (uint32)(GetDISize(afn13DI2Size,dwDI)+AttachSize);	
}

void MoveNextAfn13( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor + GetAfn13DISize( pShBase, dwDI) );
}

void DealAfn13(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG_DATA_SHELL_BASE shBaseUp;
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TCSG2019	*p = (TCSG2019*)GethGy();
//TCsgAlm	tmpAlm;												//事件暂时存储
TCSG_DateTimeYYMDHM *pDTStart,*pDTEnd;						//开始、结束时间
TTime		   tStart,tEnd,tTmp;								//开始、结束系统时间
//uint32		   dwStartSec,dwEndSec;
uint16 wMPCnt,wPn;
TCSG_DATA_UNIT_ID DUId;									//存储的临时的测量点信息和数据标识
//uint32			  dwCurDI;									//加上数据集子项后的DI
//uint8			  byAlmCnt = 0,byA;							//告警记录个数，告警循环变变量
//uint8			  byCalDCnt = 0,byErrCnt = 0;						//招测的数据项个数和无对应数据项数据项个数
uint16 wNum;
uint16 wI;
uint8 *pBuf;
TCsgAlm *pCsgAlm;
uint8 next=0;
uint32 len=0;

	CHECKPTR0( p );
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_13 ))
	{
		return;
	}
	//组上行帧
	if ( WR_OK == SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_13, pAfnBaseDwn ) )
	{
#if(TRUE)
		do 
		{
			pBuf = Buf;
			DUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
			wMPCnt = (uint16)GetCurpns(&shBaseDwn,p->pnArray);
			if (wMPCnt)
			{
				if(MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
				{
					pDTStart = (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
					CSG_DTToTimeYYMDHm(pDTStart,&tTmp,TD12);
					MoveNext(&shBaseDwn,ATE_DTIME,0);
					
					pDTEnd = (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
					CSG_DTToTimeYYMDHm(pDTEnd,&tEnd,TD12);
					MoveNext(&shBaseDwn,ATE_DTIME,0);
										
					for(wPn=0;wPn<wMPCnt;wPn++)
					{
						memcpy(&tStart,&tTmp,sizeof(TTime));
						next = 0;
						while((wNum = csgReadAlm(p->pnArray[wPn],DUId.dwDI,&tStart,&tEnd,Order_Pos,pBuf,sizeof(Buf),&next)))
						{
							for (wI=0;wI<wNum;wI++)
							{
								pCsgAlm = (TCsgAlm *)pBuf;

								AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,p->pnArray[wPn],GetAfn13DISize(NULL,DUId.dwDI));
								MoveNext(&shBaseUp,ATE_UNIT_ID,0);
								if(DUId.dwDI == 0xE200004C)
									len = pCsgAlm->Ard.Ard22.byNum*sizeof(TSMeter);
								else if(DUId.dwDI == 0xE2000084)
									len =pCsgAlm->Ard.Ard42.wFrameLen;
								else if(DUId.dwDI == 0xE20000FC)
									len =pCsgAlm->Ard.Ard97.wNum*sizeof(TTdInfo);
								else
									len = 0;
								if (!CSGBufIsEnough(&shBaseUp,GetAfn13DISize(NULL,DUId.dwDI)+len))
								{
									StartNewFrame(pAfnBaseDwn,&shBaseUp);
									AddUnitID(pAfnBaseDwn,&shBaseUp,DUId.dwDI,p->pnArray[wPn],GetAfn13DISize(NULL,DUId.dwDI));
									MoveNext(&shBaseUp,ATE_UNIT_ID,0);
								}
								
								if((LLBYTE(DUId.dwDI) == 0x81) || (LLBYTE(DUId.dwDI) == 0x82) ||(LLBYTE(DUId.dwDI) == 0x83)\
									|| (LLBYTE(DUId.dwDI) == 0x85) || (LLBYTE(DUId.dwDI) == 0x86) ||(LLBYTE(DUId.dwDI) == 0x87))
								{
									MSec2Time(pCsgAlm->Head.nTimeMs+1000,&tStart);
								}
								else
								{
									Sec2Time(pCsgAlm->Head.dwTime+1,&tStart);
								} 
								Alm2Buf(pCsgAlm,(uint8*)Data(&shBaseUp));
								if(len)
									SetAttachSize(len);							
								MoveNext(&shBaseUp,AT_AFN_13,DUId.dwDI);
								pBuf += GetAlmSize(pCsgAlm);
							}
							if(next == 0)
								break;
							pBuf = Buf;
						}
					}
				}
				else
					goto ENDWHILE;				
			}
			else
			{
				if (MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
					continue;
				else
					goto ENDWHILE;
			}
		} while(HaveData(&shBaseDwn));
#else
		do 
		{		
			DUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);						
			if( /*GetRealDIandCnt(afn13DI2Size, DUId.dwDI,&pFirstTD2Size,&byDISetsCnt,&wDIInc )&&	*/	//获取实际的DI和当前数据标识集合中的DI个数用于循环解析		
				(0!=(wMPCnt=(uint16)GetCurpns(&shBaseDwn,p->pnArray))))								//获取测量点个数
			{
				byCalDCnt++;
				if(!MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 ))
				{//下行帧滚动
					goto ENDWHILE;
				}
				pDTStart = (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
				CSG_DTToTimeYYMDHm(pDTStart,&tStart,TD12);
				MoveNext(&shBaseDwn,ATE_DTIME,0);
				dwStartSec = Time2Sec(&tStart);
				pDTEnd = (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
				CSG_DTToTimeYYMDHm(pDTEnd,&tEnd,TD12);
				MoveNext(&shBaseDwn,ATE_DTIME,0);
				dwEndSec = Time2Sec(&tEnd);
				if(dwStartSec >= dwEndSec)
				{//两个时间相同
					if(!EventAlmErrProc(&shBaseUp,&shBaseDwn,&byCalDCnt,&byErrCnt))
					{
						return;
					}
					continue;
				}
				byAlmCnt = (uint8)csgGetAlmNum((uint16)(DUId.dwDI&0xFFFF),&tStart,&tEnd);
				if (byAlmCnt == 0)
				{
					if(!EventAlmErrProc(&shBaseUp,&shBaseDwn,&byCalDCnt,&byErrCnt))
					{
						return;
					}
					continue;
				}
				for(wPn = 0 ; wPn < wMPCnt; wPn++)
				{
					dwCurDI = DUId.dwDI;

					for (byA = 0; byA < byAlmCnt; byA++)
					{
						if (csgReadAlm(p->pnArray[wPn],(uint16)(dwCurDI&0xFFFF),&tStart,byA,&tmpAlm))
						{//有数据就填充
							AddUnitID( pAfnBaseDwn, &shBaseUp,dwCurDI, p->pnArray[wPn],  GetAfn13DISize(NULL,dwCurDI));
							MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );
							switch(dwCurDI)
							{
							case 0xE200004C:			//变长部分
								Alm2Buf(&tmpAlm,(uint8*)Data(&shBaseUp));
								SetAttachSize(tmpAlm.Ard.Ard22.byNum*sizeof(TSMeter));
								break;
							default:
								Alm2Buf(&tmpAlm,(uint8*)Data(&shBaseUp));
								break;
							}//switch
							MoveNext( &shBaseUp, AT_AFN_13, dwCurDI );//上行帧滚动
							AlmACDSet(0x00);
						}
					}//for(byA)
				}//for(wPn);
			}//if(GetRealDIandCnt)
			else
			{//如果数据标识不存在
				if(!MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 ))
				{//下行帧滚动
					goto ENDWHILE;
				}
				continue;
			}
		} while (HaveData(&shBaseDwn));	
#endif
		//加尾即可
ENDWHILE:
		if (NoData(&shBaseUp))
		{
			AllDeny(&shBaseUp);
			return;
		}
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
		AddTp(pAfnBaseDwn, &shBaseUp);
#endif
		AddTail( pAfnBaseDwn, &shBaseUp ,TRUE);
		return;
	}//if(SmockWriteAFNup)
}
//#endif
