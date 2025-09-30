##
# Example NDS_MW_PROJECT.mk script.
# (c)2010 NDS Ltd
#
# Authors P.Thomas
##

##############################################################################
#
#  File Name    :  COMPONENT_MW_PROJECT.mk
#
#  Guidelines for component specific mw project:
#  --------------------------------------------
#
#  - NDS_MW_PROJECT makefiles owned by component shall be stored in the
#  	 build/projects/$(NDS_BUILD_PROJECT) directory of the component
#
#  - It shall NOT have a the same name as any official mw project or product project
#    All official mw or product projects can be found in
#    build/projects/fusion2/profiling/<mw_projects|product_projects>
#
#  - It MUST be based on an existing product project or mw project (Use variable PROJECT_USE_MW_PROJECT)
#
#  - All available fully loaded product projects and mw projects are fully described in
#    the "Base Profiles and Customer Project Configurations document"
#    http://shareatnds.nds.com/global/Fusion/Fusion_Profiles/Fusion%20Profiles%20Document%20Library/Forms/AllItems.aspx
#
#  - All optional FFF/<FFF>_SETTINGS and CUSTOMISATION_OPTIONS may be enabled or disabled
#
#
##############################################################################
# Indicate the product project or mw project
# this new NDS_MW_PROJECT is based on.
# This step is MANDATORY.
# Eg: PROJECT_USE_MW_PROJECT:=PRODUCT_XSI_HD_PVR
PROJECT_USE_MW_PROJECT := PRODUCT_DVB_MH_HD_PVR_2

# To add an optional FFF
# Use FFF_ENABLE += <FFF>
# Eg: FFF_ENABLE += BDL
FFF_ENABLE += HEADEND_METADATA

# To remove an optional FFF
# Use FFF_DISABLE += <FFF>
# Eg: FFF_DISABLE := LEGACY

# To add an optional FFF setting
# Use <FFF>_SETTINGS_ENABLE += <FFF_SETTING>
# Eg: DEFAULT_SETTINGS_ENABLE += CAROUSEL_MHC
# Eg: PVR_SETTINGS_ENABLE += PERSISTENT_REVIEW_BUFFER
HEADEND_METADATA_SETTINGS_DISABLE += CMDC_CMC

# To remove an optional FFF setting
# Use <FFF>_SETTINGS_DISABLE += <FFF_SETTING>
# Eg: DEFAULT_SETTINGS_DISABLE += CALLBACK_PSTN
# Eg: USER_ACTIVITY_SETTINGS_DISABLE += BARB
HEADEND_METADATA_SETTINGS_ENABLE += CMDC_LEGACY

# To add a CUSTOMISATION_OPTION
# Use CUSTOMISATION_OPTIONS_ENABLE += <customisation option>
# Eg: CUSTOMISATION_OPTIONS_ENABLE += GUIDE_BSKYB_SUBSCRIBER_PROPERTIES_USED

# To remove a CUSTOMISATION_OPTION
# Use CUSTOMISATION_OPTIONS_DISABLE += <customisation option>
# Eg: CUSTOMISATION_OPTIONS_DISABLE := LEGACY_MIGRATION_SKIT_TO_FUSION

DRM_SETTINGS_REMOVE += NDS

