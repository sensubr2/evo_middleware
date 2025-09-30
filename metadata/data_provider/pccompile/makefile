#############################################################################################
# build option(s)
#
# NDS_BUILD_SYSTEM 		supported values (i.e., supported milddwares )
#      						FUSION
#      						EVOLUTION
# NOTE: If nothing is mentioned, then EVOLUTION will be taken as default middleware to build
#
#  Author              : Mazahir Andaleeb
#  Originated          : 20-Nov-2013
#############################################################################################

TARGET?=default

#For debugging Crash Issue
#export CYGWIN="$CYGWIN error_start=gdb -nw %1 %2"

# Objects to link
DB_FOLDER = ./../db/
PCC_FOLDER = ./
DB_OBJECTS =
DB_OBJECTS_TO_LINK =

# C Compiler
C_COMPILER = gcc -g
#//-E
#CC_FLAGS = -Werror
#CC_FLAGS += -Wall
CC_FLAGS += -DFEATURE_ALL -DDB_MOCK_ENABLED -DENABLE_EMD_SUPPORT -DFEATURE_OPTIMIZED_SERVICE_LIST
ifeq ($(TARGET),PACKER_JSON)
CC_FLAGS += -DJSON_PACKER_COMPILE
endif
ifeq ($(TARGET),DB_BOOKMARK)
CC_FLAGS += -DBOOKMARK_DB_COMPILE
endif
#-DDBS_FUNCTION_PROFILING
INC_PATH = -I$(DB_FOLDER)../inc
INC_PATH += -I$(DB_FOLDER)../src/inc
INC_PATH += -I$(DB_FOLDER)inc
INC_PATH += -I$(DB_FOLDER)service/inc
INC_PATH += -I$(DB_FOLDER)service/src/ons/inc
INC_PATH += -I$(DB_FOLDER)event/inc
INC_PATH += -I$(DB_FOLDER)cal/inc
INC_PATH += -I$(DB_FOLDER)od/inc
INC_PATH += -I$(DB_FOLDER)bookmark/inc
INC_PATH += -I$(DB_FOLDER)od/plugins/pvr/inc
INC_PATH += -I$(DB_FOLDER)od/plugins/cmdc/inc
INC_PATH += -I$(DB_FOLDER)../packer/inc
INC_PATH += -I$(DB_FOLDER)../packer/native/inc
INC_PATH += -I$(DB_FOLDER)../packer/native/event/inc
INC_PATH += -I$(DB_FOLDER)../packer/native/service/inc
INC_PATH += -I$(DB_FOLDER)../packer/native/search/inc
INC_PATH += -I$(DB_FOLDER)../packer/native/bookmark/inc
INC_PATH += -I$(DB_FOLDER)../packer/json/src/threadpool/inc
INC_PATH += -I$(DB_FOLDER)../packer/json/src/inc
INC_PATH += -I$(DB_FOLDER)../packer/json/inc
INC_PATH += -I$(DB_FOLDER)pvr/inc

INC_PATH += -I$(PCC_FOLDER)cmcf/inc/
INC_PATH += -I$(PCC_FOLDER)cmcf/src/sqlite/inc/

INC_PATH += -I$(PCC_FOLDER)includes/hdi/
INC_PATH += -I$(PCC_FOLDER)includes/api/
INC_PATH += -I$(PCC_FOLDER)includes/xtv/
INC_PATH += -I$(PCC_FOLDER)includes/core/
INC_PATH += -I$(PCC_FOLDER)includes/casm/
INC_PATH += -I$(PCC_FOLDER)includes/vws/
INC_PATH += -I$(PCC_FOLDER)includes/appengine/
INC_PATH += -I$(PCC_FOLDER)includes/appengine/storage/
INC_PATH += -I$(PCC_FOLDER)includes/engine/
INC_PATH += -I$(PCC_FOLDER)includes/cmdc/
INC_PATH += -I$(PCC_FOLDER)includes/lps/
INC_PATH += -I$(PCC_FOLDER)includes/navigator/
INC_PATH += -I$(PCC_FOLDER)includes/girgitmanager/
INC_PATH += -I$(PCC_FOLDER)includes/parambag/
INC_PATH += -I$(PCC_FOLDER)includes/interactiveheaders/
INC_PATH += -I$(PCC_FOLDER)includes/storage_util/
INC_PATH += -I$(PCC_FOLDER)includes/ceb/
INC_PATH += -I$(PCC_FOLDER)test
INC_PATH += -I$(PCC_FOLDER)test/cunit/inc

INC_PATH += -I$(PCC_FOLDER)storage_helper/inc

#############################################################################################
#                                CMC Framework Compilation [START]                          #
#############################################################################################

# Main Source Folder
CMCF_SRC_FOLDER = $(PCC_FOLDER)cmcf/

# Add / override flags
CMCF_FLAGS = $(CC_FLAGS)
CMCF_FLAGS += -DDIAG_DEBUG_LEVEL=11
CMCF_FLAGS += -DCMCF_ITC_MIN_MSG_DATA_SIZE=128
CMCF_FLAGS += -DCMCF_CONFIG_DESTINATION_PATH="\"$(DB_FOLDER)../config/\""
CMCF_FLAGS += -DCDI
CMCF_FLAGS += -D__CYGWIN__

#ifeq (hdi, $(DRIVERS_API))
#CMCF_FLAGS += -DHDI
#ifeq (used, $(FEATURE_POSIX_ON_HDI_SUPPORT))
#CMCF_FLAGS += -DSUPPORT_POSIX
#endif
#else
#CMCF_FLAGS += -DCDI
#endif

# Add include paths
ifeq (hdi, $(DRIVERS_API))
INC_PATH += -I$(CMCF_SRC_FOLDER)inc/hdi/
endif

ifeq ($(CMCF_SYSINC), used)
INC_PATH += -I$(CMCF_SRC_FOLDER)inc/sysinc/
endif

# CMC-F objects
CMCF_OBJECTS = cmcf_diag.o
CMCF_OBJECTS += cmcf_memman.o
CMCF_OBJECTS += cmcf_storage_longlong.o
CMCF_OBJECTS += cmcf_systemalarm.o
CMCF_OBJECTS += cmcf_systemconfig.o
CMCF_OBJECTS += cmcf_systemconfig_private.o
CMCF_OBJECTS += cmcf_systemconfig_version.o
CMCF_OBJECTS += cmcf_systemitc.o
CMCF_OBJECTS += cmcf_systemtime.o
CMCF_OBJECTS += cmcf_systemutil_ctx.o
CMCF_OBJECTS += cmcf_systemutil_mutex.o
CMCF_OBJECTS += cmcf_systemutil_thread.o
CMCF_OBJECTS += cmcf_systemutil_json.o
CMCF_OBJECTS += cjson.o
CMCF_OBJECTS += cmcf_dbengine_api.o
CMCF_OBJECTS += cmcf_systemutil_dlist.o
CMCF_OBJECTS += cmcf_utility.o
CMCF_OBJECTS += cmcf_systemstring.o
CMCF_OBJECTS += cmcf_systemlang.o
CMCF_OBJECTS += cmcf_systemstring_private.o
CMCF_OBJECTS += cmcf_systemstring_systemlang.o
CMCF_OBJECTS += cmcf_systemstring_utf8.o
CMCF_OBJECTS += cmcf_systemstring_utf16.o
CMCF_OBJECTS += cmcf_systemstring_base64.o
CMCF_OBJECTS += cmcf_systemstring_conv.o
CMCF_OBJECTS += cmcf_systemstring_iso.o
#CMCF_OBJECTS += cmcf_http_wrapper.o

CMCF_LINK_OBJECTS = $(PCC_FOLDER)objects/cmcf_diag.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_memman.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_storage_longlong.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemalarm.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemconfig.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemconfig_private.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemconfig_version.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemitc.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemtime.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemutil_ctx.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemutil_mutex.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemutil_thread.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemutil_json.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cjson.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_dbengine_api.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemutil_dlist.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_utility.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemlang.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring_private.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring_systemlang.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring_utf8.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring_utf16.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring_base64.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring_conv.o
CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_systemstring_iso.o
#CMCF_LINK_OBJECTS += $(PCC_FOLDER)objects/cmcf_http_wrapper.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(CMCF_LINK_OBJECTS)

# HDI Check
ifeq (hdi,$(DRIVERS_API))
CMCF_OBJECTS += cmcf_sem.o cmcf_unistd.o
DB_OBJECTS_TO_LINK += $(PCC_FOLDER)objects/cmcf_sem.o $(PCC_FOLDER)objects/cmcf_unistd.o
endif

# Object building rule
cmcf_diag.o : $(CMCF_SRC_FOLDER)src/cmcf_diag.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_diag.c -o $(PCC_FOLDER)objects/cmcf_diag.o

cmcf_memman.o : $(CMCF_SRC_FOLDER)src/cmcf_memman.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_memman.c -o $(PCC_FOLDER)objects/cmcf_memman.o

cmcf_sem.o : $(CMCF_SRC_FOLDER)src/cmcf_sem.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_sem.c -o $(PCC_FOLDER)objects/cmcf_sem.o

cmcf_storage_longlong.o : $(CMCF_SRC_FOLDER)src/cmcf_storage_longlong.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_storage_longlong.c -o $(PCC_FOLDER)objects/cmcf_storage_longlong.o

cmcf_systemalarm.o : $(CMCF_SRC_FOLDER)src/cmcf_systemalarm.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemalarm.c -o $(PCC_FOLDER)objects/cmcf_systemalarm.o

cmcf_systemconfig.o : $(CMCF_SRC_FOLDER)src/cmcf_systemconfig.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemconfig.c -o $(PCC_FOLDER)objects/cmcf_systemconfig.o

cmcf_systemconfig_private.o : $(CMCF_SRC_FOLDER)src/cmcf_systemconfig_private.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemconfig_private.c -o $(PCC_FOLDER)objects/cmcf_systemconfig_private.o

cmcf_systemconfig_version.o : $(CMCF_SRC_FOLDER)src/cmcf_systemconfig_version.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemconfig_version.c -o $(PCC_FOLDER)objects/cmcf_systemconfig_version.o

