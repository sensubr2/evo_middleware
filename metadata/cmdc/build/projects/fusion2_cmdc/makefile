#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for the Fusion 2 project.
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################
LOCAL_COMPONENTS:=
LOCAL_COMPONENTS+=misc_libraries/cmdc/test


##################################################################
#
# Project-specific defines.
#
##################################################################


##################################################################
# Include the core fusion2 project functionlity.
##################################################################
include $(NDS_ROOT)/projects/fusion2/makefile


##################################################################
# If an epilogue.mk exists for the platform, include it now.
# (epilogue target). This performs platform-specific epilogue actions.
# Currently, the platform epilogue actions defined in epilogue.mk take
# place after the project epilogue above.
##################################################################
-include $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/postlink.mk


##################################################################
# If an epilogue.mk exists for the platform, include it now.
# (epilogue target). This performs platform-specific epilogue actions.
# Currently, the platform epilogue actions defined in epilogue.mk take
# place after the project epilogue above.
##################################################################
-include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/epilogue.mk


##################################################################
# End of File.
##################################################################

