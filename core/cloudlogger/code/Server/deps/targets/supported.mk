# x86_64
SUPPORTED_TARGETS += x86_64
# toolchain file is not required for x86_84 as we are not cross-compiling

# Astro V1
SUPPORTED_TARGETS += aophysb3
aophysb3_TOOLCHAIN_FILE := $(NDS_ROOT)/BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/platform.cmake

# Astro V2
SUPPORTED_TARGETS += aophysb5
aophysb5_TOOLCHAIN_FILE := $(NDS_ROOT)/BLD_SAM_BCM72180_AARCH64_LNUX_ASTRO_09/platform_cfg/linux/platform.cmake

# Astro Ulti
SUPPORTED_TARGETS += aozhykb1
aozhykb1_TOOLCHAIN_FILE := $(NDS_ROOT)/BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01/platform_cfg/linux/platform.cmake

# beIN
SUPPORTED_TARGETS += bnphykb1
bnphykb1_TOOLCHAIN_FILE := $(NDS_ROOT)/BLD_KAON_BCM_72180_AARCH64_LINUX_BEIN_01/platform_cfg/linux/platform.cmake
