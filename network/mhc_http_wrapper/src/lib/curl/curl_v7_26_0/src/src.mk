# Files from the opensource
ifeq ($(MHC_HTTP_WRAPPER_USES), HTTP_LIBCURL)
COMPONENT_C_FILES:=
#COMPONENT_C_FILES+=amigaos.c
#COMPONENT_C_FILES+=asyn-ares.c
#COMPONENT_C_FILES+=asyn-thread.c
#COMPONENT_C_FILES+=axtls.c
COMPONENT_C_FILES+=base64.c
COMPONENT_C_FILES+=connect.c
COMPONENT_C_FILES+=content_encoding.c
COMPONENT_C_FILES+=cookie.c
COMPONENT_C_FILES+=curl_addrinfo.c
COMPONENT_C_FILES+=curl_fnmatch.c
COMPONENT_C_FILES+=curl_gethostname.c
#COMPONENT_C_FILES+=curl_gssapi.c
COMPONENT_C_FILES+=curl_memrchr.c
#COMPONENT_C_FILES+=curl_ntlm.c
#COMPONENT_C_FILES+=curl_ntlm_core.c
#COMPONENT_C_FILES+= curl_ntlm_msgs.c
#COMPONENT_C_FILES+= curl_ntlm_wb.c
COMPONENT_C_FILES+=curl_rand.c
COMPONENT_C_FILES+=curl_rtmp.c
#COMPONENT_C_FILES+=curl_sspi.c
COMPONENT_C_FILES+=curl_threads.c
#COMPONENT_C_FILES+=cyassl.c
#COMPONENT_C_FILES+=dict.c
COMPONENT_C_FILES+=easy.c
COMPONENT_C_FILES+=escape.c
#COMPONENT_C_FILES+=file.c
COMPONENT_C_FILES+=fileinfo.c
COMPONENT_C_FILES+=formdata.c
#COMPONENT_C_FILES+=ftp.c
#COMPONENT_C_FILES+=ftplistparser.c
COMPONENT_C_FILES+=getenv.c
COMPONENT_C_FILES+=getinfo.c
COMPONENT_C_FILES+=gopher.c
#COMPONENT_C_FILES+=gtls.c
COMPONENT_C_FILES+=hash.c
COMPONENT_C_FILES+=hmac.c
COMPONENT_C_FILES+=hostasyn.c
COMPONENT_C_FILES+=hostip.c
COMPONENT_C_FILES+=hostip4.c
COMPONENT_C_FILES+=hostip6.c
COMPONENT_C_FILES+=hostsyn.c
COMPONENT_C_FILES+=http.c
COMPONENT_C_FILES+=http_chunks.c
COMPONENT_C_FILES+=http_digest.c
COMPONENT_C_FILES+=http_negotiate.c
#COMPONENT_C_FILES+=http_negotiate_sspi.c
COMPONENT_C_FILES+=http_proxy.c
#COMPONENT_C_FILES+=idn_win32.c
COMPONENT_C_FILES+=if2ip.c
#COMPONENT_C_FILES+=imap.c
COMPONENT_C_FILES+=inet_ntop.c
COMPONENT_C_FILES+=inet_pton.c
#COMPONENT_C_FILES+= krb4.c
#COMPONENT_C_FILES+= krb5.c
#COMPONENT_C_FILES+= ldap.c
COMPONENT_C_FILES+=llist.c
#COMPONENT_C_FILES+=md4.c
COMPONENT_C_FILES+=md5.c
COMPONENT_C_FILES+=memdebug.c
COMPONENT_C_FILES+=mprintf.c
COMPONENT_C_FILES+=multi.c
COMPONENT_C_FILES+=netrc.c
COMPONENT_C_FILES+=non-ascii.c
COMPONENT_C_FILES+=nonblock.c
#COMPONENT_C_FILES+=nss.c
#COMPONENT_C_FILES+=nwlib.c
#COMPONENT_C_FILES+=nwos.c
#COMPONENT_C_FILES+=openldap.c
COMPONENT_C_FILES+=parsedate.c
#COMPONENT_C_FILES+=pingpong.c
#COMPONENT_C_FILES+=polarssl.c
#COMPONENT_C_FILES+=pop3.c
COMPONENT_C_FILES+=progress.c
#COMPONENT_C_FILES+=qssl.c
COMPONENT_C_FILES+=rawstr.c
COMPONENT_C_FILES+=rtsp.c
COMPONENT_C_FILES+=security.c
COMPONENT_C_FILES+=select.c
COMPONENT_C_FILES+=sendf.c
COMPONENT_C_FILES+=share.c
COMPONENT_C_FILES+=slist.c
#COMPONENT_C_FILES+=smtp.c
COMPONENT_C_FILES+=socks.c
#COMPONENT_C_FILES+=socks_gssapi.c
#COMPONENT_C_FILES+= socks_sspi.c
COMPONENT_C_FILES+= speedcheck.c
COMPONENT_C_FILES+= splay.c
#COMPONENT_C_FILES+= ssh.c
COMPONENT_C_FILES+= sslgen.c
COMPONENT_C_FILES+= ssluse.c
COMPONENT_C_FILES+= strdup.c
COMPONENT_C_FILES+= strequal.c
COMPONENT_C_FILES+= strerror.c
COMPONENT_C_FILES+= strtok.c
COMPONENT_C_FILES+= strtoofft.c
#COMPONENT_C_FILES+= telnet.c
#COMPONENT_C_FILES+= tftp.c
COMPONENT_C_FILES+=timeval.c
COMPONENT_C_FILES+=transfer.c
COMPONENT_C_FILES+=url.c
COMPONENT_C_FILES+=version.c
COMPONENT_C_FILES+=warnless.c
COMPONENT_C_FILES+=wildcard.c

# NDS files added in the opensource part
COMPONENT_C_FILES+=curl_http.c
COMPONENT_C_FILES+=libcurl_http.c
COMPONENT_C_FILES+=libcurl_pdl.c
COMPONENT_C_FILES+=libcurl_portage.c
COMPONENT_C_FILES+=libcurl_dl_buffer.c
endif

ifneq (,$(filter CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH,$(FUSION_PROFILE_DEFINES)))
COMPONENT_C_FILES+=curl_http_rp.c
endif


# GCOV
#COMPONENT_GCOV_C_FILES :=
#COMPONENT_GCOV_C_FILES += curl_http.c
#COMPONENT_GCOV_C_FILES += libcurl_http.c
#COMPONENT_GCOV_C_FILES += libcurl_pdl.c
#COMPONENT_GCOV_C_FILES += libcurl_portage.c
#COMPONENT_GCOV_C_FILES += libcurl_dl_buffer.c

ifneq (,$(filter CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH,$(FUSION_PROFILE_DEFINES)))
COMPONENT_GCOV_C_FILES += curl_http_rp.c
endif


# LINT
#COMPONENT_LINT_C_FILES :=
#COMPONENT_LINT_C_FILES += curl_http.c
#COMPONENT_LINT_C_FILES += libcurl_http.c
#COMPONENT_LINT_C_FILES += libcurl_pdl.c
#COMPONENT_LINT_C_FILES += libcurl_portage.c
#COMPONENT_LINT_C_FILES += libcurl_dl_buffer.c

ifneq (,$(filter CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH,$(FUSION_PROFILE_DEFINES)))
COMPONENT_LINT_C_FILES += curl_http_rp.c
endif
