myMkdir()
{
	if [ ! -d $1 ];
	   then
			 mkdir $1
	fi
}

./scripts/cunit.sh debug nwnp mdi orchid DT=_d2s_only XDEBUG_STA=on XTVSER_FEATURE=PDL CODE_DEF=XTVSER_FEATURE_XTVFS_TEST_SUPPORT

if [ $# -gt 0 ] 
	then
	cp ./build_artifacts/orchid/debug/nwnp/fs/NDS/bin/mdi_process.exe $1/.
	if [ $2 = "init" ] 
		then
			myMkdir $1/groups
			myMkdir $1/suites
			myMkdir $1/RecClr
			myMkdir $1/RecScr
			myMkdir $1/RecNSK2
			myMkdir $1/RecScrPF
			myMkdir $1/RecUpcHD
			myMkdir $1/RecUpc
			myMkdir $1/RecUpcAudio
			myMkdir $1/transcode
			myMkdir $1/transcode2

			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-Run.* $1/.
			cp ./NWNP/nds/tools/CUnit-2.1-0/share/CUnit-List.* $1/.
			cp ./NWNP/nds/xtvser/mdi/test/cunit/groups/*.grp $1/groups/.
			cp ./NWNP/nds/xtvser/mdi/test/cunit/suites/*.sut $1/suites/.
			cp ./NWNP/nds/xtvser/mdi/test/cunit/scripts/*.* $1/.

		fi
fi

