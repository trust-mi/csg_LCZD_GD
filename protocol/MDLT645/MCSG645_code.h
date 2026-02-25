///////////////////////////////////////////////////////////////
//	文 件 名 : m645_2007code.h
//	文件功能 : 
//	作    者 : 
//	创建时间 : 2009年3月13日
//	项目名称 ：版本管理
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#ifndef __MCSG645_2007CODE_H__
#define __MCSG645_2007CODE_H__

//-------------------------------------------------------------------------------
#define    REQ_DATE				0x04000101			//电表日期
#define    REQ_TIME				0x04000102			//电表时间
#define    REQ_AUTODAY			0x04000B01			//自动抄表日1
#define    REQ_AUTODAY2			0x04000B02			//自动抄表日2
#define    REQ_AUTODAY3			0x04000B03			//自动抄表日3
#define    REQ_MON_APR			0x0000FF01			//上月组合有功
#define    REQ_MON_AP			0x0001FF01			//上月正向有功
#define    REQ_MON_AR			0x0002FF01			//上月反向有功
#define    REQ_MON_RP			0x0003FF01			//上月正向无功
#define    REQ_MON_RR			0x0004FF01			//上月反向无功
#define    REQ_MON_AP_BC2		0x0001FF02			//上2结算日正向有功	
#define    REQ_MON_AR_BC2		0x0002FF02			//上2结算日反向有功
#define    REQ_MON_RP_BC2		0x0003FF02			//上2结算日正向无功
#define    REQ_MON_RR_BC2		0x0004FF02			//上2结算日反向无功	

#define    REQ_MON_R1_BC2		0x0005FF02			//上2结算日一象限无功
#define    REQ_MON_R2_BC2		0x0006FF02			//上2结算日二象限无功
#define    REQ_MON_R3_BC2		0x0007FF02			//上2结算日三象限无功
#define    REQ_MON_R4_BC2		0x0008FF02			//上2结算日四象限无功	

#define    REQ_MON_AP_BC3		0x0001FF03			//上3结算日正向有功	
#define    REQ_MON_AR_BC3		0x0002FF03			//上3结算日反向有功
#define    REQ_MON_RP_BC3		0x0003FF03			//上3结算日正向无功
#define    REQ_MON_RR_BC3		0x0004FF03			//上3结算日反向无功	

#define    REQ_MON_R1_BC3		0x0005FF03			//上3结算日一象限无功
#define    REQ_MON_R2_BC3		0x0006FF03			//上3结算日二象限无功
#define    REQ_MON_R3_BC3		0x0007FF03			//上3结算日三象限无功
#define    REQ_MON_R4_BC3		0x0008FF03			//上3结算日四象限无功

#define    REQ_MON_APXL_BC2		0x0101FF02      	//上2月正向有功需量          	
#define    REQ_MON_ARXL_BC2		0x0102FF02      	//上2月反向有功需量          
#define    REQ_MON_RPXL_BC2 	0x0103FF02      	//上2月正向无功需量          
#define    REQ_MON_RRXL_BC2 	0x0104FF02      	//上2月反向无功需量

#define    REQ_MON_APXL_BC3		0x0101FF03      	//上3月正向有功需量          	
#define    REQ_MON_ARXL_BC3		0x0102FF03      	//上3月反向有功需量          
#define    REQ_MON_RPXL_BC3 	0x0103FF03      	//上3月正向无功需量          
#define    REQ_MON_RRXL_BC3 	0x0104FF03      	//上3月反向无功需量	

#define    REQ_MON_R1			0x0005FF01			//一象限无功
#define    REQ_MON_R2			0x0006FF01			//二象限无功
#define    REQ_MON_R3			0x0007FF01			//三象限无功
#define    REQ_MON_R4			0x0008FF01			//四象限无功

