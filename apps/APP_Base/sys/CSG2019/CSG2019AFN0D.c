///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019AFN0D.c
//	文件功能 : 读取历史数据
//	作    者 : WANG.KC && YBJ
//	创建时间 : 2024.10.1
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
extern BOOL mpReadCurvData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwID,HPARA hData);
extern BOOL ReadHAPPCurvData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwNo,uint32 *pdwData);

extern BOOL mpReadDData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dataid,uint32 *pData);
extern BOOL mpReadMetDiffInfo(uint16 wMPNo,uint32 *dwValue);
extern uint32 GetAfn0ADISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
extern BOOL sys_afn0c_GetDataIdInfo(uint32 dataid,TSize_dataset *pDataSet);
extern uint16 sys_afn0c_GetDataIdSize(uint32 dataid);
extern uint16 sys_afn04_GetDataIdSize(uint32 dataid);
extern BOOL GetSysSignal(uint8 *pData);
extern BOOL bGetMPAreaSta(uint16 wNo,uint8 *pData);
extern BOOL bGetMPAreaBelone(uint16 wNo,uint8 *pData);
extern void saveCurveStatus(uint16 taskno,uint16 mpno,uint32 dataId,uint32 savetime,BOOL bResult);

const TSize_dataset  csg_afnd_size_dataset[]={
    //C.3、测量点历史日数据
	{0x05060000,0x0506003F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050600FF,0x050600FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结组合有功电能数据块
	{0x05060100,0x0506013F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050601FF,0x050601FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结正向有功电能数据块
	{0x05060200,0x0506023F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050602FF,0x050602FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结反向有功电能数据块
	{0x05060300,0x0506033F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050603FF,0x050603FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结组合无功1电能数据块
	{0x05060400,0x0506043F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050604FF,0x050604FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结组合无功2电能数据块
	{0x05060500,0x0506053F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050605FF,0x050605FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结第一象限无功电能数据块
	{0x05060600,0x0506063F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050606FF,0x050606FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结第二象限无功电能数据块
	{0x05060700,0x0506073F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050607FF,0x050607FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结第三象限无功电能数据块
	{0x05060800,0x0506083F,1,'D',MTP_DCI,sizeof(TCSG_NORMALCI)},
	{0x050608FF,0x050608FF,0,'D',MTP_DCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //日冻结第四象限无功电能数据块
	{0x05060900,0x0506093F,1,'D',MTP_XL ,sizeof(TCSG_05060900)},
	{0x050609FF,0x050609FF,0,'D',MTP_XL ,sizeof(TCSG_05060900) * OOP_FULL_RATES},    //日冻结正向有功最大需量及发生时间数据块
	{0x05060A00,0x05060A3F,1,'D',MTP_XL ,sizeof(TCSG_05060900)},
	{0x05060AFF,0x05060AFF,0,'D',MTP_XL ,sizeof(TCSG_05060900) * OOP_FULL_RATES},    //日冻结反向有功最大需量及发生时间数据块
	{0x05060B00,0x05060B3F,1,'D',MTP_XL ,sizeof(TCSG_05060900)},
	{0x05060BFF,0x05060BFF,0,'D',MTP_XL ,sizeof(TCSG_05060900) * OOP_FULL_RATES},    //日冻结组合无功1最大需量及发生时间数据块
	{0x05060C00,0x05060C3F,1,'D',MTP_XL ,sizeof(TCSG_05060900)},
	{0x05060CFF,0x05060CFF,0,'D',MTP_XL ,sizeof(TCSG_05060900) * OOP_FULL_RATES},    //日冻结组合无功2最大需量及发生时间数据块
	{0x01810001,0x01813F01,1,'D',MTP_XL,sizeof(TCSG_01810000)},
	{0x0181FF01,0x0181FF01,0,'D',MTP_XL,sizeof(TCSG_01810000) * OOP_FULL_RATES},     //日冻结正向有功最大需量及发生时间数据块
	{0x01820001,0x01823F01,1,'D',MTP_XL,sizeof(TCSG_01810000)},
	{0x0182FF01,0x0182FF01,0,'D',MTP_XL,sizeof(TCSG_01810000) * OOP_FULL_RATES},     //日冻结反向有功最大需量及发生时间数据块
	{0x040015FF,0x040015FF,0,'D',MTP_NUL,sizeof(uint8) * 12},                        //主动上报状态字
	{0xE1008010,0xE1008013,0,'D',MTP_VHG,sizeof(TCSG_E1008010)},                     //日 电压合格率统计数据
	{0xE1008014,0xE1008014,0,'D',MTP_FREQ_STAT,sizeof(TCSG_E1008014)},               //日 频率合格率统计数据
	{0xE1008015,0xE1008017,0,'D',MTP_MM_CUR,sizeof(TCSG_E1008015)},                  //日 电流极值统计数据
	{0xE1008018,0xE1008018,0,'D',MTP_MM_PWR,sizeof(TCSG_E1008018)},                  //日 有功功率极值统计数据
	{0xE1008019,0xE1008019,0,'D',MTP_MM_PWR,sizeof(TCSG_E1008018)},                  //日 无功功率极值统计数据
	{0xE100801A,0xE100801A,0,'D',MTP_MM_PF,sizeof(TCSG_E100801A)},                   //日 功率因数极值统计数据
	{0xE100801B,0xE100801B,0,'D',MTP_DSTA,sizeof(TCSG_E100801B)},                    //日 正序电流极值统计数据
	{0xE100801C,0xE100801C,0,'D',MTP_DSTA,sizeof(TCSG_E100801B)},                    //日 负序电流极值统计数据
	{0xE100801D,0xE100801D,0,'D',MTP_MM_CUR,sizeof(TCSG_E100801B)},                  //日 零序电流极值统计数据
	{0xE1008020,0xE1008020,0,'D',MTP_DUB_CUR,sizeof(TCSG_E1008020)},                 //日 电流不平衡度越限统计数据
	{0xE1008021,0xE1008021,0,'D',MTP_DUB_VOL,sizeof(TCSG_E1008021)},                 //日 电压不平衡度合格率统计数据
	{0xE1008022,0xE1008024,0,'D',MTP_FLICK_STAT,sizeof(TCSG_E1008021)},              //日 电压闪变合格率统计数据
	{0xE1008025,0xE1008027,0,'D',MTP_ABER_STAT_EX,sizeof(TCSG_E1008025)},            //日 电压总畸变合格率统计数据
	{0xE1008028,0xE100802A,0,'D',MTP_FLUC_STAT,sizeof(TCSG_E1008028)},               //日 电压波动数据
	{0xE1008030,0xE1008030,0,'D',MTP_GY,sizeof(T3Bytes)},                            //日 停电总次数
	{0xE1008031,0xE1008031,0,'D',MTP_GY,sizeof(T3Bytes)},                            //日 停电总时间
	{0xE1008032,0xE1008032,0,'D',MTP_NUL,sizeof(T3Bytes)},                           //日 线损率
	{0xE1008033,0xE1008033,0,'D',MTP_NUL,sizeof(T3Bytes) * 3},                       //日 ABC相线损率
	{0xE1008034,0xE1008034,0,'D',MTP_NUL,sizeof(T3Bytes)},                           //分支日线损率
	{0xE1008040,0xE1008040,0,'D',MTP_DX_STAT,sizeof(TCSG_E1008040)},                 //日 断相数据
	{0xE1008041,0xE1008041,0,'D',MTP_SYL_STAT,sizeof(TCSG_E1008041)},                //日 失压数据
	{0xE1008042,0xE1008042,0,'D',MTP_SYL_STAT,sizeof(TCSG_E1008042)},                //日 失流数据
	{0xE1008043,0xE1008046,0,'D',MTP_PF_ZONE,sizeof(TCSG_E1008043)},                 //日 功率因数区段统计数据
	{0xE1008047,0xE1008047,0,'D',MTP_NUL,sizeof(TCSG_E1008047)},                     //台区日负载率区段统计数据
	{0xE1008048,0xE1008048,0,'D',MTP_NUL,sizeof(TCSG_E1008048)},                     //日电流负载率
	{0xE1008049,0xE1008049,0,'D',MTP_DUB_CUR_EX,sizeof(TCSG_E1008049)},				 //日电流不平衡越限统计数据(扩展)
	{0xE1008050,0xE1008053,0,'D',MTP_NUL,sizeof(TCSG_E1008050)},                     //日负载功率统计
	{0xE1008054,0xE1008054,0,'D',MTP_NUL,sizeof(TCSG_E1008054)},                     //电压超限日统计数据
	{0x05E00001,0x05E00001,0,'D',MTP_NUL,sizeof(TCSG_05E00001)},                     //用户负荷识别数据
	{0xE1008056,0xE1008059,0,'D',MTP_MM_CUR_EX,sizeof(TCSG_E1008056)},               //日电流极值统计(扩展)
	{0xE1008060,0xE1008063,0,'D',MTP_VHG,sizeof(TCSG_E1008060)},                     //日 电压合格率统计数据
	{0xE1008064,0xE1008067,0,'D',MTP_ABER_STAT,sizeof(TCSG_E1008064)},               //谐波畸变率统计值
	{0xE1008068,0xE1008068,0,'D',MTP_NUL,sizeof(TCSG_E1008068)},                     //日 功率误差统计数据
	{0xE1008069,0xE1008069,0,'D',MTP_NUL,sizeof(TCSG_E1008069)},                     //日 电表运行信息数据
	{0xE100806A,0xE100806A,0,'D',MTP_NUL,sizeof(TCSG_E100806A)},                     //日 控制统计数据
	{0xE100806B,0xE100806B,0,'D',MTP_NUL,sizeof(TCSG_E100806B)},                     //日抄表成功数-失败数
    {0xE100806C,0xE100806C,0,'D',MTP_DTM,sizeof(TCSG_E100806C)},                     //日冻结时间

	{0xE1008072,0xE1008072,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008072)},			 //日 A 相电压暂升事件统计数据
	{0xE1008073,0xE1008073,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008073)},			 //日 B 相电压暂升事件统计数据
	{0xE1008074,0xE1008074,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008074)},			 //日 C 相电压暂升事件统计数据
	{0xE1008075,0xE1008075,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008075)},            //日 A 相电压暂降事件统计数据
	{0xE1008076,0xE1008076,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008076)},            //日 B 相电压暂降事件统计数据
	{0xE1008077,0xE1008077,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008077)},            //日 C 相电压暂降事件统计数据
	{0xE1008078,0xE1008078,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008078)},            //日 A 相电压短时中断事件统计数据
	{0xE1008079,0xE1008079,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E1008079)},            //日 B 相电压短时中断事件统计数据
	{0xE100807A,0xE100807A,0,'D',MTP_QUALITY_STAT,sizeof(TCSG_E100807A)},            //日 C 相电压短时中断事件统计数据

	{0xE1008080,0xE1008080,0,'D',MTP_EC_DD,sizeof(TCSG_E1008080)},					 //日冻结电碳计量统计数据
	{0x05E10401,0x05E10401,0,'D',MTP_EC_DD,sizeof(TCSG_05E10401)},					 //日冻结电碳计量统计数据-广东

	{0xE1008100,0xE1008100,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008102,0xE1008115,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10081FF,0xE10081FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 A相电压谐波含量最大值数据块
	{0xE1008200,0xE1008200,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008202,0xE1008215,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10082FF,0xE10082FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 B相电压谐波含量最大值数据块
	{0xE1008300,0xE1008300,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008302,0xE1008315,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10083FF,0xE10083FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 C相电压谐波含量最大值数据块
	{0xE1008400,0xE1008400,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008402,0xE1008415,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10084FF,0xE10084FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 A相电流谐波含量最大值数据块
	{0xE1008500,0xE1008500,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008502,0xE1008515,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10085FF,0xE10085FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 B相电流谐波含量最大值数据块
	{0xE1008600,0xE1008600,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008602,0xE1008615,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10086FF,0xE10086FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 C相电流谐波含量最大值数据块
	{0xE1008700,0xE1008700,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008702,0xE1008715,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10087FF,0xE10087FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 A相电压谐波含量最小值数据块
	{0xE1008800,0xE1008800,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008802,0xE1008815,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10088FF,0xE10088FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 B相电压谐波含量最小值数据块
	{0xE1008900,0xE1008900,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008902,0xE1008915,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10089FF,0xE10089FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 C相电压谐波含量最小值数据块
	{0xE1008A00,0xE1008A00,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008A02,0xE1008A15,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008AFF,0xE1008AFF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 A相电流谐波含量最小值数据块
	{0xE1008B00,0xE1008B00,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008B02,0xE1008B15,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008BFF,0xE1008BFF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 B相电流谐波含量最小值数据块
	{0xE1008C00,0xE1008C00,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008C02,0xE1008C15,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1008CFF,0xE1008CFF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 C相电流谐波含量最小值数据块
	{0xE1009000,0xE1009000,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009002,0xE1009015,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10090FF,0xE10090FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 A相电压谐波含量平均值数据块
	{0xE1009100,0xE1009100,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009102,0xE1009115,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10091FF,0xE10091FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 B相电压谐波含量平均值数据块
	{0xE1009200,0xE1009200,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009202,0xE1009215,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10092FF,0xE10092FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                       //日 C相电压谐波含量平均值数据块
	{0xE1009300,0xE1009300,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009302,0xE1009315,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10093FF,0xE10093FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 A相电流谐波含量平均值数据块
	{0xE1009400,0xE1009400,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009402,0xE1009415,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10094FF,0xE10094FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 B相电流谐波含量平均值数据块
	{0xE1009500,0xE1009500,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009502,0xE1009515,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10095FF,0xE10095FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 C相电流谐波含量平均值数据块
	{0xE1009600,0xE1009600,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009602,0xE1009615,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10096FF,0xE10096FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 A相电压总谐波含有量95%值数据块
	{0xE1009700,0xE1009700,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009702,0xE1009715,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10097FF,0xE10097FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 B相电压总谐波含有量95%值数据块
	{0xE1009800,0xE1009800,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009802,0xE1009815,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10098FF,0xE10098FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 C相电压总谐波含有量95%值数据块
	{0xE1009900,0xE1009900,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009902,0xE1009915,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE10099FF,0xE10099FF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 A相电流总谐波含有量95%值数据块
	{0xE1009A00,0xE1009A00,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009A02,0xE1009A15,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009AFF,0xE1009AFF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 B相电流总谐波含有量95%值数据块
	{0xE1009B00,0xE1009B00,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009B02,0xE1009B15,1,'D',MTP_DXB,sizeof(uint16)},
	{0xE1009BFF,0xE1009BFF,0,'D',MTP_DXB,sizeof(uint16) * 21},                      //日 C相电流总谐波含有量95%值数据块
	{0xE1009C00,0xE1009C0F,0,'D',MTP_DCAP,sizeof(uint32)},                          //日 第1~16组电容器累计投入时间
	{0xE1009C10,0xE1009C1F,0,'D',MTP_DCAP,sizeof(uint32)},                          //日 第1~16组电容器累计投入次数
	{0xE1009C20,0xE1009C20,0,'D',MTP_NUL,sizeof(uint32)},                           //日 补偿的无功电能量
	{0xE1009FFF,0xE1009FFF,0,'D',MTP_NUL,sizeof(uint32)},                           //历史日数据属性标识
	
	{0x05610000,0x0561003F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056100FF,0x056100FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结组合有功电能数据块（精确）
	{0x05610100,0x0561013F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056101FF,0x056101FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结正向有功电能数据块（精确）
	{0x05610200,0x0561023F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056102FF,0x056102FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结反向有功电能数据块（精确）
	{0x05610300,0x0561033F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056103FF,0x056103FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结组合无功1电能数据块（精确）
	{0x05610400,0x0561043F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056104FF,0x056104FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结组合无功2电能数据块（精确）
	{0x05610500,0x0561053F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056105FF,0x056105FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结第一象限无功电能数据块（精确）
	{0x05610600,0x0561063F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056106FF,0x056106FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结第二象限无功电能数据块（精确）
	{0x05610700,0x0561073F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056107FF,0x056107FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结第三象限无功电能数据块（精确）
	{0x05610800,0x0561083F,1,'D',MTP_HDCI,sizeof(TCSG_HPCI)},
	{0x056108FF,0x056108FF,0,'D',MTP_HDCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},      //日冻结第四象限无功电能数据块（精确）
	{0x05E80001,0x05E80001,0,'D',MTP_LOADIDF,48},									//日冻结负荷辨识数据
	{0xE000036F,0xE000036F,1,'D',MTP_LOADIDF,48},									//日冻结负荷辨识数据-GD
	//C.4 测量点历史月数据
	{0x00000001,0x00003F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0000FF01,0x0000FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结组合有功电能数据块
	{0x00010001,0x00013F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0001FF01,0x0001FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结正向有功电能数据块
	{0x00020001,0x00023F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0002FF01,0x0002FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结反向有功电能数据块
	{0x00030001,0x00033F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0003FF01,0x0003FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结组合无功1电能数据块
	{0x00040001,0x00043F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0004FF01,0x0004FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结组合无功2电能数据块
	{0x00050001,0x00053F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0005FF01,0x0005FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结第一象限无功电能数据块
	{0x00060001,0x00063F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0006FF01,0x0006FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结第二象限无功电能数据块
	{0x00070001,0x00073F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0007FF01,0x0007FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结第三象限无功电能数据块
	{0x00080001,0x00083F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0008FF01,0x0008FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结第四象限无功电能数据块
	{0x00090001,0x00093F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x0009FF01,0x0009FF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结正向视在电能数据块
	{0x000A0001,0x000A3F01,1,'M',MTP_MCI,sizeof(TCSG_NORMALCI)},
	{0x000AFF01,0x000AFF01,0,'M',MTP_MCI,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月冻结反向视在电能数据块
	{0x000B0001,0x000B0001,1,'M',MTP_NUL,sizeof(TCSG_NORMALCI)},                    //结算周期组合有功总累计用电量
	{0x000C0001,0x000C0001,0,'M',MTP_NUL,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},   //月组合有功总累计用电量
	{0x000C0002,0x000C0002,0,'M',MTP_CI,sizeof(TCSG_HPCI)},                         //月组合有功总累计精确用电量
	{0x000D0001,0x000D0001,0,'M',MTP_CI,sizeof(uint32) * 2},                        //年结算日结算时间+累计用电量
	{0x000E0001,0x000E0001,0,'M',MTP_CI,sizeof(uint32)},                            //月结算日结算时间
	{0x00800001,0x00860001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结...总电能
	{0x00150001,0x001E0001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结A相电能数据
	{0x00940001,0x009A0001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结A相电能数据
	{0x00290001,0x00320001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结B相电能数据
	{0x00A80001,0x00AE0001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结B相电能数据
	{0x003D0001,0x00460001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结C相电能数据
	{0x00BC0001,0x00BF0001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结C相电能数据
	{0x00C00001,0x00C30001,0,'M',MTP_CI,sizeof(TCSG_NORMALCI)},                     //月冻结C相电能数据
	{0x01010001,0x01013F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0101FF01,0x0101FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结正向有功最大需量及发生时间数据块
	{0x01020001,0x01023F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0102FF01,0x0102FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结反向有功最大需量及发生时间数据块
	{0x01030001,0x01033F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0103FF01,0x0103FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结组合无功1最大需量及发生时间数据块
	{0x01040001,0x01043F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0104FF01,0x0104FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结组合无功2最大需量及发生时间数据块
	{0x01050001,0x01053F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0105FF01,0x0105FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结第一象限无功最大需量及发生时间数据块
	{0x01060001,0x01063F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0106FF01,0x0106FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结第二象限无功最大需量及发生时间数据块
	{0x01070001,0x01073F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0107FF01,0x0107FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结第三象限无功最大需量及发生时间数据块
	{0x01080001,0x01083F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0108FF01,0x0108FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结第四象限无功最大需量及发生时间数据块
	{0x01090001,0x01093F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x0109FF01,0x0109FF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结正向视在最大需量及发生时间数据块
	{0x010A0001,0x010A3F01,1,'M',MTP_MXL,sizeof(TCSG_XLFL)},
	{0x010AFF01,0x010AFF01,0,'M',MTP_MXL,sizeof(TCSG_XLFL) * OOP_FULL_RATES},       //月冻结反向视在最大需量及发生时间数据块
	{0x01150001,0x011E0001,0,'M',MTP_MXL,sizeof(TCSG_XLFL)},                        //月冻结A相需量数据
	{0x01290001,0x01320001,0,'M',MTP_MXL,sizeof(TCSG_XLFL)},                        //月冻结B相需量数据
	{0x013D0001,0x01460001,0,'M',MTP_MXL,sizeof(TCSG_XLFL)},                        //月冻结C相需量数据
	{0xE100C010,0xE100C013,0,'M',MTP_VHG,sizeof(TCSG_E100C010)},                    //月 电压合格率统计数据
	{0xE100C014,0xE100C014,0,'M',MTP_FREQ_STAT,sizeof(TCSG_E100C014)},              //月 频率合格率统计数据
	{0xE100C015,0xE100C017,0,'M',MTP_MM_CUR,sizeof(TCSG_E100C015)},                 //月 电流极值统计数据
	{0xE100C018,0xE100C018,0,'M',MTP_MM_PWR,sizeof(TCSG_E100C018)},                 //月 有功功率极值统计数据
	{0xE100C019,0xE100C019,0,'M',MTP_MM_PWR,sizeof(TCSG_E100C018)},                 //月 无功功率极值统计数据
	{0xE100C01A,0xE100C01A,0,'M',MTP_MM_PF,sizeof(TCSG_E100C01A)},                  //月 功率因数极值统计数据
	{0xE100C01B,0xE100C01B,0,'M',MTP_DSTA,sizeof(TCSG_E100C01B)},                   //月 正序电流极值统计数据
	{0xE100C01C,0xE100C01C,0,'M',MTP_DSTA,sizeof(TCSG_E100C01B)},                   //月 负序电流极值统计数据
	{0xE100C01D,0xE100C01D,0,'M',MTP_MM_CUR,sizeof(TCSG_E100C01B)},                 //月 零序电流极值统计数据
	{0xE100C020,0xE100C020,0,'M',MTP_DUB_CUR,sizeof(TCSG_E100C020)},                //月 电流不平衡度越限统计数据
	{0xE100C021,0xE100C021,0,'M',MTP_MUB_VOL,sizeof(TCSG_E100C021)},				//月 电压不平衡度合格率统计数据
	{0xE100C022,0xE100C024,0,'M',MTP_FLICK_STAT,sizeof(TCSG_E100C021)},             //月 电压闪变合格率统计数据
	{0xE100C025,0xE100C027,0,'M',MTP_ABER_STAT_EX,sizeof(TCSG_E100C025)},           //月 电压总畸变合格率统计数据
	{0xE100C028,0xE100C02A,0,'M',MTP_FLUC_STAT,sizeof(TCSG_E100C028)},              //月 电压波动数据
	{0xE100C030,0xE100C030,0,'M',MTP_GY,sizeof(T3Bytes)},                           //月 停电总次数
	{0xE100C031,0xE100C031,0,'M',MTP_GY,sizeof(T3Bytes)},                           //月 停电总时间
	{0xE100C032,0xE100C032,0,'M',MTP_CI,sizeof(T3Bytes)},                           //月线损率
	{0xE100C033,0xE100C033,0,'M',MTP_CI,sizeof(T3Bytes) * 3},                       //月线损率（分相）
	{0xE100C040,0xE100C040,0,'M',MTP_DX_STAT,sizeof(TCSG_E100C040)},                //月 断相数据
	{0xE100C041,0xE100C041,0,'M',MTP_SYL_STAT,sizeof(TCSG_E100C041)},               //月 失压数据
	{0xE100C042,0xE100C042,0,'M',MTP_SYL_STAT,sizeof(TCSG_E100C042)},               //月 失流数据
	{0xE100C043,0xE100C046,0,'M',MTP_PF_ZONE,sizeof(TCSG_E100C043)},                //月 功率因数区段统计数据
	{0xE100C050,0xE100C050,0,'M',MTP_CI,sizeof(uint8) * 4},                         //月 控制统计数据

	{0xE100C072,0xE100C072,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C072)},           //月 A 相电压暂升事件统计数据
	{0xE100C073,0xE100C073,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C073)},           //月 B 相电压暂升事件统计数据
	{0xE100C074,0xE100C074,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C074)},           //月 C 相电压暂升事件统计数据
	{0xE100C075,0xE100C075,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C075)},           //月 A 相电压暂降事件统计数据
	{0xE100C076,0xE100C076,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C076)},           //月 B 相电压暂降事件统计数据
	{0xE100C077,0xE100C077,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C077)},           //月 C 相电压暂降事件统计数据
	{0xE100C078,0xE100C078,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C078)},           //月 A 相电压短时中断事件统计数据
	{0xE100C079,0xE100C079,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C079)},           //月 B 相电压短时中断事件统计数据
	{0xE100C07A,0xE100C07A,0,'M',MTP_QUALITY_STAT,sizeof(TCSG_E100C07A)},           //月 C 相电压短时中断事件统计数据

	{0xE100C100,0xE100C100,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C102,0xE100C115,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C1FF,0xE100C1FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电压谐波含量最大值数据块
	{0xE100C200,0xE100C200,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C202,0xE100C215,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C2FF,0xE100C2FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电压谐波含量最大值数据块
	{0xE100C300,0xE100C300,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C302,0xE100C315,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C3FF,0xE100C3FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电压谐波含量最大值数据块
	{0xE100C400,0xE100C400,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C402,0xE100C415,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C4FF,0xE100C4FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电流谐波含量最大值数据块
	{0xE100C500,0xE100C500,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C502,0xE100C515,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C5FF,0xE100C5FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电流谐波含量最大值数据块
	{0xE100C600,0xE100C600,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C602,0xE100C615,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C6FF,0xE100C6FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电流谐波含量最大值数据块
	{0xE100C700,0xE100C700,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C702,0xE100C715,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C7FF,0xE100C7FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电压谐波含量最小值数据块
	{0xE100C800,0xE100C800,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C802,0xE100C815,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C8FF,0xE100C8FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电压谐波含量最小值数据块
	{0xE100C900,0xE100C900,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C902,0xE100C915,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100C9FF,0xE100C9FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电压谐波含量最小值数据块
	{0xE100CA00,0xE100CA00,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100CA02,0xE100CA15,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100CAFF,0xE100CAFF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电流谐波含量最小值数据块
	{0xE100CB00,0xE100CB00,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100CB02,0xE100CB15,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100CBFF,0xE100CBFF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电流谐波含量最小值数据块
	{0xE100CC00,0xE100CC00,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100CC02,0xE100CC15,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100CCFF,0xE100CCFF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电流谐波含量最小值数据块
	{0xE100D000,0xE100D000,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D002,0xE100D015,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D0FF,0xE100D0FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电压谐波含量平均值数据块
	{0xE100D100,0xE100D100,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D102,0xE100D115,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D1FF,0xE100D1FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电压谐波含量平均值数据块
	{0xE100D200,0xE100D200,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D202,0xE100D215,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D2FF,0xE100D2FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电压谐波含量平均值数据块
	{0xE100D300,0xE100D300,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D302,0xE100D315,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D3FF,0xE100D3FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电流谐波含量平均值数据块
	{0xE100D400,0xE100D400,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D402,0xE100D415,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D4FF,0xE100D4FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电流谐波含量平均值数据块
	{0xE100D500,0xE100D500,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D502,0xE100D515,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D5FF,0xE100D5FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电流谐波含量平均值数据块
	{0xE100D600,0xE100D600,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D602,0xE100D615,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D6FF,0xE100D6FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电压谐波含量95%值数据块
	{0xE100D700,0xE100D700,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D702,0xE100D715,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D7FF,0xE100D7FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电压谐波含量95%值数据块
	{0xE100D800,0xE100D800,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D802,0xE100D815,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D8FF,0xE100D8FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电压谐波含量95%值数据块
	{0xE100D900,0xE100D900,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D902,0xE100D915,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100D9FF,0xE100D9FF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 A相电流谐波含量95%值数据块
	{0xE100DA00,0xE100DA00,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100DA02,0xE100DA15,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100DAFF,0xE100DAFF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 B相电流谐波含量95%值数据块
	{0xE100DB00,0xE100DB00,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100DB02,0xE100DB15,0,'M',MTP_MXB,sizeof(uint16)},
	{0xE100DBFF,0xE100DBFF,0,'M',MTP_MXB,sizeof(uint16) * 21},                      //月 C相电流谐波含量95%值数据块
	{0xE100DB20,0xE100DB20,0,'M',MTP_NUL,sizeof(uint32)},                           //月 补偿的无功电能量
	{0xE100DFFF,0xE100DFFF,0,'M',MTP_NUL,sizeof(uint32)},                           //历史月数据属性标识
	{0x00680001,0x00683F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0068FF01,0x0068FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结组合有功电能数据块（精确）
	{0x00600001,0x00603F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0060FF01,0x0060FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结正向有功电能数据块（精确）
	{0x00610001,0x00613F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0061FF01,0x0061FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结反向有功电能数据块（精确）
	{0x00620001,0x00623F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0062FF01,0x0062FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结组合无功1电能数据块（精确）
	{0x00630001,0x00633F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0063FF01,0x0063FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结组合无功2电能数据块（精确）
	{0x00640001,0x00643F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0064FF01,0x0064FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结第一象限无功电能数据块（精确）
	{0x00650001,0x00653F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0065FF01,0x0065FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结第二象限无功电能数据块（精确）
	{0x00660001,0x00663F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0066FF01,0x0066FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结第三象限无功电能数据块（精确）
	{0x00670001,0x00673F01,1,'M',MTP_HMCI,sizeof(TCSG_HPCI)},
	{0x0067FF01,0x0067FF01,0,'M',MTP_HMCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},       //月冻结第四象限无功电能数据块（精确）
	//C.6 测量点负荷记录
	{0x06100101,0x06100103,1,'Q',MTP_AI_VOL,sizeof(uint16)},
	{0x061001FF,0x061001FF,0,'Q',MTP_AI_VOL,sizeof(uint16) * 3},                    //电压曲线数据块
	{0x06100201,0x06100203,1,'Q',MTP_AI_CUR,sizeof(T3Bytes)},
	{0x061002FF,0x061002FF,0,'Q',MTP_AI_CUR,sizeof(T3Bytes) * 3},                   //电流曲线数据块
	{0x06100300,0x06100303,1,'Q',MTP_AI_PWR,sizeof(T3Bytes)},
	{0x061003FF,0x061003FF,0,'Q',MTP_AI_PWR,sizeof(T3Bytes) * 4},                   //有功功率曲线数据块
	{0x06100400,0x06100403,1,'Q',MTP_AI_PWR,sizeof(T3Bytes)},
	{0x061004FF,0x061004FF,0,'Q',MTP_AI_PWR,sizeof(T3Bytes) * 4},                   //无功功率曲线数据块
	{0x06100500,0x06100503,1,'Q',MTP_AI_PF ,sizeof(uint16)},
	{0x061005FF,0x061005FF,0,'Q',MTP_AI_PF ,sizeof(uint16) * 4},                    //功率因数数据块
	{0x06100601,0x06100604,1,'Q',MTP_AI_EN4,sizeof(TCSG_NORMALCI)},
	{0x061006FF,0x061006FF,0,'Q',MTP_AI_EN4,sizeof(TCSG_NORMALCI) * 4},             //有功、无功总电能数据块
	{0x06100701,0x06100704,1,'Q',MTP_AI_EN4,sizeof(TCSG_NORMALCI)},
	{0x061007FF,0x061007FF,0,'Q',MTP_AI_EN4,sizeof(TCSG_NORMALCI) * 4},             //四象限无功曲线数据块
	{0x06100801,0x06100802,1,'Q',MTP_AI_XL ,sizeof(T3Bytes)},
	{0x061008FF,0x061008FF,0,'Q',MTP_AI_XL ,sizeof(T3Bytes) * 2},                   //当前需量曲线数据块
	{0x06100C01,0x06100C04,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x06100CFF,0x06100CFF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //组合有功费率1~4电能曲线数据块
	{0x06100D01,0x06100D04,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x06100DFF,0x06100DFF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //组合有功费率5~8电能曲线数据块
	{0x06103001,0x06103002,1,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI)},
	{0x061030FF,0x061030FF,0,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI) * 2},					//组合无功总电能曲线数据块
	{0x06100E01,0x06100E04,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x06100EFF,0x06100EFF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //组合有功费率9~12电能曲线数据块
	{0x06110101,0x06110103,1,'Q',MTP_AI_VOL,sizeof(uint16)},
	{0x061101FF,0x061101FF,0,'Q',MTP_AI_VOL,sizeof(uint16) * 3},                    //电压曲线数据块
	{0x06110201,0x06110203,1,'Q',MTP_AI_CUR,sizeof(T3Bytes)},
	{0x061102FF,0x061102FF,0,'Q',MTP_AI_CUR,sizeof(T3Bytes) * 3},                   //电流曲线数据块
	{0x06110300,0x06110303,1,'Q',MTP_AI_PWR,sizeof(T3Bytes)},
	{0x061103FF,0x061103FF,0,'Q',MTP_AI_PWR,sizeof(T3Bytes) * 4},                   //有功功率曲线数据块
	{0x06110400,0x06110403,1,'Q',MTP_AI_PWR,sizeof(T3Bytes)},
	{0x061104FF,0x061104FF,0,'Q',MTP_AI_PWR,sizeof(T3Bytes) * 4},                   //无功功率曲线数据块
	{0x06110500,0x06110503,1,'Q',MTP_AI_PF ,sizeof(uint16)},
	{0x061105FF,0x061105FF,0,'Q',MTP_AI_PF ,sizeof(uint16) * 4},                    //功率因数数据块
#if(MUSER == MAR_GUI_ZHOU)
	{0x06110601,0x06110604,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x061106FF,0x061106FF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //有功曲线总电能数据块
#else
	{0x06110601,0x06110602,1,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI)},
	{0x061106FF,0x061106FF,0,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI) * 2},                 //有功曲线总电能数据块
#endif
	{0x06110701,0x06110704,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x061107FF,0x061107FF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //四象限无功曲线数据块
	{0x06110901,0x06110902,1,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI)},
	{0x061109FF,0x061109FF,0,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI) * 2},                 //谐波总电能数据块
	{0x06110A01,0x06110A02,1,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI)},
	{0x06110AFF,0x06110AFF,0,'Q',MTP_AI_HN2,sizeof(TCSG_HPCI) * 2},                 //基波总电能数据块
	{0x06110C01,0x06110C04,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x06110CFF,0x06110CFF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //组合有功费率1~4电能曲线数据块
	{0x06110D01,0x06110D04,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x06110DFF,0x06110DFF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //组合有功费率5~8电能曲线数据块
	{0x06110E01,0x06110E04,1,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI)},
	{0x06110EFF,0x06110EFF,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},                 //组合有功费率9~12电能曲线数据块
	{0x05600001,0x05600001,0,'Q',MTP_AI_HN4,sizeof(TCSG_HPCI) * 4},					//周期精度电量
    //C.7 宽带载波模块负荷记录
    {0x06120101,0x06120103,1,'q',MTP_AI_VOL,sizeof(uint16)},
	{0x061201FF,0x061201FF,0,'q',MTP_AI_VOL,sizeof(uint16) * 3},                    //电压数据块
	{0x06120201,0x06120203,1,'q',MTP_AI_CUR,sizeof(T3Bytes)},
	{0x061202FF,0x061202FF,0,'q',MTP_AI_CUR,sizeof(T3Bytes) * 3},                   //电流数据块
	{0x06120300,0x06120303,1,'q',MTP_AI_PWR,sizeof(T3Bytes)},
	{0x061203FF,0x061203FF,0,'q',MTP_AI_PWR,sizeof(T3Bytes) * 4},                   //有功功率数据块
	{0x06120400,0x06120403,1,'q',MTP_AI_PWR,sizeof(T3Bytes)},
	{0x061204FF,0x061204FF,0,'q',MTP_AI_PWR,sizeof(T3Bytes) * 4},                   //无功功率数据块
	{0x06120500,0x06120503,1,'q',MTP_AI_PF ,sizeof(uint16)},
	{0x061205FF,0x061205FF,0,'q',MTP_AI_PF ,sizeof(uint16) * 4},                    //功率因数数据块
	{0x06120601,0x06120604,1,'q',MTP_AI_EN4,sizeof(TCSG_NORMALCI)},
	{0x061206FF,0x061206FF,0,'q',MTP_AI_EN4,sizeof(TCSG_NORMALCI) * 4},             //有功，无功总电能数据块
	{0x06120701,0x06120704,1,'q',MTP_AI_EN4,sizeof(TCSG_NORMALCI)},
	{0x061207FF,0x061207FF,0,'q',MTP_AI_EN4,sizeof(TCSG_NORMALCI) * 4},             //四象限无功总电能数据块
	{0x06120801,0x06120802,1,'q',MTP_AI_XL ,sizeof(T3Bytes)},
	{0x061208FF,0x061208FF,0,'q',MTP_AI_XL ,sizeof(T3Bytes) * 2},                   //当前需量数据块
    {0x06120900,0x06120900,0,'q',MTP_AI_I0 ,sizeof(T3Bytes)},                       //零线电流
	{0x05040101,0x05040201,1,'Q',MTP_HOUR_DD,sizeof(TCSG_NORMALCI)},				//整点冻结正反向有功总电能
	{0x0504FF01,0x0504FF01,0,'Q',MTP_HOUR_DD,sizeof(TCSG_NORMALCI) * 2},			//整点冻结数据块
	{0xE1800060,0xE1800060,1,'q',MTP_MINCUR_STAT,sizeof(uint16)},					//本轮用时
	{0x06E80101,0x06E80102,1,'Q',MTP_LOADIDF,48},									//小时冻结负荷辨识数据
	{0xE0000367,0xE0000367,1,'Q',MTP_LOADIDF,48},									//小时冻结负荷辨识数据-GD
	{0x06E80001,0x06E80002,1,'Q',MTP_GY,9},											//分钟冻结负荷辨识数据
};
///////////////////////////////////////////////////////////////
//	函 数 名 : sys_afn0d_GetDataIdIndex
//	函数功能 : 获取dataid在csg_afnd_size_dataset中的索引
//	处理过程 : 依次查找比对
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : uint16 索引下标
//	参数说明 : dataid
///////////////////////////////////////////////////////////////
uint16 sys_afn0d_GetDataIdIndex(uint32 dataid)
{
	uint16 i;

	for(i=0;i<ArraySize(csg_afnd_size_dataset);i++)
	{
		if((dataid >= csg_afnd_size_dataset[i].data_sid)
			&& (dataid <= csg_afnd_size_dataset[i].data_eid))
		{
			return i;
		}
	}
	return 0xFFFF;
}

uint16 sys_afn0d_GetDataIdSize(uint32 dataid)
{
	uint16 i = sys_afn0d_GetDataIdIndex(dataid);

	if(i >= ArraySize(csg_afnd_size_dataset))
		return 0;
	return csg_afnd_size_dataset[i].data_size;
}

uint32 GetAfn0DDISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	uint16 len=0;

	len = sys_afn0d_GetDataIdSize(dwDI);
	if(len == 0)
		len = sys_afn0c_GetDataIdSize(dwDI);
	if(len == 0)
		len = sys_afn04_GetDataIdSize(dwDI);

	return (uint32)len;
}

BOOL sys_afn0d_GetDataIdInfo(uint32 dataid,TSize_dataset *pDataSet)
{
	uint16 i = sys_afn0d_GetDataIdIndex(dataid);

	if(i < ArraySize(csg_afnd_size_dataset))
	{
		memcpy(pDataSet,&csg_afnd_size_dataset[i],sizeof(TSize_dataset));
		return TRUE;
	}
	return sys_afn0c_GetDataIdInfo(dataid,pDataSet);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_GetBlockDataIdAndIndex
//	函数功能 : 对传入数据标识进行判断，返回所属数据块和下标
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : dataid在所属数据块中的下标（from 0 to ...)
//	参数说明 : [IN]dataid - 传入数据标识
//           : [OUT]poutid - 传出数据标识
///////////////////////////////////////////////////////////////
uint8 sys_GetBlockDataIdAndIndex(uint32 dataid,uint32 *poutid)
{
	uint8 idx = 0;
	TSize_dataset sds;

	if(dataid == 0x04000101 || dataid == 0x04000102)
	{//1、时间
		*poutid = 0x0400010C;
		return 0;
	}
	*poutid = dataid;
	if( !sys_afn0d_GetDataIdInfo(dataid,&sds) )
		return 0;
	idx = sds.data_idx;
	if(idx != 0)
	{
		switch(sds.data_type)
		{
		case MTP_MCI:
		case MTP_MXL:
		case MTP_CI:
		case MTP_HCI:
		case MTP_XL:
		case MTP_HMCI:
			if (((dataid >= 0x05060900) && (dataid <= 0x0506093F))
				|| ((dataid >= 0x05060A00) && (dataid <= 0x05060A3F))
				|| ((dataid >= 0x05060B00) && (dataid <= 0x05060B3F))
				|| ((dataid >= 0x05060C00) && (dataid <= 0x05060C3F)))
			{//日冻结需量
				*poutid = (dataid | 0x000000FF);
				idx = LLBYTE(dataid);
			}
			else
			{
				*poutid = (dataid | 0x0000FF00);
				idx = LHBYTE(dataid);
			}
			break;
		case MTP_AI_VOL:
		case MTP_AI_CUR:
		case MTP_AI_XL:
		case MTP_AI_EN4:
		case MTP_AI_EN2:
		case MTP_AI_HN2:
		case MTP_AI_HN4:
#ifdef	PV_CTRL
		case MTP_RR_VOL_PV://云南光伏
		case MTP_RR_CUR_PV:
		case MTP_RR_PWR_PV:
		case MTP_RR_PF_PV:
#endif
			*poutid = (dataid | 0x000000FF);
			idx = LLBYTE(dataid);
			if(idx) {
				idx -= 1;
			}
			break;
		case MTP_RR_VOL:
		case MTP_RR_CUR:
		case MTP_RR_ANG:
		case MTP_HOUR_DD:
			*poutid = (dataid | 0x0000FF00);
			idx = LHBYTE(dataid);
			if(idx) {
				idx -= 1;
			}
			break;
		case MTP_RR_PWR:
		case MTP_RR_PF:
            *poutid = (dataid | 0x0000FF00);
			idx = LHBYTE(dataid);
			break;
		case MTP_MINCUR_STAT:
			*poutid = 0xE1800060;
			idx = 0;
			break;
		case MTP_LOADIDF:
			if (((dataid >= 0x06E80101) && (dataid <= 0x06E80102))
				||(dataid == 0xE0000367))
			{
				*poutid = 0x06E80101;
				idx = LLBYTE(dataid);
				if (idx) {
					idx -= 1;
				}
			}
			else if (dataid == 0xE000036F)
			{
				*poutid = 0x05E80001;
				idx = 0;
			}
			else
				idx = 0;
			break;
		case MTP_GY:
			if ((dataid >= 0x06E80001) && (dataid <= 0x06E80002))
			{
				*poutid = 0x06E80001;
				idx = LLBYTE(dataid);
				if (idx) {
					idx -= 1;
				}
			}
			else
				idx = 0;
			break;
		default:
			if ((HHBYTE(dataid) == 0x08) && (HLBYTE(dataid) == 0x00))
			{
				*poutid = dataid;
			}
			else
				*poutid = (dataid | 0x000000FF);
			idx = LLBYTE(dataid);
			break;
		}
	}
	return idx;
}

void MoveNextAfn0D( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor + GetAfn0DDISize( pShBase, dwDI) );
}
void MovePreAfn0D( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor - GetAfn0DDISize( pShBase, dwDI) );
}

void DealAfn0D(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG_DATA_SHELL_BASE shBaseUp;
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TCSG_DTField		 *pDTFiled;			//数据时间数据密度域
TCSG2019 *p=(TCSG2019*)GethGy();
uint16 wMPCnt;						//测量点总个数和时间戳个数,时间戳循环变量，时间戳个数
TCSG_DATA_UNIT_ID DUId;				//存储的临时的测量点信息和数据标识
TCSG_LoopInfo  loopGetInfo;

	CHECKPTR0( pAfnBaseDwn );
	CHECKPTR0( p );
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_0D ))
	{
		return;
	}
	//组上行帧
	if ( WR_OK == SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_0D, pAfnBaseDwn ) )
	{
		do
		{	//获取实际的DI
			DUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
			if( (GetAfn0DDISize(NULL,DUId.dwDI) > 0)
 				&&(0!=(wMPCnt=(uint16)GetCurpns(&shBaseDwn,p->pnArray))))//获取测量点个数
			{
				if(!MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 ))
				{//下行帧滚动
					AllDeny(&shBaseUp);
					return;
				}
				//记录时间数据密度等信息
				pDTFiled = (TCSG_DTField*)Data(&shBaseDwn);
				//数据密度如果为默认，终端上传有效数据，且不带时间(华立处理方式)
				if(!MoveNext(&shBaseDwn,ATE_DTFIELD,0))
				{
					AllDeny(&shBaseUp);
					return;
				}
				//初始化loopGetInfo结构体
				loopGetInfo.at = AT_AFN_0D;
				loopGetInfo.combinType = PNDI;
				loopGetInfo.pDTFiled = pDTFiled;
				loopGetInfo.pnArray = p->pnArray;
				loopGetInfo.tmpDI = DUId.dwDI;
				loopGetInfo.wMPCnt = wMPCnt;
				if(!LoopGetDataByTime(pAfnBaseDwn,&shBaseUp,&loopGetInfo))
				{
					AllDeny(&shBaseUp);
					return;
				}
			}
			else
			{//如果数据标识不存在
				if(!MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 )||
					!MoveNext(&shBaseDwn,ATE_DTFIELD,0))
				{
					AllDeny(&shBaseUp);
					return;
				}
				continue;
			}
		} while (HaveData(&shBaseDwn));
		if (NoData(&shBaseUp))
		{//当前无数据说明应该回复全否认
			AllDeny(&shBaseUp);
			return;
		}
		//加尾即可
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
		AddTp(pAfnBaseDwn, &shBaseUp);
#endif
		AddTail( pAfnBaseDwn, &shBaseUp ,TRUE);
		return;
	}//if(SmockWriteAFNup)
}

///////////////////////////////////////////////////////////////
//	函 数 名 : IsExistSignBit
//	函数功能 : 判断数据标识是否带有符号位
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月28日
//	返 回 值 : uint8 0-无符号 1-有符号  2-部分有符号
//	参数说明 : dataid
///////////////////////////////////////////////////////////////
uint8 IsExistSignBit(uint32 dataid)
{
	uint16 oi = HIWORD(dataid);
	uint8 lhbyte = LHBYTE(dataid);
	uint8 llbyte = LLBYTE(dataid);
	uint8 bRc = 0;

	switch(oi)
	{
	case 0x0000:
	case 0x0003:
	case 0x0004:
	case 0x0017:
	case 0x0018:
	case 0x002B:
	case 0x002C:
	case 0x003F:
	case 0x0040:
	case 0x0062:
	case 0x0063:
	case 0x0068:
		bRc = 1;
		break;
	case 0x0103:
	case 0x0104:
	case 0x0117:
	case 0x0118:
	case 0x012B:
	case 0x012C:
	case 0x013F:
	case 0x0140:
		bRc = 1;
		break;
	case 0x0202:    /* 电流 */
	case 0x0203:    /* 有功功率 */
	case 0x0204:    /* 无功功率 */
	case 0x0205:    /* 视在功率 */
	case 0x0206:    /* 功率因数 */
	case 0x020A:    /*  */
	case 0x020B:    /*  */
		bRc = 1;
		break;
	case 0x0280:
		if((llbyte==0x01) || (llbyte>=0x03 && llbyte <=0x07)
			||(llbyte==0x91)
			||(llbyte==0x92))
			bRc = 1;
		break;
	case 0x0506:
	case 0x0561:
		if((lhbyte==0x00) || (lhbyte==0x03) || (lhbyte==0x04)
			|| (lhbyte==0x0B) || (lhbyte==0x0C) || (lhbyte==0x13))
		{
			bRc = 1;
		}
		break;
	case 0x050C:
		if((lhbyte==0x03) || (lhbyte==0x04))
			bRc = 1;
		break;
	case 0x0610:
		if((lhbyte >= 0x02) && (lhbyte <= 0x05))
			bRc = 1;
		else if(lhbyte == 0x06) /* 包含无符号及有符号数据，特殊*/
			bRc = 2;
		else if(lhbyte == 0x0C)
			bRc = 1;
		break;
	}
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : csg_build_gybuf_volsta
//	函数功能 : 依据结构化数据组建上行规约数据包-合格率统计
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月28日
//	返 回 值 : 数据包长度
//	参数说明 : [IN]pdsu-数据结构体
//           : [OUT]pOutData-规约缓冲区
///////////////////////////////////////////////////////////////
static uint16 csg_build_gybuf_volsta(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime ttime;

	ndata = DWBin2Bcd(pdsu->dvolsta.runtime);								//电压监测时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = DWBin2Bcd(pdsu->dvolsta.passrate);                              //电压合格率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = DWBin2Bcd(pdsu->dvolsta.overrate);	                            //电压超限率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = DWBin2Bcd(pdsu->dvolsta.uptime);								//电压超上限时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = DWBin2Bcd(pdsu->dvolsta.dwtime);								//电压超下限时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = WBin2Bcd(pdsu->dvolsta.maxvol);									//最高电压
	pOutData[len ++] = LOBYTE(ndata);
	pOutData[len ++] = HIBYTE(ndata);

	Sec2Time(pdsu->dvolsta.maxtime,&ttime);							    	//最高电压出现时间
	pOutData[len ++] = Bin2Bcd(ttime.Min);
	pOutData[len ++] = Bin2Bcd(ttime.Hour);
	pOutData[len ++] = Bin2Bcd(ttime.Day);
	pOutData[len ++] = Bin2Bcd(ttime.Mon);

	ndata = WBin2Bcd(pdsu->dvolsta.minvol);									//最低电压
	pOutData[len ++] = LOBYTE(ndata);
	pOutData[len ++] = HIBYTE(ndata);

	Sec2Time(pdsu->dvolsta.mintime,&ttime);							    	//最低电压出现时间
	pOutData[len ++] = Bin2Bcd(ttime.Min);
	pOutData[len ++] = Bin2Bcd(ttime.Hour);
	pOutData[len ++] = Bin2Bcd(ttime.Day);
	pOutData[len ++] = Bin2Bcd(ttime.Mon);

	if(pdsu->dvolsta.strunum == 0x0A)
	{
		ndata = WBin2Bcd(pdsu->dvolsta.avgvol);							    //平均电压
		pOutData[len ++] = LOBYTE(ndata);
		pOutData[len ++] = HIBYTE(ndata);
	}

	if( !pdsu->dvolsta.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_mm_current(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = DWBin2Bcd(pdsu->dcmmt.maxcurrent);                              //最高电流
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->dcmmt.maxtime,&tTime);		                            //最高电流出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = DWBin2Bcd(pdsu->dcmmt.mincurrent);                              //最低电流
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->dcmmt.mintime,&tTime);		                            //最低电流出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	if( !pdsu->dcmmt.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_mm_factor(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = DWBin2Bcd(pdsu->dcmmt.maxcurrent);                              //最高功率因数
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->dcmmt.maxtime,&tTime);		                            //最高功率因数出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = DWBin2Bcd(pdsu->dcmmt.mincurrent);                              //最低功率因数
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->dcmmt.mintime,&tTime);		                            //最低功率因数出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	if( !pdsu->dcmmt.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_unbal_sta(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = DWBin2Bcd(pdsu->dunsta.unbal_vale);                              //最高不平衡值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->dunsta.starttime,&tTime);		                         //最高不平衡值出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = DWBin2Bcd(pdsu->dunsta.totaltime);                              //越限累积时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	if( !pdsu->dunsta.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_frz_unbal_cur(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = pdsu->ddubcur.max_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //最高电流不平衡值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->ddubcur.max_starttime,&tTime);		   //最高不平衡值出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->ddubcur.min_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //最低电流不平衡值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->ddubcur.min_starttime,&tTime);		   //最低不平衡值出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->ddubcur.avg_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //电流不平衡度平均值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->ddubcur.rate_95_vale;
	ndata = DWBin2Bcd(ndata);                              //电流不平衡度95%
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	if( !pdsu->ddubcur.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_frz_unbal_vol(uint8 type,DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = pdsu->ddubvol.runtime;
	ndata = DWBin2Bcd(ndata);                              //电压不平衡度监测时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	if(type == MTP_MUB_VOL)
		pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->ddubvol.passrate;
	ndata = DWBin2Bcd(ndata);                              //电压不平衡度合格率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->ddubvol.overrate;
	ndata = DWBin2Bcd(ndata);                              //电压不平衡度超限率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->ddubvol.uptime;
	ndata = DWBin2Bcd(ndata);                              //电压不平衡度超上限时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	if(type == MTP_MUB_VOL)
		pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->ddubvol.max_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //最高电压不平衡度
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->ddubvol.max_starttime,&tTime);		   //最高不平衡度出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->ddubvol.min_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //最低电压不平衡度
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->ddubvol.min_starttime,&tTime);		   //最低不平衡度出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->ddubvol.avg_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //最高电压不平衡度平均值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->ddubvol.rate_95_vale;
	ndata = DWBin2Bcd(ndata);                              //最高电压不平衡度95%
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	if( !pdsu->ddubvol.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_metstatus(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint8 i;
	uint16 len = 0;

	for(i=0; i<7; i++)
	{
		if(pdsu->dmetstat.validflag & (1<<i))
		{
			pOutData[len ++] = LOBYTE(pdsu->dmetstat.status[i]);
			pOutData[len ++] = HIBYTE(pdsu->dmetstat.status[i]);
		}
		else
		{
			pOutData[len ++] = 0xFF;
			pOutData[len ++] = 0xFF;
		}
	}
	return len;
}

static uint16 csg_build_gybuf_mm_current_ex(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = DWBin2Bcd(pdsu->dcmmet.maxcurrent);                              //最高电流
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->dcmmet.maxtime,&tTime);		                            //最高电流出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);
	pOutData[len ++]= Bin2Bcd((uint8)(tTime.wYear%100));

	ndata = DWBin2Bcd(pdsu->dcmmet.mincurrent);                              //最低电流
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->dcmmet.mintime,&tTime);		                            //最低电流出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);
	pOutData[len ++]= Bin2Bcd((uint8)(tTime.wYear%100));

	ndata = DWBin2Bcd(pdsu->dcmmet.avgcurrent);                              //平均电流
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	if( !pdsu->dcmmet.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_frz_unbal_cur_ex(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = pdsu->ddubcur.max_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //最高电流不平衡值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->ddubcur.max_starttime,&tTime);		   //最高不平衡值出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->ddubcur.min_unbal_vale;
	ndata = DWBin2Bcd(ndata);                              //最低电流不平衡值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->ddubcur.min_starttime,&tTime);		   //最低不平衡值出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	if( !pdsu->ddubcur.validflag )
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_freq_stat(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = pdsu->dfst.runtime;
	ndata = DWBin2Bcd(ndata);                              //频率监测时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->dfst.passrate;
	ndata = DWBin2Bcd(ndata);                              //频率合格率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->dfst.overrate;
	ndata = DWBin2Bcd(ndata);                              //频率超限率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->dfst.uptime;
	ndata = DWBin2Bcd(ndata);                              //频率超上限时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->dfst.dwtime;
	ndata = DWBin2Bcd(ndata);                              //频率超下限时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->dfst.max_value;
	ndata = DWBin2Bcd(ndata);                              //最高频率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->dfst.max_starttime,&tTime);			   //最高频率出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->dfst.min_value;
	ndata = DWBin2Bcd(ndata);                              //最低频率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->dfst.min_starttime,&tTime);		       //最低频率出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	if (!pdsu->dfst.validflag)
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_aber_stat(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint16 len = 0;
	uint16 wTmp;

	wTmp = WBin2Bcd(pdsu->dat.max_value);
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);

	wTmp = WBin2Bcd(pdsu->dat.overrate);
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);

	if (!pdsu->dat.validflag)
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_flick_vol(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;
	
	ndata = pdsu->dfvt.runtime;
	ndata = DWBin2Bcd(ndata);                              //电压闪变监测时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->dfvt.passrate;
	ndata = DWBin2Bcd(ndata);                              //电压闪变合格率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->dfvt.overrate;
	ndata = DWBin2Bcd(ndata);                              //电压闪变超上限率
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->dfvt.uptime;
	ndata = DWBin2Bcd(ndata);                              //电压闪变上限时间
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->dfvt.max_value;
	ndata /= 100;
	ndata = DWBin2Bcd(ndata);								//最高电压闪变
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->dfvt.max_starttime,&tTime);				//最高闪变出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->dfvt.min_value;
	ndata /= 100;
	ndata = DWBin2Bcd(ndata);								//最低电压闪变
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	Sec2Time(pdsu->dfvt.min_starttime,&tTime);				//最低闪变出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	ndata = pdsu->dfvt.avg_value;
	ndata /= 100;
	ndata = DWBin2Bcd(ndata);								//电压闪变平均值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	ndata = pdsu->dfvt.rate_value;
	ndata /= 100;
	ndata = DWBin2Bcd(ndata);								//电压闪变 95%值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);

	if (!pdsu->dfvt.validflag)
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_fluc_vol(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint32 ndata;
	uint16 len = 0;
	TTime tTime;

	ndata = pdsu->dfluc.max_value;
	ndata = DWBin2Bcd(ndata);                              //电压波动最大值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->dfluc.max_starttime,&tTime);			  //电压波动最大值发生时间
	pOutData[len ++]= Bin2Bcd(tTime.Sec);
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);
	pOutData[len ++]= Bin2Bcd((uint8)(tTime.wYear%100));

	ndata = pdsu->dfluc.min_value;
	ndata = DWBin2Bcd(ndata);                              //电压波动最小值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	Sec2Time(pdsu->dfluc.min_starttime,&tTime);				//电压波动最小值出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Sec);
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);
	pOutData[len ++]= Bin2Bcd((uint8)(tTime.wYear%100));

	ndata = pdsu->dfluc.avg_value;
	ndata = DWBin2Bcd(ndata);                              //电压波动平均值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	ndata = pdsu->dfluc.rate_value;
	ndata = DWBin2Bcd(ndata);                              //电压波动 95%值
	pOutData[len ++] = LLBYTE(ndata);
	pOutData[len ++] = LHBYTE(ndata);
	pOutData[len ++] = HLBYTE(ndata);

	if (!pdsu->dfluc.validflag)
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_aber_stat_ex(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint16 len = 0;
	uint16 wTmp;
	uint32 dwTmp;
	TTime tTime;

	wTmp = WBin2Bcd(pdsu->dat.runtime);						//电压总畸变监测时间
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);

	dwTmp = DWBin2Bcd(pdsu->dat.passrate);					//电压总畸变合格率
	pOutData[len ++] = LLBYTE(dwTmp);
	pOutData[len ++] = LHBYTE(dwTmp);
	pOutData[len ++] = HLBYTE(dwTmp);

	dwTmp = DWBin2Bcd(pdsu->dat.overrate);					//电压总畸变超上限率
	pOutData[len ++] = LLBYTE(dwTmp);
	pOutData[len ++] = LHBYTE(dwTmp);
	pOutData[len ++] = HLBYTE(dwTmp);

	wTmp = WBin2Bcd(pdsu->dat.uptime);						//电压总畸变上限时间
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);

	wTmp = WBin2Bcd(pdsu->dat.max_value);					//最高总畸变
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);

	Sec2Time(pdsu->dat.max_starttime,&tTime);				//最高总畸变出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	wTmp = WBin2Bcd(pdsu->dat.min_value);					//最低总畸变
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);

	Sec2Time(pdsu->dat.min_starttime,&tTime);				//最低总畸变出现时间
	pOutData[len ++]= Bin2Bcd(tTime.Min);
	pOutData[len ++]= Bin2Bcd(tTime.Hour);
	pOutData[len ++]= Bin2Bcd(tTime.Day);
	pOutData[len ++]= Bin2Bcd(tTime.Mon);

	if (!pdsu->dat.validflag)
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_min_stat(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint16 len = 0,wTmp;
	
	wTmp = WBin2Bcd(pdsu->dmst.cycle_duration);					//本轮用时
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);
	
	if (!pdsu->dmst.validflag)
		memset(pOutData,0xFF,len);
	
	return len;
}

static uint16 csg_build_gybuf_quality_stat(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint16 len = 0;
	uint16 wTmp;
	uint32 dwTmp;

	dwTmp = DWBin2Bcd(pdsu->dquality.Freq);					//频次
	pOutData[len ++] = LLBYTE(dwTmp);
	pOutData[len ++] = LHBYTE(dwTmp);
	pOutData[len ++] = HLBYTE(dwTmp);

	dwTmp = DWBin2Bcd(pdsu->dquality.maxDuration);			//最大持续时间
	pOutData[len ++] = LLBYTE(dwTmp);
	pOutData[len ++] = LHBYTE(dwTmp);
	pOutData[len ++] = HLBYTE(dwTmp);

	dwTmp = DWBin2Bcd(pdsu->dquality.minDuration);			//最小持续时间
	pOutData[len ++] = LLBYTE(dwTmp);
	pOutData[len ++] = LHBYTE(dwTmp);
	pOutData[len ++] = HLBYTE(dwTmp);

	wTmp = WBin2Bcd(pdsu->dquality.maxValue);				//电压极值
	pOutData[len ++] = LOBYTE(wTmp);
	pOutData[len ++] = HIBYTE(wTmp);

	if (!pdsu->dquality.validflag)
		memset(pOutData,0xFF,len);

	return len;
}

static uint16 csg_build_gybuf_dx_stat(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint8 i;
	uint16 len = 0;
	uint32 dwTmp;
	TTime tTime;

	for(i=0;i<4;i++)
	{
		dwTmp = DWBin2Bcd(pdsu->ddx.count[i]);	
		pOutData[len ++] = LLBYTE(dwTmp);
		pOutData[len ++] = LHBYTE(dwTmp);
		pOutData[len ++] = HLBYTE(dwTmp);
	}

	for(i=0;i<4;i++)
	{
		dwTmp = DWBin2Bcd(pdsu->ddx.accTime[i]/60);	
		pOutData[len ++] = LLBYTE(dwTmp);
		pOutData[len ++] = LHBYTE(dwTmp);
		pOutData[len ++] = HLBYTE(dwTmp);
	}

	for(i=0;i<4;i++)
	{
		Sec2Time(pdsu->ddx.sTime[i],&tTime);
		pOutData[len ++]= Bin2Bcd(tTime.Sec);
		pOutData[len ++]= Bin2Bcd(tTime.Min);
		pOutData[len ++]= Bin2Bcd(tTime.Hour);
		pOutData[len ++]= Bin2Bcd(tTime.Day);
		pOutData[len ++]= Bin2Bcd(tTime.Mon);
		pOutData[len ++]= Bin2Bcd((uint8)(tTime.wYear%100));
	}

	for(i=0;i<4;i++)
	{
		Sec2Time(pdsu->ddx.eTime[i],&tTime);
		pOutData[len ++]= Bin2Bcd(tTime.Sec);
		pOutData[len ++]= Bin2Bcd(tTime.Min);
		pOutData[len ++]= Bin2Bcd(tTime.Hour);
		pOutData[len ++]= Bin2Bcd(tTime.Day);
		pOutData[len ++]= Bin2Bcd(tTime.Mon);
		pOutData[len ++]= Bin2Bcd((uint8)(tTime.wYear%100));	
	}
	if (!pdsu->dquality.validflag)
		memset(pOutData,0xFF,len);
	
	return len;
}

static uint16 csg_build_gybuf_syl_stat(DATA_SET_UNION *pdsu,uint8 *pOutData)
{
	uint8 i;
	uint16 len = 0;
	uint32 dwTmp;
	
	for(i=0;i<4;i++)
	{
		dwTmp = DWBin2Bcd(pdsu->dsyl.count[i]);	
		pOutData[len ++] = LLBYTE(dwTmp);
		pOutData[len ++] = LHBYTE(dwTmp);
		pOutData[len ++] = HLBYTE(dwTmp);
	}
	
	for(i=0;i<4;i++)
	{
		dwTmp = DWBin2Bcd(pdsu->dsyl.accTime[i]/60);	
		pOutData[len ++] = LLBYTE(dwTmp);
		pOutData[len ++] = LHBYTE(dwTmp);
		pOutData[len ++] = HLBYTE(dwTmp);
	}
	
	for(i=0;i<4;i++)
	{
		dwTmp = DWBin2Bcd(pdsu->dsyl.accEnergy[i]);	
		pOutData[len ++] = LLBYTE(dwTmp);
		pOutData[len ++] = LHBYTE(dwTmp);
		pOutData[len ++] = HLBYTE(dwTmp);
		pOutData[len ++] = HHBYTE(dwTmp);
	}
	if (!pdsu->dquality.validflag)
		memset(pOutData,0xFF,len);
	
	return len;
}

static uint16 csg_build_gybuf_EC_DayDD(DATA_SET_UNION* pdsu, uint8* pOutData)
{
	uint16 len = 0;
	uint32 dwTmp;
	uint64 nData64;
	TTime tTime = { 0 };

#if(MUSER != MAR_GUANG_DONG)
	pOutData[len++] = Bin2Bcd(pdsu->dECdd.byLen);		//数据块长度
#endif

	Min2Time(pdsu->dECdd.dwTime, &tTime);				//日冻结时间
	pOutData[len++] = Bin2Bcd(tTime.Min);
	pOutData[len++] = Bin2Bcd(tTime.Hour);
	pOutData[len++] = Bin2Bcd(tTime.Day);
	pOutData[len++] = Bin2Bcd(tTime.Mon);
	pOutData[len++] = Bin2Bcd((uint8)(tTime.wYear % 100));

	nData64 = DL64Bin2Bcd(pdsu->dECdd.EC_Quantity);		//日冻结电碳量
	pOutData[len++] = LLBYTE(nData64);
	pOutData[len++] = LHBYTE(nData64);
	pOutData[len++] = HLBYTE(nData64);
	pOutData[len++] = HHBYTE(nData64);
	pOutData[len++] = (uint8)(nData64 >> 32);

	dwTmp = DWBin2Bcd(pdsu->dECdd.EC_Factor);			//日冻结电碳因子
	pOutData[len++] = LLBYTE(dwTmp);
	pOutData[len++] = LHBYTE(dwTmp);
	pOutData[len++] = HLBYTE(dwTmp);

	nData64 = DL64Bin2Bcd(pdsu->dECdd.EC_DD);			//日冻结正向有功电能
	pOutData[len++] = LLBYTE(nData64);
	pOutData[len++] = LHBYTE(nData64);
	pOutData[len++] = HLBYTE(nData64);
	pOutData[len++] = HHBYTE(nData64);
	pOutData[len++] = (uint8)(nData64 >> 32);

	if (!pdsu->dECdd.validflag)
		memset(pOutData, 0xFF, len);

	return len;
}

static uint16 csg_build_gybuf_LoadIDF(DATA_SET_UNION* pdsu, uint8* pOutData)
{
	uint8 byI;
	uint16 len = 0;
	uint16 wTmp;
	uint32 dwTmp;
	TTime tTime = { 0 };

	//pOutData[len++] = Bin2Bcd(pdsu->dLoadIDF.byLen);				//数据块长度
	pOutData[len++] = pdsu->dLoadIDF.byLen;							//数据块长度

	Min2Time(pdsu->dLoadIDF.dwTime, &tTime);						//冻结时间
	pOutData[len++] = Bin2Bcd(tTime.Min);
	pOutData[len++] = Bin2Bcd(tTime.Hour);
	pOutData[len++] = Bin2Bcd(tTime.Day);
	pOutData[len++] = Bin2Bcd(tTime.Mon);
	pOutData[len++] = Bin2Bcd((uint8)(tTime.wYear % 100));

	for (byI = 0; byI < 6; byI++)
	{
		pOutData[len++] = pdsu->dLoadIDF.data[byI].byType;				//电器类型

		dwTmp = DWBin2Bcd(pdsu->dLoadIDF.data[byI].dwLoadData);			//用电量
		pOutData[len++] = LLBYTE(dwTmp);
		pOutData[len++] = LHBYTE(dwTmp);
		pOutData[len++] = HLBYTE(dwTmp);
		pOutData[len++] = HHBYTE(dwTmp);

		wTmp = WBin2Bcd(pdsu->dLoadIDF.data[byI].wLoadTime);			//用电时间
		pOutData[len++] = LOBYTE(wTmp);
		pOutData[len++] = HIBYTE(wTmp);
	}

	if (!pdsu->dLoadIDF.validflag)
		memset(pOutData, 0xFF, len);

	return len;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : csg_structdata_2_gybuf
//	函数功能 : 结构化数据转成上行规约格式
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月28日
//	返 回 值 : BOOL
//	参数说明 : datatype - 数据类型 dataindex - 索引(0代表数据块)
//          : signbit - 是否有符号位
///////////////////////////////////////////////////////////////
uint16 csg_structdata_2_gybuf(uint8 datatype,uint8 dataindex,uint8 signbit,HPARA hData,uint8 *pOutData)
{
	DATA_SET_UNION *pdsu=(DATA_SET_UNION*)hData;
	int i;
	int32 lTmp;
	uint32 ndata;
	uint16 outlen = 0;
	uint8 itemNum = 0;
	uint32 flag = (dataindex == 0) ? 0xFFFFFF : (1<<dataindex);
	BOOL bNegative = FALSE;
	TTime ttime;
	uint64 nData64;
	int64  lData64;
#ifdef	PV_CTRL
	int j;
#endif

	switch(datatype)
	{
	case MTP_CI:
	case MTP_DCI:
	case MTP_MCI:
	case MTP_HOUR_DD:
		itemNum = OOP_FULL_RATES;
// 		if(dataindex == 0xFF)
// 			flag = 0xFFFFFF;
// 		else
// 			flag = (1<<dataindex);
		for(i=0; i<itemNum; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->ent.validflag & (1<<i))
			{
				bNegative = FALSE;
				ndata = pdsu->ent.dd[i];
				if(signbit)
				{
					lTmp = (int32)ndata;
					if (lTmp < 0)
					{
						ndata = (uint32)(0 - lTmp);
						bNegative = TRUE; /* 负数 */
					}
					else
						ndata = (uint32)lTmp;
				}
				ndata = DWBin2Bcd(ndata);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
				pOutData[outlen++] = HLBYTE(ndata);
				pOutData[outlen++] = (bNegative) ? (0x80 | HHBYTE(ndata)) : HHBYTE(ndata);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,4);
				outlen += 4;
			}
		}
		break;
	case MTP_HCI:
	case MTP_HDCI:
	case MTP_HMCI:
		itemNum = OOP_FULL_RATES;
		for(i=0; i<itemNum; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->hnt.validflag & (1<<i))
			{
				bNegative = FALSE;
				nData64 = pdsu->hnt.dd[i];
				if(signbit)
				{
					lData64 = (int64)nData64;
					if (lData64 < 0)
					{
						nData64 = (uint64)(0 - lData64);
						bNegative = TRUE;
					}
					else
						nData64 = (uint64)lData64;
				}
				else
					nData64 /= 1;
				nData64 = DL64Bin2Bcd(nData64);
				pOutData[outlen++] = LLBYTE(nData64);
				pOutData[outlen++] = LHBYTE(nData64);
				pOutData[outlen++] = HLBYTE(nData64);
				pOutData[outlen++] = HHBYTE(nData64);
				pOutData[outlen++] = (bNegative) ? (0x80 | (uint8)(nData64>>32)) : (uint8)(nData64>>32);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,5);
				outlen += 5;
			}
		}
		break;
	case MTP_XL:
	case MTP_MXL:
		itemNum = OOP_FULL_RATES;
		for(i=0; i<itemNum; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dxt.validflag & (1<<i))
			{
				bNegative = FALSE;
				ndata = pdsu->dxt.xl_val[i].dwValue;
				if(signbit)
				{
					lTmp = (int32)ndata;
					if (lTmp < 0)
					{
						ndata = (uint32)(0 - lTmp);
						bNegative = TRUE; /* 负数 */
					}
					else
						ndata = (uint32)lTmp;
				}
				Sec2Time(pdsu->dxt.xl_val[i].dwTime,&ttime);
#if(MUSER == MAR_HAI_NAN)
				ndata = DWBin2Bcd(ndata);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
				pOutData[outlen++] = (bNegative) ? (0x80 | HLBYTE(ndata)) : HLBYTE(ndata);

				if(ttime.wYear<2000)
					ttime.wYear = 2000;
				pOutData[outlen++] = Bin2Bcd(ttime.Min);
				pOutData[outlen++] = Bin2Bcd(ttime.Hour);
				pOutData[outlen++] = Bin2Bcd(ttime.Day);
				pOutData[outlen++] = Bin2Bcd(ttime.Mon);
				pOutData[outlen++] = Bin2Bcd((uint8)(ttime.wYear%100));
#else
				if(ttime.wYear<2000)
					ttime.wYear = 2000;
				pOutData[outlen++] = Bin2Bcd(ttime.Min);
				pOutData[outlen++] = Bin2Bcd(ttime.Hour);
				pOutData[outlen++] = Bin2Bcd(ttime.Day);
				pOutData[outlen++] = Bin2Bcd(ttime.Mon);
				pOutData[outlen++] = Bin2Bcd((uint8)(ttime.wYear%100));
				ndata = DWBin2Bcd(ndata);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
				pOutData[outlen++] = (bNegative) ? (0x80 | HLBYTE(ndata)) : HLBYTE(ndata);
#endif
			}
			else
			{
				memset(&pOutData[outlen],0xFF,8);
				outlen += 8;
			}
		}
		break;
	case MTP_RR_VOL:
	case MTP_AI_VOL:
		for(i=0; i<3; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dvt.validflag & (1<<i))
			{
				ndata = pdsu->dvt.vol_val[i];
				DataofDB2CSGBCD(sizeof(uint16),&pOutData[outlen],&ndata);
				outlen += 2;
			}
			else
			{
				memset(&pOutData[outlen],0xFF,2);
				outlen += 2;
			}
		}
		break;
	case MTP_AI_PWR:
	case MTP_RR_PWR:
	case MTP_AI_CUR:
	case MTP_RR_CUR:
	case MTP_AI_I0:
	case MTP_RR_IN:
	case MTP_AI_XL:
		if((datatype == MTP_AI_PWR) || (datatype == MTP_RR_PWR))
			itemNum = 4;
		else if((datatype == MTP_AI_CUR) || (datatype == MTP_RR_CUR))
			itemNum = 3;
		else if((datatype == MTP_AI_I0) || (datatype == MTP_RR_IN))
			itemNum = 1;
		else
			itemNum = 2;
		for(i=0; i<itemNum; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dpt.validflag & (1<<i))
			{
				ndata =  Long2CSGSignBcd(pdsu->dpt.pwr_val[i],3,1,TRUE);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
				pOutData[outlen++] = HLBYTE(ndata);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,3);
				outlen += 3;
			}
		}
		break;
	case MTP_PF_ZONE:
		{
			for (i=0;i<11;i++)
			{
				if(i == 0)
					ndata = DWBin2Bcd(pdsu->dpf.runtime);
				else
					ndata = DWBin2Bcd(pdsu->dpf.pfZone[i-1]);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
				pOutData[outlen++] = HLBYTE(ndata);
			}
		}
		break;
	case MTP_RR_PF:
	case MTP_AI_PF:
		for(i=0; i<4; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dft.validflag & (1<<i))
			{
				ndata =  Long2CSGSignBcd(pdsu->dft.factor_val[i],2,1,TRUE);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,2);
				outlen += 2;
			}
		}
		break;
	case MTP_RR_HZ:
		for(i=0; i<1; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dht.validflag & (1<<i))
			{
				ndata =  Long2CSGSignBcd(pdsu->dht.freq_val[i],2,1,TRUE);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,2);
				outlen += 2;
			}
		}
		break;
	case MTP_RR_ANG:
		for(i=0; i<6; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dpht.validflag & (1<<i))
			{
				ndata = pdsu->dpht.ph_vale[i];
				DataofDB2CSGBCD(sizeof(uint16),&pOutData[outlen],&ndata);
				outlen += 2;
			}
			else
			{
				memset(&pOutData[outlen],0xFF,2);
				outlen += 2;
			}
		}
		break;
	case MTP_AI_EN4:
	case MTP_AI_EN2:
		itemNum = (datatype == MTP_AI_EN4) ? 4 : 2;
		for(i=0; i<itemNum; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->den4t.validflag & (1<<i))
			{
				bNegative = FALSE;
				ndata = pdsu->den4t.data[i];
				if(signbit && ( !((signbit==2) && (i<2)) )) /* signbit==2时，前两个数据项无符号，特殊处理 */
				{
					lTmp = (int32)ndata;
					if (lTmp < 0)
					{
						ndata = (uint32)(0 - lTmp);
						bNegative = TRUE;
					}
					else
						ndata = (uint32)lTmp;
				}
				else
					ndata /= 1;
				ndata = DWBin2Bcd(ndata);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
				pOutData[outlen++] = HLBYTE(ndata);
				pOutData[outlen++] = (bNegative) ? (0x80 | HHBYTE(ndata)) : HHBYTE(ndata);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,4);
				outlen += 4;
			}
		}
		break;
	case MTP_AI_HN4:
	case MTP_AI_HN2:
		itemNum = (datatype == MTP_AI_HN4) ? 4 : 2;
		for(i=0; i<itemNum; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dhn4t.validflag & (1<<i))
			{
				bNegative = FALSE;
				nData64 = pdsu->dhn4t.data[i];
				if(signbit)
				{
					lData64 = (int64)nData64;
					if (lData64 < 0)
					{
						nData64 = (uint64)(0 - lData64);
						bNegative = TRUE;
					}
					else
						nData64 = (uint64)lData64;
				}
				else
					nData64 /= 1;
				nData64 = DL64Bin2Bcd(nData64);
				pOutData[outlen++] = LLBYTE(nData64);
				pOutData[outlen++] = LHBYTE(nData64);
				pOutData[outlen++] = HLBYTE(nData64);
				pOutData[outlen++] = HHBYTE(nData64);
				pOutData[outlen++] = (bNegative) ? (0x80 | (uint8)(nData64>>32)) : (uint8)(nData64>>32);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,5);
				outlen += 5;
			}
		}
		break;
	case MTP_XB_ANG:
		if(flag != 0xFFFFFF)
			flag = (flag>>2);
		for(i=0; i<20; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dxbt.validflag & (1<<i))
			{
				ndata = pdsu->dxbt.xbdata[i];
				//				app_Trace("index %d value %d (%04X)",i,pdsu->dxbp.xbpdata[i],pdsu->dxbp.xbpdata[i]);
				DataofDB2CSGBCD(sizeof(uint16),&pOutData[outlen],&ndata);
				outlen += 2;
			}
			else
			{
				memset(&pOutData[outlen],0xFF,2);
				outlen += 2;
			}
		}
		break;
	case MTP_DXB:
	case MTP_MXB:
		if(flag != 0xFFFFFF)
		{
			if((flag&BIT0)==0)
				flag = (flag>>1);
		}
		for(i=0; i<21; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dxbt.validflag & (1<<i))
			{
				ndata = pdsu->dxbt.xbdata[i];
//				app_Trace("index %d value %d (%04X)",i,pdsu->dxbp.xbpdata[i],pdsu->dxbp.xbpdata[i]);
				DataofDB2CSGBCD(sizeof(uint16),&pOutData[outlen],&ndata);
				outlen += 2;
			}
			else
			{
				memset(&pOutData[outlen],0xFF,2);
				outlen += 2;
			}
		}
		break;
	case MTP_XB_PWR:
		if(flag != 0xFFFFFF)
		{
			if(flag&BIT0)
			{
				flag = (flag>>1);
				flag|= BIT0;
			}
			else
				flag = (flag>>1);
		}
		for(i=0; i<21; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dxbp.validflag & (1<<i))
			{
				ndata =  Long2CSGSignBcd(pdsu->dxbp.xbpdata[i],3,1,TRUE);
				pOutData[outlen++] = LLBYTE(ndata);
				pOutData[outlen++] = LHBYTE(ndata);
				pOutData[outlen++] = HLBYTE(ndata);
			}
			else
			{
				memset(&pOutData[outlen],0xFF,3);
				outlen += 3;
			}
		}
		break;
	case MTP_DTM:
	case MTP_DATE:
	case MTP_TIME:
	case MTP_DTTM:
		if(pdsu->commont.valid)
		{
			memcpy(&pOutData[outlen],pdsu->commont.data,pdsu->commont.len);
			outlen += pdsu->commont.len;
		}
		else
		{
			memset(&pOutData[outlen],0xFF,pdsu->commont.len);
			outlen += pdsu->commont.len;
		}
		break;
	case MTP_METSTAT:
		outlen = csg_build_gybuf_metstatus(pdsu,pOutData);
		break;
	case MTP_VHG:
		outlen = csg_build_gybuf_volsta(pdsu,pOutData);
		break;
	case MTP_MM_CUR:
	case MTP_MM_PWR:
		outlen = csg_build_gybuf_mm_current(pdsu,pOutData);
		break;
	case MTP_MM_PF:
		outlen = csg_build_gybuf_mm_factor(pdsu,pOutData);
		break;
	case MTP_UB_CUR:
	case MTP_UB_VOL:
		outlen = csg_build_gybuf_unbal_sta(pdsu,pOutData);
		break;
	case MTP_DUB_CUR:
		outlen = csg_build_gybuf_frz_unbal_cur(pdsu,pOutData);
		break;
	case MTP_DUB_VOL:
	case MTP_MUB_VOL:
		outlen = csg_build_gybuf_frz_unbal_vol(datatype,pdsu,pOutData);
		break;
	case MTP_MM_CUR_EX:
		outlen = csg_build_gybuf_mm_current_ex(pdsu,pOutData);
		break;
	case MTP_DUB_CUR_EX:
		outlen = csg_build_gybuf_frz_unbal_cur_ex(pdsu,pOutData);
		break;
	case MTP_FREQ_STAT:
		outlen = csg_build_gybuf_freq_stat(pdsu,pOutData);
		break;
	case MTP_ABER_STAT:
		outlen = csg_build_gybuf_aber_stat(pdsu,pOutData);
		break;
	case MTP_FLICK_STAT:
		csg_build_gybuf_flick_vol(pdsu,pOutData);
		break;
	case MTP_FLUC_STAT:
		csg_build_gybuf_fluc_vol(pdsu,pOutData);
		break;
	case MTP_ABER_STAT_EX:
		csg_build_gybuf_aber_stat_ex(pdsu,pOutData);
		break;
	case MTP_QUALITY_STAT:
		csg_build_gybuf_quality_stat(pdsu,pOutData);
		break;
	case MTP_DX_STAT:
		csg_build_gybuf_dx_stat(pdsu,pOutData);
		break;
	case MTP_SYL_STAT:
		csg_build_gybuf_syl_stat(pdsu,pOutData);
		break;
	case MTP_MINCUR_STAT:
		csg_build_gybuf_min_stat(pdsu,pOutData);
		break;
	case MTP_GY:
		if(pdsu->commont.valid)
		{//
			memcpy(pOutData,pdsu->commont.data,pdsu->commont.len);
			outlen = pdsu->commont.len;
		}
		break;
#ifdef	PV_CTRL
	case MTP_RR_VOL_PV://云南光伏
		for(i=0; i<12; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dvt_gf.validflag & (1<<i))
			{
				for(j=0; j<3; j++)
				{
					ndata = pdsu->dvt_gf.vol_val[i][j];
					if(ndata == 0xffff)
					{//需补齐空位
						memset(&pOutData[outlen],0xFF,2);
					}
					else
					{
						DataofDB2CSGBCD(sizeof(uint16),&pOutData[outlen],&ndata);
					}
					outlen += 2;
				}

			}
			else
			{
				memset(&pOutData[outlen],0xFF,6);
				outlen += 6;
			}
		}
		break;	
	case MTP_RR_CUR_PV:
		for(i=0; i<12; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dct_gf.validflag & (1<<i))
			{
				for(j=0; j<3; j++)
				{
					ndata = pdsu->dct_gf.curr_val[i][j];
					if(ndata == 0xffffffff)
					{
						memset(&pOutData[outlen],0xFF,3);
						outlen += 3;
					}
					else
					{
						ndata =  Long2CSGSignBcd(pdsu->dct_gf.curr_val[i][j],3,1,TRUE);
						pOutData[outlen++] = LLBYTE(ndata);
						pOutData[outlen++] = LHBYTE(ndata);
						pOutData[outlen++] = HLBYTE(ndata);
					}
				}
				
			}
			else
			{
				memset(&pOutData[outlen],0xFF,9);
				outlen += 9;
			}
		}
		break;
	case MTP_RR_PWR_PV:
		for(i=0; i<12; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dpt_gf.validflag & (1<<i))
			{
				for(j=0; j<4; j++)
				{
					ndata = pdsu->dpt_gf.pwr_val[i][j];
					if(ndata == 0xffffffff)
					{
						memset(&pOutData[outlen],0xFF,4);
						outlen += 4;
					}
					else
					{
						ndata =  Long2CSGSignBcd(pdsu->dpt_gf.pwr_val[i][j],4,1,TRUE);
						pOutData[outlen++] = LLBYTE(ndata);
						pOutData[outlen++] = LHBYTE(ndata);
						pOutData[outlen++] = HLBYTE(ndata);
						pOutData[outlen++] = HHBYTE(ndata);
					}

				}
			}
			else
			{
				memset(&pOutData[outlen],0xFF,16);
				outlen += 16;
			}
		}
		break;
	case MTP_RR_PF_PV:
		for(i=0; i<12; i++)
		{
			if( !(flag & (1<<i)) )
				continue;
			if(pdsu->dft_gf.validflag & (1<<i))
			{
				for(j=0; j<4; j++)
				{
					ndata = pdsu->dft_gf.factor_val[i][j];
					if(ndata == 0xffff)
					{
						memset(&pOutData[outlen],0xFF,2);
						outlen += 2;
					}
					else
					{
						ndata =  Long2CSGSignBcd(pdsu->dft_gf.factor_val[i][j],2,1,TRUE);
						pOutData[outlen++] = LLBYTE(ndata);
						pOutData[outlen++] = LHBYTE(ndata);
					}
				}
				
			}
			else
			{
				memset(&pOutData[outlen],0xFF,8);
				outlen += 8;
			}
		}
		break;
#endif
	case MTP_EC_DD:
		csg_build_gybuf_EC_DayDD(pdsu, pOutData);
		break;
	case MTP_LOADIDF://负荷辨识
		csg_build_gybuf_LoadIDF(pdsu, pOutData);
		break;
	}	
	return outlen;
 }

 static void csg_octstr_len(uint8 type,uint16 datalen,HPARA hData)
 {
	 DATA_SET_UNION *pdsu=(DATA_SET_UNION*)hData;

	 if(type == MTP_GY)
	 {
		 uint8 unitLen,len;

		 if(pdsu->commont.valid == 0)
			 return;
		 unitLen = HIBYTE(datalen);
		 len = LOBYTE(datalen);

		 if(unitLen == 0xFF)
		 {//全部采用下行报文
			 SetAttachSize(pdsu->commont.len);
		 }
		 else if(unitLen != 0)
		 {//只采用结构数量,len已做为基础长度，此处需要减掉
			SetAttachSize(pdsu->commont.len-len);
		 }
	 }
 }

 ///////////////////////////////////////////////////////////////
 //	函 数 名 : GetFrzData
 //	函数功能 : 获取冻结数据
 //	返 回 值 : BOOL
 //	参数说明 : [IN]cType - 冻结类型
 //          : [IN]datatype - 数据类型
 //          : [IN]wMPNo - 测量点号
 //          : [IN]dwPoint - 数据标识
 //          : [IN]pTQuery - 查询时间
 //          : [OUT]pDaata - 数据区
///////////////////////////////////////////////////////////////
static BOOL GetFrzData(char cType,uint8 datatype,uint16 dataLen,uint16 wMPNo,uint32 dwPoint,TTime *pTQuery,uint8 *pData,uint16 wReportTask)
{
	BOOL bRc=FALSE;
	uint32 dwID;
//	int32 nYC;
	DATA_SET_UNION uDataSet;
	uint8 idindex = 0;
	uint8 bsign = 0;

	idindex = sys_GetBlockDataIdAndIndex(dwPoint,&dwID);
	bsign = IsExistSignBit(dwID);
	if (cType == 'D')
	{//日
		if(dwPoint == 0xE1006000)
		{//电表相位信息
			memset(pData,0,sizeof(TCSG_E1006000));
			bRc = mpReadPhaseDData(wMPNo,pTQuery,&pData[0],&pData[1]);
			return bRc;
		}
		else if(dwPoint == 0xE1006001)
		{//台区信息
			bRc = bGetMPAreaSta(wMPNo,pData);
			return bRc;
		}
		else if(dwPoint == 0xE1006002)
		{//应属台区主节点MAC地址
			bRc = bGetMPAreaBelone(wMPNo,pData);
			return bRc;
		}
		else if(dwID == 0xE1009FFF)
		{
			pData[0] = 0;
			pData[1] = 0;
			pData[2] = 0;
			pData[3] = 0;//表示采集电能表冻结数据生成终端日数据
			return TRUE;
		}
		else if(dwID == 0xE100806C) //日冻结时间（上行标识转成下行标识）
			dwID = 0x05060001;
		else if((HHBYTE(dwPoint)) == 0xE4)//分相冻结
		{
			if(wMPNo == 0)
				dwID = MDW(0xE4,HLBYTE(dwPoint),0,0);//交采
			else
				dwID = MDW(0,HLBYTE(dwPoint),0,0);//组成下行分相存储标识
		}
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		bRc = mpReadDData(wMPNo,datatype,pTQuery,dwID,(HPARA)&uDataSet);
		csg_structdata_2_gybuf(datatype,idindex,bsign,(HPARA)&uDataSet,pData);
		return bRc;
	}
	if (cType == 'M')
	{//月
		if(dwID == 0xE100DFFF)
		{
			pData[0] = 0;
			pData[1] = 0;
			pData[2] = 0;
			pData[3] = 0;//表示采集电能表冻结数据生成终端月数据
			return TRUE;
		}
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		bRc = mpReadMData(wMPNo,datatype,pTQuery,dwID,(HPARA)&uDataSet);
		csg_structdata_2_gybuf(datatype,idindex,bsign,(HPARA)&uDataSet,pData);
		return bRc;
	}
	if (cType == 'Q')
	{//曲线数据
		if(dwPoint ==0x02800002)
		{//频率
			//bRc =  mpReadHData(wMPNo,MTP_AI,pTQuery,29,(uint32 *)&nYC);
		}
		else if (dwID == 0x06E80102) //小时冻结负荷辨识数据
			dwID = 0x06E80101;
		else if (dwID == 0x06E80002) //分钟冻结负荷辨识数据
			dwID = 0x06E80001;
		if (bRc)
		{
// 			dwTmp = (uint32)(nYC/10);
// 			DataofDB2CSGBCD(sizeof(uint16),pData,&dwTmp);
// 			return TRUE;
		}
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		bRc = mpReadCurvData(wMPNo,datatype,pTQuery,dwID,(HPARA)&uDataSet);
#ifdef FUNC_CURVE_REPORT
		if(wReportTask)
			saveCurveStatus(wReportTask,wMPNo,dwPoint,Time2Min(pTQuery),bRc);
#endif
		csg_structdata_2_gybuf(datatype,idindex,bsign,(HPARA)&uDataSet,pData);
	}
	if(cType == 'q')//负荷曲线
	{
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		bRc = mpReadCurvData(wMPNo,datatype,pTQuery,dwID,(HPARA)&uDataSet);
#ifdef FUNC_CURVE_REPORT
		if(wReportTask)
			saveCurveStatus(wReportTask,wMPNo,dwPoint,Time2Min(pTQuery),bRc);
#endif
		csg_structdata_2_gybuf(datatype,idindex,bsign,(HPARA)&uDataSet,pData);
		return TRUE;//读不到要求回复FF
	}
	if(cType == 'R')//实时转成曲线
	{
		if(dwPoint == 0xE1800015)//信号强度
		{
			bRc	= GetSysSignal(pData);
			return bRc;
		}
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		bRc = mpReadCurvData(wMPNo,datatype,pTQuery,dwID,(HPARA)&uDataSet);
		csg_structdata_2_gybuf(datatype,idindex,bsign,(HPARA)&uDataSet,pData);
#if defined(FUNC_FLEXIBLE_CTRL) || defined(FUNC_VPP)
		csg_octstr_len(datatype,dataLen,(HPARA)&uDataSet);
#endif
		return bRc;
	}
	return bRc;
}


BOOL LoopGetDataByTime(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn,TCSG_DATA_SHELL_BASE *pShBaseUp,TCSG_LoopInfo *pLoopInfo)
{
	uint16 wPn;							//测量点总个数
	TTime	 tDwnS,tDwnE,tQuery,TimeUp;		//下行报文的开始时间和结束时间，以及查询的数据时间戳,数据库和上报用时间戳
	uint32   dwSMins,dwEMins,dwSMinsEx,dwEMinsEx;			//下行报文中的开始时间和结束时间分钟数									//用于判断的DI
	uint32	dwCurDI;					//加上数据集子项后的DI
	TCSG_DateTimeYYMDHM		 *pUpDTTime;//时间（已经转换）用于查询
#ifdef CSG_AFN12_TIMESTAMP
#if(FALSE)
	TCSG_DateTimeYMDHm		  *pUpReportT;//时间用于上报
#else
	TCSG_DateTimeYMDHM_Positive *pUpReportT;
#endif
#endif
	BOOL bRc = FALSE,bAlign;
	uint16 wErrCnt = 0;
	uint8 byClass = 0;		//BIT0日冻结、BIT1月冻结、0曲线
	TSize_dataset sds;

	CHECKPTR( pShBaseUp ,FALSE);
	CHECKPTR(pLoopInfo,FALSE);

	CSG_DTToTimeYYMDHm(&pLoopInfo->pDTFiled->StartTime,&tDwnS,TD12);
	dwSMinsEx = Time2Min(&tDwnS);
	CSG_DTToTimeYYMDHm(&pLoopInfo->pDTFiled->Deadline,&tDwnE,TD12);
	dwEMinsEx = Time2Min(&tDwnE);
	if(dwSMinsEx >= dwEMinsEx)
	{
		return FALSE;
	}
	//将查询时间指向下行报文的开始时间;
	for(wPn = 0 ; wPn < pLoopInfo->wMPCnt; wPn++)
	{
		if (AT_AFN_0D == pLoopInfo->at)
		{//此处可能分帧
			AddUnitID( pAfnBaseDwn, pShBaseUp,pLoopInfo->tmpDI, pLoopInfo->pnArray[wPn],GetAfn0DDISize( pShBaseUp, pLoopInfo->tmpDI));
			MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
		}
		tQuery = tDwnS;
		dwSMins = dwSMinsEx;
		dwEMins = dwEMinsEx;
		//将时间点规整为与数据密度相同的点;
		bAlign = AlignTimeByDDE(&tQuery,dwSMins,dwEMins,pLoopInfo->pDTFiled->byDataDensity,pLoopInfo->at);
		while(dwSMins < dwEMins)
		{
			{
				uint32 dataId;

				sys_GetBlockDataIdAndIndex(pLoopInfo->tmpDI,&dataId);
				if(dataId == 0xE100806C) //日冻结时间
					dataId = 0x05060001;
				else if((HHBYTE(dataId)) == 0xE4)//分相冻结
				{
					if(pLoopInfo->pnArray[wPn] == 0)
						dataId = MDW(0xE4,HLBYTE(dataId),0,0);//交采
					else//电表
						dataId = MDW(0,HLBYTE(dataId),0,0);//组成下行分相存储标识
				}
				else if (dataId == 0x06E80102) //小时冻结负荷辨识数据
					dataId = 0x06E80101;
				else if (dataId == 0x06E80002) //分钟冻结负荷辨识数据
					dataId = 0x06E80001;
				if(!cache_checkIn(pLoopInfo->pnArray[wPn],(uint8)pLoopInfo->at,dataId,dwSMins*60))
				{//数据不在缓冲区内
					readRecord(pLoopInfo->pnArray[wPn],dwSMins*60,dwEMins*60,(uint8)pLoopInfo->at,dataId,2,0);
				}
			}
			if (bAlign||(pLoopInfo->at != AT_AFN_0D))
			{
				if (AT_AFN_0D == pLoopInfo->at)
				{
					if (!CSGBufIsEnough(pShBaseUp,GetAfn0DDISize( pShBaseUp, pLoopInfo->tmpDI)))
					{
						StartNewFrame(pAfnBaseDwn,pShBaseUp);
						*(TCSG_DATA_UNIT_ID*)Data( pShBaseUp ) = GetDataUnitID(pLoopInfo->tmpDI, pLoopInfo->pnArray[wPn]);
						MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
					}
				}
				else if (pLoopInfo->combinType == PNDI)
				{/*
					if(!CSGBufIsEnough(pShBaseUp,GetAfn0DDISize(NULL,pLoopInfo->dwNeedArrySize)))
					{//分帧前先把数据组数调整好:
						SetSelfTaskDataArr(pShBaseUp,pLoopInfo->wCurFrameSelfCnt);											//先修改当前组
						StartNewFrame(pAfnBaseDwn,pShBaseUp);																//切换到下一帧
						*(TCSG_DATA_UNIT_ID*)Data( pShBaseUp ) = GetDataUnitID(pLoopInfo->dwTaskNo,0);						//信息点和任务号
						MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
						SetSelfDesDataHead(pShBaseUp,pLoopInfo->wNextFrameSelfCnt);											//下一帧的任务类型和数据组数
						*(TCSG_DATA_UNIT_ID*)Data( pShBaseUp ) = GetDataUnitID(pLoopInfo->tmpDI, pLoopInfo->pnArray[wPn]);	//当前帧第一个信息点和数据标识
						MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
					}
					else
					{
						*(TCSG_DATA_UNIT_ID*)Data( pShBaseUp ) = GetDataUnitID(pLoopInfo->tmpDI, pLoopInfo->pnArray[wPn]);
						MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
					} */
				}
				else
				{/*
					//任务数据格式
					if(!CSGBufIsEnough(pShBaseUp,GetAfn0DDISize(NULL,pLoopInfo->tmpDI)))
					{//缓冲区满
						StartNewFrame(pAfnBaseDwn,pShBaseUp);
						*(TCSG_DATA_UNIT_ID*)Data( pShBaseUp ) = GetDataUnitID(pLoopInfo->dwTaskNo,0);		//信息点任务任务号
						MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
						SetTaskDataHead(pShBaseUp);
						SetDataUnitID((TCSG_DATA_UNIT_ID*)(Data(pShBaseUp)),0,pLoopInfo->pnArray[wPn]);		//实际只设置了测量点
						MoveNext(pShBaseUp,ATE_DA,0);
					} */
				}
				if (HaveRate(pLoopInfo->tmpDI))
				{//费率个数的添加
					//F查询费率个数
					*(uint8*)Data(pShBaseUp) = 0x04;
					MoveNext( pShBaseUp, ATE_RATECNT, 0 );
				}
				wErrCnt = 0;
                dwCurDI = pLoopInfo->tmpDI;
				bRc = sys_afn0d_GetDataIdInfo(dwCurDI,&sds);
				if(bRc)
				{
					if(sds.frz_type == 'D')
						byClass = BIT0;
					else if(sds.frz_type == 'M')
						byClass = BIT1;
					bRc	= GetFrzData(sds.frz_type,sds.data_type,sds.data_size,pLoopInfo->pnArray[wPn],dwCurDI,&tQuery,Data(pShBaseUp),0);
				}
				MoveNext( pShBaseUp, AT_AFN_0D, dwCurDI );//上行帧滚动
				if(!bRc)
				{
					wErrCnt++;
				}
				if(pLoopInfo->combinType == PNDI)
				{
					if (pLoopInfo->at == AT_AFN_12)
					{
						pUpReportT = (TCSG_DateTimeYMDHM_Positive*)Data(pShBaseUp);
						CSG_DTToTimeYMDHM_Positive(pUpReportT,&tQuery,TD21);
						MoveNext(pShBaseUp,ATE_DTYMDHM,0);
					}
					if (pLoopInfo->at == AT_AFN_0D)
					{
						pUpDTTime = (TCSG_DateTimeYYMDHM*)Data(pShBaseUp);
						TimeUp = tQuery;
						CSG_DTToTimeYYMDHm(pUpDTTime,&TimeUp,TD21);
						MoveNext(pShBaseUp,ATE_DTIME,0);
					}
				}
			}//(if( bAlign))//只有时间规整成功的情况下才能进行数据查询等操作。
			IncTime(&tQuery,pLoopInfo->pDTFiled,byClass);
			dwSMins = Time2Min(&tQuery);
		}//while(dwSMins <= dwEMins);
		if (NoData(pShBaseUp))
		{
			return FALSE;
		}
	}//for(wPn);
	return TRUE;
}

static BOOL _GetTaskData(uint16 wReportTask,uint16 wPn,uint32 dwDI,TTime *pTime,TCSG_DATA_SHELL_BASE *pShBaseUp)
{
BOOL bRc;
uint8 *pData = NULL;
TSize_dataset sds;

	bRc = FALSE;
	pData = Data(pShBaseUp);

	//1、通过 AT_AFN_0A 读取的数据单独处理
	if ((dwDI == 0xE080040F) || (dwDI == 0xE08004FF))
		bRc = mpReadAssetData(wPn,pTime,pData);
	else if(dwDI == 0xE1800032)
	{//终端应用列表
		TCSG_E1800032 *p = (TCSG_E1800032 *)pData;

		if(wPn == 0)
		{
			if(getAppInfo((uint8 *)p,0))
				SetAttachSize(Bcd2Bin(p->num)*sizeof(TCSGAppInfo));
			bRc = TRUE;
		}
	}
    else
	{//2、通过 AT_AFN_0C / AT_AFN_0D 读取的数据统一处理
		bRc = sys_afn0d_GetDataIdInfo(dwDI,&sds);
		if(bRc)
		{
			bRc	= GetFrzData(sds.frz_type,sds.data_type,sds.data_size,wPn,dwDI,pTime,pData,wReportTask);
		}
	}
	MoveNext(pShBaseUp,AT_AFN_0D,dwDI);
	return bRc;
}

/* 普通查询和补报取数不修改正常上报的失败记录。 */
BOOL GetTaskData(uint16 wPn,uint32 dwDI,TTime *pTime,TCSG_DATA_SHELL_BASE *pShBaseUp)
{
	return _GetTaskData(0,wPn,dwDI,pTime,pShBaseUp);
}

BOOL GetTaskReportData(uint16 wTaskNo,uint16 wPn,uint32 dwDI,TTime *pTime,TCSG_DATA_SHELL_BASE *pShBaseUp)
{
	return _GetTaskData(wTaskNo,wPn,dwDI,pTime,pShBaseUp);
}

void mpReadAreaResult(uint32 dwDI,uint8 byFrameNo,TCSG_DATA_SHELL_BASE *pShBaseUp)
{
IdaResult_T *pIda = pGetIdaResult();
uint8 *pData = NULL;
uint32 dwLen;
uint16 wNum;

	pData = Data(pShBaseUp);
	if(dwDI == 0xE1800034)//本台区识别结果
	{
		uint8 *pTmp = (uint8*)pData;
		uint8 byNo=0;
		uint16 wResultNum = GetAreaResultNum_L();
		
		byNo = wResultNum/100;
		wNum = wResultNum%100;
		if(wNum)
			byNo += 1;
		if(byNo==(byFrameNo+1))
		{
			wNum = (uint16)(wResultNum-byFrameNo*100);
			pTmp[0] = LOBYTE(WBin2Bcd(wNum));
			pTmp[1] = HIBYTE(WBin2Bcd(wNum));
			dwLen = (uint32)(sizeof(TAreaResult_L)*wNum);
			memcpy(&pTmp[2],&pIda->ida_result_l.AreaResult[100*byFrameNo],dwLen);
		}
		else
		{
			pTmp[0] = 0;
			pTmp[1] = 0x01;
			dwLen = (uint32)(sizeof(TAreaResult_L)*100);
			memcpy(&pTmp[2],&pIda->ida_result_l.AreaResult[100*byFrameNo],dwLen);
		}
	}
	else//非本台区识别结果
	{
		uint16 wI;
		uint8 byNo=0;
		uint8 *pTmp = (uint8*)pData;
		uint16 wResultNum = GetAreaResultNum_N();
		
		byNo = wResultNum/60;
		wNum = wResultNum%60;
		if(wNum)
			byNo += 1;
		if(byNo==(byFrameNo+1))
		{
			wNum  = (uint16)(wResultNum-byFrameNo*60);
			pTmp[0] = LOBYTE(WBin2Bcd(wNum));
			pTmp[1] = HIBYTE(WBin2Bcd(wNum));
			dwLen = wNum*12;
			for(wI=0;wI<wNum;wI++)
				memcpy(&pTmp[wI*12+2],&pIda->ida_result_n.AreaResult[wI+(60*byFrameNo)],12);
		}
		else
		{
			wNum = 60;
			pTmp[0] = LOBYTE(WBin2Bcd(wNum));
			pTmp[1] = HIBYTE(WBin2Bcd(wNum));
			dwLen = wNum*12;
			for(wI=0;wI<wNum;wI++)
				memcpy(&pTmp[wI*12+2],&pIda->ida_result_n.AreaResult[wI+(60*byFrameNo)],12);
		}
	}
	SetAttachSize(dwLen);
}

//#endif