cmcf_systemitc.o : $(CMCF_SRC_FOLDER)src/cmcf_systemitc.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemitc.c -o $(PCC_FOLDER)objects/cmcf_systemitc.o

cmcf_systemtime.o : $(CMCF_SRC_FOLDER)src/cmcf_systemtime.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemtime.c -o $(PCC_FOLDER)objects/cmcf_systemtime.o

cmcf_systemutil_ctx.o : $(CMCF_SRC_FOLDER)src/cmcf_systemutil_ctx.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemutil_ctx.c -o $(PCC_FOLDER)objects/cmcf_systemutil_ctx.o

cmcf_systemutil_mutex.o : $(CMCF_SRC_FOLDER)src/cmcf_systemutil_mutex.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemutil_mutex.c -o $(PCC_FOLDER)objects/cmcf_systemutil_mutex.o

cmcf_systemutil_thread.o : $(CMCF_SRC_FOLDER)src/cmcf_systemutil_thread.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemutil_thread.c -o $(PCC_FOLDER)objects/cmcf_systemutil_thread.o

cmcf_systemutil_json.o : $(CMCF_SRC_FOLDER)src/cmcf_systemutil_json.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemutil_json.c -o $(PCC_FOLDER)objects/cmcf_systemutil_json.o

cjson.o : $(CMCF_SRC_FOLDER)src/cjson.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cjson.c -o $(PCC_FOLDER)objects/cjson.o

cmcf_dbengine_api.o : $(CMCF_SRC_FOLDER)src/cmcf_dbengine_api.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_dbengine_api.c -o $(PCC_FOLDER)objects/cmcf_dbengine_api.o

cmcf_systemutil_dlist.o : $(CMCF_SRC_FOLDER)src/cmcf_systemutil_dlist.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemutil_dlist.c -o $(PCC_FOLDER)objects/cmcf_systemutil_dlist.o

cmcf_systemstring.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring.c -o $(PCC_FOLDER)objects/cmcf_systemstring.o

cmcf_systemstring_private.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring_private.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring_private.c -o $(PCC_FOLDER)objects/cmcf_systemstring_private.o

cmcf_systemstring_systemlang.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring_systemlang.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring_systemlang.c -o $(PCC_FOLDER)objects/cmcf_systemstring_systemlang.o

cmcf_systemlang.o : $(CMCF_SRC_FOLDER)src/cmcf_systemlang.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemlang.c -o $(PCC_FOLDER)objects/cmcf_systemlang.o

cmcf_systemstring_utf8.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring_utf8.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring_utf8.c -o $(PCC_FOLDER)objects/cmcf_systemstring_utf8.o

cmcf_systemstring_utf16.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring_utf16.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring_utf16.c -o $(PCC_FOLDER)objects/cmcf_systemstring_utf16.o

cmcf_systemstring_base64.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring_base64.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring_base64.c -o $(PCC_FOLDER)objects/cmcf_systemstring_base64.o

cmcf_systemstring_conv.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring_conv.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring_conv.c -o $(PCC_FOLDER)objects/cmcf_systemstring_conv.o

cmcf_systemstring_iso.o : $(CMCF_SRC_FOLDER)src/cmcf_systemstring_iso.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_systemstring_iso.c -o $(PCC_FOLDER)objects/cmcf_systemstring_iso.o

cmcf_utility.o : $(CMCF_SRC_FOLDER)src/cmcf_utility.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_utility.c -o $(PCC_FOLDER)objects/cmcf_utility.o

#cmcf_http_wrapper.o : $(CMCF_SRC_FOLDER)src/cmcf_http_wrapper.c
#	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_http_wrapper.c -o $(PCC_FOLDER)objects/cmcf_http_wrapper.o

cmcf_unistd.o : $(CMCF_SRC_FOLDER)src/cmcf_unistd.c
	$(C_COMPILER) $(CMCF_FLAGS) $(INC_PATH) -c $(CMCF_SRC_FOLDER)src/cmcf_unistd.c -o $(PCC_FOLDER)objects/cmcf_unistd.o

# Final command to build
build-cmcf: $(CMCF_OBJECTS)

#############################################################################################
#                                CMC Framework Compilation [END]                            #
#############################################################################################

#############################################################################################
#                           C Unit Framework Compilation [START]                            #
#############################################################################################

# Main Source Folder
CUNIT_SRC_FOLDER = $(PCC_FOLDER)test/cunit/

# Add / override flags
CUINT_FLAGS = $(CC_FLAGS)

# C Unit objects
CUNIT_OBJECTS = Basic.o
CUNIT_OBJECTS += CUError.o
CUNIT_OBJECTS += MyMem.o
CUNIT_OBJECTS += TestDB.o
CUNIT_OBJECTS += Util_.o
CUNIT_OBJECTS += Automated.o
CUNIT_OBJECTS += TestRun.o

CUINT_LINK_OBJECTS = $(PCC_FOLDER)objects/Basic.o
CUINT_LINK_OBJECTS += $(PCC_FOLDER)objects/CUError.o
CUINT_LINK_OBJECTS += $(PCC_FOLDER)objects/MyMem.o
CUINT_LINK_OBJECTS += $(PCC_FOLDER)objects/TestDB.o
CUINT_LINK_OBJECTS += $(PCC_FOLDER)objects/Util_.o
CUINT_LINK_OBJECTS += $(PCC_FOLDER)objects/Automated.o
CUINT_LINK_OBJECTS += $(PCC_FOLDER)objects/TestRun.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(CUINT_LINK_OBJECTS)

# Object building rule
Basic.o : $(CUNIT_SRC_FOLDER)code/Basic.c
	$(C_COMPILER) $(CUINT_FLAGS) $(INC_PATH) -c $(CUNIT_SRC_FOLDER)code/Basic.c -o $(PCC_FOLDER)objects/Basic.o

CUError.o : $(CUNIT_SRC_FOLDER)code/CUError.c
	$(C_COMPILER) $(CUINT_FLAGS) $(INC_PATH) -c $(CUNIT_SRC_FOLDER)code/CUError.c -o $(PCC_FOLDER)objects/CUError.o

MyMem.o : $(CUNIT_SRC_FOLDER)code/MyMem.c
	$(C_COMPILER) $(CUINT_FLAGS) $(INC_PATH) -c $(CUNIT_SRC_FOLDER)code/MyMem.c -o $(PCC_FOLDER)objects/MyMem.o

TestDB.o : $(CUNIT_SRC_FOLDER)code/TestDB.c
	$(C_COMPILER) $(CUINT_FLAGS) $(INC_PATH) -c $(CUNIT_SRC_FOLDER)code/TestDB.c -o $(PCC_FOLDER)objects/TestDB.o

Util_.o : $(CUNIT_SRC_FOLDER)code/Util.c
	$(C_COMPILER) $(CUINT_FLAGS) $(INC_PATH) -c $(CUNIT_SRC_FOLDER)code/Util.c -o $(PCC_FOLDER)objects/Util_.o

Automated.o : $(CUNIT_SRC_FOLDER)code/Automated.c
	$(C_COMPILER) $(CUINT_FLAGS) $(INC_PATH) -c $(CUNIT_SRC_FOLDER)code/Automated.c -o $(PCC_FOLDER)objects/Automated.o

TestRun.o : $(CUNIT_SRC_FOLDER)code/TestRun.c
	$(C_COMPILER) $(CUINT_FLAGS) $(INC_PATH) -c $(CUNIT_SRC_FOLDER)code/TestRun.c -o $(PCC_FOLDER)objects/TestRun.o

# Final command to build
build-cunit: $(CUNIT_OBJECTS)

#############################################################################################
#                           C Unit Framework Compilation [END]                              #
#############################################################################################

#############################################################################################
#                              C Unit Test Compilation [START]                              #
#############################################################################################

# Main Source Folder
DBS_TEST_SRC_FOLDER = $(PCC_FOLDER)test/

# Add / override flags
TEST_FLAGS = $(CC_FLAGS)
TEST_FLAGS += -DCDI -DDIAG_DEBUG_LEVEL=11 -DDP_DEBUG_LEVEL=11 -DXTVSER_CONFIG_PROJECT_NAME -DXTVSER_CONFIG_MW_NAME -DXTVSER_CONFIG_PLATFORM_NAME -DXTVSER_CONFIG_CPU_NAME -DXTVSER_CONFIG_CPU_BIG_ENDIAN -DXTVSER_CONFIG_CPU_LITTLE_ENDIAN -DXTVSER_CONFIG_XTV_ROADMAP_3 -DMW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN=32 -DENABLE_RCE_SUPPORT
ifeq ($(TARGET),PACKER_JSON)
TEST_FLAGS += -DDPA_PCCOMPILE_TEST
endif
ifeq ($(TARGET),DB_BOOKMARK)
TEST_FLAGS += -DBOOKMARK_DB_TEST
endif

# C Unit objects
TEST_OBJECTS = db_test_init.o
ifeq ($(TARGET),default)
TEST_OBJECTS += db_test_suites.o
TEST_OBJECTS += db_test_suite_01.o
TEST_OBJECTS += db_test_suite_02.o
TEST_OBJECTS += db_test_suite_03.o
endif
ifeq ($(TARGET),PACKER_JSON)
TEST_OBJECTS += dpa_test_suites.o
TEST_OBJECTS += dpa_test_suite_01.o
TEST_OBJECTS += dpa_test_suite_02.o
TEST_OBJECTS += dpa_test_suite_03.o
TEST_OBJECTS += dpa_test_suite_bookmark.o
TEST_OBJECTS += dpa_test_suite_05.o
TEST_OBJECTS += dpa_test_suite_06.o
endif

ifeq ($(TARGET),DB_BOOKMARK)
TEST_OBJECTS += db_test_suites.o
TEST_OBJECTS += db_test_suite_bookmark.o
TEST_OBJECTS += pkn_test_suite_bookmark.o
endif
TEST_LINK_OBJECTS = $(PCC_FOLDER)objects/db_test_init.o
ifeq ($(TARGET),default)
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/db_test_suites.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/db_test_suite_01.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/db_test_suite_02.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/db_test_suite_03.o
endif
ifeq ($(TARGET),PACKER_JSON)
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_test_suites.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_test_suite_01.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_test_suite_02.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_test_suite_03.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_test_suite_bookmark.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_test_suite_05.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_test_suite_06.o
endif

