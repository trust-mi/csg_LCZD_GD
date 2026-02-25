========================================================================
       修改记录
========================================================================
概要:
一、关于宏定义
1.1 config.h 里面的APP_SEL用来控制选择是公变还是专变，
1.2 __def.h里面的#define ECU  YES是选择ECU，注释此行后是SCU，
1.3 
2022.4.7
1、抄表app，山东要求15、60分钟的曲线数据,电能抄表内，遥测量实时转存，在master.c和masterHPLC.c里面进行判断处理
2022.4.20
1、山东要求具备抄水热表，下发档案为188规约，但与转换器通过扩展645实现,因此单独增加了规约处理，

2022.10.28
1、修正补采和任务执行间隔的关联关系 (master.c masterhplc.c)
2、总加组数据加入PV保护，修正pulse_ReadData读数据时传入的数据缓冲太小(GRP.c)

2022.10.31
1、对量测开关（698规约、用户类型71~73）不验证MAC（）(修改文件MGDW698.c)
2、修正0xF2060400参数不存在时的处理（Class_io.c）
3、修正购电单号重复可以下发(应用重启)的问题（Class_fk.c）
4、数据区初始化时不要清除剩余电量ClearGrpData（grp.c）
5、修正fkDaemon.c
6、液晶显示脉冲、总加组相关显示（StdFK_ViewGrpPulseData.c）

2022.11.1
1、修正载波透传时超时时间单位问题(cjMTaskManager.c 函数cjM_HPLCTransData)
2、调整gdw698_read_record 读取实时数据时按采集结束时间索引(gdw698func.c)

2022.11.2
1、加入内存事件中数据异常时的保护,避免事件数据异常时，一直阻塞后续事件上报(gdwS698event.c);
2、对内存事件的写指针加入PV保护(upEventDaemon.c)。
3、加入事件全局指针PV量(usrOS.h);


2022 10-26  未检查!!!!!!!!!!
Replacing e:\mt_apps\apps\app_bt\config.json
Replacing e:\mt_apps\apps\app_bt\btserver\bluetooth.c
Replacing e:\mt_apps\apps\app_bt\include\syscfg.h
Replacing e:\mt_apps\apps\app_bt\sys\btserver.c
Replacing e:\mt_apps\apps\app_bt\sys\dynamic.c
Replacing e:\mt_apps\apps\app_bt\sys\mqtt_asn.c
Replacing e:\mt_apps\apps\app_bt\sys\mqtt_json.c
Replacing e:\mt_apps\apps\app_bt\sys\para.c
Replacing e:\mt_apps\apps\app_bt\sys\record.c

Replacing e:\mt_apps\apps\app_fk\sys\dbtask.c        ??????????????????????( 自动复位去了?)

2022 10-24  山东 流水线复位延迟
APP_ECU\Apps\App_FK\sys\dbtask.c(1396):	if(pSUp698Para!=NULL && pSUp698Para->byReBootDlyTime)
APP_ECU\Apps\App_FK\sys\dbtask.c(1399):		pSUp698Para->byReBootDlyTime = 0;
APP_ECU\Apps\App_FK\sys\gdw698_fk\class19_dev.c(1051):			pSUp698Para->byReBootDlyTime = 1;
APP_ECU\flat\include\gdw698base.h(318):	uint8   byReBootDlyTime;           //ECU复位延迟

2022  11-02  遥控合闸继电器输出和合闸事件的继电器序号
Replacing e:\mt_apps\apps\app_fk\sys\fkdaemon.c
Replacing e:\mt_apps\apps\app_fk\lcd\stdmode_fk_iii_698\stdfk_switchstatus.c

2022 11-02  
从模式使用串口代理时需要一些参数需调用(serial_QueryPara(0xF2010201+wPortNo,NULL);)更新,CAN也这样修正
1)Replacing E:\00.APP\01.SCU\MT_Apps\Apps\Flat_MZH\Drivers\Serial\serial.c
2)can.c

