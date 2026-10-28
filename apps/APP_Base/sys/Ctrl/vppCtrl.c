///////////////////////////////////////////////////////////////
//	文 件 名 : vppCtrl.c
//	文件功能 : 虚拟电厂控制
//	作    者 : 张东
//	创建时间 : 2025年10月06日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "vppCtrl.h"
#include "northFunc.h"
#include "transproxy.h"

#ifdef FUNC_VPP
//虚拟电厂数据
static TVPPBase gVppBase={0};

void vpp_paramInit(void)
{// 删除虚拟电厂文件
	char szPatch[64];

	snprintf(szPatch, sizeof(szPatch), "%s%s/%s",
		FOLDER_DATA_PATH, FOLDER_DATA_NAME, VPP_PARAM_NAME);
	remove(szPatch);
}

//初始化
void vpp_init(void)
{
	uint16 i;

	memset(&gVppBase,0,sizeof(gVppBase));
	for (i=1;i<CSG_MAX_MP_NUM;i++)
	{
		if(csg_mp_checkCategory(i,VPP_CATEFORY_VPP))
		{
			gVppBase.vppMp[i/8] |= 1<<(i%8);
		}
	}
	gVars.lastSaveTime = GetMSecs();
}

//组南向控制报文
static uint16 _make_vppCtrl(uint8 ctrl,uint8 type,uint8 *inBuf,uint16 len,uint8 *outBuf)
{
	uint16 dataLen = 0;

	if(ctrl == VPP_CTRL_CTRL)
	{
		outBuf[dataLen++] = 0x5A;	//N1-柔性负荷设备调控命令
		outBuf[dataLen++] = 0x05;	//N2-设备类型-虚拟电厂
		outBuf[dataLen++] = type;	//N3
	}
	//拷贝数据
	memcpy(&outBuf[dataLen],inBuf,len);
	dataLen += len;
	return dataLen;
}

//执行任务
static BOOL _vpp_parseCtrl(uint16 mpno,uint32 fn,uint8 *buf,uint32 len)
{
	uint8 data[2048];
	uint32 dataId = 0xFFFFFFFF,hash;
	uint16 dataLen;
	uint8 addr[6],type,ctrl;
	int iRc;
	
	if(len < (6+4+4))
		return FALSE;
	//1、对比地址
	if(csg_mp_info(mpno,addr,NULL,NULL))
	{
		if(memcmp(addr,buf,6))
			return FALSE;
	}
	else
		return FALSE;
	if(!csg_mp_checkCategory(mpno,VPP_CATEFORY_VPP))
		return FALSE;
	dataId = 0xFFFFFFFF;
	switch(fn)
	{
	case 0xE0001216: //交易单元设置限制功率值
		type = VPP_TYPE_PWR;
		ctrl = VPP_CTRL_CTRL;
		break;
	case 0xE0001217: //交易单元设置基线负荷
		type = VPP_TYPE_LOAD;
		ctrl = VPP_CTRL_CTRL;
		break;
	case 0xE0001232: //战时需求响应控制指令
		type = VPP_TYPE_DMCTRL;
		ctrl = VPP_CTRL_CTRL;
		break;
	case 0xE0001233: //需求信息发布指令
		type = VPP_TYPE_DMCMD;
		ctrl = VPP_CTRL_CTRL;
		break;
	case 0xE0001234: //交易单元当天执行不到位发布提醒指令
		type = VPP_TYPE_REMCMD;
		ctrl = VPP_CTRL_CTRL;
		break;
	case 0xE0001235: //交易单元能力认定数据下发指令
		type = VPP_TYPE_DATACMD;
		ctrl = VPP_CTRL_CTRL;
		break;
	case 0xE0001230: //虚拟电厂设置交易单元绑定用户信息
		ctrl = VPP_CTRL_SET;
		dataId = 0x02260101;
		break;
	default:
		return FALSE;
	}
	memcpy(data,&buf[6],8);//电能表控制密码+操作者代码
	InvertBuf(4,data);
	dataLen = 8;
	dataLen += _make_vppCtrl(ctrl,type,&buf[14],(uint16)(len-14),&data[dataLen]);
	iRc = north_send(mpno,dataId,0,data,dataLen,&hash);
	if(iRc == 0)
	{//等待3秒
		TNorthInfo northInfo;
		
		make_ctrl_info(&northInfo,NORTH_TYPE_VPP,mpno,0);
		if(north_revc(&northInfo,hash,VPP_DELAY_TIME,NULL) == 0)
			return TRUE;
		else
			return FALSE;
	}
	return FALSE;
}

