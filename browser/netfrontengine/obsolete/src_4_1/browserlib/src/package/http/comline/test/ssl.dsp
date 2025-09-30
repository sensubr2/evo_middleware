# Microsoft Developer Studio Project File - Name="ssl" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 5.00
# ** 編集しないでください **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=ssl - Win32 Debug
!MESSAGE これは有効なﾒｲｸﾌｧｲﾙではありません。 このﾌﾟﾛｼﾞｪｸﾄをﾋﾞﾙﾄﾞするためには NMAKE を使用してください。
!MESSAGE [ﾒｲｸﾌｧｲﾙのｴｸｽﾎﾟｰﾄ] ｺﾏﾝﾄﾞを使用して実行してください
!MESSAGE 
!MESSAGE NMAKE /f "ssl.mak".
!MESSAGE 
!MESSAGE NMAKE の実行時に構成を指定できます
!MESSAGE ｺﾏﾝﾄﾞ ﾗｲﾝ上でﾏｸﾛの設定を定義します。例:
!MESSAGE 
!MESSAGE NMAKE /f "ssl.mak" CFG="ssl - Win32 Debug"
!MESSAGE 
!MESSAGE 選択可能なﾋﾞﾙﾄﾞ ﾓｰﾄﾞ:
!MESSAGE 
!MESSAGE "ssl - Win32 Release" ("Win32 (x86) Static Library" 用)
!MESSAGE "ssl - Win32 Debug" ("Win32 (x86) Static Library" 用)
!MESSAGE 

# Begin Project
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe

!IF  "$(CFG)" == "ssl - Win32 Release"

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
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MD /Za /W4 /GX /O2 /I ".." /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "ssl - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "ssl___Wi"
# PROP BASE Intermediate_Dir "ssl___Wi"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /Z7 /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MDd /Za /W4 /GX /Z7 /Od /I ".." /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "ssl - Win32 Release"
# Name "ssl - Win32 Debug"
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

SOURCE=..\libssl\cert\slim_cert_memfile.c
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
# End Target
# End Project
