///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019AFN12.c
//	文件功能 : 读取任务数据
//	作    者 : WANG.KC && YBJ
//	创建时间 : 2015.3.16
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
extern BOOL taskCSGReadFwd(TTime *pTime,uint8 byTaskNo,uint8 *pBuf,uint8 *pbyLen);
extern BOOL IsAreaTask(uint32 DIArray[],uint8 DICnt);
extern uint32 GetMonCycle(TTime *pTime);
extern BOOL IsMinuteDataInCache(uint16 mpno,uint32 frztime,uint32 dataId);
#ifdef FUNC_VPP
extern BOOL IsVppTask(uint32 DIArray[],uint8 DICnt);
#endif
void DealAfn12(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
TCSG2019 *pCSG2019 =  NULL;
TCSG_DATA_UNIT_ID *pDataUnit = NULL;
TCSG_DTField *pDTFiled = NULL;
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG_DATA_SHELL_BASE shBaseUp;
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TASK_PARA_TYPE TaskType;
TTask_Para TaskPara;
TTime StartTime;
TTime EndTime;
TTime DataTime;
uint32 dwStartTime;
uint32 dwEndTime;
uint32 dwTimeGap;
uint32 dwTmp;
BOOL bRc;
uint8 byPeriod;
uint8 byUnit;
uint8 byRatio;

	CHECKPTR0(pAfnBaseDwn);

	pCSG2019 = (TCSG2019*)GethGy();
	CHECKPTR0(pCSG2019);

	if (SmockReadAFNdwn(pAfnBaseDwn,&shBaseDwn,AT_AFN_12))
	{
		if (WR_OK == SmockWriteAFNup(pCSG2019->AckInfo.pTxCtrl,&afnBaseUp,&shBaseUp,AT_AFN_12,pAfnBaseDwn))
		{
			pDataUnit = (TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
			if(MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
			{
				bRc = FALSE;
				AddUnitID(pAfnBaseDwn,&shBaseUp,pDataUnit->dwDI,DA2Pn(pDataUnit->byDA1,pDataUnit->byDA2),0);
				MoveNext(&shBaseUp,ATE_UNIT_ID,0);
				TaskType = LHBYTE(pDataUnit->dwDI);
				if(TaskInfoGet(pDataUnit->dwDI,&TaskPara,TaskType,sizeof(TaskPara)))
				{
					pDTFiled = (TCSG_DTField*)Data(&shBaseDwn);
					if(MoveNext(&shBaseDwn,ATE_DTFIELD,0))
					{
						CSG_DTToTimeYYMDHm(&pDTFiled->StartTime,&StartTime,TD12);
						CSG_DTToTimeYYMDHm(&pDTFiled->Deadline,&EndTime,TD12);
						dwStartTime = Time2Min(&StartTime);
						dwEndTime = Time2Min(&EndTime);

						switch(pDTFiled->byDataDensity)
						{
						case 1:
							dwTimeGap = 1;
							break;
						case 2:
							dwTimeGap = 5;
							break;
						case 3:
							dwTimeGap = 15;
							break;
						case 4:
							dwTimeGap = 30;
							break;
						case 5:
							dwTimeGap = 60;
							break;
						case 6:
							dwTimeGap = (uint32)(24*60);
							break;
						default:
							dwTimeGap = 0;
							break;
						}

						if(dwTimeGap == 0)
						{
							switch(TaskType)
							{
							case COMMTASK:
								byPeriod = TaskPara.CommTaskPara.bySamplePeriod; 
								byUnit   = TaskPara.CommTaskPara.bySamplePeriodUnit;
								byRatio  = TaskPara.CommTaskPara.bySampleRatio;
								break;
							case RELAYTASK:
								byPeriod = TaskPara.RealyTaskPara.bySamplePeriod; 
								byUnit   = TaskPara.RealyTaskPara.bySamplePeriodUnit;
								byRatio  = TaskPara.RealyTaskPara.bySampleRatio;
								break;
							default:
								byPeriod = TaskPara.MpTaskPara.bySamplePeriod; 
								byUnit   = TaskPara.MpTaskPara.bySamplePeriodUnit;
								byRatio  = TaskPara.MpTaskPara.bySampleRatio;
								break;
							}

							switch(byUnit)
							{
							case 0:
								dwTimeGap = 1;
								break;
							case 1:
								dwTimeGap = 60;
								break;
							case 2:
								dwTimeGap = (uint32)(24*60);
								break;
							case 3:
								dwTimeGap = GetMonCycle(&StartTime);
								break;
							default:
								dwTimeGap = 0;
								break;
							}

							if (byUnit <= 2)									//月周期暂不支持按抽取倍率上报
							{
								dwTimeGap *= byPeriod;
								if (byRatio == 0)								//为现场任务配置抽取倍率为0修改，默认修正为1
									byRatio = 1;
								dwTimeGap *= byRatio;
							}
						}

						if (dwTimeGap)
						{
							while (dwStartTime < dwEndTime)
							{
								dwTmp = dwStartTime;
								dwTmp /= dwTimeGap;
								dwTmp *= dwTimeGap;
								if (dwStartTime%dwTimeGap)
									dwTmp += dwTimeGap;
								Min2Time(dwTmp,&DataTime);
								
								DealTaskData(&shBaseUp,pAfnBaseDwn,*pDataUnit,&DataTime,&EndTime);
								dwStartTime += dwTimeGap;
							}
							bRc = TRUE;
						}
					}
				}

				if (bRc)
				{
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
					AddTp(pAfnBaseDwn, &shBaseUp);
#endif
					AddTail(pAfnBaseDwn,&shBaseUp,TRUE);
				}
				else
					AllDeny(&shBaseUp);
			}
		}
	}
}

void SetSelfTaskDataArr(TCSG_DATA_SHELL_BASE * pShBase,uint16 wCnt)
{//设置自描述任务数据组数
uint8 *pByte;

	CHECKPTR0(pShBase);
	pByte = (uint8*)((size_t)&pShBase->_pFullFrame->pFrame->dataUnitID+sizeof(TCSG_DATA_UNIT_ID)+1);
	pByte[0] = LOBYTE(wCnt);
	pByte[1] = HIBYTE(wCnt);
}

void SetSelfDesDataHead(TCSG_DATA_SHELL_BASE * pShBase,uint16 wData)
{//设置自描述任务数据头
	//数据结构方式自描述
	*(uint8*)Data(pShBase) = 0;
	pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+1);
	//数据组数
	*(uint8*)Data(pShBase) = LOBYTE(wData);
	pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+1);
	*(uint8*)Data(pShBase) = HIBYTE(wData);
	pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+1);
}

