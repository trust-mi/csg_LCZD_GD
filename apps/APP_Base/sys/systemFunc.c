 ///////////////////////////////////////////////////////////////
//	文 件 名 : systemFunc.c
//	文件功能 : 系统相关功能
//	作    者 : crazy
//	创建时间 : 2025.5.29
//	项目名称 : sys.base
//	操作系统 : CSG
//	备    注 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#if(!MOS_MSVC)
#include <sys/types.h>  // 定义 pid_t、uid_t 等类型（waitpid 依赖）
#include <sys/wait.h>   // for waitpid
#include <ctype.h>      // for isdigit
#include <sys/stat.h> // 用于chmod函数
#include <fcntl.h>
#include <unistd.h>   // 用于文件路径操作
#endif
#include "cJSON.h"
#include "ttuBase.h"
#include "csgFunc.h"

#define COMMAND_TIMEOUT	(90)		//代理指令超时时间

#if(!MOS_MSVC)
static pid_t pid = -1;	//保存子进程的PID
#endif

static char *_makeProductDate(TTime tTime)
{
	cJSON *pRoot = NULL;
	char *p;
	char szTmp[32];

	pRoot = cJSON_CreateObject();
	if(NULL == pRoot)
		return NULL;
	snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02d %02d:%02d:%02d",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
	cJSON_AddStringToObject(pRoot,"product_date",szTmp);
	p = cJSON_Print(pRoot);
	cJSON_Delete(pRoot);
	return p;
}

//创建设备生产日期
void creatProductFile(TTime tTime)
{
	if(FileIsExist(PRODUCT_DATA_PATH))
		return;
	else
	{
		char *p;
		FILE *fp;

		p = _makeProductDate(tTime);
		if(p)
		{
			fp = fopen(PRODUCT_DATA_PATH, "w");
			if(fp)
			{
				fwrite(p,sizeof(uint8),strlen(p),fp);
				fclose(fp);
				//更新只读缺陷
#if(MOS_LINUX)
				chmod(PRODUCT_DATA_PATH, S_IRUSR | S_IRGRP | S_IROTH);
#endif
			}
			cJSON_free(p);
		}
	}
}

static BOOL _parseProductDate(char *pBuf,TTime *tTime)
{
	cJSON *pRoot = NULL;
	cJSON *pItem = NULL;
	BOOL bRc = FALSE;

	if(NULL == pBuf)
		return bRc;
	pRoot = cJSON_Parse(pBuf);
	if(NULL == pRoot)
		return bRc;
	pItem = cJSON_GetObjectItem(pRoot,"product_date");
	if(cJSON_IsString(pItem))
	{
		if(cJson_get_time(pItem->valuestring,tTime))
		{
			bRc = TRUE;
		}
	}
	cJSON_Delete(pRoot);
	return bRc;
}

//获取生产日期
BOOL getProductDate(TTime *tTime)
{
	BOOL bRc = FALSE;

#if(MOS_LINUX)
	if(!FileIsExist(PRODUCT_DATA_PATH))
		return bRc;
	else
	{
		TGetFileLen fileLen;
		TFileRead ReadFile;
		char *pFile = NULL;
		char *pOffset=NULL;

		fileLen.iszName = PRODUCT_DATA_PATH;
		GetFileLen(&fileLen);
		if(fileLen.odwLen)
		{
			pFile = MemAlloc(fileLen.odwLen+1);
			if(NULL == pFile)
				return bRc;
			ReadFile.idwOffset=0;
			ReadFile.idwBufLen = fileLen.odwLen;
			ReadFile.ipvBuf = pFile;
			ReadFile.iszName = PRODUCT_DATA_PATH;
			if(FileRead(&ReadFile) == 0)
			{
				pOffset = strstr(pFile, "{");
				if(_parseProductDate(pOffset,tTime))
					bRc = TRUE;
			}
			MemFree(pFile);
		}
	}
#else
	GetTime(tTime);
	bRc = TRUE;
#endif
	return bRc;
}

#if(!MOS_MSVC)
static pid_t my_popen(const char *command, FILE **out_stream)
{
    int pipe_fd[2];
    pid_t pid;

    // 创建管道
    if (pipe(pipe_fd) == -1)
	{
        perror("pipe");
        return -1;
    }
    // 创建子进程
    pid = fork();
    if (pid == -1)
	{
        perror("fork");
        return -1;
    }
    if (pid == 0)
	{
        // 子进程
		setsid();
        close(pipe_fd[0]);					// 关闭管道读端
        dup2(pipe_fd[1], STDOUT_FILENO);	// 重定向 stdout 到管道写端
        close(pipe_fd[1]);					// 关闭原写端
        // 使用 exec 执行命令
        execl("/bin/sh", "sh", "-c", command, (char *)NULL);
        perror("execl");					// 如果 exec 失败
        exit(1);
    }
    // 父进程
    close(pipe_fd[1]);						// 关闭管道写端
    *out_stream = fdopen(pipe_fd[0], "r");	// 将读端转换为 FILE*
    if (*out_stream == NULL)
	{
        perror("fdopen");
        close(pipe_fd[0]);
        return -1;
    }
    return pid;
}

// 关闭管道和子进程
int my_pclose(FILE *out_stream, pid_t pid)
{
    int status=0;

    if (out_stream)
        fclose(out_stream); // 关闭文件流
    if (pid > 0)
	{
//		app_Trace("pclose wait pid %d",pid);
        // 等待子进程退出
        waitpid(pid, &status, 0);
    }
    return status;
}

static void timeout_handler(int signum)
{
	if (pid != -1)
	{
        // 如果超时，发送 SIGKILL 信号终止子进程
		kill(pid, SIGKILL);
        app_Trace("command timed out and pid %d was killed!",pid);
    }
}
#endif

