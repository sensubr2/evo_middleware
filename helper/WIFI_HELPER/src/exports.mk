
#Possible values for ENDIAN: IS_LITTLE_ENDIAN/IS_BIG_ENDIAN.
ENDIAN = IS_LITTLE_ENDIAN

#If interested in DEBUG build. Include -DWIFI_HELPER_DEBUG
#-DFUSION_WIFI_SUPPORTED should always be defined otherwise only stubs will be compiled.
#@WIFI_ENC_FN_STUBS - Define this flag if the encryption functions are to be stubbed in the wifi helper library
#@WIFI_OPENSSL_SUPPORT - Define this flag if the encryption functions of the wifi helper should use openssl functions internally in which case 
#                        add the openssl header file include path in the ADDITIONAL_FLAGS.
# If you want to implement the encryption functions on your own, then do not define both the flags.

#ADDITIONAL_FLAGS = -DWIFI_HELPER_DEBUG -DFUSION_WIFI_SUPPORTED -DFUSION_WIFI_AP_FEATURE_NOT_SUPPORTED
ADDITIONAL_FLAGS = -DWIFI_HELPER_DEBUG -DFUSION_WIFI_SUPPORTED -DFUSION_WIFI_AP_FEATURE_NOT_SUPPORTED -DWIFI_ENC_FN_STUBS
#ADDITIONAL_FLAGS = -DWIFI_HELPER_DEBUG -DFUSION_WIFI_SUPPORTED -DFUSION_WIFI_AP_FEATURE_NOT_SUPPORTED -DWIFI_OPENSSL_SUPPORT -I../openssl/install/include

#
# If the scan results are inconsistent or 5GHz APs are not listed between scan iterations, then include 
# -DWIFI_HELPER_SCAN_DELAY flag to add additional sleep before extracting the APs scan detils from the driver
#
ADDITIONAL_FLAGS += -DWIFI_HELPER_SCAN_DELAY

#Define this to the appropriate cross compiler
#CC=mipsel-linux-uclibc-gcc
#CC=$(CROSS_COMPILE)
#RM=rm
## Compiler to use (modify this for cross compile).
CC = $(CROSS_COMPILE)gcc
## Other tools you need to modify for cross compile (static lib only).
AR = $(CROSS_COMPILE)ar
RANLIB = $(CROSS_COMPILE)ranlib
WIFI_COUNTRY_REGION_CODE=IN
WIFI_DONGLE=

#For Static library define TARGET_LIBRARY_TYPE=a
#For Shared library define TARGET_LIBRARY_TYPE=so
TARGET_LIBRARY_TYPE=so 
