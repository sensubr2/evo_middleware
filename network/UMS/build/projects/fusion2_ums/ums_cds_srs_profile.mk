# This profile is only used for building the UMS development stream,
# specifically its test harness.
#
# This builds UMS with support for CDS and SRS.


PROJECT_USE_MW_PROJECT:=PRODUCT_XSI_HD_PVR

PROJECT_DEFINES+=UMS_PRJ_USE_CDS
PROJECT_DEFINES+=UMS_PRJ_USE_SRS
PROJECT_DEFINES+=UMS_PRJ_USE_SCP
PROJECT_DEFINES+=UMS_PRJ_USE_TRANSFORMS