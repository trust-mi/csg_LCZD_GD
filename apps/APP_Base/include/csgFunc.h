#ifndef _CSGFUNC_H_
#define _CSGFUNC_H_

//终端生产信息
void creatProductFile(TTime tTime);
BOOL getProductDate(TTime *tTime);

//命令相关
int shell_command(char *cmd,char *key,char *result,uint32 len);

//系统消息
uint16 calculate_cpu_usage(void);
uint16 calculate_memory_usage(uint32 *mem);
uint16 calculate_disk_usage(uint32 *flash);
uint32 get_memory_size(void);
int get_cpu_temp(void);
BOOL get_app_sysInfo(char *name,uint16 *cpu,uint32 *mem);

//usb拷贝
int deal_usb_data(uint8 type);
BOOL deal_usb_patch(char *patch,uint32 len);
BOOL check_usb_insert(void);

BOOL check_usb_mount(void);
int delete_patchFile(char *patch);

//MD5
void makeMd5(uint8 *buf, uint32 buflen,uint8 *outbuf);

BOOL sysCtrl_port(uint8 type,uint16 port,BOOL bStart);

BOOL add_safeMonitor(uint8 type,uint16 port,uint8 data,uint32 dealTime,BOOL bInit);
void updata_safeMonitor(uint8 type,uint16 port,uint8 data,uint32 dealTime,BOOL bRes,BOOL bDel,BOOL bInit);

uint8 check_ip_format(char *ip_str);
void show_ddPoint(char *showInfo,uint8 infoSize,char *pHead,uint64 value,uint8 valuePoint,uint8 showPonit,BOOL bValid);
void show_xlInfo(char *showInfo,uint8 infoSize,char *pHead,uint32 dwValue,TTime time,BOOL bValid);
HPARA pGet_json_file(char *patch);
BOOL check_file_back(BOOL IsSet,char *name);
char *get_terCfg_patch(BOOL bMain);
void get_terminalVer(uint32 *ver,TTime *dateTime);
#endif //_CSGFUNC_H_
