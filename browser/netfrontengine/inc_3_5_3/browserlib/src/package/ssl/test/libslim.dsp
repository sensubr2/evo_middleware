# Microsoft Developer Studio Project File - Name="libslim" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** 編集しないでください **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=libslim - Win32 Debug
!MESSAGE これは有効なﾒｲｸﾌｧｲﾙではありません。 このﾌﾟﾛｼﾞｪｸﾄをﾋﾞﾙﾄﾞするためには NMAKE を使用してください。
!MESSAGE [ﾒｲｸﾌｧｲﾙのｴｸｽﾎﾟｰﾄ] ｺﾏﾝﾄﾞを使用して実行してください
!MESSAGE 
!MESSAGE NMAKE /f "libslim.mak".
!MESSAGE 
!MESSAGE NMAKE の実行時に構成を指定できます
!MESSAGE ｺﾏﾝﾄﾞ ﾗｲﾝ上でﾏｸﾛの設定を定義します。例:
!MESSAGE 
!MESSAGE NMAKE /f "libslim.mak" CFG="libslim - Win32 Debug"
!MESSAGE 
!MESSAGE 選択可能なﾋﾞﾙﾄﾞ ﾓｰﾄﾞ:
!MESSAGE 
!MESSAGE "libslim - Win32 Release" ("Win32 (x86) Static Library" 用)
!MESSAGE "libslim - Win32 Debug" ("Win32 (x86) Static Library" 用)
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/SpinningWheel/slim/package/ssl/test", GREAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "libslim - Win32 Release"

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

!ELSEIF  "$(CFG)" == "libslim - Win32 Debug"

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

# Name "libslim - Win32 Release"
# Name "libslim - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Group "clib"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libslim\clib\slim_clib.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_format.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_isctype.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_memxxx.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_numeric.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_ss.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_strtoxxx.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_strxxx.c
# End Source File
# Begin Source File

SOURCE=..\libslim\clib\slim_clib_time.c
# End Source File
# End Group
# Begin Group "math"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libslim\math\slim_bignum.c
# End Source File
# Begin Source File

SOURCE=..\libslim\math\slim_bignum_64.c
# End Source File
# Begin Source File

SOURCE=..\libslim\math\slim_bignum_addsub.c
# End Source File
# Begin Source File

SOURCE=..\libslim\math\slim_bignum_divmod.c
# End Source File
# Begin Source File

SOURCE=..\libslim\math\slim_bignum_expmod.c
# End Source File
# Begin Source File

SOURCE=..\libslim\math\slim_bignum_mulshift.c
# End Source File
# End Group
# Begin Group "memory"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libslim\memory\slim_memory.c
# End Source File
# Begin Source File

SOURCE=..\libslim\memory\slim_memory_node.c
# End Source File
# End Group
# Begin Group "coll"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libslim\coll\slim_coll_array.c
# End Source File
# Begin Source File

SOURCE=..\libslim\coll\slim_coll_bag.c
# End Source File
# Begin Source File

SOURCE=..\libslim\coll\slim_coll_list.c
# End Source File
# Begin Source File

SOURCE=..\libslim\coll\slim_coll_tree.c
# End Source File
# Begin Source File

SOURCE=..\libslim\coll\slim_coll_vbag.c
# End Source File
# End Group
# Begin Group "string"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\libslim\string\slim_fixed_string.c
# End Source File
# Begin Source File

SOURCE=..\libslim\string\slim_string.c
# End Source File
# End Group
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# End Group
# End Target
# End Project
