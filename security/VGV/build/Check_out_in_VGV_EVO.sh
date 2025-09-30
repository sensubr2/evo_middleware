#! /bin/sh

LIBRARIES_PATH=/cygdrive/C/Verifier/ONE_FUSION_CODE_BASE/VGSession_Merge_Evolution_2/ver/ProjectsNew/EvolutionMGW

echo -e " Default path is: "$LIBRARIES_PATH
if [ "$1" != "" ] ; then
 LIBRARIES_PATH=$1
fi
echo -e " Actual path is: "$LIBRARIES_PATH

cleartool co -nc ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/debug/*
cleartool co -nc ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release/*
cleartool co -nc ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release_dbg/*

cleartool co -nc ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/debug/*
cleartool co -nc ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/release/*
cleartool co -nc ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/release_dbg/*

echo -e " Copying files"

cp -f $LIBRARIES_PATH/Gateway/LINUX/CC/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/debug/* ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/debug/
	if [ "$?" != "0" ]; then
		echo -e "\t\t\tFAILED.|"
		exit
    fi
cp -f $LIBRARIES_PATH/Gateway/LINUX/CC/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release/* ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release/
	if [ "$?" != "0" ]; then
		echo -e "\t\t\tFAILED.|"
		exit
    fi
cp -f $LIBRARIES_PATH/Gateway/LINUX/CC/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release_dbg/* ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release_dbg/
	if [ "$?" != "0" ]; then
		echo -e "\t\t\tFAILED.|"
		exit
    fi


cp -f $LIBRARIES_PATH/IPClient/LINUX/CC/EVOIPCLIENT_BCM7358_LNUX_01/LittleEndian/debug/* ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/debug/
	if [ "$?" != "0" ]; then
		echo -e "\t\t\tFAILED.|"
		exit
    fi
cp -f $LIBRARIES_PATH/IPClient/LINUX/CC/EVOIPCLIENT_BCM7358_LNUX_01/LittleEndian/release/* ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/release/
	if [ "$?" != "0" ]; then
		echo -e "\t\t\tFAILED.|"
		exit
    fi
cp -f $LIBRARIES_PATH/IPClient/LINUX/CC/EVOIPCLIENT_BCM7358_LNUX_01/LittleEndian/release_dbg/* ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/release_dbg/
	if [ "$?" != "0" ]; then
		echo -e "\t\t\tFAILED.|"
		exit
    fi

echo -e "\t\t\tdone.  |"

cleartool ci -nc ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/debug/*
cleartool ci -nc ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release/*
cleartool ci -nc ../src/NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01/LittleEndian/release_dbg/*

cleartool ci -nc ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/debug/*
cleartool ci -nc ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/release/*
cleartool ci -nc ../src/NEWCO_KAONNS1010_BCM7358_LNUX_01/IPC/LittleEndian/release_dbg/*

echo -e "\t\t\tdone!  |"