int shell_command(char *cmd,char *key,char *result,uint32 len)
{
#if(!MOS_MSVC)
    FILE *pipe;
	char buffer[128];
	uint32 rLen,wLen=0;
	int status = -1;
	BOOL bHit = TRUE;

//	app_Trace("cmd is %s key %s",cmd,key);
	CHECKPTR(cmd,-1);
	signal(SIGALRM, timeout_handler);
    alarm(COMMAND_TIMEOUT);

    // 打开管道并执行指令
    pid = my_popen(cmd, &pipe);
    if (pid == -1)
	{
        app_Trace("cmd %s open fail",cmd);
		alarm(0);
        return status;
    }
    // 逐行读取指令输出
	if((result)&&(len))
	{
		while (fgets(buffer, sizeof(buffer), pipe))
		{
			bHit = TRUE;
			rLen = strlen(buffer);
//			app_Trace("%s len %d", buffer,rLen);
			if((wLen+rLen) > len)
				rLen = (len-wLen);
			if(key)
			{
				if(strstr(buffer,key)==NULL)
					bHit = FALSE;
			}
			if(bHit)
			{
				memcpy(&result[wLen],buffer,rLen);
				wLen+=rLen;
				if (key)
					break;
			}
			if(wLen >= len)
				break;
//			os_Sleep(100);
		}
	}
    //关闭管道
    status = my_pclose(pipe,pid);
	//关闭超时
	alarm(0);
//	app_Trace("2 result %d",status);

	if (WIFEXITED(status)) 
	{
		status = WEXITSTATUS(status);
	}
	return status;
#else
	if(result)
		snprintf(result,len,"%s success",cmd);
    return 0;
#endif
}

//系统信息
static void get_cpu_usage(double *user, double *system, double *idle)
{
	FILE *fp;
	char buf[256];
	unsigned long user_time, system_time, idle_time;

	fp = fopen("/proc/stat", "r");
	if (fp == NULL)
	{
		perror("fopen");
		exit(1);
	}

	fgets(buf, sizeof(buf), fp);
	sscanf(buf, "cpu %lu %*u %lu %lu", &user_time, &system_time, &idle_time);

	*user = user_time;
	*system = system_time;
	*idle = idle_time;

	fclose(fp);
}

/*计算CPU 使用率*/
uint16 calculate_cpu_usage(void)
{
#if(!MOS_MSVC)
	double user1, system1, idle1;
	double user2, system2, idle2;
//	double total_time1,total_time2;
	double diff_user,diff_system,diff_idle,total_diff;

	get_cpu_usage(&user1, &system1, &idle1);

	usleep(500 * 1000);

	get_cpu_usage(&user2, &system2, &idle2);

	// 计算 CPU 使用率
//	total_time1 = user1 + system1 + idle1;
//	total_time2 = user2 + system2 + idle2;

	diff_user = user2 - user1;
	diff_system = system2 - system1;
	diff_idle = idle2 - idle1;

	total_diff = diff_user + diff_system + diff_idle;

	if(total_diff)
		return (uint16)(10000 * (diff_user + diff_system) / total_diff);
	else
		return 0;
#else
	return 0;
#endif
}

//获取内存大小
uint32 get_memory_size(void)
{
#if(!MOS_MSVC)
	FILE *fp;
	char buffer[256];
	uint32 total_mem=0;

	fp = fopen("/proc/meminfo", "r");
	if (!fp)
		return 0;
	while (fgets(buffer, sizeof(buffer), fp))
	{
		if (strncmp(buffer, "MemTotal:", 9) == 0)
		{
			sscanf(buffer, "MemTotal: %u kB", &total_mem);
			break;
		}
	}
	fclose(fp);
	return total_mem;
#else
	return 0;
#endif
}

/*计算 内存 使用率*/
uint16 calculate_memory_usage(uint32 *mem)
{
#if(!MOS_MSVC)
	FILE *fp;
	char buffer[256];
	long total_mem, free_mem;

	fp = fopen("/proc/meminfo", "r");
	if (!fp)
		return 0;
	while (fgets(buffer, sizeof(buffer), fp))
	{
		if (strncmp(buffer, "MemTotal:", 9) == 0)
			sscanf(buffer, "MemTotal: %ld kB", &total_mem);
		else if (strncmp(buffer, "MemFree:", 8) == 0)
		{
			sscanf(buffer, "MemFree: %ld kB", &free_mem);
			break;
		}
	}
	fclose(fp);
	if(mem)
		*mem = (uint32)((total_mem - free_mem)/1024);
	if(total_mem)
		return (uint16)((double)(total_mem - free_mem) / total_mem * 10000);
	else
		return 0;
#else
	return 0;
#endif
}

static void parse_line(const char *line, unsigned long *total,
					   unsigned long *used, unsigned long *available)
{
	char device[64];
	unsigned long size, used_kb, avail_kb;
	int usage_percent;
	char mount_point[128];

	// Parse the line using sscanf
	if (sscanf(line, "%63s %luK %luK %luK %d%% %127s", device, &size,
		&used_kb, &avail_kb, &usage_percent, mount_point) == 6)
	{
		*total += size;
		*used += used_kb;
		*available += avail_kb;
	}
}

/*计算 磁盘 使用率*/
uint16 calculate_disk_usage(uint32 *flash)
{
#if(!MOS_MSVC)
	FILE *fp;
	char line[1024];
	unsigned long total_size = 0, total_used = 0, total_available = 0;

	fp = popen("df -h -Bk | grep mmcblk", "r");
	if (fp == NULL)
		return 0;

	while (fgets(line, sizeof(line), fp) != NULL)
		parse_line(line, &total_size, &total_used, &total_available);

	pclose(fp);
	if(flash)
		*flash = (uint32)(total_used/1024);
	return (uint16)(((double)total_used / total_size) * 10000);
#else
	return 0;
#endif
}

