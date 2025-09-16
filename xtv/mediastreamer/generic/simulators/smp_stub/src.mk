
# common source files
SRCS:=  pmt.c \
	catalog_common.c \
	cdlca.c \
	llist.c

$(warning USE_CDL=$(USE_CDL))

# if using real CDL, port mscdl to cdl
ifeq ($(USE_CDL), true)
SRCS +=	mscdl_to_cdl.c \
	device_resolver_to_cdl.c \
	cdi_proxy_to_cdl.c \
	static_grid.c \
	xcon_to_cdl.c


CPPINCLUDES+=../cdl/inc

else # not using real CDL

ifeq ($(USE_CDL), false)
SRCS +=	device_resolver_stub.c \
	cdi_proxy_stub.c \
	xcon.c

# CDI version specific source files
ifeq ($(CDI_VERSION), b4_issue4_4)   # old cdi version
$(warning "Compiling for old CDI version (before issue4 ammendment 4)")
SRCS+=	api_audiodecoder.c \
	api_audiomixer.c \
	api_audiooutput.c \
	api_denc.c \
	channel_info.c \
	hdmi.c \
	smp_spinto.c \
	static_grid.c
else # not b4_issue4_4

ifeq ($(CDI_VERSION), issue4_4) # new cdi version (e.g. in fusion2, and metro 7401 boxes )
SRCS+=	zapper.c \
	mpeg_dvb.c

ifeq ($(USE_DYNAMIC_GRID), true)
SRCS += dynamic_grid.c
else
ifeq ($(USE_DYNAMIC_GRID), false)
SRCS += static_grid.c
else # bad USE_DYNAMIC_GRID definition
$(warning USE_DYNAMIC_GRID="$(USE_DYNAMIC_GRID)" is wrong)
$(warning define USE_DYNAMIC_GRID=true or USE_DYNAMIC_GRID=false)
$(error )
endif # USE_DYNAMIC_GRID == false)
endif # USE_DYNAMIC_GRID == true)

else # bad CDI_VERSION definition
$(warning "CDI_VERSION=$(CDI_VERSION) is not a valid value")
$(warning "To compile for old CDI version (before issue4 amendment 4) set CDI_VERSION=b4_issue4_4")
$(warning "To compile with new versions set CDI_VERSION=issue4_4 or higher")
$(error )
endif # ifeq ($(CDI_VERSION), b4_issue4_4)
endif # ifeq ($(CDI_VERSION), issue4_4)


else  # USE_CDL not defined properly
$(warning "USE_CDL=$(USE_CDL) is not a valid value")
$(warning "To compile with real CDL set USE_CDL=true")
$(warning "To compile without real CDL USE_CDL=false")
$(error )
endif # USE_CDL == false
endif # USE_CDL == true


ifeq ($(USE_DYNAMIC_CATALOG), true)
SRCS += dynamic_catalog.c
else
ifeq ($(USE_DYNAMIC_CATALOG), false)
SRCS += static_catalog.c
else
$(warning USE_DYNAMIC_CATALOG="$(USE_DYNAMIC_CATALOG)" is wrong)
$(warning define USE_DYNAMIC_CATALOG=true or USE_DYNAMIC_CATALOG=false)
$(error )
endif # USE_DYNAMIC_CATALOG == false)
endif # USE_DYNAMIC_CATALOG == true)

#
# for printing ioctl debug printouts
# set MS_IOCTL_DEBUG=true on the make command line,
# else NO ioctl debug printouts will be displayed
#
ifdef MS_IOCTL_DEBUG
ifeq ($(MS_IOCTL_DEBUG), true)
CPPDEFINES +=  MS_IOCTL_DEBUG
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


CPPINCLUDES+= ./inc
