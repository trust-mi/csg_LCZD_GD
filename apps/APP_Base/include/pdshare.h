#ifndef _PDSHARE_H_
#define _PDSHARE_H_
#include "SdataCenter.h"
#define DCADCMODEL	 "DC_ADC_frozen"
#define DCMETERMODEL "DC_Meter_frozen"
#define DCCCOMODEL   "DC_CCO"
#define DCSTAMODEL   "DC_STA"

#ifdef FUNC_DATASHARE
typedef struct
{
    uint32        id;
    uint16        pos;
	uint8         decimal;
}DATA_ITEM;

typedef struct {
    uint32 id;
    uint8 data_type;
    uint8 item_count;
    const char **names;
    double divisor;
} FROZEN_DATA_CONFIG;

// 定义名称数组
static const char *vol_names[] = {"tgUa", "tgUb", "tgUc"};
static const char *cur_names[] = {"tgIa", "tgIb", "tgIc","tgI0"};
static const char *pwr_names[] = {"tgP", "tgPa", "tgPb", "tgPc"};
static const char *q_names[] = {"tgQ", "tgQa", "tgQb", "tgQc"};
static const char *pf_names[] = {"tgPF", "tgPFa", "tgPFb", "tgPFc"};
static const char *sup_wh_names[] = {"tgSupWh", "tgSupWh1", "tgSupWh2", "tgSupWh3", "tgSupWh4"};
static const char *rtl_wh_names[] = {"tgRtlWh", "tgRtlWh1", "tgRtlWh2", "tgRtlWh3", "tgRtlWh4"};
//static const char *sup_varh_names[] = {"tgSupVarh"};
//static const char *rtl_varh_names[] = {"tgRtlVarh"};

// 配置数据定义
static const FROZEN_DATA_CONFIG frozen_config[] = {
	{0x061001FF, MTP_AI_VOL, 3, vol_names, 10.0},
    {0x061002FF, MTP_AI_CUR, 3, cur_names, 1000.0},
    {0x061003FF, MTP_AI_PWR, 4, pwr_names, 10000.0},
    {0x061004FF, MTP_AI_PWR, 4, q_names, 10000.0},
    {0x061005FF, MTP_AI_PF, 4, pf_names, 1000.0},
	{0x061201FF, MTP_AI_VOL, 3, vol_names, 10.0},
    {0x061202FF, MTP_AI_CUR, 3, cur_names, 1000.0},
    {0x061203FF, MTP_AI_PWR, 4, pwr_names, 10000.0},
    {0x061204FF, MTP_AI_PWR, 4, q_names, 10000.0},
    {0x061205FF, MTP_AI_PF, 4, pf_names, 1000.0},
    {0x0201FF00, MTP_RR_VOL, 3, vol_names, 10.0},
    {0x0202FF00, MTP_RR_CUR, 3, cur_names, 1000.0},
    {0x0203FF00, MTP_RR_PWR, 4, pwr_names, 10000.0},
    {0x0204FF00, MTP_RR_PWR, 4, q_names, 10000.0},
    {0x0206FF00, MTP_RR_PF, 4, pf_names, 1000.0},
//  {0x0001FF00, MTP_CI, 5, sup_wh_names, 100.0},
//  {0x0002FF00, MTP_CI, 5, rtl_wh_names, 100.0},
	{0x050601FF, MTP_DCI, 5, sup_wh_names, 100.0},
    {0x050602FF, MTP_DCI, 5, rtl_wh_names, 100.0},
//  {0x0003FF00, MTP_CI, 1, sup_varh_names, 100.0},
//  {0x0004FF00, MTP_CI, 1, rtl_varh_names, 100.0},
	{0x02800001, MTP_RR_I0, 1, &cur_names[3], 1000.0}
};


