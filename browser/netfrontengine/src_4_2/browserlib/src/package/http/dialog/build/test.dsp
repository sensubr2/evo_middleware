# Microsoft Developer Studio Project File - Name="test" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=test - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "test.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "test.mak" CFG="test - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "test - Win32 Release" (based on "Win32 (x86) Application")
!MESSAGE "test - Win32 Debug" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "test - Win32 Release"

# ADD CPP /I ".." /I "../../../../slim" /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /YX"StdAfx.h"
# ADD BASE RSC /l 0x411
# ADD RSC /l 0x409
BSC32=bscmake.exe
LINK32=link.exe

!ELSEIF  "$(CFG)" == "test - Win32 Debug"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug/test"
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug/test"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".." /I "../../../slim" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_DEBUG" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /I ".." /I "../../../../slim" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "_DEBUG" /YX"StdAfx.h" /FD /GZ /c
# ADD BASE MTL /nologo /D "NDEBUG" /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD MTL /nologo /D "NDEBUG" /D "_DEBUG" /mktyplib203 /win32 /win32
# ADD BASE RSC /l 0x411 /d "NDEBUG" /d "_AFXDLL" /d "_DEBUG"
# ADD RSC /l 0x409 /d "NDEBUG" /d "_AFXDLL" /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept
# ADD LINK32 /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept

!ENDIF 

# Begin Target

