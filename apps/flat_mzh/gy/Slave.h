#ifndef __SLAVE_H__
#define __SLAVE_H__
#include "__def.h"
#include "usrfunc.h"
#include "Flat_MZH.h"
#include "gy.h"

typedef struct _TSlave{
	TProtocol protocol;			//协议基类(必须放到第一位)
		
	uint32	m_mgyNo;			//主规约号
	uint32	m_LinkDelay;		//2分钟没有连接上切换到备用IP
	uint8	byLinkStatus;
}TSlave;

#endif
