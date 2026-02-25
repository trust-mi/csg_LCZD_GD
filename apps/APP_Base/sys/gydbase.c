///////////////////////////////////////////////////////////////
//	文 件 名 : gydbase.c
//	文件功能 : 有关规约基类内数据库的一些操作
//	作    者 : 吴成谱
//	创建时间 : 2004年2月4日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteDD
//	函数功能 : 向当前设备中写入电度数据
//	处理过程 :
//	备    注 : 单位(0.001kwh)
//	作    者 : 蒋剑跃
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : uint32 dwNo,电度序号0~4正有、5~9反有、10~14正无、15~19反无
//20~39 1~4象限无功、40~42A~C相正有、43~45A~C反有、46~48A~C相正无、49~51A~C反无	、52铜损、53铁损,54剩余电度	55-64组合有功
//				uint32 dwValue 电度值
///////////////////////////////////////////////////////////////
void WriteDD(uint16 wMPNo,uint32 dwNo,uint32 dwValue)
{
	mpWriteCI(wMPNo,dwNo,dwValue);
}

void WriteDayDD(uint8 byLastDays,uint16 wMPNo,uint32 dwNo,uint32 dwValue)
{//写x日冻结电度
	mpWriteDayCI(byLastDays,wMPNo,dwNo,dwValue);
}

