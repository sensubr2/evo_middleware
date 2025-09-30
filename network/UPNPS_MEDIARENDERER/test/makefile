CC := gcc
ifeq ($(arg1),stb)
	CC := mipsel-linux-uclibc-gcc
endif
CMCF_OBJECTS =
CMCF_OBJECTS_TO_LINK =

CMCF_OBJECTS = cmcf_diag.o cmcf_memman.o cmcf_systemalarm.o cmcf_systemconfig.o cmcf_systemconfig_private.o cmcf_systemconfig_version.o cmcf_systemitc_stub.o cmcf_systemtime_stub.o cmcf_systemutil_ctx.o cmcf_systemutil_mutex_stub.o cmcf_systemutil_thread_stub.o cmcf_systemutil_xml_stub.o
CMCF_OBJECTS_TO_LINK = ./objects/cmcf_diag.o ./objects/cmcf_memman.o  ./objects/cmcf_systemalarm.o ./objects/cmcf_systemconfig.o ./objects/cmcf_systemconfig_private.o ./objects/cmcf_systemconfig_version.o ./objects/cmcf_systemitc_stub.o ./objects/cmcf_systemtime_stub.o ./objects/cmcf_systemutil_ctx.o ./objects/cmcf_systemutil_mutex_stub.o ./objects/cmcf_systemutil_thread_stub.o ./objects/cmcf_systemutil_xml_stub.o
ifeq (hdi,$(DRIVERS_API))
CMCF_OBJECTS += cmcf_sem.o cmcf_unistd.o
CMCF_OBJECTS_TO_LINK += ./objects/cmcf_sem.o ./objects/cmcf_unistd.o
endif

#ifeq (used, $(ENABLE_CMCF_TEST))
#CMCF_OBJECTS += systemalarm_test_main.o systemalarm_tests.o systemconfig_test.o systemitc_test.o systemtime_test_main.o systemtime_tests.o
#endif
#mock_file.o

UMR_FOLDER = /vobs/MH_MW_SERVICES/UPNPS_MEDIARENDERER/

CMCF_CC = $(CC) -O0 -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith
CMCF_CFLAGS = -Wall -DENABLE_XTV6_SUPPORT -DDIAG_DEBUG_LEVEL=0 -DCMCF_CONFIG_DESTINATION_PATH="\"./inc/config/\"" -DCMCF_ITC_MIN_MSG_DATA_SIZE=128
#CMCF_CFLAGS = -DDIAG_DEBUG_LEVEL=3 -DCMCF_CONFIG_DESTINATION_PATH="\"./inc/config/\"" -DCMCF_ITC_MIN_MSG_DATA_SIZE=128
CMCF_INCPATH = -I/vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/inc -I /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/inc -I./ -I/vobs/MHC_BUILD/MHC_BuildTree/components/hdi4/INC/  -I/vobs/MHC_BUILD/MHC_BuildTree/components/api_4_0/inc/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/ucos_wrap/inc/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/xtv/include -I/vobs/MHC_BUILD/MHC_BuildTree/components/SSM_UPNP/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/UPNP/inc

CUNIT_CC = $(CC) -O0 -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith
ifeq (hdi, $(DRIVERS_API))
CMCF_INCPATH += -I././cmcf/inc/hdi/
endif

ifeq ($(CMCF_SYSINC), used)
CMCF_INCPATH += -I././cmcf/inc/sysinc/
endif

ifeq (hdi, $(DRIVERS_API))
CMCF_CFLAGS += -DHDI
ifeq (used, $(FEATURE_POSIX_ON_HDI_SUPPORT))
CMCF_CFLAGS += -DSUPPORT_POSIX
endif
else
CMCF_CFLAGS += -DCDI
endif

UMR_OBJECTS =
UMR_OBJECTS_TO_LINK =

UMR_OBJECTS = umr.o umr_xml_util.o umr_rcs.o umr_rcs_ssm.o umr_rcs_actions.o umr_descutils.o
UMR_OBJECTS_TO_LINK = ./objects/umr.o ./objects/umr_xml_util.o ./objects/umr_rcs.o ./objects/umr_rcs_ssm.o ./objects/umr_rcs_actions.o ./objects/umr_descutils.o

UMR_OBJECTS += ssm_upnp_stub.o node.o nodeList.o namedNodeMap.o ixmlparser.o ixmlmembuf.o ixml.o element.o document.o attr.o umr_mock_cmcf.o umr_mock.o 
UMR_OBJECTS_TO_LINK += ./objects/ssm_upnp_stub.o ./objects/node.o ./objects/nodeList.o ./objects/namedNodeMap.o ./objects/ixmlparser.o ./objects/ixmlmembuf.o ./objects/ixml.o ./objects/element.o ./objects/document.o ./objects/attr.o ./objects/umr_mock_cmcf.o ./objects/umr_mock.o
UMR_OBJECTS += Basic.o CUError.o MyMem.o TestDB.o Util.o Automated.o TestRun.o
UMR_OBJECTS_TO_LINK += ./objects/Basic.o ./objects/CUError.o ./objects/MyMem.o ./objects/TestDB.o ./objects/Util.o ./objects/Automated.o ./objects/TestRun.o


