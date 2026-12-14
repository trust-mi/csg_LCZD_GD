///////////////////////////////////////////////////////////////
//	文件功能 :定义南网规约条文组成结构
///////////////////////////////////////////////////////////////
#ifndef _CSG2019DSDef_H
#define _CSG2019DSDef_H
//普通DI指针声明宏
#define DIpDeclare(x)		TCSG_##x	*pDI##x	
//事件数据指针声明宏
#define EventpDeclare(x)	\
  TCSG_ERD##x *pEventERD##x	
//告警数据指针声明宏
#define AlmpDeclare(x)		\
  TCSG_ARD##x *pAlmARD##x
typedef union _pDI{
	//06
	TCSG_E0010181 *pDIE0010181;
	TCSG_E0010281 *pDIE0010281;
	TCSG_E0010381 *pDIE0010381;
	TCSG_E0010182 *pDIE0010182;
	TCSG_E0010183 *pDIE0010183;
	TCSG_E0010186 *pDIE0010186;
	TCSG_E0010187 *pDIE0010187;
	TCSG_E0010188 *pDIE0010188;
	TCSG_E0010189 *pDIE0010189;
	TCSG_E001018A *pDIE001018A;
	TCSG_E001018B *pDIE001018B;
	TCSG_E001018C *pDIE001018C;
	TCSG_E001018D *pDIE001018D;
//04 0A
	TCSG_E0000100 *pDIE0000100;
	TCSG_E0000101 *pDIE0000101;
	TCSG_E0000102 *pDIE0000102;
	TCSG_E0000103 *pDIE0000103;
	TCSG_E0000104 *pDIE0000104;
	TCSG_E0000105 *pDIE0000105;
	TCSG_E0000106 *pDIE0000106;

	DIpDeclare(E0000111);
	DIpDeclare(E0000112);
	DIpDeclare(E0000113);

	TCSG_E0000120 *pDIE0000120;
	TCSG_E0000121 *pDIE0000121;
	TCSG_E0000122 *pDIE0000122;
	TCSG_E0000123 *pDIE0000123;
	TCSG_E0000124 *pDIE0000124;
	TCSG_E0000125 *pDIE0000125;
	TCSG_E0000126 *pDIE0000126;
	TCSG_E0000127 *pDIE0000127;
	DIpDeclare(E0000130);
	DIpDeclare(E0000131);
	DIpDeclare(E0000132);
	DIpDeclare(E0000133);
	DIpDeclare(E0000134);
	DIpDeclare(E0000200);
	DIpDeclare(E0000B01);
	DIpDeclare(E0000B03);
	DIpDeclare(E0000B04);
	DIpDeclare(E0000B05);
	DIpDeclare(E0000B06);
	DIpDeclare(E0000B08);
	DIpDeclare(E0000B09);
	DIpDeclare(E0000B10);
	DIpDeclare(E0000B11);
	DIpDeclare(E0000B12);
	DIpDeclare(E0000B13);
	
	TCSG_CommTaskPara *pCommTaskPara;
	TCSG_RelayTaskPara *pRelayTaskPara;
	TCSG_MPTaskPara	*pMpTaskPara;
	DIpDeclare(E0000500);
	DIpDeclare(E0000600);
	DIpDeclare(E0000700);
	DIpDeclare(E0000800);
	DIpDeclare(E0000501);
	DIpDeclare(E0000601);
	DIpDeclare(E0000701);
	DIpDeclare(E0000801);
	DIpDeclare(E00005FE);
	DIpDeclare(E00006FE);
	DIpDeclare(E00007FE);
	DIpDeclare(E00008FE);
	DIpDeclare(E0000900);
	DIpDeclare(E0000A01);
	DIpDeclare(E0000A20);
	DIpDeclare(E0000A21);
	DIpDeclare(E0000A22);
	DIpDeclare(E0000A23);
	DIpDeclare(E0000A24);
	DIpDeclare(E0000A25);
	DIpDeclare(E0000A26);
	DIpDeclare(E0001200);
	DIpDeclare(E0001201);
	DIpDeclare(E0001202);
	DIpDeclare(E0001203);
	DIpDeclare(E0001205);
	DIpDeclare(E0001206);
	DIpDeclare(E0001207);
	DIpDeclare(E0001210);
	DIpDeclare(E000120A);
	DIpDeclare(E080020F);
	DIpDeclare(E0800040);

	DIpDeclare(XLFL);
	TCSG_DateTimeMDHm			*pTMDHm;
	TCSG_DateTimeYMDHm			*pTYMDHm;
	TCSG_DateTimeYMDHmS			*pTYMDHmS;
	TCSG_CurTimeHmS				*pTHmS;
	TCSG_DateTimeYMDW			*pTYMDW;
	TCSG_DateTimeYYMDHM			*pTYYMDHM;
	TCSG_DateTimeSmHDMY			*pTSmHDMY;
	TCSG_DateTimeYMDWHMS		*pTYMDWHmS;
//0C
	DIpDeclare(E1800009);
	DIpDeclare(E1800010);
	DIpDeclare(E1800018);
	DIpDeclare(E180001C);
	DIpDeclare(E1800020);
	DIpDeclare(E1800021);
	DIpDeclare(E1800023);
	DIpDeclare(E1800026);
	DIpDeclare(E1800030);
	DIpDeclare(E1800031);
	DIpDeclare(E1800032);
	DIpDeclare(E1800034);
	DIpDeclare(E1800035);
	DIpDeclare(E1800036);
	DIpDeclare(E1800101);
	DIpDeclare(E1800102);
	DIpDeclare(E1009D00);
	DIpDeclare(03010000);
	DIpDeclare(E1004030);
	DIpDeclare(E1000033);
	DIpDeclare(E100001B);
	DIpDeclare(E100001C);
	DIpDeclare(E100401B);
	DIpDeclare(E100401C);
	DIpDeclare(E1800050);
	DIpDeclare(E1800051);
	DIpDeclare(E1800060);
#ifdef FUNC_FLEXIBLE_CTRL
	DIpDeclare(E1800100);
#endif
#ifdef FUNC_VPP
	DIpDeclare(02250XFF);
#endif
//0D
	DIpDeclare(E1006000);
	DIpDeclare(E1006003);
	DIpDeclare(E1008015);
	DIpDeclare(E1008018);
	DIpDeclare(E100801A);
	DIpDeclare(E100801B);
	DIpDeclare(E1008021);
	DIpDeclare(E1008020);
	DIpDeclare(E1008043);
	DIpDeclare(E1008100);
	DIpDeclare(E1008070);
	DIpDeclare(E100C020);
	DIpDeclare(E100C021);
	DIpDeclare(E100C043);
	DIpDeclare(E100C100);
	DIpDeclare(E100C015);
	DIpDeclare(E100C018);
	DIpDeclare(E100C01A);
	DIpDeclare(E100C01B);
//0E
	EventpDeclare(1);
	EventpDeclare(2);
	EventpDeclare(3);
	EventpDeclare(4);
	EventpDeclare(5);
	EventpDeclare(6);
	EventpDeclare(7);
	EventpDeclare(8);
	EventpDeclare(9);
	EventpDeclare(10);
	EventpDeclare(11);
	EventpDeclare(12);
	EventpDeclare(13);
	EventpDeclare(14);
	EventpDeclare(15);
	#ifdef FUNC_NEW_BD
	EventpDeclare(16);
	EventpDeclare(17);
	#endif
	EventpDeclare(18);
//0F
	DIpDeclare(E3010001);			//FD1
	DIpDeclare(E3010002);			//FD2
	DIpDeclare(E3010003);			//FD3
	DIpDeclare(E3010004);			//FD4
	DIpDeclare(E3010005);			//FD5
	DIpDeclare(E3010007_DW);		//FD7
	DIpDeclare(E3010008_DW);		//FD8
//10
	DIpDeclare(E3020001dwn);
	DIpDeclare(E3020001up);
	DIpDeclare(E3020002dwn);
	DIpDeclare(E3020002up);
//13
	AlmpDeclare(1);
	AlmpDeclare(2);
	AlmpDeclare(3);
	AlmpDeclare(4);
	AlmpDeclare(5);
	AlmpDeclare(6);
	AlmpDeclare(7);
	AlmpDeclare(8);
	AlmpDeclare(9);
	AlmpDeclare(10);
	AlmpDeclare(11);
	AlmpDeclare(12);
	AlmpDeclare(13);
	AlmpDeclare(14);
	AlmpDeclare(15);
	AlmpDeclare(16);
	AlmpDeclare(17);
	AlmpDeclare(18);
//	AlmpDeclare(19);
	AlmpDeclare(20);
	AlmpDeclare(21);
	AlmpDeclare(22); 
	AlmpDeclare(27);				//远程模块更换告警
	AlmpDeclare(28);                //测量点参数变更
	AlmpDeclare(29);                //安全监测
	AlmpDeclare(30);                //功能模块信息
	AlmpDeclare(33);                //备用电池
	AlmpDeclare(34);				//电表停电告警
	AlmpDeclare(36);				//电表通信模块更换告警
	AlmpDeclare(37);
	AlmpDeclare(38);
	AlmpDeclare(39);
	AlmpDeclare(40);
	AlmpDeclare(42);
	AlmpDeclare(43);
	#ifdef FUNC_NEW_BD
	AlmpDeclare(73);
	#endif
	AlmpDeclare(97);
	AlmpDeclare(99);
	AlmpDeclare(9A);
	DIpDeclare(E0000230);
	DIpDeclare(EEFFFFFF);			//app列表
	DIpDeclare(EEFFFFFE);			//模组列表

	DIpDeclare(EFFFFFE0);			//自扩展召测终端版本日期
	DIpDeclare(EFFFFFFC);			//自扩展设置终端逻辑地址
	DIpDeclare(EFFFFFFD);			//自扩展设置终端MAC地址
	DIpDeclare(EFFFFFFA);			//设备出厂信息
	DIpDeclare(EFFFFF10);           //任务有效性标识
	DIpDeclare(EFFFFF11);           //通道有效性标识
	DIpDeclare(EFFFFF12);           //测量点有效性标识
	DIpDeclare(EFFFFF13);           //RS485测量点有效性标识
	DIpDeclare(EFFFFF14);           //载波测量点有效性标识
}TCSG_POINT;
//数据转换宏
#define DATA_PTR_TRANS(x,shBase)		\
		do{afnPoint.pDI##x = (TCSG_##x * )Data(&(shBase));}while(0)
#define AFN_Declare3B(DI)				\
		{(DI),sizeof(T3Bytes)} 
#define AFN_DeclareBY(DI)				\
		{(DI),sizeof(uint8)}
#define AFN_DeclareDW(DI)				\
		{(DI),sizeof(uint32)}
#define AFN_DeclareW(DI)				\
		{(DI),sizeof(uint16)}

#define   CSG_AFN12_TIMESTAMP					//如果定义这个宏那么任务上报的时间戳是5个字节，否则和0D的一样是6个字节
#endif /*_CSG2019DSDef_H*/
