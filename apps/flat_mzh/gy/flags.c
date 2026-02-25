#include "gy.h"
#include "usrfunc.h"

///////////////////////////////////////////////////////////////
//	函 数 名 : GetFlag
//	函数功能 : 获得任务标志位
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年9月9日
//	返 回 值 : void
//	参数说明 : uint32 dwFlagNo 标志位的序号
///////////////////////////////////////////////////////////////
uint32 GetFlag(uint32 dwFlagNo)
{
TProtocol *p=(TProtocol *)GethProtocol();
	
	return GetDot(p->m_Flags,dwFlagNo,MAX_FLAGNO);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : SetFlag
//	函数功能 : 设置任务标志位
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年9月9日
//	返 回 值 : void
//	参数说明 : uint32 dwFlagNo 标志位的序号
///////////////////////////////////////////////////////////////
void  SetFlag(uint32 dwFlagNo)
{
TProtocol *p=(TProtocol *)GethProtocol();
	
	SetDot(p->m_Flags,dwFlagNo,MAX_FLAGNO);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : ClearFlag
//	函数功能 : 清除任务标志位
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年9月9日
//	返 回 值 : void
//	参数说明 : uint32 dwFlagNo 标志位的序号
///////////////////////////////////////////////////////////////
void  ClearFlag(uint32 dwFlagNo)
{
TProtocol *p=(TProtocol *)GethProtocol();
	
	ClearDot(p->m_Flags,dwFlagNo,MAX_FLAGNO);
}

void  ClearAllFlag(void)
{//清除所有标识
TProtocol *p=(TProtocol *)GethProtocol();
	
	memset(p->m_Flags,0,sizeof(p->m_Flags));
}

///////////////////////////////////////////////////////////////
//	函 数 名 : CheckClearFlag
//	函数功能 : 检查并清除任务标志位
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : BOOL 标志位置位则返回TRUE
//	参数说明 : uint32 dwFlagNo 标志位的序号
///////////////////////////////////////////////////////////////
BOOL  CheckClearFlag(uint32 dwFlagNo)
{
	if(!GetFlag(dwFlagNo))
		return FALSE;
	
	ClearFlag(dwFlagNo);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函数功能 : 标志位设置/清除 （扩展）
///////////////////////////////////////////////////////////////
uint32 GetFlagEx(uint32 dwFlagNo,uint8 *pFlag)
{
	CHECKPTR(pFlag,0);
	
	return GetDot(pFlag,dwFlagNo,MAX_FLAGNO);
}

void  SetFlagEx(uint32 dwFlagNo,uint8 *pFlag)
{
	CHECKPTR0(pFlag);
	
	SetDot(pFlag,dwFlagNo,MAX_FLAGNO);
}

void  ClearFlagEx(uint32 dwFlagNo,uint8 *pFlag)
{
	CHECKPTR0(pFlag);
	
	ClearDot(pFlag,dwFlagNo,MAX_FLAGNO);
}

BOOL  CheckClearFlagEx(uint32 dwFlagNo,uint8 *pFlag)
{
	if(!GetFlagEx(dwFlagNo,pFlag))
		return FALSE;
	
	ClearFlagEx(dwFlagNo,pFlag);
	return TRUE;
}