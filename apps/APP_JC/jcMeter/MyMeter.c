///////////////////////////////////////////////////////////////
//	文 件 名 :MyMeter.c
//	文件功能 :自身交采作为一个三相电能表
//	作    者 : 孙可
//	创建时间 : 2021年7月19日
//	项目名称 ：Protocol
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"

/* 从文件系统中读出文件(带CRC) */
BOOL Safe_Read_Stat_Dat_From_FS(const char *filename, uint8 *pDat, uint16 Datalen)
{
FILE *fp;
int len;
uint16 crc16;
uint32 fileCrc32;
	
	fp = fopen(filename, "rb");
	if(fp == NULL)
	{
		Trace("%s isnot exist!!!",filename);
		return FALSE;
	}
	fseek(fp, 0, SEEK_END);
	len = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if(len < Datalen)
	{
		fclose(fp);
		Trace("%s length [%d] less read length[%d]!!!",filename,len,Datalen);
		return FALSE;
	}	
	fread(pDat, Datalen, 1, fp);
	fseek(fp, Datalen, SEEK_SET);
	fread(&fileCrc32, sizeof(uint32), 1, fp);
	fclose(fp);

	crc16 = CRC16_1021(0x6203, pDat, Datalen);
	if((uint32)MDW2(crc16, crc16) != fileCrc32)
	{
		Trace("check %s crc fail!!!",filename);
		return FALSE;
	}
	return TRUE;
}

/*	将数据存入文件系统(带CRC校验)  */
BOOL Safe_Write_Stat_Dat_To_FS(const char *filename, uint8 *pDat, uint16 Datalen)
{
FILE *fp;
uint16 crc16;
uint32 fileCrc32;
	
	if((filename == NULL) || (pDat == NULL))
	{		
		return FALSE;
	}
	crc16		= CRC16_1021(0x6203, pDat, Datalen); 
	fileCrc32	= MDW2(crc16, crc16);
	fp = fopen(filename, "wb");
	if(fp == NULL)
	{
		Trace("open %s fail!!!",filename);
		return FALSE;
	}
	fwrite(pDat, Datalen, 1, fp);
	fseek(fp, Datalen, SEEK_SET);
	fwrite(&fileCrc32, sizeof(uint32), 1, fp);
	fclose(fp);
	return TRUE;
}

/*	交采作为自己的电能表  */
void Init_My_Meter(void)
{
	/* 上电RTC相关变量刷新(相对分钟数) */
	api_PowerUpRtc();

	/* 费率表切换 */
	api_CheckTimeTable();

	/* 年时区表或日时段表是否需要切换? */
	ProcTableSwitchTask();

	/* 费率表重切换,因为时段表可能变了 */
	api_CheckTimeTable();

	/* 统计数据恢复 */
	PowerUp_Stat_Dat();

	/* 冻结上电初始化 */
	PowerUp_Freeze();

	/* 初始化需量计算 */
	api_InitDemand();	
}