//指控方案
BOOL ondeal_vppCtrl(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	switch(dataid)
	{
	case 0xE0001216: 
	case 0xE0001217: 
	case 0xE0001232:
	case 0xE0001233:
	case 0xE0001234:
	case 0xE0001235:
		return _vpp_parseCtrl(mNo,dataid,pData,len);
	}
	return TRUE;
}

static void _vpp_checkChange(void)
{
	gVppBase.vppCodeFlag = 1;
	gVppBase.dealmp = 0;
	gVppBase.paramStep = 0;
	gVppBase.lastChengTm = GetMSecs();
}

static BOOL _addString(char *pRoot, const char *data, uint16 dataLen, uint16 totalLen)
{
	uint16 len;
	if ((NULL == pRoot) || (NULL == data))
		return FALSE;
	len = (uint16)strlen(pRoot);
	if ((len + dataLen) >= totalLen)
		return FALSE;
	if (dataLen)
		strncat(pRoot, data, dataLen);
	return TRUE;
}
static void _trim_line_end(char *szLine)
{
	uint32 dwLen;
	if (NULL == szLine)
		return;
	dwLen = (uint32)strlen(szLine);
	while ((dwLen > 0)
		&& ((szLine[dwLen - 1] == '\n') || (szLine[dwLen - 1] == '\r')))
	{
		szLine[dwLen - 1] = '\0';
		dwLen--;
	}
}
/* 取行末12字节地址 */
static BOOL _get_line_addr(char *szLine, char *szAddr)
{
	uint32 dwLen;
	if ((NULL == szLine) || (NULL == szAddr))
		return FALSE;
	dwLen = (uint32)strlen(szLine);
	if (dwLen < VPP_ASC_ADDR_LEN)
		return FALSE;
	memcpy(szAddr, szLine + dwLen - VPP_ASC_ADDR_LEN, VPP_ASC_ADDR_LEN);
	szAddr[VPP_ASC_ADDR_LEN] = '\0';
	return TRUE;
}
/*************************************************************
 *	函 数 名 : _check_vppParam_exist
 *	函数功能 : 逐行检查是否已存在完全相同记录
 *	返 回 值 : TRUE-已存在 FALSE-不存在
 *************************************************************/
static BOOL _check_vppParam_exist(char *pPath, char *pData)
{
	FILE *fp = NULL;
	char szLine[100];
	char szKey[100];
	if ((NULL == pPath) || (NULL == pData) || (0 == strlen(pData)))
		return FALSE;
	memset(szKey, 0, sizeof(szKey));
	strncpy(szKey, pData, sizeof(szKey) - 1);
	_trim_line_end(szKey);
	fp = fopen(pPath, "r");
	if (NULL == fp)
		return FALSE;
	while (NULL != fgets(szLine, sizeof(szLine), fp))
	{
		_trim_line_end(szLine);
		if (0 == strcmp(szLine, szKey))
		{
			fclose(fp);
			return TRUE;
		}
	}
	fclose(fp);
	return FALSE;
}
/*************************************************************
 *	函 数 名 : _addr_vppParam_exist
 *	函数功能 : 检查是否存在相同地址的记录
 *	返 回 值 : TRUE-地址已存在 FALSE-不存在
 *************************************************************/
static BOOL _addr_vppParam_exist(char *pPath, char *pAddr)
{
	FILE *fp = NULL;
	char szLine[100];
	char szAddr[VPP_ASC_ADDR_LEN + 1];
	if ((NULL == pPath) || (NULL == pAddr))
		return FALSE;
	fp = fopen(pPath, "r");
	if (NULL == fp)
		return FALSE;
	while (NULL != fgets(szLine, sizeof(szLine), fp))
	{
		_trim_line_end(szLine);
		if (_get_line_addr(szLine, szAddr)
			&& (0 == strcmp(szAddr, pAddr)))
		{
			fclose(fp);
			return TRUE;
		}
	}
	fclose(fp);
	return FALSE;
}
/*************************************************************
 *	函 数 名 : _rewrite_vppParam
 *	函数功能 : 删除指定地址的旧行，再追加新行
 *************************************************************/
