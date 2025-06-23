ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf_evolution/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/zlib/code
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/EXPAT/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc/src/http/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc/src/lib/curl/curl_v7_21_3/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/mhc_http_wrapper/inc/src/lib/upset/inc/upset

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser_pcdb)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ppm)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)/../common/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws_evo)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_sdbm)


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwsc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwsc)/../src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwsc)/vws/src/core/proxy/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vws_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss)/../common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/service_provider/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_vwss_evo)/../src/service_provider/src/ref_api/inc
ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ciscosafec/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_threadpool_util)
ifneq (,$(strip $(FEATURE_CORE_SQLITE_VERSION)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/$(FEATURE_CORE_SQLITE_VERSION)/port
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_core_4_0)/sqlite/inc
endif
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/data_provider/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/data_provider/db/inc

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/inc/$(RNC_MK_MW)/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/inc/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/client/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/server/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/common/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/server/$(RNC_MK_MW)/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/server/gen/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/server/gen/tms_msg_asn1_decoder/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/server/rnc_$(RNC_MK_MW)/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/src/server/evo/payload
COMPONENT_CC_DEFINES += LINT_ERRORS_ONLY=
COMPONENT_CC_DEFINES += LINT_RESTORE=

ifeq (debug, $(NDS_BUILD_TYPE))
  ifneq (1, $(DIAG_DEBUG_LEVEL))
    ifneq (2, $(DIAG_DEBUG_LEVEL))
      ifneq (3, $(DIAG_DEBUG_LEVEL))
        ifneq (4, $(DIAG_DEBUG_LEVEL))
          ifneq (5, $(DIAG_DEBUG_LEVEL))
            ifneq (6, $(DIAG_DEBUG_LEVEL))
              ifneq (7, $(DIAG_DEBUG_LEVEL))
                ifneq (8, $(DIAG_DEBUG_LEVEL))
                  ifneq (9, $(DIAG_DEBUG_LEVEL))
                    DIAG_DEBUG_LEVEL:=0
                  endif
                endif
              endif
            endif
          endif
        endif
      endif
    endif
  endif
else
  DIAG_DEBUG_LEVEL:=0
endif

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

ifeq (used, $(strip $(FEATURE_EPGE_NVRAM_TLV_FORMAT)))
COMPONENT_CC_DEFINES+= FEATURE_EPGE_NVRAM_TLV_FORMAT
endif

ifeq ($(FEATURE_USB_XTVLITE), used)
COMPONENT_CC_DEFINES+= FEATURE_USB_XTVLITE
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
COMPONENT_CC_DEFINES+= EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
#COMPONENT_CC_DEFINES+= FEATURE_BOOKED_PROGRAMS_IN_NVRAM
endif

ifeq ($(FEATURE_HDD_EXTENDER_SUPPORT), used)
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
COMPONENT_CC_DEFINES+= ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
COMPONENT_CC_DEFINES+= FEATURE_HDD_EXTENDER_SUPPORT
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
endif

ifeq ($(FEATURE_EXT2_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_LINUX_FS_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
else
ifeq ($(FEATURE_EXT3_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_LINUX_FS_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
endif
endif
ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_CC_DEFINES+=ENABLE_EMD_SUPPORT
endif

else
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/inc/$(RNC_MK_MW)/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/inc/

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/client/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/server/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/common/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/server/gen/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/server/gen/tms_msg_asn1_decoder/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/server/rnc_$(RNC_MK_MW)/

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_control_and_diagnostics/sysinit/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/memman/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemutil/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemconfig/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/diag/inc/
#ifeq ($(RNC_MK_MW), ios)
#COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/rnc/src/common/ios/systemitc/inc/
#else
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemitc/inc/
#endif
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/http/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/darwin_system_platform_components/darwin_spm/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/expat/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/ipc/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/comms_services/ncm/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/security_services/vgv/$(NDS_VGV_PROJECT)/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemobject/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/information_services/sim/inc

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/information_services/dbengine/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/ssl/inc/openssl
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/ssl/inc/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/information_services/atm/inc

endif

ifneq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), NDS_APPLE_ARM7_IOS_01 NDS_INTEL_X86_MAC_01 NDS_APPLE_X86_IOS_SIM_01))
#ifeq (,$(or $(findstring rnc_test_,$(COMPONENT_NAME)), $(findstring rnc_xcl,$(COMPONENT_NAME)), $(findstring asn1_tms_msg,$(COMPONENT_NAME))))
ifeq (,$(or $(findstring rnc_test_,$(COMPONENT_NAME)), $(findstring asn1_tms_msg,$(COMPONENT_NAME))))
## COMPONENT_CC_OPTIONS_ADD += -Werror
endif
endif
