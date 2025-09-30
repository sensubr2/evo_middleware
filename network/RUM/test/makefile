CC := gcc
ifeq ($(arg1),stb)
	CC := mipsel-linux-uclibc-gcc
endif
CMCF_OBJECTS =
CMCF_OBJECTS_TO_LINK =

CMCF_OBJECTS = cmcf_diag.o cmcf_memman.o cmcf_systemalarm.o cmcf_systemconfig.o cmcf_systemconfig_private.o cmcf_systemconfig_version.o cmcf_systemitc_stub.o cmcf_systemtime_stub.o cmcf_systemutil_ctx.o cmcf_systemutil_mutex_stub.o cmcf_systemutil_thread_stub.o
CMCF_OBJECTS_TO_LINK = ./objects/cmcf_diag.o ./objects/cmcf_memman.o  ./objects/cmcf_systemalarm.o ./objects/cmcf_systemconfig.o ./objects/cmcf_systemconfig_private.o ./objects/cmcf_systemconfig_version.o ./objects/cmcf_systemitc_stub.o ./objects/cmcf_systemtime_stub.o ./objects/cmcf_systemutil_ctx.o ./objects/cmcf_systemutil_mutex_stub.o ./objects/cmcf_systemutil_thread_stub.o
ifeq (hdi,$(DRIVERS_API))
CMCF_OBJECTS += cmcf_sem.o cmcf_unistd.o
CMCF_OBJECTS_TO_LINK += ./objects/cmcf_sem.o ./objects/cmcf_unistd.o
endif

#ifeq (used, $(ENABLE_CMCF_TEST))
#CMCF_OBJECTS += systemalarm_test_main.o systemalarm_tests.o systemconfig_test.o systemitc_test.o systemtime_test_main.o systemtime_tests.o
#endif
#mock_file.o

CMCF_CC = $(CC) -O0 -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith
CMCF_CFLAGS = -Wall -DENABLE_XTV6_SUPPORT -DDIAG_DEBUG_LEVEL=0 -DCMCF_CONFIG_DESTINATION_PATH="\"./../$(RUM_FOLDER)/test/inc/config/\"" -DCMCF_ITC_MIN_MSG_DATA_SIZE=128
#CMCF_CFLAGS = -DDIAG_DEBUG_LEVEL=3 -DCMCF_CONFIG_DESTINATION_PATH="\"./../../$(RUM_FOLDER)/test/inc/config/\"" -DCMCF_ITC_MIN_MSG_DATA_SIZE=128
CMCF_INCPATH = -I/vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/systemutil/libcomponents/ixml/inc -I./ -I/vobs/MHC_BUILD/MHC_BuildTree/components/hdi4/INC/  -I/vobs/MHC_BUILD/MHC_BuildTree/components/api_4_0/inc/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/ucos_wrap/inc/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/xtv/include -I/vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/inc -I/vobs/MHC_BUILD/MHC_BuildTree/components/UPNP/inc

CUNIT_CC = $(CC) -O0 -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -I./cunit/inc

ifeq (hdi, $(DRIVERS_API))
CMCF_CFLAGS += -DHDI
ifeq (used, $(FEATURE_POSIX_ON_HDI_SUPPORT))
CMCF_CFLAGS += -DSUPPORT_POSIX
endif
else
CMCF_CFLAGS += -DCDI
endif

RUM_FOLDER = ../RUM

RUM_OBJECTS =
RUM_OBJECTS_TO_LINK =

RUM_OBJECTS = rum_version.o rum_init.o rum_task.o rum_service.o rum_service_helper.o rum_config.o rum_fifo.o rum_ssm.o rum_ip.o rum_protocol.o rum_vnc.o
RUM_OBJECTS_TO_LINK = ./objects/rum_version.o ./objects/rum_init.o ./objects/rum_task.o ./objects/rum_service.o ./objects/rum_service_helper.o ./objects/rum_config.o ./objects/rum_fifo.o ./objects/rum_ssm.o ./objects/rum_ip.o ./objects/rum_protocol.o ./objects/rum_vnc.o

