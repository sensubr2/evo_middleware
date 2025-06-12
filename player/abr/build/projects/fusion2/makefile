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
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for the Fusion 2 project.
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
#
# Profiling section
# NDS_MW_PROJECT used for the build
# By default use the predefined NDS_MW_PROJECT setting if it exists
#
##################################################################
ifeq (,$(NDS_MW_PROJECT))
  ifneq (,$(FUSION_PROFILE))
    NDS_MW_PROJECT:=$(FUSION_PROFILE)
	LOCAL_MSG:= FUSION_PROFILE is deprecated. Please, Use NDS_MW_PROJECT instead.
    $(call WARNING,LOCAL_MSG)
  endif
else
  ifneq (,$(FUSION_PROFILE))
	LOCAL_MSG:= FUSION_PROFILE is deprecated. NDS_MW_PROJECT takes precedent.
    $(call WARNING,LOCAL_MSG)
  endif
  override FUSION_PROFILE:=$(NDS_MW_PROJECT)
endif

ifneq (,$(NDS_MW_PROJECT))
  ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/profiling/mw_projects/$(NDS_MW_PROJECT).mk))
    include $(NDS_ROOT)/projects/fusion2/profiling/mw_projects/$(NDS_MW_PROJECT).mk
  else
    ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/profiling/product_projects/$(NDS_MW_PROJECT).mk))
      include $(NDS_ROOT)/projects/fusion2/profiling/product_projects/$(NDS_MW_PROJECT).mk
    else
      ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/$(NDS_MW_PROJECT).mk))
        include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/$(NDS_MW_PROJECT).mk
      else
	    # Keep this path to be backward compliant with old FUSION_PROFILE structure
        ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/profiling/$(NDS_MW_PROJECT).mk))
          include $(NDS_ROOT)/projects/fusion2/profiling/$(NDS_MW_PROJECT).mk
        else
          ifneq (,$(wildcard $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/$(NDS_MW_PROJECT).mk))
            PROJECT_USE_PRIVATE_MW_PROJECT:=YES
            include $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/$(NDS_MW_PROJECT).mk
          else
	        LOCAL_MSG := $(NDS_MW_PROJECT).mk does not exist either in $(NDS_ROOT)/project/fusion2/profiling/* nor in $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)
	        LOCAL_MSG += Please, check your NDS_MW_PROJECT name
            $(error ERROR: $(LOCAL_MSG))
          endif
        endif 
      endif 
    endif
  endif
  include $(NDS_ROOT)/projects/fusion2/fusion_profile.mk
endif

PROJECT_DEFINES := $(sort $(PROJECT_DEFINES))

##################################################################
# Setting the environment for the platform
##################################################################
ifneq (,$(wildcard $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk))
  include $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk
else
  LOCAL_MSG:=Unable to find $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/setenv.mk
  $(call WARNING,LOCAL_MSG)
  include $(NDS_TOOLS_ROOT)/platforms/$(NDS_PLATFORM)/setenv.mk
endif

# NDS_OS_BUILD_TYPE is used to copy drivers necessary for the platform
# It may be set in the platfrom setenv.mk file
ifeq (,$(NDS_OS_BUILD_TYPE))
  NDS_OS_BUILD_TYPE := release
endif

ifeq (,$(wildcard $(NDS_ROOT)/scripts))
# Workaround for NDS_PLATFORM using build.sh script
  ifeq (FUSIONOS,$(findstring FUSIONOS,$(NDS_ROOT)))
    VERSION_FILES:=NO
    $(warning no VERSION_FILES.)
  else
    $(error Error, you need to  create a link or symlink to ../../../BUILD_SYSTEM/COMMON_MAKEFILES/scripts to be able to run your build.)
  endif	
endif

##################################################################
# Arguments passed to sub-make
# NOTE: Used in preference to export, since this will over-ride
# any definitions in the sub-makes.
##################################################################
MAKE_ARGS:=
MAKE_ARGS+=NDS_TRANSPORT_MODE="$(NDS_TRANSPORT_MODE)"
MAKE_ARGS+=PROJECT_PREBUILT_LIBRARIES="$(PROJECT_PREBUILT_LIBRARIES)"
MAKE_ARGS+=PRODUCT_IDENTIFIER="$(PRODUCT_IDENTIFIER)"
MAKE_ARGS+=PROJECT_IDENTIFIER="$(PROJECT_IDENTIFIER)"
MAKE_ARGS+=NDS_OS_BUILD_TYPE=$(NDS_OS_BUILD_TYPE)
MAKE_ARGS+=PROJECT_DEFINES="$(PROJECT_DEFINES)"
MAKE_ARGS+=PROJECT_SHARED_LIBS="$(PROJECT_SHARED_LIBS)"
MAKE_ARGS+=NDS_DEFINES="$(NDS_DEFINES)"
MAKE_ARGS+=PROJECT_ENABLE_PUBLICLIBS="$(PROJECT_ENABLE_PUBLICLIBS)"
MAKE_ARGS+=PROJECT_LINT_CONFIG="$(PROJECT_LINT_CONFIG)"
MAKE_ARGS+=PROJECT_PARENT=fusion2
MAKE_ARGS+=NDS_VGV_PROJECT="$(NDS_VGV_PROJECT)"
MAKE_ARGS+=NDS_MW_PROJECT="$(NDS_MW_PROJECT)"
MAKE_ARGS+=$(NDS_TARGET)
# to be removed soon because FUSION_PROFILE is deprecated
MAKE_ARGS+=FUSION_PROFILE="$(FUSION_PROFILE)"
MAKE_ARGS+=FUSION_PROFILE_DEFINES="$(FUSION_PROFILE_DEFINES)"
MAKE_ARGS+=$(PROJECT_MAKE_ARGS)

##################################################################
# Setting the conditional targets
##################################################################
ifeq (YES,$(DIAG_BINARY_MODE))
  include $(NDS_ROOT)/scripts/diag_binary_mode/diag_binary_mode.mk
else
  DIAG_CC_HOOK:=
  DIAG_BINARY:=
endif

LOCAL_CP_FS:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS
LOCAL_CP_DRIVERS:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/drivers

##################################################################
# Define the .PHONY Targets
##################################################################
.PHONY: clean_options
ifneq (,$(wildcard $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)))
clean_options:: 
	@find $(NDS_BUILD_ROOT)/$(NDS_PLATFORM) -name "*_options.mk" -exec rm -f {} \;
else
clean_options:: 
endif

.PHONY: clean_all
clean_all:: clean_preprocessed clean

.PHONY: clean
clean:: clean_options $(LOCAL_COMPONENTS)

.PHONY: clean_preprocessed
clean_preprocessed:: clean_options $(LOCAL_COMPONENTS)

.PHONY: version_files
ifneq ($(VERSION_FILES), NO)
version_files::
	@cd $(NDS_ROOT) && $(NDS_ROOT)/scripts/version_files/version_files.pl
else
version_files::
endif

.PHONY: install
install:: all $(LOCAL_CP_FS) local_cp_config_xml create_add_dirs local_fusionconfig make_additional_utils $(LOCAL_CP_DRIVERS) epilogue

.PHONY: all
ifeq (install, $(filter install, $(MAKECMDGOALS)))
all:: prologue display_env clean_options version_files link_include $(DIAG_CC_HOOK) $(LOCAL_COMPONENTS) $(DIAG_BINARY) kw_analysis
else
all:: prologue display_env clean_options version_files link_include $(DIAG_CC_HOOK) $(LOCAL_COMPONENTS) $(DIAG_BINARY) kw_analysis epilogue
endif

.PHONY: link_only
link_only:: clean_options display_env link_include $(LOCAL_COMPONENTS) $(LOCAL_CP_FS) local_cp_config_xml create_add_dirs local_fusionconfig make_additional_utils $(LOCAL_CP_DRIVERS) epilogue

.PHONY: lint_only
lint_only:: clean_options display_env $(LOCAL_COMPONENTS)

.PHONY: print_cmd_line
print_cmd_line:: clean_options display_env $(LOCAL_COMPONENTS)


##################################################################
# Define the all targets
##################################################################

.PHONY: prologue
prologue::

.PHONY: diplay_env
display_env:
	@echo 
	@echo "*************************************************************************"
	@echo Build environment variables
	@echo "*************************************************************************"
	@echo "PATH = $(PATH)"
	@echo "SHELL = $(SHELL)"
	@echo "MAKE = $(MAKE)"
	@echo "MAKE TARGETS = $(MAKECMDGOALS)"
	@echo "NDS_ROOT = $(NDS_ROOT)"
	@echo "NDS_BUILD_ROOT = $(NDS_BUILD_ROOT)"
	@echo "NDS_BUILD_PROJECT = $(NDS_BUILD_PROJECT)"
	@echo "NDS_BOOT_PROCESS = $(NDS_BOOT_PROCESS)"
	@echo "NDS_PLATFORM = $(NDS_PLATFORM)"
	@echo "NDS_FUSIONOS = $(NDS_FUSIONOS)"
	@echo "NDS_BUILD_TYPE = $(NDS_BUILD_TYPE)"
	@echo "NDS_BUILD_TYPE_DEFAULT = $(NDS_BUILD_TYPE_DEFAULT)"
	@echo "NDS_OS_BUILD_TYPE = $(NDS_OS_BUILD_TYPE)"
	@echo "NDS_DEFINES = $(NDS_DEFINES)"
	@echo "NDS_PARALLEL = $(NDS_PARALLEL)"
	@echo "NDS_USE_SHORT_INCLUDE_PATH = $(NDS_USE_SHORT_INCLUDE_PATH)"
	@echo 
	@echo "*************************************************************************"
	@echo $(NDS_PLATFORM) settings
	@echo "*************************************************************************"
	@echo "NDS_PLATFORM_ENDIAN = $(NDS_PLATFORM_ENDIAN)"
	@echo "COMPILER_ROOT = $(COMPILER_ROOT)"
	@echo "JAVA_HOME = $(JAVA_HOME)"
	@echo "NDS_KERNEL_CONFIG = $(NDS_KERNEL_CONFIG)"
	@echo "ARCH = $(ARCH)"
	@echo "NDS_GCOV_PATH = $(NDS_GCOV_PATH)"
	@echo "NDS_OPROF_PATH = $(NDS_OPROF_PATH)"
	@echo "PLATFORM_HELPER_LIBS = $(PLATFORM_HELPER_LIBS)"
	@echo "PLATFORM_SHARED_LIBS = $(PLATFORM_SHARED_LIBS)"
	@echo 
	@echo "*************************************************************************"
	@echo "List of defines exported by the NDS_MW_PROJECT: $(NDS_MW_PROJECT)"
	@echo "*************************************************************************"
	@echo "FUSION_PROFILE_DEFINES = $(FUSION_PROFILE_DEFINES)"
	@echo
	@if [ "$(PROJECT_USE_PRIVATE_MW_PROJECT)" = "YES" ]; then \
		echo "*************************************************************************"; \
		echo "List of differences between $(PROJECT_USE_MW_PROJECT) and $(NDS_MW_PROJECT)"; \
		echo "*************************************************************************"; \
		echo "ADDED DEFINES = $(LOCAL_FUSION_PROFILE_DEFINES_ADD)"; \
		echo "REMOVED DEFINES = $(LOCAL_FUSION_PROFILE_DEFINES_REMOVE)"; \
		echo; \
	fi
	@echo "*************************************************************************"
	@echo "List of defines exported by the project: $(NDS_BUILD_PROJECT)"
	@echo "*************************************************************************"
	@echo "PROJECT_DEFINES = $(PROJECT_DEFINES)"
	@echo 
	@echo "*************************************************************************"
	@echo 
	

.PHONY: link_include
ifneq (YES,$(NDS_USE_SHORT_INCLUDE_PATH))
link_include:
else
# Select which sim header files should be linked	
ifeq (,$(filter SIM_USE_CLASSIC_OPTIMISED, $(FUSION_PROFILE_DEFINES)))
    LOCAL_SIM_UNUSED := sim_co
else
    LOCAL_SIM_UNUSED := sim
endif

link_include:
	@echo "Creating a copy of all public header files" ;\
	$(COMMANDS_MKDIR) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/inc_dir ;\
	for i in `find $(NDS_ROOT)/components/*/*/inc/ -maxdepth 1 -mindepth 1` ;\
	do \
		link=yes ;\
		group=`echo $$i|rev|cut -d "/" -f 4|rev` ;\
		comp=`echo $$i|rev|cut -d "/" -f 3|rev` ;\
		if [ "$$group" = "infrastructure" ];\
		then \
			link=no ;\
		fi;\
		if [ "$$group" = "tests" ];\
		then \
			link=no ;\
		fi;\
		if [ "$$group" = "misc_libraries" ];\
		then \
			if [ "$$comp" = "diag" ];\
			then \
				link=no ;\
			fi ;\
		fi ;\
		if [ "$$comp" = "$(LOCAL_SIM_UNUSED)" ];\
		then \
			link=no ;\
		fi;\
		if [ "$$link" != "no" ];\
		then \
			cp -ruH $$i $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/inc_dir/`basename $$i`;\
		fi;\
	done
	chmod -R 777 $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/inc_dir
endif

##################################################################
# Executing KW scripts
# first calculate the COMOPNENT_ROOT- remove "build" directory from NDS_ROOT which contains the full path to build directory
#
##################################################################
.PHONY: kw_analysis
ifneq (,$(NDS_KW))
kw_analysis:
	@echo "*************************************************************************"
	@echo Running klocwork script on $(NDS_KW)
	@echo "*************************************************************************"
	@for i in $(NDS_KW);\
	do\
		component_root=`echo $$i|rev|cut -d "/" -f 2-|rev` ;\
		component_name=`echo $$i|rev|cut -d "/" -f 2|rev` ;\
		$(NDS_ROOT)/scripts/klockwork/kwbuildspec.pl --component $$component_name --buildroot $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/KW --kwpath $(NDS_KW_PATH) --root $$component_root;\
		if [ $(NDS_KW_PROFILE) != NONE  -a  $(NDS_KW_PROFILE) != none ]; then\
			echo "Launching KWUSER scan/build on component $$component_name \n";\
			echo `$(NDS_ROOT)/scripts/klockwork/kwuser.pl --component=$$component_name  --buildroot=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/KW --kwexepath=$(NDS_KW_PATH) --kwbuildspec=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/KW/$$component_name\_all --kwf=$(NDS_KW_CONFIG) --kwprofile=$(NDS_KW_PROFILE) --platform=$(NDS_TARGET_NAME) --srcroot=$(VOB_ROOT) --verbose`;\
			echo "kwuser.pl exit status is: $?";\
		fi;\
	done
else 
kw_analysis:
endif

.PHONY: $(LOCAL_COMPONENTS)
$(LOCAL_COMPONENTS):
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(NDS_ROOT)/components/$@ $(MAKE_ARGS)

.PHONY: epilogue
epilogue::

##################################################################
# Expanding the install target
# $(LOCAL_CP_FS) and $(LOCAL_CP_DRIVERS) copy interesting files
# to the output repository.
#
##################################################################

.PHONY: $(LOCAL_CP_FS)
# NOTE: $? is a space separated list of files newer than the target
# Only run the copy if there are some files in <project>/fs/NDS/
# - otherwise cp reports a spurious error.
LOCAL_FS_FILES:=$(wildcard $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/fs/NDS/*)

ifeq (,$(LOCAL_FS_FILES))
$(LOCAL_CP_FS): $(LOCAL_FS_FILES)
	@echo "*************************************************************************"
	@echo $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/fs/NDS is empty - not attempting copy to $@
	@echo "*************************************************************************"
else
  LOCAL_FS_MW_PROJECT_FILES:=$(wildcard $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/fs/NDS/$(NDS_MW_PROJECT)/*)
  ifneq (, $(LOCAL_FS_MW_PROJECT_FILES))
    LOCAL_FS_FILES:=$(LOCAL_FS_MW_PROJECT_FILES)
  endif

$(LOCAL_CP_FS): $(LOCAL_FS_FILES)
	@echo "*************************************************************************"
	@echo Copying files to $@
	$(COMMANDS_MKDIR) $@
	$(COMMANDS_CP) $(CP_OPTIONS) $? $@
	@chmod -R u+w $@
	@touch $@
	@echo End of copying files to $@
	@echo "*************************************************************************"
endif

.PHONY: local_cp_config_xml
ifneq (false,$(COPY_COMPONENTS_CONFIG_XML))
local_cp_config_xml:
	@echo "*************************************************************************"
	@echo "Copying components xml config files"
	@echo "*************************************************************************"
	@mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config
	@cd $(NDS_ROOT) && \
	for i in `find components -type f -path "*/inc/config/*" -follow 2>/dev/null`;\
	do\
		cp -f --parents $$i $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config;\
		if [ $$? != 0 ];\
		then\
			break;\
		fi;\
	done
endif

.PHONY: create_add_dirs
create_add_dirs:
# create additional directories under fs/NDS
# upnp directory is being created for upnp services which are needed by some projects 
	@echo "*************************************************************************"
	@echo "Creating additional directories"
	@echo "*************************************************************************"
	@mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/upnp

.PHONY: local_fusionconfig
local_fusionconfig::

ifneq (,$(wildcard $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigImport))
local_fusionconfig::
	@echo "*************************************************************************"
	@echo "Generating FusionConfigImport tool"
	@echo "*************************************************************************"
	@mkdir -p $(NDS_BUILD_ROOT)/FusionConfig
	@$(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigImport NDS_OS_BUILD_TYPE=$(NDS_OS_BUILD_TYPE)
	@PATH="$(NDS_HOST_CC):${PATH}" $(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigImport -f $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigImport/makefile.host OUTPUT_PATH=$(NDS_BUILD_ROOT)/FusionConfig
endif
ifneq (,$(wildcard $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigExport))
local_fusionconfig::
	@echo "*************************************************************************"
	@echo "Generating FusionConfigExport tool"
	@echo "*************************************************************************"
	@mkdir -p $(NDS_BUILD_ROOT)/FusionConfig
	@$(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigExport NDS_OS_BUILD_TYPE=$(NDS_OS_BUILD_TYPE)
	@PATH="$(NDS_HOST_CC):${PATH}" $(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigExport -f $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigExport/makefile.host OUTPUT_PATH=$(NDS_BUILD_ROOT)/FusionConfig
else
	@echo "FusionConfigExport doesn't exist in your view and therefore won't be generated. Please add it ASAP."
endif
ifneq (,$(wildcard $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigDump))
local_fusionconfig::
	@echo "*************************************************************************"
	@echo "Generating FusionConfigDump tool"
	@echo "*************************************************************************"
	@mkdir -p $(NDS_BUILD_ROOT)/FusionConfig
	@$(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigDump NDS_OS_BUILD_TYPE=$(NDS_OS_BUILD_TYPE)
	@PATH="$(NDS_HOST_CC):${PATH}" $(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigDump -f $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigDump/makefile.host OUTPUT_PATH=$(NDS_BUILD_ROOT)/FusionConfig
endif
ifneq (,$(wildcard $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigPatch))
local_fusionconfig::
	@echo "*************************************************************************"
	@echo "Generating FusionConfigPatch tool"
	@echo "*************************************************************************"
	@mkdir -p $(NDS_BUILD_ROOT)/FusionConfig
	@$(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigPatch NDS_OS_BUILD_TYPE=$(NDS_OS_BUILD_TYPE)
	@PATH="$(NDS_HOST_CC):${PATH}" $(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigPatch -f $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigPatch/makefile.host OUTPUT_PATH=$(NDS_BUILD_ROOT)/FusionConfig
endif
ifneq (,$(wildcard $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigXmlPatch))
local_fusionconfig::
	@echo "*************************************************************************"
	@echo "Generating FusionConfigXmlPatch tool"
	@echo "*************************************************************************"
	@mkdir -p $(NDS_BUILD_ROOT)/FusionConfig
	@$(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigXmlPatch NDS_OS_BUILD_TYPE=$(NDS_OS_BUILD_TYPE)
	@PATH="$(NDS_HOST_CC):${PATH}" $(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigXmlPatch -f $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigXmlPatch/makefile.host OUTPUT_PATH=$(NDS_BUILD_ROOT)/FusionConfig
endif

.PHONY: make_additional_utils
make_additional_utils::

ifneq (,$(wildcard $(NDS_ROOT)/components/system_resource_management/pdm/src/disk_partition1))
make_additional_utils::
	@echo "*************************************************************************"
	@echo "Generating PDM disk partition utility"
	@echo "*************************************************************************"
	@$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(NDS_ROOT)/components/system_resource_management/pdm/src/disk_partition1 $(MAKE_ARGS)
endif

.PHONY: $(LOCAL_CP_DRIVERS)
# Copying interesting parts of $(NDS_PLATFORM) to be able to run the tests on the STB

# The following has to be kept until all platform have fixed their copy_drivers.sh script
LOCAL_PLATFORM_COPY_DRIVERS:=NO
LOCAL_PLATFORM_PATH := $(PLATFORM_ROOT)/$(NDS_PLATFORM_ENDIAN)/$(NDS_OS_BUILD_TYPE)
ifneq (,$(wildcard  $(LOCAL_PLATFORM_PATH)/Scripts/copy_drivers.sh))
  LOCAL_PLATFORM_COPY_DRIVERS:=YES
endif


#ifneq (,$(wildcard  $(LOCAL_PLATFORM_PATH)/Scripts/copy_drivers.sh))
ifeq (YES, $(LOCAL_PLATFORM_COPY_DRIVERS))
  LOCAL_DRIVERS_FILES := $(wildcard $(LOCAL_PLATFORM_PATH)/Scripts/unified_startup.sh)
  LOCAL_DRIVERS_FILES += $(wildcard $(LOCAL_PLATFORM_PATH)/Scripts/unified_stop.sh)
  LOCAL_DRIVERS_FILES += $(wildcard $(LOCAL_PLATFORM_PATH)/BootImage/vmlinuz)
else
  LOCAL_DRIVERS_FILES := $(wildcard $(LOCAL_PLATFORM_PATH)/Modules/*.ko)
  LOCAL_DRIVERS_FILES += $(wildcard $(LOCAL_PLATFORM_PATH)/Scripts/*)
  LOCAL_DRIVERS_FILES += $(wildcard $(LOCAL_PLATFORM_PATH)/lib/*.ko)
  LOCAL_DRIVERS_FILES += $(wildcard $(LOCAL_PLATFORM_PATH)/lib/*.so)
  LOCAL_DRIVERS_FILES += $(wildcard $(LOCAL_PLATFORM_PATH)/lib/xtvfs_format)
  LOCAL_DRIVERS_FILES += $(wildcard $(LOCAL_PLATFORM_PATH)/BootImage/vmlinuz)
endif 	

ifeq (,$(strip $(LOCAL_DRIVERS_FILES)))
$(LOCAL_CP_DRIVERS): $(LOCAL_DRIVERS_FILES)
	@echo "*************************************************************************"
	@echo $(NDS_PLATFORM) does not contain any driver to copy to $@
	@echo "*************************************************************************"
else
$(LOCAL_CP_DRIVERS): $(LOCAL_DRIVERS_FILES)
	@echo "*************************************************************************"
	@echo Copying files to $@
	@$(COMMANDS_MKDIR) $@
	@$(COMMANDS_CP) $(CP_OPTIONS) $? $@/
	@if [ "$(LOCAL_PLATFORM_COPY_DRIVERS)" = "YES" ] ;\
	then\
		echo Running $(NDS_PLATFORM) copy_drivers.sh script;\
		$(COMMANDS_CP) $(CP_OPTIONS) $(LOCAL_PLATFORM_PATH)/Scripts/copy_drivers.sh $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/ ;\
		chmod -R 777 $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/copy_drivers.sh ;\
		if [ "$(NDS_HOST)" != "win32" ];\
		then\
			dos2unix $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/copy_drivers.sh ;\
		fi;\
		sh $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/copy_drivers.sh $(VOB_ROOT) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/ ;\
	fi
	@chmod -R 777 $@
	@if [ "$(NDS_HOST)" != "win32" ];\
	then\
		if ls $@/*.sh;\
		then\
			dos2unix $@/*.sh;\
		fi;\
	fi	
	@touch $@
	@if test -f $@/vmlinuz ;\
	then\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/vmlinuz $@/kernel ;\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/vmlinuz $@/vmlinuz-console-initrd-7401c0-nand ;\
	fi;\
	if test -f $@/nvram.bin ;\
	then\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/nvram.bin $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/ ;\
	fi;\
	if test -f $@/xtvfs_format ;\
	then\
		$(COMMANDS_MKDIR) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin;\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/xtvfs_format $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin/ ;\
	fi;\
	if test -f $@/unified_stop.sh ;\
	then\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/unified_stop.sh $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/ ;\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/unified_stop.sh $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unified_stop7401.sh ;\
	fi;\
	if test -f $@/unified_startup.sh ;\
	then\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/unified_startup.sh $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/ ;\
		$(COMMANDS_CP) $(CP_OPTIONS) $@/unified_startup.sh $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unified_startup_7401c1.sh ;\
	fi;\
	# Update the configuration based on the platform specific files (helpers library (storage/ip) mostly)
	@if test -d $(LOCAL_PLATFORM_PATH)/config/ ;\
	then\
		$(COMMANDS_MKDIR) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config/ ;\
		$(COMMANDS_CP) $(CP_OPTIONS) $(LOCAL_PLATFORM_PATH)/config/* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config/ ;\
	fi
	@echo End of copying files to $@
	@echo "*************************************************************************"
endif

##################################################################
# If an epilogue.mk exists for the platform, include it now.
# (epilogue target). This performs platform-specific epilogue actions.
# Currently, the platform epilogue actions defined in epilogue.mk take
# place after the project epilogue above.
##################################################################
-include $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/epilogue.mk
-include $(NDS_TOOLS_ROOT)/platforms/$(NDS_PLATFORM)/epilogue.mk

##################################################################
# End of File.
##################################################################
