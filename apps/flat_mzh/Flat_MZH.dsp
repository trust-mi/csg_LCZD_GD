# Microsoft Developer Studio Project File - Name="Flat_MZH" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=Flat_MZH - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Flat_MZH.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Flat_MZH.mak" CFG="Flat_MZH - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Flat_MZH - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "Flat_MZH - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/MT_Apps/Apps/Flat_MZH", GOQDAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Flat_MZH - Win32 Release"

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

!ELSEIF  "$(CFG)" == "Flat_MZH - Win32 Debug"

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
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "../../flat/include" /I "../../vcLib/VLinux" /I "./include" /I "./Drivers" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "MD_MGDW698" /D "MD_MDLT645" /YX /FD /GZ /c
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"../libs/FLAT_MZH.lib"

!ENDIF 

# Begin Target

# Name "Flat_MZH - Win32 Release"
# Name "Flat_MZH - Win32 Debug"
# Begin Group "sys"

# PROP Default_Filter ""
# Begin Group "json_ex"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\json_ex\cJSONFILE.c
# End Source File
# Begin Source File

SOURCE=.\sys\json_ex\jsonbase.c
# End Source File
# Begin Source File

SOURCE=.\sys\json_ex\jsonTask.c
# End Source File
# End Group
# Begin Group "AES128"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sys\AES128\AesGcm128.c
# End Source File
# Begin Source File

SOURCE=.\sys\AES128\AesHead128.h
# End Source File
# Begin Source File

SOURCE=.\sys\AES128\DHCryptlib.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\sys\btManager.c
# End Source File
# Begin Source File

SOURCE=.\sys\func_mzh.c
# End Source File
# Begin Source File

SOURCE=.\sys\Sappmanager.c
# End Source File
# Begin Source File

SOURCE=.\sys\SdataCenter.c
# End Source File
# Begin Source File

SOURCE=.\sys\Sdistributor.c
# End Source File
# Begin Source File

SOURCE=.\sys\Sdnlink.c
# End Source File
# Begin Source File

SOURCE=.\sys\Smapmanager.c
# End Source File
# Begin Source File

SOURCE=.\sys\Smessage.c
# End Source File
# Begin Source File

SOURCE=.\sys\Smeter.c
# End Source File
# Begin Source File

SOURCE=.\sys\Ssecurity.c
# End Source File
# Begin Source File

SOURCE=.\sys\Suplink.c
# End Source File
# Begin Source File

SOURCE=.\sys\ttuBase.c
# End Source File
# Begin Source File

SOURCE=.\sys\weihuMqtt.c
# End Source File
# End Group
# Begin Group "include"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\include\Esam.h
# End Source File
# Begin Source File

SOURCE=.\include\Flat_MZH.h
# End Source File
# Begin Source File

SOURCE=.\include\gy.h
# End Source File
# Begin Source File

SOURCE=.\include\hal.h
# End Source File
# Begin Source File

SOURCE=.\include\halEsam.h
# End Source File
# Begin Source File

SOURCE=.\include\hwEsam.h
# End Source File
# Begin Source File

SOURCE=.\include\jsonex.h
# End Source File
# Begin Source File

SOURCE=.\include\lcd.h
# End Source File
# Begin Source File

SOURCE=.\include\Sappmanager.h
# End Source File
# Begin Source File

SOURCE=.\include\SdataCenter.h
# End Source File
# Begin Source File

SOURCE=.\include\Sdistributor.h
# End Source File
# Begin Source File

SOURCE=.\include\Sdnlink.h
# End Source File
# Begin Source File

SOURCE=.\include\Smapmanager.h
# End Source File
# Begin Source File

SOURCE=.\include\Smessage.h
# End Source File
# Begin Source File

SOURCE=.\include\Smeter.h
# End Source File
# Begin Source File

SOURCE=.\include\Ssecurity.h
# End Source File
# Begin Source File

SOURCE=.\include\Suplink.h
# End Source File
# Begin Source File

SOURCE=.\include\ttuBase.h
# End Source File
# Begin Source File

SOURCE=.\include\userdb.h
# End Source File
# End Group
# Begin Group "Drivers"

# PROP Default_Filter ""
# Begin Group "EtherNet"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\Drivers\EtherNet\CSocket.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\EtherNet\CSocket.h
# End Source File
# Begin Source File

SOURCE=.\Drivers\EtherNet\NetEntry.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\EtherNet\NetEntry.h
# End Source File
# End Group
# Begin Group "Serial"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\Drivers\Serial\misi.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\Serial\misi.h
# End Source File
# Begin Source File

SOURCE=.\Drivers\Serial\serial.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\Serial\serial.h
# End Source File
# End Group
# Begin Group "Esam"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\Drivers\Esam\esam.c
# End Source File
# End Group
# Begin Group "Gpio"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\Drivers\Gpio\libsysfs_gpio.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\Gpio\libsysfs_gpio.h
# End Source File
# End Group
# Begin Group "SpiAcs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\Drivers\SpiAcs\spi_acs.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\SpiAcs\spi_acs.h
# End Source File
# End Group
# Begin Group "Log"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\Drivers\log\log.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\log\log.h
# End Source File
# End Group
# Begin Group "Can"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\Drivers\Can\can.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\Can\can.h
# End Source File
# Begin Source File

SOURCE=.\Drivers\Can\canMisi.c
# End Source File
# Begin Source File

SOURCE=.\Drivers\Can\canMisi.h
# End Source File
# End Group
# End Group
# Begin Group "GDW698"

# PROP Default_Filter ""
# Begin Group "SGDW698"

# PROP Default_Filter ""
# End Group
# Begin Group "APDU"

# PROP Default_Filter ""
# End Group
# Begin Group "Class"

# PROP Default_Filter ""
# End Group
# Begin Source File

SOURCE=.\GDW698\gdw698func.c
# End Source File
# Begin Source File

SOURCE=.\GDW698\md5.c
# End Source File
# End Group
# Begin Group "gy"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\gy\flags.c
# End Source File
# Begin Source File

SOURCE=.\gy\gyFuncs.c
# End Source File
# Begin Source File

SOURCE=.\gy\port.c
# End Source File
# Begin Source File

SOURCE=.\gy\Slave.c
# End Source File
# Begin Source File

SOURCE=.\gy\Slave.h
# End Source File
# End Group
# Begin Group "lcdCtrl"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\lcdCtrl\AckMsgBox.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\button.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\checkbox.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\curve.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\edit.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\keyboard.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\lcd_base.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\lcd_txt.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\lcdcfg.h
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\LcdDrv.h
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\lcdflat.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\lcdflat.h
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\lcdsdk.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\list.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\menu.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\msgbox.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\screen.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\selectbox.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\win.c
# End Source File
# Begin Source File

SOURCE=.\lcdCtrl\win.h
# End Source File
# End Group
# End Target
# End Project
