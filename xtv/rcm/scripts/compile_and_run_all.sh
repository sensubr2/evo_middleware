#! /bin/sh

usage() {
	echo "Usage: compile_and_run_all.sh -m <build type> -p <project> [ only ]"
	echo "         -m       : build type (debug | nondebug)"
	echo "         -p       : project (foxtel_iq2_4sr | foxtel_pvod | mor | orchid | pdl | sky_plus_pvod | sky_plus_dualtv | all) "
	echo "		   only	: optional parameter; runs only specific tests of the given project "
	echo ""
}

MODE=$5

parse_params() {
	
	BUILD_TYPE=
	PROJECT=
	
	for i in $* end
	do
		if [ $i = end ] ; then
			break
		fi
		if [ "$i" = "-m" ] ; then
			BUILD_TYPE=$2
			echo "* -m -> build type ($BUILD_TYPE)"
			shift; shift
		fi
		if [ "$i" = "-p" ] ; then
			PROJECT=$2
			echo "* -p -> project ($PROJECT)"
			shift; shift
		fi
	done
}

verify_params() {
	if [ "$BUILD_TYPE" != "debug" ] ; then
		if [ "$BUILD_TYPE" != "nondebug" ] ; then
			echo "debug type not found! ($BUILD_TYPE)!"
			usage
			exit 1
		fi
	fi
	
	case $PROJECT in
		foxtel_iq2_4sr | foxtel_pvod | mor | orchid | pdl | sky_plus_pvod | sky_plus_dualtv | all) ;;
		*) echo "project not found! ($PROJECT)!"; usage; exit 1;
	esac
}

parse_params $*
verify_params

$NDS_ROOT/NSNP/nds/xtvser/rcm/scripts/all_lrt_targets.sh $BUILD_TYPE $PROJECT

echo "Before runnig tests in compile_and_run_all"
echo MODE = $MODE
$NDS_ROOT/NSNP/nds/xtvser/rcm/scripts/run_all.sh $BUILD_TYPE $PROJECT $MODE