static BOOL _rewrite_vppParam(char *pPath, char *pAddr, char *pNewData)
{
	FILE *fpSrc = NULL;
	FILE *fpDst = NULL;
	char szTmpPath[80];
	char szLine[100];
	char szLineAddr[VPP_ASC_ADDR_LEN + 1];
	if ((NULL == pPath) || (NULL == pAddr) || (NULL == pNewData))
		return FALSE;
	snprintf(szTmpPath, sizeof(szTmpPath), "%s.tmp", pPath);
	fpSrc = fopen(pPath, "r");
	if (NULL == fpSrc)
		return FALSE;
	fpDst = fopen(szTmpPath, "w");
	if (NULL == fpDst)
	{
		fclose(fpSrc);
		return FALSE;
	}
	while (NULL != fgets(szLine, sizeof(szLine), fpSrc))
	{
		_trim_line_end(szLine);
		/* 同地址旧行丢弃 */
		if (_get_line_addr(szLine, szLineAddr)
			&& (0 == strcmp(szLineAddr, pAddr)))
			continue;
		fprintf(fpDst, "%s\n", szLine);
	}
	/* 追加新内容 */
	fputs(pNewData, fpDst);
	fclose(fpSrc);
	fclose(fpDst);
	remove(pPath);
	if (0 != rename(szTmpPath, pPath))
		return FALSE;
	return TRUE;
}
/*************************************************************
 *	函 数 名 : _save_vppParam
 *	函数功能 : 存储VPP参数
 *	处理过程 : 完全相同则跳过；
 *	           地址相同编号不同则删旧增新；
 *	           否则追加
 *************************************************************/
static BOOL _save_vppParam(uint16 mNo, uint8 *pCode, uint8 codeLen)
{
	TFileWrite fwInfo;
	char szData[100];
	char szTmp[13];
	char szPatch[64];
	TSA sa;
	if ((NULL == pCode) || (0 == codeLen))
		return FALSE;
	csg_GetMPAddr(mNo, &sa);
	snprintf(szPatch, sizeof(szPatch), "%s%s/%s",
		FOLDER_DATA_PATH, FOLDER_DATA_NAME, VPP_PARAM_NAME);
	memset(szData, 0, sizeof(szData));
	memset(szTmp, 0, sizeof(szTmp));
	/* 32字节编码 */
	_addString(szData, (char *)pCode, codeLen, sizeof(szData));
	/* 12字节地址 */
	Oct2Str(sa.addr, 6, szTmp, sizeof(szTmp));
	_addString(szData, szTmp, (uint16)strlen(szTmp), sizeof(szData));
	/* 换行 */
	_addString(szData, "\n", 1, sizeof(szData));
	/* 完全相同，直接返回 */
	if (_check_vppParam_exist(szPatch, szData))
		return TRUE;
	/* 地址相同但编号不同：删旧写新 */
	if (_addr_vppParam_exist(szPatch, szTmp))
		return _rewrite_vppParam(szPatch, szTmp, szData);
	/* 新记录，追加 */
	memset(&fwInfo, 0, sizeof(TFileWrite));
	fwInfo.iszName = szPatch;
	fwInfo.ipvBuf = szData;
	fwInfo.idwBufLen = strlen(szData);
	FileAWrite(&fwInfo);
	_vpp_checkChange();
	return TRUE;
}

//参数处理
BOOL ondeal_vppParam(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	switch(dataid)
	{ 
	case 0xE0001231:
		if(len < VPP_LINE_ASC_LEN)
			return FALSE;
		return _save_vppParam(mNo,&pData[14],32);
	}
	return TRUE;
}

//参数读取
/*************************************************************
 *	函 数 名 : _read_vppParam_lines
 *	函数功能 : 从指定行号开始连续读取N行内容
 *	处理过程 : 逐行读取，去\r\n；
 *	           前12字节ASCII地址转6字节十六进制，
 *	           再与后32字节重组为38字节
 *	返 回 值 : 实际读取到的行数
 *	参数说明 : dwStartLine - 起始行号，从1开始
 *	           dwLineCnt   - 需要读取的行数N
 *	           pBuf        - 输出缓冲区，每行固定38字节连续存放
 *	                         缓冲大小建议 >= dwLineCnt * VPP_LINE_LEN
 *************************************************************/
