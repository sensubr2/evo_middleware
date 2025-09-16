#  Copyright (C) 2003  : NDS Ltd.

#  P R O P R I E T A R Y        C O N F I D E N T I A L

#  The copyright of this document is vested in NDS Ltd. without whose prior
#  written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.

#  ===========================================================================
#  \Common Makefile for Mediastreamer. This makefile lists all the generic
#  source files, includes and defines. This file will be included by all
#  project-specific makefile, which will define appropriate make-variables
#  beforehand in order to cater the requested MediaStreamer profile.

#  ===========================================================================
#  VSS file:    $Workfile: $    $Revision: $
#  VSS last change:    $Author: $    $Date: $    $Modtime: $

#\******************************************************************************/

#
# sub-components that this component relies on, if such exist
# the components must be compiled before this one
#
DEPENDANT_COMPONENTS := \

# redefine or add variables received from the makefile that called us
# so that we could add more compiler flags needed specifically
# for this component.
#
# XTVFS_CONFIG_POSIX_IO - flag for disabling the warnings in xtvfsapi.h
# redefinition of S_IFREG, S_IFDIR
#
CPPDEFINES += \
XTVFS_CONFIG_POSIX_IO

ifeq ($(SYSTEM_TYPE), fusion)
CPPDEFINES += SYSTEM_TYPE_FUSION
else
ifeq ($(SYSTEM_TYPE), mor_cdi)
CPPDEFINES += SYSTEM_TYPE_MOR_CDI
else
ifeq ($(SYSTEM_TYPE), mha)
CPPDEFINES += SYSTEM_TYPE_MHA
else
$(error SYSTEM_TYPE not defined)
endif
endif
endif



# need compilation flag for issue 10, as the MOR tree doesn't work
# with M4 drivers when compiled with issue 10.
# so new code should compile with old CDI definitions.
ifdef CDI_ISSUE_10_SUPPORT
ifeq ($(CDI_ISSUE_10_SUPPORT), true)
CPPDEFINES+= CDI_ISSUE_10_SUPPORT
else
ifneq ($(CDI_ISSUE_10_SUPPORT), false)
$(warning "CDI_ISSUE_10_SUPPORT=$(CDI_ISSUE_10_SUPPORT)" is not valid)
endif
endif
endif

ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
ifeq ($(XTVSER_FEATURE_SUPPORT_4K_DRIVE), true)
CPPDEFINES+= XTVSER_FEATURE_SUPPORT_4K_DRIVE
endif
endif

ifdef XTVSER_FEATURE_SAM
ifeq ($(XTVSER_FEATURE_SAM), true)
CPPDEFINES+= XTVSER_FEATURE_SAM
endif
endif

ifdef MS_ENABLE_LONG_URL
ifeq ($(MS_ENABLE_LONG_URL), true)
CPPDEFINES += ENABLE_LONG_URL
endif
endif

ifdef MS_CONFIG_NO_SYSTEM_STRING
ifeq ($(MS_CONFIG_NO_SYSTEM_STRING), true)
CPPDEFINES+= MS_CONFIG_NO_SYSTEM_STRING
endif
endif

ifdef MS_DEBUG_TO_PRINTF
CPPDEFINES+= MS_DEBUG_TO_PRINTF
# for now we always print err and warnings, regardles of ms debug level */
CPPDEFINES+= MS_DEBUG_TO_PRINTF_ERR1
CPPDEFINES+= MS_DEBUG_TO_PRINTF_ERR2
CPPDEFINES+= MS_DEBUG_TO_PRINTF_WARN1
CPPDEFINES+= MS_DEBUG_TO_PRINTF_WARN2


ifndef MS_DEBUG_LEVEL
MS_DEBUG_LEVEL=high
endif
endif

ifdef MS_DEBUG_LEVEL
ifeq ($(MS_DEBUG_LEVEL), full)
$(warning "ms_debug level is full")
CPPDEFINES+= XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_MAX
CPPDEFINES+= MS_DEBUG_TO_PRINTF_TRACE1
CPPDEFINES+= MS_DEBUG_TO_PRINTF_TRACE2
CPPDEFINES+= MS_DEBUG_TO_PRINTF_TRACE3
else
ifeq ($(MS_DEBUG_LEVEL), high)
$(warning "ms_debug level is high")
CPPDEFINES+= XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE2
CPPDEFINES+= MS_DEBUG_TO_PRINTF_TRACE1
CPPDEFINES+= MS_DEBUG_TO_PRINTF_TRACE2
else
ifeq ($(MS_DEBUG_LEVEL), normal)
$(warning "ms_debug level is normal")
CPPDEFINES+= XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1
CPPDEFINES+= MS_DEBUG_TO_PRINTF_TRACE1
else
ifeq ($(MS_DEBUG_LEVEL), none)
CPPDEFINES+= XDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_NONE
else
# error - unknown flag
$(warning "MS_DEBUG_LEVEL=$(MS_DEBUG_LEVEL)" is not valid)
$(warning To compile with with full debug   (TRACE3) "MS_DEBUG_LEVEL=full")
$(warning To compile with with high debug   (TRACE2) "MS_DEBUG_LEVEL=high")
$(warning To compile with with normal debug (TRACE1) "MS_DEBUG_LEVEL=normal")
$(warning To compile without debug          (NONE)   "MS_DEBUG_LEVEL=none")
$(error )
endif
endif
endif
endif
endif


ifdef MS_DEBUG_CONTINUE_AFTER_ASSERT
ifeq ($(MS_DEBUG_CONTINUE_AFTER_ASSERT), true)
CPPDEFINES+=MS_DEBUG_CONTINUE_AFTER_ASSERT
endif
endif

ifdef MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR
ifeq ($(MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR), true)
CPPDEFINES+=MS_DUMP_KERNEL_DEBUG_ON_CDI_ERROR
endif
endif

ifneq ($(PC_COMPILATION), true)
ifeq ($(MS_TEST_HOOKS_ENABLED), true)
CPPDEFINES+=MS_TEST_HOOKS_ENABLED
CPPINCLUDES += test/cunit/inc/
endif
endif

ifeq ($(PROFILE), true)
SRC_DIR=src.Preprocessed
CPPINCLUDES += tools/profiler/inc
DEPENDANT_COMPONENTS += tools/profiler
endif

ifeq ($(MS_ENABLE_MSYNC_DISABLED_DRIVER_SUPPORT),true)
CPPDEFINES += ENABLE_MSYNC_DISABLED_DRIVER_SUPPORT
endif

#
# source files
#
SRCS := \
pacer.cpp \
ms_common.cpp \
ms_version.c \
ms_utils.cpp \
event_mgr.cpp \
memory_mgr.cpp \
watchdog.cpp \
hfifo.cpp \
buffer_mgr.cpp \
timer.cpp \
item_mgr.cpp \
item.cpp \
filter_chain_factory.cpp \
filter.cpp \
destpull.cpp \
destpush.cpp \
srcpull.cpp \
srcpush.cpp \
initerm.cpp \
graph_engine.cpp \
graphs.c \
ms_staticlist.c \
frontend_server.c \
ms_port_common.c \
destination.cpp \
ms_xdebug.c \
thread_params_common.c \
trace_association.cpp \
shared_filter.cpp