2022 11-3 
台体测试时当前功率下浮控不合格怀疑原因为tGRPPara 变量的数据库刷新和内存刷新不同步
1)采用MPV_GVARS 对tGRPPara进行PV保护;(grp.c,Class_fk.c,Class23_grp.c,gdw698para.c)
2)upEventDaemon.c中未对(s_EventApp->recInfo.devNo)进行保护,调整upEventDaemon.c

2022 11-03
总加组计算时,防止乘100后数据超出表达范围,将乘100放在差值后面
1) Apps\App_FK\sys\grp.c
4路遥控同时跳闸,要产生4个遥控事件;多路遥控同时下发,告警时间不同,每路都能进行倒计时
1) Apps\App_FK\include\dbdefs.h
2) Apps\App_FK\sys\fkdaemon.h
3) Apps\App_FK\sys\fkdaemon.c
4) Apps\App_FK\sys\dbTask.c
5) Apps\App_FK\LCD\StdMode_FK_III_698\StdFK_AlmInfo.c
修改数据过大时显示不正确
1) Apps\App_FK\LCD\StdMode_FK_III_698\StdFK_ViewGrpPulseData.c
2) Apps\App_FK\LCD\StdMode_FK_III_698\fk_old\oldfk_ViewGrpPulseData.c

1)阻塞事件一段时间不报后,超过512条会一直不会上报(gdwS698event.c中函数返回值类型不对(GetEventNum)) 


2022 11-4
1) 加长召唤交采数据的延时到500ms(jc.c)
2) 载波连续上报状态字由3次(接收同一测量点反复上报)改为9次{实际执行次数都是-1} (masterHplc.c)
3) 上报状态字透抄事件时不判断MAC (MGDW698.c)
4) 载波上报事件的重读状态字环节,如果状态字中还包含有事件信息,该帧报文信息未能接收(原因: 回应的报文_rxMonitor->MDlt645_07_rxDeal(数据部分-0x33))
->_DealReport645->验证645报文检验(因为数据部分缺0x33)->报文丢弃),修正MDlt645.c RxMonitor_CjEx 在重读状态字环节不做任何处理.(MDlt645.c)
修改0x3200一类的终端事件序号一直为0, 该类事件不能主动上报
1) Apps\flat_mzh\GDW698\gdw698func.c
2) Apps\flat_mzh\GDW698\gdwS698event.c
3) Apps\flat_mzh\GDW698\upEventDaemon.c

5、协议一致性测试时，代理透传PROXY_34时过时不过，原因是Master.c在收到测量点参数变更时会重新初始化端口波特率（本意为维护口无表时快速关闭端口)Master.c
6.Apps\App_FK\sys\scsMonitor.c 安全监测关闭ssh定时不准 u盘采用sda监测
7.esam 增加日志 摘要信息增加一个字节


2022 11-5
1. 应对台体测试物联表校时项，点对点广播校时发送不完所有表，改动以下两个位置
	1) dbase.c缩短了广播校时的检查周期(改动前检查周期为10s，改动后为2s)
	2) Master.c设置对点对广播校时报文的发送间隔固定为3.5s

2022 11-6
1) 清除档案时,重抄电表表号(因为测量点的地址可能变了)(dbase.c)


专变送测11-6
2022 11-7
1) 清档案时载波路由执行路由初始化命令(dbase.c(通知MasterHPLC.c有清档案命令)->MasterHPLC.c(收到来自dbase.c的消息置位初始路由标识byInitRouter)->HPLC_376_2.c执行初始化路由);
2) 直接召测A、B、C相电能时，除了总费率,其余各费率为大数。应该只有总,修改acMeter的s698up.c
2022 11-8
1) 电科院送测默认电能计量参数，class19_dev.c(逻辑地址1在执行4300里面的方法4时默认该参数，用逻辑地址1读取)  class8_paravar.c
2) 适应电科院台体测试718项(集中器1000块表分钟采集),698表在实时数据采集时如果以前没采到表号则按明文抄读(MasterHPLC.c,MGDW698.c,gy.h);
3) 适应台体广播对时时主站端等待指定超时就发下一包，此时本包的回应会引起主站端错位(MasterHPLC.c).
4) 适配统一操作系统，修改了APP_iotManager工程下的app_iotManager.h、config.h、iotManager.c、iotMsg.c、root.c文件。
	通过启用config.h内的宏定义(#define OS_TYPE		OS_DX)表示使用统一操作系统，注释则表示使用自研系统



2022 11-9
1) 将透传的时间单位调整为秒(cjMTaskManager.c,cjSTaskManager.c,Master.c,MasterHPLC.c,MasterJC.c)
2) dbase.c 增加蓝牙档案变更刷新端口
3) 电科院送测公告中要求用逻辑地址0，并且地址111111111111的时候，能读出计量参数(SGDW698.h  SGDW698.c  gdw698base.h  gdw698func.c Class8_paravar.c)
4) 如果遥信只配置第2、3、4路的其中一路,对应短接的时候，该路无变化,因为对应记录遥信有效的状态不正确(YX_PulseNo). yx_pluse.c

