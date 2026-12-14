///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019AFN0C.c
//	文件功能 : 读当前数据
//	作    者 : WANG.KC && YBJ
//	创建时间 : 2024.8.12
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
#include "app_base.h"
#include "SdataCenter.h"
#include "Smapmanager.h"
#include "csgFunc.h"
#include "module.h"
#include "transproxy.h"
#include "../../protocol/MDLT645/MCSG645.h"
#ifdef FUNC_VPP
#include "../../protocol/VPP645/VPP645.h"
#endif // FUNC_VPP
extern uint16 ykJumpStatus(uint8 type);
extern BOOL getAreaDiscernSta(uint8 *pData);
extern BOOL bGetNodePhaseInfo(uint16 wNo,uint8 *pData);
extern BOOL bGetMPAreaSta(uint16 wNo,uint8 *pData);
extern BOOL bGetMPAreaBelone(uint16 wNo,uint8 *pData);
extern BOOL mpCSGReadAIEx(uint16 wMPNo,uint32 dwNo,uint32 *pdwAI);
extern BOOL ctrlReadLeftDD(DLONG *pnLeftDD);
extern BOOL mpReadRealData(uint16 wMPNo,uint8 byType,uint32 dwID,HPARA hData);
extern BOOL dualchan_getData(uint8 index,uint8 id,uint32 *data);
extern BOOL check_cerFileExit(void);
#ifdef FUNC_FLEXIBLE_CTRL
extern uint32 flexible_getPower(void);
extern void flexible_getReanPower(void);
extern BOOL flexible_checkDev(uint16 mpno);
#endif
extern uint16 dualchan_getMpno(uint8 index);
extern BOOL getMetDiffTime(uint16 mpno,uint32 *sendTime,uint32 *revTime,uint32 *metTime);
extern void dealMetDiffTime(uint32 sendTime,uint32 revTime,uint32 metTime,uint32 *diffTime,uint8 *valid);
extern BOOL JC_GetOtherStaData(uint8 byType, uint8 byNo, uint8* pData);

#ifdef FUNC_LVTS
extern FZSta FzStatus;
extern FZData FzDatas;
extern BOOL push_FzGetRealData(uint16 mpno,uint32 dwDI,uint32 dwMaxDelay);
#endif


#define MAX_DINUM			16				//组合抄读最大支持数据标识个数