SRCS += secure_buffer_mgr.cpp

ifeq ($(PC_COMPILATION), true)
SRCS += ../simulators/xi64_stub/src/xi64h_orig.c
SRCS += ../simulators/cnpmon_sim/cnpmon_sim.c
SRCS += ../simulators/xtvfs_stub/src/XtvFsPc.c
SRCS += http_server_simulator.c
SRCS += ../simulators/metadata_sim/src/metaData_simulator.c
SRCS += ../simulators/network_helper_sim/src/networkHelper_simulator.c
endif


ifeq (true, $(findstring true, $(MS_ENABLE_TRANSCODING)$(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)))
SRCS += outputbuffer.cpp child_remux.cpp
else
SRCS += remux.cpp
endif

ifeq ($(MS_ENABLE_DTT),true)
CPPDEFINES += ENABLE_DTT #general dtt define
SRCS += dtt.cpp
ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif
ifeq ($(ENABLE_MS_DTT_TEST),true)
CPPDEFINES += MS_DTT_TEST #should be on only if this is an internal MS test for DTT
SRCS += ../simulators/dtt_sim/src/dtt_simulator.cpp
SRCS += udp_net_layer.cpp
SRCS += net_layer.cpp
endif
endif

#Any DRM profile (NAGRA or VIDEOGUARD)
ifeq ($(MS_ENABLE_DRM), true)
CPPDEFINES += MS_ENABLE_DRM


SRCS += drm_pull.cpp


SRCS +=drm_client.cpp \
	drm_push.cpp\
       cmd_manager.cpp

ifneq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif

ifeq ($(MS_ENABLE_EVOLUTION_DRM_RECORD_PB), true)
CPPDEFINES += MS_ENABLE_EVOLUTION_DRM_RECORD_PB
endif #MS_ENABLE_EVOLUTION_DRM_RECORD_PB = true

endif #MS_ENABLE_DRM=true

#NAGRA DRM profile with GPDMA (UPC)
ifeq ($(MS_ENABLE_DRM_WITH_GPDMA), true)
CPPDEFINES += MS_ENABLE_DRM_WITH_GPDMA
SRCS += drm_gpdma_client.cpp

ifeq ($(ENABLE_NAGRA_DRM_SIM), true)
CPPDEFINES += ENABLE_NAGRA_DRM_SIM
SRCS += cdi_sim.c
endif #ENABLE_NAGRA_DRM_SIM=true

endif #MS_ENABLE_DRM_WITH_GPDMA=true

#Any DRM profile without GPDMA
ifeq ($(MS_ENABLE_DRM_WITH_CRYPTO_DMA), true)
CPPDEFINES += MS_ENABLE_DRM_WITH_CRYPTO_DMA

ifeq ($(SYSTEM_TYPE), fusion)
SRCS += drm_license_store.cpp \
	drm_license_mgr.cpp
endif #SYSTEM_TYPE=fusion

SRCS += drm_license_store.cpp \
	drm_license_mgr.cpp

SRCS += drm_vgc_client.cpp

ifeq ($(MS_DRM_VIDEOGUARD_SIM), true)
include $(SIMULATOR_MAKEFILE_INCLUDE_PATHS)/drm_vgc_sim/src.mk
$(warning "DRM simulator is turned on")
CPPINCLUDES += $(SIMULATOR_MAKEFILE_INCLUDE_PATHS)/drm_vgc_sim/drm_inc
CPPDEFINES += MS_DRM_VIDEOGUARD_SIM
endif #MS_DRM_VIDEOGUARD_SIM

ifeq ($(MS_MSM_INDEXER_SIM), true)
include $(SIMULATOR_MAKEFILE_INCLUDE_PATHS)/msm_indexer_sim/src.mk
endif #MS_MSM_INDEXER_SIM

endif #MS_ENABLE_DRM_WITH_CRYPTO_DMA=true


ifeq ($(ENABLE_SECONDARY_SCRAMBLING), true)
ifeq ($(ENABLE_PVR), true)
SRCS += position_tracker.cpp
CPPDEFINES += ENABLE_SECONDARY_SCRAMBLING
endif #ENABLE_PVR=true

else
ifeq ($(ENABLE_PVR), true)
SRCS += security.cpp
endif # enable pvr
endif # ENABLE_SECONDARY_SCRAMBLING

##################
# Dynamic        #
##################
ifeq ($(ENABLE_PVR), true)
ifeq ($(ENABLE_DYNAMIC), true)
SRCS += splicer.cpp \
	splicer_mgr.cpp \
	injection_limiter.cpp \
	esp.cpp
CPPDEFINES += ENABLE_DYNAMIC
endif #ENABLE_DYNAMIC
endif #ENABLE_PVR=true

def_export_fusion =
ifeq ($(MS_STREAM_EXPORT_FUSION), true)
	def_export_fusion = yes
endif
ifeq ($(MS_ENABLE_SMOOTH_STREAMING), true)
ifeq ($(MS_PROJECT), fusion)
	def_export_fusion = yes
endif
endif

#
# Shared Planner server side
#
ifdef def_export_fusion
COMPONENT_CC_DEFINES += MS_STREAM_EXPORT_FUSION
SRCS += ms_export_imp.cpp\
	buff_dest.cpp \
	net_manager.cpp \
	net_layer.cpp \
	http_net_layer.cpp

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif

endif


#
# Shared Planner client side
#
ifeq ($(MS_STREAM_IMPORT_FUSION), true)
COMPONENT_CC_DEFINES += MS_STREAM_IMPORT_FUSION
SRCS += ms_export_imp.cpp\
	net_manager.cpp \
	net_layer.cpp \
	http_net_layer.cpp \
	command_handler.cpp \
	pull_netsrc.cpp \
	net_tag_header.cpp

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif
endif

#
# Shared Planner server side for Mor platform (only api changes)
#
ifeq ($(MS_STREAM_EXPORT_MOR), true)
COMPONENT_CC_DEFINES += MS_STREAM_EXPORT_MOR
SRCS += ms_export_imp.cpp\
	buff_dest.cpp
endif

#
# Shared Planner server side simulator
#
ifeq ($(MS_STREAM_EXPORT_SIM), true)
COMPONENT_CC_DEFINES += MS_STREAM_EXPORT_SIM
SRCS += sp_srv_sim.c
endif

##################
# High level API #
##################

ifeq ($(HIGH_API), msmcon)
SRCS += ms_sys_init.c \
ms_fusion.cpp \
truncate.c \
ms_sp.cpp \
ms_deviceman.cpp \
ms_fusion_network.cpp \
ms_pbag.cpp


# the file is a module that holds fusion specific connection parameters
SRCS += fusion_connection_parameters.c

ifeq ($(ENABLE_DYNAMIC), true)
SRCS += ms_splice_fusion.cpp
endif
else

ifeq ($(HIGH_API), xtt432)
ifeq ($(ENABLE_DYNAMIC), true)
# the file is a module that holds ms specific connection parameters
SRCS += ms_connection_parameters.c
SRCS += ms_splicing.cpp
endif # dynamic
SRCS += ms.cpp \
ms_mor.cpp