#define    REQ_MON_APXL			0x0101FF01      	//上月正向有功需量          	
#define    REQ_MON_ARXL			0x0102FF01      	//上月反向有功需量          
#define    REQ_MON_RPXL 		0x0103FF01      	//上月正向无功需量          
#define    REQ_MON_RRXL 		0x0104FF01      	//上月反向无功需量          
#define    REQ_MON_R1XL			0x0105FF01      	//上月一象限无功需量        
#define    REQ_MON_R2XL	        0x0106FF01          //上月二象限无功需量        
#define    REQ_MON_R3XL			0x0107FF01      	//上月三象限无功需量        
#define    REQ_MON_R4XL			0x0108FF01      	//上月四象限无功需量        

#define    REQ_HOUR_AP			0x0504FF01			//上1次整点冻结
#define    REQ_DAY_AP			0x05060101			//上1次日冻结正向有功
#define    REQ_DAY_AR			0x05060201			//上1次日冻结反向有功
#define    REQ_DAY_RP			0x05060301			//上1次日冻结组合无功1
#define    REQ_DAY_RR			0x05060401			//上1次日冻结组合无功2
#define    REQ_DAY_R1			0x05060501			//上1次日冻结1象限无功
#define    REQ_DAY_R2			0x05060601			//上1次日冻结2象限无功
#define    REQ_DAY_R3			0x05060701			//上1次日冻结3象限无功
#define    REQ_DAY_R4			0x05060801			//上1次日冻结4象限无功

#define	   REQ_DAY_XLAP			0x05060901			//上1次日冻结正有需量
#define	   REQ_DAY_XLRP			0x05060A01			//上1次日冻结正有需量
#define    REQ_APR				0x0000ff00			//组合有功
#define    REQ_APR0             0x00000000          //组合有功(总)
#define    REQ_APR1             0x00000100          //组合有功(尖)
#define    REQ_APR2             0x00000200          //组合有功(峰)
#define    REQ_APR3             0x00000300          //组合有功(平)
#define    REQ_APR4             0x00000400          //组合有功(谷)

#define    REQ_AP				0x0001ff00			//正向有功
#define    REQ_AP0              0x00010000          //正向有功(总)
#define    REQ_AP1              0x00010100          //正向有功(尖)
#define    REQ_AP2              0x00010200          //正向有功(峰)
#define    REQ_AP3              0x00010300          //正向有功(平)
#define    REQ_AP4              0x00010400          //正向有功(谷)

#define    REQ_AR				0x0002ff00			//反向有功
#define    REQ_AR0              0x00020000          //反向有功(总)
#define    REQ_AR1              0x00020100          //反向有功(尖)
#define    REQ_AR2              0x00020200          //反向有功(峰)
#define    REQ_AR3              0x00020300          //反向有功(平)
#define    REQ_AR4              0x00020400          //反向有功(谷)

#define    REQ_RP				0x0003ff00			//组合无功1
#define    REQ_RP0				0x00030000			//组合无功1(总)
#define    REQ_RP1				0x00030100			//组合无功1(尖)
#define    REQ_RP2				0x00030200			//组合无功1(峰)
#define    REQ_RP3				0x00030300			//组合无功1(平)
#define    REQ_RP4				0x00030400			//组合无功1(谷)

#define    REQ_RR				0x0004ff00			//组合无功2
#define    REQ_RR0				0x00040000			//组合无功2(总)
#define    REQ_RR1				0x00040100			//组合无功2(尖)
#define    REQ_RR2				0x00040200			//组合无功2(峰)
#define    REQ_RR3				0x00040300			//组合无功2(平)
#define    REQ_RR4				0x00040400			//组合无功2(谷)

#define    REQ_R1				0x0005ff00			//一象限无功
#define    REQ_R2				0x0006ff00			//二象限无功
#define    REQ_R3				0x0007ff00			//三象限无功
#define    REQ_R4				0x0008ff00			//四象限无功

