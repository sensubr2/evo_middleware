include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_XMPPSERVER_THIRDPARTY := $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/src/xmppserver/src/thirdparty
COMPONENT_XMPPSERVER_PATH:= $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/src/xmppserver/src/server

COMPONENT_INCLUDE_PATHS:= $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/src/xmppserver/src/server/lua/src
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/src/xmppserver/src/server/luaexpat/expat-src/
COMPONENT_CC_DEFINES += LUA_DEBUG

#ifeq (,$(or $(findstring rnc_test_,$(COMPONENT_NAME)), $(findstring rnc_xcl,$(COMPONENT_NAME)), $(findstring asn1_tms_msg,$(COMPONENT_NAME))))
#ifeq (,$(or $(findstring rnc_test_,$(COMPONENT_NAME)), $(findstring asn1_tms_msg,$(COMPONENT_NAME))))
#	COMPONENT_CC_OPTIONS_ADD += -Werror
#endif



NDS_OUT_FS:=${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_XMPPSERVER_THIRDPARTY := $(NDS_ROOT)/components/notification_services/xmppserver/src/thirdparty
COMPONENT_XMPPSERVER_PATH:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server

COMPONENT_INCLUDE_PATHS:= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/lua/src
COMPONENT_INCLUDE_PATHS+= $(NDS_ROOT)/components/notification_services/xmppserver/src/server/luaexpat/expat-src/
COMPONENT_CC_DEFINES += LUA_DEBUG

#ifeq (,$(or $(findstring rnc_test_,$(COMPONENT_NAME)), $(findstring rnc_xcl,$(COMPONENT_NAME)), $(findstring asn1_tms_msg,$(COMPONENT_NAME))))
#ifeq (,$(or $(findstring rnc_test_,$(COMPONENT_NAME)), $(findstring asn1_tms_msg,$(COMPONENT_NAME))))
#	COMPONENT_CC_OPTIONS_ADD += -Werror
#endif

NDS_OUT_FS:=${NDS_BUILD_ROOT}/${NDS_PLATFORM}/fs/NDS/

endif