else
# error - unknown flag
$(warning "HIGH_API=$(HIGH_API)" is not valid)
$(warning To compile with MSM_MediaConn High Level API "HIGH_API=msmcon")
$(warning To compile with the good old XTT432 API "HIGH_API=xtt432")
$(error )
endif #xtt432
endif #msmcon

#################
# Porting Layer #
#################

ifeq ($(MS_PORT), xnds_posix)
SRCS += ms_port_xnds.c  ms_port_posix_common.c
else
ifeq ($(MS_PORT), posix_only)
SRCS += ms_port_posix.c ms_port_posix_common.c
else
ifeq ($(MS_PORT), fusion)
SRCS += ms_port_threads_fusion2.c ms_port_posix_common.c
else
ifeq ($(MS_PORT), xnds_nonposix)
SRCS += ms_port_nonposix.c
else
# error - unknown flag
$(warning "MS_PORT=$(MS_PORT)" is not valid)
$(warning To compile with ms port above xnds and posix \
"MS_PORT=xnds_posix")
$(warning To compile with ms port above posix only \
"MS_PORT=posix_only")
$(warning To compile with ms port above fusion2 sysutils only \
"MS_PORT=fusion")
$(warning To compile with ms port above xnds but NOT posix \
"MS_PORT=xnds_nonposix")
$(error )
endif #xnds_nonposix
endif #fusion
endif #posix only
endif #xnds_posix

############################
# Virtual FS Porting Layer #
############################

ifeq ($(MS_PORT_VFS), mfs)
SRCS += ms_port_vfs_mfs.c
else
ifeq ($(MS_PORT_VFS), stub)
SRCS += ms_port_vfs_stub.c
else
# error - unknown flag
$(warning "MS_PORT_VFS=$(MS_PORT_VFS)" is not valid)
$(warning To compile with ms virtual fs port to MFS (fusion) \
"MS_PORT_VFS=mfs")
$(warning To compile with ms virtual fs port stub \
"MS_PORT_VFS=stub")
$(error )
endif #use mfs
endif #use stub

#
# Memory Allocation
#
ifeq ($(MS_MEM_ALLOC), fusion2_memman)
SRCS += ms_port_mem_fusion2.c
else
ifeq ($(MS_MEM_ALLOC), os_malloc)
SRCS += ms_port_mem_os.c
else
ifeq ($(MS_MEM_ALLOC), static)
SRCS += ms_port_mem_static.c
else
# error - unknown flag
$(warning "MS_MEM_ALLOC=$(MS_MEM_ALLOC)" is not valid)
$(warning To compile with fusion2 memman memory allocator \
"MS_MEM_ALLOC=fusion2_memman")
$(warning To compile with OS supplied malloc function \
"MS_MEM_ALLOC=os_malloc")
$(warning To compile with static memory allocation \
"MS_MEM_ALLOC=static")
$(error )
endif #fusion2_memman memory allocator
endif #OS supplied memory allocator
endif #static memory allocation

#
# Project
#
ifeq ($(MS_PROJECT), fusion)
SRCS += thread_params_fusion.c
else
ifeq ($(MS_PROJECT), mor) # todo, define thread params for mor
SRCS += thread_params_mor.c
else
ifeq ($(MS_PROJECT), fosh)
SRCS += thread_params_fusion.c
else
ifeq ($(MS_PROJECT), mha)
SRCS += thread_params_mor.c
else
# error - unknown flag
$(warning "MS_PROJECT=$(MS_PROJECT)" is not valid)
$(warning To compile with configuration of fusion project \
"MS_PROJECT=fusion")
$(warning To compile with configration of mor xtv6 project \
"MS_PROJECT=mor")
$(warning To compile with configration of FOSH project \
"MS_PROJECT=fosh")
$(error )
endif #fosh
endif #mor
endif #fusion
endif #mha

############################
# Config MGR               #
############################

ifeq ($(MS_PORT_CONFIG_MGR), fusion)
SRCS += config_mgr_port_fusion.c
else
ifeq ($(MS_PORT_CONFIG_MGR), ms)
SRCS += config_mgr_port_ms.c
else
# error - unknown flag
$(warning "MS_PORT_CONFIG_MGR=$(MS_PORT_CONFIG_MGR)" is not valid)
$(warning To compile with ms config manager (non-fusion) \
"MS_PORT_CONFIG_MGR=ms")
$(warning To compile with ms fusion config manager (system config API) \
"MS_PORT_CONFIG_MGR=fusion")
$(error )
endif #use ms
endif #use fusion

##########################
# DEVICES RELATED PARAMS #
##########################

#
# Whether MS is using devices (demux, decoder)
#
#in progressive download only, not using devices
ifeq ($(USING_DEVICES), false)
# error - can not be PVR or network client without devices (demux, decoder)
$(warning "ATTENTION: USING_DEVICES was set to false. \
Ignoring following flags: DEVICE_RESOLVER, CDI_PROXY, CDI_VERSION")

ifeq (true, $(findstring true, $(ENABLE_PVR)$(ENABLE_NETWORK_CLIENT)))
$(warning "USING_DEVICES should be set to true for selected features")
$(error )
endif
else
ifeq ($(USING_DEVICES), true)

CPPDEFINES += USING_DEVICES
#
# Common files and definitions when using devices
#
SRCS += cdi_server.c \
	display_chunk.cpp \
	ioctl_debug.c \
	device_resolver_common.c

#
# Device Resolver
#
ifeq ($(MIDDLEWARE), core)
SRCS +=  ms_es_filter_proxy_to_core.c
ifeq ($(ENABLE_DYNAMIC), true)
SRCS +=  ms_clocksync_proxy_to_core.c
endif #ENABLE_DYNAMIC
ifeq ($(CDI_PROXY), stub)
SRCS +=  device_resolver_stub.c
else
SRCS +=  device_resolver_core_mdm.c
endif

else
ifeq ($(MIDDLEWARE), fusion2)
ifeq ($(PC_COMPILATION), true)
SRCS += device_resolver_pc.c
SRCS += ms_es_filter_proxy_to_pc.c
SRCS += ../simulators/cdi_simulator/src/ms_pc.c
SRCS += ../simulators/metadata_sim/meta_prp_sim.c
SRCS += ../simulators/systemconfig_sim/src/systemconfig_sim.c
CPPINCLUDES += ../simulators/systemconfig_sim/inc
CPPINCLUDES += ../simulators/cdi_simulator/inc
else
SRCS += device_resolver_f2_mdm.c
SRCS +=	ms_es_filter_proxy_to_fusion.c
endif #PC_COMPILATION
else
ifeq ($(MIDDLEWARE), fosh)
SRCS += device_resolver_fosh_mw.c \
	ms_es_filter_proxy_to_fosh_mw.c
ifeq ($(ENABLE_DYNAMIC), true)
SRCS += ms_clocksync_proxy_to_fosh_mw.c
endif #ENABLE_DYNAMIC
else
ifeq ($(MIDDLEWARE), mha)
SRCS += device_resolver_core_mdm.c \
	ms_es_filter_proxy_to_mha.c
