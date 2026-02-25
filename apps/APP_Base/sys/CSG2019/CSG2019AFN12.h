#ifndef _CSG2019AFN12_H__
#define _CSG2019AFN12_H__
#if (MOS_MSVC)
#pragma pack(1)
#endif

typedef struct self_described_task{
//自描述 带时间
	uint8 byDataType;							//数据结构方式
	uint16 wDataCnt;								//数据组数
	uint8 byContent;								//带信息点标识，数据标识编码，时间，内容
}PACK TCSG_SelfDescribledTask;

typedef struct data_only_task{
//只包含数据内容不带时间
	uint8 byDataType;							//数据结构方式
	uint8 byContent;								//带信息点标志，内容
}PACK TCSG_DataOnlyTask;

//普通任务参数格式
typedef struct commTask{
	uint8 byIsValid;
	TCSG_DateTimeYMDHm upBaseTime; /**< 上报基准时间	*/
	uint8 byUpPeriodUnit;          /**< 上报周期单位	*/
	uint8 byUpPeriod;              /**< 上报周期 	    */
	uint8 byUpDataType;            /**< 数据结构（0-自描述 1-任务格式 2-云南扩展）	*/
	TCSG_DateTimeYMDHm sampleBaseTime;
	uint8 bySamplePeriodUnit;      /**< 采样周期单位	*/
	uint8 bySamplePeriod;          /**< 定时采集周期	*/
	uint8 bySampleRatio;           /**< 数据抽取倍率	*/
	uint16 wExeCnt;
	uint8 byContent;								//信息点标识组数N n个数据标识 数据标识组数M m个数据标识
}PACK TCSG_CommTaskPara;

//中继任务参数格式
typedef struct RelayTask{
	uint8 byIsValid;
	TCSG_DateTimeYMDHm upBaseTime;
	uint8 byUpPeriodUnit;
	uint8 byUpPeriod;
	TCSG_DateTimeYMDHm sampleBaseTime;
	uint8 bySamplePeriodUnit;
	uint8 bySamplePeriod;
	uint8 bySampleRatio;
	uint8 byRelayType;
	uint16 wExeCnt;

	uint8  byPortNum;							//端口号
	uint8  byBudNum;								//波特率
	uint8  byCsType;								//校验方式
	uint8  byDataBits;							//数据位
	uint8  byStopBits;							//停止位
	uint8  byTimeout;							//超时时间
	uint8  byRMessageLen;						//中继报文长度
	uint8  byContent;							//报文内容
}PACK TCSG_RelayTaskPara;

//表端任务参数格式
typedef struct mpTask{
	uint8 byIsValid;
	TCSG_DateTimeYMDHm upBaseTime;
	uint8 byUpPeriodUnit;
	uint8 byUpPeriod;
	uint8 byUpDataType;
	TCSG_DateTimeYMDHm sampleBaseTime;
	uint8 bySamplePeriodUnit;
	uint8 bySamplePeriod;
	uint8 bySampleRatio;
	TCSG_DateTimeYMDHm queryBaseTime;			//终端查询基准时间
	uint8 byQueryPeriodUnit;					//定时查询单位
	uint8 byQueryPeriod;						//定时查询周期
	uint16 wExeCnt;
	uint8 byContent;							//信息点标识组数N n个数据标识 数据标识组数M m个数据标识
}PACK TCSG_MPTaskPara;

//推送任务参数格式
typedef struct pushTask{
	uint8 byIsValid;
	TCSG_DateTimeYMDHm upBaseTime; /**< 推送基准时间	*/
	uint8 byUpPeriodUnit;          /**< 推送周期单位	*/
	uint8 byUpPeriod;              /**< 推送周期 	    */
	uint8 byUpDataType;            /**< 数据结构（0-自描述 1-任务格式）	*/
	TCSG_DateTimeYMDHm sampleBaseTime;
	uint8 bySamplePeriodUnit;      /**< 采样周期单位	*/
	uint8 bySamplePeriod;          /**< 定时采集周期	*/
	uint8 bySampleRatio;           /**< 数据抽取倍率	*/
	uint16 wExeCnt;
	uint16 pushPort;              //**< 数据推送端口	*/
	uint8 byContent;			  //信息点标识组数N n个数据标识 数据标识组数M m个数据标识
}PACK TCSG_PushTaskPara;

typedef union {
	uint8 TaskBuf[CSG_TKPARA_SIZE_MAX];
	TCSG_RelayTaskPara RealyTaskPara;
	TCSG_CommTaskPara  CommTaskPara;
	TCSG_MPTaskPara	   MpTaskPara;
}PACK TTask_Para;
#if (MOS_MSVC)
#pragma pack()
#endif

void DealAfn12(TCSG_FULL_FRAME_AFN_BASE	*pAfnBase);
void SetSelfTaskDataArr(TCSG_DATA_SHELL_BASE * pShBase,uint16 wCnt);
void SetSelfDesDataHead(TCSG_DATA_SHELL_BASE * pShBase,uint16 wData);
void SetTaskDataHead(TCSG_DATA_SHELL_BASE * pShBase);
#endif
