# Microsoft Developer Studio Project File - Name="libssl" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** 編集しないでください **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=libssl - Win32 Debug
!MESSAGE これは有効なﾒｲｸﾌｧｲﾙではありません。 このﾌﾟﾛｼﾞｪｸﾄをﾋﾞﾙﾄﾞするためには NMAKE を使用してください。
!MESSAGE [ﾒｲｸﾌｧｲﾙのｴｸｽﾎﾟｰﾄ] ｺﾏﾝﾄﾞを使用して実行してください
!MESSAGE 
!MESSAGE NMAKE /f "libssl.mak".
!MESSAGE 
!MESSAGE NMAKE の実行時に構成を指定できます
!MESSAGE ｺﾏﾝﾄﾞ ﾗｲﾝ上でﾏｸﾛの設定を定義します。例:
!MESSAGE 
!MESSAGE NMAKE /f "libssl.mak" CFG="libssl - Win32 Debug"
!MESSAGE 
!MESSAGE 選択可能なﾋﾞﾙﾄﾞ ﾓｰﾄﾞ:
!MESSAGE 
!MESSAGE "libssl - Win32 Release" ("Win32 (x86) Static Library" 用)
!MESSAGE "libssl - Win32 Debug" ("Win32 (x86) Static Library" 用)
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/SpinningWheel/slim/package/ssl/test", GREAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "libssl - Win32 Release"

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
# ADD CPP /nologo /W3 /GX /O2 /I "..\." /I "../." /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /FD /c
# SUBTRACT CPP /YX
# ADD BASE RSC /l 0x411 /d "NDEBUG"
# ADD RSC /l 0x411 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "libssl - Win32 Debug"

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
# ADD BASE CPP /nologo /W3 /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /W3 /GX /Od /I "..\." /I "../" /I "../." /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /FD /c
# ADD BASE RSC /l 0x411 /d "_DEBUG"
# ADD RSC /l 0x411 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "libssl - Win32 Release"
# Name "libssl - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Group "cert"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libssl\cert\slim_cert.c
# End Source File
# Begin Source File

SOURCE=..\libssl\cert\slim_cert_ber.c
# End Source File
# Begin Source File

SOURCE=..\libssl\cert\slim_cert_db.c
# End Source File
# Begin Source File

SOURCE=..\libssl\cert\slim_cert_memdbs.c
# End Source File
# Begin Source File

SOURCE=..\libssl\cert\slim_cert_romdbs.c
# End Source File
# Begin Source File

SOURCE=..\libssl\cert\slim_crl.c
# End Source File
# Begin Source File

SOURCE=..\libssl\cert\slim_crl_testcrl.c
# End Source File
# End Group
# Begin Group "proto"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_cipher.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_client.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_client2.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_client3.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_message2.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_message3.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_packet.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_record2.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_record3.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_rw.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_testcert.c
# End Source File
# Begin Source File

SOURCE=..\libssl\proto\slim_ssl_tls.c
# End Source File
# End Group
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# End Target
# End Project