2022 11-10
1) 7302 action不判安全模式，明文操作(gdw698func.c)
2) 修正总加组无功数据计算(测量点无功数据为负的情形)(grp.c);
3) 从地址到测量点号转换中判断测量点是否有效(gdw698para.c)
4) 修正一直同步不成功退出时的路径（从初始化结束－＞查询路由状态　到　档案添加－＞查询路由状态）


2022 11-11
1) 蓝牙读默认参数(0xF20B0200)配对模式变为(Just Works);(Class22_io_fk.c);
2) 对时事件生成调整(结束时间增加1秒),确保同一时间写入和更新能读出(upEventDaemon.c);
3) 路由初始化后1轮不成功则退出(台体98项)(HPLC_376_2.c);

2022 11-12
1) 端口复位时清除上次收到的数据(读写指针重合)(serialManager.c,misi.c,canmisi.c);\
//电科院集中器送测

2022 11-15
1) 防护GPS定位信号准确度异常的情况，无法解决无信号的问题(Class8_paravar.c gprsManager.c dbTask.c)
2) 修改功控跳闸时,总加组功率降到低于定值时仍然进行补跳(fkDaemon.c  fkDaemon.h)

2022 11-16
1) 增加三相更新初始状态，修复回路巡检三相异常无法生成恢复事件的问题(upEventDaemon.c)
2) 人为增加延时，修复回路巡检多个单相异常/恢复事件无法同时生成的问题(gdw698Event.c  upEventDaemon.c)
3) 删除总加组配置单元时，删除失败(Class23_grp.c)
4）修改Flat_mzh/sys/iotManager.c,对于告警事件在间隔时间内仅允许上报一次
	针对台体容器测试项，事件上报等待时间强制为150秒,间隔小于该150秒会多生成几条告警记录，上报期间过了等待时间后，再上报台体不回确认帧；
	终端等待重发间隔（30秒），超过下一个告警子测试项的等待时间（20秒），测试项710不合格，所以将间隔拉大到3分钟
5) can 驱动CanReset 函数复位bus端口号错误 (can.c)
2022 11-17
1) 启动高级应用后，进行档案同步不能更新byFreshPLCInfo标识MasterHPLC.c
2) 电科院计量参数只针对MAR_STANDARD默认;一些计量参数即便没有写数据中心也给个常规默认值(Class19_dev.c  Class8_paravar.c)
3) 执行恢复出厂参数时，总加组参数被清了，对应的剩余电量也应该清除(dbTask.c grp.c app_fk.c)
4) 代理读取时,增加645表的组合无功、需量数据(proxy.c)
2022 11-18
1) 剔除投入后，除对时命令外，终端对广播命令、组地址、通配地址的控制命令均不响应(gdw698base.h Class8_paravar.c  Class13_fk.c  SGDW698.c)
2) 698分钟冻结里面增加对零线、零序电流的处理,非数组结构;数据中心读出时处理一下 (dbCenter.c  MGDW698.c)
2022 11-19
1) 从节点未发生变更但频繁上报变更事件，并兼容台体测试upEventDaemon.c
2) 针对115200波特率广播对时，研判表档案是否存在115200波特率，并优先广播115200.(dbase.c 中_BroadCastDaemon)。
3) 清空档案后，立即添加档案，存在被数据库广播消息更新掉新添加档案的bug。(dbase.c gdw698para.c dbtask.c)
4) 添加0x70008100删除文件(Class11_set.c)
2022 11-21
1) 液晶补充查看事件记录内容 (StdFk_ViewEvent.c)
2) 液晶采集任务查看里面不再显示上报方案(Std_TaskSelect.c  Std_ViewTask.c)
3) 心跳校时在终端登录后重新计数 Link.c
4) 终端分类事件无法设置有效标识 Class24_event2.c
2022 11-23
1) 增加当前套、备用套费率电价切换，0x40180200只读(Class8_paravar.c  dbTask.c)


