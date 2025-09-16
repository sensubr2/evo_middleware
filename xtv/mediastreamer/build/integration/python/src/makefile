#############################################################################
#  Copyright (c) 2011 : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :  1.00
#  Type of file :  makefile
#  Description  :  makefile to generate the python interfaces with swig and
#                  compile them and the python main thread.
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR:=../../../../components

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := msl_python

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES +=MSL_PYTHON_INTERPRETER_PATH=\"/NDS/python\"
COMPONENT_CC_DEFINES +=MSL_PYTHON_PY_PATH=\"/NDS/python/py\"

#*********************************************************
# Include paths for this component
#*********************************************************
# Mocks
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/msl/src/mock/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/msl/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/python/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/usm/inc 
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../integration/qos/inc 

# Tested component group
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/shared/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mcm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/camm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/fem/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/bem/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/mpm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sim/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/tests/cunit/inc

# system libaries
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlang/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemobject/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemtime/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sfm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sfm/src/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/httpserver/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_spm/inc

# system control and diagnostics
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc
# platform specific
COMPONENT_INCLUDE_PATHS += $(PLATFORM_ROOT)

##################################################################
# Defines for SWIG and Python
##################################################################

SWIG_BUILD_ROOT=$(NDS_BUILD_ROOT)/swig
# Generated SWIG files
COMPONENT_INCLUDE_PATHS += $(SWIG_BUILD_ROOT)/gen/

PYTHON_ZLIB_BUILD_ROOT=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_msl_python)/integration/python-interpreter
PYTHON_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_msl_python)/integration/python
COMPONENT_INCLUDE_PATHS += $(PYTHON_ZLIB_BUILD_ROOT)/python/include/python2.6

ifeq "$(wildcard $(PYTHON_OUTPUT_DIR) )" ""
CONFIGURE_PYTHON:=YES
MAKE_PYTHON_DIR+= mkdir -p $(PYTHON_OUTPUT_DIR);
endif

COMPONENT_C_FILES += $(SWIG_BUILD_ROOT)/gen/msl_services_wrap.c

##################################################################
# Compile Swig, and python
##################################################################

RUNTIME_DIR:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/python

.PHONY: all
all::   build_swig generate_swig_wrappers copy_swig_to_tree run_python_unit_tests build_python copy_python_artifacts_to_output copy_python_tests_to_output 

.PHONY: build_swig
build_swig:
	@echo "==== Building SWIG for the local host ====" 
	@../build_swig.sh --output-dir $(SWIG_BUILD_ROOT)

.PHONY: build_python
MAKEFLAGS=
build_python:
	@echo "==== Building python for $(NDS_PLATFORM) ====" 
	@env -i bash ../build_python.sh --arch $(ARCH) --target-path $(PATH) --output-dir ${PYTHON_ZLIB_BUILD_ROOT} --endian $(NDS_PLATFORM_ENDIAN) 

.PHONY: copy_python_artifacts_to_output
copy_python_artifacts_to_output:
	@echo "==== Copying python libs from ${PYTHON_ZLIB_BUILD_ROOT} to ${RUNTIME_DIR} ====" 
	@mkdir -p $(RUNTIME_DIR)/lib
	@mkdir -p $(RUNTIME_DIR)/bin
	@cp -rfP ${PYTHON_ZLIB_BUILD_ROOT}/python/lib/python2.6 ${RUNTIME_DIR}/lib/
	@cp -fP ${PYTHON_ZLIB_BUILD_ROOT}/python/bin/python2.6 ${RUNTIME_DIR}/bin/
	@echo "==== Copying python standalone executable from ${PYTHON_ZLIB_BUILD_ROOT} to ${RUNTIME_DIR} ====" 
	@mkdir -p ${RUNTIME_DIR}/non_mw_safe_lib
	# We do not need zlib at all for the MW process. For the standalone python that will run on the STB, it seems like we do need it (for binascii to load), but we need to make sure it's not in the LD_LIBRARY_PATH of the MW_Process.
	@cp -fP ${PYTHON_ZLIB_BUILD_ROOT}/zlib/lib/libz.so* ${RUNTIME_DIR}/non_mw_safe_lib/
	@echo "Removing unneeded files (*.py[co], test*)"
	@find ${RUNTIME_DIR}/lib/python2.6 -name "test*" -type d | xargs rm -rf 
	@find ${RUNTIME_DIR}/lib/python2.6 -name "test*" -or -name "*.py[co]" | xargs rm -f 
	@rm -rf ${RUNTIME_DIR}/lib/python2.6/config