const TSize_dataset  csg_afnc_size_dataset[]={
    //C.1、终端特有数据
	{0xE1800001,0xE1800001,0,'R',MTP_NUL,sizeof(TCSG_E1800001)},                     //终端状态字
	{0xE1800002,0xE1800002,0,'R',MTP_NUL,sizeof(TCSG_E1800002)},                     //最大脉冲量路数
	{0xE1800003,0xE1800003,0,'R',MTP_NUL,sizeof(TCSG_E1800003)},                     //串行通信端口数量
	{0xE1800004,0xE1800004,0,'R',MTP_NUL,sizeof(TCSG_E1800004)},                     //支持最大测量点数
	{0xE1800005,0xE1800005,0,'R',MTP_NUL,sizeof(TCSG_E1800005)},                     //测量点总数
	{0xE1800006,0xE1800006,0,'R',MTP_NUL,sizeof(TCSG_E1800006)},                     //终端普通用户表总数
	{0xE1800007,0xE1800007,0,'R',MTP_NUL,sizeof(TCSG_E1800007)},                     //终端多功能表总数
	{0xE1800008,0xE1800008,0,'R',MTP_NUL,sizeof(TCSG_E1800008)},                     //终端重点户电能表总数
	{0xE1800009,0xE1800009,0,'R',MTP_NUL,sizeof(TCSG_E1800009)},                     //终端抄表状态信息
	{0xE1800010,0xE1800010,0,'R',MTP_NUL,sizeof(TCSG_E1800010)},                     //本日线损率
	{0xE1800011,0xE1800011,0,'R',MTP_NUL,sizeof(TCSG_E1800011)},                     //(当前)日通信流量
	{0xE1800012,0xE1800012,0,'R',MTP_GY, sizeof(TCSG_E1800012)},                     //(冻结)日通信流量
	{0xE1800013,0xE1800013,0,'R',MTP_NUL,sizeof(TCSG_E1800013)},                     //(当前)月通信流量
	{0xE1800014,0xE1800014,0,'R',MTP_GY, sizeof(TCSG_E1800014)},                     //(冻结)月通信流量
	{0xE1800015,0xE1800015,0,'R',MTP_NUL,sizeof(TCSG_E1800015)},                     //信号强度(0~31)
	{0xE1800016,0xE1800016,0,'R',MTP_NUL,sizeof(TCSG_E1800016)},                     //(当前)月终端复位次数
	{0xE1800017,0xE1800017,0,'R',MTP_NUL,sizeof(TCSG_E1800017)},                     //(冻结)月终端复位次数
	{0xE1800018,0xE1800018,0,'R',MTP_NUL,sizeof(TCSG_E1800018)},                     //本地通信模块程序版本号
	{0xE180001C,0xE1800020,0,'R',MTP_NUL,sizeof(TCSG_E180001C)},
	{0xE1800020,0xE1800020,0,'R',MTP_NUL,sizeof(TCSG_E1800020)},                     //重点户测量点
	{0xE1800021,0xE1800021,0,'R',MTP_NUL,sizeof(TCSG_E1800021)},                     //测量点参数MD5校验码
	{0xE1800022,0xE1800022,0,'R',MTP_NUL,sizeof(uint32)},                            //拓扑关系摘要信息
	{0xE1800023,0xE1800023,0,'R',MTP_NUL,sizeof(TCSG_E1800023)},                     //拓扑关系详细信息
	{0xE1800026,0xE1800026,0,'R',MTP_NUL,sizeof(TCSG_E1800026)},                     //搜表结果
	{0xE1800030,0xE1800030,0,'R',MTP_NUL,sizeof(TCSG_E1800030)},                     //系统运行信息
	{0xE1800031,0xE1800031,0,'R',MTP_NUL,sizeof(TCSG_E1800031)},                     //内存-磁盘使用量
	{0xE1800032,0xE1800032,0,'R',MTP_NUL,sizeof(TCSG_E1800032)},                     //终端APP列表信息
	{0xE1800033,0xE1800033,0,'R',MTP_NUL,sizeof(TCSG_E1800033)},                     //台区户变关系识别状态
	{0xE1800034,0xE1800034,0,'R',MTP_NUL,sizeof(TCSG_E1800034)},                     //台区户变关系识别结果
	{0xE1800035,0xE1800035,0,'R',MTP_NUL,sizeof(TCSG_E1800035)},                     //非本台区户变关系识别结果
	{0xE1800036,0xE1800036,0,'R',MTP_NUL,sizeof(TCSG_E1800036)},                     //多余节点搜表识别结果
//	{0xE1800040,0xE1800040,0,'R',MTP_NUL,sizeof(TCSG_E1800040)},                     //终端需量计量参数
	{0xE1800050,0xE1800050,0,'R',MTP_NUL,sizeof(TCSG_E1800050)},                     //负荷控制回路断线检测结果
	{0xE1800051,0xE1800051,0,'R',MTP_NUL,sizeof(TCSG_E1800051)},                     //负荷控制状态字
	{0xE1800060,0xE1800060,0,'R',MTP_NUL,sizeof(TCSG_E1800060)},                     //分钟级采集本轮用时

	{0xE1800101,0xE1800101,0,'R',MTP_NUL,sizeof(TCSG_E1800101)},                     //终端mac地址
	{0xE1800102,0xE1800102,0,'R',MTP_NUL,sizeof(TCSG_E1800102)},					 //远程通信模块信息

    //C.2、测量点当前数据
    {0x00000000,0x00003F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0000FF00,0x0000FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前)组合有功电能数据块
	{0x00010000,0x00013F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0001FF00,0x0001FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前)正向有功电能数据块
	{0x00020000,0x00023F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0002FF00,0x0002FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前)反向有功电能数据块
	{0x00030000,0x00033F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0003FF00,0x0003FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前)组合无功1电能数据块
	{0x00040000,0x00043F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0004FF00,0x0004FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前)组合无功2电能数据块
	{0x00050000,0x00053F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0005FF00,0x0005FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前) 第一象限无功电数据块
	{0x00060000,0x00063F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0006FF00,0x0006FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前) 第二象限无功电数据块
	{0x00070000,0x00073F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0007FF00,0x0007FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前) 第三象限无功电数据块
	{0x00080000,0x00083F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0008FF00,0x0008FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前) 第四象限无功电数据块
	{0x00090000,0x00093F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x0009FF00,0x0009FF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前) 正向视在电数据块
	{0x000A0000,0x000A3F00,1,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x000AFF00,0x000AFF00,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI) * OOP_FULL_RATES},    //(当前) 反向视在电数据块
	{0x000B0000,0x000B0000,0,'R',MTP_CI ,sizeof(uint32)},                            //当前结算周期组合有功总累计用电量
	{0x000C0000,0x000C0000,0,'R',MTP_CI ,sizeof(uint32)},                            //当前月度组合有功总累计用电量
	{0x000D0000,0x000D0000,0,'R',MTP_CI ,sizeof(uint32) * 2},                        //当前日期时间+累计用电量
	{0x00500000,0x00500000,0,'R',MTP_HCI,sizeof(TCSG_HPCI)},                         //当前月度组合有功总精确用电量
	{0x00600000,0x00603F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0060FF00,0x0060FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)正向有功精确电能数据块
	{0x00610000,0x00613F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0061FF00,0x0061FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)反向有功精确电能数据块
	{0x00620000,0x00623F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0062FF00,0x0062FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)组合无功1精确电能数据块
	{0x00630000,0x00633F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0063FF00,0x0063FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)组合无功2精确电能数据块
	{0x00640000,0x00643F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0064FF00,0x0064FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)第一象限无功精确电能数据块
	{0x00650000,0x00653F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0065FF00,0x0065FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)第二象限无功精确电能数据块
	{0x00660000,0x00663F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0066FF00,0x0066FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)第三象限无功精确电能数据块
	{0x00670000,0x00673F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0067FF00,0x0067FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)第四象限无功精确电能数据块
	{0x00680000,0x00683F00,1,'R',MTP_HCI,sizeof(TCSG_HPCI)},
	{0x0068FF00,0x0068FF00,0,'R',MTP_HCI,sizeof(TCSG_HPCI) * OOP_FULL_RATES},        //(当前)组合有功精确电能数据块
	{0x00710000,0x00780000,0,'R',MTP_HCI,sizeof(TCSG_HPCI)},                         //(当前)......总精确电能数据块
	{0x00800000,0x00860000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},
	{0x00900100,0x00900100,0,'R',MTP_CI ,sizeof(uint32)},                            //（当前）剩余电量
	{0x00900101,0x00900101,0,'R',MTP_CI ,sizeof(uint32)},                            //（当前）透支电量
	{0x00900200,0x00900200,0,'R',MTP_CI ,sizeof(uint32)},                            //（当前）剩余金额
	{0x00900201,0x00900201,0,'R',MTP_CI ,sizeof(uint32)},                            //（当前）透支金额
	{0x00150000,0x001E0000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},                     //(当前)A相电能...
	{0x00940000,0x009A0000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},                     //(当前)A相电能...
	{0x00290000,0x00320000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},                     //(当前)B相电能...
	{0x00A80000,0x00AE0000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},                     //(当前)B相电能...
	{0x003D0000,0x00460000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},                     //(当前)C相电能...
	{0x00BC0000,0x00BE0000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},                     //(当前)C相电能...
	{0x00C00000,0x00C30000,0,'R',MTP_CI ,sizeof(TCSG_NORMALCI)},                     //(当前)C相电能...
	{0x01010000,0x01013F00,1,'R',MTP_XL ,sizeof(TCSG_XLFL)},
	{0x0101FF00,0x0101FF00,0,'R',MTP_XL ,sizeof(TCSG_XLFL) * OOP_FULL_RATES},        //(当前)正向有功最大需量及发生时间数据块
	{0x01020000,0x01023F00,1,'R',MTP_XL ,sizeof(TCSG_XLFL)},
	{0x0102FF00,0x0102FF00,0,'R',MTP_XL ,sizeof(TCSG_XLFL) * OOP_FULL_RATES},        //(当前)反向有功最大需量及发生时间数据块
	{0x01030000,0x01033F00,1,'R',MTP_XL ,sizeof(TCSG_XLFL)},
	{0x0103FF00,0x0103FF00,0,'R',MTP_XL ,sizeof(TCSG_XLFL) * OOP_FULL_RATES},        //(当前)组合无功1最大需量及发生时间数据块
	{0x01040000,0x01043F00,1,'R',MTP_XL ,sizeof(TCSG_XLFL)},
	{0x0104FF00,0x0104FF00,0,'R',MTP_XL ,sizeof(TCSG_XLFL) * OOP_FULL_RATES},        //(当前)组合无功2最大需量及发生时间数据块
	{0x02010100,0x02010900,1,'R',MTP_RR_VOL,sizeof(uint16)},
	{0x0201FF00,0x0201FF00,0,'R',MTP_RR_VOL,sizeof(uint16) * 9},                     //电压数据块
	{0x02020100,0x02020600,1,'R',MTP_RR_CUR,sizeof(T3Bytes)},
	{0x0202FF00,0x0202FF00,0,'R',MTP_RR_CUR,sizeof(T3Bytes) * 6},                    //电流数据块
	{0x02030000,0x02030300,1,'R',MTP_RR_PWR,sizeof(T3Bytes)},
	{0x0203FF00,0x0203FF00,0,'R',MTP_RR_PWR,sizeof(T3Bytes) * 4},                    //有功功率数据块
	{0x02040000,0x02040300,1,'R',MTP_RR_PWR,sizeof(T3Bytes)},
	{0x0204FF00,0x0204FF00,0,'R',MTP_RR_PWR,sizeof(T3Bytes) * 4},                    //无功功率数据块
	{0x02050000,0x02050300,1,'R',MTP_RR_PWR,sizeof(T3Bytes)},
	{0x0205FF00,0x0205FF00,0,'R',MTP_RR_PWR,sizeof(T3Bytes) * 4},                    //视在功率数据块
	{0x02060000,0x02060300,1,'R',MTP_RR_PF ,sizeof(uint16)},
	{0x0206FF00,0x0206FF00,0,'R',MTP_RR_PF ,sizeof(uint16) * 4},                     //功率因数数据块
	{0x02070100,0x02070600,1,'R',MTP_RR_ANG,sizeof(uint16)},
	{0x0207FF00,0x0207FF00,0,'R',MTP_RR_ANG,sizeof(uint16) * 6},                     //相角数据块
	{0x02080100,0x02080300,1,'R',MTP_NUL,sizeof(uint16)},
	{0x0208FF00,0x0208FF00,0,'R',MTP_NUL,sizeof(uint16) * 3},                        //电压波形失真度数据块
	{0x02090100,0x02090300,1,'R',MTP_NUL,sizeof(uint16)},
	{0x0209FF00,0x0209FF00,0,'R',MTP_NUL,sizeof(uint16) * 3},                        //电流波形失真度数据块
	{0x02800001,0x02800001,0,'R',MTP_RR_IN,sizeof(T3Bytes)},                         //零线电流
	{0x02800002,0x02800002,0,'R',MTP_RR_HZ,sizeof(uint16)},                          //电网频率
	{0x02800003,0x02800003,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //一分钟有功平均功率
	{0x02800004,0x02800004,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //当前有功需量
	{0x02800005,0x02800005,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //当前无功需量
	{0x02800006,0x02800006,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //当前视在需量
	{0x02800007,0x02800007,0,'R',MTP_GY,sizeof(uint16)},							 //表内温度
	{0x02800008,0x02800008,0,'R',MTP_NUL,sizeof(uint16)},                            //时钟电池电压（内部）
	{0x02800009,0x02800009,0,'R',MTP_NUL,sizeof(uint16)},                            //备用电池电压（外部）
	{0x0280000A,0x0280000A,0,'R',MTP_NUL,sizeof(uint32)},                            //内部电池工作时间
	{0x0280000B,0x0280000B,0,'R',MTP_NUL,sizeof(uint32)},                            //当前阶梯电价
	{0x0280000C,0x0280000C,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //零线有功功率---南网
	{0x0280000D,0x0280000D,0,'R',MTP_NUL,sizeof(uint16)},                            //零线功率因数
	{0x0280000E,0x0280000E,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //零线有功功率
	{0x0280000F,0x0280000F,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //相线电流
	{0x02800010,0x02800010,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //相线有功功率
	{0x02800020,0x02800020,0,'R',MTP_NUL,sizeof(uint16)},                            //相线功率因数
	{0x02800021,0x02800021,0,'R',MTP_NUL,sizeof(uint32)},                            //当前电价
	{0x02800022,0x02800022,0,'R',MTP_NUL,sizeof(uint32)},                            //当前费率电价
	{0x02800023,0x02800023,0,'R',MTP_NUL,sizeof(uint16)},                            //身份认证时效剩余时间
	{0x02800024,0x02800024,0,'R',MTP_NUL,sizeof(uint8)},                             //红外认证时效剩余时间
	{0x02800025,0x02800025,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //本月总电压合格时间
	{0x02800101,0x02800106,0,'R',MTP_NUL,sizeof(uint16)},                            //短时闪变-长时闪变
	{0x02800107,0x02800109,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //电压分量
	{0x0280010A,0x0280010A,0,'R',MTP_NUL,sizeof(uint16)},                            //电压负序不平衡度
	{0x0280010B,0x0280010D,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //电流分量
	{0x0280010E,0x0280010E,0,'R',MTP_NUL,sizeof(uint16)},                            //电流负序不平衡度
	{0x028001FF,0x028001FF,0,'R',MTP_NUL,sizeof(uint32)},                            //本数据块
	{0xE1000001,0xE1000001,0,'R',MTP_NUL,sizeof(uint32)},                            //有功电能表起始读数
	{0xE1000002,0xE1000002,0,'R',MTP_NUL,sizeof(uint32)},                            //无功电能表起始读数
	{0xE1000003,0xE1000003,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //电表常数(有功)
	{0xE1000004,0xE1000004,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //电表常数(无功)
	{0x020A0100,0x020A0100,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020A0102,0x020A0115,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020A01FF,0x020A01FF,0,'R',MTP_DXB,sizeof(uint16) * 21},                       //A相电压谐波含量数据块
	{0x020A0200,0x020A0200,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020A0202,0x020A0215,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020A02FF,0x020A02FF,0,'R',MTP_DXB,sizeof(uint16) * 21},                       //B相电压谐波含量数据块
	{0x020A0300,0x020A0300,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020A0302,0x020A0315,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020A03FF,0x020A03FF,0,'R',MTP_DXB,sizeof(uint16) * 21},                       //C相电压谐波含量数据块
	{0x020B0100,0x020B0100,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020B0102,0x020B0115,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020B01FF,0x020B01FF,0,'R',MTP_DXB,sizeof(uint16) * 21},                       //A相电流谐波含量数据块
	{0x020B0200,0x020B0200,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020B0202,0x020B0215,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020B02FF,0x020B02FF,0,'R',MTP_DXB,sizeof(uint16) * 21},                       //B相电流谐波含量数据块
	{0x020B0300,0x020B0300,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020B0302,0x020B0315,0,'R',MTP_DXB,sizeof(uint16)},
	{0x020B03FF,0x020B03FF,0,'R',MTP_DXB,sizeof(uint16) * 21},                       //C相电流谐波含量数据块

	{0x020C0100,0x020C0115,1,'R',MTP_XB_PWR,sizeof(T3Bytes)},						 //A相谐波有功功率
	{0x020C01FF,0x020C01FF,0,'R',MTP_XB_PWR,sizeof(T3Bytes) * 21},                   //A相谐波有功功率数据块
	{0x020C0200,0x020C0215,1,'R',MTP_XB_PWR,sizeof(T3Bytes)},						 //B相谐波有功功率
	{0x020C02FF,0x020C02FF,0,'R',MTP_XB_PWR,sizeof(T3Bytes) * 21},                   //B相谐波有功功率数据块
	{0x020C0300,0x020C0315,1,'R',MTP_XB_PWR,sizeof(T3Bytes)},						 //C相谐波有功功率
	{0x020C03FF,0x020C03FF,0,'R',MTP_XB_PWR,sizeof(T3Bytes) * 21},                   //C相谐波有功功率数据块
	{0x020C0400,0x020C0415,1,'R',MTP_XB_PWR,sizeof(T3Bytes)},					 	 //合相谐波有功功率
	{0x020C04FF,0x020C04FF,0,'R',MTP_XB_PWR,sizeof(T3Bytes) * 21},					 //合相谐波有功功率数据块

	{0x020D0102,0x020D0115,1,'R',MTP_XB_ANG,sizeof(uint16)},						 //A相谐波电压电流相角
	{0x020D01FF,0x020D01FF,0,'R',MTP_XB_ANG,sizeof(uint16) * 20},                    //A相谐波电压电流相角数据块
	{0x020D0202,0x020D0215,1,'R',MTP_XB_ANG,sizeof(uint16)},						 //B相谐波电压电流相角
	{0x020D02FF,0x020D02FF,0,'R',MTP_XB_ANG,sizeof(uint16) * 20},                    //B相谐波电压电流相角数据块
	{0x020D0302,0x020D0315,1,'R',MTP_XB_ANG,sizeof(uint16)},						 //C相谐波电压电流相角
	{0x020D03FF,0x020D03FF,0,'R',MTP_XB_ANG,sizeof(uint16) * 20},                    //C相谐波电压电流相角数据块

	{ 0x02E00002,0x02E00002,0,'R',MTP_GY,sizeof(uint8) },								//电瓶车充电标识
	{ 0x02E80002,0x02E80002,0,'R',MTP_GY,sizeof(uint8) },								//电瓶车充电标识-GD 

	{0x04000101,0x04000101,0,'R',MTP_DATE,sizeof(TCSG_DateTimeYMDW)},                //日期及星期
	{0x04000102,0x04000102,0,'R',MTP_TIME,sizeof(TCSG_CurTimeHmS)},                  //时间
	{0x04000108,0x04000108,0,'R',MTP_NUL,sizeof(TCSG_DateTimeYMDHM_Positive)},       //两套费率电价切换时间
	{0x04000109,0x04000109,0,'R',MTP_NUL,sizeof(TCSG_DateTimeYMDHM_Positive)},       //两套阶梯切换时间
	{0x0400010A,0x0400010A,0,'R',MTP_NUL,sizeof(TCSG_DateTimeYMDHM_Positive)},       //两套阶梯时区切换时间
	{0x0400010B,0x0400010B,0,'R',MTP_NUL,sizeof(TCSG_DateTimeYMDHM_Positive)},       //两套费控模式切换时间
	{0x0400010C,0x0400010C,0,'R',MTP_DTTM,sizeof(TCSG_DateTimeYMDWHMS)},              //日期、星期及时间
	{0x03010000,0x03010000,0,'R',MTP_NUL,sizeof(TCSG_03010000)},                     //失压次数及累计时间
	{0x030B0000,0x030B0000,0,'R',MTP_NUL,sizeof(TCSG_03010000)},                     //失流次数及累计时间
	{0x030E0000,0x030E0000,0,'R',MTP_NUL,sizeof(TCSG_03010000)},                     //潮流反向次数及累计时间
	{0x03300000,0x03300000,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //编程总次数
	{0x03300100,0x03300100,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //电表清零总次数
	{0x03300200,0x03300200,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //需量清零总次数
	{0x03300F00,0x03300F00,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //费率参数表编程总次数
	{0x03301000,0x03301000,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //阶梯表编程总次数
	{0x03301300,0x03301300,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //异常插卡总次数
	{0x03301400,0x03301400,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //非法插卡总次数
	{0x03350000,0x03350000,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //恒定磁场干扰总次数
	{0x03360000,0x03360000,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //负荷开关误动作总次数
	{0x03370000,0x03370000,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //电源异常总次数
	{0x04000308,0x04000308,0,'R',MTP_NUL,sizeof(uint8)},                             //上电全显时间
/*	{0x04000401,0x04000401,0,'R',MTP_NUL,sizeof(TCSG_04000401)},                     //
	{0x04000402,0x04000402,0,'R',MTP_NUL,sizeof(TCSG_04000402)},
	{0x04000403,0x04000403,0,'R',MTP_NUL,sizeof(TCSG_04000403)},
	{0x04000404,0x04000404,0,'R',MTP_NUL,sizeof(TCSG_04000404)},
	{0x04000405,0x04000405,0,'R',MTP_NUL,sizeof(TCSG_04000405)},
	{0x04000406,0x04000406,0,'R',MTP_NUL,sizeof(TCSG_04000406)},
	{0x04000407,0x04000407,0,'R',MTP_NUL,sizeof(TCSG_04000407)},
	{0x04000408,0x04000408,0,'R',MTP_NUL,sizeof(TCSG_04000408)},
	{0x04000409,0x04000409,0,'R',MTP_NUL,sizeof(TCSG_04000409)},
	{0x0400040A,0x0400040A,0,'R',MTP_NUL,sizeof(TCSG_0400040A)},
	{0x0400040B,0x0400040B,0,'R',MTP_NUL,sizeof(TCSG_0400040B)},
	{0x0400040C,0x0400040C,0,'R',MTP_NUL,sizeof(TCSG_0400040C)},
	{0x0400040D,0x0400040D,0,'R',MTP_NUL,sizeof(TCSG_0400040D)},
	{0x0400040E,0x0400041E,0,'R',MTP_NUL,sizeof(TCSG_0400040E)},
	{0x0400040F,0x0400041F,0,'R',MTP_NUL,sizeof(TCSG_0400040F)},*/
	{0x04000501,0x04000507,0,'R',MTP_METSTAT,sizeof(uint16)},
	{0x040005FF,0x040005FF,0,'R',MTP_METSTAT,sizeof(uint16) * 7},                    //电表运行状态字数据块
	{0x04000F01,0x04000F04,0,'R',MTP_NUL,sizeof(uint32)},                            //报警电量限值...
	{0x04001001,0x04001003,0,'R',MTP_NUL,sizeof(uint32)},                            //报警金额限值...
	{0x04001004,0x04001004,0,'R',MTP_NUL,sizeof(uint32)},                            //囤积金额限值
	{0x04001005,0x04001005,0,'R',MTP_NUL,sizeof(uint32)},                            //合闸允许金额限值
	{0x04001006,0x04001006,0,'R',MTP_NUL,sizeof(uint32)},                            //退费金额
	{0x04001101,0x04001101,0,'R',MTP_NUL,sizeof(uint8)},                             //电表运行特征字1
	{0x04001104,0x04001104,0,'R',MTP_NUL,sizeof(uint8) * 8},                         //主动上报模式字
	{0x04001201,0x04001201,0,'R',MTP_NUL,sizeof(TCSG_DateTimeYMDHM_Positive)},       //整点冻结起始时间
	{0x04001202,0x04001202,0,'R',MTP_NUL,sizeof(uint8)},                             //整点冻结时间间隔
	{0x04001203,0x04001203,0,'R',MTP_NUL,sizeof(uint16)},                            //日冻结时间
	{0x04001204,0x04001204,0,'R',MTP_NUL,sizeof(uint32)},                            //定时冻结时间
	{0x04001301,0x04001301,0,'R',MTP_NUL,sizeof(uint8)},                             //无线通信在线及信号强弱指示
	{0x04001401,0x04001401,0,'R',MTP_NUL,sizeof(uint16)},                            //跳闸延时时间
	{0x04001402,0x04001402,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //继电器拉闸控制电流门限值
	{0x04001403,0x04001403,0,'R',MTP_NUL,sizeof(uint16)},                            //超拉闸控制电流门限保护延时时间
	{0x04001404,0x04001404,0,'R',MTP_NUL,sizeof(uint8)},                             //红外认证时效
	{0x04001405,0x04001405,0,'R',MTP_NUL,sizeof(uint8)},                             //主动上报状态字自动复位延时时间
	{0x04001501,0x04001501,0,'R',MTP_NUL,sizeof(uint8) * 24},                        //主动上报状态字
	{0x04001502,0x04001502,0,'R',MTP_NUL,sizeof(uint16)},                            //插卡状态字
	{0x04001503,0x04001503,0,'R',MTP_NUL,sizeof(uint8) * 12},                        //复位主动上报状态字
	{0x04050101,0x04050120,0,'R',MTP_NUL,sizeof(uint32)},
	{0x040501FF,0x040501FF,0,'R',MTP_NUL,sizeof(uint32) * 32},                       //当前套费率数据块
	{0x04050201,0x04050220,0,'R',MTP_NUL,sizeof(uint32)},
	{0x040502FF,0x040503FF,0,'R',MTP_NUL,sizeof(uint32) * 32},                       //备用套费率数据块
/*	{0x040606FF,0x040606FF,0,'R',MTP_NUL,sizeof(TCSG_040606FF)},                     //
	{0x040607FF,0x040607FF,0,'R',MTP_NUL,sizeof(TCSG_040607FF)},
	{0x040608FF,0x040608FF,0,'R',MTP_NUL,sizeof(TCSG_040608FF)},
	{0x040609FF,0x040609FF,0,'R',MTP_NUL,sizeof(TCSG_040609FF)},
	{0x04060AFF,0x04060AFF,0,'R',MTP_NUL,sizeof(TCSG_04060AFF)},
	{0x04060BFF,0x04060BFF,0,'R',MTP_NUL,sizeof(TCSG_04060BFF)},
	{0x04060CFF,0x04060CFF,0,'R',MTP_NUL,sizeof(TCSG_04060CFF)},
	{0x04060DFF,0x04060DFF,0,'R',MTP_NUL,sizeof(TCSG_04060DFF)}, */
	{0x04090E01,0x04090E01,0,'R',MTP_NUL,sizeof(uint16)},                            //功率因数超下限阀值
	{0x04090E02,0x04090E02,0,'R',MTP_NUL,sizeof(uint8)},                             //功率因数超下限判定延时时间
//	{0x04800004,0x04800004,0,'R',MTP_NUL,sizeof(TCSG_04800004)},                     //软件备案号
	{0x1F010001,0x1F010001,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //A相功率因数超下限总次数
	{0x1F010002,0x1F010002,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //A相功率因数超下限总累计时间
	{0x1F020001,0x1F020001,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //B相功率因数超下限总次数
	{0x1F020002,0x1F020002,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //B相功率因数超下限总累计时间
	{0x1F030001,0x1F030001,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //C相功率因数超下限总次数
	{0x1F030002,0x1F030002,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //C相功率因数超下限总累计时间
	{0xE1000008,0xE1000008,0,'R',MTP_NUL,sizeof(uint32)},							 //剩余金额
	{0xE1000010,0xE1000013,0,'R',MTP_NUL,sizeof(TCSG_E1000010)},                     //(本日)电压合格率统计数据：
	{0xE1000014,0xE1000017,0,'R',MTP_NUL,sizeof(TCSG_E1000014)},                     //(本日)电流极值统计数据：
	{0xE1000018,0xE1000018,0,'R',MTP_NUL,sizeof(TCSG_E1000018)},                     //(本日)有功功率极值统计数据：
	{0xE1000019,0xE1000019,0,'R',MTP_NUL,sizeof(TCSG_E1000018)},                     //(本日)无功功率极值统计数据
	{0xE100001A,0xE100001A,0,'R',MTP_NUL,sizeof(TCSG_E100001A)},                     //(本日) 功率因数极值统计数据
	{0xE100001B,0xE100001B,0,'R',MTP_NUL,sizeof(TCSG_E100001B)},                     //(本日)电流不平衡越限统计数据
	{0xE100001C,0xE100001C,0,'R',MTP_NUL,sizeof(TCSG_E100001C)},                     //(本日)电压不平衡度越限统计数据
	{0xE100001D,0xE100001D,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //电流不平衡率
	{0xE1000020,0xE1000020,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //(本日)日停电总次数
	{0xE1000021,0xE1000021,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //(本日)日停电总时间
	{0xE1000030,0xE1000030,0,'R',MTP_NUL,sizeof(TCSG_E1000030)},                     //(本日)断相数据
	{0xE1000031,0xE1000031,0,'R',MTP_NUL,sizeof(TCSG_E1000031)},                     //(本日)失压数据
	{0xE1000032,0xE1000032,0,'R',MTP_NUL,sizeof(TCSG_E1000032)},                     //(本日)失流数据
	{0xE1000033,0xE1000033,0,'R',MTP_NUL,sizeof(TCSG_E1000033)},                     //(本日)功率因数区段统计数据
	{0xE1000034,0xE1000034,0,'R',MTP_NUL,sizeof(TCSG_E1000033)},                     //(本日)A相功率因数区段统计数据
	{0xE1000035,0xE1000035,0,'R',MTP_NUL,sizeof(TCSG_E1000033)},                     //(本日)B相功率因数区段统计数据
	{0xE1000036,0xE1000036,0,'R',MTP_NUL,sizeof(TCSG_E1000033)},                     //(本日)C相功率因数区段统计数据
	{0xE1000040,0xE1000047,0,'R',MTP_NUL,sizeof(T3Bytes)},
//	{0x05E00001,0x05E00001,0,'R',MTP_NUL,sizeof(TCSG_05E00001)},                     //用户负荷识别数据
	{0xE1000060,0xE1000063,0,'R',MTP_NUL,sizeof(TCSG_E1000060)},                     //(本日)电压合格率统计数据
	{0xE1000101,0xE1000114,0,'R',MTP_NUL,sizeof(uint16)},
	{0xE10001FF,0xE10001FF,0,'R',MTP_NUL,sizeof(uint16) * 20},
	{0xE1000201,0xE1000214,0,'R',MTP_NUL,sizeof(uint16)},
	{0xE10002FF,0xE10002FF,0,'R',MTP_NUL,sizeof(uint16) * 20},
	{0xE1000301,0xE1000314,0,'R',MTP_NUL,sizeof(uint16)},
	{0xE10003FF,0xE10003FF,0,'R',MTP_NUL,sizeof(uint16) * 20},
	/************** WARNING: 采集WSD电能表 0x031000xx 数据时会导致电能表异常 **************/
	{0x03100000,0x03100000,0,'R',MTP_NUL,sizeof(TCSG_03100000)},                     //(本月)电压合格率统计数据
	{0x03100100,0x03100100,0,'R',MTP_NUL,sizeof(TCSG_03100000)},                     //(本月)A相电压合格率统计数据
	{0x03100200,0x03100200,0,'R',MTP_NUL,sizeof(TCSG_03100000)},                     //(本月)B相电压合格率统计数据
	{0x03100300,0x03100300,0,'R',MTP_NUL,sizeof(TCSG_03100000)},                     //(本月)C相电压合格率统计数据
	{0xE1004014,0xE1004017,0,'R',MTP_NUL,sizeof(TCSG_E1004014)},                     //(本月)电流极值统计数据
	{0xE1004018,0xE1004018,0,'R',MTP_NUL,sizeof(TCSG_E1004018)},                     //(本月)有功功率极值统计数据
	{0xE1004019,0xE1004019,0,'R',MTP_NUL,sizeof(TCSG_E1004018)},                     //(本月)无功功率极值统计数据
	{0xE100401A,0xE100401A,0,'R',MTP_NUL,sizeof(TCSG_E100401A)},                     //(本月) 功率因数极值统计数据
	{0xE100401B,0xE100401B,0,'R',MTP_NUL,sizeof(TCSG_E100401B)},                     //(本月)电流不平衡度越限统计数据
	{0xE100401C,0xE100401C,0,'R',MTP_NUL,sizeof(TCSG_E100401C)},                     //(本月)电压不平衡度越限统计数据
	{0xE1004020,0xE1004020,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //(本月)停电总次数
	{0xE1004021,0xE1004021,0,'R',MTP_NUL,sizeof(T3Bytes)},                           //(本月)月停电总时间
	{0xE1004030,0xE1004030,0,'R',MTP_NUL,sizeof(TCSG_E1004030)},                     //(本月)断相数据
	{0xE1004031,0xE1004031,0,'R',MTP_NUL,sizeof(TCSG_E1004031)},                     //(本月)失压数据
	{0xE1004032,0xE1004032,0,'R',MTP_NUL,sizeof(TCSG_E1004032)},                     //(本月)失流数据
	{0xE1004033,0xE1004033,0,'R',MTP_NUL,sizeof(TCSG_E1004033)},                     //(本月)功率因数区段统计数据
	{0xE1004034,0xE1004034,0,'R',MTP_NUL,sizeof(TCSG_E1004033)},                     //(本月)A相功率因数区段统计数据
	{0xE1004035,0xE1004035,0,'R',MTP_NUL,sizeof(TCSG_E1004033)},                     //(本月)B相功率因数区段统计数据
	{0xE1004036,0xE1004036,0,'R',MTP_NUL,sizeof(TCSG_E1004033)},                     //(本月)C相功率因数区段统计数据
	{0xE1006000,0xE1006000,0,'D',MTP_NUL,sizeof(TCSG_E1006000)},                     //电表相位信息
	{0xE1006001,0xE1006001,0,'D',MTP_NUL,sizeof(TCSG_E1006001)},                     //台区信息
	{0xE1006002,0xE1006002,0,'D',MTP_NUL,sizeof(TCSG_E1006002)},                     //应属台区主节点MAC地址
	{0xE1006003,0xE1006003,0,'R',MTP_NUL,sizeof(TCSG_E1006003)},                     //终端抄表状态信息
/*	{0xE1006004,0xE1006004,0,'R',MTP_NUL,sizeof(TCSG_E1006004)},                     //网络拓扑信息
	{0xE1006005,0xE1006005,0,'R',MTP_NUL,sizeof(TCSG_E1006005)},                     //多网络信息
	{0xE1006006,0xE1006006,0,'R',MTP_NUL,sizeof(TCSG_E1006006)},                     //白名单生效信息
	{0xE1006007,0xE1006007,0,'R',MTP_NUL,sizeof(TCSG_E1006007)},                     //节点运行时长
	{0xE1006008,0xE1006008,0,'R',MTP_NUL,sizeof(TCSG_E1006008)},                     //从节点入网被拒信息
	{0xE1006009,0xE1006009,0,'R',MTP_NUL,sizeof(TCSG_E1006009)},                     //周边节点总数量
	{0xE1006010,0xE1006010,0,'R',MTP_NUL,sizeof(TCSG_E1006010)},                     //节点自检信息
	{0xE1006011,0xE1006011,0,'R',MTP_NUL,sizeof(TCSG_E1006011)}, */                  //应用层报文信息
	{0xE1009D00,0xE1009D00,0,'R',MTP_GY,sizeof(TCSG_E1009D00)},                     //

    {0x07000001,0x07000001,0,'R',MTP_NUL,sizeof(TCSG_07000001)},                     //温度
	{0x07000002,0x07000002,0,'R',MTP_NUL,sizeof(TCSG_07000002)},                     //相对湿度
	{0x07000003,0x07000003,0,'R',MTP_NUL,sizeof(TCSG_07000003)},                     //剩余电流值
	{0x07000004,0x07000004,0,'R',MTP_NUL,sizeof(TCSG_07000004)},                     //剩余电流动作保护器监测扩展状态字
	{0x07000005,0x07000005,0,'R',MTP_NUL,sizeof(TCSG_07000005)},                     //信息监测扩展状态字
	{0x07000006,0x07000006,0,'R',MTP_NUL,sizeof(TCSG_07000006)},                     //水表用水量
	{0x07000007,0x07000007,0,'R',MTP_NUL,sizeof(TCSG_07000007)},                     //燃气消耗量
	{0x06E00001,0x06E00001,0,'R',MTP_NUL,sizeof(TCSG_06E00001)},                     //用户负荷识别数据


	{0x03110000,0x03110000,0,'R',MTP_NUL,sizeof(TCSG_03110000)},					 //掉电总次数
	{0x0311000C,0x0311000C,0,'R',MTP_NUL,sizeof(TCSG_0311000C)},					 //掉电总累计时间
	{0x03110001,0x0311000A,0,'R',MTP_NUL,sizeof(TCSG_03110001)},					 //最近N次停上电时间

	{0x03300D00,0x03300D00,0,'R',MTP_NUL,sizeof(TCSG_03300D00)},					 //开表盖次数
	{0x03300D01,0x03300D0A,0,'R',MTP_NUL,sizeof(TCSG_03300D01)},					 //最近N次开表盖事件

	{0x03305100,0x03305100,0,'R',MTP_NUL,					 3},					 //广播校时总次数
	{0x03305101,0x03305164,0,'R',MTP_NUL,					32},					 //上N次广播校时记录内容

#ifdef FUNC_FLEXIBLE_CTRL
	{0xE1800100,0xE1800100,0,'R',MTP_NUL,sizeof(TCSG_E1800100)},
	{0x08000201,0x08000205,1,'R',MTP_GY, sizeof(uint8)},
	{0x08000301,0x08000307,1,'R',MTP_GY, sizeof(uint8)},
	{0x08000401,0x08000407,1,'R',MTP_GY,sizeof(uint16)},
#endif

#ifdef FUNC_VPP
	{0x022502FF,0x022502FF,0,'R',MTP_GY, sizeof(TCSG_02250XFF)},
	{0x022503FF,0x022503FF,0,'R',MTP_GY, sizeof(TCSG_02250XFF)},
	{0x022507FF,0x022507FF,0,'R',MTP_GY, sizeof(TCSG_02250XFF)},
#endif
    /*********************************WSD扩展分界线********************************/
	{0xEEFFFFFF,0xEEFFFFFF,0,'R',MTP_NUL,sizeof(TCSG_EEFFFFFF)},
	{0xEEFFFFFE,0xEEFFFFFE,0,'R',MTP_NUL,sizeof(TCSG_EEFFFFFE)},
	{0xEEFFFFFD,0xEEFFFFFD,0,'R',MTP_NUL,sizeof(TCSG_EEFFFFFD)},                     //证书是否存在
	{0xEFFFFF12,0xEFFFFF12,0,'R',MTP_NUL,sizeof(TCSG_EFFFFF12)},                     //返回测量点有效性标识，方便调试
	{0xEFFFFF13,0xEFFFFF13,0,'R',MTP_NUL,sizeof(TCSG_EFFFFF13)},                     //返回485测量点有效性标识，方便调试
	{0xEFFFFF14,0xEFFFFF14,0,'R',MTP_NUL,sizeof(TCSG_EFFFFF14)},                     //返回载波测量点有效性标识，方便调试
	/*********************************WSD扩展分界线********************************/

#ifdef	PV_CTRL
	//	{0xE1008064,0xE1008064,0,'R',MTP_GY,	sizeof(uint16) * 2},					//谐波畸变率统计值
	//	{0xE1008065,0xE1008065,0,'R',MTP_GY,	sizeof(uint16) * 2},					//A谐波畸变率统计值
	//	{0xE1008066,0xE1008066,0,'R',MTP_GY,	sizeof(uint16) * 2},					//B谐波畸变率统计值
	//	{0xE1008067,0xE1008067,0,'R',MTP_GY,	sizeof(uint16) * 2},					//C谐波畸变率统计值
	//云南光伏
	{0x02E60101,0x02E6010C,1,'R',MTP_RR_VOL_PV,sizeof(uint16) * 3},       
	{0x02E601FF,0x02E601FF,0,'R',MTP_RR_VOL_PV,sizeof(uint16) * 3 * 12},             //逆变器电压数据块
	{0x02E60201,0x02E6020C,1,'R',MTP_RR_CUR_PV,sizeof(T3Bytes) * 3},       
	{0x02E602FF,0x02E602FF,0,'R',MTP_RR_CUR_PV,sizeof(T3Bytes) * 3 * 12},            //逆变器电流数据块
	{0x02E60301,0x02E6030C,1,'R',MTP_RR_PWR_PV,sizeof(uint32) * 4},       
	{0x02E603FF,0x02E603FF,0,'R',MTP_RR_PWR_PV,sizeof(uint32) * 4 * 12},             //逆变器有功功率数据块
	{0x02E60401,0x02E6040C,1,'R',MTP_RR_PWR_PV,sizeof(uint32) * 4},       
	{0x02E604FF,0x02E604FF,0,'R',MTP_RR_PWR_PV,sizeof(uint32) * 4 * 12},             //逆变器无功功率数据块
	{0x02E60501,0x02E6050C,1,'R',MTP_RR_PF_PV, sizeof(uint16) * 4},       
	{0x02E605FF,0x02E605FF,0,'R',MTP_RR_PF_PV, sizeof(uint16) * 4 * 12},             //逆变器功率因数数据块
	
	{0x02E60F01,0x02E60F01,0,'R',MTP_GY,	55},									 //逆变器1遥测变量数据块
	{0x02E60F02,0x02E60F02,0,'R',MTP_GY,	55},                    
	{0x02E60F03,0x02E60F03,0,'R',MTP_GY,	55},                   
	{0x02E60F04,0x02E60F04,0,'R',MTP_GY,	55},                   
	{0x02E60F05,0x02E60F05,0,'R',MTP_GY,	55},                    
	{0x02E60F06,0x02E60F06,0,'R',MTP_GY,	55},                    
	{0x02E60F07,0x02E60F07,0,'R',MTP_GY,	55},                    
	{0x02E60F08,0x02E60F08,0,'R',MTP_GY,	55},              
	{0x02E60F09,0x02E60F09,0,'R',MTP_GY,	55},                    
	{0x02E60F0A,0x02E60F0A,0,'R',MTP_GY,	55},                    
	{0x02E60F0B,0x02E60F0B,0,'R',MTP_GY,	55},                    
	{0x02E60F0C,0x02E60F0C,0,'R',MTP_GY,	55},									 //逆变器12遥测变量数据块

	{0x04E60001,0x04E60001,0,'R',MTP_NUL,	73},									 //逆变器数量及地址
	{0x04E60101,0x04E6010C,1,'R',MTP_NUL,	sizeof(uint32)},						
	{0x04E601FF,0x04E601FF,0,'R',MTP_NUL,	sizeof(uint32) * 12},					 //逆变器额定有功功率
	{0x04E60201,0x04E6020C,1,'R',MTP_NUL,	sizeof(uint32)},						
	{0x04E602FF,0x04E602FF,0,'R',MTP_NUL,	sizeof(uint32) * 12},					 //逆变器额定无功功率
	{0x04E60301,0x04E6030C,1,'R',MTP_NUL,	sizeof(uint8)},							
	{0x04E603FF,0x04E603FF,0,'R',MTP_NUL,	sizeof(uint8) * 12},					 //逆变器输出类型
	{0x04E60401,0x04E6040C,1,'R',MTP_NUL,	sizeof(uint8)},							
	{0x04E604FF,0x04E604FF,0,'R',MTP_NUL,	sizeof(uint8) * 12},					 //逆变器运行状态
	{0x04E60501,0x04E6050C,1,'R',MTP_NUL,	sizeof(uint32)},							
	{0x04E605FF,0x04E605FF,0,'R',MTP_NUL,	sizeof(uint32) * 12},					 //逆变器有功功率调节
	{0x04E60601,0x04E6060C,1,'R',MTP_NUL,	sizeof(uint32)},							
	{0x04E606FF,0x04E606FF,0,'R',MTP_NUL,	sizeof(uint32) * 12},					 //逆变器无功功率调节
	{0x04E60701,0x04E6070C,1,'R',MTP_NUL,	sizeof(uint16)},							
	{0x04E607FF,0x04E607FF,0,'R',MTP_NUL,	sizeof(uint16) * 12},					 //逆变器功率因数调节
	{0x04E60801,0x04E6080C,1,'R',MTP_NUL,	sizeof(uint16)},							
	{0x04E608FF,0x04E608FF,0,'R',MTP_NUL,	sizeof(uint16) * 12},					 //逆变器额定有功功率调节
	{0x04E60901,0x04E6090C,1,'R',MTP_NUL,	sizeof(uint16)},							
	{0x04E609FF,0x04E609FF,0,'R',MTP_NUL,	sizeof(uint16) * 12},					 //逆变器额定无功功率调节
	{0x04E60A01,0x04E60A0C,1,'R',MTP_NUL,	sizeof(uint32)},							
	{0x04E60AFF,0x04E60AFF,0,'R',MTP_NUL,	sizeof(uint32) * 12},					 //逆变器日发电量
	{0x04E60B01,0x04E60B0C,1,'R',MTP_NUL,	16},							
	{0x04E60BFF,0x04E60BFF,0,'R',MTP_NUL,	16 * 12},								 //逆变器有功功率时段调节数据块
	{0x04E60C01,0x04E60C0C,1,'R',MTP_NUL,	12},							
	{0x04E60CFF,0x04E60CFF,0,'R',MTP_NUL,	12 * 12},								 //逆变器额定有功功率百分比调节数据块

	{0x04E62100,0x04E62100,0,'R',MTP_NUL,	sizeof(uint8)},							 //逆变器档案数
	{0x04E62101,0x04E62101,0,'R',MTP_NUL,	36},								     //逆变器1档案
	{0x04E62102,0x04E62102,0,'R',MTP_NUL,	36},								     //逆变器2档案
	{0x04E62103,0x04E62103,0,'R',MTP_NUL,	36},								     //逆变器3档案
	{0x04E62104,0x04E62104,0,'R',MTP_NUL,	36},								     //逆变器4档案
	{0x04E62105,0x04E62105,0,'R',MTP_NUL,	36},								     //逆变器5档案
	{0x04E62106,0x04E62106,0,'R',MTP_NUL,	36},								     //逆变器6档案
	{0x04E62107,0x04E62107,0,'R',MTP_NUL,	36},								     //逆变器7档案
	{0x04E62108,0x04E62108,0,'R',MTP_NUL,	36},								     //逆变器8档案
	{0x04E62109,0x04E62109,0,'R',MTP_NUL,	36},								     //逆变器9档案
	{0x04E6210A,0x04E6210A,0,'R',MTP_NUL,	36},								     //逆变器10档案
	{0x04E6210B,0x04E6210B,0,'R',MTP_NUL,	36},								     //逆变器11档案
	{0x04E6210C,0x04E6210C,0,'R',MTP_NUL,	36},								     //逆变器12档案

	{0x04E63001,0x04E63001,0,'R',MTP_NUL,	9},								         //逆变器通信异常事件触发限值
	{0x04E63002,0x04E63002,0,'R',MTP_NUL,	5},								         //逆变器电压越限事件触发限值

	{0x03E60001,0x03E6000C,1,'R',MTP_NUL,	sizeof(T3Bytes)},						
	{0x03E600FF,0x03E600FF,0,'R',MTP_NUL,	sizeof(T3Bytes) * 12},					 //逆变器开关机控制事件总次数
	{0x03E60101,0x03E6010A,0,'R',MTP_NUL,	25},								     //下挂所有光伏逆变器(M<=12)的开关机控制事件数据块

	{0x03E60201,0x03E6020C,1,'R',MTP_NUL,	sizeof(T3Bytes)},						
	{0x03E602FF,0x03E602FF,0,'R',MTP_NUL,	sizeof(T3Bytes) * 12},					 //逆变器有功功率控制事件总次数
	{0x03E60301,0x03E6030A,0,'R',MTP_NUL,	73},								     //下挂所有光伏逆变器(M<=12)的有功功率控制事件数据块

	{0x03E60401,0x03E6040C,1,'R',MTP_NUL,	sizeof(T3Bytes)},						
	{0x03E604FF,0x03E604FF,0,'R',MTP_NUL,	sizeof(T3Bytes) * 12},					 //逆变器有功功率控制事件总次数
	{0x03E60501,0x03E6050A,0,'R',MTP_NUL,	73},								     //下挂所有光伏逆变器(M<=12)的无功功率控制事件数据块

	{0x03E60601,0x03E6060C,1,'R',MTP_NUL,	sizeof(T3Bytes)},						
	{0x03E606FF,0x03E606FF,0,'R',MTP_NUL,	sizeof(T3Bytes) * 12},					 //逆变器功率因数控制事件总次数
	{0x03E60701,0x03E6070A,0,'R',MTP_NUL,	48},								     //下挂所有光伏逆变器(M<=12)的功率因数控制事件数据块

	{0x03E60801,0x03E6080C,1,'R',MTP_NUL,	sizeof(T3Bytes)},						
	{0x03E608FF,0x03E608FF,0,'R',MTP_NUL,	sizeof(T3Bytes) * 12},					 //逆变器有功功率时段控制事件总次数
	{0x03E60901,0x03E60932,0,'R',MTP_NUL,	73},								     //下挂所有光伏逆变器(M<=12)的有功功率时段控制事件数据块

	{0x03E61100,0x03E61100,0,'R',MTP_NUL,	sizeof(T3Bytes)},						 //电压越限事件总次数
	{0x03E61101,0x03E61132,0,'R',MTP_NUL,	24},								     //电压越限事件记录

	{0x03E61201,0x03E6120C,1,'R',MTP_NUL,	sizeof(T3Bytes)},
	{0x03E612FF,0x03E612FF,0,'R',MTP_NUL,	sizeof(T3Bytes) * 12},					 //逆变器通信异常事件总次数
	{0x03E61301,0x03E61332,0,'R',MTP_NUL,	13},								     //逆变器通信异常事件记录

#endif
};

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_afn0c_GetDataIdIndex
//	函数功能 : 获取dataid在csg_afnc_size_dataset中的索引
//	处理过程 : 依次查找比对
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : uint16 索引下标
//	参数说明 : dataid
///////////////////////////////////////////////////////////////
uint16 sys_afn0c_GetDataIdIndex(uint32 dataid)
{
	uint16 i;

	for(i=0;i<ArraySize(csg_afnc_size_dataset);i++)
	{
		if((dataid >= csg_afnc_size_dataset[i].data_sid)
			&& (dataid <= csg_afnc_size_dataset[i].data_eid))
		{
			return i;
		}
	}
	return 0xFFFF;
}

#ifdef FUNC_FLEXIBLE_CTRL
uint16 sys_flexibleDataLen(uint32 dataid,uint8 *unitLen)
{
	uint8 len = 0;

	if(unitLen)//先至固定长度
		*unitLen = 0;
	//固定长度
	//1字节
	if(   ((dataid>=0x08000601)&&(dataid<=0x08000624))
		||((dataid>=0x08000701)&&(dataid<=0x08000724))
		||((dataid>=0x08000201)&&(dataid<=0x08000205))
		||((dataid>=0x08000208)&&(dataid<=0x08000214))
		||( dataid==0x08000301)
		||((dataid>=0x08000313)&&(dataid<=0x08000326))
		||(dataid==0x00E00001)
		)
		return 1;
	//2字节
	if(   ((dataid>=0x02210100)&&(dataid<=0x02212400))||(dataid == 0x02240200)
		||((dataid>=0x08010100)&&(dataid<=0x08012400))||(dataid == 0x08000104)
		||( dataid==0x08000206)||(dataid==0x08000207)
		||((dataid>=0x08000302)&&(dataid<=0x08000312))
		||((dataid>=0x08000401)&&(dataid<=0x08000427))
		||((dataid>=0x08000501)&&(dataid<=0x08000504))
		||((dataid>=0x08000506)&&(dataid<=0x08000515))
		||(dataid==0x00E00003)||(dataid==0x00E00004)||(dataid==0x00E00204)
		||(dataid==0x00E00207)
		)
		return 2;
	//3字节
	if(   ((dataid>=0x02220100)&&(dataid<=0x02222400))
		||((dataid>=0x02230000)&&(dataid<=0x02232400))
		||((dataid>=0x08020100)&&(dataid<=0x08022400))||(dataid==0x08000105)
		||( dataid==0x08000106)||(dataid==0x24100000) ||(dataid==0x24110000)
		||( dataid==0x24120000)||(dataid==0x240A0000) ||(dataid==0x24360000)
		)
		return 3;
	//4字节
	if(((dataid>=0x08030000)&&(dataid<=0x08032400))||(dataid == 0x08000107)
		||((dataid>=0x00E00201)&&(dataid<=0x00E00203))
		||(dataid==0x00E00205)||(dataid==0x00E00206)
		||(dataid==0x00E00102)
		||((dataid>=0x00E00104)&&(dataid<=0x00E00106))
		)
		return 4;
	//5字节
	if((dataid>=0x08040100)&&(dataid<=0x08042400))
		return 5;
	if(   ((dataid>=0x24110001)&&(dataid<=0x24110032))
		||((dataid>=0x24120001)&&(dataid<=0x2412000A))
		||((dataid>=0x240A0001)&&(dataid<=0x240A0032))
		)
		return 7;
	//32字节
	if((dataid == 0x08000001)||(dataid == 0x08000101)||(dataid == 0x08000102)||(dataid == 0x08000103))
		return 32;
	if((dataid>=0x24360001)&&(dataid<=0x2436000A))
		return 38;
	if(dataid == 0x00E00002)
		return 66;

	//可变长度
	//1字节
	if((dataid == 0x080006ff)||(dataid == 0x080007ff))
		len = 1;
	//2字节
	else if((dataid == 0x0221FF00)||(dataid == 0x0801ff00)||(dataid == 0x08000505))
		len = 2;
	//3字节
	else if((dataid == 0x0222ff00)||(dataid == 0x0223ff00)||(dataid == 0x0802ff00))
		len = 3;
	//4字节
	else if((dataid == 0x0803FF00))
		len = 4;
	//5字节
	else if((dataid == 0x0804ff00)||(dataid == 0x08050000)||(dataid == 0x08060000))
		len = 5;
	else if(((dataid>=0x24100001)&&(dataid<=0x24100064)))
		len = 0xFF;//采用报文长度
	else
		len = 0;
	if(len)
	{
		if(unitLen)
			*unitLen = len;
		if(len == 0xFF)
			return 0;
		else
			return 1;//返回当前长度
	}
	return 0xFFFF;
}

//645报文中是否包含数据个数
BOOL sys_flexibleHaveNum(uint32 dataid,uint8 *total)
{
	if((0x08050000 == dataid)||(0x08060000 == dataid)
		||(0x0804FF00 == dataid)
		||(0x0802FF00 == dataid)||(0x0801FF00 == dataid)
		)
	{
		*total = 0;
	}
	else if((0x0803FF00 == dataid))
	{//有总
		*total = 1;
	}
	else
		return TRUE;
	return FALSE;
}
#endif

#ifdef FUNC_VPP
uint16 sys_vppDataLen(uint32 dataid,uint8 *unitLen)
{
	if(unitLen)//先至固定长度
		*unitLen = 0;
	//固定长度
	if((dataid == 0x02250100)
		|| ((dataid >= 0x02250105) && (dataid <= 0x02250107))
		|| ((dataid >= 0x02250112) && (dataid <= 0x02250114))
		|| ((dataid >= 0x02250119) && (dataid <= 0x0225011A))
		)
		return 3;
	else if(((dataid >= 0x02250101) && (dataid <= 0x02250103))
		|| ((dataid >= 0x02250108) && (dataid <= 0x0225010F))
		|| ((dataid >= 0x0225011B) && (dataid <= 0x0225011C))
		)
		return 11;
	else if(((dataid >= 0x02250110) && (dataid <= 0x02250111))
		||   (dataid == 0x02250117)
		)
		return 8;
	else if((dataid == 0x02250115) || (dataid == 0x02250118))
		return 32;
	else if((dataid == 0x02250116))
		return 64;
	else if(dataid == 0x022504ff)
		return (64+32+32+11+11+2+2+11);
	else if(dataid == 0x022505ff)
		return (32+11*8);
	else if(dataid == 0x022506ff)
		return (32+11*4);
	//可变长度--不再此处处理，需要分帧召测
	return 0xFFFF;
}
#endif


uint16 sys_afn0c_GetDataIdSize(uint32 dataid)
{
	uint16 i = sys_afn0c_GetDataIdIndex(dataid);

	if(i >= ArraySize(csg_afnc_size_dataset))
	{
		uint16 len;
#ifdef FUNC_FLEXIBLE_CTRL
		len = sys_flexibleDataLen(dataid,NULL);
		if(len != 0xFFFF)//有效数据
			return (uint16)(len+GetAttachSize());
#endif
#ifdef FUNC_VPP
		len = sys_vppDataLen(dataid,NULL);
		if(len != 0xFFFF)//有效数据
			return (uint16)(len+GetAttachSize());
#endif
		return 0;
	}
	if((dataid == 0xE1800026)||(dataid == 0xE1800032)
	||((dataid >= 0xE1800034)&&(dataid <= 0xE1800036))
	||(dataid == 0xEEFFFFFF)
#ifdef FUNC_VPP
	||(dataid == 0x022502FF)||(dataid == 0x022503FF)||(dataid == 0x022507FF)
#endif
	)
		return (uint16)(csg_afnc_size_dataset[i].data_size+GetAttachSize());
	return csg_afnc_size_dataset[i].data_size;
}

BOOL sys_afn0c_GetDataIdInfo(uint32 dataid,TSize_dataset *pDataSet)
{
	uint16 i = sys_afn0c_GetDataIdIndex(dataid);

	if(i == 0xFFFF)
	{
		uint8 dataLen=0;
		uint16 len ;
#ifdef FUNC_FLEXIBLE_CTRL
		len = sys_flexibleDataLen(dataid,&dataLen);
		if((len != 0xFF) && (len != 0xFFFF))
		{//非自定义
			pDataSet->data_sid = dataid;
			pDataSet->data_eid = dataid;
			pDataSet->data_idx = 0;
			pDataSet->frz_type = 'R';
			pDataSet->data_type = MTP_GY;
			pDataSet->data_size = MW(dataLen,(uint8)len);
			return TRUE;
		}
#endif
#ifdef FUNC_VPP
		len = sys_vppDataLen(dataid,NULL);
		if((len != 0xFF) && (len != 0xFFFF))
		{//
			pDataSet->data_sid = dataid;
			pDataSet->data_eid = dataid;
			pDataSet->data_idx = 0;
			pDataSet->frz_type = 'R';
			pDataSet->data_type = MTP_GY;
			pDataSet->data_size = len;
			return TRUE;
		}
#endif
		return FALSE;
	}
	memcpy(pDataSet,&csg_afnc_size_dataset[i],sizeof(TSize_dataset));
	return TRUE;
}

uint32 GetAfn0CDISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	return sys_afn0c_GetDataIdSize(dwDI);
}

void MoveNextAfn0C( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor + GetAfn0CDISize( pShBase, dwDI) );
}

void MovePreAfn0C( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor - GetAfn0CDISize( pShBase, dwDI) );
}

//电度序号0~4正有、5~9反有、10~14正无、15~19反无
//20~39 1~4象限无功、40~42A~C相正有、43~45A~C反有、46~48A~C相正无、49~51A~C反无	、52铜损、53铁损\54-剩余电度
//55-64组合有功
static BOOL GetCurEnergyData(uint16 wMPNo,uint32 dwPoint ,uint8 *pEnergy)
{//获取当前电能数据
	uint8 byRated = (uint8)(dwPoint>>8);
	uint32 dwDD;
	uint8 i,num,startno;
	uint8 len = 0;
	BOOL bRc = FALSE;

	if(((dwPoint >= 0x00000000) && (dwPoint <= 0x00000400)) || (dwPoint == 0x0000FF00))
	{//组合有功
		startno = 55;
		num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadCI(wMPNo,startno+i,&dwDD))
			{
				int32 lTmp;

				pEnergy[i*4+3] = 0x00;
				lTmp = (int32)dwDD;
				if (lTmp < 0)
				{
					dwDD = (uint32)(0 - lTmp);
					pEnergy[i*4+3] = 0x80;
				}
				else
					dwDD = (uint32)lTmp;
				dwDD	= DWBin2Bcd(dwDD);
				pEnergy[len++]	= LLBYTE(dwDD);
				pEnergy[len++]	= LHBYTE(dwDD);
				pEnergy[len++]	= HLBYTE(dwDD);
				pEnergy[len++]	|= HHBYTE(dwDD);
				bRc = TRUE;
			}
			else
			{
				memset(&pEnergy[len],0xFF,4);
				len += 4;
			}
		}
	}
	if(((dwPoint >= 0x00010000) && (dwPoint <= 0x00010400)) || (dwPoint == 0x0001FF00))
	{//正向有功
		startno = 0;
		num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadCI(wMPNo,startno+i,&dwDD))
			{
				dwDD	= DWBin2Bcd(dwDD);
				pEnergy[len++]	= LLBYTE(dwDD);
				pEnergy[len++]	= LHBYTE(dwDD);
				pEnergy[len++]	= HLBYTE(dwDD);
				pEnergy[len++]	= HHBYTE(dwDD);
				bRc = TRUE;
			}
			else
			{
				memset(&pEnergy[len],0xFF,4);
				len += 4;
			}
		}
	}
	if(((dwPoint >= 0x00020000) && (dwPoint <= 0x00020400)) || (dwPoint == 0x0002FF00))
	{//反向有功
		startno = 5;
		num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadCI(wMPNo,startno+i,&dwDD))
			{
				dwDD	= DWBin2Bcd(dwDD);
				pEnergy[len++]	= LLBYTE(dwDD);
				pEnergy[len++]	= LHBYTE(dwDD);
				pEnergy[len++]	= HLBYTE(dwDD);
				pEnergy[len++]	= HHBYTE(dwDD);
				bRc = TRUE;
			}
			else
			{
				memset(&pEnergy[len],0xFF,4);
				len += 4;
			}
		}
	}
	if(((dwPoint >= 0x00030000) && (dwPoint <= 0x00030400)) || (dwPoint == 0x0003FF00))
	{//组合无功1
		startno = 10;
		num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadCI(wMPNo,startno+i,&dwDD))
			{
				int32 lTmp;

				pEnergy[i*4+3] = 0x00;
				lTmp = (int32)dwDD;
				if (lTmp < 0)
				{
					dwDD = (uint32)(0 - lTmp);
					pEnergy[i*4+3] = 0x80;
				}
				else
					dwDD = (uint32)lTmp;
				dwDD	= DWBin2Bcd(dwDD);
				pEnergy[len++]	= LLBYTE(dwDD);
				pEnergy[len++]	= LHBYTE(dwDD);
				pEnergy[len++]	= HLBYTE(dwDD);
				pEnergy[len++]	|= HHBYTE(dwDD);
				bRc = TRUE;
			}
			else
			{
				memset(&pEnergy[len],0xFF,4);
				len += 4;
			}
		}
	}
	if(((dwPoint >= 0x00040000) && (dwPoint <= 0x00040400)) || (dwPoint == 0x0004FF00))
	{//组合无功2
		startno = 15;
		num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadCI(wMPNo,startno+i,&dwDD))
			{
				int32 lTmp;

				pEnergy[i*4+3] = 0x00;
				lTmp = (int32)dwDD;
				if (lTmp < 0)
				{
					dwDD = (uint32)(0 - lTmp);
					pEnergy[i*4+3] = 0x80;
				}
				else
					dwDD = (uint32)lTmp;
				dwDD	= DWBin2Bcd(dwDD);
				pEnergy[len++]	= LLBYTE(dwDD);
				pEnergy[len++]	= LHBYTE(dwDD);
				pEnergy[len++]	= HLBYTE(dwDD);
				pEnergy[len++]	|= HHBYTE(dwDD);
				bRc = TRUE;
			}
			else
			{
				memset(&pEnergy[len],0xFF,4);
				len += 4;
			}
		}
	}
	if(((dwPoint >= 0x00050000) && (dwPoint <= 0x00080400)) || (dwPoint == 0x0008FF00))
	{//第一~四象限无功
		startno = 5*(uint8)((dwPoint>>16)-1);
		num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadCI(wMPNo,startno+i,&dwDD))
			{
				dwDD	= DWBin2Bcd(dwDD);
				pEnergy[len++]	= LLBYTE(dwDD);
				pEnergy[len++]	= LHBYTE(dwDD);
				pEnergy[len++]	= HLBYTE(dwDD);
				pEnergy[len++]	= HHBYTE(dwDD);
				bRc = TRUE;
			}
			else
			{
				memset(&pEnergy[len],0xFF,4);
				len += 4;
			}
		}
	}
	//40~42A~C相正有、43~45A~C反有、46~48A~C相正无、49~51A~C反无
	if(((dwPoint >= 0x00150000)&&(dwPoint <= 0x00180000))
		||((dwPoint >= 0x00290000)&&(dwPoint <= 0x002C0000))
		||((dwPoint >= 0x003D0000)&&(dwPoint <= 0x00400000))
		)
	{
        if(mpReadCI(wMPNo,40+(uint8)((dwPoint>>16)-0x15)/20+(uint8)((dwPoint>>16)-0x15)%20*3,&dwDD))
		{
			uint8 signflag = 0;
			if((HLBYTE(dwPoint)==0x17)||(HLBYTE(dwPoint)==0x18)||(HLBYTE(dwPoint)==0x2B)||(HLBYTE(dwPoint)==0x2C)
				||(HLBYTE(dwPoint)==0x3F)||(HLBYTE(dwPoint)==0x40))
			{
				int32 lTmp;

				lTmp = (int32)dwDD;
				if (lTmp < 0)
				{
					dwDD = (uint32)(0 - lTmp);
					signflag = 0x80;
				}
			}
			dwDD	= DWBin2Bcd(dwDD);
			pEnergy[0]	= LLBYTE(dwDD);
			pEnergy[1]	= LHBYTE(dwDD);
			pEnergy[2]	= HLBYTE(dwDD);
			pEnergy[3]	= (HHBYTE(dwDD)|signflag);
			bRc = TRUE;
		}
	}
    //60~64正向视在 65~69反向视在
	if(((dwPoint >= 0x00090000) && (dwPoint <= 0x000A0400)) || (dwPoint == 0x000AFF00))
	{
		startno = 5*(uint8)((dwPoint>>16)+3);
		num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadCI(wMPNo,startno+i,&dwDD))
			{
				dwDD	= DWBin2Bcd(dwDD);
				pEnergy[len++]	= LLBYTE(dwDD);
				pEnergy[len++]	= LHBYTE(dwDD);
				pEnergy[len++]	= HLBYTE(dwDD);
				pEnergy[len++]	= HHBYTE(dwDD);
				bRc = TRUE;
			}
			else
			{
				memset(&pEnergy[len],0xFF,4);
				len += 4;
			}
		}
	}
	else if(((dwPoint>=0x00190000)&&(dwPoint<=0x001E0000))
		||((dwPoint>=0x002D0000)&&(dwPoint<=0x00320000))
		||((dwPoint>=0x00410000)&&(dwPoint<=0x00460000)))
	{
		uint32 oad,value;
		uint8 idi = HLBYTE(dwPoint),phase,key;

		idi -= 0x19;
		phase = (idi/0x14);
		key = (idi%0x14);
		oad = 0x00510200+0x00100000*key+0x00010000*phase;
		if(mpProxyData(wMPNo,oad,(HPARA)&value,1))
		{
			value = DWBin2Bcd(value);
			pEnergy[len++]	= LLBYTE(value);
			pEnergy[len++]	= LHBYTE(value);
			pEnergy[len++]	= HLBYTE(value);
			pEnergy[len++]	= HHBYTE(value);
		}
	}
	else if ((dwPoint>=0x00810000)&&(dwPoint<=0x00820000))
	{
		uint32 dwValue;
		uint32 dwMask;

		dwMask = (uint32)(dwPoint-0x00810000);
		dwMask <<= 4;

		if(mpProxyData(wMPNo,(uint32)(0x01100200+dwMask),(HPARA)&dwValue,1))
		{
			dwValue = DWBin2Bcd(dwValue);
			pEnergy[len++]	= LLBYTE(dwValue);
			pEnergy[len++]	= LHBYTE(dwValue);
			pEnergy[len++]	= HLBYTE(dwValue);
			pEnergy[len++]	= HHBYTE(dwValue);
		}
	}
	else if ((dwPoint>=0x00830000)&&(dwPoint<=0x00840000))
	{
		uint32 dwValue;
		uint32 dwMask;

		dwMask = (uint32)(dwPoint-0x00830000);
		dwMask <<= 4;

		if(mpProxyData(wMPNo,(uint32)(0x02100200+dwMask),(HPARA)&dwValue,1))
		{
			dwValue = DWBin2Bcd(dwValue);
			pEnergy[len++]	= LLBYTE(dwValue);
			pEnergy[len++]	= LHBYTE(dwValue);
			pEnergy[len++]	= HLBYTE(dwValue);
			pEnergy[len++]	= HHBYTE(dwValue);
		}
	}
	else if ((dwPoint>=0x00950000)&&(dwPoint<=0x00980000))
	{
		uint8 phase;
		uint8 key;
		uint32 dwValue;
		uint32 dwDI;

		phase = HLBYTE(dwPoint);
		phase &= 0x0F;
		key = (uint8)(phase/7);
		phase %= 5;
		phase %= 2;
		dwDI = (uint32)(0x01110200 + 0x01000000*key + 0x00100000*phase);
		if(mpProxyData(wMPNo,dwDI,(HPARA)&dwValue,1))
		{
			dwValue = DWBin2Bcd(dwValue);
			pEnergy[len++]	= LLBYTE(dwValue);
			pEnergy[len++]	= LHBYTE(dwValue);
			pEnergy[len++]	= HLBYTE(dwValue);
			pEnergy[len++]	= HHBYTE(dwValue);
		}
	}
	else if ((dwPoint>=0x00A90000)&&(dwPoint<=0x00AC0000))
	{
		uint8 phase;
		uint8 key;
		uint32 dwValue;
		uint32 dwDI;

		phase = HLBYTE(dwPoint);
		phase &= 0x0F;
		key = (uint8)(phase/11);
		phase %= 9;
		phase %= 2;
		dwDI = (uint32)(0x01120200 + 0x01000000*key + 0x00100000*phase);
		if(mpProxyData(wMPNo,dwDI,(HPARA)&dwValue,1))
		{
			dwValue = DWBin2Bcd(dwValue);
			pEnergy[len++]	= LLBYTE(dwValue);
			pEnergy[len++]	= LHBYTE(dwValue);
			pEnergy[len++]	= HLBYTE(dwValue);
			pEnergy[len++]	= HHBYTE(dwValue);
		}
	}
	else if ((dwPoint>=0x00BD0000)&&(dwPoint<=0x00BE0000))
	{
		uint32 dwValue;
		uint32 dwMask;

		dwMask = (uint32)(dwPoint-0x00BD0000);
		dwMask <<= 4;

		if(mpProxyData(wMPNo,(uint32)(0x01130200+dwMask),(HPARA)&dwValue,1))
		{
			dwValue = DWBin2Bcd(dwValue);
			pEnergy[len++]	= LLBYTE(dwValue);
			pEnergy[len++]	= LHBYTE(dwValue);
			pEnergy[len++]	= HLBYTE(dwValue);
			pEnergy[len++]	= HHBYTE(dwValue);
		}
	}
	else if ((dwPoint>=0x00C00000)&&(dwPoint<=0x00C10000))
	{
		uint32 dwValue;
		uint32 dwMask;

		dwMask = (uint32)(dwPoint-0x00C00000);
		dwMask <<= 4;

		if(mpProxyData(wMPNo,(uint32)(0x02130200+dwMask),(HPARA)&dwValue,1))
		{
			dwValue = DWBin2Bcd(dwValue);
			pEnergy[len++]	= LLBYTE(dwValue);
			pEnergy[len++]	= LHBYTE(dwValue);
			pEnergy[len++]	= HLBYTE(dwValue);
			pEnergy[len++]	= HHBYTE(dwValue);
		}
	}
	return bRc;
}

static BOOL GetPreciseEnergyData(uint16 wMPNo,uint32 dataID ,uint8 *pEnergy)
{//获取当前电能数据
	uint64 value[OOP_FULL_RATES],tmp64;
	int64 ldata64;
	uint32 tmp,oad=0;
	uint8 rated = (uint8)(dataID>>8);
	uint8 i;
	uint8 len = 0;
	BOOL bRc = FALSE;
    BOOL bSignBit = FALSE;
	uint16 oi = HIWORD(dataID);

	if((dataID >= 0x00600000) && (dataID <= 0x0067FF00))
	{//正向有功
		tmp = MDW(0,(HLBYTE(dataID)&0x0F)*0x10,0,0);
		oad = 0x00100400 + tmp;
	}
	else if((dataID >= 0x00680000) && (dataID <= 0x0068FF00))
	{
		oad = 0x00000400;
	}
	else
	{
		if((dataID&0xFF00FFFF) == 0)
		{
			if((HLBYTE(dataID)>=0x71)&&(HLBYTE(dataID)<=0x78))
			{
				tmp = MDW(0,(HLBYTE(dataID)-0x71)*0x10,0,0);
				oad = 0x00100400 + tmp;
			}
		}
	}
	if(oad)
	{
		bRc = mpProxyData(wMPNo,oad,(HPARA)value,ArraySize(value));
		if(bRc)
		{
			for(i=0; i<OOP_FULL_RATES; i++)
			{
				if((rated == 0xFF)||(i == rated))
				{
					bSignBit = FALSE;
					if(oi==0x0062 || oi==0x0063 || oi==0x0068)
					{
						ldata64 = (int64)value[i];
						if(ldata64 < 0)
						{
							bSignBit = TRUE;
							tmp64 = (uint64)(0-ldata64);
						}
						else
							tmp64 = value[i];
					}
					else
						tmp64 = value[i];
					tmp64 = DL64Bin2Bcd(tmp64);
					tmp = LODWORD(tmp64);
					pEnergy[len++] = LLBYTE(tmp);
					pEnergy[len++] = LHBYTE(tmp);
					pEnergy[len++] = HLBYTE(tmp);
					pEnergy[len++] = HHBYTE(tmp);
					tmp = HIDWORD(tmp64);
					pEnergy[len++] = (bSignBit ? (uint8)(0x80 | LLBYTE(tmp)) : LLBYTE(tmp));
				}
			}
		}
	}
	return bRc;
}

static BOOL GetCurXLData(uint16 wMPNo,uint32 dwPoint ,uint8 *pXL)
{//需量数据
	uint8 byRated=(uint8)(dwPoint>>8);
	uint32 dwNo=(uint8)(dwPoint>>16);
	TXL XL;
	uint32 dwBcd;
	uint8 i,num,startno;
	uint8 len = 0;
	uint8 signflag = 0;
	BOOL bRc = FALSE;

	startno = (dwNo-1)*5;
	num		= (byRated == 0xFF) ? OOP_FULL_RATES : 1;
	startno += (byRated == 0xFF) ? 0 : byRated;//兼容分费率读取
	for(i=0; i<num; i++)
	{
		if(mpReadXL(wMPNo,startno+i,&XL))
		{
#if(MUSER == MAR_HAI_NAN)
			if((startno == 10) || (startno == 15))
			{
				int32 lTmp;
				lTmp = (int32)XL.dwValue;
				if(lTmp < 0)
				{
					dwBcd = (uint32)(0 - lTmp);
					signflag = 0x80;
				}
				else
				{
					dwBcd = (uint32)lTmp;
					signflag = 0;
				}
			}
			else
			{
				dwBcd = XL.dwValue;
				signflag = 0;
			}
			dwBcd	= DWBin2Bcd(dwBcd);
			pXL[len++]	= LLBYTE(dwBcd);
			pXL[len++]	= LHBYTE(dwBcd);
			pXL[len++]	= (HLBYTE(dwBcd)|signflag);
			
			pXL[len++]	= Bin2Bcd(XL.Time.Min);
			pXL[len++]	= Bin2Bcd(XL.Time.Hour);
			pXL[len++]	= Bin2Bcd(XL.Time.Day);
			pXL[len++]	= Bin2Bcd(XL.Time.Mon);
			pXL[len++]	= Bin2Bcd((uint8)(XL.Time.wYear%100));
#else
			pXL[len++]	= Bin2Bcd(XL.Time.Min);
			pXL[len++]	= Bin2Bcd(XL.Time.Hour);
			pXL[len++]	= Bin2Bcd(XL.Time.Day);
			pXL[len++]	= Bin2Bcd(XL.Time.Mon);
			pXL[len++]	= Bin2Bcd((uint8)(XL.Time.wYear%100));
            if((startno >= 10) && (startno <= 19))
			{
				int32 lTmp;
				lTmp = (int32)XL.dwValue;
				if(lTmp < 0)
				{
					dwBcd = (uint32)(0 - lTmp);
					signflag = 0x80;
				}
				else
				{
					dwBcd = (uint32)lTmp;
					signflag = 0;
				}
			}
			else
			{
				dwBcd = XL.dwValue;
				signflag = 0;
			}
			dwBcd	= DWBin2Bcd(dwBcd);
			pXL[len++]	= LLBYTE(dwBcd);
			pXL[len++]	= LHBYTE(dwBcd);
			pXL[len++]	= (HLBYTE(dwBcd)|signflag);
#endif
			bRc = TRUE;
		}
		else
		{
			memset(&pXL[len],0xFF,8);
			len += 8;
		}
	}
	return bRc;
}

//0~2A~C电压、3~5A~C电流、6~9总及A~C有、10~13无功率、14~17总及A~C功率因素、
//18零序电流、19~21A~C电压相位角、22~24A~C电流相位角、25~28视在功率、29-电网频率
static BOOL GetCurYC ( uint16 wMPNo,uint32 dwPoint ,uint8 *pYC)
{
	int32 nYC;
	uint32 dwBcd;
	BOOL IsNegative = FALSE;
	uint8 i,num,startno;
	uint8 len = 0;
	BOOL bRc = FALSE;
	uint8 byRated = (uint8)(dwPoint>>8);

	if(((dwPoint >= 0x02010100) && (dwPoint <= 0x02010300)) || (dwPoint == 0x0201FF00))
	{//电压/频率
		startno = 0;
		num		= (byRated == 0xFF) ? 3 : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated-1;
		for(i=0; i<num; i++)
		{
			if(mpReadAI(wMPNo,startno+i,&nYC))
			{
				dwBcd	= DWBin2Bcd((uint32)nYC);
				pYC[len++]	= LLBYTE((uint32)dwBcd);
				pYC[len++]	= LHBYTE((uint32)dwBcd);
				bRc = TRUE;
			}
			else
			{
				memset(&pYC[len],0xFF,2);
				len += 2;
			}
		}
	}
	else if(((dwPoint >= 0x02020100)	&& (dwPoint <= 0x02020300)) || (dwPoint == 0x0202FF00))
	{//电流
		startno = 3;
		num		= (byRated == 0xFF) ? 3 : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated-1;
		for(i=0; i<num; i++)
		{
			if(mpReadAI(wMPNo,startno+i,&nYC))
			{
				IsNegative = FALSE;
				if(nYC < 0)
				{
					nYC	= 0-nYC;
					IsNegative = TRUE;
				}
				dwBcd	= DWBin2Bcd((uint32)nYC);
				pYC[len++]	= LLBYTE(dwBcd);
				pYC[len++]	= LHBYTE(dwBcd);
				pYC[len++]	= (HLBYTE(dwBcd)|((IsNegative==TRUE)?BIT7:0));
				bRc = TRUE;
			}
			else
			{
				memset(&pYC[len],0xFF,3);
				len += 3;
			}
		}
	}
	else if(((dwPoint >= 0x02030000)	&& (dwPoint <= 0x02030300)) || (dwPoint == 0x0203FF00))
	{//有功功率
		startno = 6;
		num		= (byRated == 0xFF) ? 4 : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadAI(wMPNo,startno+i,&nYC))
			{
				IsNegative = FALSE;
				if(nYC < 0)
				{
					nYC	= 0-nYC;
					IsNegative = TRUE;
				}
				dwBcd	= DWBin2Bcd((uint32)nYC);
				pYC[len++]	= LLBYTE(dwBcd);
				pYC[len++]	= LHBYTE(dwBcd);
				pYC[len++]	= (HLBYTE(dwBcd)|((IsNegative==TRUE)?BIT7:0));
				bRc = TRUE;
			}
			else
			{
				memset(&pYC[len],0xFF,3);
				len += 3;
			}
		}
	}
	else if(((dwPoint >= 0x02040000)	&& (dwPoint <= 0x02040300)) || (dwPoint == 0x0204FF00))
	{//无功功率
		startno = 10;
		num		= (byRated == 0xFF) ? 4 : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadAI(wMPNo,startno+i,&nYC))
			{
				IsNegative = FALSE;
				if(nYC < 0)
				{
					nYC	= 0-nYC;
					IsNegative = TRUE;
				}
				dwBcd	= DWBin2Bcd((uint32)nYC);
				pYC[len++]	= LLBYTE(dwBcd);
				pYC[len++]	= LHBYTE(dwBcd);
				pYC[len++]	= (HLBYTE(dwBcd)|((IsNegative==TRUE)?BIT7:0));
				bRc = TRUE;
			}
			else
			{
				memset(&pYC[len],0xFF,3);
				len += 3;
			}
		}
	}
	else if(((dwPoint >= 0x02050000) && (dwPoint <= 0x02050300)) || (dwPoint == 0x0205FF00))
	{//视在功率
		startno = 25;
		num		= (byRated == 0xFF) ? 4 : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadAI(wMPNo,startno+i,&nYC))
			{
				IsNegative = FALSE;
				if(nYC < 0)
				{
					nYC	= 0-nYC;
					IsNegative = TRUE;
				}
				dwBcd	= DWBin2Bcd((uint32)nYC);
				pYC[len++]	= LLBYTE(dwBcd);
				pYC[len++]	= LHBYTE(dwBcd);
				pYC[len++]	= (HLBYTE(dwBcd)|((IsNegative==TRUE)?BIT7:0));
				bRc = TRUE;
			}
			else
			{
				memset(&pYC[len],0xFF,3);
				len += 3;
			}
		}
	}
	else if(((dwPoint >= 0x02060000)	&& (dwPoint <= 0x02060300)) || (dwPoint == 0x0206FF00))
	{//功率因数
		startno = 14;
		num		= (byRated == 0xFF) ? 4 : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated;
		for(i=0; i<num; i++)
		{
			if(mpReadAI(wMPNo,startno+i,&nYC))
			{
				IsNegative = FALSE;
				if(nYC < 0)
				{
					nYC	= 0-nYC;
					IsNegative = TRUE;
				}
				dwBcd	= DWBin2Bcd((uint32)nYC);
				pYC[len++]	= LLBYTE(dwBcd);
				pYC[len++]	= (LHBYTE(dwBcd)|((IsNegative==TRUE)?BIT7:0));
				bRc = TRUE;
			}
			else
			{
				memset(&pYC[len],0xFF,2);
				len += 2;
			}
		}
	}
	else if(((dwPoint >= 0x02070100)	&& (dwPoint <= 0x02070600)) || (dwPoint == 0x0207FF00))
	{//相位角
		startno = 19;
		num		= (byRated == 0xFF) ? 6 : 1;
		startno +=(byRated == 0xFF) ? 0 : byRated-1;
		{//针对电表测量点相位角，直抄后，转换成CSG上行规约结构保存
			if(wMPNo > 0)
			{
				uint8 buff[128]={0};
				uint32 oad = 0x0207FF00;
				uint8 *pangle = &buff[0];
				if(bDirectGetData(wMPNo,&oad,1,buff,NULL))
				{
					uint16 wAngle;
					uint8 byNo;
					uint16 vol_angle[3] = {0};
					CSG_METER_T *p_mp = pGetMeter(wMPNo);
					
					if(p_mp && (p_mp->cfg.extend.linetype == 3))
					{//三相三线
						vol_angle[0] = 0;
						vol_angle[1] = 0;
						vol_angle[2] = 3000;
					}
					else
					{//默认三相四线
						vol_angle[0] = 0;
						vol_angle[1] = 2400;
						vol_angle[2] = 1200;
					}
					
					for(byNo=0; byNo<3; byNo++)
					{
						WriteYC(wMPNo,19+byNo,vol_angle[byNo]);
					}
					for(byNo=0;byNo<3;byNo++)
					{//将BCD转化为二进制
						wAngle = MW(pangle[1],pangle[0]);
						if(IsBCD(wAngle))
						{
							wAngle = WBcd2Bin(wAngle);
							wAngle += vol_angle[byNo];
							wAngle = (wAngle >= 3600) ? (wAngle-3600) : wAngle;
							WriteYC(wMPNo,22+byNo,wAngle);
						}
						pangle += 2;
					}
				}
			}
		}
		for(i=0; i<num; i++)
		{
			if(mpReadAI(wMPNo,startno+i,&nYC))
			{
				dwBcd	= DWBin2Bcd((uint32)nYC);
				pYC[len++]	= LLBYTE(dwBcd);
				pYC[len++]	= LHBYTE(dwBcd);
				bRc = TRUE;
			}
			else
			{
				memset(&pYC[len],0xFF,2);
				len += 2;
			}
		}
	}
	else if (dwPoint == 0x02800001)
	{//零线电流
		if(mpReadAI(wMPNo,30,&nYC))
		{
			IsNegative = FALSE;
			if(nYC < 0)
			{
				nYC	= 0-nYC;
				IsNegative = TRUE;
			}
			dwBcd	= DWBin2Bcd((uint32)nYC);
			pYC[len++]	= LLBYTE(dwBcd);
			pYC[len++]	= LHBYTE(dwBcd);
			pYC[len++]	= (HLBYTE(dwBcd)|((IsNegative==TRUE)?BIT7:0));
			return TRUE;
		}
	}
	else if (dwPoint == 0x02800002)
	{//电网频率
		if(mpReadAI(wMPNo,29,&nYC))
		{
			dwBcd	= DWBin2Bcd((uint32)nYC);
			pYC[0]	= LLBYTE(dwBcd);
			pYC[1]	= LHBYTE(dwBcd);
			return TRUE;
		}
	}
	else if (dwPoint == 0x0280010D)
	{//零序电流
		if(mpReadAI(wMPNo,18,&nYC))
		{
			dwBcd	= DWBin2Bcd((uint32)nYC);
			pYC[0]	= LLBYTE(dwBcd);
			pYC[1]	= LHBYTE(dwBcd);
			pYC[2]	= HLBYTE(dwBcd);
			return TRUE;
		}
	}
	else if (dwPoint == 0x02800003)
	{//一分钟平均功率
		if(mpProxyData(wMPNo,0x20070200,(HPARA)&nYC,1))
		{
			dwBcd	= DWBin2Bcd((uint32)nYC);
			pYC[0]	= LLBYTE(dwBcd);
			pYC[1]	= LHBYTE(dwBcd);
			pYC[2]	= HLBYTE(dwBcd);
			return TRUE;
		}
	}
	else if((dwPoint >= 0x02800004)&&(dwPoint <= 0x02800006))
	{//当前有功需量/无功需量/视在需量
		uint32 value;
		if(mpProxyData(wMPNo,(0x20170200+(dwPoint-0x02800004)*0x10000),(HPARA)&value,1))
		{
			value	= DWBin2Bcd(value);
			pYC[0]	= LLBYTE(value);
			pYC[1]	= LHBYTE(value);
			pYC[2]	= HLBYTE(value);
			bRc = TRUE;
		}
	}
	return bRc;
}

static BOOL GetMetCfg ( uint16 wMPNo,uint32 dwPoint ,uint8 *pCfg)
{
uint32 dwData;
BOOL bRc=FALSE;

	if((dwPoint == 0xE1000003)||(dwPoint == 0xE1000004))
	{
		if(!mpReadMetCfg(wMPNo,(dwPoint-0xE1000002),&dwData))
			dwData	= 0xFFFFFFFF;
		else
			bRc		= TRUE;
		DataofDB2CSGBCD(sizeof(T3Bytes),pCfg,&dwData);
	}
	return bRc;
}

//获取当日/月流量
static BOOL GetCurRTUFlow(uint32 dwPoint,uint8 *pData)
{
uint32 dwFlow;
uint8 byType=1;

	if(LLBYTE(dwPoint) == 0x11)
		byType	= 0;
	if(sys_ReadRSta(8,byType,&dwFlow))
	{
		dwFlow	/= 1024;
		dwFlow	= DWBin2Bcd(dwFlow);
		pData[0]= LLBYTE(dwFlow);
		pData[1]= LHBYTE(dwFlow);
		if(byType)
			pData[2]= HLBYTE(dwFlow);
		return TRUE;
	}
	return FALSE;
}

//获取日/月流量
static BOOL GetFrzRTUFlow(uint32 dwPoint,uint8 *pData)
{
TTime Time;
BOOL bRc;
uint32 dwFlow;

	GetTime(&Time);
	Time.Hour	= 0;
	Time.Min	= 0;
	if(LLBYTE(dwPoint) == 0x14)
	{//上月冻结
		Time.Day= 1;
		Time.Mon--;
		if(Time.Mon == 0)
		{
			Time.wYear--;
			Time.Mon	= 12;
		}
		bRc	= sys_ReadMStaMM(MTP_STA,&Time,8,(uint8*)&dwFlow);
	}
	else
		bRc	= sys_ReadDStaMM(MTP_STA,&Time,8,(uint8*)&dwFlow);

	if(bRc)
	{
		dwFlow	/= 1024;
		dwFlow	= DWBin2Bcd(dwFlow);
		pData[0]= LLBYTE(dwFlow);
		pData[1]= LHBYTE(dwFlow);
		if(LLBYTE(dwPoint) == 0x14)
			pData[2]= HLBYTE(dwFlow);
		return TRUE;
	}
	return FALSE;
}

static BOOL GetFrzMRsetNo(uint32 dwPoint,uint8 *pData)
{
TTime Time;
BOOL bRc;
uint32 dwTmp;

	if(LLBYTE(dwPoint) == 0x16)
	{//当月复位次数
		bRc = sys_ReadRSta(1,1,&dwTmp);
	}
	else
	{//上月复位次数
		GetTime(&Time);
		Time.Hour	= 0;
		Time.Min	= 0;
		Time.Day= 1;
		Time.Mon--;
		if(Time.Mon == 0)
		{
			Time.wYear--;
			Time.Mon	= 12;
		}
		bRc = sys_ReadMStaMM(MTP_STA,&Time,1,(uint8 *)&dwTmp);
	}
	if(bRc)
	{
		dwTmp = DWBin2Bcd(dwTmp);
		pData[0]= LLBYTE(dwTmp);
		pData[1]= LHBYTE(dwTmp);
		return TRUE;
	}
	return FALSE;
}

//获取电表状态字
static BOOL GetCurMeterSW(uint16 wMPNo,uint32 dwPoint,uint8 *pData)
{
uint8 byNo=(uint8)(dwPoint);
uint32 dwData;
uint8 byI;

	if (byNo == 0xFF)
	{
		for (byI=0;byI<7;byI++)
		{
			if(mpReadMeterData(wMPNo,(uint32)(10+byI),&dwData))
			{
				pData[byI*2+0]	= LLBYTE(dwData);
				pData[byI*2+1]	= LHBYTE(dwData);
			}
		}
		return TRUE;
	}
	else
	{
		byNo	+= 9;
		if(mpReadMeterData(wMPNo,byNo,&dwData))
		{
			pData[0]	= LLBYTE(dwData);
			pData[1]	= LHBYTE(dwData);
			return TRUE;
		}
		return FALSE;
	}
}

BOOL GetSysSignal(uint8 *pData)
{
	uint8 signal=0;

	link_getData(MDW2(PORT_SERIAL,MW(0,12)),2,(HPARA)&signal,sizeof(uint8));
	pData[0] = Bin2Bcd(signal);
	return TRUE;
}

//获取ABC/ 失压 失流 潮流反向 总次数及累计时间
static BOOL GetCurABCVCExc(uint16 wMPNo,uint32 dwPoint,uint8 *pData)
{
uint8 byNo=0,byI,byLen=0;
uint32 dwTmp;
BOOL bRc=FALSE;

	if(HLBYTE(dwPoint) == 0x0B)
		byNo	= 6;
	else if(HLBYTE(dwPoint) == 0x0E)
		byNo	= 12;
	for(byI=0;byI<6;byI++)
	{
		if(mpCSGReadAIEx(wMPNo,byI+byNo,&dwTmp))
		{
			dwTmp	= DWBin2Bcd(dwTmp);
			pData[byLen]	= LLBYTE(dwTmp);
			pData[byLen+1]	= LHBYTE(dwTmp);
			pData[byLen+2]	= HLBYTE(dwTmp);
			bRc		= TRUE;
		}
		byLen	+= 3;
	}
	return bRc;
}

static BOOL CSGReadUnbal(uint8 byDMType,uint8 byType,uint32 dwNo,uint32 * dwSecs,uint32 *pData)
{
TMM mm = {0};
BOOL bRc = FALSE;

	if(MTP_MM == byType)
	{
		bRc = 	mpCSGReadUnbal(byDMType,byType,dwNo,(uint8 *)&mm);
		*dwSecs = Time2Sec(&mm.tTime);
		*pData = mm.dwValue;
	}
	else
		bRc = mpCSGReadUnbal(byDMType,byType,dwNo,(uint8*)pData);

	return bRc;
}

#ifdef FUNC_VPP
static BOOL _vppUnDirectData(uint32 *pDIList,uint8 Num)
{
	uint8 byI;
	
	for (byI=0;byI<Num;byI++)
	{
		if((pDIList[byI] == 0x022502ff)||(pDIList[byI] == 0x022503ff)||(pDIList[byI] == 0x022507ff))
			return TRUE;
	}
	return FALSE;
}
#endif

static BOOL GetDirectData(uint32 *pDIList,uint8 Num)
{//是否直抄表计数据
	uint8 byI;
	uint8 byType;
	uint8 byData;

	for (byI=0;byI<Num;byI++)
	{
		if(HIWORD(pDIList[byI]) == 0x0207)
		{//相位角不直抄
			break;
		}
		byType = HHBYTE(pDIList[byI]);
		byData = HLBYTE(pDIList[byI]);
		if (byType == 0x06)												//负荷记录
		{
			if (byData > 0x21)
				break;
		}
		else if (byType == 0x07)										//安全认证
		{
			if (byData < 0x80)
				break;
		}
		else if (byType == 0xE0)										//终端参数
			break;
		else if (byType == 0xE1)										//终端特有数据
		{
			if ((LLBYTE(pDIList[byI])<0x60) || (LLBYTE(pDIList[byI])>0x63))
				break;
		}
		else if (byType == 0xEE)										//自定义数据
			break;
		else if (byType == 0xEF)										//自定义数据
			break;
	}
	if (byI < Num)
		return FALSE;
	else
		return TRUE;
}

#ifdef FUNC_VPP
static uint8 _vpp_fnIndex(uint16 mpno,uint32 dataID)
{
	TCSG2019 *p = (TCSG2019*)GethGy();
	uint8 index = 0;

	if(p->vppInfo.dataId)
	{
		if((p->vppInfo.dataId == dataID)&&(p->vppInfo.mpno == mpno))
		{
			index = p->vppInfo.index;
			p->vppInfo.index++;
		}
		else
		{
			p->vppInfo.index=0;
			p->vppInfo.dataId = dataID;
			p->vppInfo.mpno = mpno;
		}
	}
	else
	{
		p->vppInfo.dataId = 1;
		p->vppInfo.index=0;
		p->vppInfo.dataId = dataID;
		p->vppInfo.mpno = mpno;
	}
	return index;
}
#endif

void DealAfn0C(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
	TCSG2019 *p = (TCSG2019*)GethGy();
	TCSG_DATA_SHELL_BASE shBaseDwn;
	TCSG_DATA_SHELL_BASE shBaseUp;
	TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
	TCSG_POINT afnPoint;
	FLAG_ARRAY_UNION uArray;
	FatchMPandDIEx	*pDI = p->pMPandDI.DI2MP;
	FatchMPandDIEx mpDI;
	TTime tTime;
	BOOL bRc = FALSE;
	uint8 *pRx = NULL;													//pRx对应byRxBuf
	uint8 *pBuf = NULL;													//pBuf对应shBaseUp
	uint8 *pData = NULL;
	uint8 byRxBuf[512];													//透抄接收缓冲区
	uint8 byI;
	uint8 byBlockLen;
	uint16 wMPNo;
	uint16 wPn;
	uint32 dwCurDI;
	uint8 byEDC;
	uint32 dwSecs;
	uint32 dwTmp;
	uint32 dwRxDI;

	CHECKPTR0( pAfnBaseDwn );
	CHECKPTR0( p );
	memset(&p->pMPandDI,0,sizeof(p->pMPandDI));
	memset(&byRxBuf,0xFF,sizeof(byRxBuf));
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_0C ))
		return;
	//组上行帧
	if ( WR_OK == SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_0C, pAfnBaseDwn ) )
	{
		if (GetMPandDI(&shBaseDwn,p->pnArray))
		{
			for(wPn = 0; wPn < p->pMPandDI.wMPNum; wPn++)
			{
				byEDC = 0;
				wMPNo = p->pnArray[wPn];								//获取当前测量点号
				mpDI = pDI[wMPNo];
				if (wMPNo == 0)
					bRc = FALSE;
				else if (wMPNo == 2000)
					bRc = FALSE;
				else if (csg_mp_IsGy97(wMPNo))
					bRc = FALSE;
#ifdef FUNC_VPP
				else if(_vppUnDirectData(mpDI.DI,mpDI.byDINum))
					bRc = FALSE;
#endif
				else
					bRc = GetDirectData(mpDI.DI,mpDI.byDINum);

				if(bRc)
				{
#ifdef FUNC_LVTS
					BOOL check = FALSE;

					if (wMPNo >= 1600 && wMPNo <= 1611)
					{
						if(FzStatus.Fzmp_Regisvalid & (1 << (wMPNo - 1600)))//分支测量点被屏蔽
						{//向业务APP请求数据
							check =TRUE;
						}
					}
					else if (wMPNo >= 1640 && wMPNo <= 1651)
					{
						if(FzStatus.Fzsensormp_Regisvalid & (1 << (wMPNo - 1640)))//分支感应模块测量点被屏蔽
						{
							check =TRUE;
						}
					}
				
					if(check == TRUE)
					{
						uint32 dwLen;
						for (byI=0;byI<mpDI.byDINum;byI++)
						{
							dwCurDI = mpDI.DI[byI];
							if(push_FzGetRealData(wMPNo,mpDI.DI[byI],2000) == TRUE)
							{
								pRx = FzDatas.databuff;
								dwLen = GetAttachSize();
								
								AddUnitID(pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
								MoveNext(&shBaseUp,ATE_UNIT_ID,0);
								
								if (HaveRate(dwCurDI))
								{
									*(uint8*)Data(&shBaseUp) = 0x04;
									MoveNext( &shBaseUp, ATE_RATECNT, 0 );
								}
								
								memcpy(Data(&shBaseUp),pRx,dwLen+GetAfn0CDISize(&shBaseUp,dwCurDI));
								SetAttachSize(dwLen);
								MoveNext(&shBaseUp,AT_AFN_0C,dwCurDI);
							}
							else
							{
								AddUnitID(pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
								MoveNext(&shBaseUp,ATE_UNIT_ID,0);
								if (HaveRate(dwCurDI))
								{
									*(uint8*)Data(&shBaseUp) = 0x04;
									MoveNext(&shBaseUp,ATE_RATECNT,0);
								}
								MoveNext(&shBaseUp,AT_AFN_0C,dwCurDI);
							}
						}
					}
					else
#endif
					{
						memset(byRxBuf,0xFF,sizeof(byRxBuf));
						bRc = bDirectGetData(wMPNo,mpDI.DI,mpDI.byDINum,byRxBuf,NULL);
						if (bRc && (mpDI.byDINum > 1))
						{
							uint16 wOffset = 0;

							//组合抄读先校验再组上行帧，任一块异常则统一重新单个透传
							for (byI=0;byI<mpDI.byDINum;byI++)
							{
								if (wOffset >= sizeof(byRxBuf))
								{
								    bRc = FALSE;
								    break;
								}
								pRx = byRxBuf+wOffset;
								byBlockLen = pRx[0];
								if ((byBlockLen < sizeof(uint32)) || (wOffset+1+byBlockLen > sizeof(byRxBuf)))
								{
									bRc = FALSE;
									break;
								}
								memcpy(&dwRxDI,pRx+1,sizeof(dwRxDI));
								if (dwRxDI != mpDI.DI[byI])
								{
									bRc = FALSE;
									break;
								}
								wOffset += byBlockLen+1;
								if (byI+1 < mpDI.byDINum)
								{
									if ((wOffset >= sizeof(byRxBuf)) || (byRxBuf[wOffset] != 0xBB))
									{
										bRc = FALSE;
										break;
									}
									wOffset++;
								}
							}
						}
						if (bRc)
						{
							pRx = byRxBuf;
							if (mpDI.byDINum == 1)
							{
								uint32 len = GetAttachSize();
								dwCurDI = mpDI.DI[0];

								AddUnitID(pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
								MoveNext(&shBaseUp,ATE_UNIT_ID,0);

								if (HaveRate(dwCurDI))
								{
									*(uint8*)Data(&shBaseUp) = 0x04;
									MoveNext( &shBaseUp, ATE_RATECNT, 0 );
								}

								memcpy(Data(&shBaseUp),pRx,len+GetAfn0CDISize(&shBaseUp,dwCurDI));
								SetAttachSize(len);
								MoveNext(&shBaseUp,AT_AFN_0C,dwCurDI);
							}
							else
							{
								for (byI=0;byI<mpDI.byDINum;byI++)
								{
									byBlockLen = pRx[0];

									dwCurDI = mpDI.DI[byI];
									AddUnitID(pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
									MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );

									if (HaveRate(dwCurDI))
									{
										*(uint8*)Data(&shBaseUp) = 0x04;
										MoveNext(&shBaseUp,ATE_RATECNT,0);
									}

									pData = pRx + 1 + sizeof(uint32);
									memcpy(Data(&shBaseUp),pData,byBlockLen-sizeof(uint32));

									pRx += (uint32)(byBlockLen+sizeof(uint8));
									if ((uint8)(mpDI.byDINum-byI) > 1)
										pRx += sizeof(uint8);							//跳过BB

									MoveNext(&shBaseUp,AT_AFN_0C,dwCurDI);
								}
							}
						}
						else if (mpDI.byDINum >= 2)
						{
							uint32 dwLen;
							for (byI=0;byI<mpDI.byDINum;byI++)
							{
								dwCurDI = mpDI.DI[byI];
								memset(byRxBuf,0xFF,sizeof(byRxBuf));
								if (bDirectGetData(wMPNo,&dwCurDI,1,byRxBuf,NULL))
								{
									pRx = byRxBuf;
									dwLen = GetAttachSize();

									AddUnitID(pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
									MoveNext(&shBaseUp,ATE_UNIT_ID,0);

									if (HaveRate(dwCurDI))
									{
										*(uint8*)Data(&shBaseUp) = 0x04;
										MoveNext( &shBaseUp, ATE_RATECNT, 0 );
									}

									memcpy(Data(&shBaseUp),pRx,dwLen+GetAfn0CDISize(&shBaseUp,dwCurDI));
									SetAttachSize(dwLen);
									MoveNext(&shBaseUp,AT_AFN_0C,dwCurDI);
								}
								else
								{
									AddUnitID(pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
									MoveNext(&shBaseUp,ATE_UNIT_ID,0);
									if (HaveRate(dwCurDI))
									{
										*(uint8*)Data(&shBaseUp) = 0x04;
										MoveNext(&shBaseUp,ATE_RATECNT,0);
									}
									MoveNext(&shBaseUp,AT_AFN_0C,dwCurDI);
								}
							}
						}
						else
						{
							for (byI=0;byI<mpDI.byDINum;byI++)
							{
								dwCurDI = mpDI.DI[byI];
								AddUnitID(pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
								MoveNext(&shBaseUp,ATE_UNIT_ID,0);
								if (HaveRate(dwCurDI))
								{
									*(uint8*)Data(&shBaseUp) = 0x04;
									MoveNext(&shBaseUp,ATE_RATECNT,0);
								}
								MoveNext(&shBaseUp,AT_AFN_0C,dwCurDI);
							}
						}
					}
				}
                else
				{
					for(byI = 0;byI <mpDI.byDINum;byI++)
					{
						dwCurDI = mpDI.DI[byI];						//DI值
						AddUnitID( pAfnBaseDwn,&shBaseUp,dwCurDI,wMPNo,GetAfn0CDISize(&shBaseUp,dwCurDI));
						MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );			//上行帧滚动
						if (HaveRate(dwCurDI))							//数据块添加费率数
						{
							*(uint8*)Data(&shBaseUp) = 0x04;
							MoveNext( &shBaseUp, ATE_RATECNT, 0 );
						}
						switch(dwCurDI)
						{
						case 0x00900100: //剩余电量
						case 0x00900101: //透支电量
							{
								DLONG nleftDD=0;
								uint32 leftDD=0;

								pBuf	= (uint8*)Data(&shBaseUp);
								if(p->pnArray[wPn] == 0)
								{
									if(ctrlReadLeftDD((DLONG *)&nleftDD))
									{
										if((nleftDD >= 0)&&(dwCurDI == 0x00900100))
											leftDD = (uint32)nleftDD;
										else if((nleftDD < 0)&&(dwCurDI == 0x00900101))
										{
											nleftDD*=-1;
											leftDD = (uint32)nleftDD;
										}
									}
								}
								leftDD	= DWBin2Bcd(leftDD*100);
								pBuf[0]	= LLBYTE(leftDD);
								pBuf[1]	= LHBYTE(leftDD);
								pBuf[2]	= HLBYTE(leftDD);
								pBuf[3]	= HHBYTE(leftDD);
							}
							break;
						case 0xE1009D00: //终端采集电表时间等参数
							{
								uint32 sendTime,revTime,metTime,diffTime;
								TTime tTime;

								afnPoint.pDIE1009D00 = (TCSG_E1009D00*)Data(&shBaseUp);
								if(getMetDiffTime(p->pnArray[wPn],&sendTime,&revTime,&metTime))
								{
									Sec2Time(sendTime,&tTime);
									CSG_DTToTimeSmHDMY(&afnPoint.pDIE1009D00->T1,&tTime,TD21);
									Sec2Time(revTime,&tTime);
									CSG_DTToTimeSmHDMY(&afnPoint.pDIE1009D00->T2,&tTime,TD21);
									Sec2Time(metTime,&tTime);
									CSG_DTToTimeSmHDMY(&afnPoint.pDIE1009D00->T3,&tTime,TD21);
									dealMetDiffTime(sendTime,revTime,metTime,&diffTime,&afnPoint.pDIE1009D00->byTimeValid);
									DataofDB2CSGBCD(sizeof(uint32),&afnPoint.pDIE1009D00->dwDiffSec,&diffTime);
									bRc =TRUE;
								}
							}
							break;
						case 0x03300000: //编程总次数
						case 0x03300200: //需量清零总次数
							pBuf	= (uint8*)Data(&shBaseUp);
							bRc		= mpReadMeterData(p->pnArray[wPn],LHBYTE(dwCurDI)+1,&dwTmp);
							if(bRc)
							{
								dwTmp	= DWBin2Bcd(dwTmp);
								pBuf[0] = LLBYTE(dwTmp);
								pBuf[1] = LHBYTE(dwTmp);
								pBuf[2] = HLBYTE(dwTmp);
							}
							break;
						case 0xE1800001: //终端状态字
							if(p->pnArray[wPn] == 0)
							{
								uint16	wTmp = (uint16)sysTerStatus();
								memcpy(Data(&shBaseUp),&wTmp,sizeof(uint16));
								bRc = TRUE;
							}
							break;
						case 0xE1800002://最大脉冲量路数
							if(p->pnArray[wPn] == 0)
							{
								uint8 pulsenum = 6;
								memcpy(Data(&shBaseUp),&pulsenum,sizeof(uint8));
							}
							bRc = TRUE;
							break;
						case 0xE1800003://串行通信端口数量
							if(p->pnArray[wPn] == 0)
							{
								uint8 serialnum = 3;
								memcpy(Data(&shBaseUp),&serialnum,sizeof(uint8));
							}
							bRc = TRUE;
							break;
						case 0xE1800004://支持最大测量点数
							if(p->pnArray[wPn] == 0)
							{
								uint16 maxnum = CSG_MAX_MP_NUM;
								maxnum = WBin2Bcd(maxnum);
								memcpy(Data(&shBaseUp),&maxnum,sizeof(uint16));
							}
							bRc = TRUE;
							break;
						case 0xE1800005://测量点总数
						case 0xE1800006://终端普通用户总数
						case 0xE1800007://终端多功能表总数
						case 0xE1800008://终端重点用户总数
							if(p->pnArray[wPn] == 0)
							{
								uint16 wTmp = WBin2Bcd(GetMPNum((uint8)(dwCurDI-0xE1800005),NULL));//针对广东主站修改

								memcpy(Data(&shBaseUp),&wTmp,sizeof(uint16));
								bRc = TRUE;
							}
							break;
						case 0xE1800009://终端抄表信息
							if(p->pnArray[wPn] == 0)
							{
								TTime nowTime;
								afnPoint.pDIE1800009 = (TCSG_E1800009*)Data(&shBaseUp);
								afnPoint.pDIE1800009->wReadMeterCnt = WBin2Bcd(GetMPNum(0,NULL));//WBin2Bcd(csg_mp_GetNumInPort(0x1F,NULL));
								afnPoint.pDIE1800009->wRSuccessCnt	= WBin2Bcd(getFailNum(0,TRUE));//WBin2Bcd(GetSuccNum(0,0x1F));
								GetTime(&nowTime);
								Sec2Time(gVars.dwStartUpTime,&tTime);
								if((nowTime.Mon == tTime.Mon) && (nowTime.Day == tTime.Day))
								{//上电当天，回复启动时间
									CSG_DTToTimeSmHDMY(&afnPoint.pDIE1800009->tStart,&tTime,TD21);
								}
								else
								{//回复当前时间（规整到0点0分）
									nowTime.Hour = 0;
									nowTime.Min  = 0;
									nowTime.Sec  = 0;
									CSG_DTToTimeSmHDMY(&afnPoint.pDIE1800009->tStart,&nowTime,TD21);
								}	
								bRc = TRUE;
							}
							break;
						case 0xE1800018://本地模块信息
							afnPoint.pDIE1800018 = (TCSG_E1800018*)Data(&shBaseUp);
							if(p->pnArray[wPn] == 0)
							{
								uint8 index = module_getFunIndex(MODULE_TYPE_LOCAL,1);

								if(0xFF != index)
								{
									uint8 ver[3]={0};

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
							bRc = TRUE;
							break;
						case 0xE1800010://本日线损率
							if(p->pnArray[wPn] == 0)
							{
								afnPoint.pDIE1800010 = (TCSG_E1800010*)Data(&shBaseUp);
								//to do 暂时回复为0
								memset(afnPoint.pDIE1800010,0,sizeof(TCSG_E1800010));
							}
							break;
						case 0xE1800015://信号强度
							if(p->pnArray[wPn] == 0)
								bRc	= GetSysSignal(Data(&shBaseUp));
							break;
						case 0xE180001C://备用电池电量百分比
							if(p->pnArray[wPn] == 0)
							{
								TCapNow nowInfo;

								afnPoint.pDIE180001C = (TCSG_E180001C*)Data(&shBaseUp);
								if(module_getData(5,1,(HPARA)&nowInfo))
									afnPoint.pDIE180001C->power = WBin2Bcd((uint16)(nowInfo.power*10));
							}
							break;
						case 0xE1800020://重点用户
							if(p->pnArray[wPn] == 0)
							{
								afnPoint.pDIE1800020 = (TCSG_E1800020*)Data(&shBaseUp);
								csg_mp_GetVipList(afnPoint.pDIE1800020->wVipMPNo,20);
							}
							break;
						case 0xE1800021://测量点参数MD5校验码
							afnPoint.pDIE1800021 = (TCSG_E1800021*)Data(&shBaseUp);
							csg_mp_GetMD5(wMPNo,afnPoint.pDIE1800021->para_md5,16);
							break;
						case 0xE1800022://拓扑关系摘要信息
							if(p->pnArray[wPn] == 0)
							{
								//todo 载波深化应用
								memset((uint8*)Data(&shBaseUp),0,sizeof(uint32));
							}
							break;
						case 0xE1800023:
							if(p->pnArray[wPn] == 0)
							{
								afnPoint.pDIE1800023 = (TCSG_E1800023 *)Data(&shBaseUp);
								//todo 载波深化应用
								afnPoint.pDIE1800023->total = 0;
								afnPoint.pDIE1800023->num = 0;
								afnPoint.pDIE1800023->starNum = 1;
								//更新数据长度
								SetAttachSize(0);
							}
							break;
						case 0xE180002E: //CCO网络是否支持分钟采集
                            if(p->pnArray[wPn] == 0)
							{
								pBuf = (uint8*)Data(&shBaseUp);
								pBuf[0] = gVars.deepenapp.minute_CCO;
							}
							break;
						case 0xE1800030: //系统运行信息
							if(p->pnArray[wPn] == 0)
							{
								uint32 nvalue;

								afnPoint.pDIE1800030 = (TCSG_E1800030*)Data(&shBaseUp);
								afnPoint.pDIE1800030->cpu_temp = WBin2Bcd((uint16)get_cpu_temp());
								nvalue = (uint32)calculate_cpu_usage();
								nvalue = DWBin2Bcd(nvalue);
								afnPoint.pDIE1800030->cpu_usage_rate.by3Bytes[0] = LLBYTE(nvalue);
								afnPoint.pDIE1800030->cpu_usage_rate.by3Bytes[1] = LHBYTE(nvalue);
								afnPoint.pDIE1800030->cpu_usage_rate.by3Bytes[2] = HLBYTE(nvalue);

								nvalue = calculate_memory_usage(NULL);
								nvalue = DWBin2Bcd(nvalue);
								afnPoint.pDIE1800030->mem_usage_rate = LOWORD(nvalue);

								nvalue = calculate_disk_usage(NULL);
								nvalue = DWBin2Bcd(nvalue);
								afnPoint.pDIE1800030->disk_usage_rate.by3Bytes[0] = LLBYTE(nvalue);
								afnPoint.pDIE1800030->disk_usage_rate.by3Bytes[1] = LHBYTE(nvalue);
								afnPoint.pDIE1800030->disk_usage_rate.by3Bytes[2] = HLBYTE(nvalue);
							}
							break;
						case 0xE1800031: //内存、磁盘使用量
							if(p->pnArray[wPn] == 0)
							{
								uint32 memTotal,flashTotal;

								afnPoint.pDIE1800031 = (TCSG_E1800031*)Data(&shBaseUp);
								calculate_memory_usage(&memTotal);
								memTotal = DWBin2Bcd(memTotal);
								afnPoint.pDIE1800031->mem_usage.by3Bytes[0] = LLBYTE(memTotal);
								afnPoint.pDIE1800031->mem_usage.by3Bytes[1] = LHBYTE(memTotal);
								afnPoint.pDIE1800031->mem_usage.by3Bytes[2] = HLBYTE(memTotal);

								calculate_disk_usage(&flashTotal);
								flashTotal = DWBin2Bcd(flashTotal);
								afnPoint.pDIE1800031->disk_usage.by3Bytes[0] = LLBYTE(flashTotal);
								afnPoint.pDIE1800031->disk_usage.by3Bytes[1] = LHBYTE(flashTotal);
								afnPoint.pDIE1800031->disk_usage.by3Bytes[2] = HLBYTE(flashTotal);

								afnPoint.pDIE1800031->sys_runsec = DWBin2Bcd(GetRSecs());
							}
							break;
						case 0xE1800032://终端APP列表信息
							if(p->pnArray[wPn] == 0)
							{
								afnPoint.pDIE1800032 = (TCSG_E1800032 *)Data(&shBaseUp);
								if(getAppInfo((uint8 *)afnPoint.pDIE1800032,0))
									SetAttachSize(Bcd2Bin(afnPoint.pDIE1800032->num)*sizeof(TCSGAppInfo));
							}
							break;
						case 0xE1800033://台区识别状态
							if(p->pnArray[wPn] == 0)
								bRc = getAreaDiscernSta(Data(&shBaseUp));
							break;
						case 0xE1800050://负荷控制回路断线检测结果
							if(p->pnArray[wPn] == 0)
							{
								uint32 data;
								uint16 mpno;
								uint8 i;
								afnPoint.pDIE1800050 = (TCSG_E1800050 *)Data(&shBaseUp);

								for(i=0;i<12;i++)
								{
									mpno = dualchan_getMpno(i);
									if(mpno!=0xFFFF)
									{
										afnPoint.pDIE1800050->dxInfo[i].mpno = WBin2Bcd(mpno);
										if(dualchan_getData(i,1,&data))
											afnPoint.pDIE1800050->dxInfo[i].status = !(data);
									}
								}
							}
							break;
						case 0xE1800051://负荷控制状态字
							if(p->pnArray[wPn] == 0)
							{//
								afnPoint.pDIE1800051 = (TCSG_E1800051 *)Data(&shBaseUp);
								afnPoint.pDIE1800051->yxStatus = sysFKstatus(0);
								afnPoint.pDIE1800051->ykStatus = sysFKstatus(1);
								bRc = TRUE;
							}
							break;
						case 0xE1800101://终端MAC地址
							afnPoint.pDIE1800101 = (TCSG_E1800101*)Data(&shBaseUp);
							if(p->pnArray[wPn] == 0)
							{
								uint8 buf[13]={0};

								sysCSGGetMac(buf,sizeof(buf));
								memcpy(afnPoint.pDIE1800101->mac,&buf[1],6);
							}
							break;
						case 0xE1800102://远程通信模块信息
							if(p->pnArray[wPn] == 0)
							{
								afnPoint.pDIE1800102 = (TCSG_E1800102*)Data(&shBaseUp);
								link_getData(MDW2(PORT_SERIAL,MW(0,12)),7,afnPoint.pDIE1800102->szIMEI,sizeof(afnPoint.pDIE1800102->szIMEI));
								link_getData(MDW2(PORT_SERIAL,MW(0,12)),6,afnPoint.pDIE1800102->szICCID,sizeof(afnPoint.pDIE1800102->szICCID));
							}
							break;
						case 0xE1000008://剩余金额
							pBuf	= (uint8*)Data(&shBaseUp);
							bRc		= mpReadPrepaid(p->pnArray[wPn],4,&dwTmp);
							if(bRc)
							{
								dwTmp	= DWBin2Bcd(dwTmp);
								pBuf[0] = LLBYTE(dwTmp);
								pBuf[1] = LHBYTE(dwTmp);
								pBuf[2] = HLBYTE(dwTmp);
								pBuf[3] = HHBYTE(dwTmp);
							}
							break;
						case 0xE1000010://当日总电压合格率统计数据
						case 0xE1000011://当日A相电压合格率统计数据
						case 0xE1000012://当日B相电压合格率统计数据
						case 0xE1000013://当日C相电压合格率统计数据
						case 0xE1000014://当日A相电流极值统计数据
						case 0xE1000015://当日B相电流极值统计数据
						case 0xE1000016://当日C相电流极值统计数据
						case 0xE1000017://当日零序电流极值统计数据
						case 0xE1000018://当日有功功率极值统计数据
						case 0xE1000019://当日无功功率极值统计数据
						case 0xE100001A://当日功率因数极值统计数据
						case 0xE100001B://当日电流不平衡越限统计数据
						case 0xE100001C://当日电压不平衡越限统计数据
							bRc	= mpCSGReadHg(p->pnArray[wPn],dwCurDI-0xE1000010,Data(&shBaseUp));
							break;
						case 0xE1000060://当日总电压合格率统计数据
						case 0xE1000061://当日A相电压合格率统计数据
						case 0xE1000062://当日B相电压合格率统计数据
						case 0xE1000063://当日C相电压合格率统计数据
							bRc	= mpCSGReadHg(p->pnArray[wPn],dwCurDI-0xE1000060+13,Data(&shBaseUp));
							break;
						case 0x04000101://电表日期
							afnPoint.pTYMDW = (TCSG_DateTimeYMDW *)Data(&shBaseUp);
							if(p->pnArray[wPn] == 0)
							{
								bRc	= mpReadMeterData(p->pnArray[wPn],6,&dwSecs);
								if(bRc)
								{
									Sec2Time(dwSecs,&tTime);
									CSG_DTToTimeYDMW(afnPoint.pTYMDW,&tTime,TD21);
								}
							}
							else
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							break;
						case 0x04000102://电表时间
							afnPoint.pTHmS = (TCSG_CurTimeHmS *)Data(&shBaseUp);
							if(p->pnArray[wPn] == 0)
							{
								bRc	= mpReadMeterData(p->pnArray[wPn],6,&dwSecs);
								if(bRc)
								{
									Sec2Time(dwSecs,&tTime);
									CSG_DTToTimeHmS(afnPoint.pTHmS,&tTime,TD21);
								}
							}
                            else
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							break;
						case 0x0400010C:
							afnPoint.pTYMDWHmS = (TCSG_DateTimeYMDWHMS *)Data(&shBaseUp);
							if(p->pnArray[wPn] == 0)
							{
								bRc	= mpReadMeterData(p->pnArray[wPn],6,&dwSecs);
								if(bRc)
								{
									Sec2Time(dwSecs,&tTime);
									CSG_DTToTimeYMWDHmS(afnPoint.pTYMDWHmS,&tTime,TD21);
								}
							}
                            else
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							break;
						case 0x03010000:
						case 0x030B0000:
						case 0x030E0000:
							//失压、失流、潮流反向
							if (p->pnArray[wPn] == 0)
							{//交采
								uint8* puint8;
								uint8 byTyp=0;
								uint8 byNo=0;

								puint8 = (uint8*)Data(&shBaseUp);
								if(dwCurDI == 0x03010000)
								{ 
									byTyp = 1;
									bRc = JC_GetOtherStaData(byTyp, byNo, puint8);
								}
								else if(dwCurDI == 0x030B0000)
								{
									byTyp = 2;
									bRc = JC_GetOtherStaData(byTyp, byNo, puint8);
								}
								else
								{
									bRc = FALSE;
								}
							}
							else 
							{
								afnPoint.pDI03010000 = (TCSG_03010000*)Data(&shBaseUp);
								bRc = GetCurABCVCExc(p->pnArray[wPn], dwCurDI, (uint8*)afnPoint.pDI03010000);
							}
							break;
						case 0xE1004030:
						case 0xE1000030://断相
							if (p->pnArray[wPn] == 0)
							{
								uint8* puint8;
								uint8 byTyp=0;
								uint8 byNo = 0;

								puint8 = (uint8*)Data(&shBaseUp);
								if(dwCurDI == 0xE1000030)
								{
									byNo = 1;
								}
								else
								{
									byNo = 2;
								}
								bRc = JC_GetOtherStaData(byTyp, byNo, puint8);
							}
							else
							{
								uint32 dwValue;
								uint8 *puint8;
								TTime theTime;
								uint8 byType = !!((dwCurDI>>8)&0xff);//0日1月
								uint8 i;

								puint8 = (uint8 *)Data(&shBaseUp);
								for(i = 0; i < 16; i++)
								{
									bRc = mpReadDxSySl(byType,p->pnArray[wPn],i,&dwValue);
									if (bRc)
									{
										if(i < 8)
											DataofDB2CSGBCD(sizeof(T3Bytes),puint8,&dwValue);
										else
										{
											Sec2Time(dwValue,&theTime);
											CSG_DTToTimeYMDHmS((TCSG_DateTimeYMDHmS*)puint8,&theTime,TD21);
											InvertBuf(sizeof(TCSG_DateTimeYMDHmS), puint8);
										}
									}
									if(i<8)
										puint8 += sizeof(T3Bytes);
									else
										puint8 += sizeof(TCSG_DateTimeYMDHmS);
								}
							}
							break;
						case 0xE1004031:
						case 0xE1000031://失压
							if (p->pnArray[wPn] == 0)
							{
								uint8* puint8;
								uint8 byTyp = 1;
								uint8 byNo = 0;

								puint8 = (uint8*)Data(&shBaseUp);
								if (dwCurDI == 0xE1000031)
								{
									byNo = 1;
								}
								else
								{
									byNo = 2;
								}
								bRc = JC_GetOtherStaData(byTyp, byNo, puint8);
							}
							else
							{
								//0~3-断相次数、4~7断相累计时间(分)、8~11--最近一次断相起始时间(相对于2000年秒数),12~15--最近一次断相结束时间(相对于2000年秒数)
								//16-18失压累计时间、19-22失压累计电量
								//23-25失流累计时间、26-29失压累计电量
								//30+(0-3功率为零时间、4-5电压电流不平衡越限累计时间、6-7视在功率越上限上上限累计时间)
								//30+(8-10功率因素区段运行时间、11-25((电压越上上限*3、下下限*3、上限*3、下限*3、累计运行时间*3)))
								//30+(26-31(3*(电流越上上限、上限累计时间))、32零序电流越上限累计时间)
								//30+(33~38 A~C电压超上限次数,A~C越下限次数)
								//30+(39~41 平均电压,42~44计算平均电压的次数
								//45-48失压总ABC次数49总累计时间50-53失流总ABC次数51失流总时间
								uint32 dwValue;
								uint8 *puint8;
								uint8 byQIndex;
								uint8 byType = !!((dwCurDI>>8)&0xff);//0日1月
								uint8 i;
								puint8 = (uint8 *)Data(&shBaseUp);

								for(i = 0; i < 12; i++)
								{
									if(i < 4)
									{
										byQIndex = (30+45+i);
									}
									if (i == 4)
									{
										byQIndex = (30+49);
									}
									if(i > 4)
									{
										byQIndex = 16+(i-5);
									}
									if (i > 7)
									{
										byQIndex = 11 + i;
									}
									bRc = mpReadDxSySl(byType,p->pnArray[wPn],byQIndex,&dwValue);
									if (bRc)
									{
										if(i < 8)
											DataofDB2CSGBCD(sizeof(T3Bytes),puint8,&dwValue);
										else
										{
											DataofDB2CSGBCD(sizeof(uint32), puint8, &dwValue);
										}
									}
									if(i<8)
										puint8 += sizeof(T3Bytes);
									else
										puint8 += sizeof(uint32);
								}
							}
							break;
						case 0xE1004032:
						case 0xE1000032://失流
							if (p->pnArray[wPn] == 0)
							{
								uint8* puint8;
								uint8 byTyp = 2;
								uint8 byNo = 0;

								puint8 = (uint8*)Data(&shBaseUp);
								if (dwCurDI == 0xE1000032)
								{
									byNo = 1;
								}
								else
								{
									byNo = 2;
								}
								bRc = JC_GetOtherStaData(byTyp, byNo, puint8);
							}
							else
							{
								uint32 dwValue;
								uint8 *puint8;
								uint8 byQIndex;
								uint8 byType = !!((dwCurDI>>8)&0xff);//0日1月
								uint8 i;
								puint8 = (uint8 *)Data(&shBaseUp);

								for(i = 0; i < 12; i++)
								{
									if(i < 4)
									{
										byQIndex = (30+50+i);
									}
									if (i == 4)
									{
										byQIndex = (30+54);
									}
									if(i > 4)
									{
										byQIndex = 23+(i-5);
									}
									if (i > 7)
									{
										byQIndex = 18 + i;
									}
									bRc = mpReadDxSySl(byType,p->pnArray[wPn],byQIndex,&dwValue);
									if (bRc)
									{
										if(i < 8)
											DataofDB2CSGBCD(sizeof(T3Bytes),puint8,&dwValue);
										else
										{
											DataofDB2CSGBCD(sizeof(uint32), puint8, &dwValue);
										}
									}
									if(i<8)
										puint8 += sizeof(T3Bytes);
									else
										puint8 += sizeof(uint32);

								}
							}
							break;
						case 0x03100000://当月总电压合格率统计数据
							bRc	= mpCSGReadHg_M(p->pnArray[wPn],0,Data(&shBaseUp));
							break;
						case 0x03100100://当月A相电压合格率统计数据
							bRc	= mpCSGReadHg_M(p->pnArray[wPn],1,Data(&shBaseUp));
							break;
						case 0x03100200://当月B相电压合格率统计数据
							bRc	= mpCSGReadHg_M(p->pnArray[wPn],2,Data(&shBaseUp));
							break;
						case 0x03100300://当月C相电压合格率统计数据
							bRc	= mpCSGReadHg_M(p->pnArray[wPn],3,Data(&shBaseUp));
							break;
						case 0xE1004014://当月A相电流极值统计数据
                        case 0xE1004015://当月B相电流极值统计数据
	                    case 0xE1004016://当月C相电流极值统计数据
		                case 0xE1004017://当月零序电流极值统计数据
		                case 0xE1004018://当月有功功率极值统计数据
						case 0xE1004019://当月无功功率极值统计数据
						case 0xE100401A://当月功率因数极值统计数据
						case 0xE100401B://当月电流不平衡越限统计数据
						case 0xE100401C://当月电压不平衡越限统计数据
							bRc	= mpCSGReadHg_M(p->pnArray[wPn],dwCurDI-0xE1004014+4,Data(&shBaseUp));
							break;

						case 0xE1800011: //当日流量
						case 0xE1800013: //当月流量
							if(p->pnArray[wPn] == 0)
								bRc	= GetCurRTUFlow(dwCurDI,Data(&shBaseUp));
							break;
						case 0xE1800012: //上日流量
						case 0xE1800014: //上月流量
							if(p->pnArray[wPn] == 0)
								bRc	= GetFrzRTUFlow(dwCurDI,Data(&shBaseUp));
							break;
#if 0	//流量在上行进行统计，采用本地暂时先采用本地计算
						case 0xE1800011: //当日流量
						case 0xE1800012: //上日流量
						case 0xE1800013: //当月流量
						case 0xE1800014: //上月流量
							if(p->pnArray[wPn] == 0)
							{
								uint32 flow = 0;
								uint8 *pData = (uint8 *)Data(&shBaseUp);
								bRc = link_getTraffic(GetPortID(),(uint8)(dwCurDI-0xE1800011),&flow,sizeof(uint32));
								if(bRc)
								{
									flow	/= 1024;
									flow	= DWBin2Bcd(flow);
									pData[0]= LLBYTE(flow);
									pData[1]= LHBYTE(flow);
									if(LLBYTE(dwCurDI) > 0x12)
										pData[2]= HLBYTE(flow);
								}
							}
							break;
#endif
						case 0xE1800016: //本月复位次数
						case 0xE1800017: //上月复位次数
							if(p->pnArray[wPn] == 0)
								bRc	= GetFrzMRsetNo(dwCurDI,Data(&shBaseUp));
							break;
						case 0xE1000020: //本日停电次数
						case 0xE1000021: //本日停电时间
							if(p->pnArray[wPn] == 0)
								bRc	= sysCSGReadTDInfo(0,dwCurDI-0xE1000020,Data(&shBaseUp));
							break;
						case 0xE1004020: //本月停电次数
						case 0xE1004021: //本月停电时间
							if(p->pnArray[wPn] == 0)
								bRc	= sysCSGReadTDInfo(1,dwCurDI-0xE1004020,Data(&shBaseUp));
							break;
						case 0xE1000033: //本日/月功率因数区段统计数据
						case 0xE1000034:
						case 0xE1000035:
						case 0xE1000036:
						case 0xE1004033:
						case 0xE1004034:
						case 0xE1004035:
						case 0xE1004036:
							if(p->pnArray[wPn] == 0)
								bRc	= mpCSGReadPF((uint8)(LHBYTE(dwCurDI)/0x40),(uint8)(LLBYTE(dwCurDI)-0x33),(uint8 *)Data(&shBaseUp));
							break;
						case 0xE1000040:
						case 0xE1000041:
						case 0xE1000042:
							bRc = mpCSGReadFluc(p->pnArray[wPn],(uint32)(dwCurDI-0xE1000040),uArray.dwArry);
							if (bRc)
								DataofDB2CSGBCD(sizeof(T3Bytes),(uint8 *)Data(&shBaseUp),uArray.dwArry);
							break;
						case 0xE1000043:
						case 0xE1000044:
						case 0xE1000045:
							bRc = mpCSGReadFlick(p->pnArray[wPn],(uint32)(dwCurDI-0xE1000043),uArray.dwArry);
							if (bRc)
								DataofDB2CSGBCD(sizeof(T3Bytes),(uint8 *)Data(&shBaseUp),uArray.dwArry);
							break;
						case 0xE1000105:
							if(p->pnArray[wPn] == 0)
							{//电压最大
								uint32 dwValue;
								uint32 dwTime = 0;

								bRc = CSGReadUnbal(0,MTP_MM,3,&dwTime,&dwValue);
								DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
							}
							break;
						case 0xE1000109:
							if(p->pnArray[wPn] == 0)
							{//电流最大值
								uint32 dwValue;
								uint32 dwTime = 0;

								bRc = CSGReadUnbal(0,MTP_MM,2,&dwTime,&dwValue);
								DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
							}
						case 0xE1000205:
							{//电压最小
								uint32 dwValue;
								uint32 dwTime = 0;

								bRc = CSGReadUnbal(0,MTP_MM,5,&dwTime,&dwValue);
								DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
							}
							break;
						case 0xE1000209:
							{//电流最小
								uint32 dwValue;
								uint32 dwTime = 0;

								bRc = CSGReadUnbal(0,MTP_MM,4,&dwTime,&dwValue);
								DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
							}
						case 0xE1000305:
							{//电压平均
								uint32 dwValue;
								uint32 dwTime = 0;

								bRc = CSGReadUnbal(0,MTP_STA,16,&dwTime,&dwValue);
								DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
							}
							break;
						case 0xE1000309:
							{//电流平均
								uint32 dwValue;
								uint32 dwTime = 0;

								bRc = CSGReadUnbal(0,MTP_STA,15,&dwTime,&dwValue);
								DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
							}
							break;
						case 0x03110000://掉电总次数
							bRc = mpReadPrepaid(p->pnArray[wPn],28,Data(&shBaseUp));
							break;
						case 0x03110101://上1次掉电发生时刻
							pBuf = (uint8*)Data(&shBaseUp);
							bRc	= mpReadPrepaid(p->pnArray[wPn],29,&dwTmp);
							if(bRc)
							{
								Sec2Time(dwTmp,&tTime);
								pBuf[0] = (uint8)Bin2Bcd(tTime.Sec);
								pBuf[1] = (uint8)Bin2Bcd(tTime.Min);
								pBuf[2] = (uint8)Bin2Bcd(tTime.Hour);
								pBuf[3] = (uint8)Bin2Bcd(tTime.Day);
								pBuf[4] = (uint8)Bin2Bcd(tTime.Mon);
								pBuf[5] = (uint8)Bin2Bcd((uint8)(tTime.wYear-2000));
							}
							break;
						case 0x03111201://上1次掉电结束时刻
							pBuf = (uint8*)Data(&shBaseUp);
							bRc	= mpReadPrepaid(p->pnArray[wPn],30,&dwTmp);
							if(bRc)
							{
								Sec2Time(dwTmp,&tTime);
								pBuf[0] = (uint8)Bin2Bcd(tTime.Sec);
								pBuf[1] = (uint8)Bin2Bcd(tTime.Min);
								pBuf[2] = (uint8)Bin2Bcd(tTime.Hour);
								pBuf[3] = (uint8)Bin2Bcd(tTime.Day);
								pBuf[4] = (uint8)Bin2Bcd(tTime.Mon);
								pBuf[5] = (uint8)Bin2Bcd((uint8)(tTime.wYear-2000));
							}
							break;
						case 0x02800007://表内温度
							if(wMPNo == 0)
							{
								uint16 tem = (uint16)get_cpu_temp();

								DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&tem);
							}
							else
							{
								bRc = TRUE;
							}
							break;
						case 0x02800008://时钟电池电压(内部)
							if(wMPNo==0)//终端测量点
							{
								uint32 dwValue = 0;
								bRc = sys_ReadAI(2,&dwValue);
								if(bRc)
									DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
							}
							else
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							break;
						case 0x02800009://停电抄表电池电压 (外部)
							if(wMPNo == 0)
							{
								uint32 dwValue = 0;
								if(module_getStatus(5))
								{
									bRc = sys_ReadAI(1,&dwValue);
									if(bRc)
										DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),&dwValue);
								}
							}
							else
							{
								bRc = TRUE;
								//bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							}
							break;
						case 0x0280000A://内部电池工作时间
							{
								TTime nowTime,proTime;
								uint32 runMins,nowMins,proMins;

								if(wMPNo != 0)
									break;
								if(getProductDate(&proTime))
								{
									GetTime(&nowTime);
									nowMins = Time2Min(&nowTime);
									proMins = Time2Min(&proTime);
									if(nowMins < proMins)
										runMins = 0;
									runMins = nowMins-proMins;
								}
								else
									runMins = 0;
								pBuf = (uint8*)Data(&shBaseUp);
								runMins = DWBin2Bcd(runMins);
								pBuf[0] = LLBYTE(runMins);
								pBuf[1] = LHBYTE(runMins);
								pBuf[2] = HLBYTE(runMins);
								pBuf[3] = HHBYTE(runMins);
							}
							break;
						case 0xE1006000: //电表相位信息
							bRc = bGetNodePhaseInfo(p->pnArray[wPn],Data(&shBaseUp));
							break;
						case 0xE1006001: //台区信息
							bRc = bGetMPAreaSta(p->pnArray[wPn],Data(&shBaseUp));
							break;
						case 0xE1006002: //应属台区主节点MAC地址
							bRc = bGetMPAreaBelone(p->pnArray[wPn],Data(&shBaseUp));
							break;
						case 0xE1006003: //终端抄表状态信息
							afnPoint.pDIE1006003 = (TCSG_E1006003*)Data(&shBaseUp);
							afnPoint.pDIE1006003->successrate = 0;
							afnPoint.pDIE1006003->oncerate = 0;
							if(wMPNo == 0)
								afnPoint.pDIE1006003->totalnum = WBin2Bcd(GetMPNum(10,NULL));
							else if(wMPNo == 1)
								afnPoint.pDIE1006003->totalnum = WBin2Bcd(GetMPNum(18,NULL));
							else
								afnPoint.pDIE1006003->totalnum = 0;
							break;
						case 0xE1006004:
								break;
						case 0xE1006005:
								break;
						case 0xE1000047: //视在功率负载率
							{
								int32 nvalue = 0;
								CSG_METER_T *p_mp = pGetMeter(wMPNo);
								if(p_mp /*&& p_mp->cfg.basic.nvalid*/)
								{
									mpReadAI(wMPNo,25,&nvalue);
									Trace("nvale = %d %d",nvalue,p_mp->cfg.extend.r_capacity);
									if(p_mp->cfg.extend.r_capacity)
										nvalue = ((nvalue *100) / WBcd2Bin(p_mp->cfg.extend.r_capacity));
									DataofDB2CSGBCD(3,Data(&shBaseUp),&nvalue);
								}
							}
							break;
                        case 0x07000001: //温度
						case 0x07000002: //相对湿度
						case 0x07000003: //剩余电流值
						case 0x07000004: //剩余电流动作保护器监测扩展状态字
						case 0x07000005: //信息监测扩展状态字
						case 0x07000006: //水表用水量
						case 0x07000007: //燃气消耗量
							bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							break;
						case 0x06E00001: //用户负荷识别数据
							bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							break;


						/*****************************以下是扩展*****************************/
						case 0xEEFFFFFF://终端APP列表信息(全部APP)
							afnPoint.pDIEEFFFFFF = (TCSG_EEFFFFFF *)Data(&shBaseUp);
							if(getAppInfo((uint8 *)afnPoint.pDIEEFFFFFF,1))
								SetAttachSize(afnPoint.pDIEEFFFFFF->num*sizeof(TKZAppList));
							break;
						case 0xEEFFFFFE://终端模组列表(5个功能模组+1个电池模组)
							DATA_PTR_TRANS(EEFFFFFE,shBaseUp);
							{
								uint8 i;
								uint8 buf[6];
								for (i=0;i<ArraySize(afnPoint.pDIEEFFFFFE->fun_module);i++)
								{
									if(module_getStatus(i))
									{
										afnPoint.pDIEEFFFFFE->fun_module[i].valid = 1;
										module_getIndexInfo(i,0,afnPoint.pDIEEFFFFFE->fun_module[i].szFac,sizeof(afnPoint.pDIEEFFFFFE->fun_module[i].szFac));
										module_getIndexInfo(i,5,afnPoint.pDIEEFFFFFE->fun_module[i].szAssetNum,sizeof(afnPoint.pDIEEFFFFFE->fun_module[i].szAssetNum));
										module_getIndexInfo(i,3,afnPoint.pDIEEFFFFFE->fun_module[i].szModuleType,sizeof(afnPoint.pDIEEFFFFFE->fun_module[i].szModuleType));

										module_getIndexInfo(i,1,buf,6);
										arrayToStr(buf,sizeof(afnPoint.pDIEEFFFFFE->fun_module[i].szSoftVer)/2,afnPoint.pDIEEFFFFFE->fun_module[i].szSoftVer,sizeof(afnPoint.pDIEEFFFFFE->fun_module[i].szSoftVer));
										module_getIndexInfo(i,2,buf,6);
										arrayToStr(buf,sizeof(afnPoint.pDIEEFFFFFE->fun_module[i].szSoftVerTime)/2,afnPoint.pDIEEFFFFFE->fun_module[i].szSoftVerTime,sizeof(afnPoint.pDIEEFFFFFE->fun_module[i].szSoftVerTime));
										afnPoint.pDIEEFFFFFE->fun_module[i].funcType = module_getType(i);
									}
									else
										afnPoint.pDIEEFFFFFE->fun_module[i].valid = 0;
								}
							}
							break;
						case 0xEFFFFF12: //测量点有效性标识 WSD扩展
							afnPoint.pDIEFFFFF12 = (TCSG_EFFFFF12 *)Data(&shBaseUp);
							memset(afnPoint.pDIEFFFFF12->mp_valid_flag,0,sizeof(afnPoint.pDIEFFFFF12->mp_valid_flag));
							afnPoint.pDIEFFFFF12->mp_valid_num = WBin2Bcd(GetMPNum(0,afnPoint.pDIEFFFFF12->mp_valid_flag));
							break;
						case 0xEFFFFF13: //485测量点有效性标识 WSD扩展
							afnPoint.pDIEFFFFF13 = (TCSG_EFFFFF13 *)Data(&shBaseUp);
							memset(afnPoint.pDIEFFFFF13->mp_valid_flag,0,sizeof(afnPoint.pDIEFFFFF13->mp_valid_flag));
							afnPoint.pDIEFFFFF13->mp_valid_num = WBin2Bcd(GetMPNum(10,afnPoint.pDIEFFFFF13->mp_valid_flag));
							break;
						case 0xEFFFFF14: //载波测量点有效性标识 WSD扩展
							afnPoint.pDIEFFFFF14 = (TCSG_EFFFFF14 *)Data(&shBaseUp);
							memset(afnPoint.pDIEFFFFF14->mp_valid_flag,0,sizeof(afnPoint.pDIEFFFFF14->mp_valid_flag));
							afnPoint.pDIEFFFFF14->mp_valid_num = WBin2Bcd(GetMPNum(18,afnPoint.pDIEFFFFF14->mp_valid_flag));
							break;
						case 0xEEFFFFFD: //证书是否存在
							pBuf = (uint8*)Data(&shBaseUp);
							pBuf[0] = check_cerFileExit()?1:0;
							break;
#ifdef FUNC_FLEXIBLE_CTRL
						case 0xE1800100:
							{
								uint32 value;

								afnPoint.pDIE1800100 = (TCSG_E1800100 *)Data(&shBaseUp);
								flexible_getReanPower();
								value = flexible_getPower();
								afnPoint.pDIE1800100->value = DWBin2Bcd(value);
							}
							break;
#endif
						default:
							break;
						}//switch

						if ((dwCurDI >= 0x00000000) && (dwCurDI <= 0x000AFF00))
						{//电能数据
#ifdef FUNC_FLEXIBLE_CTRL
							if(flexible_checkDev(p->pnArray[wPn]))
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							else
#endif
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x00150000) && (dwCurDI <= 0x001E0000))
						{//A相电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x00290000) && (dwCurDI <= 0x00320000))
						{//B相电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x003D0000) && (dwCurDI <= 0x00460000))
						{//C相电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x00810000) && (dwCurDI <= 0x00840000))
						{//基波、谐波总电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x00950000) && (dwCurDI <= 0x00980000))
						{//A相基波、谐波总电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x00A90000) && (dwCurDI <= 0x00AC0000))
						{//B相基波、谐波总电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x00BD0000) && (dwCurDI <= 0x00BE0000))
						{//C相基波电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x00C00000) && (dwCurDI <= 0x00C10000))
						{//C相谐波总电能
							bRc	= GetCurEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI >= 0x01010000) && (dwCurDI <= 0x0104FF00))
						{//需量数据
						//	if (csg_mp_IsGy97(p->pnArray[wPn]))
								bRc	= GetCurXLData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						//	else
						//		bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
						}
						else if ((dwCurDI >=0x04000501)&&(dwCurDI <= 0x04000507))
						{//电表状态字
#ifdef FUNC_FLEXIBLE_CTRL
							if(flexible_checkDev(p->pnArray[wPn]))
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							else
#endif
							bRc	= GetCurMeterSW(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if (dwCurDI == 0x040005FF)
							bRc	= GetCurMeterSW(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						else if (((dwCurDI >= 0x02010100) && (dwCurDI <= 0x0208FF00))
							||(dwCurDI == 0x02800001)||(dwCurDI == 0x02800002)
							||((dwCurDI>=0x02800003)&&(dwCurDI<=0x02800006)))
						{//遥测数据
#ifdef FUNC_FLEXIBLE_CTRL
							if(flexible_checkDev(p->pnArray[wPn]))
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
							else
#endif
							bRc	= GetCurYC(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}

						else if (dwCurDI == 0x0280010D)
						{//零序电流
							bRc	= GetCurYC(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI == 0xE1000003) || (dwCurDI == 0xE1000004))
						{//读电表配置
							bRc	= GetMetCfg(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
						}
						else if ((dwCurDI==0x020A01FF) || ((dwCurDI>=0x020A0100) && (dwCurDI<=0x020A0115))
							||	 (dwCurDI==0x020A02FF) || ((dwCurDI>=0x020A0200) && (dwCurDI<=0x020A0215))
							||	 (dwCurDI==0x020A03FF) || ((dwCurDI>=0x020A0300) && (dwCurDI<=0x020A0315))
							||	 (dwCurDI==0x020B01FF) || ((dwCurDI>=0x020B0100) && (dwCurDI<=0x020B0115))
							||	 (dwCurDI==0x020B02FF) || ((dwCurDI>=0x020B0200) && (dwCurDI<=0x020B0215))
							||	 (dwCurDI==0x020B03FF) || ((dwCurDI>=0x020B0300) && (dwCurDI<=0x020B0315)))
						{
							uint16 wHarm[21];
							uint16 *pBuf;
							uint8 byHarm;

							memset(wHarm,0xFF,sizeof(wHarm));
							if (LLBYTE(dwCurDI) == 0xFF)
							{
								pBuf = (uint16 *)Data(&shBaseUp);
								if (mpReadXB(p->pnArray[wPn],dwCurDI,wHarm))
								{
									for (byHarm=0;byHarm<ArraySize(wHarm);byHarm++)
										DataofDB2CSGBCD(sizeof(uint16),&pBuf[byHarm],&wHarm[byHarm]);
								}
							}
							else
							{
								if (mpReadXB(p->pnArray[wPn],dwCurDI,wHarm))
									DataofDB2CSGBCD(sizeof(uint16),Data(&shBaseUp),wHarm);
							}
						}
						else if ((dwCurDI==0x020C01FF) || ((dwCurDI>=0x020C0100) && (dwCurDI<=0x020C0115))
							||	 (dwCurDI==0x020C02FF) || ((dwCurDI>=0x020C0200) && (dwCurDI<=0x020C0215))
							||	 (dwCurDI==0x020C03FF) || ((dwCurDI>=0x020C0300) && (dwCurDI<=0x020C0315))
							||	 (dwCurDI==0x020C04FF) || ((dwCurDI>=0x020C0400) && (dwCurDI<=0x020C0415)))
						{
							int32 nHarm[21];
							T3Bytes *pBuf;
							uint8 byHarm;
							
							memset(nHarm,0xFF,sizeof(nHarm));
							pBuf = (T3Bytes *)Data(&shBaseUp);
							if (LLBYTE(dwCurDI) == 0xFF)
							{
								if (mpReadHarmP(p->pnArray[wPn],dwCurDI,nHarm))
								{
									for (byHarm=0;byHarm<ArraySize(nHarm);byHarm++)
									{
										dwTmp = Long2CSGSignBcd(nHarm[byHarm],sizeof(T3Bytes),1,TRUE);
										pBuf->by3Bytes[0] = LLBYTE(dwTmp);
										pBuf->by3Bytes[1] = LHBYTE(dwTmp);
										pBuf->by3Bytes[2] = HLBYTE(dwTmp);
										pBuf ++;
									}
								}
							}
							else
							{
								if (mpReadHarmP(p->pnArray[wPn],dwCurDI,nHarm))
								{
									dwTmp = Long2CSGSignBcd(nHarm[0],sizeof(T3Bytes),1,TRUE);
									pBuf->by3Bytes[0] = LLBYTE(dwTmp);
									pBuf->by3Bytes[1] = LHBYTE(dwTmp);
									pBuf->by3Bytes[2] = HLBYTE(dwTmp);
								}
							}
						}
						else if ((dwCurDI==0x020D01FF) || ((dwCurDI>=0x020D0102) && (dwCurDI<=0x020D0115))
							||	 (dwCurDI==0x020D02FF) || ((dwCurDI>=0x020D0202) && (dwCurDI<=0x020D0215))
							||	 (dwCurDI==0x020D03FF) || ((dwCurDI>=0x020D0302) && (dwCurDI<=0x020D0315)))
						{
							uint16 nHarm[21];
							uint16 wTmp;
							uint8 byHarm;
							
							memset(nHarm,0xFF,sizeof(nHarm));
							pBuf = (uint8 *)Data(&shBaseUp);
							if (LLBYTE(dwCurDI) == 0xFF)
							{
								if (mpReadHarmAng(p->pnArray[wPn],dwCurDI,nHarm))
								{
									for (byHarm=0;byHarm<ArraySize(nHarm);byHarm++)
									{
										wTmp = WBin2Bcd(nHarm[byHarm]);
										pBuf[0] = LOBYTE(wTmp);
										pBuf[1] = HIBYTE(wTmp);
										pBuf+=2;
									}
								}
							}
							else
							{
								if (mpReadHarmAng(p->pnArray[wPn],dwCurDI,nHarm))
								{
									wTmp = WBin2Bcd(nHarm[0]);
									pBuf[0] = LOBYTE(wTmp);
									pBuf[1] = HIBYTE(wTmp);
								}
							}
						}
						else if (((dwCurDI >= 0x00600000)&&(dwCurDI <= 0x0068FF00))
							||((dwCurDI >= 0x00710000)&&(dwCurDI <= 0x00780000))
							||(dwCurDI == 0x00500000))
						{
							if(p->pnArray[wPn] == 0)
								bRc	= GetPreciseEnergyData(p->pnArray[wPn],dwCurDI,Data(&shBaseUp));
							else
							{//TODO 后面再统一梳理AFN0C的数据读取接口
								TSize_dataset sds;
								DATA_SET_UNION uDataSet;
								uint32 dwID;
								uint8 idindex = 0;
								uint8 bsign = 0;
								bRc = sys_afn0c_GetDataIdInfo(dwCurDI,&sds);
								if(bRc)
								{
									memset((uint8*)&uDataSet,0,sizeof(uDataSet));
									idindex = sys_GetBlockDataIdAndIndex(dwCurDI,&dwID);
									bsign = IsExistSignBit(dwID);
									bRc = mpReadRealData(p->pnArray[wPn],sds.data_type,dwID,(HPARA)&uDataSet);
									csg_structdata_2_gybuf(sds.data_type,idindex,bsign,(HPARA)&uDataSet,Data(&shBaseUp));
								}
							}
						}
						else if((dwCurDI==0xE1800034)||(dwCurDI==0xE1800035))//台区识别结果
						{
							uint16 wResultNum=0;
							uint8 i,byFrameNum=0;
							afnPoint.pDIE1800034 = (TCSG_E1800034 *)Data(&shBaseUp);
							if (dwCurDI == 0xE1800034)
							{
								wResultNum = GetAreaResultNum_L();
								byFrameNum = (BYTE)(wResultNum/100);
								if(wResultNum%100)
									byFrameNum += 1;
							}
							else
							{	
								wResultNum = GetAreaResultNum_N();
								byFrameNum = (BYTE)(wResultNum/60);
								if(wResultNum%60)
									byFrameNum += 1;
							}
							if(byFrameNum == 0)
								afnPoint.pDIE1800034->wNum = 0;
							for(i=0;i<byFrameNum;i++)
							{
								if(i)
								{
									MoveNext( &shBaseUp, AT_AFN_0C, dwCurDI );
									
									StartNewFrame(pAfnBaseDwn,&shBaseUp);										//开辟新帧		
									AddUnitID( pAfnBaseDwn, &shBaseUp,dwCurDI, 0,  GetAfn0CDISize(&shBaseUp,dwCurDI));
									MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );										//上行帧滚动
								}
								
								//填充台区识别结果数据
								mpReadAreaResult(dwCurDI,i,&shBaseUp);
							}
							
						}
						else if(dwCurDI==0xE1800036)
						{
							uint16 wLen;
							afnPoint.pDIE1800036 = (TCSG_E1800036 *)Data(&shBaseUp);
							if(GetSearchResult(1,afnPoint.pDIE1800036))
							{
								wLen = afnPoint.pDIE1800036->wNum*sizeof(TCSG_OverSearchResult);
								SetAttachSize(wLen);
							}
							else
								bRc = FALSE;
						}
						else if(dwCurDI==0xE1800026)
						{
							uint16 wLen;
							afnPoint.pDIE1800026 = (TCSG_E1800026 *)Data(&shBaseUp);
							if(GetSearchResult(0,afnPoint.pDIE1800026))
							{
								wLen = afnPoint.pDIE1800026->wALLNum*sizeof(TCSG_SearchResult);
								SetAttachSize(wLen);
							}
							else
								bRc = FALSE;
						}
						else if((dwCurDI == 0x03110000)||(dwCurDI == 0x0311000C)||(dwCurDI == 0x03300D00)
							||((dwCurDI>=0x03110001)&&(dwCurDI<=0x0311000A))
							||((dwCurDI>=0x03300D01)&&(dwCurDI<=0x03300D0A)))
						{
							bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
						}
						else if ((dwCurDI==0xE10001FF) || ((dwCurDI>=0xE1000101) && (dwCurDI<=0xE1000114))
							||	 (dwCurDI==0xE10002FF) || ((dwCurDI>=0xE1000201) && (dwCurDI<=0xE1000214))
							||	 (dwCurDI==0xE10003FF) || ((dwCurDI>=0xE1000301) && (dwCurDI<=0xE1000314)))
						{
							bRc = mpCSGReadDiffStat(p->pnArray[wPn],dwCurDI,(uint8 *)Data(&shBaseUp));
						}
#ifdef FUNC_VPP
						else if((dwCurDI == 0x022502FF)||(dwCurDI == 0x022503FF)||(dwCurDI == 0x022507FF))
						{//虚拟电厂数据，需要特殊处理
							TSize_dataset sds;
							DATA_SET_UNION uDataSet;
							uint16 infoLen,unitSize=0,total=0;
							uint8 *pOutBuf=NULL;
							uint8 index=0,unitMax=40;
							
							if(dwCurDI == 0x022502FF)
								unitSize = 16;
							else if(dwCurDI == 0x022503FF)
								unitSize = (16+11);
							else if(dwCurDI == 0x022507FF)
							{
								unitSize = (16+32*3+11*3);
								unitMax = 10;
							}
							else
								break;
							bRc = sys_afn0c_GetDataIdInfo(dwCurDI,&sds);
							if(bRc)
							{
								memset((uint8*)&uDataSet,0,sizeof(uDataSet));
								//先获取总数量
								bRc = mpReadRealData(p->pnArray[wPn],sds.data_type,dwCurDI&0xFFFFFF00,(HPARA)&uDataSet);
								csg_structdata_2_gybuf(sds.data_type,0,0,(HPARA)&uDataSet,(uint8 *)&total);
								if(bRc)
								{
									memset(Data(&shBaseUp),0,sizeof(TCSG_02250XFF));
									if(total)
									{
										for (index = 0;index < (total+unitMax-1)/unitMax;index++)
										{//开始分帧
											afnPoint.pDI02250XFF = (TCSG_02250XFF *)Data(&shBaseUp);
											//获取送数量
											afnPoint.pDI02250XFF->total = WBin2Bcd(total);

											pOutBuf = (uint8 *)(afnPoint.pDI02250XFF+1);
											bRc = mpReadRealData(p->pnArray[wPn],sds.data_type,(uint32)((dwCurDI&0xFFFFFF00)+1+index),(HPARA)&uDataSet);
											infoLen = csg_structdata_2_gybuf(sds.data_type,0,0,(HPARA)&uDataSet,pOutBuf);
											if(infoLen)
											{
												afnPoint.pDI02250XFF->now = Bin2Bcd((uint8)(infoLen/unitSize));
												SetAttachSize(afnPoint.pDI02250XFF->now*unitSize);
												if(index != ((total+unitMax-1)/unitMax - 1))
												{//最后一帧不分包
													MoveNext( &shBaseUp, AT_AFN_0C, dwCurDI );
													StartNewFrame(pAfnBaseDwn,&shBaseUp);										//开辟新帧		
													AddUnitID( pAfnBaseDwn, &shBaseUp,dwCurDI, 0,  GetAfn0CDISize(&shBaseUp,dwCurDI));
													MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );	
												}
											}											
										}
									}
								}
							}
						}
#endif
						else
						{
							uint16 extmp = 0xFFFF;

#ifdef FUNC_FLEXIBLE_CTRL
							if(extmp == 0xFFFF)
								extmp = sys_flexibleDataLen(dwCurDI,NULL);
#endif
#ifdef FUNC_VPP
							if(extmp == 0xFFFF)
								extmp = sys_vppDataLen(dwCurDI,NULL);
#endif
							if(extmp != 0xFFFF)
								bRc = bDirectGetData(p->pnArray[wPn],&dwCurDI,1,Data(&shBaseUp),NULL);
						}
						MoveNext( &shBaseUp, AT_AFN_0C, dwCurDI );//上行帧滚动
						if(!bRc)
							byEDC++;
					}//for(dwCombDI)
				}

			}//for(wMPNo)
		}
		if (NoData(&shBaseUp))
			AllDeny(&shBaseUp);
		else
		{
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
			AddTp(pAfnBaseDwn, &shBaseUp);
#endif
			AddTail( pAfnBaseDwn, &shBaseUp ,TRUE);
		}
		return;
	}//if(SmockWriteAFNup)
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Make645CombFrame
//	函数功能 : 组645组合抄读帧
//	处理过程 :
//	备    注 : 用于主站进行组合抄读操作
//	作    者 :
//	时    间 :
//	返 回 值 : uint8 645帧长度
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 Make645CombFrame(uint16 wMPNo,uint8 *pBuf,uint32 *pdwDI,uint8 byDINum)
{
TMDlt645Fm *pTxFm = NULL;
uint8 *pData = NULL;
CSG_METER_T *p_mp = pGetMeter(wMPNo);
uint8 byLen = 0;
uint8 byCS;
uint8 byl;
uint32 dwTmpDI;

	CHECKPTR(pBuf,0);
	if((byDINum > MAX_DINUM) || (csg_mp_IsGy97(wMPNo)))
		return FALSE;
	pTxFm = (TMDlt645Fm *)pBuf;
	pData = (uint8 *)(pTxFm+1);
	pTxFm->byS68 = 0x68;
	pTxFm->byE68 = 0x68;

	CHECKPTR(p_mp,0);
	memcpy(pTxFm->Addr,p_mp->cfg.basic.addr.szaddr,6);
	pTxFm->byCtrl = 0x11;
	pTxFm->byDataLen = (uint8)(5*byDINum+3);
	byLen += sizeof(TMDlt645Fm);
	dwTmpDI = (uint32)(0xEEEEEE00 | Bin2Bcd(byDINum));
	memcpy(pData,&dwTmpDI,sizeof(uint32));
	byLen += 4;
	for (byl = 0; byl < byDINum; byl++)
	{
		dwTmpDI = pdwDI[byl];
		memcpy(&pBuf[byLen],&dwTmpDI,sizeof(uint32));
		byLen += sizeof(uint32);
		if(byl < (uint8)(byDINum-1))
		{
			pBuf[byLen++] = 0xBB;
		}
	}
	Add33(pData,(uint16)(byLen-sizeof(TMDlt645Fm)));

	byCS = CheckSum(&pTxFm->byS68,(uint32)byLen);
	pBuf[byLen++]	= byCS;
	pBuf[byLen++]	= 0x16;

	return (uint8)byLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Make645CtrlFrame
//	函数功能 : 组645控制帧
//	处理过程 :
//	备    注 : 用于主站进行拉合闸操作
//	作    者 : 张顺
//	时    间 : 2018年1月12日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
uint8 Make645CtrlFrame(uint16 wMPNo,uint8 byCtrl,uint8 *pBuf,uint32 dwDI,TTime *tTime,uint8 *InBuf,uint8 InBufLen)
{
TMDlt645Fm *pTxFm = NULL;
uint8 *pData = NULL;
CSG_METER_T *p_mp = pGetMeter(wMPNo);
uint8 byIndex;
uint32 dwPass;
uint32 dwOpcode;
uint32 dwTime;
uint8 byValidMin;
uint8 byCS;
TTime Time;
uint8 i;

	CHECKPTR(pBuf,0);
	pTxFm = (TMDlt645Fm *)pBuf;
	pData = (uint8 *)(pTxFm+1);
	pTxFm->byS68 = 0x68;
	pTxFm->byE68 = 0x68;
	byIndex = 0;
	if (wMPNo == 0xFFFF)
	{
		memset(pTxFm->Addr,0x99,6);
		pTxFm->byCtrl = 0x08;
		pTxFm->byDataLen = 0x06;
		if (GetTime(&Time))
		{
			pData[byIndex++]	= Bin2Bcd(Time.Sec)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Min)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Hour)+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Day)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Mon)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd((uint8)(Time.wYear%100)) + 0x33;
		}
		else
			return 0;
	}
	else
	{
		CHECKPTR(p_mp,0);
		memcpy(pTxFm->Addr,p_mp->cfg.basic.addr.szaddr,6);
#ifdef FUNC_LVTS
		csg_mp_fzAddr(wMPNo,&pTxFm->Addr[0]);
#endif
		if ((dwDI==0) && (((byCtrl>=0) && (byCtrl<=3)) || (byCtrl==0x09)))
		{
			pTxFm->byCtrl = 0x1C;
			pTxFm->byDataLen = 16;
			csg_mp_CSGGetCtrlPara(wMPNo,&dwPass,&dwOpcode,&byValidMin);
			pData[byIndex++]	= LLBYTE(dwPass)+0x33;
			pData[byIndex++]	= LHBYTE(dwPass)+0x33;
			pData[byIndex++]	= HLBYTE(dwPass)+0x33;
			pData[byIndex++]	= HHBYTE(dwPass)+0x33;
			pData[byIndex++]	= LLBYTE(dwOpcode)+0x33;
			pData[byIndex++]	= LHBYTE(dwOpcode)+0x33;
			pData[byIndex++]	= HLBYTE(dwOpcode)+0x33;
			pData[byIndex++]	= HHBYTE(dwOpcode)+0x33;
			dwTime	= (uint32)(GetSec()+byValidMin*60);
			if(byCtrl == 0)
				byCtrl	= 0x1A;
			else if(byCtrl == 1)
				byCtrl	= 0x1B;
			else if(byCtrl == 9)
				byCtrl	= 0x1C;
			else if(byCtrl == 2)
				byCtrl	= 0x3A;
			else if(byCtrl == 3)
				byCtrl	= 0x3B;

			pData[byIndex++]	= byCtrl + 0x33;
			pData[byIndex++]	= 0x33;
			Sec2Time(dwTime,&Time);
			pData[byIndex++]	= Bin2Bcd(Time.Sec)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Min)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Hour)+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Day)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd(Time.Mon)	+ 0x33;
			pData[byIndex++]	= Bin2Bcd((uint8)(Time.wYear%100)) + 0x33;
		}
		else
		{
			if ((HHBYTE(dwDI) == 0x06) && (HLBYTE(dwDI) == 0x10 || HLBYTE(dwDI) == 0x11))
			{
				pTxFm->byCtrl = byCtrl;
				pTxFm->byDataLen = 0x0A;
				pData[byIndex++] = LLBYTE(dwDI)+0x33;
				pData[byIndex++] = LHBYTE(dwDI)+0x33;
				pData[byIndex++] = HLBYTE(dwDI)+0x33;
				pData[byIndex++] = HHBYTE(dwDI)+0x33;
				pData[byIndex++] = 0x34;
				pData[byIndex++] = Bin2Bcd(tTime->Min)+0x33;
				pData[byIndex++] = Bin2Bcd(tTime->Hour)+0x33;
				pData[byIndex++] = Bin2Bcd(tTime->Day)+0x33;
				pData[byIndex++] = Bin2Bcd(tTime->Mon)+0x33;
				pData[byIndex++] = Bin2Bcd((uint8)(tTime->wYear%100))+0x33;
			}
			else if(byCtrl == 0x14)
			{//写数据
				csg_mp_CSGGetCtrlPara(wMPNo,&dwPass,&dwOpcode,&byValidMin);
				pTxFm->byCtrl = byCtrl;
				pTxFm->byDataLen = 12+InBufLen;
				pData[byIndex++] = LLBYTE(dwDI)+0x33;
				pData[byIndex++] = LHBYTE(dwDI)+0x33;
				pData[byIndex++] = HLBYTE(dwDI)+0x33;
				pData[byIndex++] = HHBYTE(dwDI)+0x33;
				pData[byIndex++] = LLBYTE(dwPass)+0x33;
				pData[byIndex++] = LHBYTE(dwPass)+0x33;
				pData[byIndex++] = HLBYTE(dwPass)+0x33;
				pData[byIndex++] = HHBYTE(dwPass)+0x33;
				pData[byIndex++] = LLBYTE(dwOpcode)+0x33;
				pData[byIndex++] = LHBYTE(dwOpcode)+0x33;
				pData[byIndex++] = HLBYTE(dwOpcode)+0x33;
				pData[byIndex++] = HHBYTE(dwOpcode)+0x33;
				if(InBuf != NULL)
				{
					for(i=0; i<InBufLen; i++)
					{
						pData[byIndex++] = InBuf[i] + 0x33;
					}
				}
			}
			else
			{
				pTxFm->byCtrl = byCtrl;
				pTxFm->byDataLen = 4;
				pData[byIndex++] = LLBYTE(dwDI)+0x33;
				pData[byIndex++] = LHBYTE(dwDI)+0x33;
				pData[byIndex++] = HLBYTE(dwDI)+0x33;
				pData[byIndex++] = HHBYTE(dwDI)+0x33;
			}
		}
	}
	byCS = CheckSum(&pTxFm->byS68,(uint32)(byIndex+sizeof(TMDlt645Fm)));
	pData[byIndex++]	= byCS;
	pData[byIndex++]	= 0x16;

	return (uint8)(byIndex+sizeof(TMDlt645Fm));
}

#ifdef FUNC_VPP
static uint8 Make645vppFrame(uint16 wMPNo,uint8 *pBuf,uint32 dwDI)
{
TVPP645Fm *pTxFm = NULL;
uint8 *pData = NULL;
CSG_METER_T *p_mp = pGetMeter(wMPNo);
uint8 byIndex=0;
uint8 byCS;

	CHECKPTR(pBuf,0);
	pTxFm = (TVPP645Fm *)pBuf;
	pData = (uint8 *)(pTxFm+1);
	pTxFm->byS68 = 0x68;
	pTxFm->byE68 = 0x68;
	CHECKPTR(p_mp,0);
	memcpy(pTxFm->Addr,p_mp->cfg.basic.addr.szaddr,6);
	pTxFm->byCtrl = 0x1F;
	pTxFm->wDataLen = 4;
	pData[byIndex++] = LLBYTE(dwDI)+0x33;
	pData[byIndex++] = LHBYTE(dwDI)+0x33;
	pData[byIndex++] = HLBYTE(dwDI)+0x33;
	pData[byIndex++] = HHBYTE(dwDI)+0x33;
	byCS = CheckSum(&pTxFm->byS68,(uint32)(byIndex+sizeof(TVPP645Fm)));
	pData[byIndex++]	= byCS;
	pData[byIndex++]	= 0x16;

	return (uint8)(byIndex+sizeof(TVPP645Fm));
}
#endif

////////////////////////////////////////////
//	函 数 名 : bDirectGetData
//	函数功能 : 立即采集电能表数据
//	处理过程 :
//	备    注 : 用于主站立即抄表模式
//	作    者 : WANG.KC
//	时    间 : 2024年10月15日
//	返 回 值 : TRUE 收到合法数据 其他情况均返回FALSE
//	参数说明 : wMPNo 测量点号  pDIList数据标识列表
//           : pOutBuf 返回数据缓冲区指针
////////////////////////////////////////////
BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 diNum,uint8 *pOutBuf,uint8 *status)
{
	TProxyInfo proxy;
	HPARA hData=NULL;
	TMDlt645Fm *pHead = NULL;
	TTime tTime = {0};
	uint32 hash=0xFFFFFFFF;
	uint16 len;
	uint8 i,diNumReq,num = 0,dataLen,pack,res;
	uint8 *pRec,*pData = NULL;
	uint8 Data[256];
	BOOL bRc=FALSE;
	uint32 dwRc;
	uint32 dwOffset=0;
	uint32 dwDI1,dwDI2;

	if (csg_mp_IsValid(wMPNo))
	{
		memset(Data,0,sizeof(Data));
		memset(&proxy,0,sizeof(proxy));
		//组织参数
		proxy_mpParam(wMPNo,&proxy,0,200);
		proxy.taskWord = 0x80;

		//通讯状态，先置无效
		if(status)
			*status = 0;

		if(diNum > 1)	//组合抄读
		{
			if(csg_mp_IsGy97(wMPNo))
				return FALSE;
			if(diNum > MAX_DINUM)
				return FALSE;
			diNumReq = diNum;
			len = 0;
			//限制下行透抄报文长度
			for(i = 0;i < diNum;i++)
			{
				len += (uint16)(GetAfn0CDISize(NULL,pDIList[i]) + 6);//数据长度1Byte+数据标识4Byte+数据+0xBB
				if(len > 165)
					break;
			}
			if(i < diNumReq)
				return FALSE;							//不能完整组合时退回单抄
			diNum = i;
			proxy.len = Make645CombFrame(wMPNo,Data,pDIList,diNum);
		}
		else
		{//单帧抄读
			if((pDIList[0] >= 0xe1000060) && (pDIList[0] <= 0xe1000063))
				dwDI2 = 0x03700000 + (pDIList[0] - 0xe1000060) * 0x100;
			else
				dwDI2 = pDIList[0];
#ifdef FUNC_VPP
			if((proxy.protocol == 1)&&(csg_mp_checkCategory(wMPNo,0x48)))
			{
				proxy.len = Make645vppFrame(wMPNo,Data,dwDI2);
			}
			else
#endif
			proxy.len = Make645CtrlFrame(wMPNo,0x11,Data,dwDI2,&tTime,NULL,0);
		}

		proxy.hData = Data;
		if(proxy_send(&proxy,&hash) == PROXY_ERR_SUCCESS)
		{
			res = proxy_revc(hash,&hData,&len,proxy.timeOut+1);
//			Trace("result is %d ",res);
			if (res == PROXY_ERR_SUCCESS)
				pRec = (uint8 *)hData;
		}
		if(hData)
		{
#ifdef FUNC_VPP
			if((proxy.protocol == 1)&&(csg_mp_checkCategory(i,0x48)))
				dwRc = searchVpp645Frame(FALSE,TRUE,pRec,(uint32)len,&dwOffset);
			else
#endif
			dwRc	= Search645_07Frame(FALSE,TRUE,pRec,(uint32)len,&dwOffset);
			if((dwRc & FM_SHIELD) == FM_OK)
			{
				pHead = (TMDlt645Fm *)&pRec[dwOffset];

				//接收到数据
				if(status)
					*status = 1;
				if((pHead->byCtrl&BIT7) && ((pHead->byCtrl&BIT6)==0))
				{
					if(status)
						*status = 2;
					pData = (uint8 *)(pHead+1);
					Sub33(pData,pHead->byDataLen);
					dataLen = pHead->byDataLen;
					if (csg_mp_IsGy97(wMPNo))
					{
						if (dataLen > sizeof(uint16))
						{
							dataLen -= sizeof(uint16);
							pData += sizeof(uint16);
							if(pOutBuf)
								memcpy(pOutBuf,pData,dataLen);
							bRc = (dataLen > 0);
						}
					}
					else
					{
						if (dataLen > sizeof(uint32))
						{
							if(diNum > 1) //组合抄读
							{
								bRc = TRUE;
								dataLen -= sizeof(uint32);
								memcpy(&dwDI1,pData,sizeof(uint32));
								pData += sizeof(uint32);
								num = Bcd2Bin(LLBYTE(dwDI1))&0xFF;
								if((num == diNum) && (dataLen > 0))					//数据标识个数正确
								{
									if(pOutBuf)
										memcpy(pOutBuf,pData,dataLen);
								}
								else
									bRc = FALSE;
							}
							else
							{
								dataLen -= sizeof(uint32);
								pData += sizeof(uint32);
								if ((HHBYTE(pDIList[0])==0x01) && (HLBYTE(pDIList[0]) <= 0x46))
								{
									pack = (uint8)(dataLen/8);
									if(pOutBuf)
									{
										for (i=0;i<pack;i++)
										{
#if(MUSER == MAR_HAI_NAN)
											memcpy(&pOutBuf[i*8],&pData[i*8],8);											
#else
											memcpy(&pOutBuf[i*8+0],&pData[i*8+3],5);
											memcpy(&pOutBuf[i*8+5],&pData[i*8+0],3);											
#endif
										}
									}
								}
								else
								{
									if(pDIList[0] == 0x06E00001)
									{
										if(pOutBuf)
										{
											if(dataLen > 6)
												memcpy(pOutBuf,&pData[6],(size_t)(dataLen-6));
											else
												memcpy(pOutBuf,pData,dataLen);
										}
									}
									else
									{
#ifdef FUNC_FLEXIBLE_CTRL
										uint8 unitLen;
										uint16 apduLen;
										uint8 multiple,muLen=0;

										apduLen = sys_flexibleDataLen(pDIList[0],&unitLen);
										if((apduLen != 0xFFFF)&&(pOutBuf))
										{
											if(unitLen == 0)
											{//固定长度
												memcpy(pOutBuf,pData,apduLen);
											}
											else
											{//可变长度
												if(unitLen == 0xFF)
												{//采用报文长度
													memcpy(pOutBuf,pData,dataLen);
													SetAttachSize(dataLen);
												}
												else
												{
													uint8 totalNum = 0;
													if(!sys_flexibleHaveNum(pDIList[0],&totalNum))
													{
														pOutBuf[muLen++] = (dataLen/unitLen - totalNum);
														apduLen = 0;
													}
													multiple = (dataLen-apduLen)/unitLen;
													memcpy(&pOutBuf[muLen],pData,(apduLen+multiple*unitLen));
													SetAttachSize(multiple*unitLen);
												}
											}
										}
										else
#endif
										{
											if(pOutBuf)
												memcpy(pOutBuf,pData,dataLen);
										}
									}
								}
								bRc = (dataLen > 0);
								if ((HHBYTE(pDIList[0])==0x01) && (HLBYTE(pDIList[0]) <= 0x46))
									bRc = (pack > 0);
							}
						}
					}
				}
			}
			else
			{
				bRc = FALSE;
			}
		}
		//销毁
		proxy_distory(hash);
	}
	return bRc;
}

////////////////////////////////////////////
//	函 数 名 : bDirectGetCurvData
//	函数功能 : 立即采集电能表曲线数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2026年1月30日
//	返 回 值 :
//	参数说明 :
//           :
////////////////////////////////////////////
BOOL bDirectGetCurvData(uint16 wMPNo,uint32 *pDIList,uint8 diNum,uint8 *pOutBuf,TTime *tTime)
{
	TProxyInfo proxy;
	HPARA hData=NULL;
	TMDlt645Fm *pHead = NULL;
	uint32 hash=0xFFFFFFFF;
	uint16 len;
	uint8 dataLen,res;
	uint8 *pRec,*pData = NULL;
	uint8 Data[256];
	BOOL bRc=FALSE;
	uint32 dwRc;
	uint32 dwOffset=0;

	if (csg_mp_IsValid(wMPNo))
	{
		memset(Data,0,sizeof(Data));
		memset(&proxy,0,sizeof(proxy));
		//组织参数
		proxy_mpParam(wMPNo,&proxy,0,200);
		proxy.taskWord = 0x80;

		proxy.len = Make645CtrlFrame(wMPNo,0x11,Data,pDIList[0],tTime,NULL,0);

		proxy.hData = Data;
		if(proxy_send(&proxy,&hash) == PROXY_ERR_SUCCESS)
		{
			res = proxy_revc(hash,&hData,&len,proxy.timeOut+1);
			if (res == PROXY_ERR_SUCCESS)
				pRec = (uint8 *)hData;
		}
		if(hData)
		{
			dwRc	= Search645_07Frame(FALSE,TRUE,pRec,(uint32)len,&dwOffset);
			if((dwRc & FM_SHIELD) == FM_OK)
			{
				pHead = (TMDlt645Fm *)&pRec[dwOffset];

				if((pHead->byCtrl&BIT7) && ((pHead->byCtrl&BIT6)==0))
				{
					pData = (uint8 *)(pHead+1);
					Sub33(pData,pHead->byDataLen);
					dataLen = pHead->byDataLen;
					if (csg_mp_IsGy97(wMPNo))
					{
						if (dataLen >= sizeof(uint16))
						{
							dataLen -= sizeof(uint16);
							pData += sizeof(uint16);
							if(pOutBuf)
								memcpy(pOutBuf,pData,dataLen);
							bRc = TRUE;
						}
					}
					else
					{
						if (dataLen >= (sizeof(uint32) +5))
						{
							pData += sizeof(uint32);//解时间
							tTime->Min = Bcd2Bin(pData[0]);
							tTime->Hour =Bcd2Bin(pData[1]);
							tTime->Day = Bcd2Bin(pData[2]);
							tTime->Mon = Bcd2Bin(pData[3]);
							tTime->wYear = 2000 + Bcd2Bin(pData[4]);
							pData +=  5;//数据
							dataLen -= (sizeof(uint32) + 5);
							if(pOutBuf)
								memcpy(pOutBuf,pData,dataLen);
							bRc = TRUE;
						}
					}
				}
			}
			else
				bRc = FALSE;
		}
		//销毁
		proxy_distory(hash);
	}
	return bRc;
}

BOOL bDirectWriteData(uint16 wMPNo,uint32 pDIList,uint8 *pInBuf,uint8 InBufLen)
{
	TProxyInfo proxy;
	HPARA hData=NULL;
	TMDlt645Fm *pHead = NULL;
	TMDlt645Fm *pTxHead = NULL;
	uint32 hash=0xFFFFFFFF;
	uint16 len=0;
	uint8 res;
	uint8 *pRec=NULL;
	uint8 Data[256];
	BOOL bRc=FALSE;
	uint32 dwRc;
	uint32 dwOffset=0;
	uint32 dwPos=0;
	uint32 dwFmLen=0;
	TTime tTime = {0};

	if (csg_mp_IsValid(wMPNo))
	{
		memset(Data,0,sizeof(Data));
		memset(&proxy,0,sizeof(proxy));
		//组织参数
		proxy_mpParam(wMPNo,&proxy,0,200);
		proxy.taskWord = 0x80;
		proxy.len = Make645CtrlFrame(wMPNo,0x14,Data,pDIList,&tTime,pInBuf,InBufLen);
		proxy.hData = Data;
		if(proxy_send(&proxy,&hash) == PROXY_ERR_SUCCESS)
		{
			res = proxy_revc(hash,&hData,&len,proxy.timeOut+1);
			if (res == PROXY_ERR_SUCCESS)
				pRec = (uint8 *)hData;
		}
		if((pRec != NULL) && (len >= MIN_RX645FM_SIZE))
		{
			pTxHead = (TMDlt645Fm *)Data;
			while(dwPos < (uint32)len)
			{
				dwOffset = 0;
				dwRc	= Search645_07Frame(FALSE,TRUE,&pRec[dwPos],(uint32)len - dwPos,&dwOffset);
				if((dwRc & FM_SHIELD) != FM_OK)
					break;
				pHead = (TMDlt645Fm *)&pRec[dwPos + dwOffset];
				if((memcmp(pHead->Addr,pTxHead->Addr,6) == 0)
					&& (pHead->byCtrl == 0x94)
					&& (pHead->byDataLen == 0))
				{
					bRc = TRUE;//写参数正常应答(C=0x94,L=0x00)
					break;
				}
				dwFmLen = dwRc & (~FM_SHIELD);
				if(dwFmLen == 0)
					break;
				dwPos += dwOffset + dwFmLen;
			}
		}
		//销毁
		proxy_distory(hash);
	}
	return bRc;
}
//#endif
