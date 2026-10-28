# Microsoft Developer Studio Project File - Name="App_Base" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=App_Base - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "App_Base.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "App_Base.mak" CFG="App_Base - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "App_Base - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "App_Base - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/MT_Apps/Apps/App_Base", PTZDAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "App_Base - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /YX /FD /c
# ADD CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /YX /FD /c
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "App_Base - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "../../flat/include" /I "../../vcLib/VLinux" /I "./" /I "./include" /I "../Flat_MZH/include" /I "../Flat_MZH/Drivers" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"../libs/App.lib"

!ENDIF 

# Begin Target

# Name "App_Base - Win32 Release"
# Name "App_Base - Win32 Debug"
# Begin Group "sys"

# PROP Default_Filter ""
# Begin Group "CSG2019"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN00.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN00.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN02.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN04.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN04.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN06.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN06.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0A.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0A.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0C.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0C.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0D.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0D.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0E.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0E.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0F.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN0F.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN10.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN10.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN12.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN12.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN13.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN13.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN15.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN15.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN17.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019AFN17.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019Alm.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019DDef.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019DSDef.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019Event.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019Func.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019Func.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019Report.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019Report.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019TaskFunc.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSG2019\CSG2019TDef.h
# End Source File
# End Group
# Begin Group "Module"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\Module\moduleDaemon.c
# End Source File
# Begin Source File

SOURCE=.\sys\Module\moduleDaemon.h
# End Source File
# Begin Source File

SOURCE=.\sys\Module\moduleDevice.c
# End Source File
# Begin Source File

SOURCE=.\sys\Module\moduleDevice.h
# End Source File
# Begin Source File

SOURCE=.\sys\Module\moduleInfo.c
# End Source File
# End Group
# Begin Group "Dbase"

# PROP Default_Filter ""
# Begin Group "Para"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\Dbase\Para\ctrlPara.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Para\mpPara.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Para\sysPara.c
# End Source File
# End Group
# Begin Group "Func"

# PROP Default_Filter ""
# Begin Group "CSG"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\Dbase\Func\CSG\mpCSGEvent.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\CSG\mpCSGReal.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\CSG\sysCSGFuncs.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\CSG\taskCSGReal.c
# End Source File
# End Group
# Begin Source File

SOURCE=.\sys\Dbase\Func\ctrlReal.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\mphis.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\mpReal.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\sysai.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\sysaihis.c
# End Source File
# Begin Source File

SOURCE=.\sys\Dbase\Func\transproxy.c
# End Source File
# End Group
# Begin Source File

SOURCE=.\sys\Dbase\dbf.c
# End Source File
# End Group
# Begin Group "CSGRouter"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\CSGRouter\meterUpStatus.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSGRouter\meterUpStatus.h
# End Source File
# Begin Source File

SOURCE=.\sys\CSGRouter\router.c
# End Source File
# Begin Source File

SOURCE=.\sys\CSGRouter\router.h
# End Source File
# End Group
# Begin Group "Ctrl"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\Ctrl\ctrlBase.c
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\ctrlBase.h
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\dualChannel.c
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\dualChannel.h
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\flexible.c
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\flexible.h
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\northFunc.c
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\northFunc.h
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\vppCtrl.c
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\vppCtrl.h
# End Source File
# Begin Source File

SOURCE=.\sys\Ctrl\ykdaemon.c
# End Source File
# End Group
# Begin Group "Mapi"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\Mapi\MServer.c
# End Source File
# Begin Source File

SOURCE=.\sys\Mapi\MServer.h
# End Source File
# End Group
# Begin Group "HarmApp"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\HarmApp\plugplay.c
# End Source File
# Begin Source File

SOURCE=.\sys\HarmApp\plugplay.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\sys\app_log.c
# End Source File
# Begin Source File

SOURCE=.\sys\app_zlog.c
# End Source File
# Begin Source File

SOURCE=.\sys\appdaemon.c
# End Source File
# Begin Source File

SOURCE=.\sys\base_master.c
# End Source File
# Begin Source File

SOURCE=.\sys\base_master.h
# End Source File
# Begin Source File

SOURCE=.\sys\base_slave.c
# End Source File
# Begin Source File

SOURCE=.\sys\config.c
# End Source File
# Begin Source File

SOURCE=.\sys\csgFunc.c
# End Source File
# Begin Source File

SOURCE=.\sys\dbTask.c
# End Source File
# Begin Source File

SOURCE=.\sys\gvars.c
# End Source File
# Begin Source File

SOURCE=.\sys\gydbase.c
# End Source File
# Begin Source File

SOURCE=.\sys\jc.c
# End Source File
# Begin Source File

SOURCE=.\sys\myBspfuncs.c
# End Source File
# Begin Source File

SOURCE=.\sys\pdShare.c
# End Source File
# Begin Source File

SOURCE=.\sys\root.c
# End Source File
# Begin Source File

SOURCE=.\sys\security.c
# End Source File
# Begin Source File

