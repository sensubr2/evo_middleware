# Microsoft Developer Studio Project File - Name="slim" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=slim - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "slim.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "slim.mak" CFG="slim - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "slim - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "slim - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE "slim - Win32 Alt Release" (based on "Win32 (x86) Static Library")
!MESSAGE "slim - Win32 Alt Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "slim - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release/slim"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release/slim"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MD /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_AFXDLL" /YX /FD /c
# ADD CPP /nologo /W4 /GX /O2 /I ".." /I "../../../../slim" /D "WIN32" /D "_CONSOLE" /D "_MBCS" /D "SLIM_BUILDING_LIBRARIES" /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "NDEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "slim - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug/slim"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug/slim"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /YX /FD /GZ /c
# ADD CPP /nologo /W4 /Gm /GX /ZI /Od /I ".." /I "../../../../slim" /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /D "SLIM_BUILDING_LIBRARIES" /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "slim - Win32 Alt Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Alt_Release"
# PROP BASE Intermediate_Dir "Alt_Release/slim"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Alt_Release"
# PROP Intermediate_Dir "Alt_Release/slim"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MD /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_AFXDLL" /YX /FD /c
# ADD CPP /nologo /W4 /GX /O2 /I ".." /I "../../../../slim" /D "WIN32" /D "_CONSOLE" /D "_MBCS" /D "SLIM_BUILDING_LIBRARIES" /FD /c /D "SLIM_CONFIG_MEMORY_ALTERNATIVE"
# ADD BASE RSC /l 0x409 /d "NDEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "NDEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "slim - Win32 Alt Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Alt_Debug"
# PROP BASE Intermediate_Dir "Alt_Debug/slim"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Alt_Debug"
# PROP Intermediate_Dir "Alt_Debug/slim"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /YX /FD /GZ /c
# ADD CPP /nologo /W4 /Gm /GX /ZI /Od /I ".." /I "../../../../slim" /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /D "_MBCS" /D "SLIM_BUILDING_LIBRARIES" /FD /GZ /c /D "SLIM_CONFIG_MEMORY_ALTERNATIVE"
# ADD BASE RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x409 /d "_DEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "slim - Win32 Release"
# Name "slim - Win32 Debug"
# Name "slim - Win32 Alt Release"
# Name "slim - Win32 Alt Debug"
# Begin Group "libcrypt"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_aes.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_des.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_digest.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_md2.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_md5.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_random.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_rc2.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_rc4.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_rsa.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_shs1.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libcrypt/slim_crypt_sym.c
# End Source File
# End Group
# Begin Group "libinet"

# PROP Default_Filter ""
# Begin Group "content"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libinet/content/slim_mime.c
# End Source File
# End Group
# Begin Group "http"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libinet/http/slim_http_auth.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/http/slim_http_cookie.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/http/slim_stream_http.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/http/slim_stream_inflate.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/http/slim_stream_pool.c
# End Source File
# End Group
# Begin Group "idn"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libinet/idn/slim_idn.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/idn/slim_idn_nameprep.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/idn/slim_idn_nfkc.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/idn/slim_idn_punycode.c
# End Source File
# End Group
# Begin Group "resolver"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libinet/resolver/slim_dns.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/resolver/slim_peer_dns.c
# End Source File
# End Group
# Begin Group "token"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libinet/token/slim_token_hphdr0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/token/slim_token_hpstr0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/token/slim_token_mime0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/token/slim_token_msfx0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/token/slim_token_scheme0.c
# End Source File
# End Group
# Begin Group "url"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libinet/url/slim_url_string.c
# End Source File
# End Group
# Begin Group "util"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libinet/util/slim_inet_postdata.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libinet/util/slim_inet_util.c
# End Source File
# End Group
# End Group
# Begin Group "libslim"

