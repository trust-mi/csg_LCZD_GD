# Microsoft Developer Studio Project File - Name="App_jc" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=App_jc - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "App_jc.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "App_jc.mak" CFG="App_jc - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "App_jc - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "App_jc - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/MT_Apps/Apps/App_jc", XUPDAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "App_jc - Win32 Release"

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

!ELSEIF  "$(CFG)" == "App_jc - Win32 Debug"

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
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "../../flat/include" /I "../../vcLib/VLinux" /I "./include" /I "../Flat_MZH/include" /I "../Flat_MZH/Drivers/SpiAcs" /I "../Flat_MZH/Drivers/log" /I "./jcMeter" /I "../Flat_MZH/Drivers" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"../../Apps/libs/App.lib"

!ENDIF 

# Begin Target

# Name "App_jc - Win32 Release"
# Name "App_jc - Win32 Debug"
# Begin Group "sys"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\alarm.c
# End Source File
# Begin Source File

SOURCE=.\sys\app_log.c
# End Source File
# Begin Source File

SOURCE=.\sys\Demand.c
# End Source File
# Begin Source File

SOURCE=.\sys\event.c
# End Source File
# Begin Source File

SOURCE=.\sys\g698para.c
# End Source File
# Begin Source File

SOURCE=.\sys\Harm.c
# End Source File
# Begin Source File

SOURCE=.\sys\jcDaemon.c
# End Source File
# Begin Source File

SOURCE=.\sys\jcDataBase.c
# End Source File
# Begin Source File

SOURCE=.\sys\mcj698.c
# End Source File
# Begin Source File

SOURCE=.\sys\PowerOff.c
# End Source File
# Begin Source File

SOURCE=.\sys\root.c
# End Source File
# Begin Source File

SOURCE=.\sys\s698up.c
# End Source File
# Begin Source File

SOURCE=.\sys\WaveRecord.c
# End Source File
# End Group
# Begin Group "include"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\include\alarm.h
# End Source File
# Begin Source File

SOURCE=.\include\app_jc.h
# End Source File
# Begin Source File

SOURCE=.\include\app_log.h
# End Source File
# Begin Source File

SOURCE=.\include\config.h
# End Source File
# Begin Source File

SOURCE=.\include\Demand.h
# End Source File
# Begin Source File

SOURCE=.\include\event.h
# End Source File
# Begin Source File

SOURCE=.\include\Harm.h
# End Source File
# Begin Source File

SOURCE=.\include\jcDataBase.h
# End Source File
# Begin Source File

SOURCE=.\include\jcMacros.h
# End Source File
# Begin Source File

SOURCE=.\include\mcj698.h
# End Source File
# Begin Source File

SOURCE=.\include\Para.h
# End Source File
# Begin Source File

SOURCE=.\include\PowerOff.h
# End Source File
# Begin Source File

SOURCE=.\include\WaveRecord.h
# End Source File
# End Group
# Begin Group "codeblock"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\codeblock\jc_app.cbp
# End Source File
# End Group
# Begin Group "jcMeter"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\jcMeter\def_MyMeter.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcArith.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcArith.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcCurHarmStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcCurStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcCurStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcDbase.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcDbase.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcDiffStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcDiffStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcFlickStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcFlickStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcFreeze.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcFreeze.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcFreqStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcFreqStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcHarmStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcImbStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcImbStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\jcMeterRate.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\jcMeterRate.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcPfSecStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcPfSecStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcPowFacStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcPowFacStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcPowStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcPowStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcQualityStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcQualityStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolAberStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolAberStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolFlick.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolFlick.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolFluctuat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolFluctuat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolHarmStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolStat.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\JcVolStat.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\meter_timefun.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\meter_timefun.h
# End Source File
# Begin Source File

SOURCE=.\jcMeter\MyMeter.c
# End Source File
# Begin Source File

SOURCE=.\jcMeter\MyMeter.h
# End Source File
# End Group
# End Target
# End Project