ifeq ($(TARGET),DB_BOOKMARK)
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/db_test_suites.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/db_test_suite_bookmark.o
TEST_LINK_OBJECTS += $(PCC_FOLDER)objects/pkn_test_suite_bookmark.o
endif
# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(TEST_LINK_OBJECTS)

# Object building rule
db_test_init.o : $(DBS_TEST_SRC_FOLDER)db_test_init.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)db_test_init.c -o $(PCC_FOLDER)objects/db_test_init.o

ifeq ($(TARGET),default)
db_test_suites.o : $(DBS_TEST_SRC_FOLDER)db_test_suites.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)db_test_suites.c -o $(PCC_FOLDER)objects/db_test_suites.o

db_test_suite_01.o : $(DBS_TEST_SRC_FOLDER)db_test_suite_01.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)db_test_suite_01.c -o $(PCC_FOLDER)objects/db_test_suite_01.o

db_test_suite_02.o : $(DBS_TEST_SRC_FOLDER)db_test_suite_02.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)db_test_suite_02.c -o $(PCC_FOLDER)objects/db_test_suite_02.o

db_test_suite_03.o : $(DBS_TEST_SRC_FOLDER)db_test_suite_03.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)db_test_suite_03.c -o $(PCC_FOLDER)objects/db_test_suite_03.o
endif
ifeq ($(TARGET),DB_BOOKMARK)
db_test_suites.o : $(DBS_TEST_SRC_FOLDER)db_test_suites.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)db_test_suites.c -o $(PCC_FOLDER)objects/db_test_suites.o
db_test_suite_bookmark.o : $(DBS_TEST_SRC_FOLDER)db_test_suite_bookmark.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)db_test_suite_bookmark.c -o $(PCC_FOLDER)objects/db_test_suite_bookmark.o
pkn_test_suite_bookmark.o : $(DBS_TEST_SRC_FOLDER)pkn_test_suite_bookmark.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)pkn_test_suite_bookmark.c -o $(PCC_FOLDER)objects/pkn_test_suite_bookmark.o
endif

ifeq ($(TARGET),PACKER_JSON)
dpa_test_suites.o : $(DBS_TEST_SRC_FOLDER)dpa_test_suites.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)dpa_test_suites.c -o $(PCC_FOLDER)objects/dpa_test_suites.o
dpa_test_suite_01.o : $(DBS_TEST_SRC_FOLDER)dpa_test_suite_01.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)dpa_test_suite_01.c -o $(PCC_FOLDER)objects/dpa_test_suite_01.o
dpa_test_suite_02.o : $(DBS_TEST_SRC_FOLDER)dpa_test_suite_02.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)dpa_test_suite_02.c -o $(PCC_FOLDER)objects/dpa_test_suite_02.o
dpa_test_suite_03.o : $(DBS_TEST_SRC_FOLDER)dpa_test_suite_03.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)dpa_test_suite_03.c -o $(PCC_FOLDER)objects/dpa_test_suite_03.o
dpa_test_suite_bookmark.o : $(DBS_TEST_SRC_FOLDER)dpa_test_suite_bookmark.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)dpa_test_suite_bookmark.c -o $(PCC_FOLDER)objects/dpa_test_suite_bookmark.o
dpa_test_suite_05.o : $(DBS_TEST_SRC_FOLDER)dpa_test_suite_05.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)dpa_test_suite_05.c -o $(PCC_FOLDER)objects/dpa_test_suite_05.o
dpa_test_suite_06.o : $(DBS_TEST_SRC_FOLDER)dpa_test_suite_06.c
	$(C_COMPILER) $(TEST_FLAGS) $(INC_PATH) -c $(DBS_TEST_SRC_FOLDER)dpa_test_suite_06.c -o $(PCC_FOLDER)objects/dpa_test_suite_06.o
endif

# Final command to build
build-test: $(TEST_OBJECTS)

#############################################################################################
#                              C Unit Test Compilation [END]                                #
#############################################################################################

#############################################################################################
#                                Mock Compilation [START]                                   #
#############################################################################################

# Main Source Folder
MOCK_SRC_FOLDER = $(PCC_FOLDER)mock/

# Add / override flags
MOCK_FLAGS = $(CC_FLAGS)
MOCK_FLAGS += -DCDI -DDIAG_DEBUG_LEVEL=0 -DDP_DEBUG_LEVEL=9 -DFEATURE_GLOBAL_SEARCH -DBFS_USED -DXTVSER_CONFIG_PROJECT_NAME -DXTVSER_CONFIG_MW_NAME -DXTVSER_CONFIG_PLATFORM_NAME -DXTVSER_CONFIG_CPU_NAME -DXTVSER_CONFIG_CPU_BIG_ENDIAN -DXTVSER_CONFIG_CPU_LITTLE_ENDIAN -DXTVSER_CONFIG_XTV_ROADMAP_3 -DMW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN=32

# C Unit objects
MOCK_OBJECTS = db_mock_cmcf.o
MOCK_OBJECTS += db_mock_main.o
MOCK_OBJECTS += db_mock_dbg.o
MOCK_OBJECTS += db_mock_client.o
MOCK_OBJECTS += db_mock_api.o
MOCK_OBJECTS += db_mock_storage.o
MOCK_OBJECTS += db_mock_misc.o
MOCK_OBJECTS += ceb_api_mock.o
ifeq ($(TARGET),default)
MOCK_OBJECTS += db_mock_pcdb.o
endif
MOCK_OBJECTS += db_mock_content_util.o
MOCK_OBJECTS += db_mock_globalsearch.o
ifeq ($(TARGET),PACKER_JSON)
MOCK_OBJECTS += dpa_mock_threadpool.o
MOCK_OBJECTS += db_mock_pvrdb.o
MOCK_OBJECTS += dpa_db_mock.o
endif

MOCK_LINK_OBJECTS = $(PCC_FOLDER)objects/db_mock_cmcf.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_main.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_dbg.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_client.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_api.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_storage.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_misc.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/ceb_api_mock.o
ifeq ($(TARGET),default)
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_pcdb.o
endif
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_content_util.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_globalsearch.o
ifeq ($(TARGET),PACKER_JSON)
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_mock_threadpool.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/db_mock_pvrdb.o
MOCK_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_db_mock.o
endif

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(MOCK_LINK_OBJECTS)

# Object building rule
db_mock_cmcf.o : $(MOCK_SRC_FOLDER)db_mock_cmcf.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_cmcf.c -o $(PCC_FOLDER)objects/db_mock_cmcf.o

db_mock_main.o : $(MOCK_SRC_FOLDER)db_mock_main.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_main.c -o $(PCC_FOLDER)objects/db_mock_main.o

db_mock_dbg.o : $(MOCK_SRC_FOLDER)db_mock_dbg.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_dbg.c -o $(PCC_FOLDER)objects/db_mock_dbg.o

db_mock_client.o : $(MOCK_SRC_FOLDER)db_mock_client.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_client.c -o $(PCC_FOLDER)objects/db_mock_client.o

db_mock_api.o : $(MOCK_SRC_FOLDER)db_mock_api.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_api.c -o $(PCC_FOLDER)objects/db_mock_api.o

db_mock_storage.o : $(MOCK_SRC_FOLDER)db_mock_storage.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_storage.c -o $(PCC_FOLDER)objects/db_mock_storage.o

db_mock_misc.o : $(MOCK_SRC_FOLDER)db_mock_misc.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_misc.c -o $(PCC_FOLDER)objects/db_mock_misc.o
	
ifeq ($(TARGET),default)
db_mock_pcdb.o : $(MOCK_SRC_FOLDER)db_mock_pcdb.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_pcdb.c -o $(PCC_FOLDER)objects/db_mock_pcdb.o
endif

db_mock_content_util.o : $(MOCK_SRC_FOLDER)db_mock_content_util.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_content_util.c -o $(PCC_FOLDER)objects/db_mock_content_util.o

db_mock_globalsearch.o : $(MOCK_SRC_FOLDER)db_mock_globalsearch.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_globalsearch.c -o $(PCC_FOLDER)objects/db_mock_globalsearch.o
ifeq ($(TARGET),PACKER_JSON)
dpa_mock_threadpool.o : $(MOCK_SRC_FOLDER)dpa_mock_threadpool.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)dpa_mock_threadpool.c -o $(PCC_FOLDER)objects/dpa_mock_threadpool.o
db_mock_pvrdb.o : $(MOCK_SRC_FOLDER)db_mock_pvrdb.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)db_mock_pvrdb.c -o $(PCC_FOLDER)objects/db_mock_pvrdb.o
dpa_db_mock.o : $(MOCK_SRC_FOLDER)dpa_db_mock.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)dpa_db_mock.c -o $(PCC_FOLDER)objects/dpa_db_mock.o
endif
ceb_api_mock.o : $(MOCK_SRC_FOLDER)ceb_api_mock.c
	$(C_COMPILER) $(MOCK_FLAGS) $(INC_PATH) -c $(MOCK_SRC_FOLDER)ceb_api_mock.c -o $(PCC_FOLDER)objects/ceb_api_mock.o

# Final command to build
build-mock: $(MOCK_OBJECTS)

#############################################################################################
#                           Storage Helper Compilation [END]                                #
#############################################################################################

#############################################################################################
#                                SQLite Compilation [START]                                 #
#############################################################################################

# Main Source Folder
SQLITE_SRC_FOLDER = $(PCC_FOLDER)cmcf/src/sqlite/code/

