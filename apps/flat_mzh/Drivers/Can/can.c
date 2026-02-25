#include "__def.h"
#include "usrfunc.h"
#include <stdlib.h>
#include <string.h>
#include "usros.h"
#include "Flat_MZH.h"
#include "../Serial/misi.h"
#include "canMisi.h"
#if(!MOS_MSVC)
#include "hal.h"
#include "libsysfs_gpio.h"
#endif
#include "can.h"
#define TIMER_MSEC		20
#define	TIMER_ID		100
extern uint32 canTxd_GetChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen);
extern uint32 canRxd_PutChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen);
extern BOOL serialMQTTReset(uint32 dwPortOAD,uint8 byPortType_Mode,uint32 dwBaud, uint8 byCharSize,uint32 dwFlags);
extern int serialMQTTRead(uint32 dwPortOAD,uint8 *pBuf,int32 reqReadLen);
extern int serial_QueryPara(uint32 dwPortOAD,uint8 *str);
extern BOOL serial_setSlaveMode(uint32 dwPortOAD);
extern BOOL serial_setPortMode(uint32 dwPortOAD,uint8 mode,ComDCB *pcomDCB);
extern BOOL serial_cancelSlaveMode(uint32 dwPortOAD);
extern TCanDrv *gpCanDrv[MAX_CAN_NUM+MAX_BUS_NUM+1];

static void _IODRV_STARTTXD(uint32 wPortNo)
{
uint32 dwLen;
TCanDrv *pSDrv;
uint8 Buf[TXDBUFLEN];

	pSDrv	= gpCanDrv[wPortNo];
	dwLen	= canTxd_GetChars(wPortNo,Buf,TXDBUFLEN);
	if(pSDrv->Cfg.byType && (pSDrv->Cfg.byType != MT_UART_MANG))//走HAL层
	{
	#if((!MOS_MSVC) && ECU)
		if(NULL != pSDrv->pHalCan)
		{
		#if(VER_2022 && JZQ_2022)
		 	if(strcmp(pSDrv->Cfg.szDevName,"can0") == 0)
			{
				int nfd = -1,ret=-1;
				unsigned long can_status=0;
				nfd = open("/dev/cansw0", O_RDONLY);
				if(nfd>=0)
				{
					ret = ioctl(nfd, IOCTL_GPIO_GET_STATE, &can_status);
					close(nfd);
					if((ret >= 0)&&(can_status == 0))
					{//如果硬件拨到485,则返回
						return;
					}
				}
			}
         #endif
			pSDrv->pHalCan->can_data_send(pSDrv->pHalCan,Buf,(int)dwLen);
		}
	#endif
	}
	else if(pSDrv->nfd >= 0)
		write(pSDrv->nfd,Buf,dwLen);
}

static void _IODRV_STARTRXD(uint32 wPortNo)
{
int nLen=0;
TCanDrv *pSDrv;
uint8 Buf[RXDBUFLEN];

	pSDrv	= gpCanDrv[wPortNo];
#if(VER_2022)
	if(pSDrv->Cfg.byType == MT_UART_MANG)
	{
		uint32 dwPortOAD = 0,i;
		if(wPortNo<MAX_CAN_NUM)
			dwPortOAD = 0xF2210201+wPortNo;
		else
			dwPortOAD = 0xF2200201+wPortNo-MAX_CAN_NUM;
		for(i=0;i<10;i++)
		{
			nLen	= serialMQTTRead(dwPortOAD,Buf,RXDBUFLEN);
			if(nLen > 0)
			{//串口代理已经有一层延时,故在MQTT模式下此处可以制造超时(SerialDrv_MsgMonitor会给上层发送读消息)
				pSDrv->Rxd.dwIdleCnt = pSDrv->dwBreakTime+1;
				canRxd_PutChars(wPortNo,Buf,(uint32)nLen);
				nLen	= -1;
			}
			else	break;
		}
	}else 
#endif
	if(pSDrv->Cfg.byType)
	{
	#if((!MOS_MSVC)&&ECU)
		if(NULL != pSDrv->pHalCan)
		{
			nLen	= pSDrv->pHalCan->can_data_recv(pSDrv->pHalCan,Buf,RXDBUFLEN);			
			if(nLen < 0)
			{//连接断开
				hal_device_release((struct tag_HW_DEVICE*)pSDrv->pHalCan);
				pSDrv->pHalCan	= NULL;
				pSDrv->bResetOK	= FALSE;
			}
		}
	#endif
	}
	else if(pSDrv->nfd >= 0)
		nLen	= read(pSDrv->nfd,Buf,RXDBUFLEN);
	if (nLen <= 0)
		return;
	canRxd_PutChars(wPortNo,Buf,(uint32)nLen);
}