RUM_OBJECTS += cmcf_systemutil_xml_stub.o  ssm_upnp_stub.o node.o nodeList.o namedNodeMap.o ixmlparser.o ixmlmembuf.o ixml.o element.o document.o attr.o rum_mock_cmcf.o ip_stub.o vnc_stub.o
RUM_OBJECTS_TO_LINK += ./objects/cmcf_systemutil_xml_stub.o  ./objects/ssm_upnp_stub.o ./objects/node.o ./objects/nodeList.o ./objects/namedNodeMap.o ./objects/ixmlparser.o ./objects/ixmlmembuf.o ./objects/ixml.o ./objects/element.o ./objects/document.o ./objects/attr.o ./objects/rum_mock_cmcf.o ./objects/ip_stub.o ./objects/vnc_stub.o
RUM_OBJECTS += Basic.o CUError.o MyMem.o TestDB.o Util.o Automated.o TestRun.o
RUM_OBJECTS_TO_LINK += ./objects/Basic.o ./objects/CUError.o ./objects/MyMem.o ./objects/TestDB.o ./objects/Util.o ./objects/Automated.o ./objects/TestRun.o


RUM_TEST_OBJECTS += rum_test_main.o
RUM_TEST_OBJECTS_TO_LINK += ./objects/rum_test_main.o

RUM_CC = $(CC) -O0 -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith
RUM_CFLAGS = -DDIAG_DEBUG_LEVEL=0 -DTEST_RUM_SERVICE -DENABLE_CORE_DBG -DENABLE_XTV6_SUPPORT -DLINT_ERRORS_ONLY= -DLINT_RESTORE=
#RUM_CFLAGS = -DDIAG_DEBUG_LEVEL=10
RUM_INCPATH = $(CMCF_INCPATH) -I./../$(RUM_FOLDER)/inc/ -I./../$(RUM_FOLDER)/src/ -I./../$(RUM_FOLDER)/src/inc  -I./../$(RUM_FOLDER)/port -I./cunit/code -I./cunit/inc -I./../$(RUM_FOLDER)/mock/ -I./../$(RUM_FOLDER)/mock/inc -I./../$(RUM_FOLDER)/mock/inc/config -I./../../network_wrap/src -I /vobs/MHC_BUILD/MHC_BuildTree/components/FOS_INC/ -I /vobs/MHC_BUILD/MHC_BuildTree/components/network_wrap/inc -I /vobs/MHC_BUILD/MHC_BuildTree/components/SSM_UPNP/inc -I /vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include

RUM_OBJECTS += $(RUM_TEST_OBJECTS)
RUM_OBJECTS_TO_LINK += $(RUM_TEST_OBJECTS_TO_LINK)

RUM_OBJECTS += $(CMCF_OBJECTS)
RUM_OBJECTS_TO_LINK += $(CMCF_OBJECTS_TO_LINK)

rum.exe : $(RUM_OBJECTS)
	echo $(RUM_OBJECTS)
	$(RUM_CC) $(RUM_OBJECTS_TO_LINK) -lpthread -o rum.exe

rum_version.o : ./../$(RUM_FOLDER)/rum_version.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/rum_version.c -o ./objects/rum_version.o

rum_init.o : ./../$(RUM_FOLDER)/src/rum_init.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_init.c -o ./objects/rum_init.o

rum_task.o : ./../$(RUM_FOLDER)/src/rum_task.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_task.c -o ./objects/rum_task.o
	
rum_service.o : ./../$(RUM_FOLDER)/src/rum_service.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_service.c -o ./objects/rum_service.o	

rum_service_helper.o : ./../$(RUM_FOLDER)/src/rum_service_helper.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_service_helper.c -o ./objects/rum_service_helper.o

rum_config.o : ./../$(RUM_FOLDER)/src/rum_config.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_config.c -o ./objects/rum_config.o

rum_fifo.o : ./../$(RUM_FOLDER)/src/rum_fifo.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_fifo.c -o ./objects/rum_fifo.o

rum_ssm.o : ./../$(RUM_FOLDER)/src/rum_ssm.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_ssm.c -o ./objects/rum_ssm.o

rum_ip.o : ./../$(RUM_FOLDER)/src/rum_ip.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_ip.c -o ./objects/rum_ip.o

