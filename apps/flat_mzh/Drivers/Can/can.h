#ifndef _CAN_H_
#define _CAN_H_
#include "__def.h"
#include "hal.h"
#define EV_SERIAL_MASK		(0x1FF)
#define CTRL_CLOSE			0x55AA	//关闭端口
#define CTRL_IDLE			0		//无效控制字

//状态
#define MCS_OFF  0
#define MCS_ON   1

#define MCTS_IDLE			0		//空闲
#define MCTS_DELAY			1		//处于发送前的延时状态
#define MCTS_RTSOPEN		2		//处于打开RTS状态中
#define MCTS_SENDING		3		//发送中
#define MCTS_RTSCLOSE		4		//处于关闭RTS状态中

#define TXDBUFLEN			2048
#define RXDBUFLEN			2048

typedef struct _TCanMsgCtrl{
	//SM_READCOMM
	uint32 dwReadComm;   		//0:不需要
	//SM_WRITECOMM
	uint32 dwWriteComm;			//0:不需要
	//SM_COMMIDLE
	uint32 dwCommIdle;			//0:不需要
	uint32 dwRealCommIdle;		//经过优化/未经优化的空闲时间
	//SM_COMMTXDIDLE
	uint32 dwCommTxdIdle;		//0:不需要
	//SM_WRITECONT
	uint32 dwWriteCont;
}TCanMsgCtrl;

typedef struct _TCanBuf{
    uint8    *pBuf;				//缓冲区
    uint32   dwBufSize; 			//缓冲区大小
    uint32   dwReadPtr;			//读指针
    uint32   dwWritePtr;			//写指针
    uint32   dwOldReadPtr;		//读指针
    uint32   dwOldWritePtr;		//写指针

    uint32   dwIdleCnt;  		//缓冲区空闲计时
	uint32   dwChipIdleCnt; 		//芯片空闲计时，主要用于防止不发送
  	uint32   dwStatus;			//当前工作状态
}TCanBuf;

typedef struct _TCanDrv{
	uint32	dwValid;	
	HPARA	m_hApp;				//管理该端口的任务
	TSerialCfg	Cfg;			//当前配置	
	
	uint32	dwInitFlag;			//0x55aaaa55 --初始化为从模式 0xaa5555aa--初始化为主模式(串口代理使用,只能由puAmr设置)
	//RTS控制属性
	uint32	dwRtsStatus;		//当前RTS状态
	uint32	dwRTSON;			//打开RTS模式
	uint32	dwRTSOFF;			//关闭RTS模式
	uint32	dwRtsOpenTime;		//RTS开启时间
	uint32	dwRtsCloseTime;		//RTS关闭时间

	uint32	dwDelayTime;		//发送前的等待时间（帧间隔）
	uint32	dwBreakTime;		//接收帧尾判断时间
	
	TCanBuf  Rxd;
	TCanBuf  Txd;

  	uint32	dwMasterFlag;		//规约类（主/从）
	uint32	dwAutoResetFlag;
	uint16	wResetTime;
	TCanMsgCtrl MsgCtrl;		//消息控制	

	int		nfd;	
#if(!MOS_MSVC)
	CAN_DEVICE_T *pHalCan;		/* HAL Can句柄 */
#endif	
	BOOL	bResetOK;	
	uint32	dwResetDelay;
}TCanDrv;

#define GetUsedSize(ReadPtr,WritePtr,bufsize) \
     ((bufsize+WritePtr-ReadPtr)%bufsize)
#define GetFreeSize(ReadPtr,WritePtr,bufsize) \
     ((bufsize+ReadPtr-WritePtr-1)%bufsize)

BOOL CanReset(uint16 wPortNo);
#endif

