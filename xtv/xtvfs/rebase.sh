#!/bin/sh
platform=$1

#remove all non-modifiable baselines
cleartool lsstream -l | grep "(non-modifiable)" | awk -F' ' '{ print $1}' >	XTV_Low_Level_VOB/XTVFS_Comp/bsl.bla
b=`cat XTV_Low_Level_VOB/XTVFS_Comp/bsl.bla | tr '\n' ',' | sed 's/.\{1\}$//'`
cleartool rebase -dbaseline $b -complete
rm XTV_Low_Level_VOB/XTVFS_Comp/bsl.bla

#add baselines needed according to platform
case "$platform" in
MOR)
echo "MOR";
cleartool rebase -baseline MOR_BuildTree_BLD_6_1.1.5.1B.003_XTV6_2.0.2RC4.with.cunit.REL3_MOR_Viasat_PDL_XTV6_Release_Int@\\TI_Integration_PVOB,XINC_comp_13.0.30_xinc_main_Int@\\XTV_PVOB,xtv_stubs_1.0.13_xtv_stubs_main_Int@\\XTV_PVOB,Xdebug_Comp_26.0.1_xdebug_main_Int@\\XTV_PVOB,Xstubs_MIDDLEWARE_no_assert_on_gettime_edinur_xstubs_middleware_main@\\XTV_PVOB,XTV_BUILD_ROOT_2.0.86_XTV_BUILD_ROOT_MAIN_2_Int@\\XTV_PVOB -complete;
;;
FUSION)
echo "FUSION";
cleartool rebase -baseline  XTVFS_BLD_OS20.0.11.Pre_XTVFS_MAIN_2_Int@/vobs/FUSIONOS_PROJECTS -complete;
;;
*)
echo "NWNP";
cleartool rebase -baseline COMPILE_COMP_5.0.4_COMPILE_COMP_MAIN_Int@\\UTILS_ETC_PROJECTS,Xstubs_MIDDLEWARE_1.0.16_xstubs_middleware_main_Int@\\XTV_PVOB,Xdebug_Comp_23.0.36_xdebug_main_Int@\\XTV_PVOB,NWNP_BLD_B1.8_rel_NWNP_XTV6_Release_Int@\\TI_Integration_PVOB,xtv_stubs_1.0.13_xtv_stubs_main_Int@\\XTV_PVOB,xdat_comp_2.0.11_xdat_main_Int@\\XTV_PVOB,XINC_comp_13.0.30_xinc_main_Int@\\XTV_PVOB,InterComponents_20.0.84_rel3_InterCompnents_main_Int@\\XTV_PVOB,XTV_tools_utils_2.0.109b_XTV_Tools_Utils_XTV6_2.0.2_mnt@\\XTV_PVOB -complete;
;;
esac