else
ifeq ($(MIDDLEWARE), xtv_ll)
SRCS += device_resolver_test_chain.c
CPPINCLUDES += simulators/smp_stub/inc
else
# error - unknown flag
$(warning "MIDDLEWARE=$(MIDDLEWARE)" is not valid)
$(warning To compile with core middleware \
"MIDDLEWARE=core")
$(warning To compile with fusion2 middleware \
"MIDDLEWARE=fusion2")
$(warning To compile with fosh middleware \
"MIDDLEWARE=fosh")
$(warning To compile with test_chain middleware \
"MIDDLEWARE=xtv_ll")
$(error )
endif #core_mdm device resolver
endif #fusion2_mdm device resolver
endif #fosh device resolver
endif #mha device resolver
endif #test_chain device resolver

#
# CDI proxy
#
ifeq ($(CDI_PROXY), fusion2_mpm)
SRCS += ms_cdi_proxy_2_mpm.c
else
ifeq ($(CDI_PROXY), icdip)
SRCS += ms_cdi_proxy_2_icdip.c
# define due to CQ1055551
CPPDEFINES += CDI_PROXY_STEP_MONITOR_HACK
else
ifeq ($(CDI_PROXY), fosh)
SRCS += ms_cdi_proxy_2_fosh.c
# define due to CQ1055551
CPPDEFINES += CDI_PROXY_STEP_MONITOR_HACK
else
ifeq ($(CDI_PROXY), mhap)
SRCS += ms_cdi_proxy_2_mhap.c
# define due to CQ1055551
CPPDEFINES += CDI_PROXY_STEP_MONITOR_HACK
else
ifeq ($(CDI_PROXY), stub)
SRCS += ms_cdi_proxy_2_stub.c
CPPINCLUDES+=./simulators/smp_stub/inc
else
ifeq ($(CDI_PROXY), pc)
SRCS += ms_cdi_proxy_2_pc.c
else
# error - unknown flag
$(warning "CDI_PROXY=$(CDI_PROXY)" is not valid)
$(warning To compile with fusion2 mdm cdi proxy \
"CDI_PROXY=fusion2_mdm")
$(warning To compile with iCDIP cdi proxy \
"CDI_PROXY=icdip")
$(warning To compile with fosh cdi proxy \
"CDI_PROXY=fosh")
$(warning To compile with ms cdi proxy stub directly\
"CDI_PROXY=stub")
$(error )
endif #pc compilation
endif #internal ms cdi proxy stub
endif #iCDIP cdi prxy fosh
endif # CDI proxy for MHA
endif #iCDIP cdi proxy
endif #fusion2_mdm cdi proxy

#
# ESP Proxy
#
ifeq ($(ENABLE_DYNAMIC), true)
ifeq ($(ENABLE_ESP_STUB), true)
include $(SIMULATOR_MAKEFILE_INCLUDE_PATHS)/esp_sim/src.mk
include $(SIMULATOR_MAKEFILE_INCLUDE_PATHS)/alarm_sim/src.mk
else
ifeq ($(CDI_PROXY), fusion2_mpm)
SRCS += ms_esp_proxy_to_mpm.c
else
ifeq ($(CDI_PROXY), icdip)
SRCS += ms_esp_proxy_to_icdip.c
else
ifeq ($(CDI_PROXY), pc)
SRCS += ms_esp_proxy_to_pc.c
endif # pc
endif # icdip
endif # fusion
endif # stub
endif # ENABLE_DYNAMIC

#
# for printing ioctl debug printouts
# set MS_IOCTL_DEBUG=true on the make command line,
# else NO ioctl debug printouts will be displayed
#
ifdef MS_IOCTL_DEBUG
ifeq ($(MS_IOCTL_DEBUG), true)
CPPDEFINES += MS_IOCTL_DEBUG
else
ifneq ($(MS_IOCTL_DEBUG), false)
# error - uknown flag
$(warning MS_IOCTL_DEBUG=$(MS_IOCTL_DEBUG) is not valid)
$(warning To compile for printing ioctl debug define MS_IOCTL_DEBUG=true)
$(warning To compile for not printing ioctl debug define MS_IOCTL_DEBUG=false)
$(error )
endif
endif
endif

else # USING_DEVICES is neither true nor false
# error - unknown flag
$(warning "USING_DEVICES=$(USING_DEVICES)" is not valid)
$(warning "To compile MediaStreamer using devices (demux, decoders) " \
"set USING_DEVICES=true")
$(warning "To compile MediaStreamer without using devices (demux, decoders) " \
"set USING_DEVICES=false")
$(error )
endif #ifdef USING_DEVICES=true
endif #ifdef USING_DEVICES=false


##########################
# MediaStreamer Features #
##########################
ifeq ($(PC_COMPILATION), true)
COMPONENT_CC_DEFINES+= FIFO_NAME=\"./ms_fifo\"
else
COMPONENT_CC_DEFINES+= FIFO_NAME=\"/fifo/ms_fifo\"
endif


ifeq ($(MS_PORT_CONFIG_TO_MEM), false)
ifeq ($(PC_COMPILATION), true)
COMPONENT_CC_DEFINES+= \
        CONFIG_FILE=\"./MS.CFG\"
else
CPPDEFINES += CONFIG_FILE=\"/NDS/config/MS.CFG\"
endif
else
ifneq ($(MS_PORT_CONFIG_TO_MEM), true)
# error - uknown flag
$(warning MS_PORT_CONFIG_TO_MEM=$(MS_PORT_CONFIG_TO_MEM) is not valid)
$(warning To compile config in memory use MS_PORT_CONFIG_TO_MEM=true)
$(warning To compile config file use MS_PORT_CONFIG_TO_MEM=false)
$(error )
endif
endif

# Enable printf debug lines
ifeq ($(MS_PRINTF_ENABLED), true)
CPPDEFINES += MS_PRINTF_ENABLED
endif

# Enable stack size check
# KTAL: currently the stack check itself is done in
#       XDEBUG component, with every debug line printed,
#       and is enabled only for debug build.
# IMPORTANT NOTE: Must use XDEBUG eclipses for STACK_CHECK_GENERAL !
ifeq ($(MS_STACK_CHECK_ENABLED), true)
CPPDEFINES += ENABLE_STACK_CHECK
endif

ifeq ($(MS_ENABLE_UDP_CLIENT),true) #should change this to basic client
CPPDEFINES += ENABLE_UDP_CLIENT
SRCS += net_layer.cpp \
	pull_netsrc.cpp \
	net_tag_header.cpp \
	http_net_layer.cpp \
	udp_net_layer.cpp \
	udp_transition_controller.cpp

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif
endif #MS_ENABLE_UDP_CLIENT==true


# For local IPTV
ifeq ($(MS_ENABLE_IPTV_LIVE),true)
CPPDEFINES += ENABLE_IPTV_LIVE

# check if we are running under ms test and add the appropriate flag
ifeq ($(MS_ENABLE_IPTV_LIVE_HIJACKS),true)
CPPDEFINES += ENABLE_IPTV_LIVE_HIJACKS
endif

SRCS += net_layer.cpp \
        pull_netsrc.cpp \
        net_tag_header.cpp \
        http_net_layer.cpp \
        udp_net_layer.cpp \
	ms_mdm_registration.cpp

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif
endif #MS_ENABLE_IPTV_LIVE==true