2022 11-24
 1)修正内存分配释放不成对 ProyXY.c Class11_set.c


2022 11-25
 1)	上行698规约应答处理完后3秒才进入上报处理(sgdw698.c sgdw698.h)
 2) 3100事件受参数控制(Class19_dev.c gdwS698event.c)
 3) 避免网络在收到数据时还发通道空闲消息(csocket.c)
 4) 所有的当前套都是只读属性(40160200例外,因为台体测试的时候要配置),(Class8_paravar.c)
 5) 增加或修改电表时，测量点号应该是uint16，当地址不足12位时应默认前面0补齐(Std_addMeter.c  Std_ModifyMeter.c)
 6) 查看任务方案时，当任务无效时，显示不正确(Std_TaskSelect.c)
 7) 液晶查看曲线时,电能示值小数位数不对,负数显示不正确(Std_ViewCurve.c)
 8) 总加组用电量显示不正确(oldfk_ViewGrpPulseData.c  oldfk_ViewParaFixMenu.c  StdFK_ViewGrpPulseData)
 9) 交采接收时，需要将零序电流、20170200、20180200直接写数据中心(MJC698.c)

 
2022 11-26
 1）iotManager增加一个全局的日志buffer,防止两个线程同时执行命令填充buffer后，导致解析失败的问题(iotmanager.c)

//ECU 台体测试合格

 2022 11-30
 1) 698采集规约时,对非数据库转换存贮类直接抄,另外对任务采集时一包中有多个同样的OAD时只采一个(原有设计会导致高分送样全量采集时虚拟表崩溃)。(mgdw698.c)
 2) 对串口代理的接收收到数据时让其快速超时,加快采集速度（misi.c serial.c can.c canMisi.c）;
 3) 修正广播延时到2秒,修正串口代理类型延时(master.c);
 4) 直流供电时不计算供电时间(dbTask.c);//可能影响停上电！！！！

 2022 12-01 
 1) 集中器液晶显示停上电内容(Std_ViewRealMenu.c),删除Std_ViewRecs.c
 2) 功控没有关联轮次时，一直处于告警，修改为5分钟告警1次(fkDaemon.c)


2022 12-2
1) 增加流量越限事件(dbReal.c,dbTask.c,gdw698base.h,gdw698func.c,gdwS698event.c)
2) 修正分组OAD召唤错误(gdw698base.c gdw698func.c)
3) 串口代理的字符间延时受上层调用控制(serialManager.c misi.h misi.c canMisi.c)
4) 设置taskManager串口代理采集通道的延时可选(标准版为快速超时(100ms),其余按规范)(gVars.c)
5) 对1路485口,不再召测串口代理模式以加快采集速度(serial.c can.c)
6) 修正_Class10_Read_rec中缓冲区太短溢出问题
7) 串口代理快速超时(serial.c)
8) 修正月冻结为上一日23.59分时的读取(Class10_cj.c)
9) 加快485通道的切换时间(Master.c).


2022 12-3
1) 应答其他错误 按成功处理,避免反复重抄(MGDW698.c)
2) 针对事件RCSD为0时默认关联属性(gdw698func.c)
3) 采用串口代理的超时时间可控(透传时台体应答报文的字符间超时时间超过高分送样采用的80ms导致接收数据不全,所以改为可控,在透传时使用500),{can.c canMisi.c serial.c misi.c master.c}

2022 12-5
1) TMasterPara 参数中加入用户类型用于Master根据用户类型设置串口代理的字符间延时(gy.h, App_taskManager工程的gVars.c Master.c)

