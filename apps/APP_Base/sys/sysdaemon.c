 ///////////////////////////////////////////////////////////////
//	文 件 名 : sysdaemon.c
//	文件功能 :
//	作    者 : WANG.KC
//	创建时间 : 2014年9月26日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "csgFunc.h"

#define  MTID_SYS_TIMER_30000  (30000)
#define  MTID_SYS_TIMER_5000   (5000)
#define  MTID_SYS_TIMER_1000   (1000)

extern void RouterDaemon(void);
extern void appDaemon(void);
extern BOOL load_pd_portCfg(void);

static TSafeMoniotor safeMonitor={0};

static BOOL _check_safePort(uint16 port)
{
#if(!MOS_MSVC)
    FILE *fp;
    char line[256];
    BOOL connected = FALSE;

    //执行 netstat -tn 命令并获取输出流
    fp = popen("netstat -tn 2>/dev/null", "r");
    if (!fp)
	{
        perror("Failed to run netstat");
        return FALSE;
    }

    //跳过标题行（如 Proto Recv-Q Send-Q Local Address...）
    while (fgets(line, sizeof(line), fp))
	{
        char local_addr[128] = {0};
        char state[32] = {0};
		char *port_start;

        //解析本地地址和状态字段
        if (sscanf(line, "%*s %*d %*d %127s %*s %31s", local_addr, state) < 2)
		{
            continue; // 跳过格式不匹配的行
        }

        //提取端口号
        port_start = strrchr(local_addr, ':'); // 查找最后一个冒号
        if (!port_start)
			continue;
        port_start++; // 指向端口号起始位置

        //检查端口是否为22且状态为ESTABLISHED
        if (atoi(port_start) == port && strcmp(state, "ESTABLISHED") == 0)
		{
            connected = TRUE;
            break;
        }
    }
    pclose(fp);
    return connected;
#else
	return FALSE;
#endif
}

static void _deal_sysSafeEvent(uint8 type,uint8 status)
{
	if(CSGAlmIsCheck(0x60))
		mpCSGWriteAlmARD29(0,0x60,type,status);
	if((CSGEventIsRec(0x20))&&(status == 1))
		mpCSGWriteERD14(0x20,type);
}

//添加端口
BOOL add_safeMonitor(uint8 type,uint16 port,uint8 data,uint32 dealTime,BOOL bInit)
{
	TMoniotorInfo *pList = &safeMonitor.infoList[0];
	uint8 i=0;
	
	if((type == SER_MONITOR_MAX)&&(port == 0))
		return TRUE;
	if((data!=0)&&(data!=255))
	{
		//先查找
		for (i=0;i<SAFE_MONIOTOR_NUM;i++,pList++)
		{
			if((pList->valid == 1)&&(pList->type == type)&&(pList->port == port))
			{
				pList->valid = 1;
				pList->data = data;
				pList->dealTime = dealTime;
				pList->port = port;
				pList->status = 0;
				pList->type = type;
				break;
			}
		}
		//在申请
		if(i == SAFE_MONIOTOR_NUM)
		{
			pList = &safeMonitor.infoList[0];
			for (i=0;i<SAFE_MONIOTOR_NUM;i++,pList++)
			{
				if(pList->valid == 0)
				{
					pList->valid = 1;
					pList->data = data;
					pList->dealTime = dealTime;
					pList->port = port;
					pList->status = 0;
					pList->type = type;
					break;
				}
			}
		}
	}
	//无论是否查找，都需要操作
	if(i == SAFE_MONIOTOR_NUM)
	{//没有申请到空间的，不做延时处理
		if(data != 0xFF)
			data = 0;
	}
//	printf("add type %d port %d data %d dealTime %d init %d\n",type,port,data,dealTime,bInit);
	updata_safeMonitor(type,port,data,dealTime,FALSE,FALSE,bInit);
	return i < SAFE_MONIOTOR_NUM;
}

