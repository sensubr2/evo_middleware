if [ `cleartool lsco -me -all -cvi -s | wc -c` != 0 ]
then
	echo "Check in and then try again"
	exit -1
fi
LASTBL=`cleartool lsbl  -fmt "%Xn\n" -comp PANORAMA_AGENT_BLD@/vobs/STB_CONNECTIVITY_PROJECTS  -stream PANORAMA_AGENT_MAIN_Int@/vobs/STB_CONNECTIVITY_PROJECTS | tail -1`
FROMDIR=$PWD
cleartool rebase -force -complete -baseline $LASTBL	|| exit -1
TARGET_VIEW=`echo -e "\n\n\n" | cleartool deliver -force | tee /dev/stderr | fgrep target\ view | tail -1 | cut -d\" -f2`
#echo -e "\n\n\n" | (cleartool deliver -to atom_atom_PAN_Int -force || exit -1)
TODIR=/view/$TARGET_VIEW/vobs/STB_CONNECTIVITY/PANORAMA_AGENT/build
#TODIR=/snapviews/atom/atom_PAN_Int/vobs/STB_CONNECTIVITY/PANORAMA_AGENT/build
cd $TODIR
./run_before_release.sh
RET=$?
cd $FROMDIR
if [ $RET == 0 ] 
then
	cleartool deliver -force -complete
	cd $TODIR
	LASTBL=`echo $LASTBL | cut -d_ -f4`
	str1=`echo $LASTBL |cut -d. -f1`
	str2=`echo $LASTBL |cut -d. -f2`
	str3=`echo $LASTBL |cut -d. -f3`
	if [ $str3 == "REL" ]
	then
		BL=$str1.`expr $str2 + 1`.REL
	else
		BL=$str1.$str2.REL
	fi
	cleartool mkbl -component PANORAMA_AGENT_BLD@/vobs/STB_CONNECTIVITY_PROJECTS $BL
	if [[ $1 == "rel" ]]
	then
		echo -------------------------
		echo RELEASE NOTES INFORMATION
		echo -------------------------
		LASTREL=`cleartool lsbl -fmt "%Xn\n" -com PANORAMA_AGENT@/vobs/STB_CONNECTIVITY_PROJECTS -stream PANORAMA_AGENT_MAIN_Int@/vobs/STB_CONNECTIVITY_PROJECTS | fgrep REL | tail -1`
		PREVREL=`cleartool lsbl -fmt "%Xn\n" -com PANORAMA_AGENT@/vobs/STB_CONNECTIVITY_PROJECTS -stream PANORAMA_AGENT_MAIN_Int@/vobs/STB_CONNECTIVITY_PROJECTS | fgrep REL | tail -2 | head -1` 
		echo Latest REL BL $LASTREL

		echo Diff dependencies
		cleartool diffbl -bas -nre $PREVREL $LASTREL

		echo Activities worked on between baselines $BASELINES
		cleartool diffbl -act $PREVREL $LASTREL | fgrep -i mscq | cut -d\" -f2 | sort -u

		echo Api changes
		cleartool diffbl -ver $PREVREL $LASTREL | fgrep "inc"
	fi
else
	cleartool deliver -force -cancel
fi