# PROP Default_Filter ""
# Begin Group "clib"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_format.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_isctype.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_memxxx.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_numeric.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_rsplit.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_split.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_ss.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_strtoxxx.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_strxxx.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/clib/slim_clib_time.c
# End Source File
# End Group
# Begin Group "coll"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_array.c
!IF	 "$(CFG)" == "slim - Win32 Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_array_alt.c
!IF	 "$(CFG)" == "slim - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_bag.c
!IF	 "$(CFG)" == "slim - Win32 Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_bag_alt.c
!IF	 "$(CFG)" == "slim - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_hash.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_linear_array.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_list.c
!IF	 "$(CFG)" == "slim - Win32 Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_list_alt.c
!IF	 "$(CFG)" == "slim - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_tree.c
!IF	 "$(CFG)" == "slim - Win32 Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_tree_alt.c
!IF	 "$(CFG)" == "slim - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_vbag.c
!IF	 "$(CFG)" == "slim - Win32 Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/coll/slim_coll_vbag_alt.c
!IF	 "$(CFG)" == "slim - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

!ENDIF 

# End Source File
# End Group
# Begin Group "custom"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_i18nconv.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_i18nguess.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_i18ninit.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_ucs.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_ucs_table_big5.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_ucs_table_gbk.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_ucs_table_sjis.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_ucs_table_uhc.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_custom_ucspua.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_token_chset_aux1.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/custom/slim_token_lngset_aux1.c
# End Source File
# End Group
# Begin Group "i18n"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_arabic.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_baltic.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_central_european.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_chinese.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_cyrillic.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_greek.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_hebrew.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_isctype.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_japanese.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_korean.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_nordic.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_south_european.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_split.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_thai.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_turkish.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_unicode.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_i18n_western.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_token_chset_aux0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/i18n/slim_token_lngset_aux0.c
# End Source File
# End Group
# Begin Group "math"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/math/slim_bignum.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/math/slim_bignum_64.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/math/slim_bignum_addsub.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/math/slim_bignum_divmod.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/math/slim_bignum_expmod.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/math/slim_bignum_mulshift.c
# End Source File
# End Group
# Begin Group "memory"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/memory/slim_memory.c
!IF	 "$(CFG)" == "slim - Win32 Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/memory/slim_memory_alt.c
!IF	 "$(CFG)" == "slim - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/memory/slim_memory_ptr.c
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/memory/slim_memory_node.c
!IF	 "$(CFG)" == "slim - Win32 Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/memory/slim_memory_node_alt.c
!IF	 "$(CFG)" == "slim - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Debug"

# PROP Exclude_From_Build 1

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Release"

!ELSEIF	 "$(CFG)" == "slim - Win32 Alt Debug"

!ENDIF 

# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/memory/slim_memory_node_ptr.c
# PROP Exclude_From_Build 1
# End Source File
# End Group
# Begin Group "reader"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/reader/slim_reader.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/reader/slim_tokenizer_inetmsg.c
# End Source File
# End Group
# Begin Group "string"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/string/slim_fixed_string.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/string/slim_string.c
# End Source File
# End Group
# Begin Group "token"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/token/slim_token.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/token/slim_token_chset0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/token/slim_token_lngset0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/token/slim_token_month0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/token/slim_token_timef0.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/token/slim_token_wekday0.c
# End Source File
# End Group
# Begin Group "util"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libslim/util/slim_resolve.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/util/slim_util.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libslim/util/slim_version.c
# End Source File
# End Group
# End Group
# Begin Group "libssl"

# PROP Default_Filter ""
# Begin Group "asn1"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libssl/asn1/slim_asn1.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/asn1/slim_asn1_schema.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/asn1/slim_token_a1oid0.c
# End Source File
# End Group
# Begin Group "cert"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libssl/cert/slim_cert.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/cert/slim_cert_ber.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/cert/slim_cert_db.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/cert/slim_cert_memdbs.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/cert/slim_cert_romdbs.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/cert/slim_crl.c
# End Source File
# End Group
# Begin Group "proto"

# PROP Default_Filter ""
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_cipher.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_client.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_client2.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_client3.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_message2.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_message3.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_packet.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_record2.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_record3.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_rw.c
# End Source File
# Begin Source File

SOURCE=../../../../slim/libssl/proto/slim_ssl_tls.c
# End Source File
# End Group
# End Group
# End Target
# End Project