#define    REQ_VT				0x0201ff00			//三相电压
#define    REQ_VTA				0x02010100			//A相电压
#define    REQ_VTB				0x02010200			//B相电压
#define    REQ_VTC				0x02010300			//C相电压

#define    REQ_CT				0x0202ff00			//三相电流
#define    REQ_CTA				0x02020100			//A相电流
#define    REQ_CTB				0x02020200			//B相电流
#define    REQ_CTC				0x02020300			//C相电流
		
#define    REQ_PA				0x0203ff00			//瞬时有功功率
#define    REQ_PA0				0x02030000			//瞬时总有功功率
#define    REQ_PAA				0x02030100			//瞬时A相有功功率
#define    REQ_PAB				0x02030200			//瞬时B相有功功率
#define    REQ_PAC				0x02030300			//瞬时C相有功功率
		
#define    REQ_PR				0x0204ff00			//瞬时无功功率
#define    REQ_PR0				0x02040000			//瞬时总无功功率
#define    REQ_PRA				0x02040100			//瞬时A相无功功率
#define    REQ_PRB				0x02040200			//瞬时B相无功功率
#define    REQ_PRC				0x02040300			//瞬时C相无功功率

#define    REQ_PE				0x0206ff00			//功率因数
#define    REQ_PE0				0x02060000			//总功率因数
#define    REQ_PEA				0x02060100			//A相功率因数
#define    REQ_PEB				0x02060200			//B相功率因数
#define    REQ_PEC				0x02060300			//C相功率因数
		
#define    REQ_METSTS			0x040005FF			//电表状态字
#define    REQ_METSTS01			0x04000501			//电表状态字1
#define    REQ_METSTS03			0x04000503			//电表状态字3
#define    REQ_METSTS04			0x04000504			//电表状态字4
#define    REQ_METSTS05			0x04000505			//电表状态字5
#define    REQ_METSTS06			0x04000506			//电表状态字6
#define    REQ_RESTSTS			0x04000801			//周休日状态字

#define    REQ_XLAP     		0x0101ff00          //正向有功需量以及发生时间                
#define    REQ_XLAR     		0x0102ff00          //反向有功需量以及发生时间                 
#define    REQ_XLRP     		0x0103ff00          //组合无功1需量以及发生时间                 
#define    REQ_XLRR     		0x0104ff00          //组合无功2需量以及发生时间                 
#define    REQ_XLR1				0x0105ff00          //一象限无功需量以及发生时间                 
#define    REQ_XLR2				0x0106ff00          //二象限无功需量以及发生时间                 
#define    REQ_XLR3				0x0107ff00          //三象限无功需量以及发生时间                 
#define    REQ_XLR4				0x0108ff00          //四象限无功需量以及发生时间                 

#define    REQ_LASTXLAP			0x0101ff01          //上1结算日正向有功需量以及发生时间                
#define    REQ_LASTXLAR			0x0102ff01          //上1结算日反向有功需量以及发生时间                
#define    REQ_LASTXLRP			0x0103ff01          //上1结算日组合无功1需量以及发生时间                
#define    REQ_LASTXLRR			0x0104ff01          //上1结算日组合无功2需量以及发生时间                
#define    REQ_LASTXLR1			0x0105ff01          //上1结算日一象限无功需量以及发生时间                
#define    REQ_LASTXLR2			0x0106ff01          //上1结算日二象限无功需量以及发生时间                
#define    REQ_LASTXLR3			0x0107ff01          //上1结算日三象限无功需量以及发生时间                
#define    REQ_LASTXLR4			0x0108ff01          //上1结算日四象限无功需量以及发生时间                

#define    REQ_DXCOUNT  		0x03040000			//断相次数以及累计时间   
#define    REQ_DXAINFO  		0x03040101			//断相A信息  
#define    REQ_DXBINFO  		0x03040201			//断相B信息
#define    REQ_DXCINFO  		0x03040301			//断相C信息
	
