#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Author       :  Vinod Kumar Mishra
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script to define C source files for compiling smp
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

SRC_DIR=.

NF_SOURCE_C_FILES:=
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/brwlib.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/brwlib_callback.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/brwlib_plvp.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/brwlibex.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/slim_page_thumbnail.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/npp_jad_plugin.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/slim_page_thumbnail.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/mediactrl/slim_media_ctrl.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/mediactrl/slim_media_iterator.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/smfocus/slim_smart_focus.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/smfocus/slim_smart_focus_standard.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/browserlib/common/smfocus/slim_smart_focus_vertical.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/svg/package/slim_svg_wv_textdraw.c

#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/slim_npp_cert.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/slim_npp_unixdll.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/slim_package_util.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/slim_xmlreader_obsolete.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/slim_xpath.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/slim_mime_gen.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/slim_mime_ngen.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/slim_mime_parser.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/slim_mime_asm.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/slim_mime_lib.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/slim_mime_nparser.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/token/slim_token_mimenc0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/token/slim_token_mimdsp0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/mime/token/slim_token_mimhdr0.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_httpd.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_push_cmd.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_push_httpd.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_push_sl.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_time_iso8601.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_token_hpdrqst0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_push.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_push_handler.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_push_si.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_push_std.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_token_hpdhead0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/package/slim/package/libpush/slim_token_wapctyp0.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/camellia/camellia.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngmem.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngrio.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngset.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngwrite.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/png.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngerror.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngpread.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngrtran.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngwtran.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngget.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngread.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngrutil.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngwio.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngwutil.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngerror.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/libpng/pngtrans.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/adler32.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/compress.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/crc32.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/deflate.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/inffast.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/inflate.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/inftrees.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/trees.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/uncompr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/zlib/zutil.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jutils.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jquant2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jquant1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jmemslim.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jmemmgr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jidctred.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jidctint.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jidctfst.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jidctflt.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jerror.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdtrans.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdsample.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdpostct.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdphuff.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdmerge.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdmaster.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdmarker.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdmainct.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdinput.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdhuff.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jddctmgr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdcolor.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdcoefct.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdatasrc.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdapistd.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jdapimin.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/ijgjpeg/jcomapi.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/ext/lzw/slim_decoder_lzw.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_aes.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_camellia.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_des.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_digest.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_md2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_md5.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_random.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_rc2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_rc4.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_rsa.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_sha256.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_shs1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcrypt/slim_crypt_sym.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/channel/slim_cache.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/channel/slim_channel_datap.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/channel/slim_channel_http.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/channel/slim_channel_about.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/channel/slim_channel_filep.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/channel/slim_channel_pictp.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/http/slim_http_auth.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/http/slim_stream_http.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/http/slim_stream_pool.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/http/slim_http_cookie.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/http/slim_stream_inflate.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/pictogram/pictprom.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/pictogram/slim_pictp_rominfo.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/pictogram/slim_token_pictp0.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/token/slim_token_hphdr0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/token/slim_token_mime0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/token/slim_token_scheme0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/token/slim_token_hpstr0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/token/slim_token_msfx0.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/util/slim_inet_postdata.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/util/slim_inet_util.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_content.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_drm.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_multicontent.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_multicontent_user.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_content_determiner.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_mime.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_multicontent_mimemp.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/content/slim_viruschecker.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/idn/slim_idn.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/idn/slim_idn_nfkc.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/idn/slim_idn_nameprep.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/idn/slim_idn_punycode.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/resolver/slim_dns.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/resolver/slim_peer_dns.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/url/slim_media_scheme.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libinet/url/slim_url_string.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nf_hstream_impl.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nf_stream_impl.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nfattritem.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nfihist.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nfprofile.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nf_hstream.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nf_stream.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nf_tar.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nfbookmark.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/nfpref.c



NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/autocruiser/nf_autocruise.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/metapack/nf_meta_extractor.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/metapack/nf_meta_object.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/metapack/nf_meta_util.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/metapack/favicon/nf_favicon.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/metapack/prefetch/nf_prefetch.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/webdata/nf_webdatamanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/webdata/nf_webdatamanager_browser.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/webdata/nf_webdatamanager_serialize.c


