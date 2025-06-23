include $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/defines.mk

export RNC_MK_CFG_USE_NATIVE_ALLOCATES_MEMORY:=NO
export RNC_MK_CFG_USE_IP_ADAPTOR:=YES
export RNC_MK_CFG_USE_IP_ADAPTOR_VER:=1

### else
ifeq ($(FEATURE_LINEAR_DAI), used)
export RNC_MK_CFG_USE_DVB_ADAPTOR:=YES
else
ifeq ($(FEATURE_DAI_SDK), used)
export RNC_MK_CFG_USE_DVB_ADAPTOR:=YES
ifeq ($(DISABLE_NETWORK_SUPPORT),used)
export RNC_MK_CFG_USE_IP_ADAPTOR:=NO
endif
else
export RNC_MK_CFG_USE_DVB_ADAPTOR:=NO
endif
endif
### endif

ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
export RNC_MK_CFG_USE_MW_ADAPTOR:=YES
else
# need not build MW adapther if only PPM is enabled
export RNC_MK_CFG_USE_MW_ADAPTOR:=NO
endif
export RNC_MK_CFG_USE_URCM_ADAPTOR:=NO

### BEGIN_IRIS_DATA_TMS_PAM
### PURPOSE: To configure RNC IP/DVB adaptor based on the platform define for IRIS.
ifeq ($(IRIS_DATA_TMS_PAM), used)
export RNC_MK_CFG_USE_DVB_ADAPTOR:=YES
ifeq ($(IRIS_DATA_TMS_PAM_DISABLE_IP),used)
export RNC_MK_CFG_USE_IP_ADAPTOR:=NO
endif
endif
### END_IRIS_DATA_TMS_PAM