# Name "test - Win32 Release"
# Name "test - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\test\HTTPPref.cpp
DEP_CPP_HTTPP=\
	"..\..\..\..\slim\slim\basis\arena.h"\
	"..\..\..\..\slim\slim\basis\base.h"\
	"..\..\..\..\slim\slim\basis\basisp.h"\
	"..\..\..\..\slim\slim\basis\bignum.h"\
	"..\..\..\..\slim\slim\basis\cdatafmt.h"\
	"..\..\..\..\slim\slim\basis\chsetinf.h"\
	"..\..\..\..\slim\slim\basis\clib.h"\
	"..\..\..\..\slim\slim\basis\coll.h"\
	"..\..\..\..\slim\slim\basis\coll_a.h"\
	"..\..\..\..\slim\slim\basis\coll_s.h"\
	"..\..\..\..\slim\slim\basis\custom.h"\
	"..\..\..\..\slim\slim\basis\guibase.h"\
	"..\..\..\..\slim\slim\basis\i18n.h"\
	"..\..\..\..\slim\slim\basis\imsgtknz.h"\
	"..\..\..\..\slim\slim\basis\memory.h"\
	"..\..\..\..\slim\slim\basis\memory_a.h"\
	"..\..\..\..\slim\slim\basis\memory_e.h"\
	"..\..\..\..\slim\slim\basis\memory_s.h"\
	"..\..\..\..\slim\slim\basis\mmapimap.h"\
	"..\..\..\..\slim\slim\basis\peer.h"\
	"..\..\..\..\slim\slim\basis\ptxttknz.h"\
	"..\..\..\..\slim\slim\basis\reader.h"\
	"..\..\..\..\slim\slim\basis\regexp.h"\
	"..\..\..\..\slim\slim\basis\string.h"\
	"..\..\..\..\slim\slim\basis\token.h"\
	"..\..\..\..\slim\slim\basis\util.h"\
	"..\..\..\..\slim\slim\basis\xmlerr.h"\
	"..\..\..\..\slim\slim\basis\xxmltknz.h"\
	"..\..\..\..\slim\slim\config\ccconfig.h"\
	"..\..\..\..\slim\slim\config\config0.h"\
	"..\..\..\..\slim\slim\copy.h"\
	"..\..\..\..\slim\slim\crypt\crypt.h"\
	"..\..\..\..\slim\slim\crypt\cryptp.h"\
	"..\..\..\..\slim\slim\inet\aboutch.h"\
	"..\..\..\..\slim\slim\inet\contdtmn.h"\
	"..\..\..\..\slim\slim\inet\content.h"\
	"..\..\..\..\slim\slim\inet\datap.h"\
	"..\..\..\..\slim\slim\inet\dns.h"\
	"..\..\..\..\slim\slim\inet\drm.h"\
	"..\..\..\..\slim\slim\inet\filep.h"\
	"..\..\..\..\slim\slim\inet\http.h"\
	"..\..\..\..\slim\slim\inet\httpstrm.h"\
	"..\..\..\..\slim\slim\inet\inetbase.h"\
	"..\..\..\..\slim\slim\inet\inetp.h"\
	"..\..\..\..\slim\slim\inet\inetutil.h"\
	"..\..\..\..\slim\slim\inet\mime.h"\
	"..\..\..\..\slim\slim\inet\mulcont.h"\
	"..\..\..\..\slim\slim\inet\pictp.h"\
	"..\..\..\..\slim\slim\inet\postdata.h"\
	"..\..\..\..\slim\slim\inet\url.h"\
	"..\..\..\..\slim\slim\inet\viruschk.h"\
	"..\..\..\..\slim\slim\libcore.h"\
	"..\..\..\..\slim\slim\libcrypt.h"\
	"..\..\..\..\slim\slim\libinet.h"\
	"..\..\..\..\slim\slim\libssl.h"\
	"..\..\..\..\slim\slim\private\basis\arena.h"\
	"..\..\..\..\slim\slim\private\basis\base.h"\
	"..\..\..\..\slim\slim\private\basis\basisp.h"\
	"..\..\..\..\slim\slim\private\basis\bignum.h"\
	"..\..\..\..\slim\slim\private\basis\cdatafmt.h"\
	"..\..\..\..\slim\slim\private\basis\chstproc.h"\
	"..\..\..\..\slim\slim\private\basis\clib.h"\
	"..\..\..\..\slim\slim\private\basis\coll.h"\
	"..\..\..\..\slim\slim\private\basis\coll_a.h"\
	"..\..\..\..\slim\slim\private\basis\coll_s.h"\
	"..\..\..\..\slim\slim\private\basis\from.h"\
	"..\..\..\..\slim\slim\private\basis\i18n.h"\
	"..\..\..\..\slim\slim\private\basis\i18ncjk.h"\
	"..\..\..\..\slim\slim\private\basis\i18nrslv.h"\
	"..\..\..\..\slim\slim\private\basis\i18ntype.h"\
	"..\..\..\..\slim\slim\private\basis\imsgtknz.h"\
	"..\..\..\..\slim\slim\private\basis\isctype.h"\
	"..\..\..\..\slim\slim\private\basis\memory.h"\
	"..\..\..\..\slim\slim\private\basis\memory_a.h"\
	"..\..\..\..\slim\slim\private\basis\memory_e.h"\
	"..\..\..\..\slim\slim\private\basis\memory_s.h"\
	"..\..\..\..\slim\slim\private\basis\mmapimap.h"\
	"..\..\..\..\slim\slim\private\basis\prefutil.h"\
	"..\..\..\..\slim\slim\private\basis\ptxttknz.h"\
	"..\..\..\..\slim\slim\private\basis\reader.h"\
	"..\..\..\..\slim\slim\private\basis\regexp.h"\
	"..\..\..\..\slim\slim\private\basis\slimrslv.h"\
	"..\..\..\..\slim\slim\private\basis\slimrslv.txt"\
	"..\..\..\..\slim\slim\private\basis\split.h"\
	"..\..\..\..\slim\slim\private\basis\string.h"\
	"..\..\..\..\slim\slim\private\basis\token.h"\
	"..\..\..\..\slim\slim\private\basis\util.h"\
	"..\..\..\..\slim\slim\private\basis\xxmltknz.h"\
	"..\..\..\..\slim\slim\private\crypt\crypt.h"\
	"..\..\..\..\slim\slim\private\crypt\cryptp.h"\
	"..\..\..\..\slim\slim\private\inet\aboutch.h"\
	"..\..\..\..\slim\slim\private\inet\contdtmn.h"\
	"..\..\..\..\slim\slim\private\inet\content.h"\
	"..\..\..\..\slim\slim\private\inet\datap.h"\
	"..\..\..\..\slim\slim\private\inet\dns.h"\
	"..\..\..\..\slim\slim\private\inet\drm.h"\
	"..\..\..\..\slim\slim\private\inet\filep.h"\
	"..\..\..\..\slim\slim\private\inet\http.h"\
	"..\..\..\..\slim\slim\private\inet\httpstrm.h"\
	"..\..\..\..\slim\slim\private\inet\inetp.h"\
	"..\..\..\..\slim\slim\private\inet\inetutil.h"\
	"..\..\..\..\slim\slim\private\inet\mime.h"\
	"..\..\..\..\slim\slim\private\inet\mulcont.h"\
	"..\..\..\..\slim\slim\private\inet\pictp.h"\
	"..\..\..\..\slim\slim\private\inet\postdata.h"\
	"..\..\..\..\slim\slim\private\inet\url.h"\
	"..\..\..\..\slim\slim\private\inet\viruschk.h"\
	"..\..\..\..\slim\slim\private\libcore.h"\
	"..\..\..\..\slim\slim\private\libcrypt.h"\
	"..\..\..\..\slim\slim\private\libinet.h"\
	"..\..\..\..\slim\slim\private\libssl.h"\
	"..\..\..\..\slim\slim\private\ssl\a1oid.h"\
	"..\..\..\..\slim\slim\private\ssl\cert.h"\
	"..\..\..\..\slim\slim\private\ssl\pkcs10.h"\
	"..\..\..\..\slim\slim\private\ssl\ssl.h"\
	"..\..\..\..\slim\slim\private\ssl\sslp.h"\
	"..\..\..\..\slim\slim\private\token\chset.h"\
	"..\..\..\..\slim\slim\private\token\hphdr.h"\
	"..\..\..\..\slim\slim\private\token\mime.h"\
	"..\..\..\..\slim\slim\private\token\scheme.h"\
	"..\..\..\..\slim\slim\ssl\a1oidid.h"\
	"..\..\..\..\slim\slim\ssl\asn1.h"\
	"..\..\..\..\slim\slim\ssl\asn1schm.h"\
	"..\..\..\..\slim\slim\ssl\cert.h"\
	"..\..\..\..\slim\slim\ssl\pkcs.h"\
	"..\..\..\..\slim\slim\ssl\pkcs12.h"\
	"..\..\..\..\slim\slim\ssl\pkcs5.h"\
	"..\..\..\..\slim\slim\ssl\pkcs7.h"\
	"..\..\..\..\slim\slim\ssl\ssl.h"\
	"..\..\..\..\slim\slim\ssl\sslp.h"\
	"..\..\..\..\slim\slim\token\chsetid.h"\
	"..\..\..\..\slim\slim\token\hphdrid.h"\
	"..\..\..\..\slim\slim\token\lngsetid.h"\
	"..\..\..\..\slim\slim\token\mimeid.h"\
	"..\..\..\..\slim\slim\token\schemeid.h"\
	"..\slim\config\config.h"\
	"..\test\HTTPPref.h"\
	"..\test\Pref.h"\
	"..\test\PrefDialog.h"\
	"..\test\StdAfx.h"\
	