UMR_TEST_OBJECTS += umr_rcs_test_main.o
UMR_TEST_OBJECTS_TO_LINK += ./objects/umr_rcs_test_main.o

UMR_CC = $(CC) -O0 -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith
UMR_CFLAGS = -DDIAG_DEBUG_LEVEL=0 -DTEST_UMR_RCS -DENABLE_CORE_DBG -DENABLE_UMR_DBG -DENABLE_XTV6_SUPPORT -DLINT_ERRORS_ONLY= -DLINT_RESTORE=

#UMR_CFLAGS = -DDIAG_DEBUG_LEVEL=10
UMR_INCPATH = $(CMCF_INCPATH) -I$(UMR_FOLDER)/inc/ -I$(UMR_FOLDER)/src/ -I$(UMR_FOLDER)/src/inc  -I$(UMR_FOLDER)/port -I$(UMR_FOLDER)/cunit/code -I$(UMR_FOLDER)/test/cunit/ -I$(UMR_FOLDER)/mock/ -I$(UMR_FOLDER)/mock/inc -I$(UMR_FOLDER)/mock/inc/config -I/vobs/MHC_BUILD/MHC_BuildTree/components/network_wrap/inc  -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/treck/code  -I/vobs/MHC_BUILD/MHC_BuildTree/components/api_4_0/inc/

UMR_OBJECTS += $(UMR_TEST_OBJECTS)
UMR_OBJECTS_TO_LINK += $(UMR_TEST_OBJECTS_TO_LINK)

UMR_OBJECTS += $(CMCF_OBJECTS)
UMR_OBJECTS_TO_LINK += $(CMCF_OBJECTS_TO_LINK)

umr.exe : $(UMR_OBJECTS)
	echo $(UMR_OBJECTS)
	$(UMR_CC) $(UMR_OBJECTS_TO_LINK) -lpthread -o umr.exe

umr.o : $(UMR_FOLDER)/src/umr.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c $(UMR_FOLDER)/src/umr.c -o ./objects/umr.o

umr_rcs.o : $(UMR_FOLDER)/src/umr_rcs.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c $(UMR_FOLDER)/src/umr_rcs.c -o ./objects/umr_rcs.o

umr_rcs_ssm.o : $(UMR_FOLDER)/src/umr_rcs_ssm.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c $(UMR_FOLDER)/src/umr_rcs_ssm.c -o ./objects/umr_rcs_ssm.o

umr_rcs_actions.o : $(UMR_FOLDER)/src/umr_rcs_actions.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/network_wrap/inc/ -c $(UMR_FOLDER)/src/umr_rcs_actions.c -o ./objects/umr_rcs_actions.o
	
umr_xml_util.o : $(UMR_FOLDER)/src/umr_xml_util.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c $(UMR_FOLDER)/src/umr_xml_util.c -o ./objects/umr_xml_util.o

umr_rcs.o : $(UMR_FOLDER)/src/umr_rcs.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c $(UMR_FOLDER)/src/umr_rcs.c -o ./objects/umr_rcs.o

umr_descutils.o : $(UMR_FOLDER)/src/umr_descutils.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c $(UMR_FOLDER)/src/umr_descutils.c -o ./objects/umr_descutils.o
####################
#CMC F Objects rules
####################

cmcf_diag.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/diag/src/cmcf_diag.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/diag/src/cmcf_diag.c -o ./objects/cmcf_diag.o

cmcf_memman.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/memman/src/cmcf_memman.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/memman/src/cmcf_memman.c -o ./objects/cmcf_memman.o

cmcf_sem.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/semaphore/src/cmcf_sem.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/semaphore/src/cmcf_sem.c -o ./objects/cmcf_sem.o

cmcf_systemalarm.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemalarm/src/cmcf_systemalarm.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH)  -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/casm/inc/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/xtv/xtvser/inc -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemalarm/src/cmcf_systemalarm.c -o ./objects/cmcf_systemalarm.o

cmcf_systemconfig.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig.c -o ./objects/cmcf_systemconfig.o

cmcf_systemconfig_private.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_private.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_private.c -o ./objects/cmcf_systemconfig_private.o

cmcf_systemconfig_version.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_version.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_version.c -o ./objects/cmcf_systemconfig_version.o

cmcf_systemitc_stub.o :   $(UMR_FOLDER)/mock/src/cmcf_systemitc_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c   $(UMR_FOLDER)/mock/src/cmcf_systemitc_stub.c -o ./objects/cmcf_systemitc_stub.o

cmcf_systemtime_stub.o :   $(UMR_FOLDER)/mock/src/cmcf_systemtime_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c   $(UMR_FOLDER)/mock/src/cmcf_systemtime_stub.c -o ./objects/cmcf_systemtime_stub.o