void WriteMonDD(uint16 wMPNo,uint32 dwNo,uint32 dwValue)
{//写上月电度
	mpWriteMCI(wMPNo,dwNo,dwValue);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteYC
//	函数功能 : 向当前设备写入遥测值
//	处理过程 :
//	备    注 : 单位:电压(0.01V),电流(0.001A),有功(0.1w),无功(0.1var),功率因素(0.01%),相位角(0.01)
//	备    注 : 0~2A~C电压、3~5A~C电流、6~9总及A~C有、10~13无功率、14~17总及A~C功率因素、
//				18零序电流、19~21A~C电压相位角、22~24A~C电流相位角、25~28视在功率、29-频率 30~33 15分钟平均功率
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : uint32 dwNo,遥测序号
//				int nValue 遥测什值
///////////////////////////////////////////////////////////////
void  WriteYC(uint16 wMPNo,uint32 dwNo,int32 nValue)
{
	mpWriteAI(wMPNo,dwNo,nValue);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteXL
//	函数功能 : 写需量数据
//	处理过程 :
//	备    注 : 目前支持正反有无功
//	作    者 : jiangjy
//	时    间 : 2015年4月8日
//	返 回 值 : void
//	参数说明 : uint32 dwNo,
//				TXL *pXL
///////////////////////////////////////////////////////////////
void  WriteXL(uint16 wMPNo,uint32 dwNo,TXL *pXL)
{
	mpWriteXL(wMPNo,dwNo,pXL);
}

void WriteDayXL(uint16 wMPNo,uint32 dwNo,TXL *pXL)
{//上日需量冻结数据

	mpWriteDayXL(wMPNo,dwNo,pXL);
}

void  WriteMonXL(uint32 dwNo,TXL *pXL)
{//更新上月需量数据

//	mpWriteMonXL(wMPNo,dwNo,pXL);
}

/**************************************************************
 *	函 数 名 : WriteMeterData
 *	函数功能 : 写表一些其他数据
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月16日
 *	返 回 值 : void
 *	参数说明 : uint32 dwNo, 0--最近一次编程时间、1--最近一次编程次数
//				2--最近一次需量清零时间、3--最近一次需量清零次数
//				4--电表状态字，5--电网状态字，6--电表时间(相对于2000年的秒数)
//				7--电池工作时间,8--周休日状态字,9--剩余电量、10~16新645规约电表状态字
//				17--电表清零时间(相对于2000年的秒数)，18-电表清零次数
//				19-电表事件清零时间(相对于2000年的秒数)，20-电表事件清零次数
//				21-电表最近校时时间(相对于2000年的秒数)，22-电表校时次数,23-电表校时前时间(相对于2000年的秒数)
//				24-时段表编程总次数，25-最近一次时段表编程时间 26~28 ABC过压总次数 29~31 详见E1009D00中T1/T2/T3
//				uint32 dwVal
**************************************************************/
void WriteMeterData(uint16 wMPNo,uint32 dwNo,uint32 dwVal)
{
	if(dwNo > MAX_METDATA_NUM)
		return;
	mpWriteMeterData(wMPNo,dwNo,dwVal);
}


void WriteOtherData(uint16 wMPNo,uint32 dwNo,uint32 dwVal)
{
	if(dwNo > MAX_METDATA_NUM)
		return;
	mpWriteOtherData(wMPNo,dwNo,dwVal);
}

BOOL dealInfo(uint16 wMPNo,uint32 dwNo,uint32 dwVal)
{
	if(wMPNo >= CSG_MAX_MP_NUM)
		return FALSE;
	return mpDealInfo(wMPNo,dwNo,dwVal);
}

/**************************************************************
 *	函 数 名 : WriteMeterCfg
 *	函数功能 : 写电表的配置参数
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月16日
 *	返 回 值 : void
 *	参数说明 : uint32 dwNo,0--自动抄表日,1~2--有无功脉冲常数,(3~10)--时段参数,
 //					11--有功起始电度,12--无功起始电度 13 自动抄表日2  14 自动抄表日3，15~16电能表互感器变更
 //				uint32 dwVal
**************************************************************/
void WriteMeterCfg(uint16 wMPNo,uint32 dwNo,uint32 dwVal)
{
	if(dwNo > 22)
		return;
	mpWriteMetCfg(wMPNo,dwNo,dwVal);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteAIEx
//	函数功能 : 写扩充遥测数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月23日
//	返 回 值 : void
//	参数说明 : uint32 dwNo,0~1,A相失压次数、时间,...,6~7A相失流次数、时间,...,
//					12~13A相潮流反向次数、时间...18~19A相潮流反向次数、时间
//				uint32 dwAI
///////////////////////////////////////////////////////////////
void WriteAIEx(uint16 wMPNo,uint32 dwNo,uint32 dwAI)
{
	if(dwNo >= 37)
		return;
	mpWriteAIEx(wMPNo,dwNo,dwAI);
}

BOOL ReadAIEx(uint16 wMPNo,uint32 dwNo,uint32 *pdwAI)
{
	if(dwNo >= 37)
		return FALSE;
	return mpReadAIEx(wMPNo,dwNo,pdwAI);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : WritePre
//	函数功能 : 向当前设备中写入预付费
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : uint32 dwNo,0 状态、1(上1次)合闸发生时刻 2跳闸发生时刻 3上1次总购电数、4(当前)剩余金额、
// 5上1次累计购电金额、6(当前)透支金额 7 空闲
// 8开盖次数、9最近一次开盖时间
// 10时段编程次数、11最近一次时段编程时间  23 当前组合有功总 尖 峰 平 谷
///////////////////////////////////////////////////////////////
void WritePre(uint16 wMPNo,uint32 dwNo,uint32 dwValue)
{
	if(dwNo >= MAX_PREPAID_NUM)
		return;
	mpWritePrepaid(wMPNo,dwNo,dwValue);
}

BOOL ReadPre(uint16 wMPNo,uint32 dwNo,uint32 *pValue)
{
	if(dwNo >= MAX_PREPAID_NUM)
		return FALSE;
	return mpReadPrepaid(wMPNo,dwNo,pValue);
}

/******************************************************************
//	函 数 名 : WriteOpen
//	函数功能 :
//	处理过程 :
//	备    注 : 含扩展参数（开盖时电能）
//	作    者 : myk
//	时    间 : 2013年2月24日
//	返 回 值 : void
//0-尾盖打开次数,最近一次尾盖打开时间(相对于2000/1/1的秒数),尾盖打开结束时间
//1-开表盖次数,最近一次开表盖时间(相对于2000/1/1的秒数),开表盖结束时间
//2-磁场干扰次数,最近一次干扰时间(相对于2000/1/1的秒数),最近一次结束干扰时间
//3-计量芯片故障次数
//	参数说明 :
******************************************************************/
void  WriteOpen(uint16 wMPNo,uint32 dwNo,uint8 byNo,uint32 *pdwData,uint32 *pPara)
{
	if(dwNo >= 4)
		return;
	mpWriteOpen(wMPNo,(uint8)dwNo,byNo,pdwData,pPara);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : WritePre
//	函数功能 : 向当前设备中写入停上电
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : 0 停电次数 1 停电时间 2 上电时间
///////////////////////////////////////////////////////////////
void WriteStopPower(uint32 *pdwValue)
{



//.	mpWrieTDSysData(wMPNo,pdwValue);
}

uint32 ReadMPStopPower(uint16 wMPNo,uint32 dwNo,uint32 *pdwVal)
{
	if((dwNo > 3))
		return FALSE;

//.	return	mpReadTDSysData(wMPNo,dwNo,pdwVal);
	return FALSE;
}

/**************************************************************
 *	函 数 名 : WriteSy
 *	函数功能 : 保存失压数据
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月16日
 *	返 回 值 : void
 *	参数说明 : uint32 dwNo,
//				0--最近一次失压起始时间(相对于2000年秒数),1--最近一次失压结束时间(相对于2000年秒数)
//				uint32 dwVal
**************************************************************/
void WriteSy(uint32 dwNo,uint32 *pdwVal)
{

}

void WriteDL(uint16 wNo,uint32 dwData)
{
	if(wNo>4)
		return;
	//.	mpWriteDLInfo(wMPNo,wNo,dwData);
}



