#include "__def.h"
#include "usrfunc.h"
#include <stdlib.h>
#include <string.h>
#include "usros.h"
#include "Flat_MZH.h"
#include "misi.h"
#if(!MOS_MSVC)
#include "hal.h"
#include "libsysfs_gpio.h"
#endif
#include "serial.h"
#define TIMER_MSEC		20
#define	TIMER_ID		100
extern BOOL serialMQTTReset(uint32 dwPortOAD,uint8 byPortType_Mode,uint32 dwBaud, uint8 byCharSize,uint32 dwFlags);
extern int serialMQTTRead(uint32 dwPortOAD,uint8 *pBuf,int32 reqReadLen);
extern int serial_QueryPara(uint32 dwPortOAD,uint8 *str);
extern BOOL serial_setSlaveMode(uint32 dwPortOAD);
extern BOOL serial_setPortMode(uint32 dwPortOAD,uint8 mode,ComDCB *pcomDCB);
extern BOOL btMQTTReset(uint16 wPortNo,uint8 byPortType_Mode,uint32 dwBaud, uint8 byCharSize,uint32 dwFlags);
extern void btMQTTClose(uint16 wPortNo);
extern int btMQTTRead(uint16 wPortNo,uint8 *pBuf,int32 reqReadLen);
//extern int bt_QueryPara(uint32 dwPortOAD,uint8 *str);
extern BOOL bt_setSlaveMode(uint8 byMode,OOP_BLUETOOTHMOD_T *pBlueToothMod);
extern BOOL serial_cancelSlaveMode(uint32 dwPortOAD);
extern TSerialDrv *gpSerialDrv[MAX_SERIAL_NUM];

void IODRV_STARTTXD(uint32 wPortNo)
{
uint32 dwLen;
TSerialDrv *pSDrv;
uint8 Buf[TXDBUFLEN];

	pSDrv	= gpSerialDrv[wPortNo];
	dwLen	= Txd_GetChars(wPortNo,Buf,TXDBUFLEN);
	if(pSDrv->Cfg.byType == MT_485)
	{
	#if((!MOS_MSVC) && ECU)
		if(NULL != pSDrv->pHalUart)
		{
         #if(VER_2022 && JZQ_2022)
		 	if(strcmp(pSDrv->Cfg.szDevName,"uart_rs485_2") == 0)
			{
				int nfd = -1,ret=-1;
				unsigned long can_status=0;
				nfd = open("/dev/cansw0", O_RDONLY);
				if(nfd>=0)
				{
					ret = ioctl(nfd, IOCTL_GPIO_GET_STATE, &can_status);
					close(nfd);
					if((ret >= 0)&&can_status)
					{//如果硬件拨到can,则返回
						return;
					}
				}
			}
         #endif
			pSDrv->pHalUart->send(pSDrv->pHalUart,Buf,(int)dwLen);
		}	
	#endif
	}
	else if(pSDrv->nfd >= 0)
		write(pSDrv->nfd,Buf,dwLen);
#if(ECU && VER_2022 && MOS_LINUX)
	if(NULL != pSDrv->pHalLed)
	{
		LED_INDEX_E index[]={EMLED_485IT,EMLED_485IIT};
		LED_ON_OFF_RATIO_E ledRatio={0};
		if(wPortNo < 2)//只有本体2路的灯受控
		{
			pSDrv->LedTDelay[wPortNo]	= 3;
			pSDrv->pHalLed->led_state_set(pSDrv->pHalLed,index[wPortNo],LED_ON,COM_MODE,&ledRatio,0);
		}
	}
#endif
}