# Add / override flags
SQLITE_FLAGS = $(CC_FLAGS)
#SQLITE_FLAGS += -DSQLITE_OS_OTHER=1
SQLITE_FLAGS += -DSQLITE_OMIT_LOAD_EXTENSION=0
SQLITE_FLAGS += -DSQLITE_THREADSAFE=0
SQLITE_FLAGS += -DSQLITE_HOMEGROWN_RECURSIVE_MUTEX
#SQLITE_FLAGS += -DSQLITE_OMIT_SHARED_CACHE=0
SQLITE_FLAGS += -DSQLITE_OMIT_FLOATING_POINT=0
SQLITE_FLAGS += -DSQLITE_NO_SYNC
SQLITE_FLAGS += -DSQLITE_OS_UNIX
#SQLITE_FLAGS += -DSQLITE_OS_STB
#SQLITE_FLAGS += -DSQLITE_OS_BFS
#SQLITE_FLAGS += -DSQLITE_OS_OFS

# Newly added for SQLITE v3.7.2
SQLITE_FLAGS += -DSQLITE_OMIT_COMPILEOPTION_DIAGS
SQLITE_FLAGS += -DSQLITE_32BIT_ROWID
SQLITE_FLAGS += -DSQLITE_DISABLE_DIRSYNC
SQLITE_FLAGS += -DSQLITE_DISABLE_LFS
SQLITE_FLAGS += -DSQLITE_OMIT_AUTOVACUUM
SQLITE_FLAGS += -DSQLITE_OMIT_BUILTIN_TEST
SQLITE_FLAGS += -DSQLITE_OMIT_EXPLAIN
SQLITE_FLAGS += -DSQLITE_OMIT_LOOKASIDE
SQLITE_FLAGS += -DSQLITE_OMIT_TCL_VARIABLE
SQLITE_FLAGS += -DSQLITE_OMIT_XFER_OPT
SQLITE_FLAGS += -DSQLITE_OMIT_DATETIME_FUNCS

#SQLITE_FLAGS += -DSQLITE_OMIT_REINDEX
#SQLITE_FLAGS += -DSQLITE_OMIT_VACUUM
#SQLITE_FLAGS += -DSQLITE_OMIT_WAL
#SQLITE_FLAGS += -DSQLITE_OMIT_WSD
#SQLITE_FLAGS += -DSQLITE_OMIT_ANALYZE
#SQLITE_FLAGS += -DSQLITE_OMIT_TRIGGER=0
#SQLITE_FLAGS += -DSQLITE_OMIT_DATETIME_FUNCS=0
#SQLITE_FLAGS += -DSQLITE_OMIT_TRACE=0
#SQLITE_FLAGS += -DSQLITE_OMIT_VIRTUALTABLE=0

# C Unit objects
SQLITE_OBJECTS = alter.o
SQLITE_OBJECTS += analyze.o
SQLITE_OBJECTS += attach.o
SQLITE_OBJECTS += auth.o
SQLITE_OBJECTS += backup.o
SQLITE_OBJECTS += bitvec.o
SQLITE_OBJECTS += btmutex.o
SQLITE_OBJECTS += btree.o
SQLITE_OBJECTS += build.o
SQLITE_OBJECTS += callback.o
SQLITE_OBJECTS += complete.o
##SQLITE_OBJECTS += ctime.o
SQLITE_OBJECTS += date.o
SQLITE_OBJECTS += delete.o
SQLITE_OBJECTS += expr.o
SQLITE_OBJECTS += fault.o
SQLITE_OBJECTS += fkey.o
SQLITE_OBJECTS += func.o
SQLITE_OBJECTS += global.o
SQLITE_OBJECTS += hash.o
SQLITE_OBJECTS += insert.o
##SQLITE_OBJECTS += journal.o
SQLITE_OBJECTS += legacy.o
SQLITE_OBJECTS += loadext.o
SQLITE_OBJECTS += main.o
SQLITE_OBJECTS += malloc.o
SQLITE_OBJECTS += mem0.o
SQLITE_OBJECTS += mem1.o
SQLITE_OBJECTS += mem2.o
SQLITE_OBJECTS += mem3.o
SQLITE_OBJECTS += mem5.o
SQLITE_OBJECTS += mem6.o
SQLITE_OBJECTS += memjournal.o
SQLITE_OBJECTS += mutex.o
SQLITE_OBJECTS += mutex_noop.o
#SQLITE_OBJECTS += mutex_os2.o
#SQLITE_OBJECTS += mutex_stb.o
SQLITE_OBJECTS += mutex_unix.o
#SQLITE_OBJECTS += mutex_w32.o
SQLITE_OBJECTS += notify.o
SQLITE_OBJECTS += opcodes.o
SQLITE_OBJECTS += os.o
#SQLITE_OBJECTS += os_os2.o
#SQLITE_OBJECTS += os_stb.o
#SQLITE_OBJECTS += os_bfs.o
#SQLITE_OBJECTS += os_ofs.o
SQLITE_OBJECTS += os_unix.o
#SQLITE_OBJECTS += os_win.o
SQLITE_OBJECTS += pager.o
SQLITE_OBJECTS += parse.o
SQLITE_OBJECTS += pcache1.o
SQLITE_OBJECTS += pcache.o
SQLITE_OBJECTS += pragma.o
SQLITE_OBJECTS += prepare.o
SQLITE_OBJECTS += printf.o
SQLITE_OBJECTS += random.o
SQLITE_OBJECTS += resolve.o
SQLITE_OBJECTS += rowset.o
SQLITE_OBJECTS += rtree.o
SQLITE_OBJECTS += select.o
SQLITE_OBJECTS += sql_table.o
SQLITE_OBJECTS += status.o
SQLITE_OBJECTS += tokenize.o
SQLITE_OBJECTS += trigger.o
SQLITE_OBJECTS += update.o
SQLITE_OBJECTS += utf.o
SQLITE_OBJECTS += util.o
SQLITE_OBJECTS += vacuum.o
SQLITE_OBJECTS += vdbe.o
SQLITE_OBJECTS += vdbeapi.o
SQLITE_OBJECTS += vdbeaux.o
SQLITE_OBJECTS += vdbeblob.o
SQLITE_OBJECTS += vdbemem.o
SQLITE_OBJECTS += vdbetrace.o
SQLITE_OBJECTS += vtab.o
SQLITE_OBJECTS += wal.o
SQLITE_OBJECTS += walker.o
SQLITE_OBJECTS += where.o
SQLITE_OBJECTS += sqlitemem.o

SQLITE_LINK_OBJECTS = $(PCC_FOLDER)objects/alter.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/analyze.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/attach.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/auth.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/backup.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/bitvec.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/btmutex.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/btree.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/build.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/callback.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/complete.o
##SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/ctime.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/date.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/delete.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/expr.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/fault.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/fkey.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/func.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/global.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/hash.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/insert.o
##SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/journal.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/legacy.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/loadext.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/main.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/malloc.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mem0.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mem1.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mem2.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mem3.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mem5.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mem6.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/memjournal.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mutex.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mutex_noop.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mutex_os2.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mutex_stb.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mutex_unix.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/mutex_w32.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/notify.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/opcodes.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/os.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/os_os2.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/os_stb.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/os_bfs.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/os_ofs.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/os_unix.o
#SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/os_win.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/pager.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/parse.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/pcache1.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/pcache.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/pragma.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/prepare.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/printf.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/random.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/resolve.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/rowset.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/rtree.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/select.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/sql_table.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/status.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/tokenize.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/trigger.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/update.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/utf.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/util.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vacuum.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vdbe.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vdbeapi.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vdbeaux.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vdbeblob.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vdbemem.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vdbetrace.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/vtab.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/wal.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/walker.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/where.o
SQLITE_LINK_OBJECTS += $(PCC_FOLDER)objects/sqlitemem.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(SQLITE_LINK_OBJECTS)

# Object building rule
alter.o : $(SQLITE_SRC_FOLDER)alter.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)alter.c -o $(PCC_FOLDER)objects/alter.o

analyze.o : $(SQLITE_SRC_FOLDER)analyze.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)analyze.c -o $(PCC_FOLDER)objects/analyze.o

attach.o : $(SQLITE_SRC_FOLDER)attach.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)attach.c -o $(PCC_FOLDER)objects/attach.o

auth.o : $(SQLITE_SRC_FOLDER)auth.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)auth.c -o $(PCC_FOLDER)objects/auth.o

backup.o : $(SQLITE_SRC_FOLDER)backup.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)backup.c -o $(PCC_FOLDER)objects/backup.o

bitvec.o : $(SQLITE_SRC_FOLDER)bitvec.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)bitvec.c -o $(PCC_FOLDER)objects/bitvec.o

btmutex.o : $(SQLITE_SRC_FOLDER)btmutex.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)btmutex.c -o $(PCC_FOLDER)objects/btmutex.o

btree.o : $(SQLITE_SRC_FOLDER)btree.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)btree.c -o $(PCC_FOLDER)objects/btree.o

build.o : $(SQLITE_SRC_FOLDER)build.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)build.c -o $(PCC_FOLDER)objects/build.o

callback.o : $(SQLITE_SRC_FOLDER)callback.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)callback.c -o $(PCC_FOLDER)objects/callback.o

complete.o : $(SQLITE_SRC_FOLDER)complete.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)complete.c -o $(PCC_FOLDER)objects/complete.o

ctime.o : $(SQLITE_SRC_FOLDER)ctime.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)ctime.c -o $(PCC_FOLDER)objects/ctime.o

date.o : $(SQLITE_SRC_FOLDER)date.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)date.c -o $(PCC_FOLDER)objects/date.o

delete.o : $(SQLITE_SRC_FOLDER)delete.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)delete.c -o $(PCC_FOLDER)objects/delete.o

expr.o : $(SQLITE_SRC_FOLDER)expr.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)expr.c -o $(PCC_FOLDER)objects/expr.o

fault.o : $(SQLITE_SRC_FOLDER)fault.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)fault.c -o $(PCC_FOLDER)objects/fault.o

fkey.o : $(SQLITE_SRC_FOLDER)fkey.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)fkey.c -o $(PCC_FOLDER)objects/fkey.o

func.o : $(SQLITE_SRC_FOLDER)func.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)func.c -o $(PCC_FOLDER)objects/func.o

global.o : $(SQLITE_SRC_FOLDER)global.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)global.c -o $(PCC_FOLDER)objects/global.o