//新扩	
#define	   REQ_TONGSDD			0x00850000			//铜损补偿电能
#define	   REQ_TIESDD			0x00860000			//铁损补偿电能
#define	   REQ_A_AP				0x00150000			//A相正向有功
#define	   REQ_A_AR				0x00160000			//A相反向有功
#define	   REQ_A_RP				0x00170000			//A相正向无功
#define	   REQ_A_RR				0x00180000			//A相反向无功	

#define	   REQ_B_AP				0x00290000			//B相正向有功
#define	   REQ_B_AR				0x002A0000			//B相反向有功
#define	   REQ_B_RP				0x002B0000			//B相正向无功
#define	   REQ_B_RR				0x002C0000			//B相反向无功	
	
#define	   REQ_C_AP				0x003D0000			//C相正向有功
#define	   REQ_C_AR				0x003E0000			//C相反向有功
#define	   REQ_C_RP				0x003F0000			//C相正向无功
#define	   REQ_C_RR				0x00400000			//C相反向无功	

#define	   REQ_LAST_TONGSDD		0x00850001			//铜损补偿电能
#define	   REQ_LAST_TIESDD		0x00860001			//铁损补偿电能
#define	   REQ_LAST_A_AP		0x00150001			//A相正向有功
#define	   REQ_LAST_A_AR		0x00160001			//A相反向有功
#define	   REQ_LAST_A_RP		0x00170001			//A相正向无功
#define	   REQ_LAST_A_RR		0x00180001			//A相反向无功
	
#define	   REQ_LAST_B_AP		0x00290001			//B相正向有功
#define	   REQ_LAST_B_AR		0x002A0001			//B相反向有功
#define	   REQ_LAST_B_RP		0x002B0001			//B相正向无功
#define	   REQ_LAST_B_RR		0x002C0001			//B相反向无功	

#define	   REQ_LAST_C_AP		0x003D0001			//C相正向有功
#define	   REQ_LAST_C_AR		0x003E0001			//C相反向有功
#define	   REQ_LAST_C_RP		0x003F0001			//C相正向无功
#define	   REQ_LAST_C_RR		0x00400001			//C相反向无功	

#define		REQ_SZ_PDD			0x0009FF00			//正向视在电能	
#define		REQ_SZ_RDD			0x000AFF00			//反向视在电能

#define		REQ_SPALL			0x0205FF00			//视在功率数据块
#define		REQ_I0				0x02800001			//零序电流
#define		REQ_FREQ			0x02800002			//电网频率
#define		REQ_VIANGLE			0x0207FF00			//相角数据
#define		REQ_VXBPER			0x0208FF00			//电压谐波失真度
#define		REQ_IXBPER			0x0209FF00			//电流谐波失真度
#define		REQ_VAXBPER			0x020A01FF			//A相谐波电压含量数据块
#define		REQ_VBXBPER			0x020A02FF			//B相谐波电压含量数据块
#define		REQ_VCXBPER			0x020A03FF			//C相谐波电压含量数据块
#define		REQ_IAXBPER			0x020B01FF			//A相谐波电流含量数据块
#define		REQ_IBXBPER			0x020B02FF			//B相谐波电流含量数据块
#define		REQ_ICXBPER			0x020B03FF			//C相谐波电流含量数据块

//电表参变量
#define		REQ_CLRXLNUM		0x03300200			//最大需量量清零次数
#define		REQ_XLCLRTIME		0x03300201			//最大需量量清零时间
#define		REQ_CLR_NUM			0x03300100			//电表清零总次数
#define		REQ_CLR_TIME		0x03300101			//电表清零时间
#define		REQ_CLRETNUM		0x03300300			//电表事件清零次数
#define		REQ_CLRETTIME		0x03300301			//电表事件清零时间
#define		REQ_CORTTMNUM		0X03300400			//电表校时次数
#define		REQ_CORTTMTIME		0X03300401			//电表最近校时时间

