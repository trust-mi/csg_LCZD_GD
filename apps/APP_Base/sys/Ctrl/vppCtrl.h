#ifndef _VPPCTRL_H_
#define _VPPCTRL_H_

#define VPP_CATEFORY_VPP	(0x48)	//虚拟电厂
#define VPP_DELAY_TIME		(6)		//虚拟电厂延时

#define VPP_CTRL_CTRL		(0x1C)	//柔性负荷设备调控命令
#define VPP_CTRL_SET		(0x1F)	//虚拟电厂交易单元信息设置命令

#define VPP_PARAM_UNIT		(40)	//一次发送数据单元个数

//数据存储相关
#define VPP_HEX_ADDR_LEN	6		/* 转换后地址长度 */
#define VPP_CODE_LEN		32		//编码长度
#define VPP_ASC_ADDR_LEN	(2*VPP_HEX_ADDR_LEN)		//地址长度
#define VPP_LINE_ASC_LEN	(VPP_CODE_LEN + VPP_ASC_ADDR_LEN)	/* 44 */
#define VPP_LINE_LEN		(VPP_HEX_ADDR_LEN+VPP_CODE_LEN)		/* 输出一行长度：6+32 */

//虚拟电厂交易单元绑定信息
#define VPP_PARAM_NAME		"vpp.csv"

enum _vppType	
{
	VPP_TYPE_PWR=1,		//交易单元设置限制功率值
	VPP_TYPE_LOAD,		//交易单元设置基线负荷
	VPP_TYPE_DMCTRL,	//战时需求响应控制指令
	VPP_TYPE_DMCMD,		//需求信息发布指令
	VPP_TYPE_REMCMD,	//交易单元当天执行不到位发布提醒指令
	VPP_TYPE_DATACMD	//交易单元能力认定数据下发指令
};

//虚拟电厂数据状态
typedef	struct
{
	uint8	vppMp[(CSG_MAX_MP_NUM+7)/8];	//虚拟电厂测量点
	uint8	vppCodeFlag;					//交易单元发生变化
	uint32	lastChengTm;					//最近测量点变更时间
	uint16	dealmp;							//处理的测点
	uint8	paramStep;						//参数处理进度
	uint8	frameBuf[2048];
	uint8	dataBuf[1600];
}TVPPBase;


#endif
