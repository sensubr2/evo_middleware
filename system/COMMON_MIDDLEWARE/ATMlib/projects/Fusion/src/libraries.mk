########################
# ATMLIB SUB MODULES  #                              
########################


LIBRARIES_DIR_atmlib_mgr := $(ATM_ROOT)/src/atmlib/atmlib_mgr/src

LIBRARIES_DIR_campman := $(ATM_ROOT)/src/atmlib/campman/src

LIBRARIES_DIR_carman := $(ATM_ROOT)/src/atmlib/carman/src

LIBRARIES_DIR_dpe := $(ATM_ROOT)/src/atmlib/dpe/src

LIBRARIES_DIR_dpg := $(ATM_ROOT)/src/atmlib/dpg/src

LIBRARIES_DIR_atmlib_mpl_cat := $(ATM_ROOT)/src/atmlib/atmlib_mpl_cat/src

LIBRARIES_DIR_atmlib_mpl_content := $(ATM_ROOT)/src/atmlib/atmlib_mpl_content/src

LIBRARIES_DIR_atmlib_mpl_profile_storage := $(ATM_ROOT)/src/atmlib/atmlib_mpl_profile_storage/src

LIBRARIES_DIR_atmlib_mpl_profile_message := $(ATM_ROOT)/src/atmlib/atmlib_mpl_profile_message/src

LIBRARIES_DIR_atmlib_mpl_blacklist_message := $(ATM_ROOT)/src/atmlib/atmlib_mpl_blacklist_message/src

LIBRARIES_DIR_atmlib_mpl_ca_data := $(ATM_ROOT)/src/atmlib/atmlib_mpl_ca_data/src

LIBRARIES_DIR_atmlib_mpl_disk_man := $(ATM_ROOT)/src/atmlib/atmlib_mpl_disk_man/src

LIBRARIES_DIR_atmlib_mpl_report := $(ATM_ROOT)/src/atmlib/atmlib_mpl_report/src

LIBRARIES_DIR_atm_wrapper := $(ATM_ROOT)/src/atmlib/wrapper/src

ifneq ($(NDS_BUILD_TYPE_atm),)
ifneq ($(NDS_BUILD_TYPE_atm), release)
	COMPONENT_CC_INHERITABLE_DEFINES += ATM_CONFIG_DEBUG_ON
endif
endif

ifeq ($(ATM_TEST_ENV),YES) 
 COMPONENT_CC_INHERITABLE_DEFINES += ATM_TEST_ENV_
endif