!IF  "$(CFG)" == "test - Win32 Release"

!ELSEIF  "$(CFG)" == "test - Win32 Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\test\HTTPTest.cpp
DEP_CPP_HTTPT=\
	"..\..\..\..\slim\slim\basis\arena.h"\
	"..\..\..\..\slim\slim\basis\base.h"\
	"..\..\..\..\slim\slim\basis\basisp.h"\
	"..\..\..\..\slim\slim\basis\bignum.h"\
	"..\..\..\..\slim\slim\basis\cdatafmt.h"\
	"..\..\..\..\slim\slim\basis\chsetinf.h"\
	"..\..\..\..\slim\slim\basis\clib.h"\
	"..\..\..\..\slim\slim\basis\coll.h"\
	"..\..\..\..\slim\slim\basis\coll_a.h"\
	"..\..\..\..\slim\slim\basis\coll_s.h"\
	"..\..\..\..\slim\slim\basis\custom.h"\
	"..\..\..\..\slim\slim\basis\guibase.h"\
	"..\..\..\..\slim\slim\basis\i18n.h"\
	"..\..\..\..\slim\slim\basis\imsgtknz.h"\
	"..\..\..\..\slim\slim\basis\memory.h"\
	"..\..\..\..\slim\slim\basis\memory_a.h"\
	"..\..\..\..\slim\slim\basis\memory_e.h"\
	"..\..\..\..\slim\slim\basis\memory_s.h"\
	"..\..\..\..\slim\slim\basis\mmapimap.h"\
	"..\..\..\..\slim\slim\basis\peer.h"\
	"..\..\..\..\slim\slim\basis\ptxttknz.h"\
	"..\..\..\..\slim\slim\basis\reader.h"\
	"..\..\..\..\slim\slim\basis\regexp.h"\
	"..\..\..\..\slim\slim\basis\string.h"\
	"..\..\..\..\slim\slim\basis\token.h"\
	"..\..\..\..\slim\slim\basis\util.h"\
	"..\..\..\..\slim\slim\basis\xmlerr.h"\
	"..\..\..\..\slim\slim\basis\xxmltknz.h"\
	"..\..\..\..\slim\slim\config\ccconfig.h"\
	"..\..\..\..\slim\slim\config\config0.h"\
	"..\..\..\..\slim\slim\copy.h"\
	"..\..\..\..\slim\slim\crypt\crypt.h"\
	"..\..\..\..\slim\slim\crypt\cryptp.h"\
	"..\..\..\..\slim\slim\inet\aboutch.h"\
	"..\..\..\..\slim\slim\inet\contdtmn.h"\
	"..\..\..\..\slim\slim\inet\content.h"\
	"..\..\..\..\slim\slim\inet\datap.h"\
	"..\..\..\..\slim\slim\inet\dns.h"\
	"..\..\..\..\slim\slim\inet\drm.h"\
	"..\..\..\..\slim\slim\inet\filep.h"\
	"..\..\..\..\slim\slim\inet\http.h"\
	"..\..\..\..\slim\slim\inet\httpstrm.h"\
	"..\..\..\..\slim\slim\inet\inetbase.h"\
	"..\..\..\..\slim\slim\inet\inetp.h"\
	"..\..\..\..\slim\slim\inet\inetutil.h"\
	"..\..\..\..\slim\slim\inet\mime.h"\
	"..\..\..\..\slim\slim\inet\mulcont.h"\
	"..\..\..\..\slim\slim\inet\pictp.h"\
	"..\..\..\..\slim\slim\inet\postdata.h"\
	"..\..\..\..\slim\slim\inet\url.h"\
	"..\..\..\..\slim\slim\inet\viruschk.h"\
	"..\..\..\..\slim\slim\libcore.h"\
	"..\..\..\..\slim\slim\libcrypt.h"\
	"..\..\..\..\slim\slim\libinet.h"\
	"..\..\..\..\slim\slim\libssl.h"\
	"..\..\..\..\slim\slim\private\basis\arena.h"\
	"..\..\..\..\slim\slim\private\basis\base.h"\
	"..\..\..\..\slim\slim\private\basis\basisp.h"\
	"..\..\..\..\slim\slim\private\basis\bignum.h"\
	"..\..\..\..\slim\slim\private\basis\cdatafmt.h"\
	"..\..\..\..\slim\slim\private\basis\chstproc.h"\
	"..\..\..\..\slim\slim\private\basis\clib.h"\
	"..\..\..\..\slim\slim\private\basis\coll.h"\
	"..\..\..\..\slim\slim\private\basis\coll_a.h"\
	"..\..\..\..\slim\slim\private\basis\coll_s.h"\
	"..\..\..\..\slim\slim\private\basis\from.h"\
	"..\..\..\..\slim\slim\private\basis\i18n.h"\
	"..\..\..\..\slim\slim\private\basis\i18ncjk.h"\
	"..\..\..\..\slim\slim\private\basis\i18nrslv.h"\
	"..\..\..\..\slim\slim\private\basis\i18ntype.h"\
	"..\..\..\..\slim\slim\private\basis\imsgtknz.h"\
	"..\..\..\..\slim\slim\private\basis\isctype.h"\
	"..\..\..\..\slim\slim\private\basis\memory.h"\
	"..\..\..\..\slim\slim\private\basis\memory_a.h"\
	"..\..\..\..\slim\slim\private\basis\memory_e.h"\
	"..\..\..\..\slim\slim\private\basis\memory_s.h"\
	"..\..\..\..\slim\slim\private\basis\mmapimap.h"\
	"..\..\..\..\slim\slim\private\basis\prefutil.h"\
	"..\..\..\..\slim\slim\private\basis\ptxttknz.h"\
	"..\..\..\..\slim\slim\private\basis\reader.h"\
	"..\..\..\..\slim\slim\private\basis\regexp.h"\
	"..\..\..\..\slim\slim\private\basis\slimrslv.h"\
	"..\..\..\..\slim\slim\private\basis\slimrslv.txt"\
	"..\..\..\..\slim\slim\private\basis\split.h"\
	"..\..\..\..\slim\slim\private\basis\string.h"\
	"..\..\..\..\slim\slim\private\basis\token.h"\
	"..\..\..\..\slim\slim\private\basis\util.h"\
	"..\..\..\..\slim\slim\private\basis\xxmltknz.h"\
	"..\..\..\..\slim\slim\private\crypt\crypt.h"\
	"..\..\..\..\slim\slim\private\crypt\cryptp.h"\
	"..\..\..\..\slim\slim\private\inet\aboutch.h"\
	"..\..\..\..\slim\slim\private\inet\contdtmn.h"\
	"..\..\..\..\slim\slim\private\inet\content.h"\
	"..\..\..\..\slim\slim\private\inet\datap.h"\
	"..\..\..\..\slim\slim\private\inet\dns.h"\
	"..\..\..\..\slim\slim\private\inet\drm.h"\
	"..\..\..\..\slim\slim\private\inet\filep.h"\
	"..\..\..\..\slim\slim\private\inet\http.h"\
	"..\..\..\..\slim\slim\private\inet\httpstrm.h"\
	"..\..\..\..\slim\slim\private\inet\inetp.h"\
	"..\..\..\..\slim\slim\private\inet\inetutil.h"\
	"..\..\..\..\slim\slim\private\inet\mime.h"\
	"..\..\..\..\slim\slim\private\inet\mulcont.h"\
	"..\..\..\..\slim\slim\private\inet\pictp.h"\
	"..\..\..\..\slim\slim\private\inet\postdata.h"\
	"..\..\..\..\slim\slim\private\inet\url.h"\
	"..\..\..\..\slim\slim\private\inet\viruschk.h"\
	"..\..\..\..\slim\slim\private\libcore.h"\
	"..\..\..\..\slim\slim\private\libcrypt.h"\
	"..\..\..\..\slim\slim\private\libinet.h"\
	"..\..\..\..\slim\slim\private\libssl.h"\
	"..\..\..\..\slim\slim\private\ssl\a1oid.h"\
	"..\..\..\..\slim\slim\private\ssl\cert.h"\
	"..\..\..\..\slim\slim\private\ssl\pkcs10.h"\
	"..\..\..\..\slim\slim\private\ssl\ssl.h"\
	"..\..\..\..\slim\slim\private\ssl\sslp.h"\
	"..\..\..\..\slim\slim\private\token\chset.h"\
	"..\..\..\..\slim\slim\private\token\hphdr.h"\
	"..\..\..\..\slim\slim\private\token\mime.h"\
	"..\..\..\..\slim\slim\private\token\scheme.h"\
	"..\..\..\..\slim\slim\ssl\a1oidid.h"\
	"..\..\..\..\slim\slim\ssl\asn1.h"\
	"..\..\..\..\slim\slim\ssl\asn1schm.h"\
	"..\..\..\..\slim\slim\ssl\cert.h"\
	"..\..\..\..\slim\slim\ssl\pkcs.h"\
	"..\..\..\..\slim\slim\ssl\pkcs12.h"\
	"..\..\..\..\slim\slim\ssl\pkcs5.h"\
	"..\..\..\..\slim\slim\ssl\pkcs7.h"\
	"..\..\..\..\slim\slim\ssl\ssl.h"\
	"..\..\..\..\slim\slim\ssl\sslp.h"\
	"..\..\..\..\slim\slim\token\chsetid.h"\
	"..\..\..\..\slim\slim\token\hphdrid.h"\
	"..\..\..\..\slim\slim\token\lngsetid.h"\
	"..\..\..\..\slim\slim\token\mimeid.h"\
	"..\..\..\..\slim\slim\token\schemeid.h"\
	"..\slim\config\config.h"\
	"..\test\HTTPTest.h"\
	"..\test\HTTPTestDialog.h"\
	"..\test\StdAfx.h"\
	