##################################################################
# building wrapper with Swig
##################################################################

# python includes
CURR_DIR=$(shell pwd)

SWIG_EXEC := $(SWIG_BUILD_ROOT)/swig-exec/bin/swig
SWIG_LIB := $(SWIG_BUILD_ROOT)/swig-2.0.2/swig-exec/share/swig/2.0.2
SWIG_FLAGS := -python -O -Wall -Fstandard -O -threads 

SWIG_FLAGS += $(NDS_DEFINES:%=-D%)
SWIG_FLAGS += $(GLOBAL_DEFINES:%=-D%)
SWIG_FLAGS += $(PROJECT_DEFINES:%=-D%)
SWIG_FLAGS += $(COMPONENT_CC_DEFINES:%=-D%)
SWIG_FLAGS += $(FUSION_PROFILE_DEFINES:%=-D%)
SWIG_FLAGS += $(addprefix -I,$(COMPONENT_INCLUDE_PATHS))

# Dependencies (that might change and necessitate a new swig generation)
MSL_SERVICES_DEP := $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_bem.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_conn.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_conn_live.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_conn_play.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_conn_capture.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_conn_record.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_mdm.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_mfs.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_ctm.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_stream.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_sfm.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_rasp.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_util.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_sysinit.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/src/mock/inc/sim_mock.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_avds.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_pdm.h
MSL_SERVICES_DEP += $(COMPONENTS_DIR)/../integration/msl/inc/msl_srv_qos.h

MODULE_APPEND := defines = set([
MODULE_APPEND += $(NDS:%="%", )
MODULE_APPEND += $(GLOBAL_DEFINES:%="%", )
MODULE_APPEND += $(PROJECT_DEFINES:%="%", )
MODULE_APPEND += $(FUSION_PROFILE_DEFINES:%="%", )
MODULE_APPEND += ])
define TARGET_ADDON

target_name = "$(TARGET_NAME)" 

endef
MODULE_APPEND += $(TARGET_ADDON)

export MODULE_APPEND
.PHONY: generate_swig_wrappers 

generate_swig_wrappers: build_swig build_python $(SWIG_BUILD_ROOT)/gen/msl_services_wrap.c $(SWIG_BUILD_ROOT)/gen/msl_services.py
	
$(SWIG_BUILD_ROOT)/gen/msl_services_wrap.c: interface/msl_services.i $(MSL_SERVICES_DEP)
	@echo calling SWIG with for msl_services
	@-mkdir $(SWIG_BUILD_ROOT)/gen
	export SWIG_LIB=$(SWIG_LIB) 
	$(SWIG_EXEC) $(SWIG_FLAGS) -o $@ interface/msl_services.i
	@echo "$$MODULE_APPEND" >> $(SWIG_BUILD_ROOT)/gen/msl_services.py

#generate documention
# when need to generate documentio it should be done manualy
#interface/msl_service_doc.i: $(MSL_SERVICES_DEP)
#	@cd ..; ./create_doc.sh; cd -
    
.PHONY: copy_python_tests_to_output copy_swig_to_tree
copy_python_tests_to_output: generate_swig_wrappers
	@echo copying python sources
	@mkdir -p $(RUNTIME_DIR)/py
	cp -frPu ../py/* $(RUNTIME_DIR)/py
	cp -frPu $(SWIG_BUILD_ROOT)/gen/msl_services.py $(RUNTIME_DIR)/py

copy_swig_to_tree: generate_swig_wrappers
	cp -frPu $(SWIG_BUILD_ROOT)/gen/msl_services.py ../py/

run_python_unit_tests: copy_swig_to_tree
	@echo "Running unit tests to make sure the Python services and tests are valid"
	@bash -c "cd ../py ; $(COMPONENTS_DIR)/../integration/msl/automation/python2.7_linux/bin/python -B unit_tests.py unit_tests.py:UnitTests && cd -"

# warning as error, let keep this code clean !!!
# MSCQ1089462: work around CDI_INC / ioctl_magic.h mismatch. Added 18/9/12
ifneq ($(NDS_PLATFORM), COGECO_ARRISMG6325_BCM3325_LNUX_01)
ifneq ($(NDS_PLATFORM), COGECO_ARRISMP2100_BCM7418_LNUX_01)
        COMPONENT_CC_OPTIONS_ADD+= -Werror
endif
endif
 
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