2022 12-7
1) acMeter中增加同步计量参数给计量芯功能,只能同步备用套，计量芯自己切换(mcj698.h,Para.h,g698para.c,mcj698.c,jcMeterRate.c),回复零序电流(s698up.c)
2) 配置交采测量点，无需配置方案即可查看数据(Std_ViewMeterData.c),查看总加组和脉冲参数数据时，去掉显示无效页提示(oldfk_ViewGrpPulseData.c,oldfk_ViewKvip.c)
3) 清空总加组时，对应将内存数据置0 (grp.c)
4) III型专变第2路485受硬件can拨码开关控制 (serial.c,can.c)


2022 12-8
1) 数据库存贮数据时前5类数据的OAD必须以00结尾，其余按实际存诸；读取时也这样，修正master.c masterHPLC.c避免数据监控事件不合格

2022 12-10
1) puAmr stAmr 重启时保留中间数据避免反复生成停上电事件(dbTask.c)

2022 12-12
1) 液晶增加蓝牙、CAN等抄表端口选择(Std_AddMeter.c,Std_MeterSelectMp.c,Std_ModifyMeter.c)
2) 修改液晶支持电能单费率显示(Lcd_DataFun.c)
3) 存储终端日冻结时，将OOP_SYS_DATA写文件(dbTask.c);开机读文件时,当停电时间超过1天时，只清除OOP_SYS_DATA中日月统计数据(dbreal.c)
4) 山东默认抄表参数中增加(gdw698para.c)

2022 12-13
1) 修正停复电多个表计停电时间和上电时间错误(MasterHPLC.c)
2022 12-14
1) 修改事件有效标志 写库后直接刷新内存标志(Class7_event.c gdwS698event.c)
2) 修改初始化事件有效标识0x31000900为不参数区初始化控制(dbCenter.c class19_dev.c)
3) 对总加组数据进行了一些防护,正常过日时写文件,上电时需判断是否要将总加日月用电量清零(grp.h,grp.c,dbreal.c,dbTask.c)
2022 12-19
1) 逻辑地址1的初始化读到数据库记录的bug(gdw698func.c)
2022 12-20
1) 增加蓝牙sn，蓝牙版本、蓝牙版本时间存储到内存(bluetooth.c syscfg.h)
2) 根据瑞昱厂家建议，修改蓝牙初始化顺序-先蓝牙配对模式后蓝牙MAC更改为先配置蓝牙mac后配置蓝牙配对模式(bluetooth.c)
3) 扩展蓝牙接口000A 0020,用于其他app召测蓝牙模组sn，版本号，版本时间和mac(mqtt_asn.c)
4) 删除蓝牙启动时等待desktop启动，采用设备液晶标志时，采用desktop是否返回成功判断是否继续继续刷新标志(record.c root.c)
5) 修改蓝牙默认参数，广播周期40ms 扫描100ms(para.c)
6) 增加、修改、查看测量点时,增加波特率选择(std_AddMeter.c,std_ModifyMeter.c,std_ViewMeterpara.c)
7) 恢复出厂时，默认宁夏费率时段(class19_dev.c)
8) acMeter.c中，同步切换时间给计量芯时,防止一个任务切换后,将内存值置0,导致另一个任务同步无效时间(para.h,mcj698.c,g698para.c)
9) 液晶禁止修改逻辑地址,可通过参数控制;上下键同时按,可进入修改状态1次(dbdefs.h,g698para.c,Lcd_698.c,Std_SetAddressMenu.c)

2022 12-21
1) 修改从应答确认到主动上报的逻辑(延时3秒,以前方式错误 sgdw698.c)
-----以下IEC10x相关-----
2) 拆分10x为101和104(cjsonPara.c )
3) 增加北斗对时和北斗定位数据获取(cjsonPara.c cjsonUp.c dbase.c sysfunc.c)
4) 10x设置遥信防抖时间(cjsonUp.c dbase.c sysfunc.c syscfg.h)
5) 增加虚拟遥信(dbase.c)
6) 修改soe与ft存储结构（预防虚拟遥信产生不全），有原来设备号+名称存储更改为点号存储(dbase.c database.h)
7) 修复101电能ti标志一直为0问题(iec101.c)
8) 修复soe和ft数据上报后，主站不回复再次上线后数据不上报问题以及状态反转问题(iec104.c iec60870.c)
9) 修复104 T1与T3超时处理逻辑问题(iec104.c)
10)修复10x对时时间精确毫米，但MQTT接口无毫秒问题(iec60870.c)
11)增加json接口更改串口模式(cjsonUp.c dbase.c)
12)修复101启动方向回复格式错误(iec101.c)

