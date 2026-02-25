# Microsoft Developer Studio Project File - Name="flat" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=flat - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "flat.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "flat.mak" CFG="flat - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "flat - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "flat - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/MT_Apps/Flat", HYPDAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "flat - Win32 Release"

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

!ELSEIF  "$(CFG)" == "flat - Win32 Debug"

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
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "./include" /I "../vcLib/VLinux" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"../Apps/libs/flat.lib"

!ENDIF 

# Begin Target

# Name "flat - Win32 Release"
# Name "flat - Win32 Debug"
# Begin Group "include"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\include\__def.h
# End Source File
# Begin Source File

SOURCE=.\include\cJSON.h
# End Source File
# Begin Source File

SOURCE=.\include\gdw698base.h
# End Source File
# Begin Source File

SOURCE=.\include\gen_auth_data.h
# End Source File
# Begin Source File

SOURCE=.\include\md5.h
# End Source File
# Begin Source File

SOURCE=.\include\mosquitto.h
# End Source File
# Begin Source File

SOURCE=.\include\oopType.h
# End Source File
# Begin Source File

SOURCE=.\include\usrdos.h
# End Source File
# Begin Source File

SOURCE=.\include\usrfunc.h
# End Source File
# Begin Source File

SOURCE=.\include\usrmqtt.h
# End Source File
# Begin Source File

SOURCE=.\include\usros.h
# End Source File
# Begin Source File

SOURCE=.\include\usrtime.h
# End Source File
# End Group
# Begin Group "sys"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\cJSON.c
# End Source File
# Begin Source File

SOURCE=.\sys\df_sprintf.c
# End Source File
# Begin Source File

SOURCE=.\sys\file.c
# End Source File
# Begin Source File

SOURCE=.\sys\func.c
# End Source File
# Begin Source File

SOURCE=.\sys\gdw698base.c
# End Source File
# Begin Source File

SOURCE=.\sys\md5.c
# End Source File
# Begin Source File

SOURCE=.\sys\memdrv.c
# End Source File
# Begin Source File

SOURCE=.\sys\mqttdaemon.c
# End Source File
# Begin Source File

SOURCE=.\sys\os.c
# End Source File
# Begin Source File

SOURCE=.\sys\os.h
# End Source File
# Begin Source File

SOURCE=.\sys\trace.c
# End Source File
# Begin Source File

SOURCE=.\sys\usrtime.c
# End Source File
# Begin Source File

SOURCE=.\sys\watch.c
# End Source File
# Begin Source File

SOURCE=.\sys\watchdog.c
# End Source File
# End Group
# End Target
# End Project