hash.o : $(SQLITE_SRC_FOLDER)hash.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)hash.c -o $(PCC_FOLDER)objects/hash.o

insert.o : $(SQLITE_SRC_FOLDER)insert.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)insert.c -o $(PCC_FOLDER)objects/insert.o

journal.o : $(SQLITE_SRC_FOLDER)journal.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)journal.c -o $(PCC_FOLDER)objects/journal.o

legacy.o : $(SQLITE_SRC_FOLDER)legacy.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)legacy.c -o $(PCC_FOLDER)objects/legacy.o

loadext.o : $(SQLITE_SRC_FOLDER)loadext.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)loadext.c -o $(PCC_FOLDER)objects/loadext.o

main.o : $(SQLITE_SRC_FOLDER)main.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)main.c -o $(PCC_FOLDER)objects/main.o

malloc.o : $(SQLITE_SRC_FOLDER)malloc.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)malloc.c -o $(PCC_FOLDER)objects/malloc.o

mem0.o : $(SQLITE_SRC_FOLDER)mem0.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mem0.c -o $(PCC_FOLDER)objects/mem0.o

mem1.o : $(SQLITE_SRC_FOLDER)mem1.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mem1.c -o $(PCC_FOLDER)objects/mem1.o

mem2.o : $(SQLITE_SRC_FOLDER)mem2.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mem2.c -o $(PCC_FOLDER)objects/mem2.o

mem3.o : $(SQLITE_SRC_FOLDER)mem3.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mem3.c -o $(PCC_FOLDER)objects/mem3.o

mem5.o : $(SQLITE_SRC_FOLDER)mem5.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mem5.c -o $(PCC_FOLDER)objects/mem5.o

mem6.o : $(SQLITE_SRC_FOLDER)mem6.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mem6.c -o $(PCC_FOLDER)objects/mem6.o

memjournal.o : $(SQLITE_SRC_FOLDER)memjournal.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)memjournal.c -o $(PCC_FOLDER)objects/memjournal.o

mutex.o : $(SQLITE_SRC_FOLDER)mutex.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mutex.c -o $(PCC_FOLDER)objects/mutex.o

mutex_noop.o : $(SQLITE_SRC_FOLDER)mutex_noop.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mutex_noop.c -o $(PCC_FOLDER)objects/mutex_noop.o

mutex_os2.o : $(SQLITE_SRC_FOLDER)mutex_os2.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mutex_os2.c -o $(PCC_FOLDER)objects/mutex_os2.o

mutex_stb.o : $(SQLITE_SRC_FOLDER)mutex_stb.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mutex_stb.c -o $(PCC_FOLDER)objects/mutex_stb.o

mutex_unix.o : $(SQLITE_SRC_FOLDER)mutex_unix.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mutex_unix.c -o $(PCC_FOLDER)objects/mutex_unix.o

mutex_w32.o : $(SQLITE_SRC_FOLDER)mutex_w32.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)mutex_w32.c -o $(PCC_FOLDER)objects/mutex_w32.o

notify.o : $(SQLITE_SRC_FOLDER)notify.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)notify.c -o $(PCC_FOLDER)objects/notify.o

opcodes.o : $(SQLITE_SRC_FOLDER)opcodes.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)opcodes.c -o $(PCC_FOLDER)objects/opcodes.o

os.o : $(SQLITE_SRC_FOLDER)os.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)os.c -o $(PCC_FOLDER)objects/os.o

os_os2.o : $(SQLITE_SRC_FOLDER)os_os2.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)os_os2.c -o $(PCC_FOLDER)objects/os_os2.o

os_stb.o : $(SQLITE_SRC_FOLDER)os_stb.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)os_stb.c -o $(PCC_FOLDER)objects/os_stb.o

os_bfs.o : $(SQLITE_SRC_FOLDER)os_bfs.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)os_bfs.c -o $(PCC_FOLDER)objects/os_bfs.o

os_ofs.o : $(SQLITE_SRC_FOLDER)os_ofs.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)os_ofs.c -o $(PCC_FOLDER)objects/os_ofs.o

os_unix.o : $(SQLITE_SRC_FOLDER)os_unix.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)os_unix.c -o $(PCC_FOLDER)objects/os_unix.o

os_win.o : $(SQLITE_SRC_FOLDER)os_win.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)os_win.c -o $(PCC_FOLDER)objects/os_win.o

pager.o : $(SQLITE_SRC_FOLDER)pager.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)pager.c -o $(PCC_FOLDER)objects/pager.o

parse.o : $(SQLITE_SRC_FOLDER)parse.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)parse.c -o $(PCC_FOLDER)objects/parse.o

pcache1.o : $(SQLITE_SRC_FOLDER)pcache1.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)pcache1.c -o $(PCC_FOLDER)objects/pcache1.o

pcache.o : $(SQLITE_SRC_FOLDER)pcache.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)pcache.c -o $(PCC_FOLDER)objects/pcache.o

pragma.o : $(SQLITE_SRC_FOLDER)pragma.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)pragma.c -o $(PCC_FOLDER)objects/pragma.o

prepare.o : $(SQLITE_SRC_FOLDER)prepare.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)prepare.c -o $(PCC_FOLDER)objects/prepare.o

printf.o : $(SQLITE_SRC_FOLDER)printf.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)printf.c -o $(PCC_FOLDER)objects/printf.o

random.o : $(SQLITE_SRC_FOLDER)random.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)random.c -o $(PCC_FOLDER)objects/random.o

resolve.o : $(SQLITE_SRC_FOLDER)resolve.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)resolve.c -o $(PCC_FOLDER)objects/resolve.o

rowset.o : $(SQLITE_SRC_FOLDER)rowset.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)rowset.c -o $(PCC_FOLDER)objects/rowset.o

rtree.o : $(SQLITE_SRC_FOLDER)rtree.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)rtree.c -o $(PCC_FOLDER)objects/rtree.o

select.o : $(SQLITE_SRC_FOLDER)select.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)select.c -o $(PCC_FOLDER)objects/select.o

sql_table.o : $(SQLITE_SRC_FOLDER)sql_table.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)sql_table.c -o $(PCC_FOLDER)objects/sql_table.o

status.o : $(SQLITE_SRC_FOLDER)status.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)status.c -o $(PCC_FOLDER)objects/status.o

tokenize.o : $(SQLITE_SRC_FOLDER)tokenize.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)tokenize.c -o $(PCC_FOLDER)objects/tokenize.o

trigger.o : $(SQLITE_SRC_FOLDER)trigger.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)trigger.c -o $(PCC_FOLDER)objects/trigger.o

update.o : $(SQLITE_SRC_FOLDER)update.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)update.c -o $(PCC_FOLDER)objects/update.o

utf.o : $(SQLITE_SRC_FOLDER)utf.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)utf.c -o $(PCC_FOLDER)objects/utf.o

util.o : $(SQLITE_SRC_FOLDER)util.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)util.c -o $(PCC_FOLDER)objects/util.o

vacuum.o : $(SQLITE_SRC_FOLDER)vacuum.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vacuum.c -o $(PCC_FOLDER)objects/vacuum.o

vdbe.o : $(SQLITE_SRC_FOLDER)vdbe.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vdbe.c -o $(PCC_FOLDER)objects/vdbe.o

vdbeapi.o : $(SQLITE_SRC_FOLDER)vdbeapi.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vdbeapi.c -o $(PCC_FOLDER)objects/vdbeapi.o

vdbeaux.o : $(SQLITE_SRC_FOLDER)vdbeaux.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vdbeaux.c -o $(PCC_FOLDER)objects/vdbeaux.o

vdbeblob.o : $(SQLITE_SRC_FOLDER)vdbeblob.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vdbeblob.c -o $(PCC_FOLDER)objects/vdbeblob.o

vdbemem.o : $(SQLITE_SRC_FOLDER)vdbemem.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vdbemem.c -o $(PCC_FOLDER)objects/vdbemem.o

vdbetrace.o : $(SQLITE_SRC_FOLDER)vdbetrace.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vdbetrace.c -o $(PCC_FOLDER)objects/vdbetrace.o

vtab.o : $(SQLITE_SRC_FOLDER)vtab.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)vtab.c -o $(PCC_FOLDER)objects/vtab.o

wal.o : $(SQLITE_SRC_FOLDER)wal.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)wal.c -o $(PCC_FOLDER)objects/wal.o

walker.o : $(SQLITE_SRC_FOLDER)walker.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)walker.c -o $(PCC_FOLDER)objects/walker.o

where.o : $(SQLITE_SRC_FOLDER)where.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)where.c -o $(PCC_FOLDER)objects/where.o

sqlitemem.o : $(SQLITE_SRC_FOLDER)sqlitemem.c
	$(C_COMPILER) $(SQLITE_FLAGS) $(INC_PATH) -c $(SQLITE_SRC_FOLDER)sqlitemem.c -o $(PCC_FOLDER)objects/sqlitemem.o

# Final command to build
build-sqlite: $(SQLITE_OBJECTS)

#############################################################################################
#                                SQLite Compilation [END]                                   #
#############################################################################################


#############################################################################################
#                          DB Misc Source Compilation [START]                             #
#############################################################################################

# Main Source Folder
DB_SRC_FOLDER = $(DB_FOLDER)src/

# Add / override flags
DB_FLAGS = -DCDI $(CC_FLAGS) -DDB_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11

ifeq ($(TARGET),default)
# C Unit objects
DB_OBJECTS = dp_api.o
DB_OBJECTS += db_init.o
DB_OBJECTS += db_client.o

DB_LINK_OBJECTS = $(PCC_FOLDER)objects/dp_api.o
DB_LINK_OBJECTS += $(PCC_FOLDER)objects/db_init.o
DB_LINK_OBJECTS += $(PCC_FOLDER)objects/db_client.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(DB_LINK_OBJECTS)

# Object building rule
dp_api.o : $(DB_SRC_FOLDER)../../src/dp_api.c
	$(C_COMPILER) $(DB_FLAGS) $(INC_PATH) -c $(DB_SRC_FOLDER)../../src/dp_api.c -o $(PCC_FOLDER)objects/dp_api.o