!IF  "$(CFG)" == "test - Win32 Release"

!ELSEIF  "$(CFG)" == "test - Win32 Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\test\HTTPTest.rc
# End Source File
# Begin Source File

SOURCE=..\test\HTTPTestDialog.cpp
DEP_CPP_HTTPTE=\
	"..\..\..\..\slim\slim\basis\arena.h"\
	"..\..\..\..\slim\slim\basis\base.h"\
	"..\..\..\..\slim\slim\basis\basisp.h"\
	"..\..\..\..\slim\slim\basis\bignum.h"\
	"..\..\..\..\slim\slim\basis\cdatafmt.h"\
	"..\..\..\..\slim\slim\basis\chsetinf.h"\
	"..\..\..\..\slim\slim\basis\clib.h"\
	"..\..\..\..\slim\slim\basis\coll.h"\
	"..\..\..\..\slim\slim\basis\coll_a.h"\
	"..\..\..\..\slim\slim\basis\coll_s.h"\
	"..\..\..\..\slim\slim\basis\custom.h"\
	"..\..\..\..\slim\slim\basis\guibase.h"\
	"..\..\..\..\slim\slim\basis\i18n.h"\
	"..\..\..\..\slim\slim\basis\imsgtknz.h"\
	"..\..\..\..\slim\slim\basis\memory.h"\
	"..\..\..\..\slim\slim\basis\memory_a.h"\
	"..\..\..\..\slim\slim\basis\memory_e.h"\
	"..\..\..\..\slim\slim\basis\memory_s.h"\
	"..\..\..\..\slim\slim\basis\mmapimap.h"\
	"..\..\..\..\slim\slim\basis\peer.h"\
	"..\..\..\..\slim\slim\basis\ptxttknz.h"\
	"..\..\..\..\slim\slim\basis\reader.h"\
	"..\..\..\..\slim\slim\basis\regexp.h"\
	"..\..\..\..\slim\slim\basis\string.h"\
	"..\..\..\..\slim\slim\basis\token.h"\
	"..\..\..\..\slim\slim\basis\util.h"\
	"..\..\..\..\slim\slim\basis\xmlerr.h"\
	"..\..\..\..\slim\slim\basis\xxmltknz.h"\
	"..\..\..\..\slim\slim\config\ccconfig.h"\
	"..\..\..\..\slim\slim\config\config0.h"\
	"..\..\..\..\slim\slim\copy.h"\
	"..\..\..\..\slim\slim\crypt\crypt.h"\
	"..\..\..\..\slim\slim\crypt\cryptp.h"\
	"..\..\..\..\slim\slim\inet\aboutch.h"\
	"..\..\..\..\slim\slim\inet\contdtmn.h"\
	"..\..\..\..\slim\slim\inet\content.h"\
	"..\..\..\..\slim\slim\inet\datap.h"\
	"..\..\..\..\slim\slim\inet\dns.h"\
	"..\..\..\..\slim\slim\inet\drm.h"\
	"..\..\..\..\slim\slim\inet\filep.h"\
	"..\..\..\..\slim\slim\inet\http.h"\
	"..\..\..\..\slim\slim\inet\httpstrm.h"\
	"..\..\..\..\slim\slim\inet\inetbase.h"\
	"..\..\..\..\slim\slim\inet\inetp.h"\
	"..\..\..\..\slim\slim\inet\inetutil.h"\
	"..\..\..\..\slim\slim\inet\mime.h"\
	"..\..\..\..\slim\slim\inet\mulcont.h"\
	"..\..\..\..\slim\slim\inet\pictp.h"\
	"..\..\..\..\slim\slim\inet\postdata.h"\
	"..\..\..\..\slim\slim\inet\url.h"\
	"..\..\..\..\slim\slim\inet\viruschk.h"\
	"..\..\..\..\slim\slim\libcore.h"\
	"..\..\..\..\slim\slim\libcrypt.h"\
	"..\..\..\..\slim\slim\libinet.h"\
	"..\..\..\..\slim\slim\libssl.h"\
	"..\..\..\..\slim\slim\private\basis\arena.h"\
	"..\..\..\..\slim\slim\private\basis\base.h"\
	"..\..\..\..\slim\slim\private\basis\basisp.h"\
	"..\..\..\..\slim\slim\private\basis\bignum.h"\
	"..\..\..\..\slim\slim\private\basis\cdatafmt.h"\
	"..\..\..\..\slim\slim\private\basis\chstproc.h"\
	"..\..\..\..\slim\slim\private\basis\clib.h"\
	"..\..\..\..\slim\slim\private\basis\coll.h"\
	"..\..\..\..\slim\slim\private\basis\coll_a.h"\
	"..\..\..\..\slim\slim\private\basis\coll_s.h"\
	"..\..\..\..\slim\slim\private\basis\from.h"\
	"..\..\..\..\slim\slim\private\basis\i18n.h"\
	"..\..\..\..\slim\slim\private\basis\i18ncjk.h"\
	"..\..\..\..\slim\slim\private\basis\i18nrslv.h"\
	"..\..\..\..\slim\slim\private\basis\i18ntype.h"\
	"..\..\..\..\slim\slim\private\basis\imsgtknz.h"\
	"..\..\..\..\slim\slim\private\basis\isctype.h"\
	"..\..\..\..\slim\slim\private\basis\memory.h"\
	"..\..\..\..\slim\slim\private\basis\memory_a.h"\
	"..\..\..\..\slim\slim\private\basis\memory_e.h"\
	"..\..\..\..\slim\slim\private\basis\memory_s.h"\
	"..\..\..\..\slim\slim\private\basis\mmapimap.h"\
	"..\..\..\..\slim\slim\private\basis\prefutil.h"\
	"..\..\..\..\slim\slim\private\basis\ptxttknz.h"\
	"..\..\..\..\slim\slim\private\basis\reader.h"\
	"..\..\..\..\slim\slim\private\basis\regexp.h"\
	"..\..\..\..\slim\slim\private\basis\slimrslv.h"\
	"..\..\..\..\slim\slim\private\basis\slimrslv.txt"\
	"..\..\..\..\slim\slim\private\basis\split.h"\
	"..\..\..\..\slim\slim\private\basis\string.h"\
	"..\..\..\..\slim\slim\private\basis\token.h"\
	"..\..\..\..\slim\slim\private\basis\util.h"\
	"..\..\..\..\slim\slim\private\basis\xxmltknz.h"\
	"..\..\..\..\slim\slim\private\crypt\crypt.h"\
	"..\..\..\..\slim\slim\private\crypt\cryptp.h"\
	"..\..\..\..\slim\slim\private\inet\aboutch.h"\
	"..\..\..\..\slim\slim\private\inet\contdtmn.h"\
	"..\..\..\..\slim\slim\private\inet\content.h"\
	"..\..\..\..\slim\slim\private\inet\datap.h"\
	"..\..\..\..\slim\slim\private\inet\dns.h"\
	"..\..\..\..\slim\slim\private\inet\drm.h"\
	"..\..\..\..\slim\slim\private\inet\filep.h"\
	"..\..\..\..\slim\slim\private\inet\http.h"\
	"..\..\..\..\slim\slim\private\inet\httpstrm.h"\
	"..\..\..\..\slim\slim\private\inet\inetp.h"\
	"..\..\..\..\slim\slim\private\inet\inetutil.h"\
	"..\..\..\..\slim\slim\private\inet\mime.h"\
	"..\..\..\..\slim\slim\private\inet\mulcont.h"\
	"..\..\..\..\slim\slim\private\inet\pictp.h"\
	"..\..\..\..\slim\slim\private\inet\postdata.h"\
	"..\..\..\..\slim\slim\private\inet\url.h"\
	"..\..\..\..\slim\slim\private\inet\viruschk.h"\
	"..\..\..\..\slim\slim\private\libcore.h"\
	"..\..\..\..\slim\slim\private\libcrypt.h"\
	"..\..\..\..\slim\slim\private\libinet.h"\
	"..\..\..\..\slim\slim\private\libssl.h"\
	"..\..\..\..\slim\slim\private\ssl\a1oid.h"\
	"..\..\..\..\slim\slim\private\ssl\cert.h"\
	"..\..\..\..\slim\slim\private\ssl\pkcs10.h"\
	"..\..\..\..\slim\slim\private\ssl\ssl.h"\
	"..\..\..\..\slim\slim\private\ssl\sslp.h"\
	"..\..\..\..\slim\slim\private\token\chset.h"\
	"..\..\..\..\slim\slim\private\token\hphdr.h"\
	"..\..\..\..\slim\slim\private\token\mime.h"\
	"..\..\..\..\slim\slim\private\token\scheme.h"\
	"..\..\..\..\slim\slim\ssl\a1oidid.h"\
	"..\..\..\..\slim\slim\ssl\asn1.h"\
	"..\..\..\..\slim\slim\ssl\asn1schm.h"\
	"..\..\..\..\slim\slim\ssl\cert.h"\
	"..\..\..\..\slim\slim\ssl\pkcs.h"\
	"..\..\..\..\slim\slim\ssl\pkcs12.h"\
	"..\..\..\..\slim\slim\ssl\pkcs5.h"\
	"..\..\..\..\slim\slim\ssl\pkcs7.h"\
	"..\..\..\..\slim\slim\ssl\ssl.h"\
	"..\..\..\..\slim\slim\ssl\sslp.h"\
	"..\..\..\..\slim\slim\token\chsetid.h"\
	"..\..\..\..\slim\slim\token\hphdrid.h"\
	"..\..\..\..\slim\slim\token\lngsetid.h"\
	"..\..\..\..\slim\slim\token\mimeid.h"\
	"..\..\..\..\slim\slim\token\schemeid.h"\
	"..\slim\config\config.h"\
	"..\test\HTTPPref.h"\
	"..\test\HTTPTest.h"\
	"..\test\HTTPTestDialog.h"\
	"..\test\Pref.h"\
	"..\test\PrefDialog.h"\
	"..\test\StdAfx.h"\
	