void IODRV_STARTRXD(uint32 wPortNo)
{
int nLen=0;
TSerialDrv *pSDrv;
uint8 Buf[RXDBUFLEN];

	pSDrv	= gpSerialDrv[wPortNo];
	if(pSDrv->Cfg.byType==MT_485)
	{
	#if((!MOS_MSVC)&&ECU)
		if(NULL != pSDrv->pHalUart)
		{
			nLen	= pSDrv->pHalUart->recv(pSDrv->pHalUart,Buf,RXDBUFLEN);
			if(nLen < 0)
			{//连接断开
				hal_device_release((struct hal_device*)pSDrv->pHalUart);
				pSDrv->pHalUart	= NULL;
				pSDrv->bResetOK	= FALSE;
			}
		}	
	#endif
	}
	else if(pSDrv->Cfg.byType == MT_UART_MANG)
	{
		int i;
		for(i=0;i<10;i++)
		{
			nLen	= serialMQTTRead(MDW2(0xd001,wPortNo),Buf,RXDBUFLEN);
			if(nLen > 0)
			{//串口代理已经有一层延时,故在MQTT模式下此处可以制造超时(SerialDrv_MsgMonitor会给上层发送读消息)
				pSDrv->Rxd.dwIdleCnt = pSDrv->dwBreakTime+1;
				Rxd_PutChars(wPortNo,Buf,(uint32)nLen);
				nLen	= -1;
#if(ECU && VER_2022 && MOS_LINUX)
				if(NULL != pSDrv->pHalLed)
				{
					LED_INDEX_E index[]={EMLED_485IR,EMLED_485IIR};
					LED_ON_OFF_RATIO_E ledRatio={0};
					if(wPortNo < 2)//只有本体2路的灯受控
					{
						pSDrv->LedRDelay[wPortNo]	= 3;
						pSDrv->pHalLed->led_state_set(pSDrv->pHalLed,index[wPortNo],LED_ON,COM_MODE,&ledRatio,0);
					}
				}
#endif
			}
			else break;
		}
	}
	else if(pSDrv->Cfg.byType == MT_BT)
	{
		nLen	= btMQTTRead((uint16)wPortNo,Buf,RXDBUFLEN);
		if(nLen > 0)
		{//蓝牙代理已经有一层延时,故在MQTT模式下此处可以制造超时(SerialDrv_MsgMonitor会给上层发送读消息)
			pSDrv->Rxd.dwIdleCnt = pSDrv->dwBreakTime+1;
		}
	}
	else if(pSDrv->nfd >= 0)
		nLen	= read(pSDrv->nfd,Buf,RXDBUFLEN);
	if (nLen <= 0)
		return;
#if(ECU && VER_2022 && MOS_LINUX)
	if(NULL != pSDrv->pHalLed)
	{
		LED_INDEX_E index[]={EMLED_485IR,EMLED_485IIR};
		LED_ON_OFF_RATIO_E ledRatio={0};
		if(wPortNo < 2)//只有本体2路的灯受控
		{
			pSDrv->LedRDelay[wPortNo]	= 3;
			pSDrv->pHalLed->led_state_set(pSDrv->pHalLed,index[wPortNo],LED_ON,COM_MODE,&ledRatio,0);
		}
	}
#endif
	Rxd_PutChars(wPortNo,Buf,(uint32)nLen);
}

BOOL _Hal_SerialReset(TSerialDrv *pSDrv)
{
#if((!MOS_MSVC)&&ECU)
int parity='E',stop_bits=1;

	if(NULL == pSDrv->pHalUart)
	{
		pSDrv->pHalUart = (struct hal_device_uart *)hal_device_get(pSDrv->Cfg.szDevName);
		if(NULL == pSDrv->pHalUart)
			return FALSE;
	}
	/* 停止位 */
	if(pSDrv->Cfg.dwFlags&BIT7)
		stop_bits	= 2;
	/* 校验位 */
	switch(pSDrv->Cfg.dwFlags&0x30)
	{
	default:	parity	= HAL_UART_PARITY_NONE;	break;
	case 0x20:	parity	= HAL_UART_PARITY_EVEN;	break;	//偶检验
	case 0x10:	parity	= HAL_UART_PARITY_ODD;  break;	//奇校验
	}
	/* 波特率 */
	pSDrv->pHalUart->set_param(pSDrv->pHalUart, pSDrv->Cfg.dwBaud, pSDrv->Cfg.byCharSize, (uint32)stop_bits, parity);
#endif
	return TRUE;
}

