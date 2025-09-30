# C files of the UPNP component
COMPONENT_C_FILES :=\
        FreeList.c \
        LinkedList.c \
        ThreadPool.c \
        TimerThread.c \
        client_table.c \
        gena_callback2.c \
        gena_ctrlpt.c \
        gena_device.c \
        httpparser.c \
        httpreadwrite.c \
        membuffer.c \
        miniserver.c \
        parsetools.c \
        service_table.c \
        soap_common.c \
        soap_ctrlpt.c \
        soap_device.c \
        sock.c \
        ssdp_ctrlpt.c \
        ssdp_device.c \
        ssdp_server.c \
        statcodes.c \
        strintmap.c \
        sysdep.c \
        upnp_timeout.c \
        upnpdebug.c \
        upnptools.c \
        uri.c \
        urlconfig.c \
        util.c \
        uuid.c \
        webserver.c \
		UpnpString.c \
		upnpapi.c \
		NDS_TimerThread.c 

# exclude all the c files of this component for the MISRA check (open source files)
COMPONENT_LINT_C_FILES :=\
		NDS_TimerThread.c 

#include all the C files for the GCOV check (developped by NDS)
COMPONENT_GCOV_C_FILES := $(COMPONENT_C_FILES) 


		