2022 12-22
1) 召读数据库数据时,当以当前时间为结束点时应该包含当前时间点(当前时间点+1)(class11_set.c,class24_event2.c,class7_event.c,gdw698event.c,grp.c)
---[[以下pqAnalyzer相关
2) 增加功率因数越限、负荷越限、电压逆相序、零序电压过压、零序电流过流、零序电流不平衡(data.h param.h mqtt_db.c pqAnalyzer.json analyzer.c)
3) 增加可开放容量计算，周期最大负荷计算(data.h)
4) 增加参数%与数值转换功能(param.h mqtt_svr.c model.c)
5) 修复数据模型(param.c pqAnalyzer.json) 
-- 以上pqAnalyzer相关]]
6) 变量定义时要初始化为0，再使用；否则出现未知错误(class13_fk.c)
7) 修改总加组日、月刷新时间位置;电费控但未配置电价的情况下，默认电价0.0001元/kwh(grp.c)
8) 液晶显示apn时，根据长度进行了优化(oldfk_viewSysinfo.c,std_viewpara.c)

9) 召读数据库数据时,当以当前时间为结束点时应该包含当前时间点(当前时间点+1)(class11_set.c,class24_event2.c,class7_event.c,gdw698event.c,grp.c)
10) APP(stAmr)的脉冲读数据加入PV保护 (yx_pluse.c)
11) 功控跳闸时从告警到调闸加入一个1.1s的调整时间(fkDaemon.c)

2022 12-23
1) 注释了下发当前日时段表后,下发报文的总个数应该减少一个(mcj698.c);
2) 优化了acMeter同步日时段表数,目前2026只支持40160200,6025只支持备用套切换(mcj698.c,g698para.c,jcMeterRate.c)

2022 1-09
1) SGDW698.c 在上层应用缓冲区空后即可进入下一包处理(应对并发处理时的处理速度)
2) 交采APP事件OAD更新调整,(以前只要有逻辑地址为1的OAD刷新就会触发);event.c
3) 由于设置40170200时一包报文超过了512字节,调整4017的下法流程(分2包下法)g698Para.c,mcj698.c,Para.h(交采APP)
4) 为交采APP 的UDP服务器模式加入一个防止异常的保护(s698up.c);

2022-01-10
1) 增加交采记录-20日志以下 60度以上的运行工况

2022 1-11
1) 高分送测时广播对时误差会超,加1秒的裕量.(dbase.c)


2022 01-12
1) 读取cco档案序号从0开始只限于集中器(cjMTaskManager.c)


2022 01-13
1) 通信规约写数据时如果2个有效数据之间夹杂有无效数据时会导致数据中心读取数据异常(dbCenter.c)

2023 01-31
1) 将集中器的YX路数变更为3路(门节点为最后一路)(myxpulse.c myxpulse.h libhd.h APP_FK工程的config.h std_yxstatus.c)

2023 02-01
1) 修正遥控下行通信处理逻辑

2023 02-02
1) 蓝牙模组自适应115200与9600波特率(bluetooth.c,bluetooth.h,syscfg.h,btserver.h,para.c,btserver.c)

2023 02-08
1) 方法145给6025清电能的时候会把设的参数也初始化,改为只清电能和需量(class19_dev.c)