#define		REQ_CONSTANTA		0x04000409			//有功常数
#define		REQ_CONSTANTR		0x0400040A			//无功常数
#define     REQ_TIMESEG			0x04010001			//第1时段表参数
#define		REQ_PROTIME			0x03300001			//最近一次编程时间
//#define		REQ_PROCONTENT		0x03300001			//最近一次编程内容
#define		REQ_PRONUM			0x03300000			//最近一次编程次数
#define		REQ_BATTIME			0x0280000A			//电池工作时间

#define		REQ_TMPRONUM		0x03300500			//最近一次时段表编程次数
#define		REQ_TMPROTIME		0x03300501			//最近一次时段表编程时间

#define     REQ_PAYLASTCL       0x00900100          //（当前）剩余电量
#define     REQ_PAYOVERCL       0x00900101          //（当前）透支电量
#define     REQ_PAYLASTMONRY    0x00900200          //（当前）剩余金额
#define     REQ_PAYOVERMONRY    0x00900201          //（当前）透支金额
#define     REQ_PAYBUYDATE      0x03320101          //上1次购电日期
#define     REQ_PAYBUYNUM		0x03320102          //上1次购电后总购电次数
#define     REQ_PAYBUYCI	    0x03320103          //上1次购电量
#define     REQ_PAYBUYLBCI	    0x03320104          //上1次购电前剩余电量
#define     REQ_PAYBUYLACI		0x03320105          //上1次购电后剩余电量
#define     REQ_PAYBUYSUMCI     0x03320106          //上1次购电后累计购电量
//#define     REQ_PAYBUYDATE      0x03330101          //上1次购电日期
//#define     REQ_PAYBUYNUM		0x03330102          //上1次购电后总购电次数
#define     REQ_PAYBUYMONRY	    0x03330103          //上1次购电金额
#define     REQ_PAYBUYLBMONRY	0x03330104          //上1次购电前剩余金额
#define     REQ_PAYBUYLAMONRY	0x03330105          //上1次购电后剩余金额
#define     REQ_PAYBUYSUMMONRY  0x03330106          //上1次购电后累计购电金额
#define		REQ_DXCOUNTA		0x13010001			//A相断相次数
#define		REQ_DXCOUNTB		0x13020001			//B相断相次数
#define		REQ_DXCOUNTC		0x13030001			//C相断相次数

#define		REQ_DXTIMEA			0x13010002			//A相断相时间
#define		REQ_DXTIMEB			0x13020002			//B相断相时间
#define		REQ_DXTIMEC			0x13030002			//C相断相时间

#define    REQ_DXINFOA  		0x1301FF01			//断相A信息  
#define    REQ_DXINFOB  		0x1302FF01			//断相B信息  
#define    REQ_DXINFOC  		0x1303FF01			//断相C信息  
#define    REQ_DXINFOAS  		0x13010101			//断相A信息  
#define    REQ_DXINFOBS  		0x13020101			//断相B信息  
#define    REQ_DXINFOCS  		0x13030101			//断相C信息  

#define    REQ_DXINFOAE  		0x13012501			//断相A信息结束  
#define    REQ_DXINFOBE  		0x13022501			//断相B信息结束  
#define    REQ_DXINFOCE  		0x13032501			//断相C信息结束

#define    REQ_SYINFOA  		0x1001FF01			//最近1次A相失压信息  
#define    REQ_SYINFOB  		0x1002FF01			//最近1次B相失压信息  
#define    REQ_SYINFOC  		0x1003FF01			//最近1次C相失压信息  
  

#define    REQ_LASTOPENNUM      0x03300D00          //开表盖总次数
#define    REQ_LASTOPENTM       0x03300D01          //开表盖相关
#define    REQ_LOSTPWNUM        0x03110000          //掉电总次数
#define    REQ_LOSTPWTIME       0x03110001          //上1次掉电记录
#define    REQ_LASTOPENNUM1     0x03300E00          //开端钮盒总次数
#define    REQ_LASTOPENTM1      0x03300E01          //开端钮盒相关

