# Default versions
OPENSSL_VERSION=1.1.1g-20200510
ENABLE_SHARED=OFF   # by default build in static mode

# x86_64
SUPPORTED_TARGETS += x86_64
# toolchain file is not required for x86_84 as we are not cross-compiling

# Astro V1
SUPPORTED_TARGETS += aophysb3
aophysb3_TOOLCHAIN_FILE  := $(NDS_ROOT)/BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/platform.cmake
aophysb3_OPENSSL_VERSION := $(OPENSSL_VERSION)
aophysb3_ENABLE_SHARED   := $(ENABLE_SHARED)

# Astro V2
SUPPORTED_TARGETS += aophysb5
aophysb5_TOOLCHAIN_FILE  := $(NDS_ROOT)/BLD_SAM_BCM72180_AARCH64_LNUX_ASTRO_09/platform_cfg/linux/platform.cmake
aophysb5_OPENSSL_VERSION := $(OPENSSL_VERSION)
aophysb5_ENABLE_SHARED   := $(ENABLE_SHARED)

# Astro Ulti
SUPPORTED_TARGETS += aozhykb1
aozhykb1_TOOLCHAIN_FILE  := $(NDS_ROOT)/BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01/platform_cfg/linux/platform.cmake
aozhykb1_OPENSSL_VERSION := $(OPENSSL_VERSION)
aozhykb1_ENABLE_SHARED   := $(ENABLE_SHARED)

# beIN
SUPPORTED_TARGETS += bnphykb1
bnphykb1_TOOLCHAIN_FILE  := $(NDS_ROOT)/BLD_KAON_BCM_72180_AARCH64_LINUX_BEIN_01/platform_cfg/linux/platform.cmake
bnphykb1_OPENSSL_VERSION := 1.0.2p-20220130
bnphykb1_ENABLE_SHARED   := ON
