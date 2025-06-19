ifeq ($(NDS_BUILD_SYSTEM), FUSION)
LIBRARIES_DIR_lualib := darwin_system_platform_components/rnc/src/xmppserver/src/server/lua/lualib
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
LIBRARIES_MAKEDIR_lualib := notification_services/xmppserver/src/server/lua/lualib
LIBRARIES_OUTDIR_lualib := notification_services/xmppserver/src/server/lua/lualib
endif
