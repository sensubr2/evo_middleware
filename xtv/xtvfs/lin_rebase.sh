#!/bin/sh

platform=$1

#remove all non-modifiable baselines
cleartool lsstream -l | grep "(non-modifiable)" | awk -F' ' '{ print $1}' > bsl.bla
b=`cat bsl.bla | tr '\n' ',' | sed 's/.\{1\}$//'`
cleartool rebase -dbaseline $b -complete
rm bsl.bla

#add baselines needed according to platform
case "$platform" in
MORR)
echo "MORR - for compiling MOR in release";
#for release compilation we need new Xdebug_Comp
cleartool rebase -baseline MOR_BuildTree_BLD_6_1.1.5.1B.003_XTV6_2.0.2RC4.with.cunit.REL3_MOR_Viasat_PDL_XTV6_Release_Int@/vobs/TI_Integration_PVOB,XINC_comp_13.0.30_xinc_main_Int,xtv_stubs_1.0.13_xtv_stubs_main_Int,Xdebug_Comp_26.0.1_xdebug_main_Int@/vobs/XTV_PVOB,Xstubs_MIDDLEWARE_no_assert_on_gettime_edinur_xstubs_middleware_main@/vobs/XTV_PVOB,XTV_BUILD_ROOT_2.0.86_XTV_BUILD_ROOT_MAIN_2_Int@/vobs/XTV_PVOB,InterComponents_20.0.84_rel3_InterCompnents_main_Int@/vobs/XTV_PVOB -complete;
;;
MOR)
echo "MOR - for compiling MOR in debug";
#for debug compilation we need old Xdebug_Comp
cleartool rebase -baseline MOR_BuildTree_BLD_6_1.1.5.1B.003_XTV6_2.0.2RC4.with.cunit.REL3_MOR_Viasat_PDL_XTV6_Release_Int@/vobs/TI_Integration_PVOB,XINC_comp_13.0.30_xinc_main_Int,xtv_stubs_1.0.13_xtv_stubs_main_Int,Xdebug_Comp_23.0.36_xdebug_main_Int@/vobs/XTV_PVOB,Xstubs_MIDDLEWARE_no_assert_on_gettime_edinur_xstubs_middleware_main@/vobs/XTV_PVOB,XTV_BUILD_ROOT_2.0.86_XTV_BUILD_ROOT_MAIN_2_Int@/vobs/XTV_PVOB,InterComponents_20.0.84_rel3_InterCompnents_main_Int@/vobs/XTV_PVOB -complete;
;;
MORRU)
echo "MORRU - for compiling MOR utils in release";
#for release compilation we need new Xdebug_Comp
cleartool rebase -baseline MOR_BuildTree_BLD_6_1.1.5.1B.003_XTV6_2.0.2RC4.with.cunit.REL3_MOR_Viasat_PDL_XTV6_Release_Int@/vobs/TI_Integration_PVOB,MHC_Project_Config_3_861_MHC_PROJECT_CONFIG_INT_Int@/vobs/MHC_UTILITIES_PROJECTS,MHC_BUILD_TOOLS_15.22_MHC_BUILD_TOOLS_MAIN_2_Int@/vobs/MHC_UTILITIES_PROJECTS,XINC_comp_13.0.30_xinc_main_Int,xtv_stubs_1.0.13_xtv_stubs_main_Int,Xdebug_Comp_26.0.1_xdebug_main_Int@/vobs/XTV_PVOB,Xstubs_MIDDLEWARE_no_assert_on_gettime_edinur_xstubs_middleware_main@/vobs/XTV_PVOB,XTV_BUILD_ROOT_2.0.86_XTV_BUILD_ROOT_MAIN_2_Int@/vobs/XTV_PVOB,InterComponents_20.0.84_rel3_InterCompnents_main_Int@/vobs/XTV_PVOB -complete;
;;
MORU)
echo "MORU - for compiling MOR utils in debug";
#for debug compilation we need old Xdebug_Comp
cleartool rebase -baseline MOR_BuildTree_BLD_6_1.1.5.1B.003_XTV6_2.0.2RC4.with.cunit.REL3_MOR_Viasat_PDL_XTV6_Release_Int@/vobs/TI_Integration_PVOB,MHC_Project_Config_3_861_MHC_PROJECT_CONFIG_INT_Int@/vobs/MHC_UTILITIES_PROJECTS,MHC_BUILD_TOOLS_15.22_MHC_BUILD_TOOLS_MAIN_2_Int@/vobs/MHC_UTILITIES_PROJECTS,XINC_comp_13.0.30_xinc_main_Int,xtv_stubs_1.0.13_xtv_stubs_main_Int,Xdebug_Comp_23.0.36_xdebug_main_Int@/vobs/XTV_PVOB,Xstubs_MIDDLEWARE_no_assert_on_gettime_edinur_xstubs_middleware_main@/vobs/XTV_PVOB,XTV_BUILD_ROOT_2.0.86_XTV_BUILD_ROOT_MAIN_2_Int@/vobs/XTV_PVOB,InterComponents_20.0.84_rel3_InterCompnents_main_Int@/vobs/XTV_PVOB -complete;
;;
FUSION)
echo "FUSION";
cleartool rebase -baseline XTVFS_BLD_OS20.0.41.1_XTVFS_MAIN_2_3TB_XSECTOR@/vobs/FUSIONOS_PROJECTS -complete;
;;
*)
echo "NWNP";
cleartool rebase -baseline  Xdebug_Comp_26.0.1_xdebug_main_Int,xdat_comp_2.0.11_xdat_main_Int,XINC_comp_13.0.30_xinc_main_Int,InterComponents_20.0.84_rel3_InterCompnents_main_Int,xtv_stubs_1.0.13_xtv_stubs_main_Int,Xstubs_MIDDLEWARE_1.0.16_xstubs_middleware_main_Int@/vobs/XTV_PVOB,NWNP_BLD_B1.8_rel_NWNP_XTV6_Release_Int@/vobs/TI_Integration_PVOB,XTV_tools_utils_2.0.109b_XTV_Tools_Utils_XTV6_2.0.2_mnt@/vobs/XTV_PVOB -complete;
;;
esac