cmcf_systemutil_ctx.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/src/cmcf_systemutil_ctx.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/src/cmcf_systemutil_ctx.c -o ./objects/cmcf_systemutil_ctx.o

cmcf_systemutil_mutex_stub.o :    $(UMR_FOLDER)/mock/src/cmcf_systemutil_mutex_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c     $(UMR_FOLDER)/mock/src/cmcf_systemutil_mutex_stub.c -o ./objects/cmcf_systemutil_mutex_stub.o

cmcf_systemutil_thread_stub.o :   $(UMR_FOLDER)/mock/src/cmcf_systemutil_thread_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c    $(UMR_FOLDER)/mock/src/cmcf_systemutil_thread_stub.c -o ./objects/cmcf_systemutil_thread_stub.o

cmcf_systemutil_xml_stub.o :     $(UMR_FOLDER)/mock/src/cmcf_systemutil_xml_stub.c    
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c   $(UMR_FOLDER)/mock/src/cmcf_systemutil_xml_stub.c -o ./objects/cmcf_systemutil_xml_stub.o
	
cmcf_unistd.o :   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/unistd/src/cmcf_unistd.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c   /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/unistd/src/cmcf_unistd.c -o ./objects/cmcf_unistd.o


##########################
#CUNIT
##########################
Basic.o : $(UMR_FOLDER)/cunit/code/Basic.c
	$(CUNIT_CC) $(UMR_CFLAGS) $(UMR_INCPATH)  -c $(UMR_FOLDER)/cunit/code/Basic.c -o ./objects/Basic.o

CUError.o : $(UMR_FOLDER)/cunit/code/CUError.c
	$(CUNIT_CC) $(UMR_CFLAGS) $(UMR_INCPATH)  -c $(UMR_FOLDER)/cunit/code/CUError.c -o ./objects/CUError.o

MyMem.o : $(UMR_FOLDER)/cunit/code/MyMem.c
	$(CUNIT_CC) $(UMR_CFLAGS) $(UMR_INCPATH)  -c $(UMR_FOLDER)/cunit/code/MyMem.c -o ./objects/MyMem.o

TestDB.o : $(UMR_FOLDER)/cunit/code/TestDB.c
	$(CUNIT_CC) $(UMR_CFLAGS) $(UMR_INCPATH)  -c $(UMR_FOLDER)/cunit/code/TestDB.c -o ./objects/TestDB.o

Util.o : $(UMR_FOLDER)/cunit/code/Util.c
	$(CUNIT_CC) $(UMR_CFLAGS) $(UMR_INCPATH)  -c $(UMR_FOLDER)/cunit/code/Util.c -o ./objects/Util.o

Automated.o : $(UMR_FOLDER)/cunit/code/Automated.c
	$(CUNIT_CC) $(UMR_CFLAGS) $(UMR_INCPATH)  -c $(UMR_FOLDER)/cunit/code/Automated.c -o ./objects/Automated.o

TestRun.o : $(UMR_FOLDER)/cunit/code/TestRun.c
	$(CUNIT_CC) $(UMR_CFLAGS) $(UMR_INCPATH)  -c $(UMR_FOLDER)/cunit/code/TestRun.c -o ./objects/TestRun.o
	
##########################
#MOCK
##########################
ssm_upnp_stub.o : $(UMR_FOLDER)/mock/src/ssm_upnp_stub.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c $(UMR_FOLDER)/mock/src/ssm_upnp_stub.c -o ./objects/ssm_upnp_stub.o	

node.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/node.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/node.c -o ./objects/node.o

nodeList.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/nodeList.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/nodeList.c -o ./objects/nodeList.o

namedNodeMap.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/namedNodeMap.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/namedNodeMap.c -o ./objects/namedNodeMap.o

ixmlparser.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlparser.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlparser.c -o ./objects/ixmlparser.o

ixmlmembuf.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlmembuf.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlmembuf.c -o ./objects/ixmlmembuf.o	

ixml.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixml.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixml.c -o ./objects/ixml.o

element.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/element.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/element.c -o ./objects/element.o

document.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/document.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/document.c -o ./objects/document.o

attr.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/attr.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/attr.c -o ./objects/attr.o	

umr_mock_cmcf.o : $(UMR_FOLDER)/mock/src/umr_mock_cmcf.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -I /vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c $(UMR_FOLDER)/mock/src/umr_mock_cmcf.c -o ./objects/umr_mock_cmcf.o	

umr_mock.o : $(UMR_FOLDER)/mock/src/umr_mock.c
	$(UMR_CC) $(UMR_CFLAGS) $(UMR_INCPATH) -c $(UMR_FOLDER)/mock/src/umr_mock.c -o ./objects/umr_mock.o
	
umr_rcs_test_main.o: $(UMR_FOLDER)/test/src/umr_rcs_test_main.c
	$(UMR_CC)  $(UMR_CFLAGS) $(UMR_INCPATH) -I /vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -I$(UMR_FOLDER)/test/inc/ -c $(UMR_FOLDER)/test/src/umr_rcs_test_main.c -o ./objects/umr_rcs_test_main.o