#define    REQ_LASTMFREC		0x03350001          //上1次恒定磁场干绕记录

#define    REQ_DLCOUNTA         0x1A010001         //A相断流总次数
#define    REQ_DLCOUNTB         0x1A020001         //B相断流总次数
#define    REQ_DLCOUNTC         0x1A030001         //C相断流总次数

#define    REQ_SYCOUNT          0x10000001          //失压总次数
#define    REQ_SYALLCOUNT       0x03050000         //全失压总次数
#define    REQ_SYCOUNTA         0x10010001         //A相失压总次数
#define    REQ_SYCOUNTB         0x10020001         //B相失压总次数
#define    REQ_SYCOUNTC         0x10030001         //C相失压总次数
#define	   REQ_SYTIMEA			0x10010002		   //A相失压时间
#define	   REQ_SYTIMEB			0x10020002		   //B相失压时间
#define	   REQ_SYTIMEC			0x10030002		   //C相失压时间

//失流
#define	   REQ_SLINFOA			0x1801FF01
#define    REQ_SLINFOB			0x1802FF01
#define    REQ_SLINFOC			0x1803FF01
//计量门箱
//#define    REQ_XMINFO		81

#define    REQ_SYTIME           0x10000002          //失压总累计时间
//#define    REQ_QSY_TIME         0x03050000         //全失压总次数 总累计时间

//.#define    REQ_POWEROFFCONUT    0x03110000         //电能表停电总次数
#define    REQ_HGQBB_CUR        0x04000306         //电流互感器变比
#define    REQ_HGQBB_VOL        0x04000307         //电压互感器变比

#define	   REQ_METSTSUP			0x04001501			//主动上报状态字

#define    REQ_DAY_TM           0x05060001          //上一次冻结时间

//过流
#define	   REQ_GL_A				0x19010001			//A相过流总次数
#define	   REQ_GL_B				0x19020001			//B相过流总次数
#define	   REQ_GL_C				0x19030001			//C相过流总次数
//过流发生、结束时间
#define	   REQ_GLTIMEB_A		0x19010101			//A相过流发生时间
#define	   REQ_GLTIMEE_A		0x19012101			//A相过流结束时间
#define	   REQ_GLTIMEB_B		0x19020101			//B相过流发生时间
#define	   REQ_GLTIMEE_B		0x19022101			//B相过流结束时间
#define	   REQ_GLTIMEB_C		0x19030101			//C相过流发生时间
#define	   REQ_GLTIMEE_C		0x19032101			//C相过流结束时间

#define    REQ_MFRECNUM			0x03350000          //恒定磁场干绕次数
#define	   REQ_PWRERR_NUM		0x03370000			//电源异常次数
#define	   REQ_PWRERR_TIME		0x03370001			//最近1次电源异常时间
//失流
#define	   REQ_SL_A				0x18010001			//A相失流总次数
#define	   REQ_SL_B				0x18020001			//B相失流总次数
#define	   REQ_SL_C				0x18030001			//C相失流总次数
#define	   REQ_SL_ATIME			0x18010002			//A相失流累计时间
#define	   REQ_SL_BTIME			0x18020002			//B相失流累计时间
#define	   REQ_SL_CTIME			0x18030002			//C相失流累计时间

//潮流反向
#define	   REQ_CL_A				0x1B010001			//A相潮流反向总次数
#define	   REQ_CL_B				0x1B020001			//B相潮流反向总次数
#define	   REQ_CL_C				0x1B030001			//C相潮流反向总次数
#define	   REQ_CL_ATIME			0x1B010002			//A相潮流反向累计时间
#define	   REQ_CL_BTIME			0x1B020002			//B相潮流反向累计时间
#define	   REQ_CL_CTIME			0x1B030002			//C相潮流反向累计时间