/* 获取CPU温度 */
int get_cpu_temp(void)
{
#if (!MOS_MSVC)
	FILE *fp;
	char buf[256];
	int temp;

	fp = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
	if (fp == NULL)
		return 0;

	fgets(buf, sizeof(buf), fp);
	sscanf(buf, "%d", &temp);
	fclose(fp);
	return temp / 100;
#else
	return 0;
#endif
}

#if (!MOS_MSVC)
static pid_t find_pid_by_name(char *name)
{
    struct dirent *entry;
    DIR *dir;
    char cmdLine[128];
	char path[64];
	FILE *fp ;
	char *baseName=NULL;
	char *p=NULL;
	pid_t pid = -1,appPid = -1;
	uint32 len;
	BOOL bHit = FALSE;

    if (!(dir = opendir("/proc")))
	{
        perror("opendir failed");
        return -1;
    }

    while ((entry = readdir(dir)) != NULL)
	{
        if (entry->d_type == DT_DIR && isdigit((unsigned char)entry->d_name[0]))
		{
            pid = atoi(entry->d_name);
			if(pid == 0)
				continue;
            snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);

            fp = fopen(path, "r");
            if (!fp)
				continue;
			memset(cmdLine,0,sizeof(cmdLine));
			len = fread(cmdLine,1, sizeof(cmdLine), fp);
            if (len != 0)
			{
				if(strcmp(cmdLine,"/bin/sh") == 0)
					cmdLine[7] =' ';
				baseName = strrchr(cmdLine, '/');
				baseName = (baseName ? baseName + 1 : cmdLine);

	            if (strcmp(baseName, name) == 0)
					bHit = TRUE;
				else
				{
					p = strstr(baseName,name);
					if(p)
					{
						if(strlen(baseName)==(strlen(name)+5))//5=.main
						{
							if(strstr(baseName,".main"))
								bHit = TRUE;
						}
					}
				}
				if(bHit)
				{
					appPid = pid;
					fclose(fp);
					break;
				}
            }
            fclose(fp);
        }
    }
    closedir(dir);
    return appPid;
}

static uint32 extract_num(const char *str)
{
	uint32 i,num;

	num = strlen(str);
	for (i=0;i<num;i++)
	{
		if((str[i] >='0')&&(str[i]<='9'))
			break;
	}
	if(i>=num)
		return 0;
	return (uint32)atoi(&str[i]);
}

// 获取内存使用（单位：KB）
static uint32 get_appMemory_usage(pid_t pid)
{
	FILE *fp;
    char tmp[128];
	uint32 vm_rss = 0;
	char *p;

    snprintf(tmp, sizeof(tmp), "/proc/%d/status", pid);
    fp = fopen(tmp, "r");
    if (!fp)
		return 0;
    while (fgets(tmp, sizeof(tmp), fp))
	{
		p = strstr(tmp, "VmRSS:");
        if (p)
		{
			vm_rss = extract_num(p);
            break;
        }
    }
    fclose(fp);
    return vm_rss; // 返回单位为KB
}

static uint16 get_appCpu_usage(pid_t pid)
{
	float cpu_usage=0.001;
    char cmd[64];
	char line[256];
	char tmp[12];
	FILE *fp;

    snprintf(cmd,sizeof(cmd), "top -n 1 -p %d -b", pid);  // -b 启用批处理模式
    fp = popen(cmd, "r");
    if (!fp)
		return 0;
	snprintf(tmp,sizeof(tmp),"%d",pid);
    while (fgets(line, sizeof(line), fp))
	{
		if(strstr(line,tmp))
		{// 检查目标 PID 行
//			printf("%s",line);
#ifdef SOFTWARE_PLAT_EULER
			// 示例输出行：PID  USER PR NI VIRT    RES				%CPU  %MEM  TIME+ COMMAND
			//			   2745 root 20 0  465308  10752   5428 S   0.0   0.7   0:42.88 sys.dbc
            sscanf(line, "%*d %*s %*s %*s %*s %*s %*s %*s %f", &cpu_usage);
#else
			// 示例输出行：PID  USER PR NI VIRT  RES  %CPU %MEM TIME+ COMMAND
			//			   2413 root 20 0  12.9m 3.3m 0.0  0.3  6:35.30 S sys.dncomm
            sscanf(line, "%*d %*s %*s %*s %*s %*s %f", &cpu_usage);
#endif
            break;
        }
    }
    pclose(fp);
    return (uint16)(cpu_usage*100);
}
#endif

BOOL get_app_sysInfo(char *name,uint16 *cpu,uint32 *mem)
{
#if(!MOS_MSVC)
	pid_t pid = find_pid_by_name(name);

	if(pid >= 0)
	{
		*cpu = get_appCpu_usage(pid);
		*mem = get_appMemory_usage(pid);

//		printf("app %s pid %d cpu rate: %d mem use: %d\n",name,pid,*cpu, *mem);
		return TRUE;
	}
#endif
	return FALSE;
}

//压缩文件夹
static int compress_folder(uint8 type,char *file)
{
	char cmd[128];

	if(type == 0)
		snprintf(cmd,sizeof(cmd),"tar -czf %s --exclude='log' /data0/ ",file);
	else if(type == 2)
		snprintf(cmd,sizeof(cmd),"tar -czf %s %s",file,FOLDER_WAVE_PATH);
	else
		snprintf(cmd,sizeof(cmd),"tar -czf %s /data0/log/",file);
	return shell_command(cmd,NULL,NULL,0);
}