BOOL _SerialReset(TSerialDrv *pSDrv)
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
	case 300	:	speed	= B300;		break;
	case 600	:	speed	= B600;		break;
	default		:
	case 1200	:	speed	= B1200;	break;
	case 2400	:	speed	= B2400;	break;
	case 4800	:	speed	= B4800;	break;
	case 9600	:	speed	= B9600;	break;
	case 19200	:	speed	= B19200;	break;
	case 38400	:	speed	= B38400;	break;
	case 57600	:	speed	= B576000;	break;
	case 115200	:	speed	= B115200;	break;
	case 230400	:	speed	= B230400;	break;
	case 460800	:	speed	= B460800;	break;
	case 10000:		speed	= 10000;	break; 
	case 25000:		speed	= 25000;	break; 
	case 50000:		speed	= 50000;	break; 
	case 125000:	speed	= 125000;	break; 
	case 250000:	speed	= 250000;	break;
	case 500000:	speed	= 500000;	break; 
	case 1000000:	speed	= 1000000;	break; 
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
	return TRUE;
}

void _SerialClose(TSerialDrv *pSDrv)
{
	if(pSDrv->Cfg.byType==MT_485)
	{//HAL层
	#if((!MOS_MSVC)&&ECU)
		if(NULL != pSDrv->pHalUart)
		{
			hal_device_release((struct hal_device*)pSDrv->pHalUart);
			pSDrv->pHalUart	= NULL;
		}
	#endif
	}
	else if(pSDrv->Cfg.byType == MT_BT)
	{
	}
	else if(pSDrv->nfd >= 0)
	{
		close(pSDrv->nfd);
		pSDrv->nfd	= -1;
	}
}

BOOL SerialReset(uint16 wPortNo)
{
TSerialDrv *pSDrv=gpSerialDrv[wPortNo];
char devName[100]={0};
BOOL bMode = TRUE;

	if(pSDrv->Cfg.fGetSerDevName)
	{
		bMode = pSDrv->Cfg.fGetSerDevName(wPortNo,devName);
		if(!bMode)
		{
			if(pSDrv->Cfg.byType==MT_485 || pSDrv->Cfg.byType==MT_PLC)
			{
				_SerialClose(pSDrv);			
			}
			else if(pSDrv->Cfg.byType == MT_UART_MANG)
			{
				
			}
			else if(pSDrv->Cfg.byType==MT_BT)
			{
				//memset(pSDrv->Cfg.szDevName,0,sizeof(pSDrv->Cfg.szDevName));
				//btMQTTClose(wPortNo);
				return TRUE;
			}
			else
			{
				_SerialClose(pSDrv);
				memset(pSDrv->Cfg.szDevName,0,sizeof(pSDrv->Cfg.szDevName));
			}
			return FALSE;
		}
		if( strcmp(devName,pSDrv->Cfg.szDevName) )
		{//驱动配置变化
			_SerialClose(pSDrv);
			memset(pSDrv->Cfg.szDevName,0,sizeof(pSDrv->Cfg.szDevName));
			strcpy(pSDrv->Cfg.szDevName,devName);
		}
		if(pSDrv->Cfg.byType == MT_UART_MANG)
		{
			
		}
	}
	if(pSDrv->Cfg.byType==MT_485 || pSDrv->Cfg.byType==MT_PLC)
	{	
		pSDrv->bResetOK	= _Hal_SerialReset(pSDrv);	
	}
	else if(pSDrv->Cfg.byType == MT_UART_MANG)
	{	
		pSDrv->bResetOK	= serialMQTTReset(0xF2010201+wPortNo,pSDrv->Cfg.byType,pSDrv->Cfg.dwBaud, pSDrv->Cfg.byCharSize,pSDrv->Cfg.dwFlags);
	}
	else if(pSDrv->Cfg.byType==MT_BT)
	{
		pSDrv->bResetOK	= btMQTTReset(wPortNo,pSDrv->Cfg.byMode,pSDrv->Cfg.dwBaud, pSDrv->Cfg.byCharSize,pSDrv->Cfg.dwFlags);
	}
	else
		pSDrv->bResetOK	= _SerialReset(pSDrv);
	//能源控制器、集中器、专变的1、2、3号端口需要控灯
#if(ECU && MOS_LINUX && VER_2022)
	if((NULL == pSDrv->pHalLed)
		&&((pSDrv->Cfg.byType == MT_485)||(pSDrv->Cfg.byType == MT_UART_MANG)))
	{
		if(wPortNo < 2)//只有本体2路的灯受控
		{
			pSDrv->pHalLed = (struct tag_LED_DEVICE *)hal_device_get(HW_DEVICE_ID_LED);
		}
	}
#endif
	return TRUE;
}