#
# Playback From Network (HTTP)
#
ifeq ($(MS_ENABLE_STREAM_FROM_NETWORK),true) #should change this to http
CPPDEFINES += ENABLE_STREAM_FROM_NETWORK
SRCS += net_layer.cpp \
	http_net_layer.cpp \
	command_handler.cpp \
	pull_netsrc.cpp \
	client_transition_controller.cpp \
	net_tag_header.cpp \
	streaming_sync.cpp \
	decoder_sync.cpp \
	udp_net_layer.cpp

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif
endif #stream_from_network==true

#
# Playback From Network (FLM)
#

ifeq ($(MS_ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK),true) #should change this to http
CPPDEFINES += ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
SRCS += net_layer.cpp \
	flm_net_layer.cpp \
	pull_horizontal_netsrc.cpp \
	repeater.cpp

ifeq ($(MS_FLM_SIM), true)
SRCS += ../simulators/flm_simulator/src/flm_simulator.c
# the define can be later removed when the proper test env is ready
# currently flm_sim is working on the event_mgr thread, and thus, its
# callbacks are calling EVENTMGR_CallNfyFunc() on the event mgr.
CPPDEFINES+= MS_FLM_SIM
endif

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif
endif #enable stream from network (FLM)

#
# Positioner tracker is required when PVR with DRM is enabled
#
ifeq ($(MS_ENABLE_EVOLUTION_DRM_RECORD_PB),true)
ifeq (position_tracker.cpp, $(findstring position_tracker.cpp, $(SRCS)))
$(warning "position_tracker.cpp already included, no need to add to SRCS")
else
SRCS += position_tracker.cpp
endif
endif

#
# Streaming to Network
#
ifeq ($(MS_ENABLE_STREAM_TO_NETWORK),true)
CPPDEFINES += ENABLE_STREAM_TO_NETWORK
SRCS += net_layer.cpp \
        http_net_layer.cpp \
	netdest.cpp \
	command_handler.cpp \
	net_tag_header.cpp \
	hub.cpp \
	net_requests_mgr.cpp \
	GwToHorizontal_transition_controller.cpp \
	pmt_injector.cpp \
	range_limiter.cpp
ifeq (position_tracker.cpp, $(findstring position_tracker.cpp, $(SRCS)))
$(warning "position_tracker.cpp already included, no need to add to SRCS")
else
SRCS += position_tracker.cpp
endif

ifeq ($(MS_ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD),true)
CPPDEFINES += ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
endif

ifeq ($(MS_ENABLE_LIVE_STREAMING_PASSTHROUGH_CD),true)
CPPDEFINES += ENABLE_LIVE_STREAMING_PASSTHROUGH_CD
endif

ifeq ($(MS_ENABLE_REMUX_SHARING),true)
CPPDEFINES += ENABLE_REMUX_SHARING
endif
ifeq ($(MS_ENABLE_MDI_RECORD_SYNC),true)
CPPDEFINES += ENABLE_MDI_RECORD_SYNC
SRCS += indexing_sync.cpp
endif

ifeq ($(MS_ENABLE_MEDIA_GATEWAY_SERVER),true)
CPPDEFINES += ENABLE_MEDIA_GATEWAY_SERVER
endif

ifeq ($(MS_ENABLE_TRANSCODING), true)
CPPDEFINES += ENABLE_TRANSCODING
SRCS += transcoder.cpp\
	transcoder_eof_sync.cpp\
	ms_transcoding_mor.cpp
ifeq ($(HIGH_API), msmcon)
SRCS += ms_transcoding_fusion.cpp
endif
ifeq ($(ENABLE_EVOLUTION_TRANSCODING), true)
CPPDEFINES += \
ENABLE_EVOLUTION_TRANSCODING
endif
endif

ifeq ($(MS_ENABLE_SIDELOADING), true)
CPPDEFINES += ENABLE_SIDELOADING
SRCS += soft_rasp.cpp
ifeq ($(MS_ENABLE_DRM_WITH_CRYPTO_DMA), true)
ifeq (drm_license_store.cpp, $(findstring drm_license_store.cpp, $(SRCS)))
$(warning "drm_license_store.cpp already included, no need to add to SRCS")
else
SRCS += drm_license_store.cpp
endif
ifeq (drm_license_mgr.cpp, $(findstring drm_license_mgr.cpp, $(SRCS)))
$(warning "drm_license_mgr.cpp already included, no need to add to SRCS")
else
SRCS += drm_license_mgr.cpp
endif
endif # MS_ENABLE_DRM_WITH_CRYPTO_DMA
endif # MS_ENABLE_SIDELOADING

ifeq ($(MS_ENABLE_TRANSFER_TO_NET), true)
CPPDEFINES += ENABLE_TRANSFER_TO_NET
endif

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif

endif # MS_ENABLE_STREAM_TO_NETWORK

#
# Network Client
#
# for a box with client network support ENABLE_NETWORK_CLIENT=true
# otherwise set ENABLE_NETWORK_CLIENT=false
ifeq ($(ENABLE_NETWORK_CLIENT), true)
CPPDEFINES += ENABLE_NETWORK_CLIENT
SRCS += netsrc.c
ifeq ($(ENABLE_VOD_SECURITY),true)
CPPDEFINES += ENABLE_VOD_SECURITY
SRCS +=  vod_security.c
endif
# if client uses sml network layer NET_LAYER=sml
# if udp  set NET_LAYER=udp, if rtp set NET_LAYER=rtp
ifeq ($(NET_LAYER), sml)
CPPDEFINES += NET_LAYER_SML
SRCS += sml_recv_server.c
else # NET_LAYER_SML!=sml
ifeq ($(NET_LAYER), udp)
SRCS += udp_recv_server.c
else
ifeq ($(NET_LAYER), rtp)
CPPDEFINES+=USING_RTSP_SERVER
CPPDEFINES+=BITBAND_RTP
SRCS += ipdatagram_rtp_recv_server.c
$(warning ipdatagram_rtp_recv_server requires llist code that does not exist, see MSCQ506655 )
$(error )

#
# ipdatagram reader stub
#
ifeq ($(IPDG), stub)
CPPDEFINES += USE_IPDG_SIMULATOR
else
ifneq ($(IPDG), real)
# error - uknown flag
$(warning IPDG=$(IPDG) is not valid)
$(warning To compile for real ipdatagreamreader device, set  IPDG=real)
$(warning To compile for using ipdatagram simulator, set  IPDG=stub)
$(error )
endif
endif

else # NET_LAYER!=udp
# error - unknown flag
$(warning NET_LAYER=$(NET_LAYER) is not valid)
$(warning To compile with sml NET_LAYER define NET_LAYER=sml)
$(warning To compile with udp NET_LAYER define NET_LAYER=udp)
$(warning To compile with rtp NET_LAYER define NET_LAYER=rtp)
$(error )
endif #rtp
endif #udp
endif #sml

# if using Linux network stack NET_STACK=linux
# if using CDI ipfrontend NET_STACK=cdi
ifeq ($(NET_STACK), linux)
ifneq ($(NET_LAYER), udp)
$(warning "for now NET_STACK=linux must go with NET_LAYER=udp")
$(error )
endif #net_layer udp