static uint32 _read_vppParam_lines(uint32 dwStartLine, uint32 dwLineCnt, uint8 *pBuf)
{
	FILE *fp = NULL;
	char szPatch[64];
	char szLine[100];
	char szAscAddr[VPP_ASC_ADDR_LEN + 1];
	uint8 byAddr[VPP_HEX_ADDR_LEN];
	uint32 dwCurLine = 0;
	uint32 dwReadCnt = 0;
	uint32 dwLen;
	uint32 dwHexLen;
	uint8 *pDst = NULL;

	if ((NULL == pBuf) || (0 == dwStartLine) || (0 == dwLineCnt))
		return 0;

	memset(pBuf, 0, dwLineCnt * VPP_LINE_LEN);
	snprintf(szPatch, sizeof(szPatch), "%s%s/%s",
		FOLDER_DATA_PATH, FOLDER_DATA_NAME, VPP_PARAM_NAME);

	fp = fopen(szPatch, "r");
	if (NULL == fp)
		return 0;

	while (NULL != fgets(szLine, sizeof(szLine), fp))
	{
		dwCurLine++;
		if (dwCurLine < dwStartLine)
			continue;

		/* 去掉行尾 \r\n */
		dwLen = strlen(szLine);
		while ((dwLen > 0)
			&& ((szLine[dwLen - 1] == '\n') || (szLine[dwLen - 1] == '\r')))
		{
			szLine[dwLen - 1] = '\0';
			dwLen--;
		}

		/* 有效长度不足44字节则跳过该行 */
		if (dwLen < VPP_LINE_ASC_LEN)
			continue;

		/* 后12字节ASCII -> 6字节十六进制 */
		memset(szAscAddr, 0, sizeof(szAscAddr));
		memcpy(szAscAddr, &szLine[VPP_CODE_LEN], VPP_ASC_ADDR_LEN);
		memset(byAddr, 0, sizeof(byAddr));
		dwHexLen = Str2Oct(szAscAddr, byAddr, VPP_HEX_ADDR_LEN);
		if (dwHexLen != VPP_HEX_ADDR_LEN)
			continue;

		/* 重组：32字节内容+6字节地址= 38字节 */
		pDst = pBuf + dwReadCnt * VPP_LINE_LEN;
		memcpy(pDst, szLine , VPP_CODE_LEN);
		memcpy(pDst+VPP_CODE_LEN, byAddr, VPP_HEX_ADDR_LEN);

		dwReadCnt++;
		if (dwReadCnt >= dwLineCnt)
			break;
	}
	
	fclose(fp);
	return dwReadCnt;
}

//设置参数
static BOOL _set_vppParam(uint16 mpno)
{
	TProxyInfo proxy;
	uint32 hash,dataId;
	uint16 len;
	uint32 line,readLine;
	
	//
	memset(&proxy,0,sizeof(TProxyInfo));
	proxy.hData = gVppBase.frameBuf;
	memset(gVppBase.dataBuf,0,sizeof(gVppBase.dataBuf));
	len = 8;//密码和操作者用户均为全0
	//先获取数据
	line = gVppBase.paramStep*VPP_PARAM_UNIT+1;//从第一行开始
	readLine = _read_vppParam_lines(line,VPP_PARAM_UNIT,&gVppBase.dataBuf[len]);
	if(readLine == 0)
		return FALSE;
	len += readLine*VPP_LINE_LEN;
	if(!proxy_mpParam(mpno,&proxy,2,200))//超时时间暂定为2秒
		return TRUE;
	memset(proxy.addr,0x99,6);
	proxy.protocol = 203;
	dataId = 0x02260201 + gVppBase.paramStep;
	if(!make_northFrame(proxy.protocol,proxy.addr,dataId,gVppBase.dataBuf,len,(uint8 *)proxy.hData,&proxy.len))
		return TRUE;
	proxy.taskWord = 0x80;
	if(PROXY_ERR_SUCCESS == proxy_send(&proxy,&hash))
	{//广播不回复，直接删除
		proxy_distory(hash);
	}
	if(readLine < VPP_PARAM_UNIT)
		return FALSE;
	gVppBase.paramStep++;
	return TRUE;
}

static BOOL _deal_vppParam(void)
{
	gVppBase.dealmp = csg_mp_getDiffNcategory(gVppBase.dealmp,VPP_CATEFORY_VPP);
	if(gVppBase.dealmp != 0xFFFF)
	{
		if(_set_vppParam(gVppBase.dealmp))
		{
			gVppBase.paramStep=0;
			gVppBase.dealmp++;
		}
		return FALSE;
	}
	else
		return TRUE;
}

void vpp_daemon(void)
{
	uint32 nowTime = GetMSecs();

	if((gVppBase.vppCodeFlag)
		&&((uint32)(nowTime - gVppBase.lastChengTm) >= 10*1000))
	{
		if(_deal_vppParam())
		{
			gVppBase.vppCodeFlag = 0;
		}
	}
}
#endif


