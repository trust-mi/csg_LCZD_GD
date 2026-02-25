/*
	MyMeter.h
	
*/

#ifndef MyMeter_H
#define MyMeter_H

/*
	从文件系统中读出文件
*/
BOOL Safe_Read_Stat_Dat_From_FS(const char *filename, uint8 *pDat, uint16 Datalen);

/*
	将数据存入文件系统
*/
BOOL Safe_Write_Stat_Dat_To_FS(const char *filename, uint8 *pDat, uint16 Datalen);

/* 
	交采作为自己的电能表
*/
void Init_My_Meter(void);

#endif