//删除监控服务
void del_safeMonitor(uint8 type,uint16 port)
{
	TMoniotorInfo *pList = &safeMonitor.infoList[0];
	uint8 i;
	
	for (i=0;i<SAFE_MONIOTOR_NUM;i++,pList++)
	{
		if((pList->valid == 1)&&(pList->type == type)&&(pList->port == port))
		{
			memset(pList,0,sizeof(TMoniotorInfo));
			break;
		}
	}
}

BOOL ondeal_portMonitor(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	if(dataid == 0xE0001302)
	{//端口监控
		add_safeMonitor(SER_MONITOR_RS485,0,pData[1],GetSec(),FALSE);
		add_safeMonitor(SER_MONITOR_BT,0,pData[3],GetSec(),FALSE);
		add_safeMonitor(SER_MONITOR_SSH,0,pData[4],GetSec(),FALSE);
	}
	return TRUE;
}

#if(APP_SEL == APP_STTU)
void _check_pd_config(void)
{
#if(!MOS_MSVC)
	static time_t lastTime = 0;
	uint32 nowTime;
	TTime tTime;
	
	GetFileAttrTime(PORT_CONFIG,&tTime);
	nowTime = Time2Sec(&tTime);
	if(lastTime == 0)
		lastTime = nowTime;
	if(lastTime != nowTime)
	{
		load_pd_portCfg();
		lastTime = nowTime;
	}
#endif
}
#endif

//端口监控
static void _port_monitor(void)
{
	TMoniotorInfo *pList = &safeMonitor.infoList[0];
	uint32 nowTime = GetSec();
	uint8 i;

	for (i=0;i<SAFE_MONIOTOR_NUM;i++,pList++)
	{
		if(pList->valid)
		{
			if((uint32)(nowTime - pList->dealTime) > (uint32)(pList->data*60))
			{//关闭
				updata_safeMonitor(pList->type,pList->port,0,0,TRUE,FALSE,FALSE);
				del_safeMonitor(pList->type,pList->port);
			}
		}
	}
}

static void _OnTimeOut(uint32 dwTimerID)
{
	TSysData *pSysData = pGetSysData();

	if(dwTimerID == MTID_SYS_TIMER_5000)
	{
		RouterDaemon();
	}
	else if(dwTimerID == MTID_SYS_TIMER_30000)
	{
		//ssh-22端口
		if(pSysData->sys_securityflag & BIT4)
		{
			if(!_check_safePort(22))
			{
				_deal_sysSafeEvent(4,0);
				pSysData->sys_securityflag &= ~BIT4;
			}
		}
		else
		{
			if(_check_safePort(22))
			{
				_deal_sysSafeEvent(4,1);
				pSysData->sys_securityflag |= BIT4;
			}
		}
		//ssh-35520端口
		if(pSysData->sys_securityflag & BIT5)
		{
			if(!_check_safePort(35520))
			{
				_deal_sysSafeEvent(4,0);
				pSysData->sys_securityflag &= ~BIT5;
			}
		}
		else
		{
			if(_check_safePort(35520))
			{
				_deal_sysSafeEvent(4,1);
				pSysData->sys_securityflag |= BIT5;
			}
		}
		//usb检查
		if(pSysData->sys_securityflag & BIT6)
		{
			if(!check_usb_insert())
			{
				_deal_sysSafeEvent(6,0);
				pSysData->sys_securityflag &= ~BIT6;
			}
		}
		else
		{
			if(check_usb_insert())
			{
				_deal_sysSafeEvent(6,1);
				pSysData->sys_securityflag |= BIT6;
			}
		}
	}
	else if(dwTimerID == MTID_SYS_TIMER_1000)
	{
		//端口检测
#if(APP_SEL == APP_STTU)
		_check_pd_config();
#endif
		_port_monitor();
		appDaemon();
	}
}

static BOOL _Init(HPARA hArg)
{
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)_OnTimeOut);
	os_SetTimer(MTID_SYS_TIMER_30000,30000);
	os_SetTimer(MTID_SYS_TIMER_5000,5000);
	os_SetTimer(MTID_SYS_TIMER_1000,1000);
	return TRUE;
}

void TK_SysDaemon(void)
{
	StdTaskEntry(_Init,0, 0);
}

