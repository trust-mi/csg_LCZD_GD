#ifndef _CTRLBASE_H_
#define _CTRLBASE_H_


#define NORTH_TYPE_DUALCHAN	(1)	//双路控
#define NORTH_TYPE_FLEXIBLE	(2)	//柔控
#define NORTH_TYPE_VPP		(3)	//虚拟电厂
#define NORTH_TYPE_NORMAL	(4)	//正常数据采集

typedef struct
{
	uint8	type;		//南向类型
	uint16	mpno;		//双路控测点号、柔控序号
	uint16	index;		//序号
}TNorthInfo;

void make_ctrl_info(TNorthInfo *pInfo,uint8 type,uint16 mpno,uint16 index);
#endif
