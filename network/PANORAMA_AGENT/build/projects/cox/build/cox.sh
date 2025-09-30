rm -rf tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/*

 make \
	 NDS_BUILD_ROOT="$PWD/cox_bld" \
	 NDS_TOOLSET_ROOT:= \
	 NDS_PLATFORM=NDS_APPLE_ARM7_IOS_01 \
	 NDS_BUILD_PROJECT=pan_bld \
	 NDS_BUILD_TYPE=debug \
	 NDS_VGV_PROJECT= \
	 NDS_MW_PROJECT=UPC_GATEWAY \
	 NDS_FUSIONOS=FUSIONOS_7 \
	 PAN_MK_TRG:=lib \
	 PAN_MK_MW:=ios  PAN_MK_PROJ:=cox PAN_BUILD_VER:=COX__debug 2>&1 |tee build_cox.txt 




