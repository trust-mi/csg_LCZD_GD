///////////////////////////////////////////////////////////////
//	文 件 名 : appdaemon.c
//	文件功能 : 应用app检测
//	作    者 : 张东
//	创建时间 : 2023年7月23日
//	项目名称 : Apps
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "Ssecurity.h"

//排查mqtt触发读取，返回速度慢问题

#define MAX_AUTH_NUM	(5)

typedef struct {
	uint32	tTime;
	uint8	pw[16];
	uint8	msa;
}TAuthErr;

typedef struct{
	uint8	wptr;
	uint8	rptr;
	TAuthErr data[MAX_AUTH_NUM];
}TSecReport;

static TSecReport gSecRepMsg = {0};

static void _add_authMsg(uint8 *pw,uint8 msa)
{
	memcpy(gSecRepMsg.data[gSecRepMsg.wptr].pw,pw,16);
	gSecRepMsg.data[gSecRepMsg.wptr].msa = msa;
	gSecRepMsg.data[gSecRepMsg.wptr].tTime = GetSec();
	gSecRepMsg.wptr++;
	gSecRepMsg.wptr%=MAX_AUTH_NUM;
}

void secAuth_check(void)
{
	TAuthErr *pAuth=NULL;

	if(!CSGEventIsRec(0x13))
	{
		gSecRepMsg.rptr = gSecRepMsg.wptr;
		return;
	}
	for (;gSecRepMsg.rptr!=gSecRepMsg.wptr;)
	{
		pAuth = &gSecRepMsg.data[gSecRepMsg.rptr];
		mpCSGWriteERD7(0x13,pAuth->tTime,pAuth->pw,pAuth->msa);
		gSecRepMsg.rptr++;
		gSecRepMsg.rptr%=MAX_AUTH_NUM;
	}
}

static void _security_deal_authErr(HPARA hData)
{
	SEC_AUTHERR *pSec = (SEC_AUTHERR *)hData;

	if(NULL == pSec)
		return;
	if(CSGEventIsRec(0x13))
	{
		_add_authMsg(pSec->pw,pSec->msa);
	}
}

void security_deal_proxy(HPARA hData,uint8 fid)
{
	switch(fid)
	{
	case SEC_FID_AUTHERR:	_security_deal_authErr(hData);break;
	}
}