//*******************************************
//配电数据共享模型
//*******************************************
DBC_Model Model_Meter[] = {
    {"tgSupWh",                MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 正向有功总电能
    {"tgSupWh1",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 正向有功电能尖
    {"tgSupWh2",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 正向有功电能峰
    {"tgSupWh3",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 正向有功电能平
    {"tgSupWh4",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 正向有功电能谷
    {"tgRtlWh",                MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 反向有功总电能
    {"tgRtlWh1",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 反向有功电能尖
    {"tgRtlWh2",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 反向有功电能峰
    {"tgRtlWh3",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 反向有功电能平
    {"tgRtlWh4",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // 反向有功电能谷
    {"tgSupVarh",              MODEL_TYPE_FLOAT,  "kVarh",0.5,    1.0,    1},    // 正向无功总电能
    {"tgRtlVarh",              MODEL_TYPE_FLOAT,  "kVarh",0.5,    1.0,    1},    // 反向无功总电能
    {"tgSupWhA",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // A相正向有功电能
    {"tgSupWhB",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // B相正向有功电能
    {"tgSupWhC",               MODEL_TYPE_FLOAT,  "kWh",  0.5,    1.0,    1},    // C相正向有功电能
    {"tgUa",                   MODEL_TYPE_FLOAT,  "V",    0.5,    1.0,    1},    // A相电压
    {"tgUb",                   MODEL_TYPE_FLOAT,  "V",    0.5,    1.0,    1},    // B相电压
    {"tgUc",                   MODEL_TYPE_FLOAT,  "V",    0.5,    1.0,    1},    // C相电压
    {"tgIa",                   MODEL_TYPE_FLOAT,  "A",    0.5,    1.0,    1},    // A相电流
    {"tgIb",                   MODEL_TYPE_FLOAT,  "A",    0.5,    1.0,    1},    // B相电流
    {"tgIc",                   MODEL_TYPE_FLOAT,  "A",    0.5,    1.0,    1},    // C相电流
    {"tgP",                    MODEL_TYPE_FLOAT,  "kW",   0.5,    1.0,    1},    // 总有功功率
    {"tgPa",                   MODEL_TYPE_FLOAT,  "kW",   0.5,    1.0,    1},    // A相有功功率
    {"tgPb",                   MODEL_TYPE_FLOAT,  "kW",   0.5,    1.0,    1},    // B相有功功率
    {"tgPc",                   MODEL_TYPE_FLOAT,  "kW",   0.5,    1.0,    1},    // C相有功功率
    {"tgQ",                    MODEL_TYPE_FLOAT,  "kVar", 0.5,    1.0,    1},    // 总无功功率
    {"tgQa",                   MODEL_TYPE_FLOAT,  "kVar", 0.5,    1.0,    1},    // A相无功功率
    {"tgQb",                   MODEL_TYPE_FLOAT,  "kVar", 0.5,    1.0,    1},    // B相无功功率
    {"tgQc",                   MODEL_TYPE_FLOAT,  "kVar", 0.5,    1.0,    1},    // C相无功功率
    {"tgPF",                   MODEL_TYPE_FLOAT,  "",     0.5,    1.0,    1},    // 功率因数
    {"tgPFa",                  MODEL_TYPE_FLOAT,  "",     0.5,    1.0,    1},    // A相功率因数
    {"tgPFb",                  MODEL_TYPE_FLOAT,  "",     0.5,    1.0,    1},    // B相功率因数
    {"tgPFc",                  MODEL_TYPE_FLOAT,  "",     0.5,    1.0,    1},    // C相功率因数
    {"tgI0",                   MODEL_TYPE_FLOAT,  "A",    0.5,    1.0,    1},    // 零线电流
    {"tgMeterCoverCloseEvent", MODEL_TYPE_INT,    "",     0.5,    1.0,    1},    // 合盖事件
    {"tgMeterCoverOpenEvent",  MODEL_TYPE_INT,    "",     0.5,    1.0,    1},    // 开盖事件
    {"tgPowerCutAlarm",        MODEL_TYPE_INT,    "",     0.5,    1.0,    1},    // 停电告警
    {"tgPowerCutCnt",          MODEL_TYPE_INT,    "",     0.5,    1.0,    1},    // 停电次数
    {"tgPowerCutTm",           MODEL_TYPE_INT,    "",     0.5,    1.0,    1},    // 停电总时间
    {"tgPowerOnAlarm",         MODEL_TYPE_INT,    "",     0.5,    1.0,    1}     // 上电告警
};

DBC_Model Model_CCO[] = {
    {"tgManuCode",            MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 厂商代码
    {"tgBootloaderVer",       MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // Bootloader版本号
    {"tgModlSWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 软件版本信息（模块）
    {"tgModlAssetNum",        MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 模块资产编号
    {"tgModlFirmwareDate",    MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 固件发布日期（模块）
    {"tgModlMAC",             MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 模块出厂MAC地址
    {"tgModlHWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件版本信息（模块）
    {"tgModlHWDate",          MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件发布日期（模块）
    {"tgChipManuCode",        MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 芯片厂商代码
    {"tgChipSWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 软件版本号（芯片）
    {"tgChipSWDate",          MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 软件发布日期（芯片）
    {"tgChipHWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件版本号（芯片）
    {"tgChipHWDate",          MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件发布日期（芯片）
    {"tgAppVer",              MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 应用程序版本号
    {"tgAddr",                MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 通信地址
    {"tgNetEstbRate",         MODEL_TYPE_FLOAT,  "",    0.0f,    1.0f,    1},    // 台区组网成功率
    {"tgNodeID",              MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 节点标识
    {"tgNodeLevel",           MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 节点层级
    {"tgNodeRole",            MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 节点角色
    {"tgDevType",             MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 设备类型
    {"tgSNID",                MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 本节点网络标识号
    {"tgNeighborSNID1",       MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 邻居节点1网络标识号
    {"tgNeighborSNID2",       MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 邻居节点2网络标识号
    {"tgNeighborSNID3",       MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 邻居节点3网络标识号
    {"tgSTFreq",              MODEL_TYPE_FLOAT,  "MHz", 0.0f,    1.0f,    1},    // 起始频率
    {"tgEdFreq",              MODEL_TYPE_FLOAT,  "MHz", 0.0f,    1.0f,    1},    // 结束频率
    {"tgPass0ChkType",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 过零自检
    {"tgSerialStatus",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 串口/485状态
    {"tgRebootReason",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 复位原因
    {"tgParallNum",           MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1}     // 并发数
};

DBC_Model Model_STA[] = {
    {"tgManuCode",            MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 厂商代码
    {"tgBootloaderVer",       MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // Bootloader版本号
    {"tgModlAssetNum",        MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 模块资产编号
    {"tgModlSWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 软件版本信息（模块）
    {"tgModlFirmwareDate",    MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 固件发布日期（模块）
    {"tgModlMAC",             MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 模块出厂MAC地址
    {"tgModlHWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件版本信息（模块）
    {"tgModlHWDate",          MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件发布日期（模块）
    {"tgChipManuCode",        MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 芯片厂商代码
    {"tgChipSWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 软件版本号（芯片）
    {"tgChipSWDate",          MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 软件发布日期（芯片）
    {"tgChipHWVer",           MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件版本号（芯片）
    {"tgChipHWDate",          MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 硬件发布日期（芯片）
    {"tgAppVer",              MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 应用程序版本号
    {"tgAddr",                MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 通信地址
    {"tgOnlineStatus",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 在线状态
    {"tgNodeID",              MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 节点标识
    {"tgProxyNodeID",         MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 代理节点标识
    {"tgJoinTime",            MODEL_TYPE_INT,    "s",   0.0f,    1.0f,    1},    // 节点加入网络时间
    {"tgProxyChgTimes",       MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 代理变更次数
    {"tgOfflineTimes",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 离线次数
    {"tgNodeLevel",           MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 节点层级
    {"tgNodeRole",            MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 节点角色
    {"tgDevType",             MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 设备类型
    {"tgLastOfflineTime",     MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 最后一次离线时长
    {"tgRejectStatus",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 被拒状态
    {"tgPass0ChkType",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 过零自检
    {"tgSerialStatus",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 串口/485状态
    {"tgLastOfflineReason",   MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 上次离网原因
    {"tgRebootReason",        MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 复位原因
    {"tgUpNodeAddr",          MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 上行节点地址
    {"tgUpNodeID",            MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 上行节点标识
    {"tgUpNodeLevel",         MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 上行节点层级
    {"tgUpCommSuccessRate",   MODEL_TYPE_FLOAT,  "%",   0.0f,    1.0f,    1},    // 上行通信成功率
    {"tgDownNodeAddr",        MODEL_TYPE_STRING, "",    0.0f,    1.0f,    1},    // 下行节点地址
    {"tgDownNodeID",          MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 下行节点标识
    {"tgDownNodeLevel",       MODEL_TYPE_INT,    "",    0.0f,    1.0f,    1},    // 下行节点层级
    {"tgDownCommSuccessRate", MODEL_TYPE_FLOAT,  "%",   0.0f,    1.0f,    1},    // 下行通信成功率
    {"tgCommSuccessRate",     MODEL_TYPE_FLOAT,  "%",   0.0f,    1.0f,    1},    // 上下行通信成功率
    {"tgSINR",                MODEL_TYPE_INT,    "dB",  0.0f,    1.0f,    1},    // 信噪比
    {"tgDecay",               MODEL_TYPE_INT,    "dB",  0.0f,    1.0f,    1}     // 衰减
};
#endif
#endif //_PDSHARE_H_
