# Microsoft Developer Studio Project File - Name="Protocol" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=Protocol - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Protocol.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Protocol.mak" CFG="Protocol - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Protocol - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "Protocol - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/MT_Apps/Protocol", IAQDAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Protocol - Win32 Release"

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

!ELSEIF  "$(CFG)" == "Protocol - Win32 Debug"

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
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /I "../flat/include" /I "../vcLib/VLinux" /I "../Apps/Flat_MZH/include" /I "../Apps/Flat_MZH/Drivers" /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /D "MD_MDLT645_CSG" /YX /FD /GZ /c
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"../Apps/libs/protocol.lib"

!ENDIF 

# Begin Target

# Name "Protocol - Win32 Release"
# Name "Protocol - Win32 Debug"
# Begin Group "MGDW698"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MGDW698\MGDW698.c
# End Source File
# Begin Source File

SOURCE=.\MGDW698\MGDW698.h
# End Source File
# End Group
# Begin Group "SWeihu"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\sweihu\weihu.c
# End Source File
# Begin Source File

SOURCE=.\sweihu\weihu.h
# End Source File
# Begin Source File

SOURCE=.\sweihu\whcode.h
# End Source File
# End Group
# Begin Group "MDlt645"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MDLT645\MCSG645.c
# End Source File
# Begin Source File

SOURCE=.\MDLT645\MCSG645.h
# End Source File
# Begin Source File

SOURCE=.\MDLT645\MCSG645_code.h
# End Source File
# Begin Source File

SOURCE=.\MDLT645\MDLT645.c
# End Source File
# Begin Source File

SOURCE=.\MDLT645\MDLT645.h
# End Source File
# Begin Source File

SOURCE=.\MDLT645\mdlt645fun.c
# End Source File
# End Group
# Begin Group "MJC698"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MJC698\MJC698.c
# End Source File
# Begin Source File

SOURCE=.\MJC698\MJC698.h
# End Source File
# End Group
# Begin Group "MLcMonitor"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MLcMonitor\MLcMonitor.c
# End Source File
# Begin Source File

SOURCE=.\MLcMonitor\MLcMonitor.h
# End Source File
# End Group
# Begin Group "MModBus"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MMODBUS\MModBus.c
# End Source File
# Begin Source File

SOURCE=.\MMODBUS\MModBus.h
# End Source File
# End Group
# Begin Group "MCJT188"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MCJT188\MCJT188.c
# End Source File
# Begin Source File

SOURCE=.\MCJT188\MCJT188.h
# End Source File
# End Group
# Begin Group "MHYW645"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MHYW645\MHYW645.c
# End Source File
# Begin Source File

SOURCE=.\MHYW645\MHYW645.h
# End Source File
# End Group
# Begin Group "MultiMeterGy"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MultiMeterGy\MultiMeter.c
# End Source File
# Begin Source File

SOURCE=.\MultiMeterGy\MultiMeter.h
# End Source File
# End Group
# Begin Group "MECA"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MECA\MECA.c
# End Source File
# Begin Source File

SOURCE=.\MECA\MECA.h
# End Source File
# End Group
# Begin Group "MDLMS"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MDLMS\dlms.c
# End Source File
# Begin Source File

SOURCE=.\MDLMS\dlms.h
# End Source File
# End Group
# Begin Group "MIEC1107"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MIEC1107\MIEC1107.c
# End Source File
# Begin Source File

SOURCE=.\MIEC1107\MIEC1107.h
# End Source File
# End Group
# Begin Group "MEDMI"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MEDMI\EDMI.c
# End Source File
# Begin Source File

SOURCE=.\MEDMI\EDMI.h
# End Source File
# End Group
# Begin Group "MDLT645_97"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\MDLT645_97\Func645_97.c
# End Source File
# Begin Source File

SOURCE=.\MDLT645_97\MDLT645_97.c
# End Source File
# Begin Source File

SOURCE=.\MDLT645_97\MDLT645_97.h
# End Source File
# End Group
# Begin Group "VPP645"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\VPP645\VPP645.c
# End Source File
# Begin Source File

SOURCE=.\VPP645\VPP645.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\proTab.c
# End Source File
# End Target
# End Project