static BOOL _Hal_CanReset(TCanDrv *pSDrv)
{
#if((!MOS_MSVC)&&ECU)

	if(NULL == pSDrv->pHalCan)
	{
		pSDrv->pHalCan = (CAN_DEVICE_T *)hal_device_get(pSDrv->Cfg.szDevName);
		if(NULL == pSDrv->pHalCan)
			return FALSE;
	}
	/* 波特率 */
	pSDrv->pHalCan->can_param_set(pSDrv->pHalCan, pSDrv->Cfg.dwBaud);
#endif
	return TRUE;
}

static BOOL _CanReset(TCanDrv *pSDrv)
{
	if(pSDrv->Cfg.byType != MT_UART_MANG)
	{
		struct termios new_cfg,old_cfg;
		int speed,data_bits=8,parity='E',stop_bits=1;

		if(pSDrv->nfd < 0)
			pSDrv->nfd		= open(pSDrv->Cfg.szDevName,O_RDWR|O_NOCTTY|O_NDELAY);
		if(pSDrv->nfd < 0)
		{
			return FALSE;
		}
		fcntl(pSDrv->nfd, F_SETFL, FNDELAY);
		if(tcgetattr(pSDrv->nfd,&old_cfg) != 0)
		{
			return FALSE;
		}
		new_cfg	= old_cfg;
		cfmakeraw(&new_cfg);
		new_cfg.c_cflag	&= ~CSIZE;
		data_bits	= pSDrv->Cfg.byCharSize;
		switch(pSDrv->Cfg.dwFlags&0x30)
		{
		default:	parity	= 'N';	break;
		case 0x20:	parity	= 'E';	break;	//偶检验
		case 0x10:	parity	= 'O';  break;	//奇校验
		}
		if(pSDrv->Cfg.dwFlags&BIT7)
			stop_bits	= 2;
		switch(pSDrv->Cfg.dwBaud)
		{
		default		:
		case 115200	:	speed	= B115200;	break;
		case 230400	:	speed	= B230400;	break;
		case 460800	:	speed	= B460800;	break;
		case 10000:		speed = 10000;		break; 
		case 25000:		speed = 25000;		break; 
		case 50000:		speed = 50000;		break; 
		case 125000:		speed = 125000;		break; 
		case 250000:		speed = 250000;		break;
		case 500000:		speed = 500000;		break; 
		case 1000000:		speed = 1000000;		break; 
		}
		cfsetispeed(&new_cfg,(speed_t)speed);
		cfsetospeed(&new_cfg,(speed_t)speed);
		if(data_bits == 7)
			new_cfg.c_cflag		|= CS7;
		else
			new_cfg.c_cflag		|= CS8;
		switch(parity)
		{
		default:
		case 'E':
			new_cfg.c_cflag		|= PARENB;
			new_cfg.c_cflag		&= ~PARODD;
			new_cfg.c_iflag		|= INPCK;
			break;
		case 'O':
			new_cfg.c_cflag		|= (PARENB | PARODD);
			new_cfg.c_iflag		|= INPCK;
			break;
		case 'N':
			new_cfg.c_cflag		&= ~PARENB;
			new_cfg.c_cflag		&= ~PARODD;
			break;
		}
		if(stop_bits == 2)
			new_cfg.c_cflag		|= CSTOPB;
		else
			new_cfg.c_cflag		&= ~CSTOPB;
		new_cfg.c_cc[VTIME]		= 0;
		new_cfg.c_cc[VMIN]		= 0;
		tcflush(pSDrv->nfd, TCIOFLUSH);
		tcsetattr(pSDrv->nfd, TCSANOW, &new_cfg);
		pSDrv->Rxd.dwIdleCnt	= 0;	//缓冲区空闲计时
		pSDrv->Rxd.dwChipIdleCnt= 0; 	//芯片空闲计时，主要用于防止不发送
		pSDrv->Txd.dwIdleCnt	= 0;	//缓冲区空闲计时
		pSDrv->Txd.dwChipIdleCnt= 0; 	//芯片空闲计时，主要用于防止不发送
	}
	return TRUE;
}

