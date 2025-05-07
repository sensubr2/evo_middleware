# Microsoft Developer Studio Project File - Name="Davinci3" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=Davinci3 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Davinci3.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Davinci3.mak" CFG="Davinci3 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Davinci3 - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "Davinci3 - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName "Davinci3"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Davinci3 - Win32 Release"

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
# ADD CPP /nologo /MT /W3 /GX /O2 /I "..\libjpeg\include" /I "include" /I "..\fontfusn\include" /I "..\include" /I "..\libpng\include" /I "..\libgif\include" /I "..\panorama\include" /I "..\zlib\include" /I "..\..\MHDK\kernel2\Inc" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\CORE_4_0\include" /I "..\borazone\include" /I "..\..\interactiveheaders" /I "..\sinofont\include" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "NDEBUG" /D "JPEGDECODE_USED" /D HDI=4 /D "DAVINCI_SUPPORT_JPEG" /D "WIN32" /D "_LIB" /D "HDI_SURFACE" /D "BORAZONEFONT_USED" /D "VIDEO_DECODER_FROM_DAVINCI" /D "HD_GRAPHICS" /D "SINOTYPEFONT_USED" /D "GIFDECODE_USED" /D "ALLOW_BLIT_TRANSPARENT_BLEND" /D "FONTFUSION_USED" /D "PANORAMAFONT_USED" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "Davinci3 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Davinci3___Win32_Debug"
# PROP BASE Intermediate_Dir "Davinci3___Win32_Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir ".\x86debug"
# PROP Intermediate_Dir ".\x86debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\libjpeg\include" /I "include" /I "..\fontfusn\include" /I "..\panorama\include" /I "..\include" /I "..\libgif\include" /I "..\libpng\include" /I "..\zlib\include" /I "..\..\MHDK\kernel2\Inc" /I "..\..\..\MHC_CORE_4_0\API_4_0\inc" /I "..\..\..\MHC_HDI4\INC" /I "..\..\..\MHC_CORE_4_0\CORE_4_0\include" /I "..\borazone\include" /I "..\..\interactiveheaders" /I "..\sinofont\include" /I "..\..\..\XTV_Tools_VOB\XTVser_inc_Comp\mor" /I "..\..\..\XTV_Tools_VOB\nds_include\mor" /D "DEBUG" /D "DAVINCI_DEBUG" /D "_DEBUG" /D "JPEGDECODE_USED" /D HDI=4 /D "DAVINCI_SUPPORT_JPEG" /D "WIN32" /D "_LIB" /D "HDI_SURFACE" /D "BORAZONEFONT_USED" /D "VIDEO_DECODER_FROM_DAVINCI" /D "HD_GRAPHICS" /D "SINOTYPEFONT_USED" /D "GIFDECODE_USED" /D "ALLOW_BLIT_TRANSPARENT_BLEND" /D "FONTFUSION_USED" /D "PANORAMAFONT_USED" /FR /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "Davinci3 - Win32 Release"
# Name "Davinci3 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\code\BitmapFontEngine.c
# End Source File
# Begin Source File

SOURCE=.\code\BitstreamFontFusion.c
# End Source File
# Begin Source File

SOURCE=.\code\BorazoneFontEngine.c
# End Source File
# Begin Source File

SOURCE=.\code\common.c
# End Source File
# Begin Source File

SOURCE=.\code\corefont.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinci2D.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinciAPI_SingleProcess.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinciDECODER.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinciFM.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinciGLOB.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinciHEAP.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinciSE.c
# End Source File
# Begin Source File

SOURCE=.\code\daVinciWM.c
# End Source File
# Begin Source File

SOURCE=.\code\decoder_agif.c
# End Source File
# Begin Source File

SOURCE=.\code\decoder_bitmap.c
# End Source File
# Begin Source File

SOURCE=.\code\decoder_bmp.c
# End Source File
# Begin Source File

SOURCE=.\code\decoder_gif.c
# End Source File
# Begin Source File

SOURCE=.\code\decoder_jpeg.c
# End Source File
# Begin Source File

SOURCE=.\code\decoder_png.c
# End Source File
# Begin Source File

SOURCE=.\code\Dynamic256PALETTE.c
# End Source File
# Begin Source File

SOURCE=.\code\Dynamic256PALETTE_SD.c
# End Source File
# Begin Source File

SOURCE=.\code\DynamicARGB.c
# End Source File
# Begin Source File

SOURCE=.\code\DynamicARGB1555.c
# End Source File
# Begin Source File

SOURCE=.\code\DynamicARGB16.c
# End Source File
# Begin Source File

SOURCE=..\graphics_version.c
# End Source File
# Begin Source File

SOURCE=.\code\hdi.c
# End Source File
# Begin Source File

SOURCE=.\code\Null.c
# End Source File
# Begin Source File

SOURCE=.\code\OSD.c
# End Source File
# Begin Source File

SOURCE=.\code\panoramafontengine.c
# End Source File
# Begin Source File

SOURCE=.\code\SinotypeFontEngine.c
# End Source File
# Begin Source File

SOURCE=.\code\stillplane.c
# End Source File
# Begin Source File

SOURCE=.\code\videoplane.c
# End Source File
# Begin Source File

SOURCE=.\code\window.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# End Target
# End Project
