This directory contains platform specific header files which are needed for building
dai-sdk-mpl-evolution on native PC targets.

* We need 'ioctl_magic.h' in order to access CDI headers. This is copied from
TataSky NOVA platform.

      build/toolchain/BLD_TSKY_TECHNICOLOR_STM_ST40_LNUX_02/platform_cfg/linux/inc/ioctl_magic.h

* We also need 'stropts.h' since 'shim_fe_inc.h' includes it and 'shim_dmx_interface.h'
internally includes 'shim_fe_inc.h'.
