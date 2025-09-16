#####################################################
# compile.sh uses some parameters for internal use, 
# first paramter will be the destination directory
# second parameter is optional 
# the rest of the parameters are passed on to cunit.sh
#####################################################

echo #need to save paramters needed for compile.sh before using "shift" command
dest=$1
init=$2

if [ $1 = "clean" ]
then
	rm -r ./build_artifacts/orchid/nondebug/nwnp/*
	exit
fi
echo parmNum is the number of paramters that are not to be passed on to cunit.sh
parmNum=1
if [ $2 = "init" ]
then
	parmNum=2
fi

echo shift will move the paramter list down by $parmNum elements
shift $parmNum

./scripts/mycunit.sh nondebug nwnp xtvfs orchid CODE_DEF=XTVSER_FEATURE_SUPPORT_4K_DRIVE:XTVSER_CONFIG_MW_OPENTV:XTVSER_FEATURE_XTVFS_TEST_SUPPORT:XTVSER_FEATURE_XTVFS_REAL_DISK_ENABLE:XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK:XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH:GMS_IN_COMPONENT_MODE:Xrelease_STANDALONE:XDEBUG_STANDALONE  DT=_d2s_only Xrelease_STA=on $* 

if [ $# -ge 0 ] 
	then
	cp ./build_artifacts/orchid/nondebug/nwnp/fs/NDS/bin/xtvfs_process.exe $dest/.
	if [ $init = "init" ] 
		then
			mkdir $dest/groups
			mkdir $dest/suites
			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-Run.* $dest/.
			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-List.* $dest/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/groups/*.grp $dest/groups/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/suites/*.sut $dest/suites/.
			cp ./NWNP/nds/xtvser/xtvfs/test/cunit/scripts/*.* $dest/.
		fi
fi