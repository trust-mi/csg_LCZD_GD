///////////////////////////////////////////////////////////////
//	文 件 名 :func_mzh.c
//	文件功能 :模组化终端一些基本函数功能
//	作    者 : 王本伟
//	创建时间 : 2020年6月6日
//	项目名称 ：Flat_MZH
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include <string.h>
#include <stdio.h>
#include "Flat_MZH.h"
#include "userdb.h"
#if(!MOS_MSVC)
#include <ifaddrs.h>
#endif
#if(SCU)
#include "OS-system.h"
#endif

static uint8 _g_ByUserType = 0;

uint32 set_length_buffer(uint8* dataBuf, uint32 dataLen)
{
uint32 dwLength = 0;

	if (dataLen < 128) {
		dataBuf[dwLength++] = (uint8)dataLen;
	}
	else if (dataLen < 256) {
		dataBuf[dwLength++] = 0x81;
		dataBuf[dwLength++] = (uint8)dataLen;
	}
	else {
		dataBuf[dwLength++] = 0x82;
		dataBuf[dwLength++] = LHBYTE(dataLen);
		dataBuf[dwLength++] = LLBYTE(dataLen);
	}
	return dwLength;
}

uint32 get_length_buffer(uint8* dataBuf, uint32* dataLen)
{
uint32 dwLength = 0;
uint8 bySize;

	if (dataBuf[0] & 0x80) {

		bySize = dataBuf[0] & 0x7f;
		if (bySize == 1) {
			dwLength = 2;
			*dataLen = dataBuf[1];
		}
		else if (bySize == 2) {
			dwLength = 3;
			*dataLen = MDW(0,0,dataBuf[1],dataBuf[2]);
		}
	}
	else {
		dwLength = 1;
		*dataLen = dataBuf[0] & 0x7f;
	}
	return dwLength;
}

uint32 set_data_buffer(uint8* dataIn, uint8* dataOut, uint32 dataLen)
{
uint32 dwLength = 0;

	if (dataLen < 128) {
		dataIn[dwLength++] = (uint8)dataLen;
	}
	else if (dataLen < 256) {
		dataIn[dwLength++] = 0x81;
		dataIn[dwLength++] = (uint8)dataLen;
	}
	else {
		dataIn[dwLength++] = 0x82;
		dataIn[dwLength++] = LHBYTE(dataLen);
		dataIn[dwLength++] = LLBYTE(dataLen);
	}
	if(dataLen)
	{
		memcpy(&dataIn[dwLength], dataOut, dataLen);
		dwLength += dataLen;
	}
	return dwLength;
}

uint32 get_data_buffer(uint8* dataIn, uint8* dataOut)
{
uint32 dwLength = 0;
uint8 bySize;

	if (dataIn[0] & 0x80) {
		bySize = dataIn[0] & 0x7f;
		if (bySize == 1)
		{
			dwLength = dataIn[1];
			memcpy(dataOut, &dataIn[2], dwLength);
		}
		else if (bySize == 2)
		{
			dwLength = MDW(0,0,dataIn[1],dataIn[2]);
			memcpy(dataOut, &dataIn[3], dwLength);
		}
	}
	else {
		dwLength = dataIn[0] & 0x7f;
		memcpy(dataOut, &dataIn[1], dwLength);
	}
	return dwLength;
}

uint32 set_long_unsigned_buffer(uint8* dataBuf, uint16 wData)
{
	dataBuf[0] = HIBYTE(wData);
	dataBuf[1] = LOBYTE(wData);
	return 2;
}

uint32 get_long_unsigned_buffer(uint8* dataBuf, uint16* pwData)
{
	*pwData = MW(dataBuf[0], dataBuf[1]);
	return 2;
}

uint32 get_double_long_unsigned_Bin(uint8* dataBuf, uint32 *dwData)
{
	*dwData = MDW(dataBuf[3], dataBuf[2],dataBuf[1], dataBuf[0]);
	return 4;
}

