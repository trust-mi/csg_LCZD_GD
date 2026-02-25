#ifndef _CSG2019AFN06_H_
#define _CSG2019AFN06_H_
#if (MOS_MSVC)
#pragma pack(1)
#endif

typedef	struct _die0010181{
	//uint8	TESAM_Info[74];			//esam信息共计74字节
	uint8   esamSn[8];
	uint8   esamVer[4];
	uint8   keyVer[16];
	uint8   certVer[2];
	uint8   reportCounter[4];
	uint8   remain[4];
	uint8   offlineCounter[4];
	uint8   terSn[16];
	uint8   masSn[16];
}PACK TCSG_E0010181;

typedef struct _die0010281{
	uint16	wLen;
	uint8	byInfo;					//证书开始字节
}PACK TCSG_E0010281;

typedef TCSG_E0010281 TCSG_E0010381;

typedef struct _die0010182{//上行用
	uint8 byMData[48];
	uint8 bySData[64];
}PACK TCSG_E0010182;

typedef struct _die0010183{//对称密钥更新
	uint16 wLen;
	uint8 byKey;
}PACK TCSG_E0010183;

typedef TCSG_E0010183 TCSG_E0010184;//终端证书及私钥更新
typedef TCSG_E0010183 TCSG_E0010185;//主站证书及私钥更新

typedef struct _die0010186{//置离线计数器
	uint8 byData[20];
}PACK TCSG_E0010186;

typedef struct _die0010187{//转加密授权
	uint8 byData[28];
}PACK TCSG_E0010187;

typedef struct _die0010188{//电量初始化
	uint8 byData[9];
}PACK TCSG_E0010188;

typedef struct _die0010189{//开户充值
	uint8 byData[19];
}PACK TCSG_E0010189;

typedef TCSG_E0010189 TCSG_E001018A;//退费

typedef struct _die001018b{//参数信息更新
	uint16 wLen;
	uint8 byData;
}PACK TCSG_E001018B;

typedef struct _die001018c{
	uint8 byData[8];
}PACK TCSG_E001018C;

typedef struct _die001018d{
	uint8 byData[32];
}PACK TCSG_E001018D;

#if (MOS_MSVC)
#pragma pack()
#endif

void DealAfn06(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn);
void MoveNextAfn06( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
#endif