rum_protocol.o : ./../$(RUM_FOLDER)/src/rum_protocol.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_protocol.c -o ./objects/rum_protocol.o	

rum_vnc.o : ./../$(RUM_FOLDER)/src/rum_vnc.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/src/rum_vnc.c -o ./objects/rum_vnc.o
	
####################
#CMC F Objects rules
####################

cmcf_diag.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/diag/src/cmcf_diag.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/diag/src/cmcf_diag.c -o ./objects/cmcf_diag.o

cmcf_memman.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/memman/src/cmcf_memman.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/memman/src/cmcf_memman.c -o ./objects/cmcf_memman.o

cmcf_sem.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/hdi/semaphore/src/cmcf_sem.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/hdi/semaphore/src/cmcf_sem.c -o ./objects/cmcf_sem.o

cmcf_systemalarm.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemalarm/src/cmcf_systemalarm.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH)  -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/casm/inc/ -I/vobs/MHC_BUILD/MHC_BuildTree/components/xtv/xtvser/inc -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemalarm/src/cmcf_systemalarm.c -o ./objects/cmcf_systemalarm.o

cmcf_systemconfig.o :  /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig.c -o ./objects/cmcf_systemconfig.o

cmcf_systemconfig_private.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_private.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_private.c -o ./objects/cmcf_systemconfig_private.o

cmcf_systemconfig_version.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_version.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemconfig/src/cmcf_systemconfig_version.c -o ./objects/cmcf_systemconfig_version.o

cmcf_systemitc_stub.o : ./../$(RUM_FOLDER)/mock/src/cmcf_systemitc_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c ./../$(RUM_FOLDER)/mock/src/cmcf_systemitc_stub.c -o ./objects/cmcf_systemitc_stub.o

cmcf_systemtime_stub.o :  ./../$(RUM_FOLDER)/mock/src/cmcf_systemtime_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -I/vobs/MHC_BUILD/MHC_BuildTree/components/core_4_0/include/ -c  ./../$(RUM_FOLDER)/mock/src/cmcf_systemtime_stub.c -o ./objects/cmcf_systemtime_stub.o

cmcf_systemutil_ctx.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/src/cmcf_systemutil_ctx.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/src/cmcf_systemutil_ctx.c -o ./objects/cmcf_systemutil_ctx.o

cmcf_systemutil_mutex_stub.o :  ./../$(RUM_FOLDER)/mock/src/cmcf_systemutil_mutex_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c  ./../$(RUM_FOLDER)/mock/src/cmcf_systemutil_mutex_stub.c -o ./objects/cmcf_systemutil_mutex_stub.o

cmcf_systemutil_thread_stub.o :  ./../$(RUM_FOLDER)/mock/src/cmcf_systemutil_thread_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c  ./../$(RUM_FOLDER)/mock/src/cmcf_systemutil_thread_stub.c -o ./objects/cmcf_systemutil_thread_stub.o

cmcf_systemutil_xml_stub.o : ./../$(RUM_FOLDER)/mock/src/cmcf_systemutil_xml_stub.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c ./../$(RUM_FOLDER)/mock/src/cmcf_systemutil_xml_stub.c -o ./objects/cmcf_systemutil_xml_stub.o
	
cmcf_unistd.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/unistd/src/cmcf_unistd.c
	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/unistd/src/cmcf_unistd.c -o ./objects/cmcf_unistd.o

#systemutil_err_private.o : ././cmcf_evolution/src/systemutil/src/systemutil_err_private.c
#	$(CMCF_CC) $(CMCF_CFLAGS) $(CMCF_INCPATH) -c ././cmcf_evolution/src/systemutil/src/systemutil_err_private.c -o ./objects/systemutil_err_private.o

##########################
#CUNIT
##########################
Basic.o : ./../$(RUM_FOLDER)/test/cunit/code/Basic.c
	$(CUNIT_CC) $(RUM_CFLAGS) $(RUM_INCPATH)  -c ./../$(RUM_FOLDER)/test/cunit/code/Basic.c -o ./objects/Basic.o

