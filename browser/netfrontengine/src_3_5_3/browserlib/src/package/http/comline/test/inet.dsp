# Microsoft Developer Studio Project File - Name="inet" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 5.00
# ** 編集しないでください **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=inet - Win32 Debug
!MESSAGE これは有効なﾒｲｸﾌｧｲﾙではありません。 このﾌﾟﾛｼﾞｪｸﾄをﾋﾞﾙﾄﾞするためには NMAKE を使用してください。
!MESSAGE [ﾒｲｸﾌｧｲﾙのｴｸｽﾎﾟｰﾄ] ｺﾏﾝﾄﾞを使用して実行してください
!MESSAGE 
!MESSAGE NMAKE /f "inet.mak".
!MESSAGE 
!MESSAGE NMAKE の実行時に構成を指定できます
!MESSAGE ｺﾏﾝﾄﾞ ﾗｲﾝ上でﾏｸﾛの設定を定義します。例:
!MESSAGE 
!MESSAGE NMAKE /f "inet.mak" CFG="inet - Win32 Debug"
!MESSAGE 
!MESSAGE 選択可能なﾋﾞﾙﾄﾞ ﾓｰﾄﾞ:
!MESSAGE 
!MESSAGE "inet - Win32 Release" ("Win32 (x86) Static Library" 用)
!MESSAGE "inet - Win32 Debug" ("Win32 (x86) Static Library" 用)
!MESSAGE 

# Begin Project
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe

!IF  "$(CFG)" == "inet - Win32 Release"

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
RSC=rc.exe
# ADD BASE RSC /l 0x411
# ADD RSC /l 0x411
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MD /Za /W4 /GX /O2 /I "..\.." /I "..\\" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /YX /FD /c
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "inet - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "inet___W"
# PROP BASE Intermediate_Dir "inet___W"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
RSC=rc.exe
# ADD BASE RSC /l 0x411
# ADD RSC /l 0x411
# ADD BASE CPP /nologo /W3 /GX /Z7 /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
# ADD CPP /nologo /MDd /Za /W4 /GX /Z7 /Od /I "..\.." /I "..\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /YX /FD /c
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "inet - Win32 Release"
# Name "inet - Win32 Debug"
# Begin Group "http"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libinet\http\slim_http_auth.c
# End Source File
# Begin Source File

SOURCE=..\libinet\http\slim_http_cookie.c
# End Source File
# Begin Source File

SOURCE=..\libinet\http\slim_stream_http.c
# End Source File
# Begin Source File

SOURCE=..\libinet\http\slim_stream_pool.c
# End Source File
# End Group
# Begin Group "token"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libinet\token\slim_token_hphdr0.c
# End Source File
# Begin Source File

SOURCE=..\libinet\token\slim_token_hpstr0.c
# End Source File
# Begin Source File

SOURCE=..\libinet\token\slim_token_mime0.c
# End Source File
# End Group
# Begin Group "resolver"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libinet\resolver\slim_dns.c
# End Source File
# End Group
# Begin Group "url"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libinet\url\slim_url_string.c
# End Source File
# End Group
# Begin Group "util"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libinet\util\slim_inet_util.c
# End Source File
# End Group
# Begin Group "content"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libinet\content\slim_mime.c
# End Source File
# End Group
# End Target
# End Project
