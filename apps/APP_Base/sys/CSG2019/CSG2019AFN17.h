#ifndef _CSG2019AFN17_H_
#define _CSG2019AFN17_H_

#if (MOS_MSVC)
#pragma pack(1)
#endif

typedef struct _esamtaskmetcfg{
	uint8 addr[6];		//表地址
	uint8 auth[32];		//身份认证密钥密文
	uint8 task[32];		//任务密钥密文
}PACK esakTaskMetCfg;

typedef	struct _die0010190{
	uint32 taskId;					//任务编号
	uint16 len1;					//任务数据明文长度Ln1
	uint8 *pData1;					//任务数据明文
	uint16 wLen2;					//任务数据密文长度Ln2
	uint8 *pData2;					//任务数据密文
	uint8 byEsamNumData[20];		//离线计数器密文
	uint16 wMeterNumAll;			//本次配置电表总数量
	uint16 wMeterNum;				//本帧配置电表数量
	uint16 wStartMetNo;				//本帧起始电表序号（从 1 开始）
}PACK TCSG_E0010190;

typedef	struct _die0010191{
	uint32 taskId;					//任务编号
	uint16 wMetNumAll;				//批量执行对电表的任务中设备总数量
	uint16 wMetSuccess;				//批量执行对电表的任务中已成功设备数量
	uint16 wMetNum;					//本帧配置电表数量
	uint16 wStartMetNo;				//本帧起始电表序号（从 1 开始）
	uint8 byMeterNo;					//已成功的电表表号*****变长
}PACK TCSG_E0010191;

#if (MOS_MSVC)
#pragma pack()
#endif

void DealAfn17(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn);
void MoveNextAfn17( TCSG_DATA_SHELL_BASE *pShBase, DWORD dwDI );
#endif