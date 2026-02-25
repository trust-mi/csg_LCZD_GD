///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMsgServer.c
//	文件功能 : 液晶显示对外服务，消息弹框接口 
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#if(!MOS_MSVC)
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/ioctl.h>
#endif

#define MSG_UNIX_PATH	SOCKET_PATH"csgLCD"
#define MAX_MSG_SIZE	(512)

typedef struct {
	uint8	code1;				//启动字符
	uint8	code2;				//启动字符
	uint8	afn;				//主功能码
	uint8	fn;					//次功能码
	uint8	len1;				//长度
	uint8	len2;				//长度
}TFrame;

static int sfd_srv = -1;
static uint8 gCache[MAX_MSG_SIZE];


static uint32 _get_octet_len(uint8* pBuf, uint32* len)
{
	uint32 lenth = 0;
	uint8 size;
	
	if (pBuf[0] & 0x80) {
		
		size = pBuf[0] & 0x7f;
		if (size == 1) {
			lenth = 2;
			*len = pBuf[1];
		}
		else if (size == 2) {
			lenth = 3;
			*len = MDW(0,0,pBuf[1],pBuf[2]);
		}
	}
	else {
		lenth = 1;
		*len = pBuf[0] & 0x7f;
	}
	return lenth;
}

/*************************************************************
*	函 数 名 : _init_socket
*	函数功能 : 初始化unix服务
*	处理过程 :
*	备    注 : 
*	作    者 : crazy
*	时    间 : 2024年8月16日
*	返 回 值 : BOOL
*	参数说明 : void
*************************************************************/
static BOOL _init_socket(void)
{
#if(!MOS_MSVC)
    struct sockaddr_un servaddr;
    int bReuseAddr = 1, nBio = 1;
	int rxSize = 1024;
	int txSize = MAX_MSG_SIZE;

	if(!FileIsExist(SOCKET_PATH))
		CreatAppDir(SOCKET_PATH);

    sfd_srv = socket(PF_UNIX, SOCK_DGRAM, 0);
    if (sfd_srv < 0)
    {
        Trace("socket creat failed");
        return FALSE;
    }
    unlink(MSG_UNIX_PATH);

	//设置接收缓冲区大小
    setsockopt(sfd_srv, SOL_SOCKET, SO_RCVBUF, &rxSize, sizeof(rxSize));
    //设置发送缓冲区大小
    setsockopt(sfd_srv, SOL_SOCKET, SO_SNDBUF, &txSize, sizeof(txSize));

    setsockopt(sfd_srv, SOL_SOCKET, SO_REUSEADDR, (char *)&bReuseAddr, sizeof(int)); // ss=0:success;-1:fail
    // 非阻塞模式
    ioctl(sfd_srv, FIONBIO, (char *)&nBio);

    bzero(&servaddr, sizeof(servaddr));
    servaddr.sun_family = AF_UNIX;
    strncpy(servaddr.sun_path, MSG_UNIX_PATH, sizeof(servaddr.sun_path) - 1);
    if (bind(sfd_srv, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
    {
        close(sfd_srv);
        unlink(MSG_UNIX_PATH);
        sfd_srv = -1;
        return FALSE;
    }

	memset(gCache,0,MAX_MSG_SIZE);
//    app_Trace("init unix socket success patch %s",MSG_UNIX_PATH);
#endif
    return TRUE;
}

static uint32 _make_Frame(uint8 afn,uint8 fn,uint8 *pBuf,uint32 len)
{
	TFrame *pFrame  = (TFrame *)gCache;
	uint8 *p = (uint8 *)(pFrame+1);
	uint32 total=len+sizeof(TFrame)+1;
	
	if(total > MAX_MSG_SIZE)
		return 0;
	pFrame->code1 = 0xEB;
	pFrame->code2 = 0x90;
	pFrame->afn = afn;
	pFrame->fn = fn;
	pFrame->len1 = LLBYTE(total);
	pFrame->len2 = LHBYTE(total);
	memcpy(p,pBuf,len);
	gCache[total-1] = CheckSum(gCache, total-1);
	return total;
}

/*************************************************************
*	函 数 名 : lcd_send
*	函数功能 : unix 消息发送
*	处理过程 :
*	备    注 : 
*	作    者 : crazy
*	时    间 : 2024年8月16日
*	返 回 值 : void
*	参数说明 : THead *pHead,HPARA hData,uint32 len
*************************************************************/
void lcd_send(HPARA hAddr,uint8 afn,uint8 fn,uint8 *pBuf,uint32 len)
{
#if(!MOS_MSVC)
	uint32 total;
	
    if(sfd_srv > 0)
	{
		total = _make_Frame(afn,fn,pBuf,len);
		if(total)
		{
			socklen_t addrlen = sizeof(struct sockaddr_un);

//			frame_Trace("lcd tx",gCache,total);
			sendto(sfd_srv, gCache, total, 0, (struct sockaddr *)hAddr, addrlen);
		}
	}
#endif
}

/*************************************************************
*	函 数 名 : _lcd_read
*	函数功能 : unix消息获取
*	处理过程 :
*	备    注 : 
*	作    者 : crazy
*	时    间 : 2024年8月16日
*	返 回 值 : void
*	参数说明 : void
*************************************************************/
static uint32 _lcd_read(HPARA hAddr)
{
#if(!MOS_MSVC)
    struct sockaddr_un clientaddr;
    socklen_t addrlen;
    int rxlen;

	if(sfd_srv<0)
		_init_socket();
	if(sfd_srv<0)
		return 0;
    memset(&clientaddr, 0, sizeof(clientaddr));
    addrlen = sizeof(clientaddr);
    rxlen = recvfrom(sfd_srv, gCache, MAX_MSG_SIZE, 0, (struct sockaddr *)&clientaddr, &addrlen);
    if (rxlen > 0)
	{
 //       frame_Trace("lcd rx",gCache,rxlen);
		memcpy(hAddr,&clientaddr,sizeof(clientaddr));
	}
	else
		rxlen = 0;
	return rxlen;
#endif
}

//检查数据格式
static int _check_frame(uint8 *pBuf, uint32 len)
{
	TFrame *pFm = NULL;
	uint32 startLen,frameLen;
	uint8 crcSum;
	
	if (len < 7)
		return -1;
	startLen = SearchHead2(pBuf, len, 0, 0xEB, 1, 0x90);
	if ((startLen+1) >= len)
		return -1;
	pFm = (TFrame *)&pBuf[startLen];
	frameLen = MW(pFm->len2,pFm->len1);
	if ((frameLen > MAX_MSG_SIZE)||(frameLen == 0))
		return -1;
	if (frameLen > len)
		return -1;
	crcSum = CheckSum((HPARA)&pBuf[startLen], (uint32)(frameLen-1));
	if (crcSum != pBuf[frameLen-1+startLen])
		return -1;
	return (int)startLen;
}

static void _lcd_ack_result(HPARA hAddr,char res)
{
	lcd_send(hAddr,0,0,(uint8 *)&res,1);
}

static void _lcd_set_msg(HPARA hAddr,uint8 fn,uint8 *pBuf)
{
	uint32 len,index=0;
	uint8 type;
	
	if(fn != 0x01)
		return;
	type = pBuf[index];
	index++;
	index+=_get_octet_len(&pBuf[index],&len);
	msgWrite(type,0,(char*)&pBuf[index],len);
	_lcd_ack_result(hAddr,1);
}

static void _lcd_deal(HPARA hAddr,uint32 starLen)
{
	TFrame *pFm = NULL;
	uint8 *pBuf=NULL;
	
	pFm = (TFrame *)&gCache[starLen];
	pBuf = (uint8 *)(pFm+1);
	switch(pFm->afn)
	{
	case 0x04:	_lcd_set_msg(hAddr,pFm->fn,pBuf);	return;
	default:	_lcd_ack_result(hAddr,0);			return;
	}
}

static void _lcd_getData(void)
{
#if(!MOS_MSVC)
	struct sockaddr_un cAddr;
	uint32 rxLen;
	int starLen=0;

	rxLen = _lcd_read((HPARA)&cAddr);
	if(rxLen == 0)
		return ;
	starLen = _check_frame(gCache,rxLen);
	if(starLen < 0)
		return ;
	_lcd_deal((HPARA)&cAddr,starLen);
#endif
}

/*************************************************************
*	函 数 名 : _OnTimeOut
*	函数功能 : 定时器
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : uint32 dwTimerID
*************************************************************/
void lcd_damo(void)
{
	if(sfd_srv < 0)
	{
		_init_socket();
	}
	else
	{
		_lcd_getData();
	}
}
