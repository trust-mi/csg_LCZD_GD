#include "os.h"
#include "usrdos.h"
#include <time.h>
#include <stdio.h>

uint32 FileRead(TFileRead *pR)
{
int fb;

	if ((fb = open(pR->iszName, O_RDONLY)) < 0)
	{
		printf("FileRead open [%s] fail \r\n", pR->iszName);
		return (uint32)-1;
	}
	lseek(fb, (long)(pR->idwOffset), SEEK_SET);
	pR->odwReadLen = (uint32)read(fb, pR->ipvBuf, pR->idwBufLen);
	close(fb);
	return 0;
}

static int _FileLock( int fd )
{
struct flock lock = {0};

	lock.l_whence	= SEEK_SET;
	lock.l_type		= F_WRLCK;
	return fcntl( fd, F_SETLKW, &lock );
}

static int _FileUnlock( int fd )
{
struct flock lock = {0};

	lock.l_whence	= SEEK_SET;
	lock.l_type		= F_UNLCK;
	return fcntl( fd, F_SETLKW, &lock );
}

uint32 FileWrite(TFileWrite *pW)
{
int fb, nRet;
int nWRLen=0;

	if ((fb = open(pW->iszName, O_CREAT|O_WRONLY,0666 )) < 0)
	{
		printf("FileWrite open [%s] fail \r\n ", pW->iszName);
		return (uint32)-1;
	}
	if(_FileLock(fb) < 0)
	{
		close(fb);
		return (uint32)-1;
	}
	if( (nRet=lseek(fb, (long)(pW->idwOffset), SEEK_SET)) < 0 )
	{
		_FileUnlock(fb);
		nRet = close(fb);
		printf("FileWrite [%s] offset[%d]fail \r\n", pW->iszName, (int)pW->idwOffset);
		return (uint32)-1;
	}
	nWRLen = write( fb, pW->ipvBuf, pW->idwBufLen );
	_FileUnlock(fb);
	nRet = close(fb);
	if (nWRLen != (int)pW->idwBufLen)
	{
		printf("FileWrite [%s]file_fail \r\n", pW->iszName);
		return (uint32)-1;
	}
	return 0;
}

uint32 FileCWrite(TFileWrite *pW)
{
	int fb;
	int nWRLen=0;
	
	if ((fb = open(pW->iszName, O_CREAT|O_WRONLY|O_TRUNC,0666 )) < 0)
	{
		printf("FileCWrite open [%s] fail \r\n ", pW->iszName);
		return (uint32)-1;
	}
	if(_FileLock(fb) < 0)
	{
		close(fb);
		return (uint32)-1;
	}
	nWRLen = write( fb, pW->ipvBuf, pW->idwBufLen );
	_FileUnlock(fb);
	close(fb);
	if (nWRLen != (int)pW->idwBufLen)
	{
		printf("FileCWrite [%s]file_fail \r\n", pW->iszName);
		return (uint32)-1;
	}
	return 0;
}

uint32 FileAWrite(TFileWrite *pW)
{
	FILE *fd = NULL;
	uint32 wLen = 0;

	fd = fopen(pW->iszName, "a+");
	if (NULL == fd)
		return wLen;
	wLen = fwrite(pW->ipvBuf, sizeof(char), pW->idwBufLen, fd);
	fclose(fd);
	return wLen;
}

uint32 FileDelete(char * pFileName)
{
	return (uint32)remove( pFileName );
}

BOOL FileGetInfo(char *FileName,TFileInfo *pFI)
{
struct stat st;
struct tm *pTime;

	memset(pFI,0,sizeof(TFileInfo));
	if(stat( FileName, &st) < 0)
		return FALSE;
	pTime = localtime(&st.st_mtime);

	pFI->FileLen	= (uint32)(st.st_size);
	pFI->FileTime.wYear = (uint16)(pTime->tm_year+1900); //1900基准
	pFI->FileTime.Mon	= (uint8)(pTime->tm_mon+1);//0-11
	pFI->FileTime.Day	= (uint8)(pTime->tm_mday);
	pFI->FileTime.Hour	= (uint8)(pTime->tm_hour);
	pFI->FileTime.Min	= (uint8)(pTime->tm_min);
	pFI->FileTime.Sec	= (uint8)(pTime->tm_sec);
	pFI->FileTime.wMSec	= 0;

	return TRUE;
}

BOOL GetFileLen(TGetFileLen *pGFL)
{
char *pFileName=pGFL->iszName;
uint32 *pfilesize=&pGFL->odwLen;
int fd;

	*pfilesize	= 0;
	if((fd=open(pFileName, O_RDONLY,0600)) < 0)
	{
		return FALSE;
	}
	*pfilesize = (uint32)lseek(fd, 0, SEEK_END);
	close(fd);
	return TRUE;
}

uint32 FileRename(char *szOldFileName,char *szNewFileName)
{
	return (uint32)rename( szOldFileName, szNewFileName );
}