#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_autotest.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_focus.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_plvp.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_pointer_statefunction.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_pointer_statetable_ver_1_1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_swiftnavi.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_aux.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_frame.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_pointer.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_pointer_statetable_ver_1_0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_popup.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/browser/nf_browser_uievent.c
 

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/downloader/nf_browser_downloader.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/downloader/nf_download.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/queryformatter/nf_queryformatter.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libnf/queryformatter/nf_queryformatter_deserialize.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plstyle_default.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plstyle.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plsplitter.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plskin.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plpws.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plplate.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plpane.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/ploffscreen.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plgraph.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plevent.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/pldrawmag.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcontext.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_text.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_scrollbar.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_list_common.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_list.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_fileselect.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_cursor.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_choice.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_check.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_button.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plcompo_border.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libplate/plclass.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/asn1/slim_asn1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/asn1/slim_token_a1oid0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/asn1/slim_asn1_schema.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/cert/slim_cert.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/cert/slim_cert_db.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/cert/slim_cert_romdbs.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/cert/slim_cert_ber.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/cert/slim_cert_memdbs.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/cert/slim_crl.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/pkcs/slim_pkcs5.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/pkcs/slim_pkcs10.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/pkcs/slim_pkcs.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/pkcs/slim_pkcs7.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/pkcs/slim_pkcs12.c




NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_client2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_client.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_message2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_packet.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_record3.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_tls.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_cipher.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_client3.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_debug.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_message3.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_rw.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libssl/proto/slim_ssl_record2.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libxml/sax/slim_xmlreader.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libxml/wbxml/slim_tokenizer_wbxml.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libxml/wbxml/slim_wbxmlreader.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libxml/writer/slim_xml_writer.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_gfx_gif.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_gfx_png.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_ico.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_libpng.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_wbmp.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_encoder_libpng.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_wwwpixmap_c8.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_wwwpixmap_c16.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_wwwpixmap_ix.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_bmp.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_gfx_jpeg.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_gif.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_ijgjpeg.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_decoder_mng.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_encoder.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_wwwpixmap.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_wwwpixmap_c12.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libcodec/slim_wwwpixmap_c32.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libeagle/slim_eagle_base.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libeagle/slim_eagle_draw.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libeagle/slim_eagle_nf_textdraw.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsarray.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsclass.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsdate.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jserr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsgc.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jslex.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsmath.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsobj.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsparse.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsregary.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsresolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsthread.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsval.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsbool.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jscontext.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsdebug.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsfunc.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsglobal.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jslist.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsnum.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsobjobj.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsparse_table.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsregexp.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsspell.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsstr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jstoken.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libjs/jsutil.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/liboffsc/slim_offscreen.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/liboffsc/slim_pixmap_offscreen.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/liboffsc/slim_offscreen_color_util.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_app.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_history.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_pane.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_pref0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_pref.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_printer.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_visit.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_window.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_depot_canvas.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_depot_debug.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_depot_event.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_depot_form.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_depot_image.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_depot_js.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_depot_script.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_page_depot.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_page_save.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_page_save_cache.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_page_save_mht.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_userscript.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_viewer_data.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_viewer_window.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_aws.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_cmd.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/browser/slim_browser_null.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/canvas/slim_token_cnvslc0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/canvas/slim_token_cnvslj0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/canvas/slim_wwwcanvas.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/canvas/slim_wwwcanvas_draw.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/canvas/slim_wwwcanvas_style.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/canvas/slim_wwwcanvas_transform.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/css/slim_css_dict.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/css/slim_css_lex.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/css/slim_css_lookup.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/css/slim_css_parser.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/css/slim_css_propval.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/css/slim_css_resolve.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom0_attr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom0_attr_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom0_method.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom0_method_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom1_attr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom1_attr_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom1_method.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom1_method_html.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom1_method_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom2_attr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom2_attr_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom2_method.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom2_method_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom_canvas.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom_crypto.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom_event.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom_external.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom_js.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom_util.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/dom/slim_dom_xmlhttprequest.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/helper/slim_helper_app.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/helper/slim_helper_cmd.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_append.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_bidi.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_debug.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_draw.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_dynamic.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_embed.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_event.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_form.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_format.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_frame.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_item.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_mutation.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_selection.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_style.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_style_inline.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_table.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_editor_wrap.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_layout.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_html.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_html_form.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_html_frame.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_html_mutation.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_html_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_html_style.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_html_table.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_pmaker_viewercontent.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/layout/slim_style.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_outline_atom.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_outline_meta.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_outline_rdf.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_outline_rss.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_outline_rssmod.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_parser_atom.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_parser_rdf.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_parser_rss.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_parser_rssmod.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_pmaker_meta.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_atomat0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_atomel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_contel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_dcel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_rdfel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_rssat0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_rssel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_token_synel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_transformer_atom.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/feed/slim_transformer_rss.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_browser_app_smil.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_parser_smil.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_parser_smil_text.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_pmaker_smil.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_pmaker_smil_animate.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_pmaker_smil_control.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_pmaker_smil_trans_audio.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_pmaker_smil_trans_text.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_pmaker_smil_transition.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_token_smilat0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_token_smilel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_token_smilft0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/smil/slim_token_smilkw0.c

