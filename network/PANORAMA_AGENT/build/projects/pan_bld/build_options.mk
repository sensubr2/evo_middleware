# Set components build types

# Place here specific definitions for the entire project

# DO NOT REMOVE THE FOLLOWING INLCUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)
COMPONENT_CC_OPTIONS_ADD += -Dclosedir=__fos_closedir
COMPONENT_CC_OPTIONS_ADD += -Dfcntl=__fos_fcntl
COMPONENT_CC_OPTIONS_ADD += -Dopen=__fos_open
COMPONENT_CC_OPTIONS_ADD += -Dpoll=__fos_poll
COMPONENT_CC_OPTIONS_ADD += -Dsem_wait=__fos_sem_wait
COMPONENT_CC_OPTIONS_ADD += -Dsem_timedwait=__fos_sem_timedwait
COMPONENT_CC_OPTIONS_ADD += -Dioctl=__fos_ioctl
COMPONENT_CC_OPTIONS_ADD += -Dshm_open=__fos_shm_open
COMPONENT_CC_OPTIONS_ADD += -Dselect=__fos_select
COMPONENT_CC_OPTIONS_ADD += -Daccept=__fos_accept
COMPONENT_CC_OPTIONS_ADD += -Dconnect=__fos_connect
COMPONENT_CC_OPTIONS_ADD += -Drecv=__fos_recv
COMPONENT_CC_OPTIONS_ADD += -Drecvfrom=__fos_recvfrom
COMPONENT_CC_OPTIONS_ADD += -Drecvmsg=__fos_recvmsg
COMPONENT_CC_OPTIONS_ADD += -Dsend=__fos_send
COMPONENT_CC_OPTIONS_ADD += -Dsendmsg=__fos_sendmsg
COMPONENT_CC_OPTIONS_ADD += -Dsendto=__fos_sendto
COMPONENT_CC_OPTIONS_ADD += -Dchmod=__fos_chmod
COMPONENT_CC_OPTIONS_ADD += -Dstatvfs=__fos_statvfs
COMPONENT_CC_OPTIONS_ADD += -Dfstatvfs=__fos_fstatvfs
COMPONENT_CC_OPTIONS_ADD += -Dwait=__fos_wait
COMPONENT_CC_OPTIONS_ADD += -Dwaitpid=__fos_waitpid
COMPONENT_CC_OPTIONS_ADD += -Dnanosleep=__fos_nanosleep
COMPONENT_CC_OPTIONS_ADD += -Dchown=__fos_chown
COMPONENT_CC_OPTIONS_ADD += -Dclose=__fos_close
COMPONENT_CC_OPTIONS_ADD += -Dfsync=__fos_fsync
COMPONENT_CC_OPTIONS_ADD += -Dftruncate=__fos_ftruncate
COMPONENT_CC_OPTIONS_ADD += -Dread=__fos_read
COMPONENT_CC_OPTIONS_ADD += -Dwrite=__fos_write
COMPONENT_CC_OPTIONS_ADD += -Dmprotect=__valgrind_safe_mprotect

# NOTE: The release version not running on native linux see CQ#748847 - when
# this will be fixed this line should be moved
# (See systemutil_thread.c for this deined)
COMPONENT_CC_OPTIONS_ADD += -DNATIVE_LINUX_PLATFORM
endif

COMPONENT_CC_OPTIONS_ADD += -DPAN_CC_MW_$(PAN_MK_MW)