//usb数据拷贝
int deal_usb_data(uint8 type)
{
	char usbPath[32];
	char src[128];
	uint32 terAddr[2];
	TTime tTime;
	char *p=NULL;

	GetTime(&tTime);
	memset(usbPath,0,sizeof(usbPath));
	if(shell_command("mount | grep /run/media/sd | head -1 | awk '{print $3}'",NULL,usbPath,sizeof(usbPath)) == 0)
	{
		if(strlen(usbPath) == 0)
			return -1;
		p = strstr(usbPath,"\n");
		if(p)
		{//去掉换行
			usbPath[p-usbPath] = '\0';
		}
		if (!sys_TerminalAddrRead(&terAddr[0],&terAddr[1]))
			memset(terAddr,0,sizeof(terAddr));
		snprintf(src,sizeof(src),"%s/%06X%06X/",usbPath,terAddr[0],terAddr[1]);
		CreatAppDir(src);
		if(type == 0)
			snprintf(src,sizeof(src),"%s/%06X%06X/%04d%02d%02d%02d%02d%02d_data.tar.gz",usbPath,terAddr[0],terAddr[1],tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
		else if(type == 2)
			snprintf(src,sizeof(src),"%s/%06X%06X/%04d%02d%02d%02d%02d%02d_lubo.tar.gz",usbPath,terAddr[0],terAddr[1],tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
		else 
			snprintf(src,sizeof(src),"%s/%06X%06X/%04d%02d%02d%02d%02d%02d_log.tar.gz",usbPath,terAddr[0],terAddr[1],tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
		return compress_folder(type,src);
	}
	else
		return -1;
}

int delete_patchFile(char *patch)
{
#if(MOS_LINUX)
	DIR *dir;
    struct dirent *entry;
    struct stat file_stat;
    char file_path[PATH_MAX];  // 存储文件完整路径
	
    // 打开目录
    dir = opendir(patch);
    if (dir == NULL) 
        return -1; 
    // 遍历目录中的每个条目
    while ((entry = readdir(dir)) != NULL) 
	{
        // 跳过 . 和 .. 目录
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) 
            continue;
		
        // 拼接文件完整路径
        snprintf(file_path, sizeof(file_path), "%s/%s", patch, entry->d_name);
		
        // 获取文件属性
        if (stat(file_path, &file_stat) == -1)
            continue;
		
        // 判断是否为普通文件
        if (S_ISREG(file_stat.st_mode))
		{
            // 删除文件
            if (unlink(file_path) != 0) 
			{
                printf("删除文件%s失败\n",file_path);
            }
        } 
		else 
		{
            // 如果是目录，仅提示（如需递归删除子目录，可在此处扩展逻辑）
        }
    }
    // 关闭目录
    closedir(dir);
#endif
    return 0;
}

BOOL deal_usb_patch(char *patch,uint32 len)
{
	char *p=NULL;
	
	if((patch == NULL)||(len == 0))
		return FALSE;
	memset(patch,0,len);
	if(shell_command("mount | grep /run/media/sd | head -1 | awk '{print $3}'",NULL,patch,len) == 0)
	{
		if(strlen(patch) == 0)
			return FALSE;
		p = strstr(patch,"\n");
		if(p)
		{//去掉换行
			patch[p-patch] = '\0';
		}
		return TRUE;
	}
	return FALSE;
}

uint8 check_ip_format(char *ip_str) 
{
#if(MOS_LINUX)
	const char *p = ip_str;
	struct in_addr ipv4_addr;
	struct in6_addr ipv6_addr;

    // 空指针/空字符串直接返回非法
	if (ip_str == NULL || *ip_str == '\0' || strlen(ip_str) > 45) 
	{
        return 0;
    }

    // ========== 第一步：尝试用系统 API 校验（最权威） ==========
	// 校验 IPv4
	if (inet_pton(AF_INET, ip_str, &ipv4_addr) == 1) 
	{
		return 4;
	}

    // 校验 IPv6
    if (inet_pton(AF_INET6, ip_str, &ipv6_addr) == 1) 
	{
		return 6;
	}

    // ==========  第二步：手动兜底校验（应对特殊环境，仅API失败时触发）==========
    // --------------------- 手动校验IPv4 ---------------------
	{
		int dot_count = 0;
		int segment = 0;
		int digit_count = 0;
		int is_ipv4_candidate = 1;

		while (*p != '\0' && is_ipv4_candidate) 
		{
			if (isdigit(*p)) 
			{
				// 数字：累加段值，检查是否超过 255
				segment = segment * 10 + (*p - '0');
				digit_count++;
				// 段值超过 255 或前导零（如 012、00）均非法
				if (segment > 255 /*|| (digit_count > 1 && segment < 10)*/) 
				{
					is_ipv4_candidate = 0;
					break;
				}
			} 
			else if (*p == '.') 
			{
				// 点分隔符：检查段数、重置段值
				dot_count++;
				if (dot_count > 3 || digit_count == 0) 
				{  // 超过 3 个点/空段（如 192..168.1）
					is_ipv4_candidate = 0;
					break;
				}
				segment = 0;
				digit_count = 0;
			} 
			else 
			{
				// 非数字/非点：排除 IPv4
				is_ipv4_candidate = 0;
				break;
			}
			p++;
		}
		// 最终检查：恰好 3 个点，最后一段有数字且合法
		if (is_ipv4_candidate && dot_count == 3 && digit_count > 0) 
		{
			return 4;
		}
	}

	// --------------------- 手动校验IPv6（核心修复） ---------------------
	{
		int is_ipv6_candidate = 1;
		int colon_count = 0;
		int double_colon = 0;
		int hex_count = 0;
		int segment_count = 0;  // 实际非空段数
		int has_ipv4_suffix = 0;
		char temp_buf[46] = {0};

		strncpy(temp_buf, ip_str, sizeof(temp_buf)-1);
		p = temp_buf;

		while (*p != '\0' && is_ipv6_candidate) 
		{
			if (isxdigit(*p)) 
			{
				hex_count++;
				if (hex_count > 4) 
				{
					is_ipv6_candidate = 0;
					break;
				}
				p++;
			} 
			else if (*p == ':') 
			{
				// 统计非空段数（当前段有字符）
				if (hex_count > 0) 
				{
					segment_count++;
					hex_count = 0;
				}
				colon_count++;
				// 处理连续冒号
				if (*(p+1) == ':') 
				{
					double_colon++;
					if (double_colon > 1) 
					{
						is_ipv6_candidate = 0;
						break;
					}
					colon_count++;
					p++;
				}
				p++;
			} 
			else if (*p == '.') 
			{
				char *ipv4_part;

				// 内嵌 IPv4：仅允许最后一段，且当前段有16进制字符（如 ::ffff:192.168.1.1）
				if (segment_count > 6)  // IPv6 段数已超6，无法内嵌 IPv4
				{
					is_ipv6_candidate = 0;
					break;
				}
				has_ipv4_suffix = 1;
				ipv4_part = (char*)(p - hex_count);
				if (inet_pton(AF_INET, ipv4_part, &ipv4_addr) != 1) 
				{
					is_ipv6_candidate = 0;
					break;
				}
				segment_count++;  // IPv4 段算1段
				// 内嵌 IPv4 后无后续字符
				while (*p != '\0') p++;
			} 
			else 
			{
				is_ipv6_candidate = 0;
				break;
			}
		}

		// 处理末尾非空段
		if (hex_count > 0) 
		{
			segment_count++;
		}

		// 处理末尾冒号（单个冒号非法）
		if (is_ipv6_candidate && *(p-1) == ':' && *(p-2) != ':') 
		{
			is_ipv6_candidate = 0;
		}

		// 计算压缩段补充数
		int add_segment = 0;
		if (double_colon == 1) 
		{
			add_segment = 8 - segment_count;
		}

		// 最终 IPv6 校验条件
		if (is_ipv6_candidate) 
		{
			if (has_ipv4_suffix) 
			{
				// 内嵌 IPv4：总段数=7（6个IPv6段+1个IPv4段），允许1个压缩段
				is_ipv6_candidate = (segment_count + (double_colon ? add_segment : 0) == 7) && double_colon <=1;
			} 
			else 
			{
				// 纯 IPv6：总段数=8（含压缩段）
				is_ipv6_candidate = (double_colon == 0 && segment_count ==8) || 
									(double_colon ==1 && add_segment >=0 && (segment_count + add_segment) ==8);
			}
		}
		
        if (is_ipv6_candidate) 
        {
            return 6;
        }
    }
#endif
    // 所有校验失败：非法格式
    return 0;
}


BOOL check_usb_insert(void)
{
#if(!MOS_MSVC)
	struct stat file_stat;

    if (stat("/dev/sda", &file_stat) != -1)
        return TRUE;
#endif
	return FALSE;
}

//U盘是否挂载成功
BOOL check_usb_mount(void)
{
#if(!MOS_MSVC)
	DIR *pDir = NULL;
	char str[64]={0};

	strcpy(str,"/run/media/sda");
	pDir = opendir(str);
	if (pDir == NULL)
	{
		strcpy(str,"/run/media/sda1");
		pDir = opendir(str);
	}
	if (pDir)
	{
		closedir(pDir);
		return TRUE;
	}
#endif
	return FALSE;
}

#ifndef SOFTWARE_PLAT_EULER

static int execute_iptables_cmd(const char *cmd) 
{
#if(MOS_LINUX)
    int ret = system(cmd);
    // system返回值是waitpid的状态，需要解析出命令的实际退出码
    if (ret == -1) 
	{
        perror("Failed to execute iptables command");
        return -1; // 命令执行失败（如fork失败）
    }
    // WIFEXITED：判断子进程是否正常退出
    if (WIFEXITED(ret)) 
	{
        return WEXITSTATUS(ret); // 返回命令的实际退出码（0=成功，非0=失败）
    }
    return -2; // 子进程异常退出（如被信号终止）
#else
	return 0;
#endif
}

//确保本地回环(lo)的1883端口流量始终被允许，且规则位于链首 这是保证本地连接不断开的关键
static int _mqtt_local_rule(void) 
{
	// 1. 先检查规则是否已存在
    int rule_exists = execute_iptables_cmd("iptables -C INPUT -i lo -p tcp --dport 1883 -j ACCEPT 2>/dev/null");
   
	if (rule_exists == 1) 
	{ // 规则不存在（退出码1）
        // 插入规则到INPUT链第1位，保证最高优先级
        int add_ret = execute_iptables_cmd("iptables -I INPUT 1 -i lo -p tcp --dport 1883 -j ACCEPT");

        printf("Adding rule: Accept localhost traffic on port 1883 (insert to position 1)\n");
        if (add_ret != 0) 
		{
            fprintf(stderr, "Error: Failed to add localhost accept rule for port 1883\n");
            return -1;
        }
    } 
	else if (rule_exists == 0) 
	{ // 规则已存在
        printf("Rule for accepting localhost traffic on port 1883 already exists.\n");
    } 
	else 
	{ // 命令执行异常
        fprintf(stderr, "Error: Failed to check localhost rule status\n");
        return -1;
    }
    return 0;
}

//允许所有
static int _mqtt_allowAll(void) 
{
	int drop_exists;

	printf("Configuring: Allow ALL external access to port 1883\n");
       
    // 第一步：清理旧规则（避免重复添加ACCEPT/DROP规则）
    // 删除可能存在的ACCEPT规则
    execute_iptables_cmd("iptables -D INPUT -p tcp --dport 1883 -j ACCEPT 2>/dev/null");
    // 删除可能存在的DROP规则（核心：放行外部访问）
    execute_iptables_cmd("iptables -D INPUT -p tcp --dport 1883 -j DROP 2>/dev/null");
    
    // 第二步：验证是否成功删除DROP规则（INPUT默认策略为ACCEPT，无需额外加ACCEPT）
    drop_exists = execute_iptables_cmd("iptables -C INPUT -p tcp --dport 1883 -j DROP 2>/dev/null");
    if (drop_exists == 1) 
	{ // DROP规则不存在，说明放行成功
        printf("Success: All external traffic on port 1883 is now allowed.\n");
        return 0;
    } 
	else 
	{
        fprintf(stderr, "Error: Failed to allow all traffic on port 1883\n");
        return -1;
    }
	
//     printf("Configuring: Allow ALL access to port 1883\n");
// 	// 然后，在链中插入允许所有IP访问的规则（例如放在第2位）
// 	// 使用-I而非-A，以便精确控制规则位置
//     if (system("iptables -I INPUT 2 -p tcp --dport 1883 -j ACCEPT") == 0)
// 	{
//         printf("Success: Added rule to ACCEPT all traffic on port 1883.\n");
//         return 0;
//     }
//     return -1;
}

//只允许本地
static int _mqtt_localOnly(void) 
{
	int drop_ret;

	printf("Configuring: Allow ONLY localhost access to port 1883, drop external traffic.\n");
    // 第一步：清理旧的拒绝规则（避免重复添加）
    execute_iptables_cmd("iptables -D INPUT -p tcp --dport 1883 -j DROP 2>/dev/null");
    execute_iptables_cmd("iptables -D INPUT -p tcp --dport 1883 -j REJECT 2>/dev/null"); // 兼容清理旧REJECT规则
    
    // 第二步：插入DROP规则到第2位（本地规则在第1位，优先放行）
    drop_ret = execute_iptables_cmd("iptables -I INPUT 2 -p tcp --dport 1883 -j DROP");
    if (drop_ret == 0) 
	{
        printf("Success: Added rule to DROP external traffic on port 1883 (localhost still allowed).\n");
        return 0;
    } 
	else 
	{
        fprintf(stderr, "Error: Failed to add DROP rule for external traffic on port 1883\n");
        return -1;
    }
}

static void _save_iptable(void)
{//保存规则
#ifdef SOFTWARE_PLAT_EULER
//	system("iptables-save > /etc/sysconfig/iptables");
#else
	
#endif
}
#endif
//0-ssh 1-MQTT,2-端口
BOOL sysCtrl_port(uint8 type,uint16 port,BOOL bStart)
{
#if(!MOS_MSVC)
	char cmd[128];

	if(type == SER_MONITOR_SSH)
	{
#ifdef SOFTWARE_PLAT_EULER
		snprintf(cmd,sizeof(cmd),"policy_ctrl %s ssh",bStart?"start":"stop");
		system(cmd);
		snprintf(cmd,sizeof(cmd),"policy_ctrl %s ssh",bStart?"enable":"disable");
		system(cmd);
#else
		snprintf(cmd,sizeof(cmd),"systemctl %s sshd",bStart?"start":"stop");
		system(cmd);
		snprintf(cmd,sizeof(cmd),"systemctl %s sshd",bStart?"enable":"disable");
		system(cmd);
#endif
		return TRUE;
	}
	else if(type == SER_MONITOR_MQTT)
	{//MQTT
#ifdef SOFTWARE_PLAT_EULER
		if(bStart)
			snprintf(cmd,sizeof(cmd),"policy_ctrl enable mqtt-ex");
		else
			snprintf(cmd,sizeof(cmd),"policy_ctrl disable mqtt-ex");
		system(cmd);
#else
		if(_mqtt_local_rule()==0)
		{//先检查本地ruler是否满足
			int iRc;

			if(bStart)
				iRc = _mqtt_allowAll();
			else
				iRc = _mqtt_localOnly();
			if(iRc == 0)
			{
				_save_iptable();
				return TRUE;
			}
		}
#endif
	}
	else if(type == SER_MONITOR_MAX)
	{//其他端口
#ifdef SOFTWARE_PLAT_EULER
		snprintf(cmd,sizeof(cmd),"policy_ctrl %s port --port=%d",bStart?"enable":"disable",port);
		system(cmd);
#else
	#if 0 //T7没有telnet 服务
		if(port == 23)
		{
			snprintf(cmd,sizeof(cmd),"systemctl %s telnet.socket",bStart?"start":"stop");
			system(cmd);
			snprintf(cmd,sizeof(cmd),"systemctl %s telnet.socket",bStart?"enable":"disable");
			system(cmd);
		}
	#endif
#endif
	}
#endif
	return FALSE;
}


#define IOT_CER_PATH "/PowerHarmony/SMC/sec/"

BOOL check_cerFileExit(void)
{
	if(!FileIsExist(IOT_CER_PATH"activation.json"))
		return FALSE;
	if(!FileIsExist(IOT_CER_PATH"chain-ca.crt"))
		return FALSE;
	if(!FileIsExist(IOT_CER_PATH"client_enc.crt"))
		return FALSE;
	if(!FileIsExist(IOT_CER_PATH"client_enc.key"))
		return FALSE;
	if(!FileIsExist(IOT_CER_PATH"client_sign.crt"))
		return FALSE;
	if(!FileIsExist(IOT_CER_PATH"client_sign.key"))
		return FALSE;
	return TRUE;
}

//初始化以太网mac--从当前随机的mac中获取
static BOOL _get_mac_now(uint8 eth,char *mac,uint8 len)
{
    TFileRead ReadFile;
	char szTmp[64];
	
	snprintf(szTmp,sizeof(szTmp),"/sys/class/net/eth%d/address",eth);
    ReadFile.idwOffset=0;
	ReadFile.idwBufLen = len-1;
	ReadFile.ipvBuf = mac;
	ReadFile.iszName = szTmp;
    if(FileRead(&ReadFile) == 0)
	{
		return TRUE;
	}
	return FALSE;
}

//设置mac地址
static void _set_netMac(uint8 eth,uint8 *macAddr)
{
	TFileWrite WriteFile;
	TFileRead ReadFile;
    char network[256];
	char setwork[300];
	char szTmp[64];
	char mac[18];
#ifdef SOFTWARE_PLAT_EULER
	const char *key = "MACAddress=";
#else
	const char *key = "hwaddress ether ";
#endif
	char *p=NULL;
	uint8 flag = 0;

	//获取mac地址
	memset(mac,0,sizeof(mac));
	if(NULL == macAddr)
	{
		char *newLine = NULL;

		_get_mac_now(eth,mac,sizeof(mac));
		newLine = strstr(mac,"\n");
		if(newLine)
			*newLine='\0';
	}
	else
		snprintf(mac,sizeof(mac),"%02x:%02x:%02x:%02x:%02x:%02x",macAddr[0],macAddr[1],	macAddr[2],macAddr[3],macAddr[4],macAddr[5]);
	//检查mac地址
	memset(network,0,sizeof(network));
#ifdef SOFTWARE_PLAT_EULER
	snprintf(szTmp,sizeof(szTmp),"/etc/systemd/network/eth%d.network",eth);
#else
	snprintf(szTmp,sizeof(szTmp),"/etc/network/interfaces.d/eth%d",eth);
#endif
    ReadFile.idwOffset=0;
	ReadFile.idwBufLen = sizeof(network)-1;
	ReadFile.ipvBuf = network;
	ReadFile.iszName = szTmp;
    if(FileRead(&ReadFile) == 0)
    {
		if(strstr(network,key))
		{
			if(strstr(network,mac))
			{
				printf("system eth%d mac is ok \n",eth);
				return ;
			}
			flag = 1;
		}
    }
	else
		return ;
	memset(setwork,0,sizeof(setwork));
	memcpy(setwork,network,strlen(network));
	p = strstr(setwork,key);
	if((flag == 0)||(NULL == p))
	{//添加mac
#ifdef SOFTWARE_PLAT_EULER
		snprintf(setwork,sizeof(setwork),"%s\n[Link]\nMACAddress=%s\n",network,mac);
#else
		snprintf(setwork,sizeof(setwork),"%s\nhwaddress ether %s\n",network,mac);
#endif
	}
	else
	{
		p += strlen(key);
		memcpy(p,mac,17);
		p[17] = '\0';
	}
    WriteFile.idwBufLen = strlen(setwork);
	WriteFile.idwOffset=0;
	WriteFile.ipvBuf = setwork;
	WriteFile.iszName = szTmp;
	FileCWrite(&WriteFile);
	app_Trace("set eth%d mac %s",eth,mac);
}

BOOL ondeal_netMac(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	uint8 i,macAddr[6];

	if(0 != mNo)
		return FALSE;
	if(pData[0] == 0)
	{
		_set_netMac(0,NULL);
		_set_netMac(1,NULL);
	}
	else if(pData[0] == 1)
	{
		memcpy(macAddr,&pData[1],6);
		InvertBuf(6,macAddr);
		_set_netMac(0,macAddr);
		_set_netMac(1,NULL);
	}
	else if(pData[0] == 2)
	{
		for (i=0;i<2;i++)
		{
			memcpy(macAddr,&pData[1+6*i],6);
			InvertBuf(6,macAddr);
			_set_netMac(i,macAddr);
		}
	}
	return TRUE;
}

static void _switch_province(uint32 *province,char *name,uint8 len,BOOL b12)
{
	if(b12)
	{
		switch(*province)
		{
		case MAR_GUANG_DONG:	snprintf(name,len,"GUANGDONG");	break;
		case MAR_SHEN_ZHEN:		snprintf(name,len,"SHENZHEN");	break;
		case MAR_GUANG_ZHOU:	snprintf(name,len,"GUANGZHOU");	break;
		case MAR_GUANG_XI:		snprintf(name,len,"GUANGXI");	break;
		case MAR_HAI_NAN:		snprintf(name,len,"HAINAN");	break;
		case MAR_YUN_NAN:		snprintf(name,len,"YUNNAN");	break;
		case MAR_GUI_ZHOU:		snprintf(name,len,"GUIZHOU");	break;
		default:				snprintf(name,len,"STANDARD");	break;
		}
	}
	else
	{
		if(strcmp(name,"GUANGDONG") == 0)
			*province = MAR_GUANG_DONG;
		else if(strcmp(name,"SHENZHEN") == 0)
			*province = MAR_SHEN_ZHEN;
		else if(strcmp(name,"GUANGXI") == 0)
			*province = MAR_GUANG_XI;
		else if(strcmp(name,"HAINAN") == 0)
			*province = MAR_HAI_NAN;
		else if(strcmp(name,"YUNNAN") == 0)
			*province = MAR_YUN_NAN;
		else if(strcmp(name,"GUIZHOU") == 0)
			*province = MAR_GUI_ZHOU;
		else if(strcmp(name,"GUANGZHOU") == 0)
			*province = MAR_GUANG_ZHOU;
		else
			*province = MAR_STANDARD;
	}
}

static void _switch_termType(uint32 *termType,char *name,uint8 len,BOOL b12)
{
	if(b12)
	{
		switch(*termType)
		{
		case APP_STTU:	snprintf(name,len,"STTU12");	break;
		case APP_FK:	snprintf(name,len,"MT11");	break;
		case APP_JZQ:	
		default:		snprintf(name,len,"MT12");	break;
		}
	}
	else
	{
		if(strcmp(name,"STTU12") == 0)
			*termType = APP_STTU;
		else if(strcmp(name,"MT11") == 0)
			*termType = APP_FK;
		else
			*termType = APP_JZQ;
	}
}

static void _switch_factory(uint32 *factory,char *name,uint8 len,BOOL b12)
{
	if(b12)
	{
		switch(*factory)
		{
		case FACTORY_NAME_JH:	snprintf(name,len,"HZJH");	break;
		case FACTORY_NAME_WSD:	
		default:				snprintf(name,len,"DWSD");	break;
		}
	}
	else
	{
		if(strcmp(name,"HZJH") == 0)
			*factory = FACTORY_NAME_JH;
		else
			*factory = FACTORY_NAME_WSD;
	}
}

static void _switch_platform(uint32 *platform,char *name,uint8 len,BOOL b12)
{
	if(b12)
	{
		switch(*platform)
		{
		case HT_DF6203_D9_V1:	snprintf(name,len,"D9");	break;
		case HT_DF6203_T7_V1:	
		default:				snprintf(name,len,"T7");	break;
		}
	}
	else
	{
		if(strcmp(name,"D9") == 0)
			*platform = HT_DF6203_D9_V1;
		else
			*platform = HT_DF6203_T7_V1;
	}
}

static void _switch_os(uint32 *os,char *name,uint8 len,BOOL b12)
{
	if(b12)
	{
		switch(*os)
		{
		case SYSOS_LINUX:	snprintf(name,len,"LINUX");	break;
		case SYSOS_SILU:	snprintf(name,len,"SILU");	break;
		case SYSOS_EULER:	
		default:			snprintf(name,len,"EULER");	break;
		}
	}
	else
	{
		if(strcmp(name,"LINUX") == 0)
			*os = SYSOS_LINUX;
		else if(strcmp(name,"SILU") == 0)
			*os = SYSOS_SILU;
		else
			*os = SYSOS_EULER;
	}
}

BOOL updata_terCfg()
{
	cJSON *pRoot;
	char *p = NULL;
	BOOL bRc = FALSE;
	TFileWrite FW = { 0 };
	char szTmp[13];
	char main_path[64];
	uint32 tmp;

	pRoot = cJSON_CreateObject();
	if (NULL == pRoot)
		return FALSE;
	//省
	tmp = MUSER;
	_switch_province(&tmp,szTmp,13,TRUE);
	cJSON_AddStringToObject(pRoot,"province",szTmp);
	//市
	cJSON_AddStringToObject(pRoot,"city","");
	//终端类型
	tmp = APP_SEL;
	_switch_termType(&tmp,szTmp,13,TRUE);
	cJSON_AddStringToObject(pRoot,"termType",szTmp);
	//用户
	tmp = FACTORY_NAME_CODE;
	_switch_factory(&tmp,szTmp,13,TRUE);
	cJSON_AddStringToObject(pRoot,"factory",szTmp);

	//软件平台
	tmp = MT_HARDTYPE;
	_switch_platform(&tmp,szTmp,13,TRUE);
	cJSON_AddStringToObject(pRoot,"platform",szTmp);

	//操作系统
	tmp = SYSOS_TYPE;
	_switch_os(&tmp,szTmp,13,TRUE);
	cJSON_AddStringToObject(pRoot,"os",szTmp);
	p = cJSON_Print(pRoot);
	if (p)
	{
		snprintf(main_path,sizeof(main_path),"%s%s",get_terCfg_patch(TRUE),TERMINAL_USER_NAME);
		FW.idwBufLen = strlen(p);
		FW.ipvBuf = p;
		FW.idwOffset = 0;
		FW.iszName = main_path;
		FileCWrite(&FW);
		cJSON_free(p);
		bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}

void fresh_terCfg(void)
{
	cJSON *pRoot,*pPro,*pTer,*pFact,*pPlat,*pOs;
	char path[128];
	BOOL bUpdata = FALSE;
	uint32 tmp;

	check_file_back(FALSE,TERMINAL_USER_NAME); //先检查配置文件
	snprintf(path,sizeof(path),"%s%s",get_terCfg_patch(TRUE),TERMINAL_USER_NAME);
	pRoot = (cJSON *)pGet_json_file(path);
	if(NULL == pRoot)
		bUpdata = TRUE;
	else
	{
		pPro = cJSON_GetObjectItem(pRoot,"province");
//		pCity = cJSON_GetObjectItem(pRoot,"city");
		pTer = cJSON_GetObjectItem(pRoot,"termType");
		pFact = cJSON_GetObjectItem(pRoot,"factory");
		pPlat = cJSON_GetObjectItem(pRoot,"platform");
		pOs = cJSON_GetObjectItem(pRoot,"os");
		if(cJSON_IsString(pPro)&&cJSON_IsString(pTer)
			&&cJSON_IsString(pFact)&&cJSON_IsString(pPlat)&&cJSON_IsString(pOs))
		{
			_switch_province(&tmp,pPro->valuestring,sizeof(pPro->valuestring),FALSE);
			if(tmp != MUSER)
				bUpdata = TRUE;
			_switch_termType(&tmp,pTer->valuestring,sizeof(pTer->valuestring),FALSE);
			if(tmp != APP_SEL)
				bUpdata = TRUE;
			_switch_factory(&tmp,pFact->valuestring,sizeof(pFact->valuestring),FALSE);
			if(tmp != FACTORY_NAME_CODE)
				bUpdata = TRUE;
			_switch_platform(&tmp,pPlat->valuestring,sizeof(pPlat->valuestring),FALSE);
			if(tmp != MT_HARDTYPE)
				bUpdata = TRUE;
			_switch_os(&tmp,pOs->valuestring,sizeof(pOs->valuestring),FALSE);
			if(tmp != SYSOS_TYPE)
				bUpdata = TRUE;
		}
		else
			bUpdata = TRUE;
	}
	if(bUpdata)
	{
		if(updata_terCfg())
		{//更新配置文件
			check_file_back(TRUE,TERMINAL_USER_NAME);
		}
	}
}