#define	   REQ_SL_A_BTM			0x18010101			//A相失流发生时间
#define	   REQ_SL_A_ETM			0x18012101			//A相失流结束时间
#define	   REQ_SL_B_BTM			0x18020101			//B相失流发生时间
#define	   REQ_SL_B_ETM			0x18022101			//B相失流结束时间
#define	   REQ_SL_C_BTM			0x18030101			//C相失流发生时间
#define	   REQ_SL_C_ETM			0x18032101			//C相失流结束时间
//电压逆相序
#define		REQ_V_ERRPHASE_NUM	0x14000001			//电压逆相序次数
#define		REQ_V_ERRPHASE_BTM	0x14000101			//电压逆相序开始时间
#define		REQ_V_ERRPHASE_ETM	0x14001201			//电压逆相序结束时间
//电压不平衡
#define		REQ_V_UNBAL_NUM		0x16000001			//电压不平衡总次数	
#define		REQ_V_UNBAL_BTM		0x16000101			//电压不平衡总次数	
#define		REQ_V_UNBAL_ETM		0x16001301			//电压不平衡总次数	
//欠压
#define		REQ_LOWV_A			0x11010001			//A相欠压次数
#define		REQ_LOWV_B			0x11020001			//B相欠压次数
#define		REQ_LOWV_C			0x11030001			//C相欠压次数

#define		REQ_LOWV_A_BTM		0x11010101			//A相欠压发生时间
#define		REQ_LOWV_A_ETM		0x11012501			//A相欠压结束时间
#define		REQ_LOWV_B_BTM		0x11020101			//B相欠压发生时间
#define		REQ_LOWV_B_ETM		0x11022501			//B相欠压结束时间
#define		REQ_LOWV_C_BTM		0x11030101			//C相欠压发生时间
#define		REQ_LOWV_C_ETM		0x11032501			//C相欠压结束时间

//过压
#define		REQ_GY_ACOUNT		0x12010001			//A相过压次数
#define		REQ_GY_BCOUNT		0x12020001			//B相过压次数
#define		REQ_GY_CCOUNT		0x12030001			//C相过压次数

#define		REQ_GY_A_BTM		0x12010101			//A相过压发生时间
#define		REQ_GY_A_ETM		0x12012501			//A相过压结束时间
#define		REQ_GY_B_BTM		0x12020101			//B相过压发生时间
#define		REQ_GY_B_ETM		0x12022501			//B相过压结束时间
#define		REQ_GY_C_BTM		0x12030101			//C相过压发生时间
#define		REQ_GY_C_ETM		0x12032501			//C相过压结束时间

//失压发生、结束时间
#define		REQ_SY_BTIME_A		0x10010101			//失压开始时间
#define		REQ_SY_ETIME_A		0x10012501			//失压结束时间		
#define		REQ_SY_BTIME_B		0x10020101			//失压开始时间
#define		REQ_SY_ETIME_B		0x10022501			//失压结束时间	
#define		REQ_SY_BTIME_C		0x10030101			//失压开始时间
#define		REQ_SY_ETIME_C		0x10032501			//失压结束时间	

#define		REQ_SYALL_TIME		0x03050001			//全失压发生时间	

//断相
#define		REQ_DX_BTIME_A		0x13010101			//断相开始时间
#define		REQ_DX_ETIME_A		0x13012501			//断相结束时间		
#define		REQ_DX_BTIME_B		0x13020101			//断相开始时间
#define		REQ_DX_ETIME_B		0x13022501			//断相结束时间	
#define		REQ_DX_BTIME_C		0x13030101			//断相开始时间
#define		REQ_DX_ETIME_C		0x13032501			//断相结束时间

//
#define		REQ_FLPRO_COUNT		0x03300F00			//费率参数表编程次数
#define		REQ_FLPRO_INFO		0x03300F01			//上一次费率参数表编程记录

#define		REQ_BROAD_COUNT		0x03305100			//广播校时次数
#define		REQ_BROAD_INFO		0x03305101			//上次广播校时信息
#endif