static void _CanClose(TCanDrv *pSDrv)
{
	if(pSDrv->Cfg.byType != MT_UART_MANG)
	{
		if(pSDrv->nfd >= 0)
		{
			close(pSDrv->nfd);
			pSDrv->nfd	= -1;
		}	
	}
}

BOOL CanReset(uint16 wPortNo)
{
TCanDrv *pSDrv=gpCanDrv[wPortNo];
char devName[100]={0};
BOOL bMode = TRUE;
#if(VER_2022)
ComDCB comDCB;
int mode;
#endif
uint32 dwPortOAD =  0;

	if(wPortNo<MAX_CAN_NUM)
		dwPortOAD = 0xF2210201+wPortNo;
	else
		dwPortOAD = 0xF2200201+wPortNo-MAX_CAN_NUM;
	if(pSDrv->Cfg.fGetSerDevName)
	{
		bMode = pSDrv->Cfg.fGetSerDevName(wPortNo,devName);
		if(!bMode)
		{//无设备
			if(pSDrv->Cfg.byType==0)
			{
				_CanClose(pSDrv);			
			}
			else
			{
			#if(VER_2022)
				if((pSDrv->Cfg.byMode == MODE_SLAVE)&&(pSDrv->Cfg.byType == MT_UART_MANG))
				{//是puAmr APP(只有才会配置pSDrv->Cfg.byMode == MODE_SLAVE)
					if(pSDrv->dwInitFlag != 0xaa5555aa)
					{
						mode=serial_QueryPara(dwPortOAD,NULL);
						if(mode != MODE_MASTER)//
						{
							comDCB.baud		= 6;
							comDCB.databits	= 8;
							comDCB.stopbits	= 1;
							comDCB.parity	= 2;
							if(mode == MODE_SLAVE)
								serial_cancelSlaveMode(dwPortOAD);//取消注册从模式					
							serial_setPortMode(dwPortOAD,MODE_MASTER,&comDCB);
							pSDrv->dwInitFlag = 0xaa5555aa;							
						}											
					}					
				}
			#endif
				_CanClose(pSDrv);
				memset(pSDrv->Cfg.szDevName,0,sizeof(pSDrv->Cfg.szDevName));
			}
			return FALSE;
		}
		//有can设备
		if( strcmp(devName,pSDrv->Cfg.szDevName) )
		{//驱动配置变化
			_CanClose(pSDrv);
			memset(pSDrv->Cfg.szDevName,0,sizeof(pSDrv->Cfg.szDevName));
			strcpy(pSDrv->Cfg.szDevName,devName);		
		}
	#if(VER_2022)
		if(pSDrv->Cfg.byType == MT_UART_MANG)
		{
			if( bMode ) //从
			{//查询串口代理模式
				if((pSDrv->dwInitFlag == 0xaa5555aa)
					||(pSDrv->Cfg.byMode == MODE_SLAVE))
				{
					mode=serial_QueryPara(dwPortOAD,NULL);
					if(mode >= 0)
						pSDrv->dwInitFlag	= 0;
				}					
				switch(pSDrv->Cfg.dwBaud)
				{
				case 300: comDCB.baud		= 0;	break;
				case 600: comDCB.baud		= 1;	break;
				case 1200: comDCB.baud	= 2;	break;
				case 2400: comDCB.baud	= 3;	break;
				case 4800: comDCB.baud	= 4;	break;
				case 7200: comDCB.baud	= 5;	break;
				case 9600: comDCB.baud	= 6;	break;
				case 19200: comDCB.baud	= 7;	break;
				case 38400: comDCB.baud	= 8;	break;
				case 57600: comDCB.baud	= 9;	break;
				case 115200: comDCB.baud	= 10;	break;
				case 230400: comDCB.baud	= 11;	break;
				case 460800: comDCB.baud	= 12;	break;
				case 10000: comDCB.baud	= 13;	break;
				case 25000: comDCB.baud	= 14;	break;
				case 50000: comDCB.baud	= 15;	break;
				case 125000: comDCB.baud	= 16;	break;
				case 250000: comDCB.baud	= 17;	break;
				case 500000: comDCB.baud	= 18;	break;
				case 1000000: comDCB.baud	= 19;	break;
				}
				comDCB.databits	= pSDrv->Cfg.byCharSize;
				comDCB.stopbits	= 1;
				if((pSDrv->Cfg.dwFlags&0x30) == 0x20)
					comDCB.parity	= 2;
				else if((pSDrv->Cfg.dwFlags&0x30) == 0x10)
					comDCB.parity	= 1;
				else
					comDCB.parity	= 0;
				if(pSDrv->Cfg.byMode == MODE_SLAVE)
				{						
					serial_setPortMode(dwPortOAD,MODE_SLAVE,&comDCB);
					//.if(mode != MODE_SLAVE)
					{
						pSDrv->dwInitFlag = 0x55aaaa55;//从模式指示	
						pSDrv->Cfg.wUART_MANGCommIdle	= 500;
						if (!serial_setSlaveMode(dwPortOAD) )//注册从模式
						{
							serial_cancelSlaveMode(dwPortOAD);//取消注册从模式
							Trace("regist[%d] slave error !!!!!!!! \n",wPortNo);
							memset(pSDrv->Cfg.szDevName,0,sizeof(pSDrv->Cfg.szDevName));
							return FALSE;
						}
						Trace("regist slave oK \n");
					}					
				}				
			}			
		}
	#endif
	}
#if(VER_2022)
    if(pSDrv->Cfg.byType == MT_UART_MANG)
	{
		pSDrv->bResetOK	= serialMQTTReset(dwPortOAD,pSDrv->Cfg.byType,pSDrv->Cfg.dwBaud, pSDrv->Cfg.byCharSize,pSDrv->Cfg.dwFlags);
	}else 
#endif
	if(pSDrv->Cfg.byType)
	{
		pSDrv->bResetOK	= _Hal_CanReset(pSDrv);
	}
	else
		pSDrv->bResetOK	= _CanReset(pSDrv);	
	return TRUE;
}