uint32 set_double_long_unsigned_Bin(uint8* dataBuf, uint32 dwData)
{
	dataBuf[3] = HHBYTE(dwData);
	dataBuf[2] = HLBYTE(dwData);
	dataBuf[1] = LHBYTE(dwData);
	dataBuf[0] = LLBYTE(dwData);
	return 4;
}


uint32 set_double_long_unsigned_buffer(uint8* dataBuf, uint32 dwData)
{
	dataBuf[0] = HHBYTE(dwData);
	dataBuf[1] = HLBYTE(dwData);
	dataBuf[2] = LHBYTE(dwData);
	dataBuf[3] = LLBYTE(dwData);
	return 4;
}

uint32 get_double_long_unsigned_buffer(uint8* dataBuf, uint32* pdwData)
{
	*pdwData = MDW(dataBuf[0], dataBuf[1], dataBuf[2], dataBuf[3]);
	return 4;
}

uint16 gdw698buf_ComDCB_Ex(uint8 *pBuf,ComDCB *pcomdcb,TRANS_DIR td)
{
ComDCB dbcom={0};
uint16 tmp=0;

	switch(td)
	{
	case TD12:
		dbcom.baud		= pBuf[tmp++];
		switch(pBuf[tmp]&(BIT0|BIT1))
		{//数据位
		case 0:	dbcom.databits	= 5;
			break;
		case 1:
			dbcom.databits	= 6;
			break;
		case 2:
			dbcom.databits	= 7;
			break;
		case 3:
			dbcom.databits	= 8;
			break;
		}
		switch( ( (pBuf[tmp]&(BIT2|BIT3))>>2 ) )
		{//校验位
		case 0:
			dbcom.parity	= 0;   //无
			break;
		case 1:
			dbcom.parity	= 1;//.0x10;   //奇
			break;
		case 2:
			dbcom.parity	= 2;//.0x20; //偶
			break;
		}
		if(pBuf[tmp]&BIT4)
			dbcom.stopbits = 2;
		else
			dbcom.stopbits = 1;

		switch( ( (pBuf[tmp]&(BIT5|BIT6) )>>5 ) )
		{//校验位
		case 0:
			dbcom.flowctrl	= 0; //无
			break;
		case 1:
			dbcom.flowctrl	= 1; //硬件
			break;
		case 2:
			dbcom.flowctrl	= 2; //软件
			break;
		}
		tmp++;
		memcpy(pcomdcb,&dbcom,sizeof(ComDCB));
		break;
	case TD21:
		memcpy(&dbcom,pcomdcb,sizeof(ComDCB));
		pBuf[tmp++]	= dbcom.baud;
		pBuf[tmp] = 0;
		switch(dbcom.databits)
		{//数据位
		case 5:
			pBuf[tmp]	|= 0;
			break;
		case 6:
			pBuf[tmp]	|= BIT0;
			break;
		case 7:
			pBuf[tmp]	|= BIT1;
			break;
		case 8:
			pBuf[tmp]	|= (BIT0|BIT1);
			break;
		}
		switch(dbcom.parity)
		{//校验位
		case 1:
			pBuf[tmp]	|= BIT2;    //奇
			break;
		case 2:
			pBuf[tmp]	|= BIT3;	//偶
			break;
		default:
			break;
		}
		if(dbcom.stopbits == 2)
			pBuf[tmp]	|= BIT4; //2停止位
		switch(dbcom.flowctrl)
		{//校验位
		case 1:
			pBuf[tmp]	|= BIT5; //硬件
			break;
		case 2:
			pBuf[tmp]	|= BIT6; //软件
			break;
		}
		tmp++;
		break;
	}
	return tmp;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : swapTopic
//	函数功能 : 反转主题
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2020年7月1日
//	返 回 值 : void
//	参数说明 : char *topic,
//				char *newTopic
///////////////////////////////////////////////////////////////
void swapTopic(char *topic,char *newTopic)
{
size_t len=strlen(topic);
uint32 i,j=0,k;

	if(len > MAX_TOPIC_LEN)
		len = MAX_TOPIC_LEN;
	for(i=0;(i<len);i++)
	{
		if(topic[i] == '/')
			break;
	}
	for(j=i+1,k=0;j<len;j++,k++)
	{
		if(topic[j] == '/')
			break;
		newTopic[k]	= topic[j];
	}
	if(k < len)
	{
		newTopic[k++]	= '/';
		for(j=0;j<i;j++,k++)
		{
			newTopic[k]	= topic[j];
		}
	}
}

void getAppNameByTopic(char *topic,char *srcApp,char *desApp)
{
size_t len=strlen(topic);
uint32 i,offset=0;
uint32 idx = 0;
#if ECU
	idx = 2;
#endif
	if(len > MAX_TOPIC_LEN)
		len = MAX_TOPIC_LEN;
	for(i=idx;(i<len);i++)
	{
		if(topic[i]=='/')
			break;
		if(NULL != srcApp)
			srcApp[offset++]	= topic[i];
	}
	if(NULL != srcApp)
		srcApp[offset++]	= 0;
	//跳过'/'
	i++;
#if ECU
	//跳过"M-"
	i	+= 2;
#endif
	offset	= 0;
	if(NULL != desApp)
	{
		for(;(i<len);i++)
		{
			if(topic[i]=='/')
				break;
			desApp[offset++]	= topic[i];
		}
		desApp[offset++]	= 0;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetDockerIP
//	函数功能 : 读取容器中的ip或者host主机中用于与容器通讯的虚拟IP
//	处理过程 :
//	备    注 :
//	作    者 : 吴阳
//	时    间 : 2021年8月21日
//	返 回 值 : uint32
//	参数说明 : nNo表示读取序号，适用于多网卡情况，通常代入0即可
///////////////////////////////////////////////////////////////
uint32 GetDockerIP(int nNo)
{
#if(MOS_MSVC)
uint32 dwIP	= MDW(127,0,0,1);
#else
uint32 dwIP	= MDW(172,17,0,1);
struct ifaddrs * ifAddrStruct=NULL;
char str_name_1[10] = { 0 };
char str_name_2[10] = { 0 };

	snprintf(str_name_1, sizeof(str_name_1) -1 , "docker%d", nNo);	//host中虚拟网口名
	snprintf(str_name_2, sizeof(str_name_2) -1 , "eth%d", nNo);		//容器中网口名

    getifaddrs(&ifAddrStruct);
    while (ifAddrStruct!=NULL)
    {
		if (NULL == ifAddrStruct->ifa_addr)
        {
			ifAddrStruct=ifAddrStruct->ifa_next;
			continue;
        }
		if (AF_INET != ifAddrStruct->ifa_addr->sa_family)  // check it is IP4
        {
			ifAddrStruct=ifAddrStruct->ifa_next;
			continue;
        }
		if(!strcmp(ifAddrStruct->ifa_name,str_name_1) || !strcmp(ifAddrStruct->ifa_name,str_name_2))
		{
			dwIP = (uint32)ntohl(((struct sockaddr_in *)(ifAddrStruct->ifa_addr))->sin_addr.s_addr);
			break;
		}

		ifAddrStruct=ifAddrStruct->ifa_next;
    }
#endif
	return dwIP;
}

BOOL GetAppFullPath(char* appName, char* path, uint32 pathLen)
{
BOOL ret = FALSE;
char tmp[128];

	memset(tmp, 0, sizeof(tmp));
#if(MOS_MSVC)
	strncpy(tmp, sizeof(tmp) - 1, ".");
#else
#ifdef DATA_PATH
	strncpy(tmp, DATA_PATH, sizeof(tmp) - 1);
#else
	snprintf(tmp, sizeof(tmp) - 1, "/data/app/%s", appName);
#endif
#endif

	if(pathLen < strlen(tmp))
		return ret;
	strncpy(path, tmp, pathLen);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetAppLogPath
//	函数功能 : 根据程序名获取程序日志文件的存放路径
//	处理过程 :
//	备    注 :
//	作    者 : 吴阳
//	时    间 : 2021年12月13日
//	返 回 值 : BOOL
//	参数说明 : char* appName,
//				 char* path,
//				 int pathLen
///////////////////////////////////////////////////////////////
BOOL GetAppLogPath(char* appName, char* path, uint32 pathLen)
{
BOOL ret = FALSE;
char tmp[128];

	memset(tmp, 0, sizeof(tmp));
#if(MOS_MSVC)
	snprintf(tmp, sizeof(tmp) - 1, ".");
#else
#ifdef	DATA_PATH
#if(SCU)
	strncpy(tmp, DATA_PATH "/logFile", sizeof(tmp) - 1);
#else
	strncpy(tmp, DATA_PATH "/log", sizeof(tmp) - 1);
#endif
#else
#if(SCU)
	snprintf(tmp, sizeof(tmp) - 1, "/data/app/%s/logFile", appName);
#else
	snprintf(tmp, sizeof(tmp) - 1, "/data/app/%s/log", appName);
#endif
#endif
#endif
	if(pathLen < strlen(tmp))
		return ret;

	strncpy(path, tmp, pathLen);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetAppRunPath
//	函数功能 : 获取当前程序运行的绝对路径（父目录）
//	处理过程 :
//	备    注 :
//	作    者 : 吴阳
//	时    间 : 2022年6月18日
//	返 回 值 : BOOL
//	参数说明 : char* path,
//				 uint32 pathLen
///////////////////////////////////////////////////////////////
BOOL GetAppRunPath(char* path, uint32 maxLen)
{
char temp[128] = { 0 };
char* pStr = NULL;

	if((NULL ==path) || (0 == maxLen))
		return FALSE;

#if(MOS_MSVC)
	strcpy(temp, ".");
#else
	//读取程序运行的绝对路径
	if(readlink("/proc/self/exe", temp, sizeof(temp) - 1) <= 0)
	{
		return FALSE;
	}
	//得到父目录
	pStr = strrchr(temp, '/');
	if(NULL == pStr)
		return FALSE;
	*pStr = 0x00;
#endif

	if((unsigned int)maxLen <= strlen(temp))
		return FALSE;
	strncpy(path, temp, maxLen);
	path[strlen(temp)] = 0x00;
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetAppExecFileName
//	函数功能 : 获取当前程序的可执行文件名(不包含路径)
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2022年9月25日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName,
//				 uint32 maxLen
///////////////////////////////////////////////////////////////
BOOL GetAppExecFileName(char* szAppName, uint32 maxLen)
{
char temp[128] = { 0 };
char* pStr = NULL;
	
	if((NULL ==szAppName) || (0 == maxLen))
		return FALSE;
	
#if(MOS_MSVC)
	strcpy(temp, "Apps.exe");
	pStr	= temp;
#else
	//读取程序运行的绝对路径
	if(readlink("/proc/self/exe", temp, sizeof(temp) - 1) <= 0)
	{
		return FALSE;
	}

	pStr = strrchr(temp, '/');
	if(NULL == pStr)
		return FALSE;
	//如果'/'为最后一个字符,则获取失败
	if(0x00 == *(pStr + 1))
		return FALSE;
	pStr += 1;
#endif
	
	if((unsigned int)maxLen <= strlen(pStr))
		return FALSE;
	strncpy(szAppName, pStr, maxLen);
	szAppName[strlen(pStr)] = 0x00;

	return TRUE;
}

BOOL GetMeterDeviceType(OOP_METER_T* pMeter, uint32* pDevType)
{
uint32 i;
	if((NULL == pMeter) || (NULL == pDevType))
		return FALSE;
	for(i = 0; (i < pMeter->annex.nNum) && (i < OOP_MAX_ANNEX_NUM); i++)
	{
		//设备类型Oad为0x40360200
		if(0x40360200 == pMeter->annex.annexObj[i].oad.value)
		{
			uint32 dwTmp = 0;
			if(dt_long_unsigned == pMeter->annex.annexObj[i].value[0])
			{
				if(sizeof(pMeter->annex.annexObj[i].value) < 3)
					return FALSE;
				dwTmp = (uint32)MW(pMeter->annex.annexObj[i].value[1], pMeter->annex.annexObj[i].value[2]);
			}
			else if(dt_double_long_unsigned == pMeter->annex.annexObj[i].value[0])
			{
				if(sizeof(pMeter->annex.annexObj[i].value) < 5)
					return FALSE;
				dwTmp = MDW(pMeter->annex.annexObj[i].value[1], pMeter->annex.annexObj[i].value[2],
								pMeter->annex.annexObj[i].value[3], pMeter->annex.annexObj[i].value[4]);
			}
			*pDevType = dwTmp;
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : FindAppAndKill
//	函数功能 : 如果指定APP正在运行，执行kill命令
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2022年9月25日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName
///////////////////////////////////////////////////////////////
BOOL FindAppAndKill(char* szAppName)
{
	BOOL ret = FALSE;
#if(MOS_LINUX)
	char cmd[128] = { 0 };
	char line[256] = { 0 };
	char szKill[128] = { 0 };
	FILE* fp = NULL;
	int thisPid = getpid();

	if(NULL == szAppName)
		return ret;
	if(0 == strlen(szAppName))
		return ret;
	
//	snprintf(cmd, sizeof(cmd) - 1,  "ps -ef |grep %s | grep -v grep| awk '{print $2}' ", szAppName);
	snprintf(cmd, sizeof(cmd) - 1,  "pidof %s", szAppName);
	fp = popen(cmd, "r");
	if(NULL == fp)
	{
		Trace("(%s) command exec failed", cmd);
		return ret;
	}
	while(NULL != fgets(line, sizeof(line) - 1, fp))
	{
		char* szSplit = strtok(line, " ");
		while(NULL != szSplit)
		{
			int pid = atoi(szSplit);
			if((pid > 0) && (pid != thisPid))
			{
				memset(szKill, 0, sizeof(szKill));
				Trace("Kill existing %s(pid:%d) program", szAppName, pid);
				sprintf(szKill, "kill -9 %d", pid);
				system(szKill);
			}
			szSplit = strtok(NULL, " ");
		}	
	}
	
	fclose(fp);
	ret = TRUE;
#endif
	return ret;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : KeepCurOneInstance
//	函数功能 : 保证同名程序只有一个进程
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2022年9月25日
//	返 回 值 : BOOL
//	参数说明 : 
///////////////////////////////////////////////////////////////
BOOL KeepCurOneInstance(void)
{
char szApp[64] = { 0 };
	
	//获取程序名
	if(!GetAppExecFileName(szApp, (uint32)sizeof(szApp)))
	{
		Trace("Get current app exec file name failed");
		return FALSE;
	}

	//查询并杀死多余的同名APP
	return FindAppAndKill(szApp);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetUserType
//	函数功能 : 获取用户类型
//	处理过程 : 
//	备    注 : 该函数必须等连接上MQTT以后方可执行
//	作    者 : 吴阳
//	时    间 : 2023年8月30日
//	返 回 值 : uint8
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint8 GetUserType()
{
	//先初始化
	if(0 == _g_ByUserType)
	{
// 		TUsrCfg_6203 UsrCfg={0};
// 		
// 		if (DB_Read_Normal(0,0xDFDF6203,&UsrCfg,sizeof(UsrCfg)))
// 		{
// 			if((UsrCfg.byUsrType == 0) || (UsrCfg.byUsrType > MAR_TIAN_JIN))
// 				_g_ByUserType = MAR_STANDARD;
// 			else
// 				_g_ByUserType = UsrCfg.byUsrType;
// 		}
// 		else
		{
			_g_ByUserType = MAR_STANDARD;
		}
	}

	return _g_ByUserType;
}
