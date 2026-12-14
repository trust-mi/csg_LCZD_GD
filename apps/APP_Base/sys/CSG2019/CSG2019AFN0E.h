#ifndef _CSG2019AFN0E_H__
#define _CSG2019AFN0E_H__
#if (MOS_MSVC)
#pragma pack(1)
#endif
typedef struct csgERD1{
	TCSG_DateTimeSmHDMY eTime;
	uint8 byCommType;
	uint8 byDICnt;
	uint8 byContent;
}PACK TCSG_ERD1;
typedef TCSG_DateTimeSmHDMY TCSG_ERD2;
typedef struct csgERD3{
	TCSG_DateTimeSmHDMY stTime;
	TCSG_DateTimeSmHDMY edTime;
	uint32 DD[4];
}PACK TCSG_ERD3;
typedef struct csgERD4{
	TCSG_DateTimeSmHDMY stTime;
	TCSG_DateTimeSmHDMY edTime;
}PACK TCSG_ERD4;
typedef struct csgERD5{
	TCSG_DateTimeSmHDMY stTime;
	TCSG_DateTimeSmHDMY edTime;
	uint32 YC[8];
}PACK TCSG_ERD5;
typedef struct csgERD6{
	TCSG_DateTimeSmHDMY eTime;
	uint8 byCtrlEType;
	uint32 DD[2];
}PACK TCSG_ERD6;
typedef struct csgERD7{
	TCSG_DateTimeSmHDMY eTime;
	uint8 byPw[16];
	uint8 byMAddr;
}PACK TCSG_ERD7;
typedef struct csgERD8{
	TCSG_DateTimeSmHDMY eTime;
	uint32 dwDI;
}PACK TCSG_ERD8;
typedef struct csgERD9{
	TCSG_DateTimeSmHDMY eTime;
	uint32 dwDD[2];
}PACK TCSG_ERD9;

typedef struct csgERD10{
	TCSG_DateTimeSmHDMY stTime;
	TCSG_DateTimeSmHDMY edTime;
	uint32 dwDD[4];
}PACK TCSG_ERD10;

typedef struct csgERD11{
	TCSG_DateTimeSmHDMY stTime;
	TCSG_DateTimeSmHDMY edTime;
	uint8  bySta;
	uint32 dwDD[4];
}PACK TCSG_ERD11;

typedef struct csgERD12{
	TCSG_DateTimeSmHDMY stTime;
	TCSG_DateTimeSmHDMY edTime;
	uint32 dwDD[2];
}PACK TCSG_ERD12;

typedef struct csgERD13{
	TCSG_DateTimeSmHDMY eTime;
}PACK TCSG_ERD13;

typedef struct csgERD14{
	TCSG_DateTimeSmHDMY eTime;
	uint8	type;
}PACK TCSG_ERD14;

typedef struct csgERD15{
	TCSG_DateTimeSmHDMY eTime;
	uint8	slot;
	uint8   before[63];			    //模块更换
	uint8   after[63];			    //模块更换
}PACK TCSG_ERD15;

#ifdef FUNC_NEW_BD
typedef struct csgERD16{
	TCSG_DateTimeSmHDMY eTime;
}PACK TCSG_ERD16;

typedef struct csgERD17{
	TCSG_DateTimeSmHDMY stTime;
	TCSG_DateTimeSmHDMY edTime;
}PACK TCSG_ERD17;
#endif

typedef struct csgERD18{
	TCSG_DateTimeSmHDMY tTime;
	uint8 	mode;
	uint32 	di;
	uint16 	actPwrPct[12];
	uint8 	result;
}PACK TCSG_ERD18;

#define ERD2NUMDeclare(FR,SEC)		typedef TCSG_ERD##SEC TCSG_E20100##FR


ERD2NUMDeclare(01,1);				//编程记录
ERD2NUMDeclare(02,2);
ERD2NUMDeclare(03,2);
ERD2NUMDeclare(04,3);
ERD2NUMDeclare(05,3);
ERD2NUMDeclare(06,3);
ERD2NUMDeclare(07,3);
ERD2NUMDeclare(08,3);
ERD2NUMDeclare(09,3);
ERD2NUMDeclare(0A,4);
ERD2NUMDeclare(0B,3);
ERD2NUMDeclare(0C,3);
ERD2NUMDeclare(0D,3);
ERD2NUMDeclare(0E,6);
ERD2NUMDeclare(0F,3);
ERD2NUMDeclare(10,9);
ERD2NUMDeclare(11,3);
ERD2NUMDeclare(12,3);
ERD2NUMDeclare(13,7);
ERD2NUMDeclare(14,8);
ERD2NUMDeclare(15,3);
ERD2NUMDeclare(16,10);
ERD2NUMDeclare(17,11);
ERD2NUMDeclare(18,12);
ERD2NUMDeclare(19,13);
ERD2NUMDeclare(27,18);
#ifdef FUNC_NEW_BD
ERD2NUMDeclare(1A,16);
ERD2NUMDeclare(1B,17);
#endif
ERD2NUMDeclare(20,14);
ERD2NUMDeclare(21,15);
#if (MOS_MSVC)
#pragma pack()

#endif
void DealAfn0E(TCSG_FULL_FRAME_AFN_BASE	*pAfnBase);
uint32 GetAfn0EDISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MoveNextAfn0EUp( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
#endif