void CanDrv_BufMonitor(uint16 wPortNo)
{
TCanDrv *pSDrv;
TCanBuf *pRxd;
TCanBuf *pTxd;

	pSDrv=gpCanDrv[wPortNo];
	pRxd=&pSDrv->Rxd;
	pTxd=&pSDrv->Txd;

	_IODRV_STARTRXD(wPortNo);
	//接收缓冲区管理
	if(pRxd->dwOldWritePtr != pRxd->dwWritePtr)//有接收
	{
		pRxd->dwOldWritePtr = pRxd->dwWritePtr;
		if(pSDrv->Cfg.byType != MT_UART_MANG)
			pRxd->dwIdleCnt		= 0;  //清接收空闲记数
		pSDrv->dwAutoResetFlag = 1;
		pSDrv->MsgCtrl.dwRealCommIdle = 20;//优化后的CommIdle数值
	}
	else
	{
		pRxd->dwIdleCnt		+= TIMER_MSEC;//接收空闲记数+10
	}
	//发送缓冲区管理
	pTxd->dwIdleCnt += TIMER_MSEC;//发送空闲记数+10
	if(pTxd->dwStatus == MCTS_IDLE)//0 发送缓缓冲区处于空闲状态
	{
		if(pTxd->dwReadPtr==pTxd->dwWritePtr)//发送缓缓冲区空
			return;
		//有新数据等待发送
		pTxd->dwStatus	= MCTS_DELAY;//进入发送前的延时状态
		pTxd->dwIdleCnt	= 0;
	}
	if(pTxd->dwStatus==MCTS_DELAY)//1 处于发送前的延时状态
	{
		if(pTxd->dwIdleCnt < pSDrv->dwDelayTime)//延时时间未到
			return;
		pTxd->dwStatus=MCTS_RTSOPEN;//进入RTS打开延时状态
		pTxd->dwIdleCnt=0;
	}
	if(pTxd->dwStatus==MCTS_RTSOPEN) //2 处于打开RTS状态中
	{
		if(pTxd->dwIdleCnt<pSDrv->dwRtsOpenTime)//保持时间未到
			return;
		pTxd->dwOldReadPtr = pTxd->dwReadPtr;
		pTxd->dwStatus = MCTS_SENDING;//进入发送状态
		pTxd->dwIdleCnt = 0;
		_IODRV_STARTTXD(wPortNo);
	}
	if(pTxd->dwStatus==MCTS_SENDING) //3  处于发送中
	{
		if(pTxd->dwReadPtr == pTxd->dwWritePtr)//发送完
		{
			pTxd->dwStatus=MCTS_RTSCLOSE;	//进入关闭RTS状态
			pTxd->dwIdleCnt=0;
		}
		else
		{
			if(pTxd->dwOldReadPtr != pTxd->dwReadPtr)
			{//发送正常
				pTxd->dwOldReadPtr=pTxd->dwReadPtr;
				pTxd->dwChipIdleCnt=0;
				pSDrv->dwAutoResetFlag=1;
				return;
			}
			pTxd->dwChipIdleCnt	+= TIMER_MSEC;
			//发送可能不正常
			if(pTxd->dwChipIdleCnt > pSDrv->wResetTime)
			{//发送不正常
				CanReset(wPortNo);
				pTxd->dwChipIdleCnt = 0;
				pTxd->dwStatus = MCTS_IDLE;
				return;
			}
		}
	}
	if(pTxd->dwStatus == MCTS_RTSCLOSE) //3  处于关闭RTS状态中
	{
		if(pTxd->dwIdleCnt < pSDrv->dwRtsCloseTime)//保持时间未到
			return;
		pTxd->dwStatus=MCTS_IDLE;
		pTxd->dwIdleCnt=0;
		return;
	}
}

