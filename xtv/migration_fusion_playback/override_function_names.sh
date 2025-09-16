#!/bin/sh

if [ -f "redefined.txt" ]; then
	rm -f redefined.txt
fi	

LOCAL_PLATFORM_NM=$COMPILER_ROOT/bin/$COMPILER_PREFIX-nm
LOCAL_PLATFORM_OBJCOPY=$COMPILER_ROOT/bin/$COMPILER_PREFIX-objcopy

$LOCAL_PLATFORM_NM --defined-only $NDS_BUILD_ROOT/components/migration_fusion_playback/fusion_metadata/libfusion_metadata.a | awk '($2=="T")||($2=="D")||($2=="B"){print $3" F_"$3}' > redefined.txt

$LOCAL_PLATFORM_NM --defined-only $NDS_BUILD_ROOT/components/migration_fusion_playback/fusion_mediastreamer/libfusion_mediastreamer.a | awk '($2=="T")||($2=="D")||($2=="B"){print $3" F_"$3}' | grep -v FUSIONMSCPP >> redefined.txt

$LOCAL_PLATFORM_NM --defined-only $NDS_BUILD_ROOT/components/migration_fusion_playback/fusion_wrapper/fusion_stubs.o | awk '($2=="T")||($2=="D")||($2=="B"){print $3" F_"$3}' >> redefined.txt

$LOCAL_PLATFORM_OBJCOPY --redefine-syms redefined.txt $NDS_BUILD_ROOT/components/migration_fusion_playback/libmigration_fusion_playback.a