else # NET_STACK!=linux
ifeq ($(NET_STACK), cdi)
ifneq ($(NET_LAYER), rtp)
$(warning "for now NET_STACK=cdi must go with NET_LAYER=rtp")
$(error )
endif #net_layer rtp
else # NET_STACK!=cdi
# error - unknown flag
$(warning NET_STACK=$(NET_STACK) is not valid)
$(warning To compile with linux network stack NET_STACK define NET_STACK=linux)
$(warning To compile with cdi network stack  NET_STACK define NET_STACK=cdi)
$(error )
endif #cdi
endif #linux

else # ENABLE_NETWORK_CLIENT != true
ifeq ($(ENABLE_NETWORK_CLIENT), false)
else #ENABLE_NETWORK_CLIENT != false
# error - uknown flag
$(warning ENABLE_NETWORK_CLIENT=$(ENABLE_NETWORK_CLIENT) is not valid)
$(warning "To compile with client network support define \
ENABLE_NETWORK_CLIENT=true")
$(warning "To compile without client network support define \
ENABLE_NETWORK_CLIENT=false")
$(error )
endif #client=false
endif #client=true


#
# Network Server
#
# for a box with server network support ENABLE_NETWORK_SERVER=true
# otherwise set ENABLE_NETWORK_SERVER=false
$(warning "ENABLE_NETWORK_SERVER=$(ENABLE_NETWORK_SERVER)")
ifeq ($(ENABLE_NETWORK_SERVER), true)
$(warning "ADDING relevent file ")
CPPDEFINES += ENABLE_NETWORK_SERVER
# if server uses sml network layer NET_LAYER=sml
# otherwise set NET_LAYER=udp
# currently netdest.cpp supports only SML, hence it is compiled only if
# NET_LAYER=sml
SRCS += \
pacer.cpp \
netdest.cpp
#sml_send_server.c
# ENABLE_SERVER implies ENABLE_PVR since most of the same filters are
# needed for both of them
ENABLE_PVR := true
else # ENABLE_NETWORK_SERVER != true
ifeq ($(ENABLE_NETWORK_SERVER), false)
else #ENABLE_NETWORK_SERVER != false
# error - uknown flgag
$(warning ENABLE_NETWORK_SERVER=$(ENABLE_NETWORK_SERVER) is not valid)
$(warning "To compile with server network support define \
ENABLE_NETWORK_SERVER=true")
$(warning "To compile without server network support define \
ENABLE_NETWORK_SERVER=false")
$(error )
endif #server=false
endif #server=true




### Microsoft PlayReady DRM (ABR) ###
ifeq ($(DRM_MS_PLAYREADY), true)
$(warning "DRM_MS_PLAYREADY is enabled")
CPPDEFINES += DRM_MS_PLAYREADY
SRCS += drm_client.cpp \
	drm_vgc_client.cpp \
	cmd_manager.cpp
## cmd_manager, drm_client and drm_vgc_client are always included
## in ABR projects
endif # DRM_MS_PLAYREADY

#
# Boxes with Hard Disk
#
# for a box using disk set ENABLE_DISK=true
# otherwise set ENABLE_DISK=false
ifeq ($(ENABLE_DISK), false)

# error - cannot use PVR or network client without enabling disk!
ifeq (true, $(findstring true, $(ENABLE_PVR)))
$(warning "ENABLE_DISK should be set to true for selected features")
$(error )
endif


else #ENABLE_DISK=false
ifeq ($(ENABLE_DISK), true)

CPPDEFINES += ENABLE_DISK

SRCS += \
fs_server.c \
diskdest.cpp \
disksrc.cpp

ifeq ($(ENABLE_BDL), true)
    CPPDEFINES += ENABLE_BDL
    SRCS += bdl.cpp
ifeq ($(MS_PROJECT), fusion)
    SRCS += ms_port_ce_info_fusion.c
else
ifeq ($(MS_PROJECT), mor)
   SRCS += ms_port_ce_info_mor.c
else
$(error "ENABLE_BDL with no porting layer")
endif
endif
endif

# if disk is defined, check if
# xtvfs workaround is needed
ifeq ($(XTVFS_READ_WORKAROUND), true)
CPPDEFINES += XTVFS_READ_WORKAROUND
endif

ifeq ($(USE_FIFO_SIMULATOR),true)
CPPDEFINES +=USE_FIFO_SIMULATOR

SRCS += ../simulators/fifo_to_net/src/fifo_to_net.c
CPPINCLUDES += ./simulators/fifo_to_net/inc
endif

#
# PVR Functionality
#
# for a box with PVR (hard-disk+pvr functionality) support set ENABLE_PVR=true
# otherwise set ENABLE_PVR=false
# NOTE: for using PVR, ENABLE_DISK should be set to ENABLE_DISK=true too.
# add BCM drivers workaround for get position

ifeq ($(ENABLE_PVR), true)
CPPDEFINES += ENABLE_PVR \
MS_PLAY_GET_POSITION_WORKAROUND
SRCS += \
mdi_server.c \
transition_controller.cpp \
positioner.cpp

ifeq ($(MS_ENABLE_EVOLUTION_DRM_RECORD_PB), true)
$(warning "Not compiling the ms_mdi_indexer_proxy for DRM to Disk, as we are using MDI sublicense index instead")
else
SRCS += ms_mdi_indexer_proxy.c
endif #MS_ENABLE_EVOLUTION_DRM_RECORD_PB = true

ifeq ($(MDI_INTERFACE), fusion)
CPPDEFINES += FUSION_MDI
SRCS += range.c \
	range_mgr_server.c
ifeq ($(MSM_NO_IPC), true)
CPPDEFINES += MSM_RANGE_SIMULATOR
SRCS += msm_range_sim.c
endif
else
ifeq ($(MDI_INTERFACE), legacy)
CPPDEFINES += LEGACY_MDI
else # MDI_INTERFACE is neither fusion nor legacy
# error - unknown flag
$(warning "MDI_INTERFACE must be defined if ENABLE_PVR=true")
$(warning "MDI_INTERFACE=$(MDI_INTERFACE) is not valid")
$(warning "To compile with support for MDI Fusion interfaces define MDI_INTERFACE=fusion")
$(warning "To compile with support for MDI legacy interfaces define MDI_INTERFACE=legacy")
$(error )
endif
endif
else # ENABLE_PVR != true
ifeq ($(ENABLE_PVR), false)
# nothing to do
else #ENABLE_PVR neither true nor false
# error - uknown flag
$(warning "ENABLE_PVR=$(ENABLE_PVR) is not valid")
$(warning "To compile with PVR functionality  define ENABLE_PVR=true")
$(warning "To compile without PVR functionality  define ENABLE_PVR=false")
$(error )
endif #ENABLE_PVR=false
endif #ENABLE_PVR=true

else #ENABLE_DISK is neither true nor false
# error - unknown flag
$(warning "ENABLE_DISK=$(ENABLE_DISK) is not valid")
$(warning "To compile with disk support define ENABLE_DISK=true")
$(warning "To compile without disk support define ENABLE_DISK=false")
$(error )
endif #ENABLE_DISK=true
endif #ENABLE_DISK=false