db_init.o : $(DB_SRC_FOLDER)db_init.c
	$(C_COMPILER) $(DB_FLAGS) $(INC_PATH) -c $(DB_SRC_FOLDER)db_init.c -o $(PCC_FOLDER)objects/db_init.o

db_client.o : $(DB_SRC_FOLDER)db_client.c
	$(C_COMPILER) $(DB_FLAGS) $(INC_PATH) -c $(DB_SRC_FOLDER)db_client.c -o $(PCC_FOLDER)objects/db_client.o

endif
# Final command to build
build-db: $(DB_OBJECTS)

#############################################################################################
#                          DB Misc Source Compilation [END]                               #
#############################################################################################

#############################################################################################
#                          DB Service Source Compilation [START]                            #
#############################################################################################

# Main Source Folder
DBS_SRC_FOLDER = $(DB_FOLDER)service/src/
DBS_ONS_SRC_FOLDER = $(DB_FOLDER)service/src/ons/src/

# Add / override flags
DBS_FLAGS = $(CC_FLAGS)
DBS_FLAGS += -DCDI -DDBS_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11

ifeq ($(TARGET),default)
# C Unit objects
DBS_OBJECTS = service_api.o
DBS_OBJECTS += service_bat.o
DBS_OBJECTS += service_blk.o
DBS_OBJECTS += service_cfg.o
DBS_OBJECTS += service_db.o
DBS_OBJECTS += service_fav.o
DBS_OBJECTS += service_sdt.o
DBS_OBJECTS += service_task.o
DBS_OBJECTS += service_access.o
DBS_OBJECTS += service_cmdc.o
DBS_OBJECTS += service_ons.o
DBS_OBJECTS += service_onsdb.o
DBS_OBJECTS += service_onsutil.o
DBS_OBJECTS += service_onsmapper.o

DBS_LINK_OBJECTS = $(PCC_FOLDER)objects/service_api.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_bat.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_blk.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_cfg.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_db.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_fav.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_sdt.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_task.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_access.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_cmdc.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_ons.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_onsdb.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_onsutil.o
DBS_LINK_OBJECTS += $(PCC_FOLDER)objects/service_onsmapper.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(DBS_LINK_OBJECTS)

# Object building rule
service_api.o : $(DBS_SRC_FOLDER)service_api.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_api.c -o $(PCC_FOLDER)objects/service_api.o

service_bat.o : $(DBS_SRC_FOLDER)service_bat.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_bat.c -o $(PCC_FOLDER)objects/service_bat.o

service_blk.o : $(DBS_SRC_FOLDER)service_blk.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_blk.c -o $(PCC_FOLDER)objects/service_blk.o

service_cfg.o : $(DBS_SRC_FOLDER)service_cfg.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_cfg.c -o $(PCC_FOLDER)objects/service_cfg.o

service_db.o : $(DBS_SRC_FOLDER)service_db.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_db.c -o $(PCC_FOLDER)objects/service_db.o

service_fav.o : $(DBS_SRC_FOLDER)service_fav.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_fav.c -o $(PCC_FOLDER)objects/service_fav.o

service_sdt.o : $(DBS_SRC_FOLDER)service_sdt.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_sdt.c -o $(PCC_FOLDER)objects/service_sdt.o

service_task.o : $(DBS_SRC_FOLDER)service_task.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_task.c -o $(PCC_FOLDER)objects/service_task.o

service_access.o : $(DBS_SRC_FOLDER)service_access.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_access.c -o $(PCC_FOLDER)objects/service_access.o

service_cmdc.o : $(DBS_SRC_FOLDER)service_cmdc.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_SRC_FOLDER)service_cmdc.c -o $(PCC_FOLDER)objects/service_cmdc.o

service_ons.o : $(DBS_ONS_SRC_FOLDER)service_ons.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_ONS_SRC_FOLDER)service_ons.c -o $(PCC_FOLDER)objects/service_ons.o

service_onsdb.o : $(DBS_ONS_SRC_FOLDER)service_onsdb.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_ONS_SRC_FOLDER)service_onsdb.c -o $(PCC_FOLDER)objects/service_onsdb.o

service_onsutil.o : $(DBS_ONS_SRC_FOLDER)service_onsutil.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_ONS_SRC_FOLDER)service_onsutil.c -o $(PCC_FOLDER)objects/service_onsutil.o

service_onsmapper.o : $(DBS_ONS_SRC_FOLDER)service_onsmapper.c
	$(C_COMPILER) $(DBS_FLAGS) $(INC_PATH) -c $(DBS_ONS_SRC_FOLDER)service_onsmapper.c -o $(PCC_FOLDER)objects/service_onsmapper.o

endif
# Final command to build
build-dbs: $(DBS_OBJECTS)

#############################################################################################
#                          DB OD Source Compilation [START]                             #
#############################################################################################

# Main Source Folder
DBOD_SRC_FOLDER = $(DB_FOLDER)od/plugins/pvr/src/

# Add / override flags
DBOD_FLAGS = $(CC_FLAGS)
DBOD_FLAGS += -DCDI -DDBO_PVR_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11 -DXTVSER_CONFIG_PROJECT_NAME -DXTVSER_CONFIG_MW_NAME -DXTVSER_CONFIG_PLATFORM_NAME -DXTVSER_CONFIG_CPU_NAME -DXTVSER_CONFIG_CPU_BIG_ENDIAN -DXTVSER_CONFIG_CPU_LITTLE_ENDIAN -DXTVSER_CONFIG_XTV_ROADMAP_3 -DMW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN=32

ifeq ($(TARGET),default)
# C Unit objects
DBOD_OBJECTS += dbo_pvr_db.o
DBOD_OBJECTS += dbo_pvr_if.o
DBOD_OBJECTS += dbo_pvr_init.o
DBOD_OBJECTS += dbo_pvr_pcdb.o
DBOD_OBJECTS += dbo_pvr_serach.o
DBOD_OBJECTS += dbo_pvr_task.o

DBOD_LINK_OBJECTS += $(PCC_FOLDER)objects/dbo_pvr_db.o
DBOD_LINK_OBJECTS += $(PCC_FOLDER)objects/dbo_pvr_if.o
DBOD_LINK_OBJECTS += $(PCC_FOLDER)objects/dbo_pvr_init.o
DBOD_LINK_OBJECTS += $(PCC_FOLDER)objects/dbo_pvr_pcdb.o
DBOD_LINK_OBJECTS += $(PCC_FOLDER)objects/dbo_pvr_serach.o
DBOD_LINK_OBJECTS += $(PCC_FOLDER)objects/dbo_pvr_task.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(DBOD_LINK_OBJECTS)

# Object building rule
dbo_pvr_db.o : $(DBOD_SRC_FOLDER)dbo_pvr_db.c
	$(C_COMPILER) $(DBOD_FLAGS) $(INC_PATH) -c $(DBOD_SRC_FOLDER)dbo_pvr_db.c -o $(PCC_FOLDER)objects/dbo_pvr_db.o

dbo_pvr_if.o : $(DBOD_SRC_FOLDER)dbo_pvr_if.c
	$(C_COMPILER) $(DBOD_FLAGS) $(INC_PATH) -c $(DBOD_SRC_FOLDER)dbo_pvr_if.c -o $(PCC_FOLDER)objects/dbo_pvr_if.o

dbo_pvr_init.o : $(DBOD_SRC_FOLDER)dbo_pvr_init.c
	$(C_COMPILER) $(DBOD_FLAGS) $(INC_PATH) -c $(DBOD_SRC_FOLDER)dbo_pvr_init.c -o $(PCC_FOLDER)objects/dbo_pvr_init.o

dbo_pvr_pcdb.o : $(DBOD_SRC_FOLDER)dbo_pvr_pcdb.c
	$(C_COMPILER) $(DBOD_FLAGS) $(INC_PATH) -c $(DBOD_SRC_FOLDER)dbo_pvr_pcdb.c -o $(PCC_FOLDER)objects/dbo_pvr_pcdb.o

dbo_pvr_serach.o : $(DBOD_SRC_FOLDER)dbo_pvr_serach.c
	$(C_COMPILER) $(DBOD_FLAGS) $(INC_PATH) -c $(DBOD_SRC_FOLDER)dbo_pvr_serach.c -o $(PCC_FOLDER)objects/dbo_pvr_serach.o

dbo_pvr_task.o : $(DBOD_SRC_FOLDER)dbo_pvr_task.c
	$(C_COMPILER) $(DBOD_FLAGS) $(INC_PATH) -c $(DBOD_SRC_FOLDER)dbo_pvr_task.c -o $(PCC_FOLDER)objects/dbo_pvr_task.o

endif
# Final command to build
build-dbod: $(DBOD_OBJECTS)

#############################################################################################
#                               DB OD Compilation [END]                                #
#############################################################################################

#############################################################################################
#                          DB Event Source Compilation [START]                             #
#############################################################################################

# Main Source Folder
DBE_SRC_FOLDER = $(DB_FOLDER)event/src/

# Add / override flags
DBE_FLAGS = $(CC_FLAGS)
DBE_FLAGS += -DCDI -DDBE_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11

ifeq ($(TARGET),default)
# C Unit objects
DBE_OBJECTS = event_access.o
DBE_OBJECTS += event_db.o
DBE_OBJECTS += event_cfg.o
DBE_OBJECTS += map_db.o

DBE_LINK_OBJECTS = $(PCC_FOLDER)objects/event_access.o
DBE_LINK_OBJECTS += $(PCC_FOLDER)objects/event_db.o
DBE_LINK_OBJECTS += $(PCC_FOLDER)objects/event_cfg.o
DBE_LINK_OBJECTS += $(PCC_FOLDER)objects/map_db.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(DBE_LINK_OBJECTS)

# Object building rule
event_access.o : $(DBE_SRC_FOLDER)event_access.c
	$(C_COMPILER) $(DBE_FLAGS) $(INC_PATH) -c $(DBE_SRC_FOLDER)event_access.c -o $(PCC_FOLDER)objects/event_access.o
event_db.o : $(DBE_SRC_FOLDER)event_db.c
	$(C_COMPILER) $(DBE_FLAGS) $(INC_PATH) -c $(DBE_SRC_FOLDER)event_db.c -o $(PCC_FOLDER)objects/event_db.o