BOOL CreateFixed(char *pFileName,uint32 dwFileSize)
{
char *pFill;
uint32 dwSegLen=0x20000;
int fd;
BOOL bRc=TRUE;
	
	if((fd=open(pFileName, O_CREAT|O_WRONLY|O_TRUNC,0600)) < 0)
	{
		return FALSE;
	}
	pFill = (char*)MemAlloc(dwSegLen);
	if(NULL != pFill)
	{
		lseek(fd, 0, SEEK_SET);
		while(dwFileSize)
		{
			if(dwFileSize < dwSegLen)
				dwSegLen = dwFileSize;
			if(write(fd, pFill, dwSegLen) < 0)
			{
				bRc	= FALSE;
				break;				
			}
			dwFileSize -= dwSegLen;
		}
		MemFree(pFill);
	}
	close(fd);	
	return bRc;
}

void GetSoftBuildTime(TTime *pT)
{
char year[5] = {'\0'};
char day[3]  = {'\0'};
char hour[3]  = {'\0'};
char Min[3]  = {'\0'};
char Sec[3]  = {'\0'};

	memcpy(year,&__DATE__[ 7],4);
	pT->wYear	= (uint16)atoi(year);
	if(__DATE__[0] == 'J' && __DATE__[1] == 'a' && __DATE__[2] == 'n')
		pT->Mon	= 1;
	else if(__DATE__[0] == 'F')
		pT->Mon	= 2;
	else if(__DATE__[0] == 'M' && __DATE__[1] == 'a' && __DATE__[2] == 'r')
		pT->Mon	= 3;
	else if(__DATE__[0] == 'A' && __DATE__[1] == 'p')
		pT->Mon	= 4;
	else if(__DATE__[0] == 'M' && __DATE__[1] == 'a' && __DATE__[2] == 'y')
		pT->Mon	= 5;
	else if(__DATE__[0] == 'J' && __DATE__[1] == 'u' && __DATE__[2] == 'n')
		pT->Mon	= 6;
	else if(__DATE__[0] == 'J' && __DATE__[1] == 'u' && __DATE__[2] == 'l')
		pT->Mon	= 7;
	else if(__DATE__[0] == 'A' && __DATE__[1] == 'u')
		pT->Mon	= 8;
	else if(__DATE__[0] == 'S')
		pT->Mon	= 9;
	else if(__DATE__[0] == 'O')
		pT->Mon	= 10;
	else if(__DATE__[0] == 'N')
		pT->Mon	= 11;
	else if(__DATE__[0] == 'D')
		pT->Mon	= 12;
	if(__DATE__[4] >= '0')
		day[0]	= (__DATE__[4]);
	else
		day[0]	= '0';
	day[1]	= (__DATE__[5]);

	pT->Day	= (uint8)atoi(day);
	hour[0]	= __TIME__[0];
	hour[1]	= __TIME__[1];
	pT->Hour= (uint8)atoi(hour);
	Min[0]	= __TIME__[3];
	Min[1]	= __TIME__[4];
	pT->Min	= (uint8)atoi(Min);
	Sec[0]	= __TIME__[6];
	Sec[1]	= __TIME__[7];
	pT->Sec	= (uint8)atoi(Sec);
}

/*************************************************************
*	函 数 名 : mkdirs
*	函数功能 : 逐级创建文件夹
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2020年11月24日
*	返 回 值 : void
*	参数说明 : char *muldir,	//绝对路径
				mode_t mode		//文件属性
*************************************************************/
void mkdirs(char *muldir, mode_t mode)
{
int i, len;
char str[255];

	memset(str,0,255);
	strncpy(str, muldir, 255);
	len = (int)strlen(str);
	for (i = 0; i < len; i++)
	{
		if (str[i] == '/')
		{
			str[i] = '\0';
			if (access(str, 0) != 0)
			{
				mkdir(str, mode);
			}
			str[i] = '/';
		}
	}
	if (len>0 && access(str, 0) != 0)
	{
		mkdir(str, mode);
	}
	return;
}

void CreatAppDir(char *pDir)
{
	DIR *dir;
	
	if(NULL == pDir)
		return;
	dir = opendir(pDir);
	if (NULL == dir)
		mkdirs(pDir, 0755);
	else
		closedir(dir);
}

BOOL FileIsExist(char *pPath)
{
	struct stat st;
	
	if (stat(pPath, &st) < 0)
		return FALSE;
	return TRUE;
}

//获取文件时间
BOOL GetFileAttrTime(char *path,TTime *pTime)
{
#if(MOS_MSVC)
	GetTime(pTime);
	return TRUE;
#else
	struct stat file_stat;
	struct tm time;
	int fd;
	
	fd = stat(path, &file_stat);
	if (0 != fd)
		return FALSE;
	localtime_r(&file_stat.st_mtime, &time);
	pTime->wYear = time.tm_year+1900;
	pTime->Mon = time.tm_mon+1;
	pTime->Day = time.tm_mday;
	pTime->Hour = time.tm_hour;
	pTime->Min = time.tm_min;
	pTime->Sec = time.tm_sec;
	pTime->wMSec = 0;
	return TRUE;
#endif
}