2023 02-14
1) 分钟冻结频率是3小时,间隔15分钟，实时转存时,每个时间点的20210200应该按照实际（Master.c,MGDW698.c,MGDW698.h,MDLT645.c,MDLT645.h)
2) 645规约的日冻结时标，只要年月日和当前一致，就应该抄读冻结数据(MDLT645.c)
3) 增加用户版本定义config.h
4) 地理位置信息用老规范格式(class8_paravar.c)
5) III型专变增加巡显(oldfk_Cycle.c)
6) 增加版本变更事件(dbtask.c,gdwS698event.c,dbCenter.c)
7) III型专变上电时点亮液晶90S(flat_mzh.h,dbtask.c,lcdmqtt.c)
8) III型专变上电自动切换到app主菜单，当按返回键时不发退出消息;当同时按右键和下键时，可返回桌面(lcd.h,lcd_698.c,oldfk_desktop.c)
9) 液晶查看数据时，防止费率错位(Lcd_DataFun.c)
10) 读表档案时应支持0503方法3，class11_set.c
11) 增加时钟偏差事件31A00200,判断的阈值大于1分钟小于5分钟,gdw698base.h,gdw698base.c,class7_event.c,gdw698event.c,upEventDaemon.c)
12) 液晶配置APN时，可下拉选择运营商(重庆要求),优先级高于编辑的APN(Std_gprsPara.c)
13) 增加显示国外规约(std_MeterSelectMp.c,std_viewMeterPara.c)

14) 重庆默认每天15:20  22:45(恢复出厂时默认的该参数)   23:20执行广播对时,class19_dev.c,dbase.c
15) 事件关联OAD内容写数据库时,处理00102201、00108201情形(dbCenter.c)
16) 兼容台体测试和现场实际应用(现场要求抄当前报当前，台体抄和上报都是上周期)(gdw698para.c,report.c)
17) 交采电压合格率，逆相序事件，增加100V的情形(event.c,jcvolstat.c)acMeter
18) taskManager增加MK6E

2023 02-15
1) puAmr增加启动阶段获取蓝牙sn码,扩展蓝牙信息存储oad 0xF20BDF00 (root.c,Class22_io_fk.c,btManager.c,oopType.h)
2) 浙江串口采用4字节地址，增加规约解析时，规约地址转换(userdb.h,SGDW698.c,gdw698func.c)

2023 02-24
1) 规约列表,固定回复;计量参数时单独启个函数,在此实现各个省的计量参数设置(class19_dev.c)
2) 浙江要求上电时立即上报一个终端上电事件(dbtask.c),综合研判事件只有正常有效才上报，其余不上报(report.c,gdw698base.h,gdw698func.c)
3) 快速显示小房子,当私钥状态时在/data下面创建个文件（esam_private_status），公钥时删除该文件.开机时桌面app读取文件，立即显示，之后再由上行app显示(dbtask.c,gvars.c)
4) can通道上面不再加698维护规约(gvars.c),现在已经不使用了。
5) III型专变，单独一个菜单配置用户名和密码(oldfk_viewparafixMenu.c,oldfk_setusrpass.c,App_FK.dsp)
6) 判断抄表任务类型时，进行了优化,(dbase.c)
7) 645曲线不允许实时转存,增加645结算日冻结(gy.h,Master.c,MasterHPLC.c,gdw698mdlt645.c)
8) 远程升级时III型专变没有上装路径,(class18_file.c)
9) 310A事件里面,类型3代表485抄表故障(Master.c)
10) 当主站配置的分钟冻结是电压功率类的某一相(20040201)，按照块抄(MGDW698.c)
11) 上电时交采测量点按照方案至多补冻结7天数据(MJC698.c,MasterJC.c),(acMeter:jcFreeze.c)
12) acMeter同步计量参数到6025时,优先同步40170200,防止6025切换失败(mcj698.c)

2023 02-27
1) 增加ECU的巡显功能,deskTopGui通知巡显(Lcd_698.c,std_CycleDisplay.c,root.c)
2) 优化了esam公私钥状态时，对文件的操作(gvars.c)

2023 02-28
1) 优化了交采日冻结补抄,抄不成功后，2分钟补抄一次。对存储时标23:59和上日00:00进行了相应处理(Master.h,gdw698base.h,MasterJC.c,MJC698.c)
2) 第2路485不加维护规约后,taskManager的函数_GetCanDevName()里面,如果是can端口，则返回TRUE(gvars.c)