# buffer_pump is needed even when PVR and Disk are disabled
ifneq (buffer_pump.cpp, $(findstring buffer_pump.cpp, $(SRCS)))
SRCS += buffer_pump.cpp
endif


##########################################
#  PLAY FROM NON TS (CONTAINERS)         #
##########################################

ifeq ($(ENABLE_PLAY_FROM_NON_TS), true)

ifeq ($(FEATURE_MS_ENABLE_MPEG_DASH), true)
CPPDEFINES+=MS_ENABLE_MPEG_DASH
endif

CPPDEFINES += MS_ENABLE_PLAY_FROM_NON_TS
CPPDEFINES += URL_SOURCE_SUPPORTED
# there is a bug in intel that the invalid PTS sometime comes as 00000001 in the high instead of 80000000 CQ1073967
CPPDEFINES += PTS_HACK_USER_CONTENT
ifneq (user_content_transition_controller.cpp, $(findstring user_content_transition_controller.cpp, $(SRCS)))
SRCS += user_content_transition_controller.cpp
endif

ifneq (user_content_state_machine.cpp, $(findstring user_content_state_machine.cpp, $(SRCS)))
SRCS += user_content_state_machine.cpp
endif

ifneq (user_content_decoder_starter.cpp, $(findstring user_content_decoder_starter.cpp, $(SRCS)))
SRCS += user_content_decoder_starter.cpp
endif
ifneq (buffer_pump.cpp, $(findstring buffer_pump.cpp, $(SRCS)))
SRCS += buffer_pump.cpp
endif
ifneq (uc_parser.cpp, $(findstring uc_parser.cpp, $(SRCS)))
SRCS += uc_parser.cpp
endif

ifneq (decoder_writer.cpp, $(findstring decoder_writer.cpp, $(SRCS)))
SRCS += decoder_writer.cpp
endif

ifneq (uc_server.c, $(findstring uc_server.c, $(SRCS)))
SRCS += uc_server.c
endif

ifneq (ms_pes_utils.c, $(findstring ms_pes_utils.c, $(SRCS)))
SRCS += ms_pes_utils.c
endif

ifneq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif

ifeq ($(MS_PROJECT), mor)

ifneq (flm_net_layer.cpp, $(findstring flm_net_layer.cpp, $(SRCS)))
SRCS += flm_net_layer.cpp
endif

SRCS += net_layer.cpp
endif

endif

#
# File Transfer could be enabled without the disk being enabled.
# This is used when media streamer is used for progressive download only,
# without full disk functionality.
#
ifeq ($(ENABLE_FT), true)
CPPDEFINES += \
ENABLE_FT \
MULTI_CLIENT_PATCH \
URL_SOURCE_SUPPORTED

SRCS += ftsrc.cpp

# The sources might have already been added, if the disk was enabled,
# so add them only if they are not found.
ifeq (fs_server.c, $(findstring fs_server.c, $(SRCS)))
$(warning "fs_server.c already included, no need to add to SRCS")
else
SRCS += fs_server.c
endif
ifeq (diskdest.cpp, $(findstring diskdest.cpp, $(SRCS)))
$(warning "diskdest.cpp already included, no need to add to SRCS")
else
SRCS += diskdest.cpp
endif
ifeq (buffer_pump.cpp, $(findstring buffer_pump.cpp, $(SRCS)))
$(warning "buffer_pump.cpp already included, no need to add to SRCS")
else
SRCS += buffer_pump.cpp
endif

ifeq ($(MS_FLM_SIM), true)
include $(SIMULATOR_MAKEFILE_INCLUDE_PATHS)/flm_simulator/src.mk

# the define can be later removed when the proper test env is ready
# currently flm_sim is working on the event_mgr thread, and thus, its
# callbacks are calling EVENTMGR_CallNfyFunc() on the event mgr.
CPPDEFINES+= MS_FLM_SIM
endif


ifeq ($(MS_TEST_ALARM), true)
SRCS += ../simulators/alarm_sim/src/alarm_sim.c
CPPDEFINES+= MS_TEST_ALARM
endif

ifeq ($(MS_TEST_ESP_SIM), true)
SRCS += ../simulators/esp_sim/src/ms_esp_cdi_sim.c
CPPDEFINES+= MS_TEST_ESP_SIM
endif

else #ENABLE_FT=true
ifneq ($(ENABLE_FT), false) #ENABLE_FT is neither true nor false
# error - unknown flag
$(warning "ENABLE_FT=$(ENABLE_FT) is not valid")
$(warning "To compile with file transfer support define ENABLE_FT=true")
$(warning "To compile without file transfer support define ENABLE_FT=false")
$(error )
endif #ENABLE_FT!=false
endif #ENABLE_FT=true

ifeq ($(ENABLE_PULL_PACER), true)
CPPDEFINES += ENABLE_PULL_PACER
SRCS += pull_pacer.cpp \
	bit_pacer_obj.cpp
endif #ENABLE_PULL_PACER


$(warning "MS_HTTP_SERVER_SIMULATOR=$(MS_HTTP_SERVER_SIMULATOR)")
#needed for home networking testing
ifeq ($(MS_HTTP_SERVER_SIMULATOR), true)
SRCS += \
	http_server_simulator.c

CPPDEFINES += ENABLE_HTTP_SERVER_SIMULATOR
endif

ifeq ($(MS_ENABLE_ABR), true)
CPPDEFINES += ENABLE_ABR \
	  ABR_GET_RESPONSE_HEADER_SUPPORTED


ifeq ($(MS_ENABLE_SMOOTH_STREAMING), true)
CPPDEFINES += \
ENABLE_SMOOTH_STREAMING
ifeq ($(MS_PROJECT), fusion)
SRCS += dli_server.cpp
endif
endif

ifeq ($(MS_HIJACK_ABR), true)
CPPDEFINES += \
HIJACK_ABR
endif

ifeq ($(ENABLE_EVOLUTIOIN_ABR), true)
CPPDEFINES += \
ABR_EVOLUTIOIN_TYPE
else
CPPDEFINES += \
ABR_FUSION_TYPE
endif

SRCS +=	net_layer.cpp \
	user_content_decoder_starter.cpp \
	ms_pes_utils.c \
	decoder_writer.cpp

ifeq ($(MS_ENABLE_ABR_SYNC_DOWNLOAD), true)
CPPDEFINES += ENABLE_ABR_SYNC_DOWNLOAD
SRCS +=	abrsrc_sync.cpp
endif

ifeq ($(MS_ENABLE_ABR_USE_STREAM_FLAGS), true)
CPPDEFINES += ENABLE_ABR_USE_STREAM_FLAGS
endif

ifeq ($(MS_ENABLE_ABR_ASYNC_DOWNLOAD), true)
CPPDEFINES += ENABLE_ABR_ASYNC_DOWNLOAD
#disable alternate audio until the problem in videocon is fixed
#CPPDEFINES += ALTERNATE_AUDIO_SUPPORT
SRCS +=	abrsrc_async.cpp\
	abrdownloader.cpp \
	ms_ts_utils.c