void SerialDrv_BufMonitor(uint16 wPortNo)
{
TSerialDrv *pSDrv;
TSerialBuf *pRxd;
TSerialBuf *pTxd;

	pSDrv=gpSerialDrv[wPortNo];
	pRxd=&pSDrv->Rxd;
	pTxd=&pSDrv->Txd;

	IODRV_STARTRXD(wPortNo);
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
		IODRV_STARTTXD(wPortNo);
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
				SerialReset(wPortNo);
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

void SerialDrv_MsgMonitor(uint16 wPortNo)
{
TSerialDrv *pSDrv;
TSerialBuf *pRxd;
TSerialBuf *pTxd;
TSerialMsgCtrl *pMsgCtrl;

	pSDrv=gpSerialDrv[wPortNo];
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
	if(NULL != pSDrv->pHalUart)
	{
	#if(VER_2022 && JZQ_2022)
		if(strcmp(pSDrv->Cfg.szDevName,"uart_rs485_2") == 0)
		{//专变时如果拨到CAN则不往上层Master发送消息
			int nfd = -1,ret=-1;
			unsigned long can_status=0;
			nfd = open("/dev/cansw0", O_RDONLY);
			if(nfd>=0)
			{
				ret = ioctl(nfd, IOCTL_GPIO_GET_STATE, &can_status);
				close(nfd);
				if((ret >= 0)&&can_status)
				{//如果硬件拨到can,则返回
					return;
				}
			}
		}
	#endif
	}	
#endif	*/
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
		if((pTxd->dwIdleCnt>=pMsgCtrl->dwCommIdle)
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

void SerialDrv_LedMonitor(uint16 wPortNo)
{
#if(ECU && VER_2022 && MOS_LINUX)
TSerialDrv *pSDrv;

	pSDrv=gpSerialDrv[wPortNo];
	if(wPortNo >= 2)//只有本体2路的灯受控
		return;
	if(pSDrv->LedRDelay[wPortNo])
	{
		pSDrv->LedRDelay[wPortNo]--;
		if(pSDrv->LedRDelay[wPortNo] == 0)
		{
			if(NULL != pSDrv->pHalLed)
			{
				LED_INDEX_E index[]={EMLED_485IR,EMLED_485IIR};
				LED_ON_OFF_RATIO_E ledRatio={0};
				pSDrv->pHalLed->led_state_set(pSDrv->pHalLed,index[wPortNo],LED_OFF,COM_MODE,&ledRatio,0);
			}
		}
	}
	if(pSDrv->LedTDelay[wPortNo])
	{
		pSDrv->LedTDelay[wPortNo]--;
		if(pSDrv->LedTDelay[wPortNo] == 0)
		{
			if(NULL != pSDrv->pHalLed)
			{
				LED_INDEX_E index[]={EMLED_485IT,EMLED_485IIT};
				LED_ON_OFF_RATIO_E ledRatio={0};
				pSDrv->pHalLed->led_state_set(pSDrv->pHalLed,index[wPortNo],LED_OFF,COM_MODE,&ledRatio,0);
			}
		}
	}
#endif
}

static void _OnTimeOut(uint32 dwTimerID)
{
uint16 wPortNo;

	if(dwTimerID == TIMER_ID)
	{
		for(wPortNo=0;wPortNo<MAX_SERIAL_NUM;wPortNo++)
		{
			if(NULL == gpSerialDrv[wPortNo])
				continue;
			if(DRV_SERIAL_VALID != gpSerialDrv[wPortNo]->dwValid)
				continue;
			SerialDrv_LedMonitor(wPortNo);
			if((!gpSerialDrv[wPortNo]->bResetOK))
			{
				gpSerialDrv[wPortNo]->dwResetDelay++;
				if(gpSerialDrv[wPortNo]->dwResetDelay > 20)
				{
					SerialReset(wPortNo);
					gpSerialDrv[wPortNo]->dwResetDelay 	= 0;
				}
				continue;
			}
			else if(gpSerialDrv[wPortNo]->dwResetDelay <= 20)
				gpSerialDrv[wPortNo]->dwResetDelay++;
			SerialDrv_BufMonitor(wPortNo);
			SerialDrv_MsgMonitor(wPortNo);			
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
//	函 数 名 : MisiDaemon
//	函数功能 : 串口驱动入口
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月5日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void MisiDaemon(void)
{
	StdTaskEntry(Init,0, 0);
}