//设置任务格式数据头
void SetTaskDataHead(TCSG_DATA_SHELL_BASE * pShBase)
{
	//数据结构方式为任务格式
	*(uint8*)Data(pShBase) = 1;
	pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+1);
}

BOOL GetReUpData(TCSG_DATA_SHELL_BASE *pShBaseUp,uint16 wMPNo,uint32 dwDI,uint32 dwTime)
{
	uint16 wDA;
	BOOL bRc;
	TTime tTime;
	TCSG_DATA_UNIT_ID *pDataUnit = NULL;
	TCSG_DateTimeYMDHM_Positive *pDataTime = NULL;
	
	pDataUnit = (TCSG_DATA_UNIT_ID *)Data(pShBaseUp);
	MoveNext(pShBaseUp,ATE_UNIT_ID,0);								//信息点、数据标识填充
	
	wDA = Pn2DA(wMPNo);
	pDataUnit->byDA1 = LLBYTE(wDA);
	pDataUnit->byDA2 = HIBYTE(wDA);
	pDataUnit->dwDI = dwDI;
	{
		uint32 dataId;
		
		sys_GetBlockDataIdAndIndex(dwDI,&dataId);
		if(!cache_checkIn(wMPNo,0x0D,dataId,dwTime*60))
		{//数据不在缓冲区内
			readRecord(wMPNo,dwTime*60,dwTime*60+60,0x0D,dataId,2,0);
		}
	}
	Min2Time(dwTime,&tTime);
	bRc = GetTaskData(wMPNo,dwDI,&tTime,pShBaseUp);
	pDataTime = (TCSG_DateTimeYMDHM_Positive*)Data(pShBaseUp);			//填充数据时间
	CSG_DTToTimeYMDHM_Positive(pDataTime,&tTime,TD21);
	MoveNext(pShBaseUp,ATE_DTYMDHM,0);
	return bRc;
}

