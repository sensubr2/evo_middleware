if [[ $# > 0 ]]
then
    VIEW=$1
else
	VIEW=`echo $PWD | awk '{
							view = $0
							view = gsub(/\//,"_",view)
							n = split($0, tokens, "/")
							for (i = 1; i <= n; i++) {
								if (tokens[i] == "vobs") {
									view = tokens[i - 1]
									break
								}
							}
						}
						END {
							print view
						}'`
fi

OUT_DIR=$HOME/BUILD/$VIEW/proc_bld/cox_upgw-nds0201_debug
		
rm -rf tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/*
						
 make  \
	 NDS_BUILD_ROOT=$OUT_DIR \
	 NDS_PLATFORM=NDS_INTEL_X86_MAC_01 \
	 NDS_BUILD_PROJECT=pan_bld \
	 NDS_BUILD_TYPE=debug \
	 NDS_VGV_PROJECT= \
	 NDS_MW_PROJECT=UPC_GATEWAY \
	 NDS_FUSIONOS=FUSIONOS_7 \
	 MACOSX_SDK=MacOSX10.7.sdk \
	 NDS_TOOLSET_ROOT=/Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer \
	 PAN_BUILD_VER:=COX__debug 2>&1 |tee $OUT_DIR/build_cox.txt 

grep "pan_bld MAKE COMPLETED" $OUT_DIR/build_cox.txt >/dev/null 2>&1

exit $?