event_cfg.o : $(DBE_SRC_FOLDER)event_cfg.c
	$(C_COMPILER) $(DBE_FLAGS) $(INC_PATH) -c $(DBE_SRC_FOLDER)event_cfg.c -o $(PCC_FOLDER)objects/event_cfg.o
map_db.o : $(DBE_SRC_FOLDER)map_db.c
	$(C_COMPILER) $(DBE_FLAGS) $(INC_PATH) -c $(DBE_SRC_FOLDER)map_db.c -o $(PCC_FOLDER)objects/map_db.o

endif
# Final command to build
build-dbe: $(DBE_OBJECTS)

#############################################################################################
#                               DB Source Compilation [END]                                #
#############################################################################################

#############################################################################################
#                               CAL Source Compilation [START]                              #
#############################################################################################

# Main Source Folder
CAL_SRC_FOLDER = $(DB_FOLDER)cal/src/

# Add / override flags
CAL_FLAGS = $(CC_FLAGS)
CAL_FLAGS += -DCDI -DCAL_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11

ifeq ($(TARGET),default)
# C Unit objects
CAL_OBJECTS += cal_cmdc_si_response.o

CAL_LINK_OBJECTS += $(PCC_FOLDER)objects/cal_cmdc_si_response.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(CAL_LINK_OBJECTS)

# Object building rule
cal_cmdc_si_response.o : $(CAL_SRC_FOLDER)cal_cmdc_si_response.c
	$(C_COMPILER) $(CAL_FLAGS) $(INC_PATH) -c $(CAL_SRC_FOLDER)cal_cmdc_si_response.c -o $(PCC_FOLDER)objects/cal_cmdc_si_response.o

endif
# Final command to build
build-cal: $(CAL_OBJECTS)

#############################################################################################
#                               CAL Source Compilation [END]                                #
#############################################################################################

#############################################################################################
#                          DB BOOKMARK Source Compilation [START]                             #
#############################################################################################
DBB_SRC_FOLDER = $(DB_FOLDER)bookmark/src/
DBB_FLAGS = $(CC_FLAGS)
ifeq ($(TARGET),DB_BOOKMARK)
DBB_FLAGS += -DCDI -DDBB_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11 -DENABLE_RCE_SUPPORT
# C Unit objects
DBB_OBJECTS += bookmark_db.o
DBB_LINK_OBJECTS = $(PCC_FOLDER)objects/bookmark_db.o
# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(DBB_LINK_OBJECTS)
# Object building rule
bookmark_db.o : $(DBB_SRC_FOLDER)bookmark_db.c
	$(C_COMPILER) $(DBB_FLAGS) $(INC_PATH) -c $(DBB_SRC_FOLDER)bookmark_db.c -o $(PCC_FOLDER)objects/bookmark_db.o
endif
# Final command to build
build-bookmark: $(DBB_OBJECTS)
#############################################################################################
#                          DB BOOKMARK Source Compilation [END]                             #
#############################################################################################
#############################################################################################
#                              PACKER Source Compilation [START]                            #
#############################################################################################

# Main Source Folder
PKR_SRC_FOLDER = $(DB_FOLDER)../packer/common/

# Add / override flags
PKR_FLAGS = $(CC_FLAGS)
PKR_FLAGS += -DCDI -DPKR_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11

ifeq ($(TARGET),default)
# C Unit objects
PKR_OBJECTS = pkr_init.o
PKR_OBJECTS += pkr_task.o

PKR_LINK_OBJECTS += $(PCC_FOLDER)objects/pkr_init.o
PKR_LINK_OBJECTS += $(PCC_FOLDER)objects/pkr_task.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(PKR_LINK_OBJECTS)

# Object building rule
pkr_init.o : $(PKR_SRC_FOLDER)pkr_init.c
	$(C_COMPILER) $(PKR_FLAGS) $(INC_PATH) -c $(PKR_SRC_FOLDER)pkr_init.c -o $(PCC_FOLDER)objects/pkr_init.o

pkr_task.o : $(PKR_SRC_FOLDER)pkr_task.c
	$(C_COMPILER) $(PKR_FLAGS) $(INC_PATH) -c $(PKR_SRC_FOLDER)pkr_task.c -o $(PCC_FOLDER)objects/pkr_task.o

endif
# Final command to build
build-pkr: $(PKR_OBJECTS)

#############################################################################################
#                             PACKER Source Compilation [END]                               #
#############################################################################################

#############################################################################################
#                          PACKER NATIVE Source Compilation [START]                         #
#############################################################################################

# Main Source Folder
PKN_SRC_FOLDER = $(DB_FOLDER)../packer/native/src/

# Add / override flags
PKN_FLAGS = $(CC_FLAGS)
PKN_FLAGS += -DCDI -DPKN_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11

ifeq ($(TARGET),default)
# C Unit objects
PKN_OBJECTS = pkn_init.o
PKN_OBJECTS += pkn_query.o

PKN_LINK_OBJECTS += $(PCC_FOLDER)objects/pkn_init.o
PKN_LINK_OBJECTS += $(PCC_FOLDER)objects/pkn_query.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(PKN_LINK_OBJECTS)

# Object building rule
pkn_init.o : $(PKN_SRC_FOLDER)pkn_init.c
	$(C_COMPILER) $(PKN_FLAGS) $(INC_PATH) -c $(PKN_SRC_FOLDER)pkn_init.c -o $(PCC_FOLDER)objects/pkn_init.o
pkn_query.o : $(PKN_SRC_FOLDER)pkn_query.c
	$(C_COMPILER) $(PKN_FLAGS) $(INC_PATH) -c $(PKN_SRC_FOLDER)pkn_query.c -o $(PCC_FOLDER)objects/pkn_query.o

endif
# Final command to build
build-pkn: $(PKN_OBJECTS)

#############################################################################################
#                          PACKER NATIVE Source Compilation [END]                           #
#############################################################################################

#############################################################################################
#                          PACKER NATIVE Search Source Compilation [START]                         #
#############################################################################################

# Main Source Folder
PKN_SEARCH_SRC_FOLDER = $(DB_FOLDER)../packer/native/search/src/

# Add / override flags
PKN_SEARCH_FLAGS = $(CC_FLAGS)
PKN_SEARCH_FLAGS += -DCDI -DPKN_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11 -DFEATURE_GLOBAL_SEARCH -DXTVSER_CONFIG_PROJECT_NAME -DXTVSER_CONFIG_MW_NAME -DXTVSER_CONFIG_PLATFORM_NAME -DXTVSER_CONFIG_CPU_NAME -DXTVSER_CONFIG_CPU_BIG_ENDIAN -DXTVSER_CONFIG_CPU_LITTLE_ENDIAN -DXTVSER_CONFIG_XTV_ROADMAP_3 -DSERIES_LINK

ifeq ($(TARGET),default)
# C Unit objects
PKN_SEARCH_OBJECTS = dp_globalsearch.o
PKN_SEARCH_OBJECTS += dp_searchresults.o

PKN_SEARCH_LINK_OBJECTS += $(PCC_FOLDER)objects/dp_globalsearch.o
PKN_SEARCH_LINK_OBJECTS += $(PCC_FOLDER)objects/dp_searchresults.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(PKN_SEARCH_LINK_OBJECTS)

# Object building rule
dp_globalsearch.o : $(PKN_SEARCH_SRC_FOLDER)dp_globalsearch.c
	$(C_COMPILER) $(PKN_SEARCH_FLAGS) $(INC_PATH) -c $(PKN_SEARCH_SRC_FOLDER)dp_globalsearch.c -o $(PCC_FOLDER)objects/dp_globalsearch.o
dp_searchresults.o : $(PKN_SEARCH_SRC_FOLDER)dp_searchresults.c
	$(C_COMPILER) $(PKN_SEARCH_FLAGS) $(INC_PATH) -c $(PKN_SEARCH_SRC_FOLDER)dp_searchresults.c -o $(PCC_FOLDER)objects/dp_searchresults.o

endif
# Final command to build
build-pkn-search: $(PKN_SEARCH_OBJECTS)

#############################################################################################
#                          PACKER NATIVE Search Source Compilation [END]                           #
#############################################################################################
#############################################################################################
#                      PACKER NATIVE Service Source Compilation [START]                     #
#############################################################################################

# Main Source Folder
PNS_SRC_FOLDER = $(DB_FOLDER)../packer/native/service/src/

# Add / override flags
PNS_FLAGS = $(CC_FLAGS)
PNS_FLAGS += -DCDI

ifeq ($(TARGET),default)
# C Unit objects
PNS_OBJECTS = dbutil.o
PNS_OBJECTS += dbsadapter.o
PNS_OBJECTS += dp_servicequery.o
PNS_OBJECTS += dp_dvbsim.o
PNS_OBJECTS += dp_blocked.o
PNS_OBJECTS += dp_favourites.o
PNS_OBJECTS += dp_onsim.o

PNS_LINK_OBJECTS += $(PCC_FOLDER)objects/dbutil.o
PNS_LINK_OBJECTS += $(PCC_FOLDER)objects/dbsadapter.o
PNS_LINK_OBJECTS += $(PCC_FOLDER)objects/dp_servicequery.o
PNS_LINK_OBJECTS += $(PCC_FOLDER)objects/dp_dvbsim.o
PNS_LINK_OBJECTS += $(PCC_FOLDER)objects/dp_blocked.o
PNS_LINK_OBJECTS += $(PCC_FOLDER)objects/dp_favourites.o
PNS_LINK_OBJECTS += $(PCC_FOLDER)objects/dp_onsim.o

# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(PNS_LINK_OBJECTS)

# Object building rule
dbutil.o : $(PNS_SRC_FOLDER)dbutil.c
	$(C_COMPILER) $(PNS_FLAGS) $(INC_PATH) -c $(PNS_SRC_FOLDER)dbutil.c -o $(PCC_FOLDER)objects/dbutil.o