void CanDrv_MsgMonitor(uint16 wPortNo)
{
TCanDrv *pSDrv;
TCanBuf *pRxd;
TCanBuf *pTxd;
TCanMsgCtrl *pMsgCtrl;

	pSDrv=gpCanDrv[wPortNo];
	pMsgCtrl = &pSDrv->MsgCtrl;
	pTxd = &pSDrv->Txd;
	pRxd = &pSDrv->Rxd;
	if(pMsgCtrl->dwReadComm) //需要MEV_READCOMM消息
	{//判字符数是否够
		if(GetUsedSize(pRxd->dwReadPtr,pRxd->dwWritePtr,pRxd->dwBufSize)>=pMsgCtrl->dwReadComm)
		{
			os_eventPost(pSDrv->m_hApp,MEV_READCOMM);
			return;
		}
		//判是否超时
		if(pRxd->dwIdleCnt >= pSDrv->dwBreakTime)//60？？？
		{
			if(pRxd->dwReadPtr != pRxd->dwWritePtr)
			{//帧结束
				if(pSDrv->Cfg.byType != MT_UART_MANG)//串口代理读完数据后立即发通道空闲
					pRxd->dwIdleCnt = 0;
				os_eventPost(pSDrv->m_hApp,MEV_READCOMM);
				return;
			}
		}
	}

	if(pMsgCtrl->dwWriteCont) //需要MEV_WRITECONT消息
	{
		if(GetFreeSize(pTxd->dwReadPtr,pTxd->dwWritePtr,pTxd->dwBufSize)>pMsgCtrl->dwWriteCont)
		{
			pMsgCtrl->dwWriteCont=0;
			os_eventPost(pSDrv->m_hApp,MEV_WRITECONT);
			//printf("Serial MEV_WRITECONT \r\n");
			return;
		}
	}

	if(pMsgCtrl->dwWriteComm) //需要MEV_WRITECOMM消息
	{
		if(GetUsedSize(pTxd->dwReadPtr,pTxd->dwWritePtr,pTxd->dwBufSize)<pMsgCtrl->dwWriteComm)
		{
			os_eventPost(pSDrv->m_hApp,MEV_WRITECOMM);
			return;
		}
	}

	if(pTxd->dwStatus != MCTS_IDLE)//当前发送未空闲
		return;

/*#if((!MOS_MSVC) && ECU)
	if(NULL != pSDrv->pHalCan)
	{
	#if(VER_2022 && JZQ_2022)
		if(strcmp(pSDrv->Cfg.szDevName,"can0") == 0)
		{//专变时如果拨到485则不往上层Master发送消息
			int nfd = -1,ret=-1;
			unsigned long can_status=0;
			nfd = open("/dev/cansw0", O_RDONLY);
			if(nfd >= 0)
			{
				ret = ioctl(nfd, IOCTL_GPIO_GET_STATE, &can_status);
				close(nfd);
				if((ret >= 0)&&(can_status == 0))
				{//如果硬件拨到485,则返回
					return;
				}
			}
		}
	#endif	
	}
#endif*/
	if(pMsgCtrl->dwCommTxdIdle) //需要MEV_COMMTXDIDLE消息
	{
		if(pTxd->dwIdleCnt >= pMsgCtrl->dwCommTxdIdle)
		{
			pTxd->dwIdleCnt = 0;
			os_eventPost(pSDrv->m_hApp,MEV_COMMTXDIDLE);
			return;
		}
	}
	if(pMsgCtrl->dwCommIdle) //需要MEV_COMMIDLE消息
	{
		if(pTxd->dwIdleCnt>=pMsgCtrl->dwCommIdle
			&& (pRxd->dwIdleCnt>=pMsgCtrl->dwCommIdle)
			&& (pRxd->dwReadPtr == pRxd->dwWritePtr))
		{
			pTxd->dwIdleCnt = 0;
			pRxd->dwIdleCnt = 0;
			os_eventPost(pSDrv->m_hApp,MEV_COMMIDLE);
			return;
		}
	}
}