2023 03-03
1) 当所有任务都执行完成后,将任务标识置0,防止下发一个任务后，直接进入txMonitor执行,成功时间没有赋值.(Master.c,MasterJC.c,MasterHPLC.c)
2) 冻结方案中,可能配置的是0x00100201,应转为0x00100200去抄读.(MGDW698.c,MDLT645.c,gdw698func.c)
3) 浙江要求的研判后的上电事件上报,进行了优化(report.c),当召测停电事件时，要将人为置位的bit清0(class7_event.c)

2023 03-07
1) acMeter里面计算需量时,在判断当前象限时返回错误，应该是象限1，返回的是象限3;组合无功需量的分费率没有值。(demand.c)

2023 03-15
1) btManager修正蓝牙配置重发下发第二次否认问题(para.c)

2023 04-24
1) 交采召测数据量长度超过512 分两次召测(mcj698.c)

2023 05-05
1) Flat_MZH/Drivers/Esam/esam.c添加验证License函数

2023  06-14
1) 优化主动上报,当方案中的部分数据项无数据时，加入补报队列，直到全部抄读完成方可补报,支持秒级上报任务(SGDW698.h,Report.c,Class10_cj.c,gdw698task.c)
2) 将TGyCfg的wAPPSize改为dwAPPSize,(gy.h,gyFuncs.c,所有规约实现的 .c文件)
3) 下行698规约的分帧接收缓冲区由1024改为2048,(MGDW698.h,MGDW698.c)
4) 645规约支持抄读上N日的日冻结,优化部分缺陷(MDLT645.h,MDLT645.c)
5) 支持上行报文是4个字节的地址,内部进行转换判断(usrerdb.h,SGDW698.c,gdw698func.c)
6) 合闸动作一起执行时,每秒只能写一条合闸事件(grp.h,fkDaemon.h)
7) 液晶查看交采数据,电能全部用高精度(app_fk.h,Std_ViewSampleData.c,jc.c)
8) ECU巡显(Std_CycleDisplay.c)
9) 浙江配置交采测量点时，序号为0,程序默认处理成MAX_MP_NUM-1(Class11_set.c,Std_MeterSelectMp.c)
10) 对遥信app返回的数据中，应使用是否有变位字节,再判断具体的bit位(yx_pluse.c)。ECU按键唤醒后,再加电，会产生遥信变位事件
11) 增加OEM代工厂家信息(config.h,Class19_dev.c)

2023 10-13
1) 当向蓝牙发送数据超过1000字节时，采用分帧发送(record.c bluetooth.c)

2023-10-27
1) 支持代理读取交采测量点数据(proxy.c)
2) 主动上报帧的客户机地址变为0，主动上报支持方法10，上N次曲线数据(report.c,class10_cj.c)
3) 山西代理服务器地址全是0时，回复octet_tring的长度为0.(class25_gprs.c,class26_net.c)
4) 事件上报时，多个事件上报时等待事件过长(upEventDaemon.c)
5) 优化实时转日冻结的判断条件,HPLC增加实时转日冻结(master.c,masterHPLC.c)
6) 单步读数据中心时，判断是否有数据的条件不严谨(dbCenter.c)例如删除P1测量点，增加一个地址不一样的P1，读新的P1时，返回有日冻结，实际读不出来
7) 规约读取北斗定位时，先通过消息读取模块，否则再读数据中心(class8_paravar.c)
8) 增加GPRS信号曲线的记录、时钟电池和抄表电池的事件判断(dbTask.c)
9) 增加CCID的变更事件检测(app_fk/gvars.c)
10) 修改开机是液晶显示密码(std_checkPass.c)
11) 增加山西要求的MAC验证不过时,表号高两位置0；读日冻结、分钟冻结时人为增加2021；当一帧报文包含多条事件记录时，延时写数据中心(MGDW698.c)
12) 维护规约支持读液晶密码(weihu.c)
13) 修改bug，当日任务配置为小时执行时，645抄上46日日冻结(MDLT645.c)
14) 读交采测量点数据时，前5类用块抄(MJC698.c)
15) 测量点档案变更时，重新抄日冻结(dbase.c)