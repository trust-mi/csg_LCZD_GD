///////////////////////////////////////////////////////////////
//	文 件 名 : ctrlBase.c
//	文件功能 : 控制基础服务
//	作    者 : 张东
//	创建时间 : 2025年10月06日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "ctrlBase.h"

static uint32 TIMER_1S = 500;

#ifdef FUNC_FLEXIBLE_CTRL
extern void dualchan_daemon(void);
extern void dualchan_init(void);
extern void flexible_daemon(void);
extern void flexible_init(void);
#endif
#ifdef FUNC_VPP
extern void vpp_init(void);
extern void vpp_daemon(void);
#endif
#ifdef PEE_DEEP_APP
extern void plug_demo(void);
extern void plug_init(void);
#endif

//组接收内容
void make_ctrl_info(TNorthInfo *pInfo,uint8 type,uint16 mpno,uint16 index)
{
	if(NULL == pInfo)
		return;
	pInfo->type = type;
	pInfo->index = index;
	pInfo->mpno = mpno;
}

static void _OnTimeOut(uint32 dwTimerID)
{
#ifdef FUNC_FLEXIBLE_CTRL
	//双路控
	dualchan_daemon();
	//柔性控制
	flexible_daemon();
#endif
#ifdef FUNC_VPP
	vpp_daemon();
#endif
	//即插即用
#ifdef PEE_DEEP_APP
	plug_demo();
#endif
}

static void _ctrlBase_init(void)
{
#ifdef FUNC_FLEXIBLE_CTRL
	dualchan_init();
	flexible_init();
#endif

#ifdef FUNC_VPP
	vpp_init();
#endif

#ifdef PEE_DEEP_APP
	plug_init();
#endif
}

static BOOL _Init(HPARA hArg)
{
	_ctrlBase_init();
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_OnTimeOut);
	os_SetTimer(TIMER_1S,TIMER_1S);
	return TRUE;
}

void TK_softCtrl(HPARA hArg)
{
    StdTaskEntry(_Init,hArg,0);
}