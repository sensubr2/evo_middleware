export XTV_FEATURE_SETS_PATH:=$(NDS_ROOT)/components/evo_middleware/xtv/xtv/feature_sets
XTV_MAKE_ARGS:=
XTV_PROJECT_DEFINE_DEBUG:=
XTV_PROJECT_DEFINES:=

ETC_SEPARATOR:=$(XTV_FEATURE_SETS_PATH)/etc/separator.mk

-include $(XTV_FEATURE_SETS_PATH)/targets/$(TARGET)/$(TARGET).mk

ifeq ($(XDB_ROLLBACK),)
XDB_ROLLBACK:=3
endif

XTV_FEATURES= $(XTV_FEATURE_SETS_PATH)/customers/mor/mor.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/mor_debug_default.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/xtv6_defaults.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/tbd.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/disable_o_direct.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_rollback_$(XDB_ROLLBACK).mk   $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/suppress_on.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/no_component_serial_out.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/def_optional.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/pmon_on.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/rcm_viewed_ppv_in_lower_priority_group.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/xpush_project_flavor.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/rcm_project_flavor.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/init_timeout.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/out_of_disk_recording.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/ms_live_over_ip.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_fast_boot.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/max_time_diff_event_disappeared.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/max_time_diff_event_moved.mk  $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/comp_optional.mk  $(ETC_SEPARATOR)
ifeq ($(FDT),on)
  XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/xdebug_fast_debug_traces.mk  $(ETC_SEPARATOR)
endif

ifneq ($(FEATURE_DAI_ZAPPER), used)
  XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/pfr.mk  $(ETC_SEPARATOR)
endif

ifneq ($(FEATURE_XTV_DISABLE_DISAPPEARED_EVENT), used)
   XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/display_disappeared.mk  $(ETC_SEPARATOR) 
endif
 

 ifeq ($(FEATURE_XTV_TWO_STEP_INIT), used)
  XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/fast_boot.mk  $(ETC_SEPARATOR)
 endif
 
 ifeq ($(FEATURE_MANUAL_RECORDING), used)
  XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/tbr_check_end_time.mk  $(ETC_SEPARATOR)
 endif

 ifeq ($(FEATURE_PCDB_SUPPORT),used)
 XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/pcdb_optional.mk  $(ETC_SEPARATOR)
 endif

 ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
 XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/xdiag_optional.mk  $(ETC_SEPARATOR)
 endif

ifeq ($(XTVSER_FEATURE_PDL_CONVERT_DOWNLOADED_DURATION_SEC_TO_MSEC),used)
 XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/pdl_convert_asset_duration_ms.mk $(ETC_SEPARATOR)
endif


ifeq ($(FEATURE_DRM_ABR_VOD),used)

 XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_abrvod.mk  $(ETC_SEPARATOR)
endif
 
ifeq ($(FEATURE_PPVR_SUPPORT),used)
XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_emd.mk  $(ETC_SEPARATOR)
endif

ifeq ($(FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING), used)
XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_operator_initated_remote_booking.mk  $(ETC_SEPARATOR)
endif

### BEGIN_FEATURE_PES_LEVEL_SCRAMBLING
### PURPOSE:IRIS HE need PES header as clear format.So to avoid repeated polarity change
### event,added work around to control polarity change during PES Header transistion
ifeq ($(FEATURE_PES_LEVEL_SCRAMBLING), used)
XTV_FEATURES+= $(XTV_FEATURE_SETS_PATH)/xtv6/mdi_pes_level_scrambling.mk  $(ETC_SEPARATOR)
endif
### END_FEATURE_PES_LEVEL_SCRAMBLING

#Generating file of all xtv features
$(warning $(shell cat $(XTV_FEATURES) > $(XTV_FEATURE_SETS_PATH)/genflags.mk))

XTV_PROJECT_DEFINES += $(subst :, ,$(CODE_DEF))
include $(XTV_FEATURE_SETS_PATH)/genflags.mk