void DealTaskData(TCSG_DATA_SHELL_BASE *pShBaseUp,TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn,TCSG_DATA_UNIT_ID DataUnit,TTime *pTime,TTime *pETime)
{
	TCSG2019 *p = (TCSG2019*)GethGy();
	TASK_PARA_TYPE TaskType;
	TTask_Para TaskPara;
	TCSG_DATA_UNIT_ID *pDataUnit = NULL;
	TCSG_DateTimeYMDHM_Positive *pDataTime = NULL;
	TCSG_DATA_SELF_DES *pSelfDes = NULL;
	TCSG_E3020001up *pE3020001 = NULL;
	uint32 DI[100];
	uint16 Pn[256];
	uint16 wPn;
	uint16 wDA;
	uint32 dwDI;
	uint32 dwLen;
	uint8 byTaskNo;
	uint8 byPnCnt;
	uint8 byDICnt;
	uint16 wMpNum;
	uint8 bRc;
	uint8 byI;
	uint8 byJ;
	uint16 wK;

	CHECKPTR0(p);
	TaskType = csgtask_getType(DataUnit.dwDI);
	byTaskNo = LLBYTE(DataUnit.dwDI);
	if(TaskInfoGet(DataUnit.dwDI,&TaskPara,TaskType,sizeof(TaskPara)))
	{
		if ((TaskType == COMMTASK) || (TaskType == MPTASK))
		{
			uint8 updateType = 0;
			if(TaskType == COMMTASK)
				updateType = TaskPara.CommTaskPara.byUpDataType;
			else
				updateType = TaskPara.MpTaskPara.byUpDataType;
			if ((updateType == 0) || (updateType == 2))
			{
				if (GetTaskDIPNByTaskID(DataUnit.dwDI,DI,ArraySize(DI),&byDICnt,Pn,ArraySize(Pn),&byPnCnt))
				{
					dwLen = 0;
					//判断台区识别任务特殊处理
					if(IsAreaTask(DI,byDICnt))
					{
						uint16 wResultNum=0;
						uint8 byFrameNum=0;

						for(byJ=0;byJ<byDICnt;byJ++)
						{
                            if(byJ)
							{//切换标识时开辟新帧
								StartNewFrame(pAfnBaseDwn,pShBaseUp);	//开辟新帧
								AddUnitID(pAfnBaseDwn,pShBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
								MoveNext(pShBaseUp,ATE_UNIT_ID,0);
							}
							switch(DI[byJ])
							{
							case 0xE1800034:
								{
									wResultNum = GetAreaResultNum_L();
									byFrameNum = (uint8)(wResultNum/100);
									if(wResultNum%100)
										byFrameNum += 1;
									break;
								}
							case 0xE1800035:
								{
									wResultNum = GetAreaResultNum_N();
									byFrameNum = (uint8)(wResultNum/60);
									if(wResultNum%60)
										byFrameNum += 1;
									break;
								}
							}
							//通过数量计算需要上报几帧
							if(byFrameNum == 0)
								byFrameNum = 1;//目的是无数据组帧时要有数据标识

							//按分帧数量组帧上报
							for(byI=0;byI<byFrameNum;byI++)
							{
								if(byI)
								{
									CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);		//处理当前帧
									MoveNext(pShBaseUp,ATE_DTIME,0);

									StartNewFrame(pAfnBaseDwn,pShBaseUp);										//开辟新帧
									AddUnitID(pAfnBaseDwn,pShBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
									MoveNext(pShBaseUp,ATE_UNIT_ID,0);										//处理新帧
								}
								pSelfDes = (TCSG_DATA_SELF_DES *)Data(pShBaseUp);							//自描述结构填充
								pShBaseUp->_pCursor = (void*)((size_t)pShBaseUp->_pCursor + sizeof(TCSG_DATA_SELF_DES));
								pSelfDes->byType = 0;
								pSelfDes->byPn = 1;															//Pn数量=1
								pSelfDes->byDI = 1;															//DI数量=1
								dwDI = DI[byJ];
								pDataUnit = (TCSG_DATA_UNIT_ID *)Data(pShBaseUp);
								MoveNext(pShBaseUp,ATE_UNIT_ID,0);										//信息点、数据标识填充
								pDataUnit->byDA1 = 0;
								pDataUnit->byDA2 = 0;
								pDataUnit->dwDI = dwDI;

								//填充台区识别结果数据
								mpReadAreaResult(dwDI,byI,pShBaseUp);
								MoveNext(pShBaseUp,AT_AFN_0D,dwDI);

								pDataTime = (TCSG_DateTimeYMDHM_Positive*)Data(pShBaseUp);					//填充数据时间
								CSG_DTToTimeYMDHM_Positive(pDataTime,pTime,TD21);
								MoveNext(pShBaseUp,ATE_DTYMDHM,0);
							}
							//上报结束再上报下一数据标识
							CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);					//填充任务时间
							MoveNext(pShBaseUp,ATE_DTIME,0);									//处理新帧
						}
					}
#ifdef FUNC_VPP
					else if(IsVppTask(DI,byDICnt))
					{//变长
						uint8 index;
						BOOL bFinish=FALSE;

						pSelfDes = (TCSG_DATA_SELF_DES *)Data(pShBaseUp);
						pShBaseUp->_pCursor = (void*)((size_t)pShBaseUp->_pCursor + sizeof(TCSG_DATA_SELF_DES));
						pSelfDes->byType = 0;
						pSelfDes->byPn = 0;																		//初始化Pn数量
						pSelfDes->byDI = 0;																		//初始化DI数量
						
						for (byI=0;byI<byPnCnt;byI++)
						{
							//通过任务号获取测量点个数
							wMpNum = GetVppNumOfTASK(byTaskNo,Pn[byI],p->pnArray);
							for (wK=0;wK<wMpNum;wK++)
							{
								bRc = TRUE;								
								wPn = p->pnArray[wK];
								for (index = 0;index<33;index++)
								{
									pSelfDes->byPn = 0;															//初始化Pn数量
									pSelfDes->byDI = 0;															//初始化DI数量
									for (byJ=0;byJ<byDICnt;byJ++)
									{
										uint8 unitSize,unitMax;
										uint32 dealID;
										TSize_dataset sds;
										DATA_SET_UNION uDataSet;
										TCSG_POINT afnPoint;
										uint16 infoLen,recordLen;
										uint8 *pBuf = NULL,*pOutBuf;

										bFinish=FALSE;
										dwDI = DI[byJ];
										pDataUnit = (TCSG_DATA_UNIT_ID *)Data(pShBaseUp);
										MoveNext(pShBaseUp,ATE_UNIT_ID,0);										//信息点、数据标识填充
										
										wDA = Pn2DA(wPn);
										pDataUnit->byDA1 = LLBYTE(wDA);
										pDataUnit->byDA2 = HIBYTE(wDA);
										pDataUnit->dwDI = dwDI;

										if((dwDI==0x022502FF)||(dwDI == 0x022503FF)||(dwDI == 0x022507FF))
										{
											if(dwDI == 0x022502FF)
												unitSize = 16;
											else if(dwDI == 0x022503FF)
												unitSize = (16+11);
											else if(dwDI == 0x022507FF)
											{
												unitSize = (16+32*3+11*3);
												unitMax = 10;
											}
											else
												break;

											//获取次数
											bRc = sys_afn0d_GetDataIdInfo(dwDI,&sds);
											afnPoint.pDI02250XFF = (TCSG_02250XFF *)Data(pShBaseUp);
											if(bRc)
											{
												dealID = dwDI&0xFFFFFF00;
												if(!cache_checkIn(wPn,0x0D,dealID,Time2Sec(pTime)))
												{//数据不在缓冲区内
													readRecord(wPn,Time2Sec(pTime),Time2Sec(pETime),0x0D,dealID,2,0);
												}
												pBuf = (uint8 *)cache_getTimeRecord(wPn,Time2Sec(pTime),dealID,&recordLen);
												if(pBuf)
												{
													csg_dbasebuf_2_structdata(sds.data_type,pBuf,recordLen,(HPARA)&uDataSet);
													infoLen = csg_structdata_2_gybuf(sds.data_type,0,0,(HPARA)&uDataSet,(uint8 *)&afnPoint.pDI02250XFF->total);

													pOutBuf = (uint8 *)(afnPoint.pDI02250XFF+1);
													dealID = (dwDI&0xFFFFFF00)+1+index;
													if(!cache_checkIn(wPn,0x0D,dealID,Time2Sec(pTime)))
													{//数据不在缓冲区内
														readRecord(wPn,Time2Sec(pTime),Time2Sec(pETime),0x0D,dealID,2,0);
													}
													pBuf = (uint8 *)cache_getTimeRecord(wPn,Time2Sec(pTime),dealID,&recordLen);
													if(pBuf)
													{
														csg_dbasebuf_2_structdata(sds.data_type,pBuf,recordLen,(HPARA)&uDataSet);
														infoLen = csg_structdata_2_gybuf(sds.data_type,0,0,(HPARA)&uDataSet,pOutBuf);	
														if(infoLen)
														{
															afnPoint.pDI02250XFF->now = Bin2Bcd((uint8)(infoLen/unitSize));
															SetAttachSize(afnPoint.pDI02250XFF->now*unitSize);
														}
														if(index == ((afnPoint.pDI02250XFF->total+unitMax-1)/unitMax - 1))
															bFinish = TRUE;
													}
													else
														bFinish = TRUE;
												}
												else
													bFinish = TRUE;
											}
											MoveNext(pShBaseUp,AT_AFN_0D,dwDI);
										}
										else
										{
											uint32 dataId;
											BOOL bRc = FALSE;

											if(index)
												continue;
												
											sys_GetBlockDataIdAndIndex(dwDI,&dataId);
											if(!cache_checkIn(wPn,0x0D,dataId,Time2Sec(pTime)) && !bRc)
											{//数据不在缓冲区内
												readRecord(wPn,Time2Sec(pTime),Time2Sec(pETime),0x0D,dataId,2,0);
											}							
											GetTaskReportData(byTaskNo,wPn,dwDI,pTime,pShBaseUp);
										}
										Trace("add data id %08X",dwDI);
										pDataTime = (TCSG_DateTimeYMDHM_Positive*)Data(pShBaseUp);					//填充数据时间
										CSG_DTToTimeYMDHM_Positive(pDataTime,pTime,TD21);
										MoveNext(pShBaseUp,ATE_DTYMDHM,0);
										pSelfDes->byDI++;
									}
									pSelfDes->byPn ++;																//当前测量点数据填充完毕

									CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);		//处理当前帧
									MoveNext(pShBaseUp,ATE_DTIME,0);

									if(bFinish)//最后一包
										break;
									else
									{			
										StartNewFrame(pAfnBaseDwn,pShBaseUp);										//开辟新帧
										AddUnitID(pAfnBaseDwn,pShBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
										MoveNext(pShBaseUp,ATE_UNIT_ID,0);											//处理新帧
											
										pSelfDes = (TCSG_DATA_SELF_DES *)Data(pShBaseUp);							//新帧自描述结构填充
										pShBaseUp->_pCursor = (void*)((size_t)pShBaseUp->_pCursor + sizeof(TCSG_DATA_SELF_DES));
										pSelfDes->byType = 0;
											
										pSelfDes->byPn = 0;															//初始化Pn数量
										pSelfDes->byDI = 0;															//初始化DI数量
									}
								}
							}
						}
						return;
					}
#endif
					else
					{
						for (byJ=0;byJ<byDICnt;byJ++)
						{
							dwLen += sizeof(TCSG_DATA_UNIT_ID);
							dwLen += GetAfn0DDISize(pShBaseUp,DI[byJ]);
							dwLen += sizeof(TCSG_DateTimeYMDHM_Positive);
						}
						dwLen += sizeof(TCSG_DateTimeYYMDHM);
						bRc = TRUE;
						if (CSGBufIsEnough(pShBaseUp,dwLen+sizeof(TCSG_DATA_UNIT_ID)))
							bRc = FALSE;
						if (bRc)
						{
							StartNewFrame(pAfnBaseDwn,pShBaseUp);												//开辟新帧
							AddUnitID(pAfnBaseDwn,pShBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
							MoveNext(pShBaseUp,ATE_UNIT_ID,0);												//处理新帧
						}

						pSelfDes = (TCSG_DATA_SELF_DES *)Data(pShBaseUp);
 						pShBaseUp->_pCursor = (void*)((size_t)pShBaseUp->_pCursor + sizeof(TCSG_DATA_SELF_DES));
						pSelfDes->byType = 0;
						pSelfDes->byPn = 0;																		//初始化Pn数量
						pSelfDes->byDI = 0;																		//初始化DI数量

						for (byI=0;byI<byPnCnt;byI++)
						{
							if(updateType == 2)
								wMpNum = GetMeterNumOfTask_ByType(Pn[byI],p->pnArray);
							else
								wMpNum = GetMeterNumOfTASK(Pn[byI],p->pnArray);
							for (wK=0;wK<wMpNum;wK++)
							{
								bRc = TRUE;
								if (CSGBufIsEnough(pShBaseUp,dwLen))
									bRc = FALSE;
								if (bRc)																		//缓冲区不足
								{
									CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);		//处理当前帧
									MoveNext(pShBaseUp,ATE_DTIME,0);

									StartNewFrame(pAfnBaseDwn,pShBaseUp);										//开辟新帧
									AddUnitID(pAfnBaseDwn,pShBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
									MoveNext(pShBaseUp,ATE_UNIT_ID,0);											//处理新帧

									pSelfDes = (TCSG_DATA_SELF_DES *)Data(pShBaseUp);							//新帧自描述结构填充
									pShBaseUp->_pCursor = (void*)((size_t)pShBaseUp->_pCursor + sizeof(TCSG_DATA_SELF_DES));
									pSelfDes->byType = 0;

									pSelfDes->byPn = 0;															//初始化Pn数量
									pSelfDes->byDI = 0;															//初始化DI数量
								}

								wPn = p->pnArray[wK];
								for (byJ=0;byJ<byDICnt;byJ++)
								{
									dwDI = DI[byJ];
									pDataUnit = (TCSG_DATA_UNIT_ID *)Data(pShBaseUp);
									MoveNext(pShBaseUp,ATE_UNIT_ID,0);										//信息点、数据标识填充

									wDA = Pn2DA(wPn);
									pDataUnit->byDA1 = LLBYTE(wDA);
									pDataUnit->byDA2 = HIBYTE(wDA);
									pDataUnit->dwDI = dwDI;

									{
										uint32 dataId;
										BOOL bRc = FALSE;
										
										sys_GetBlockDataIdAndIndex(dwDI,&dataId);
										if(dataId == 0xE100806C) //日冻结时间
											dataId = 0x05060001;
#ifdef FUNC_MINUTE_CJ
										bRc = IsMinuteDataInCache(wPn,Time2Min(pTime),dataId);
#endif
										if(!cache_checkIn(wPn,0x0D,dataId,Time2Sec(pTime)) && !bRc)
										{//数据不在缓冲区内
											readRecord(wPn,Time2Sec(pTime),Time2Sec(pETime),0x0D,dataId,2,0);
										}			
									}
									if (HaveRate(DI[byJ]))
									{//添加费率个数
										*(uint8*)Data(pShBaseUp) = 0x04;
										MoveNext( pShBaseUp, ATE_RATECNT, 0 );
									}

									GetTaskReportData(byTaskNo,wPn,dwDI,pTime,pShBaseUp);										//填充任务数据

									pDataTime = (TCSG_DateTimeYMDHM_Positive*)Data(pShBaseUp);					//填充数据时间
									CSG_DTToTimeYMDHM_Positive(pDataTime,pTime,TD21);
									MoveNext(pShBaseUp,ATE_DTYMDHM,0);
								}
								pSelfDes->byPn ++;																//当前测量点数据填充完毕
								pSelfDes->byDI = byDICnt;
							}
						}
						CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);					//填充任务时间
						MoveNext(pShBaseUp,ATE_DTIME,0);
					}
				}
			}
			else
			{
				if (GetTaskDIPNByTaskID(DataUnit.dwDI,DI,ArraySize(DI),&byDICnt,Pn,ArraySize(Pn),&byPnCnt))
				{
					SetTaskDataHead(pShBaseUp);
					for (byI=0;byI<byPnCnt;byI++)
					{
						if(updateType == 2)
							wMpNum = GetMeterNumOfTask_ByType(Pn[byI],p->pnArray);
						else
							wMpNum = GetMeterNumOfTASK(Pn[byI],p->pnArray);
						for (wK=0;wK<wMpNum;wK++)
						{
							wPn = p->pnArray[wK];
							SetDataUnitID((TCSG_DATA_UNIT_ID*)(Data(pShBaseUp)),UNLIGAL_DI,wPn);
							MoveNext(pShBaseUp,ATE_DA,0);
							for (byJ=0;byJ<byDICnt;byJ++)
							{
								dwDI = DI[byJ];
								dwLen = (uint32)(GetAfn0DDISize(pShBaseUp,dwDI)+sizeof(TCSG_DateTimeYYMDHM));//计算当前数据标识长度
								if (FALSE == CSGBufIsEnough(pShBaseUp,dwLen))								//缓冲区不足
								{
									CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);	//填充当前帧任务时间
									MoveNext(pShBaseUp,ATE_DTIME,0);

									StartNewFrame(pAfnBaseDwn,pShBaseUp);									//起新帧
									AddUnitID(pAfnBaseDwn,pShBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
									MoveNext(pShBaseUp,ATE_UNIT_ID,0);

									SetTaskDataHead(pShBaseUp);
									SetDataUnitID((TCSG_DATA_UNIT_ID*)(Data(pShBaseUp)),UNLIGAL_DI,wPn);	//填充信息点
									MoveNext(pShBaseUp,ATE_DA,0);
								}
								{
									uint32 dataId;

									sys_GetBlockDataIdAndIndex(dwDI,&dataId);
									if(!cache_checkIn(wPn,0x0D,dataId,Time2Sec(pTime)))
									{//数据不在缓冲区内
										readRecord(wPn,Time2Sec(pTime),Time2Sec(pETime),0x0D,dataId,2,0);
									}
								}
								GetTaskReportData(byTaskNo,wPn,dwDI,pTime,pShBaseUp);										//填充任务数据
							}
						}
					}
					CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);					//填充结束帧任务时间
					MoveNext(pShBaseUp,ATE_DTIME,0);
				}
			}
		}
		else
		{
			pE3020001 = (TCSG_E3020001up *)Data(pShBaseUp);
			pE3020001->byRelayType = TaskPara.RealyTaskPara.byRelayType;
			if (FALSE == taskCSGReadFwd(pTime,byTaskNo,&pE3020001->byContent,&pE3020001->byRMessageLen))
			{
				pE3020001->byRMessageLen = 0x00;
			}
			else
			{
				MoveNext(pShBaseUp,AT_AFN_10,0xE3020001); 
				//增加时间戳
				CSG_DTToTimeYYMDHm((TCSG_DateTimeYYMDHM*)Data(pShBaseUp),pTime,TD21);
				MoveNext(pShBaseUp,ATE_DTIME,0);
			}
		}
	}
}
//#endif
