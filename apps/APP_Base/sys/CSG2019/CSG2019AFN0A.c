///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019AFN0A.c
//	文件功能 : 读参数
//	作    者 : WANG.KC && YBJ
//	创建时间 : 2024.8.12
//	项目名称 :
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
#include "gy.h"
#include "Smapmanager.h"
#include "Sdistributor.h"
#include "csgFunc.h"
#include "module.h"
extern uint16 sys_GetDataIdIndex(uint32 dataid);
extern BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 byDINum,uint8 *pOutBuf,uint8 *status);

void MoveNextAfn0A( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	MoveNextAfn04(pShBase,dwDI);
}

uint32 GetAfn0ADISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	return GetAfn04DISize(pShBase,dwDI);
}

void DealAfn0A(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG_DATA_SHELL_BASE shBaseUp;
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TCSG2019 *p = (TCSG2019*)GethGy();
uint16 wMPCnt,wPn;
TCSG_DATA_UNIT_ID DUId;
TCSG_POINT		  afnPoint;								//各类型指针
FLAG_ARRAY_UNION  uArray;								//对于规约类型转换成数据库类型来存储
BOOL bRc = TRUE;
uint8 *pBuf;

	CHECKPTR0( pAfnBaseDwn );
	CHECKPTR0( p );
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_0A ))
	{
		return;
	}
	//组上行帧
	if ( WR_OK == SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_0A, pAfnBaseDwn ) )
	{
		do
		{
			DUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
			if( (sys_GetDataIdIndex(DUId.dwDI) != 0xFFFF)
				&& (0 != (wMPCnt = (uint16) GetCurpns(&shBaseDwn,p->pnArray))))
			{
				if(!MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 ))
				{
					goto ENDWHILE;
				}
				for(wPn = 0 ; wPn < wMPCnt; wPn++)
				{
					bRc = TRUE;
					AddUnitID( pAfnBaseDwn, &shBaseUp,DUId.dwDI, p->pnArray[wPn],  GetAfn0ADISize(NULL,DUId.dwDI)); //GetAfn0ADISize(&shBaseUp,DUId.dwDI)
					MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );
					switch(DUId.dwDI)
					{
					case 0xE0001003:
						{
							uint8 *pBuf = (uint8 *)Data(&shBaseUp);
							//心跳是否有时间戳
							if(!sys_tickTime(pBuf))
								pBuf[0]=0;
						}
						break;
					case 0xE0000130: //时间参数
						{
							TTime tTime;
							DATA_PTR_TRANS(E0000130,shBaseUp);
							if(GetTime(&tTime))
								CSG_DTToTimeSmHDMY(afnPoint.pDIE0000130,&tTime,TD21);
						}
						break;
					case 0xE0000B00: //规约版本号（只读）
						uArray.wArry[0]	= 0x0120;
						memcpy(Data(&shBaseUp),&uArray.wArry[0],2);
						break;
					case 0xE0000B01: //终端软件版本号（只读）
						{
							TTime tTime;

							DATA_PTR_TRANS(E0000B01,shBaseUp);
#if(APP_SEL == APP_JZQ)
							afnPoint.pDIE0000B01->byTT = 0x06;
#elif(APP_SEL == APP_FK)
							afnPoint.pDIE0000B01->byTT = 0x05;
#elif(APP_SEL == APP_STTU)
							afnPoint.pDIE0000B01->byTT = 0x07;
#endif
#if(MUSER == MAR_HAI_NAN)
							afnPoint.pDIE0000B01->byTT = 0x05;
#endif
							afnPoint.pDIE0000B01->wCCCC = FACTORY_CODE;
							get_terminalVer(NULL,&tTime);
							afnPoint.pDIE0000B01->byYYMMDD[0] = Bin2Bcd(tTime.Day);
							afnPoint.pDIE0000B01->byYYMMDD[1] = Bin2Bcd(tTime.Mon);
							afnPoint.pDIE0000B01->byYYMMDD[2] = Bin2Bcd((uint8)(tTime.wYear-2000));
						}					
						break;
					case 0xE0000B02: //终端硬件版本号（只读）
#if(1)
						if(GetJCType() == 0x55)
						{
							uArray.wArry[0]	= 0x4000;
						}
						else
						{
							if(GetJCType() == 0x33)
							{
								uArray.wArry[0]	= 0x4300;
							}
							else
							{
								TVars *pVar = &gVars;

								if(pVar->ACSCfg.wStdVolt == 2200)
									uArray.wArry[0]		= 0x4422;
								else
									uArray.wArry[0]		= 0x4457;
							}
						}
#else
						uArray.wArry[0]		= 0x100;
#endif
						memcpy(Data(&shBaseUp),&uArray.wArry[0],2);
						break;
					case 0xE0000B03: //终端资产编号（只读）
						{
							TOTPCfg *pCfg=pGetOTPCfg();
							DATA_PTR_TRANS(E0000B03,shBaseUp);
							memcpy(afnPoint.pDIE0000B03->assetnumer,pCfg->sys_assetnumer,24);
						}
						break;
					case 0xE0000B04: //终端厂家信息（只读）
						{
							TTime tTime;

							DATA_PTR_TRANS(E0000B04,shBaseUp);
							memcpy(afnPoint.pDIE0000B04->szFactory,TERMINAL_CODE,4);
							if(!getProductDate(&tTime))
							{
								tTime.wYear = 2025;
								tTime.Mon = 01;
								tTime.Day = 01;
							}
							afnPoint.pDIE0000B04->byYYMMDD[0] = Bin2Bcd(tTime.Day);
							afnPoint.pDIE0000B04->byYYMMDD[1] = Bin2Bcd(tTime.Mon);
							afnPoint.pDIE0000B04->byYYMMDD[2] = Bin2Bcd((uint8)(tTime.wYear-2000));
						}
						break;
					case 0xE0000B05: //远程模块信息（只读）
						{
							uint8 buf[6];

							if(module_getStatus(4))
							{
								DATA_PTR_TRANS(E0000B05,shBaseUp);
								memset(afnPoint.pDIE0000B05,0,sizeof(TCSG_E0000B05));

								module_getIndexInfo(4,0,afnPoint.pDIE0000B05->szFactory,sizeof(afnPoint.pDIE0000B05->szFactory));
								module_getIndexInfo(4,3,afnPoint.pDIE0000B05->szModle,sizeof(afnPoint.pDIE0000B05->szModle));
								module_getIndexInfo(4,1,buf,6);
								arrayToStr(buf,sizeof(afnPoint.pDIE0000B05->szSoftVer)/2,afnPoint.pDIE0000B05->szSoftVer,sizeof(afnPoint.pDIE0000B05->szSoftVer));
								module_getIndexInfo(4,2,buf,6);
								arrayToStr(buf,sizeof(afnPoint.pDIE0000B05->szSoftDate)/2,afnPoint.pDIE0000B05->szSoftDate,sizeof(afnPoint.pDIE0000B05->szSoftDate));
							}
						}
						break;
					case 0xE0000B06://本地模块版本信息
						{
							uint8 index = module_getFunIndex(MODULE_TYPE_LOCAL,1);
							uint8 buf[6];

							if(index!=0xFF)
							{
								DATA_PTR_TRANS(E0000B06,shBaseUp);
								module_getIndexInfo(index,4,afnPoint.pDIE0000B06->sChipCOde,sizeof(afnPoint.pDIE0000B06->sChipCOde));
								module_getIndexInfo(index,0,afnPoint.pDIE0000B06->sIncCode,sizeof(afnPoint.pDIE0000B06->sIncCode));
								module_getIndexInfo(index,2,buf,sizeof(buf));
								afnPoint.pDIE0000B06->byYear = buf[0];
								afnPoint.pDIE0000B06->byMon = buf[1];
								afnPoint.pDIE0000B06->byDate = buf[2];
								module_getIndexInfo(index,1,buf,sizeof(buf));
								afnPoint.pDIE0000B06->wVersion = MW(buf[0],buf[1]);
							}
						}
						break;
					case 0xE0000B07: //是否具备安全模块（只读）
						pBuf = (uint8*)Data(&shBaseUp);
						pBuf[0] = 1;
						break;
					case 0xE0000B08: //功能模块信息（只读）
						{
							uint8 i;
							uint8 buf[6];

							DATA_PTR_TRANS(E0000B08,shBaseUp);
							for (i=0;i<ArraySize(afnPoint.pDIE0000B08->fun_module);i++)
							{
								if(module_getStatus(i))
								{
									memset(&afnPoint.pDIE0000B08->fun_module[i],0,sizeof(afnPoint.pDIE0000B08->fun_module[i]));
									module_getIndexInfo(i,0,afnPoint.pDIE0000B08->fun_module[i].szFac,sizeof(afnPoint.pDIE0000B08->fun_module[i].szFac));
									module_getIndexInfo(i,5,afnPoint.pDIE0000B08->fun_module[i].szAssetNum,sizeof(afnPoint.pDIE0000B08->fun_module[i].szAssetNum));
									module_getIndexInfo(i,3,afnPoint.pDIE0000B08->fun_module[i].szModuleType,sizeof(afnPoint.pDIE0000B08->fun_module[i].szModuleType));

									module_getIndexInfo(i,1,buf,6);
									arrayToStr(buf,sizeof(afnPoint.pDIE0000B08->fun_module[i].szSoftVer)/2,afnPoint.pDIE0000B08->fun_module[i].szSoftVer,sizeof(afnPoint.pDIE0000B08->fun_module[i].szSoftVer));
									module_getIndexInfo(i,2,buf,6);
									arrayToStr(buf,sizeof(afnPoint.pDIE0000B08->fun_module[i].szSoftVerTime)/2,afnPoint.pDIE0000B08->fun_module[i].szSoftVerTime,sizeof(afnPoint.pDIE0000B08->fun_module[i].szSoftVerTime));
								}
							}
						}
						break;
 					case 0xE0000B09: //终端以太网MAC地址（只读）
						DATA_PTR_TRANS(E0000B09,shBaseUp);
						{
							uint8 buf[13];
							sysCSGGetMac(buf,sizeof(buf));

							afnPoint.pDIE0000B09->netNum = buf[0];
							memcpy(afnPoint.pDIE0000B09->net_mac1,&buf[1],6);
							memcpy(afnPoint.pDIE0000B09->net_mac2,&buf[7],6);
						}
 						break;
					case 0xE0000B10: //远程模块IMEI ICCID（只读）
						{
							DATA_PTR_TRANS(E0000B10,shBaseUp);
							memset(afnPoint.pDIE0000B10,0,sizeof(TCSG_E0000B10));

							link_getData(MDW2(PORT_SERIAL,MW(0,12)),6,afnPoint.pDIE0000B10->szIccid,sizeof(afnPoint.pDIE0000B10->szIccid));
							link_getData(MDW2(PORT_SERIAL,MW(0,12)),7,afnPoint.pDIE0000B10->szImei,sizeof(afnPoint.pDIE0000B10->szImei));
						}
						break;
					case 0xE0000B11: //本地模块出厂MAC（只读）

						break;
					case 0xE0000B12: //终端坐标信息（只读）

						break;
					case 0xE0000B13: //终端型号（只读）
						DATA_PTR_TRANS(E0000B13,shBaseUp);
						memset(afnPoint.pDIE0000B13,0,sizeof(TCSG_E0000B13));
						snprintf((char*)afnPoint.pDIE0000B13->szTermModule,sizeof(afnPoint.pDIE0000B13->szTermModule),TERMINAL_NAME);
						break;
					case 0xE0000221: //有效的抄表参数配置表总数（只读）
						pBuf = (uint8*)Data(&shBaseUp);
						pBuf[0] = Bin2Bcd(sys_GetValidCfgChannel(NULL));
						break;
					case 0xE0000300: //有效的普通任务总数（只读）
						pBuf = (uint8*)Data(&shBaseUp);
						pBuf[0] = sys_GetValidTaskNum(1,NULL);
						break;
					case 0xE0000400: //有效的中继任务总数（只读）
						pBuf = (uint8*)Data(&shBaseUp);
						pBuf[0] = sys_GetValidTaskNum(2,NULL);
						break;
					case 0xE0000C50: //保电状态
						pBuf = (uint8*)Data(&shBaseUp);
						if(check_bdSta())
							pBuf[0] = 1;
						else
							pBuf[0] = 0;
						break;
					case 0xE0001500: //有效的表端任务总数（只读）
						pBuf = (uint8*)Data(&shBaseUp);
						pBuf[0] = sys_GetValidTaskNum(3,NULL);
						break;
					case 0xE0001600: //有效数据推送任务总数（只读）
						pBuf = (uint8*)Data(&shBaseUp);
						pBuf[0] = sys_GetValidTaskNum(4,NULL);
						break;
					case 0xE0800401: //模块资产编号（只读）
					case 0xE0800402: //厂商代码
					case 0xE0800403: //软件版本信息
					case 0xE0800404: //Bootloader版本号
					case 0xE0800405: //芯片厂商代码
					case 0xE0800406: //固件发布日期
					case 0xE0800407: //模块出厂MAC地址
					case 0xE0800408: //硬件版本信息（模块）
					case 0xE0800409: //硬件发布日期（模块）
					case 0xE080040A: //软件版本号（芯片）
					case 0xE080040B: //软件发布日期（芯片）
					case 0xE080040C: //硬件版本号（芯片）
					case 0xE080040D: //硬件发布日期（芯片）
					case 0xE080040E: //应用程序版本号
					case 0xE080040F: //以上数据集合V1.1只读）
					case 0xE08004FF: //以上数据集合V2.1（只读）
						mpCSGReadMoudleAsset(p->pnArray[wPn],LLBYTE(DUId.dwDI),(uint8*)Data(&shBaseUp));
						break;

					case 0xE1800018://本地模块信息
						afnPoint.pDIE1800018 = (TCSG_E1800018*)Data(&shBaseUp);
						{
							uint8 index = module_getFunIndex(MODULE_TYPE_LOCAL,1);

							if(index!=0xFF)
							{
								uint8 ver[3]={0};

								DATA_PTR_TRANS(E1800018,shBaseUp);

								module_getIndexInfo(index,4,afnPoint.pDIE1800018->sChipCOde,2);
								module_getIndexInfo(index,0,afnPoint.pDIE1800018->sIncCode,2);
								module_getIndexInfo(index,2,ver,3);
								afnPoint.pDIE1800018->byYear = ver[0];
								afnPoint.pDIE1800018->byMon  = ver[1];
								afnPoint.pDIE1800018->byDate = ver[2];
								module_getIndexInfo(index,1,ver,2);
								afnPoint.pDIE1800018->wVersion = (uint16)MW(ver[0],ver[1]);
							}

						}
						break;
					case 0xEFFFFFFA:
						{//设备生产日期
							TTime tTime;
							DATA_PTR_TRANS(EFFFFFFA,shBaseUp);
							if(getProductDate(&tTime))
								CSG_DTToTimeSmHDMY((TCSG_DateTimeSmHDMY *)afnPoint.pDIEFFFFFFA,&tTime,TD21);
						}
						break;
					case 0xEFFFFF10: //各类任务有效性标识 WSD扩展（只读）
                        DATA_PTR_TRANS(EFFFFF10,shBaseUp);
						memset(afnPoint.pDIEFFFFF10,0,sizeof(TCSG_EFFFFF10));
						afnPoint.pDIEFFFFF10->comm_task_num = sys_GetValidTaskNum(1,afnPoint.pDIEFFFFF10->comm_task_flag);
						afnPoint.pDIEFFFFF10->tran_task_num = sys_GetValidTaskNum(2,afnPoint.pDIEFFFFF10->tran_task_flag);
						//afnPoint.pDIEFFFFF10->metr_task_num = sys_GetValidTaskNum(3,afnPoint.pDIEFFFFF10->metr_task_flag);
						//afnPoint.pDIEFFFFF10->push_task_num = sys_GetValidTaskNum(4,afnPoint.pDIEFFFFF10->push_task_flag);
						break;
					case 0xEFFFFF11: //通道有效性标识 WSD扩展（只读）
                        DATA_PTR_TRANS(EFFFFF11,shBaseUp);
						memset(afnPoint.pDIEFFFFF11,0,sizeof(TCSG_EFFFFF11));
						afnPoint.pDIEFFFFF11->chl_valid_num = sys_GetValidCfgChannel(afnPoint.pDIEFFFFF11->chl_valid_flag);
						break;
					case 0xE0800040: //测量点状态字
						DATA_PTR_TRANS(E0800040,shBaseUp);
						{
							uint32 dwDI = 0x061006FF;
							memset(afnPoint.pDIE0800040,0,sizeof(TCSG_E0800040));
							bRc = bDirectGetData(p->pnArray[wPn],&dwDI,1,NULL,NULL);
							if (bRc)
								afnPoint.pDIE0800040->status |= BIT15;
							bRc = TRUE;
						}
						break;
					default:
						{
							uint32 dataId;
#ifdef	PV_CTRL
							uint8 byRxBuf[256];	
							memset(&byRxBuf,0xFF,sizeof(byRxBuf));
							if(HIWORD(DUId.dwDI) == 0x04E6)
							{//云南光伏参数
								memset(&byRxBuf,0xFF,sizeof(byRxBuf));
								if (bDirectGetData(p->pnArray[wPn],&(DUId.dwDI),1,byRxBuf,NULL))
								{
									memcpy(Data(&shBaseUp),byRxBuf,GetAfn0ADISize(NULL,DUId.dwDI));
									bRc = TRUE;
								}
								else
								{
									bRc = FALSE;
								}
								break;							
							}
#endif
							if(DUId.dwDI == 0xE0003002)
								dataId = 0xE0000040;
							else
								dataId = DUId.dwDI;
							if(((dataId >= 0xE0000C20)&&(dataId <= 0xE0000C2E))
								||(dataId == 0xE0000C2F))
							{
								sysYkAttr((uint8)(LLBYTE(dataId)&0x0F),(uint8*)Data(&shBaseUp));
								bRc = TRUE;
							}
							else if(CSG_PARAM_SUCCESS == sys_CSGxxParaRead(p->pnArray[wPn],dataId,(uint8*)Data(&shBaseUp),MAX_TXDFM_SIZE-useSize(&shBaseUp)))
								bRc = TRUE;
							else
								bRc = FALSE;
							break;
						}
					}
					if(bRc)
					{
						MoveNext( &shBaseUp, AT_AFN_0A, DUId.dwDI );
					}
					else
					{
						goto ERROR_PROC;
					}
				}//for(wPn);
			}
			else
			{//如果数据标识不存在
				if (MoveNext(&shBaseDwn, ATE_UNIT_ID, 0))
					continue;
				else
					goto ERROR_PROC;
			}
		} while (HaveData(&shBaseDwn));
		//加尾即可
ENDWHILE:
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
		AddTp(pAfnBaseDwn, &shBaseUp);
#endif
		AddTail( pAfnBaseDwn, &shBaseUp ,TRUE);
		return;
ERROR_PROC:
		AllDeny(&shBaseUp);
	}//if(SmockWriteAFNup)
}
//#endif