#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/nf_gzip.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_decoder_svg.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_npp_svg.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_outline_builder.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_smil_animation.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_smil_timing.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_base.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_common.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_css.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_decoder.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_depot.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_display.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_document.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_dom.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_dom_interface.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_domgen.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_glue.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_image_maker.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_image_maker_animate.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_player.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_reader.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_side_effect.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_style.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_types.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_svg_util.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_token_svgat0.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_token_svgda0.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_token_svgel0.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_token_svgfs0.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/svg/slim_token_svgkw0.c

#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_browser_wmlcontext.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_command_wml.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_outline_wml.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_parser_wml.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_event.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_format.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_format_do.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_format_input.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_format_style.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_format_table.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_input.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_transition.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_pmaker_wml_variable.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_token_wmlat0.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_token_wmlel0.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_token_wmlvl0.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_wml.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/ml/wml/slim_wmlattr.c




NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_content_determiner_std.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_content_handler.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_content_parser.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_netdoc.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_netdoc_chain.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_outline.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_outline_debug.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_outline_html.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_outline_xml.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_parser_html.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_parser_plastictext.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_parser_ptext.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_parser_tinyhtml.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_parser_viewercontent.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_xmlcontent_parser.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/netdoc/slim_xxmlschema.c



NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/nsplugin/slim_npn_func.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/nsplugin/slim_npn_func_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/nsplugin/slim_npp_mng.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/nsplugin/slim_npp_simple.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/nsplugin/slim_nsplugin.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/nsplugin/slim_nsplugin_dom.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/nsplugin/slim_nsplugin_glue_dll.c



NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_cssak0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_cssd0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_cssdm0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_cssf0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_cssmt0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_cssp0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_csspd0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_csssc0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_csssv0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_dom0a0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_dom0m0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_dom1a0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_dom1m0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_dom2a0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_dom2m0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_domc0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_domea0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_domev0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_domfeature0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_htat0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_htcl0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_htel0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_hten0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_imt0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_nsuri0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_rmnum0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/token/slim_token_xmlat0.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libwww/util/slim_www_util.c





NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_format.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_isctype.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_memxxx.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_numeric.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_rsplit.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_split.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_ss.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_strtoxxx.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_strxxx.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/clib/slim_clib_time.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_array.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_array_alt.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_bag.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_bag_alt.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_hash.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_linear_array.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_list.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_list_alt.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_multi_hash.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_tree.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_tree_alt.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_tree_ptr.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_vbag.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_vbag_alt.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/coll/slim_coll_vbag_ptr.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_i18nconv.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_i18nguess.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_i18ninit.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_ucs.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_ucs_table_big5.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_ucs_table_gbk.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_ucs_table_sjis.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_ucs_table_uhc.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_custom_ucspua.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_token_chset_aux1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/custom/slim_token_lngset_aux1.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/guibase/slim_guibase_color.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/guibase/slim_guibase_rect.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/guibase/slim_guibase_region.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_arabic.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_baltic.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_bidi.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_central_european.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_chinese.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_cyrillic.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_greek.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_hebrew.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_isctype.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_japanese.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_korean.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_nordic.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_south_european.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_split.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_thai.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_turkish.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_unicode.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_western.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_token_chset_aux0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_token_chset_aux2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_token_lngset_aux0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_wchar.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/i18n/slim_i18n_vietnamese.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_64.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_64_x.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_addsub.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_divmod.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_divmod_x.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_expmod.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_expmod_x.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_mulshift.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/math/slim_bignum_x.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/reader/slim_cdataentityresolver.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/reader/slim_cdataformatter.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/reader/slim_reader.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/reader/slim_tokenizer_inetmsg.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/reader/slim_tokenizer_ptext.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/reader/slim_tokenizer_xxml.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/regexp/slim_regexp.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/string/slim_fixed_string.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/string/slim_string.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/token/slim_token.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/token/slim_token_chset0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/token/slim_token_lngset0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/token/slim_token_month0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/token/slim_token_timef0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/token/slim_token_wekday0.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/util/slim_log.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/util/slim_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/util/slim_util.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/util/slim_version.c


ifeq ($(TANK),1)
## tank memory model
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/tank/mem_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/tank/slim_memory_replay.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/tank/slim_memory_tank.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/tank/slim_memory_tank_node.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/tank/slim_memory_tank_node_ptr.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/tank/slim_memory_test.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/tank/slim_memory_verify.c
else

## alternate memory model
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/memory/slim_memory_alt.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/memory/slim_memory_node.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/memory/slim_memory_node_alt.c

##NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/memory/slim_memory_node_ptr.c
##NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/memory/slim_memory.c
##NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/src/slim/libslim/memory/slim_memory_protect.c
endif

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/aws/wave_aws_focus_polygon.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/pws/wave_pws.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/pws/wave_pws_util.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/aws/wave_aws_focus_polygon.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/pws/compo/wave_compo_browser.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/pws/compo/wave_compo_focuslayer.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/pws/compo/wave_compo_rootpane.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/pws/compo/wave_compo_tooltip.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/package/slim/package/libwave/pws/compo/wave_compo_window.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/skin.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_button.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_choice.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_dialog.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_label.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_list.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_menu.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_progress.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_scrollbar.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_tab.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_table.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/skin/wave_skin_textbox.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_button.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_choice.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_dialog.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_label.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_list.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_menu.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_progress.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_static.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_tab.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_table.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_textbox.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/compo/wave_compo_toolbar.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/textbox/slim_attributed_string.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/textbox/slim_textbox.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/textbox/slim_textbox_area.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/textbox/slim_textbox_field.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/textbox/slim_textbox_tsm.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_cursor.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_desktop.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_event.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_graphics.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_resolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_resource.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_screen.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_style.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_wnd.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/browserlib/merge/slim/slim/libwave/wave_wndclass.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/ezfront2ebl.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblwebdata.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblwave.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblskinconverter.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblsettingsmanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblsecurefilemanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblschememanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblprivate.c
#NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblpdf.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblpanel.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/ebllib.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/ebljsextresolve.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/ebljsext.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblhistorymanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblglue.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblfocushandler.c

NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblfileupload.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/ebldownloader.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblcookiemanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblcommandhandler.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblchannel.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblcertificatemanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblcategory.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblbookmarkmanager.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblbookmark.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/eblbidipeer.c


NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_baltimore0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_baltimore1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_baltimore2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_entrust0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_entrust1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_entrust2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_geotrust0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_geotrust1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_geotrust2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_secom0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_secom1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_thawte0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_thawte1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign0.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign1.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign2.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign3.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign4.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign5.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign6.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign7.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign8.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign9.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign10.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign11.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/slim_x509_verisign12.c
NF_SOURCE_C_FILES+=/..${SRC_DIR}/eblsrc/private/x509cert/testcert.c



#####################
#####################
## End of Makefile ##
#####################
#####################