///////////////////////////////////////////////////////////////
//	文 件 名 : sysCSGFuncs.c
//	文件功能 : 南网终端数据处理
//	作    者 : jiangjy
//	创建时间 : 2015年4月7日
//	项目名称 : VerManage
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "ctrl.h"
#if(MOS_LINUX)
#include <ifaddrs.h>
#include <net/ethernet.h>
#include <arpa/inet.h>
#include <netpacket/packet.h>
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : sysCSGGetStatus
//	函数功能 : 读终端状态字
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年4月27日
//	返 回 值 : uint16
//	参数说明 : void
///////////////////////////////////////////////////////////////
extern uint16 ykJumpStatus(uint8 type);
extern BOOL IsYKJump(void);	
extern uint8 sysYxRead(void);
extern uint32 dualchan_yxStatus(void);
extern uint8 ykAttr_status(uint8 index);

//负控状态字
uint16 sysFKstatus(uint8 type)
{
	TCtrlParam *p = pGetCtrlParam();
	uint32 status; //备用全部填写1
	uint32 dualchan,ctrl;
	uint32 tmpFlag;

	if(type == 0)
	{
		//遥信
		status = 0;//0x87;//备用全部填写1
		dualchan = dualchan_yxStatus();
		//1~4
		tmpFlag = (dualchan&0x0F);
		tmpFlag = (tmpFlag<<3);
		status |= tmpFlag;
		//8~15
		tmpFlag = (dualchan>>4)&0xFF;
		tmpFlag = ((tmpFlag<<8)&0xFF00);
		status |= tmpFlag;
	}
	else
	{
		//遥控
		status = 0;//0x07;
		ctrl = ykJumpStatus(0);
		ctrl = ~ctrl;
		tmpFlag = (ctrl&0x0F);
		tmpFlag = (tmpFlag<<3);
		status |= tmpFlag;

		tmpFlag = (ctrl>>4)&0xFF;
		tmpFlag = ((tmpFlag<<8)&0xFF00);
		status |= tmpFlag;

		//保电
		if(p->commParam.bdFlag)
			status |=BIT7;
	}
//	Trace("FK type %d status %4X",type,status);
	return (uint16)status;
}

//0终端状态字
uint16 sysTerStatus(void)
{
	TCtrlParam *p = pGetCtrlParam();
	uint32 yxSta,ctrlSta;
	uint16 status = 0;
	uint16 tmpSta;

	//遥信
	yx_sysStatus(&yxSta);
	tmpSta=(uint16)~yxSta;
	if((tmpSta&BIT0)==0)
		status|=BIT0;
	tmpSta=(tmpSta>>1);
	if(tmpSta&0x0F)
		status|=(((tmpSta&0x0F)<<3)&0x78);
	//遥控
	ctrlSta= ykJumpStatus(0);
	tmpSta = (uint16)~ctrlSta;
	status |= (((tmpSta&0x0F)<<11)&0x7800);
	
	//保电状态
	if(p->commParam.bdFlag)
		status |=BIT15;
	if(IsYKJump())
		status |= BIT10;
	//功率控制
	if(p->pkParam.byFlag_PK&BIT0)
		status |=BIT9;
	//电量控制
	if(p->ekParam.byFlag_EK)
		status |= BIT8;
//	Trace("YX status %04X yx %04X YK %04X",status,yxSta,ctrlSta);
	return status; 
}

uint16 sysCSGCtrlStatus(void)
{
	TCtrlParam *p = pGetCtrlParam();
	uint16 status = 0;

	if(p->commParam.bdFlag)
		status |= BIT0;//保电
	if(gVars.autoBD&BIT0)
		status |= BIT1;//上电三分钟保电
	if(gVars.autoBD&BIT1)
		status |= BIT2;//无通讯保电

	if(p->ekParam.byFlag_EK&BIT0)
		status |= BIT3;//月电控
	if(p->ekParam.byFlag_EK&BIT1)
		status |= BIT4;//购电控

	if(p->pkParam.byFlag_PK&BIT0)
		status |= BIT5;//功控
	if(p->pkParam.byFlag_PK&BIT1)
		status |= BIT6;//厂休
	if(p->pkParam.byFlag_PK&BIT2)
		status |= BIT7;//临时限电

	return status;
}

void sysYkAttr(uint8 id,uint8 *data)
{
	if(id == 0)
		data[0] = 0;
	else if((id >= 1)&&(id <= 0x0E))
		data[0] = ykAttr_status((uint8)(id-1));
	else if(id == 0x0F)
	{
		uint8 i;
		
		data[0]=0;
		for (i=1;i<=0xE;i++)
		{
			data[i] = ykAttr_status((uint8)(i-1));
		}
	}
}

BOOL sysCSGReadTDInfo(uint8 byRStaType,uint32 dwNo,uint8 *pBuf)
{
	uint32 dwSta;

	if(dwNo == 0)
	{//停电次数
		sys_ReadRSta(7,byRStaType,&dwSta);		
	}
	else
	{
		sys_ReadRSta(6,byRStaType,&dwSta);
	}
	dwSta	= DWBin2Bcd(dwSta);
	pBuf[0]	= LLBYTE(dwSta);
	pBuf[1]	= LHBYTE(dwSta);
	pBuf[2]	= HLBYTE(dwSta); 
	return TRUE;
}

static BOOL _sysNetMac(char *name,uint8 *mac)
{
	BOOL bHit=FALSE;
#if(MOS_LINUX)
	struct ifaddrs *ifaddr, *ifa;

    if (getifaddrs(&ifaddr) == -1) 
		return bHit;
	
    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) 
	{
        if (ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_PACKET) 
		{
            struct sockaddr_ll *s = (struct sockaddr_ll *)ifa->ifa_addr;
            if ((s->sll_halen == 6)&&(strcmp(ifa->ifa_name,name) == 0))
			{
				memcpy(mac,s->sll_addr,6);
				bHit = TRUE;
				break;
            }
        }
    }
    freeifaddrs(ifaddr);
#endif
    return bHit;
}

BOOL sysCSGGetMac(uint8 *buf,uint8 len)
{
	BOOL bValid = FALSE;

	if(len < 13)
		return FALSE; 

	if(sys_CSGxxParaRead(0,0xEFFFFFFD,buf,len) == CSG_PARAM_SUCCESS)
	{
		if((buf[0] <= 2)&&(buf[0]))
			bValid = TRUE;
	}
	if(!bValid)
	{
		buf[0] = 2;
		if(!_sysNetMac("eth0",&buf[1]))
			memset(&buf[1],0,6);
		InvertBuf(6,&buf[1]);
		if(!_sysNetMac("eth1",&buf[7]))
			memset(&buf[7],0,6);
		InvertBuf(6,&buf[7]);
	}
	return TRUE;
}