SOURCE=.\sys\sysdaemon.c
# End Source File
# Begin Source File

SOURCE=.\sys\systemFunc.c
# End Source File
# Begin Source File

SOURCE=.\sys\yxdaemon.c
# End Source File
# End Group
# Begin Group "include"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\include\app_base.h
# End Source File
# Begin Source File

SOURCE=.\include\app_config.h
# End Source File
# Begin Source File

SOURCE=.\include\app_log.h
# End Source File
# Begin Source File

SOURCE=.\include\appm.h
# End Source File
# Begin Source File

SOURCE=.\include\csgFunc.h
# End Source File
# Begin Source File

SOURCE=.\include\ctrl.h
# End Source File
# Begin Source File

SOURCE=.\include\DbFlat.h
# End Source File
# Begin Source File

SOURCE=.\include\grp.h
# End Source File
# Begin Source File

SOURCE=.\include\module.h
# End Source File
# Begin Source File

SOURCE=.\include\mp.h
# End Source File
# Begin Source File

SOURCE=.\include\pdshare.h
# End Source File
# Begin Source File

SOURCE=.\include\qrencode.h
# End Source File
# Begin Source File

SOURCE=.\include\sysData.h
# End Source File
# Begin Source File

SOURCE=.\include\sysEvent.h
# End Source File
# Begin Source File

SOURCE=.\include\sysPara.h
# End Source File
# Begin Source File

SOURCE=.\include\transproxy.h
# End Source File
# Begin Source File

SOURCE=.\include\zlog.h
# End Source File
# End Group
# Begin Group "codeblock"

# PROP Default_Filter ""
# Begin Source File

SOURCE=".\codeblock\base-asan.cbp"
# End Source File
# Begin Source File

SOURCE=".\codeblock\base-linux.cbp"
# End Source File
# Begin Source File

SOURCE=".\codeblock\base-openEuler.cbp"
# End Source File
# End Group
# Begin Group "LCD"

# PROP Default_Filter ""
# Begin Group "Menu"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\lcd\Menu\MenuDataQuery.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuEnergyQuality.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuEventRecord.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuHplcCtrl.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuLosCurERC.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuMpStatus.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuOutPhrERC.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuParaFix.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuPdManager.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuPdSetPort.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuPowerCutSta.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuResetInit.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuSysMangPara.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuSysSet.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuUserDefine.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Menu\MenuVolERC.c
# End Source File
# End Group
# Begin Group "View"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\lcd\View\ViewAlarmInfo.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewCtrl.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewCurve.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewEnergyMonitor.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewEsamInfo.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewEvent.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewFailList.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewModule.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMPDayData.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMPDirData.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMPHisData.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMPMonData.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMPRealData.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMPStatus.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMsginfo.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewMsgServer.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewPdInfo.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewPowerCutSta.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewReadingSta.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewSigBat.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewStats.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewSysUsage.c
# End Source File
# Begin Source File

SOURCE=.\lcd\View\ViewVersion.c
# End Source File
# End Group
# Begin Group "Setting"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\lcd\Setting\AddMeter.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\CallMeterData.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetAlarmNo.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetCommPara.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetDMattr.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetErcInfo.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetESAMFunc.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetHplcCurv.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetHplcHz.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetJLPara.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetLCD.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetLimit.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetMacAddr.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetOperator.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetPassword.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetPdChannel.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetPdSetPort.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetPdShare.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetPortMonitor.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetTerminalNo.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetTestChanel.c
# End Source File
# Begin Source File

SOURCE=.\lcd\Setting\SetTime.c
# End Source File
# End Group
# Begin Group "HPLC"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\lcd\HPLC\HPLCAreaRecognize.c
# End Source File
# Begin Source File

SOURCE=.\lcd\HPLC\HPLCExportData.c
# End Source File
# Begin Source File

SOURCE=.\lcd\HPLC\HPLCMinCurvCfg.c
# End Source File
# Begin Source File

SOURCE=.\lcd\HPLC\HPLCModAssetManage.c
# End Source File
# Begin Source File

SOURCE=.\lcd\HPLC\HPLCModLoadCurve.c
# End Source File
# Begin Source File

SOURCE=.\lcd\HPLC\HPLCPhaseRecognize.c
# End Source File
# Begin Source File

SOURCE=.\lcd\HPLC\HPLCSetTime.c
# End Source File
# End Group
# Begin Source File

SOURCE=.\lcd\lcd_main.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_checkpass.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_CycleDisplay.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_desktop.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_gprspara.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_meterFunc.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_meterselectmp.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_reset.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_Selecttime.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_SetCycleDisp.c
# End Source File
# Begin Source File

SOURCE=.\lcd\std_USBFunc.c
# End Source File
# End Group
# Begin Group "document"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\document\extend.md
# End Source File
# Begin Source File

SOURCE=.\document\record.md
# End Source File
# Begin Source File

SOURCE=.\document\unrealized.md
# End Source File
# End Group
# End Target
# End Project