dbsadapter.o : $(PNS_SRC_FOLDER)dbsadapter.c
	$(C_COMPILER) $(PNS_FLAGS) $(INC_PATH) -c $(PNS_SRC_FOLDER)dbsadapter.c -o $(PCC_FOLDER)objects/dbsadapter.o
dp_servicequery.o : $(PNS_SRC_FOLDER)dp_servicequery.c
	$(C_COMPILER) $(PNS_FLAGS) $(INC_PATH) -c $(PNS_SRC_FOLDER)dp_servicequery.c -o $(PCC_FOLDER)objects/dp_servicequery.o
dp_dvbsim.o : $(PNS_SRC_FOLDER)dp_dvbsim.c
	$(C_COMPILER) $(PNS_FLAGS) $(INC_PATH) -c $(PNS_SRC_FOLDER)dp_dvbsim.c -o $(PCC_FOLDER)objects/dp_dvbsim.o
dp_blocked.o : $(PNS_SRC_FOLDER)dp_blocked.c
	$(C_COMPILER) $(PNS_FLAGS) $(INC_PATH) -c $(PNS_SRC_FOLDER)dp_blocked.c -o $(PCC_FOLDER)objects/dp_blocked.o
dp_favourites.o : $(PNS_SRC_FOLDER)dp_favourites.c
	$(C_COMPILER) $(PNS_FLAGS) $(INC_PATH) -c $(PNS_SRC_FOLDER)dp_favourites.c -o $(PCC_FOLDER)objects/dp_favourites.o
dp_onsim.o : $(PNS_SRC_FOLDER)dp_onsim.c
	$(C_COMPILER) $(PNS_FLAGS) $(INC_PATH) -c $(PNS_SRC_FOLDER)dp_onsim.c -o $(PCC_FOLDER)objects/dp_onsim.o

endif
# Final command to build
build-pns: $(PNS_OBJECTS)

#############################################################################################
#                      PACKER NATIVE Service Source Compilation [END]                       #
#############################################################################################

#############################################################################################
#                      PACKER NATIVE BOOKMARK Source Compilation [START]                     #
#############################################################################################
PNB_SRC_FOLDER = $(DB_FOLDER)../packer/native/bookmark/src/
# Add / override flags
PNB_FLAGS = $(CC_FLAGS)
PNB_FLAGS += -DENABLE_RCE_SUPPORT -DPNB_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=11
ifeq ($(TARGET),DB_BOOKMARK)
# C Unit objects
PNB_OBJECTS = bookmark_pkn.o
PNB_LINK_OBJECTS += $(PCC_FOLDER)objects/bookmark_pkn.o
# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(PNB_LINK_OBJECTS)
# Object building rule
bookmark_pkn.o : $(PNB_SRC_FOLDER)bookmark_pkn.c
	$(C_COMPILER) $(PNB_FLAGS) $(INC_PATH) -c $(PNB_SRC_FOLDER)bookmark_pkn.c -o $(PCC_FOLDER)objects/bookmark_pkn.o
endif	
# Final command to build
build-pnb: $(PNB_OBJECTS)
#############################################################################################
#                      PACKER NATIVE BOOKMARK Source Compilation [END]                     #
#############################################################################################
#############################################################################################
#                          PACKER JSON Source Compilation [START]                           #
#############################################################################################

# Main Source Folder
PKR_JSON_SRC_FOLDER = $(DB_FOLDER)../packer/json/src/

# Add / override flags
PKR_JSON_FLAGS = $(CC_FLAGS)
PKR_JSON_FLAGS += -DCDI -DPKR_JSON_DEBUG_LEVEL=11 -DDIAG_DEBUG_LEVEL=0 -DDPA_PCCOMPILE_TEST -DENABLE_RCE_SUPPORT -DEVENT_DB_DB_FILE_SYSTEM_IDENTIFIER='"$(PCC_FOLDER)objects/"'

ifeq ($(TARGET),PACKER_JSON)
# C Unit objects
PKR_JSON_OBJECTS = dpa_json.o
PKR_JSON_OBJECTS += dpa_json_cmdc_common.o
PKR_JSON_OBJECTS += dpa_json_cmdc_service.o
PKR_JSON_OBJECTS += dpa_json_db.o
PKR_JSON_OBJECTS += dpa_json_util.o
PKR_JSON_OBJECTS += dpa_json_cmdc_req.o
PKR_JSON_OBJECTS += dpa_json_cmdc_resp.o
PKR_JSON_OBJECTS += dpa_json_pps_req.o
PKR_JSON_OBJECTS += dpa_json_pps_resp.o
PKR_JSON_OBJECTS += dpa_json_upm_req.o
PKR_JSON_OBJECTS += dpa_json_upm_resp.o
PKR_JSON_OBJECTS += vws_json.o
PKR_JSON_OBJECTS += dpa_json_cmdc_content.o
PKR_JSON_OBJECTS += dpa_json_cmdc_recommend_req.o

PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_cmdc_common.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_cmdc_service.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_db.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_util.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_cmdc_req.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_cmdc_resp.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_pps_req.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_pps_resp.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_upm_req.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_upm_resp.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/vws_json.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_cmdc_content.o
PKR_JSON_LINK_OBJECTS += $(PCC_FOLDER)objects/dpa_json_cmdc_recommend_req.o
# Add objects to object to be linked list
DB_OBJECTS_TO_LINK += $(PKR_JSON_LINK_OBJECTS)

# Object building rule
dpa_json.o : $(PKR_JSON_SRC_FOLDER)dpa_json.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json.c -o $(PCC_FOLDER)objects/dpa_json.o
dpa_json_cmdc_common.o : $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_common.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_common.c -o $(PCC_FOLDER)objects/dpa_json_cmdc_common.o
dpa_json_cmdc_service.o : $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_service.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_service.c -o $(PCC_FOLDER)objects/dpa_json_cmdc_service.o
dpa_json_db.o : $(PKR_JSON_SRC_FOLDER)dpa_json_db.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_db.c -o $(PCC_FOLDER)objects/dpa_json_db.o
dpa_json_util.o : $(PKR_JSON_SRC_FOLDER)dpa_json_util.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_util.c -o $(PCC_FOLDER)objects/dpa_json_util.o
dpa_json_cmdc_req.o : $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_req.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_req.c -o $(PCC_FOLDER)objects/dpa_json_cmdc_req.o
dpa_json_cmdc_resp.o : $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_resp.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_resp.c -o $(PCC_FOLDER)objects/dpa_json_cmdc_resp.o
dpa_json_pps_req.o : $(PKR_JSON_SRC_FOLDER)dpa_json_pps_req.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_pps_req.c -o $(PCC_FOLDER)objects/dpa_json_pps_req.o
dpa_json_pps_resp.o : $(PKR_JSON_SRC_FOLDER)dpa_json_pps_resp.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_pps_resp.c -o $(PCC_FOLDER)objects/dpa_json_pps_resp.o
dpa_json_upm_req.o : $(PKR_JSON_SRC_FOLDER)dpa_json_upm_req.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_upm_req.c -o $(PCC_FOLDER)objects/dpa_json_upm_req.o
dpa_json_upm_resp.o : $(PKR_JSON_SRC_FOLDER)dpa_json_upm_resp.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_upm_resp.c -o $(PCC_FOLDER)objects/dpa_json_upm_resp.o
vws_json.o : $(PCC_FOLDER)vws/vws_json.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PCC_FOLDER)vws/vws_json.c -o $(PCC_FOLDER)objects/vws_json.o
dpa_json_cmdc_content.o : $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_content.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_content.c -o $(PCC_FOLDER)objects/dpa_json_cmdc_content.o
dpa_json_cmdc_recommend_req.o : $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_recommend_req.c
	$(C_COMPILER) $(PKR_JSON_FLAGS) $(INC_PATH) -c $(PKR_JSON_SRC_FOLDER)dpa_json_cmdc_recommend_req.c -o $(PCC_FOLDER)objects/dpa_json_cmdc_recommend_req.o

endif
# Final command to build
build-pkr-json: $(PKR_JSON_OBJECTS)

#############################################################################################
#                             PACKER JSONSource Compilation [END]                           #
#############################################################################################


####################
# Main EXE command #
####################
all:
	echo TARGET = $(TARGET)
	rm -rf $(DBOD_LINK_OBJECTS)
	make build-dbod
	rm -rf $(PKN_SEARCH_LINK_OBJECTS)
	make build-pkn-search
	rm -rfv $(TEST_LINK_OBJECTS)
	make build-test
	rm -rfv $(MOCK_LINK_OBJECTS)
	make build-mock
	rm -rfv $(DB_LINK_OBJECTS)
	make build-db
	rm -rfv $(DBS_LINK_OBJECTS)
	make build-dbs
	rm -rfv $(DBE_LINK_OBJECTS)
	make build-dbe
	rm -rfv $(CAL_LINK_OBJECTS)
	make build-cal
	rm -rfv $(DBB_LINK_OBJECTS)
	make build-bookmark
	rm -rfv $(PKR_LINK_OBJECTS)
	make build-pkr
	rm -rfv $(PKN_LINK_OBJECTS)
	make build-pkn
	rm -rfv $(PKR_JSON_LINK_OBJECTS)
	make build-pkr-json
	rm -rfv $(CMCF_LINK_OBJECTS)
	make build-cmcf
	rm -rfv $(PNS_LINK_OBJECTS)
	make build-pns
	rm -rfv $(PNB_LINK_OBJECTS)
	make build-pnb
	rm -rfv $(CUINT_LINK_OBJECTS)
	make build-cunit
	rm -rfv $(SQLITE_LINK_OBJECTS)
	make build-sqlite
	make link
ifeq ($(TARGET),default)
	rm -fv $(PCC_FOLDER)objects/*.db
endif
	make run


link:
	$(C_COMPILER) $(DB_OBJECTS_TO_LINK) -o  $(PCC_FOLDER)objects/db.lnx -lpthread -lm
run:
	#$(PCC_FOLDER)objects/db.lnx
	$(PCC_FOLDER)objects/db.lnx > $(PCC_FOLDER)log.txt

clean:
	rm -frv objects/*.*
	rm -fr $(PCC_FOLDER)log.txt
	rm -fr $(PCC_FOLDER)pvr.db

