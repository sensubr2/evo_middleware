#! /bin/sh
BUILD_TYPE=$1
LRT_COMP_GROUP=.
NDS=nds
PROJECTS=$2
MODE=$3

mkdir -p C:/legacy/dll

case $PROJECTS in
		all) PROJECTS="foxtel_iq2_4sr foxtel_pvod mor orchid pdl sky_plus_pvod sky_plus_dualtv";;
		*) break;;
esac

for proj in ${PROJECTS} ; 
do
	# export NDS_PROJECT=$proj
	
	echo Now run ${proj} 
	
	cp -r C:/legacy/${proj}/$BUILD_TYPE/build/nsnp/fs/NDS/bin/control_process.dll C:/legacy/dll

	# run the STBS
	C:/Program\ Files/NDS\ Technologies/Stbs/Profiles/Copper/Kernel.exe &
	
	# (sh $NDS_ROOT/NSNP/nds/xtvser/rcm/runAllTests.sh ${proj} )
	echo "Before runnig tests in run_all"
	echo MODE = $MODE
	$NDS_ROOT/NSNP/nds/xtvser/rcm/runAllTests.sh $BUILD_TYPE ${proj} $MODE
	
	taskkill /F /IM "Kernel.exe"
	
	sleep 5
	
done

echo #######################################
echo ########### ALL ENDED ####################
echo #######################################