static void _OnTimeOut(uint32 dwTimerID)
{
uint16 wPortNo;

	if(dwTimerID == TIMER_ID)
	{
		for(wPortNo=0;wPortNo<MAX_CAN_NUM+MAX_BUS_NUM;wPortNo++)
		{
			if(NULL == gpCanDrv[wPortNo])
				continue;
			if((!gpCanDrv[wPortNo]->bResetOK))
			{
				gpCanDrv[wPortNo]->dwResetDelay++;
				if(gpCanDrv[wPortNo]->dwResetDelay > 20)
				{
					CanReset(wPortNo);
					gpCanDrv[wPortNo]->dwResetDelay 	= 0;
				}
				continue;
			}
			else if(gpCanDrv[wPortNo]->dwResetDelay <= 20)
				gpCanDrv[wPortNo]->dwResetDelay++;
			CanDrv_BufMonitor(wPortNo);
			CanDrv_MsgMonitor(wPortNo);
		}
	}
}

static BOOL Init(HPARA hArg)
{
	os_SetTimer(TIMER_ID, TIMER_MSEC);
	os_OnCommand(MCMD_ONTIMEOUT, _OnTimeOut);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : canMisiDaemon
//	函数功能 : CAN驱动入口
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月5日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void canMisiDaemon(void)
{
	StdTaskEntry(Init,0, 0);
}