CUError.o : ./../$(RUM_FOLDER)/test/cunit/code/CUError.c
	$(CUNIT_CC) $(RUM_CFLAGS) $(RUM_INCPATH)  -c ./../$(RUM_FOLDER)/test/cunit/code/CUError.c -o ./objects/CUError.o

MyMem.o : ./../$(RUM_FOLDER)/test/cunit/code/MyMem.c
	$(CUNIT_CC) $(RUM_CFLAGS) $(RUM_INCPATH)  -c ./../$(RUM_FOLDER)/test/cunit/code/MyMem.c -o ./objects/MyMem.o

TestDB.o : ./../$(RUM_FOLDER)/test/cunit/code/TestDB.c
	$(CUNIT_CC) $(RUM_CFLAGS) $(RUM_INCPATH)  -c ./../$(RUM_FOLDER)/test/cunit/code/TestDB.c -o ./objects/TestDB.o

Util.o : ./../$(RUM_FOLDER)/test/cunit/code/Util.c
	$(CUNIT_CC) $(RUM_CFLAGS) $(RUM_INCPATH)  -c ./../$(RUM_FOLDER)/test/cunit/code/Util.c -o ./objects/Util.o

Automated.o : ./../$(RUM_FOLDER)/test/cunit/code/Automated.c
	$(CUNIT_CC) $(RUM_CFLAGS) $(RUM_INCPATH)  -c ./../$(RUM_FOLDER)/test/cunit/code/Automated.c -o ./objects/Automated.o

TestRun.o : ./../$(RUM_FOLDER)/test/cunit/code/TestRun.c
	$(CUNIT_CC) $(RUM_CFLAGS) $(RUM_INCPATH)  -c ./../$(RUM_FOLDER)/test/cunit/code/TestRun.c -o ./objects/TestRun.o
	
##########################
#MOCK
##########################
vnc_stub.o : ./../$(RUM_FOLDER)/mock/src/vnc_stub.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/mock/src/vnc_stub.c -o ./objects/vnc_stub.o

ssm_upnp_stub.o : ./../$(RUM_FOLDER)/mock/src/ssm_upnp_stub.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/mock/src/ssm_upnp_stub.c -o ./objects/ssm_upnp_stub.o	

node.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/node.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/node.c -o ./objects/node.o

nodeList.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/nodeList.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/nodeList.c -o ./objects/nodeList.o

namedNodeMap.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/namedNodeMap.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/namedNodeMap.c -o ./objects/namedNodeMap.o

ixmlparser.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlparser.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlparser.c -o ./objects/ixmlparser.o

ixmlmembuf.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlmembuf.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixmlmembuf.c -o ./objects/ixmlmembuf.o	

ixml.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixml.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/ixml.c -o ./objects/ixml.o

element.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/element.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/element.c -o ./objects/element.o

document.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/document.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/document.c -o ./objects/document.o

attr.o : /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/attr.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c /vobs/MHC_BUILD/MHC_BuildTree/components/cmcf_evolution/src/common/systemutil/libcomponents/ixml/src/attr.c -o ./objects/attr.o	

ip_stub.o : ./../$(RUM_FOLDER)/mock/src/ip_stub.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/mock/src/ip_stub.c -o ./objects/ip_stub.o	
	
rum_mock_cmcf.o : ./../$(RUM_FOLDER)/mock/src/rum_mock_cmcf.c
	$(RUM_CC) $(RUM_CFLAGS) $(RUM_INCPATH) -c ./../$(RUM_FOLDER)/mock/src/rum_mock_cmcf.c -o ./objects/rum_mock_cmcf.o	

rum_test_main.o: ./src/rum_test_main.c
	$(RUM_CC)  $(RUM_CFLAGS) $(RUM_INCPATH) -I./inc/ -c ./src/rum_test_main.c -o ./objects/rum_test_main.o

rum_cunit.o: ./../$(RUM_FOLDER)/test/src/rum_cunit.c
	$(RUM_CC) -I./../../$(RUM_FOLDER)/test/cunit/inc/ -I./../$(RUM_FOLDER)/test/inc/ -c  ./../../$(RUM_FOLDER)/test/src/rum_cunit.c -o ./objects/rum_cunit.o
