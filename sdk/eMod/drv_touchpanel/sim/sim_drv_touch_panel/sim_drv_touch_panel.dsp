# Microsoft Developer Studio Project File - Name="sim_drv_touch_panel" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=sim_drv_touch_panel - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "sim_drv_touch_panel.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "sim_drv_touch_panel.mak" CFG="sim_drv_touch_panel - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "sim_drv_touch_panel - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "sim_drv_touch_panel - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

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
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SIM_DRV_TOUCH_PANEL_EXPORTS" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\..\..\eMod\drv_touchpanel\\" /I "..\..\..\includes\\" /I "..\..\..\INCLUDES\ARCH\\" /I "..\..\..\INCLUDES\ARCH\SUNII\\" /I "..\..\..\INCLUDES\CFGS\\" /I "..\..\..\INCLUDES\CFGS\SUNII\\" /I "..\..\..\INCLUDES\ELIBS\\" /I "..\..\..\INCLUDES\ELIBS\LIBC\\" /I "..\..\..\INCLUDES\ELIBS\LIBC\MEDIAINFO\\" /I "..\..\..\INCLUDES\ELIBS\LIBC\MISC\\" /I "..\..\..\INCLUDES\ELIBS\LIBC\MISC\PUB0\\" /I "..\..\..\INCLUDES\ELIBS\LIBC\MISC\PUB1\\" /I "..\..\..\INCLUDES\EMOD\MOD_DESKTOP\\" /I "..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_APP\\" /I "..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_LION\\" /I "..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_SRV\\" /I "..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_MSG\\" /I "..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_SYS\\" /I "..\..\..\INCLUDES\EPOS\\" /I "..\..\..\INCLUDES\EMOD\MOD_ORANGE\\" /I "..\..\..\INCLUDES\EMOD\MOD_ORANGE\GUI\\" /I "..\..\..\INCLUDES\EMOD\\" /I "..\..\..\LIVEDESK\LIVETOUCH\INCLUDE\\" /I "..\..\..\LIVEDESK\LIVETOUCH\THEME\\" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SIM_DRV_TOUCH_PANEL_EXPORTS" /D "SIM_PC_WIN" /Yu"stdafx.h" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SIM_DRV_TOUCH_PANEL_EXPORTS" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\..\..\..\eMod\drv_touchpanel\\" /I "..\..\..\..\includes\\" /I "..\..\..\..\INCLUDES\ARCH\\" /I "..\..\..\..\INCLUDES\ARCH\SUNII\\" /I "..\..\..\..\INCLUDES\CFGS\\" /I "..\..\..\..\INCLUDES\CFGS\SUNII\\" /I "..\..\..\..\INCLUDES\ELIBS\\" /I "..\..\..\..\INCLUDES\ELIBS\LIBC\\" /I "..\..\..\..\INCLUDES\ELIBS\LIBC\MEDIAINFO\\" /I "..\..\..\..\INCLUDES\ELIBS\LIBC\MISC\\" /I "..\..\..\..\INCLUDES\ELIBS\LIBC\MISC\PUB0\\" /I "..\..\..\..\INCLUDES\ELIBS\LIBC\MISC\PUB1\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_DESKTOP\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_APP\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_LION\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_SRV\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_MSG\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_DESKTOP\DSK_SYS\\" /I "..\..\..\..\INCLUDES\EPOS\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_ORANGE\\" /I "..\..\..\..\INCLUDES\EMOD\MOD_ORANGE\GUI\\" /I "..\..\..\..\INCLUDES\EMOD\\" /I "..\..\..\..\LIVEDESK\LIVETOUCH\INCLUDE\\" /I "..\..\..\..\LIVEDESK\LIVETOUCH\THEME\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SIM_DRV_TOUCH_PANEL_EXPORTS" /D "SIM_PC_WIN" /Yu"stdafx.h" /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /out:"..\..\bin\mod\touchepanel.drv" /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /out:"D:\Winners\ePDK\workspace\sim\bin\touchpanel.drv" /implib:"D:\Winners\ePDK\workspace\sim\bin\touchpanel.lib" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none

!ENDIF 

# Begin Target

# Name "sim_drv_touch_panel - Win32 Release"
# Name "sim_drv_touch_panel - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\sim_drv_touch_panel.cpp
# End Source File
# Begin Source File

SOURCE=.\StdAfx.cpp
# ADD CPP /Yc"stdafx.h"
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\StdAfx.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# End Group
# Begin Group "drv_touchpanel"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\dev_touchpanel.c

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# SUBTRACT CPP /YX /Yc /Yu

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\drv_touchpanel.c

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# SUBTRACT CPP /YX /Yc /Yu

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\magic.c

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# SUBTRACT CPP /YX /Yc /Yu

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\stroke.c

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# SUBTRACT CPP /YX /Yc /Yu

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\touchpanel_main.c

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# SUBTRACT CPP /YX /Yc /Yu

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\tp_para.c

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# SUBTRACT CPP /YX /Yc /Yu

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\tslib.c

!IF  "$(CFG)" == "sim_drv_touch_panel - Win32 Release"

!ELSEIF  "$(CFG)" == "sim_drv_touch_panel - Win32 Debug"

# SUBTRACT CPP /YX /Yc /Yu

!ENDIF 

# End Source File
# End Group
# Begin Group "awslibs"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\..\..\workspace\sim\bin\Sim_systemfun.lib
# End Source File
# Begin Source File

SOURCE=..\..\..\..\workspace\sim\bin\Sim_EBios.lib
# End Source File
# Begin Source File

SOURCE=..\..\..\..\workspace\sim\bin\sim_elibs.lib
# End Source File
# Begin Source File

SOURCE=..\..\..\..\workspace\sim\bin\Sim_Epos.lib
# End Source File
# Begin Source File

SOURCE=..\..\..\..\workspace\sim\bin\Sim_PC_Kernel.lib
# End Source File
# Begin Source File

SOURCE=..\..\..\..\workspace\sim\bin\Sim_PC_WinApi.lib
# End Source File
# End Group
# Begin Source File

SOURCE=.\funExport.def
# End Source File
# Begin Source File

SOURCE=.\ReadMe.txt
# End Source File
# End Target
# End Project