ifeq ($(MS_ENABLE_ABR_CLEARKEY_DRM), true)
SRCS +=drm_hardening_client.cpp
CPPDEFINES += MS_ENABLE_HLS_CLEARKEY_DRM
endif
endif

ifeq ($(MS_PROJECT), fusion)
SRCS +=  fusion_http_net_layer.cpp

ifeq ($(MS_ENABLE_SCRAMBLE_ABR), true)
CPPDEFINES += \
ENABLE_SCRAMBLE_ABR
SRCS +=  ms_vgc.cpp
else
SRCS +=  ms_vgc_stub.cpp
endif

else #project is not Fusion but Evolution

ifeq ($(MS_ENABLE_HLS_CLEAR), true)
SRCS += fusion_http_net_layer.cpp
else
SRCS += flm_net_layer.cpp
endif

ifeq ($(MS_ENABLE_LOCAL_NET_LAYER), true)
CPPDEFINES += \
MS_ENABLE_LOCAL_NET_LAYER
SRCS += local_net_layer.cpp
endif

ifeq ($(MS_FLM_SIM), true)
include $(SIMULATOR_MAKEFILE_INCLUDE_PATHS)/flm_simulator/src.mk

# the define can be later removed when the proper test env is ready
# currently flm_sim is working on the event_mgr thread, and thus, its
# callbacks are calling EVENTMGR_CallNfyFunc() on the event mgr.
CPPDEFINES+= MS_FLM_SIM
endif

endif

ifeq ($(MS_ENABLE_HLS_CLEAR), true)
CPPDEFINES += ENABLE_CURL_NET_LAYER
CPPDEFINES += MS_RESTAMP_PID_IN_TS_FOR_HLS
endif

ifeq (thread_pool.c, $(findstring thread_pool.c, $(SRCS)))
$(warning "thread_pool.c already included, no need to add to SRCS")
else
CPPDEFINES += ENABLE_THREAD_POOL
SRCS += thread_pool.c
endif
endif #MS_ENABLE_ABR=true


ifeq ($(MS_ENABLE_ABR_INTERNAL_DRM_HANDLING), true)
CPPDEFINES += ABR_INTERNAL_DRM_HANDLING
endif

ifeq	($(MS_ENABLE_SESSION),true)
CPPDEFINES += MS_ENABLE_SESSION
endif

SRCS += session.cpp \
	session_mgr.cpp

 ifeq ($(MS_ENABLE_BLOBS_INJECTION), true)
CPPDEFINES += \
ENABLE_BLOBS_INJECTION

SRCS += blob_injector.cpp
endif

ifeq (FEATURE_USB_CAM,$(findstring FEATURE_USB_CAM,$(PROJECT_DEFINES)))
COMPONENT_CC_DEFINES+=MS_ENABLE_USB_CAM_LIVE
CPPDEFINES+=MS_ENABLE_USB_CAM_LIVE
SRCS += usb_cam.cpp
endif

##############################################################
# FLAGS TO ENABLE/DISABLE FEATURES THAT ARE STILL NOT STABLE #
##############################################################

# Drivers defines -
# To be removed if all drivers, including STBS, support the
# same flags
MS_USES_ES_FILTERS=true
MS_USE_AUDIO_DECODER_DISCARD_CONTROL=true
MS_USE_FRAME_DECODED=true
MS_INJECTS_MPEG4_EOS_PACKET=false

# STBS was not tested with the above values.
# It was tested with the values below.
# STBS should work just like 7401, in case of problems, STBS team should
# be involved.
#ifeq ($(findstring STBS, $(NDS_PLATFORM)), STBS)
#	MS_USES_ES_FILTERS=false
# 	MS_USE_AUDIO_DECODER_DISCARD_CONTROL=false
# 	MS_USE_FRAME_DECODED=false
# 	MS_INJECTS_MPEG4_EOS_PACKET=true
#endif


# Either use decoder events with current work around
# or not use them at all (and just use timeouts)
ifeq ($(MS_POLLING_VIDEO_DECODER), true)
COMPONENT_CC_DEFINES += MS_POLLING_VIDEO_DECODER
endif


# enable using es filters to flush chunk input queue and
# for discarding audio during trick modes
ifeq ($(MS_USES_ES_FILTERS), true)
COMPONENT_CC_DEFINES += MS_USES_ES_FILTERS
endif

# enable discard mode for the audio decoder in smooth trick modes
# This will make the audio decoder keep sync with video and
# therefore transition to normal would be perfect.
# If this is not supported by the drivers, we would have to
# stop the audio ES filter during smooth trick modes and the
# transition to normal playback may not be nice.
# if Also MS_USES_ES_FILTERS is not true, then smooth trick
# modes would probably get stuck (unless the drivers
# are not conforming to CDI and have a workaround for this)
ifeq ($(MS_USE_AUDIO_DECODER_DISCARD_CONTROL), true)
# Broadcom issues
COMPONENT_CC_DEFINES += MS_USE_AUDIO_DECODER_DISCARD_CONTROL
endif

# # Use FRAME_DECODED instead of FRAME_PRESENTED
ifeq ($(MS_USE_FRAME_DECODED), true)
COMPONENT_CC_DEFINES += MS_USE_FRAME_DECODED
endif

# Don't call inject discontinuity during MPEG4 I-frame trick
# modes. Instead inject an End-Of-Sequence packet ourselves
# This is actually a workaround. In Broadcom m4.5 this is
# not needed any more.
ifeq ($(MS_INJECTS_MPEG4_EOS_PACKET), true)
COMPONENT_CC_DEFINES += MS_INJECTS_MPEG4_EOS_PACKET
endif

# disable the use of Monitor,
# therefore monitor file won't compile and diskdest won't update the monitor.
# monitor isn't always needed, it is currently only used in PDL in mor
ifeq ($(DISABLE_MONITOR), true)
COMPONENT_CC_DEFINES += DISABLE_MONITOR
else # DISABLE_MONITOR = false
SRCS += monitor.cpp
endif

# if build type for ms is not none (release), then enable the diagnostic filter
ifneq ($(MS_DEBUG_LEVEL), none)
COMPONENT_CC_DEFINES += ENABLE_DIAGNOSTIC_FILTER
SRCS += diagnostic.cpp
endif

# if build type is release, then disable the watchdog
ifeq ($(MS_DEBUG_LEVEL), none)
COMPONENT_CC_DEFINES += DISABLE_WATCHDOG
endif

ifeq ($(MS_ENDIANESS), little)
COMPONENT_CC_DEFINES += MS_LITTLE_ENDIAN
else
ifeq ($(MS_ENDIANESS), big)
COMPONENT_CC_DEFINES += MS_BIG_ENDIAN
endif
endif

ifdef MS_ENABLE_WORKAROUND_FOR_TRANSCODING_RELATED_DRIVER_BUGS
COMPONENT_CC_DEFINES += MS_WORKAROUND_FOR_TRANSCODING_RELATED_DRIVER_BUGS
endif

ifdef MS_WORKAROUND_FOR_IMS682764
COMPONENT_CC_DEFINES += MS_WORKAROUND_FOR_IMS682764
endif