!IF  "$(CFG)" == "test - Win32 Release"

!ELSEIF  "$(CFG)" == "test - Win32 Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\test\Pref.cpp
DEP_CPP_PREF_=\
	"..\test\Pref.h"\
	"..\test\StdAfx.h"\
	

!IF  "$(CFG)" == "test - Win32 Release"

!ELSEIF  "$(CFG)" == "test - Win32 Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\test\PrefDialog.cpp
DEP_CPP_PREFD=\
	"..\test\Pref.h"\
	"..\test\PrefDialog.h"\
	"..\test\StdAfx.h"\
	

!IF  "$(CFG)" == "test - Win32 Release"

!ELSEIF  "$(CFG)" == "test - Win32 Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\test\StdAfx.cpp
DEP_CPP_STDAF=\
	"..\test\StdAfx.h"\
	

!IF  "$(CFG)" == "test - Win32 Release"

!ELSEIF  "$(CFG)" == "test - Win32 Debug"

!ENDIF 

# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=..\test\HTTPPref.h
# End Source File
# Begin Source File

SOURCE=..\test\HTTPTest.h
# End Source File
# Begin Source File

SOURCE=..\test\HTTPTestDialog.h
# End Source File
# Begin Source File

SOURCE=..\test\Pref.h
# End Source File
# Begin Source File

SOURCE=..\test\PrefDialog.h
# End Source File
# Begin Source File

SOURCE=..\test\resource.h
# End Source File
# Begin Source File

SOURCE=..\test\StdAfx.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=..\test\res\HTTPTest.ico
# End Source File
# Begin Source File

SOURCE=..\test\res\HTTPTest.rc2
# End Source File
# End Group
# End Target
# End Project
