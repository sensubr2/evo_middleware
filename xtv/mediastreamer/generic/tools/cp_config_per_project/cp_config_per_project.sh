#!/bin/bash

# This script will create a symbolic link to the relevant MediaStreamer config file (per project/customer) 


# It should be run from the directory where the config file should be placed
# e.g. for DBS, run from MHC_BUILD/MHC_BuildTree/component/xtv/xtvser/mediastreamer, will create:
# MS.CFG -> config_files/MS.CFG.DBS

if [ $# != 1 ] ; then
   echo -n "cp_config_per_project.sh will create a symbolic link to the relevant "
   echo "MediaStreamer config file (per project/customer)"
   echo "Usage:     cp_config_per_project.sh <project>"
   echo "Usage: e.g cp_config_per_project.sh mor|pdl|fusion|fosh"
   exit 1
fi


MS_PROJECT=$1

#target name (MS.CFG)
target_config_file_name="./MS.CFG"
#path to config files
config_files_dir="config_files"

#check if config file from disk exists in the path
if [ ! -e "$config_files_dir" ] ; then
    echo "ERROR: cp_config_per_project.sh can not be run if config files dir does not exist in proj_specific"
    exit 1
fi


#the next code creates a new changes CHNGES cfg file that takes all of the CHAMNGES.MOR values but just overrides the UseVideoDecoderPTS to false
overwrite_video_decoder_pts_cfg_file=$config_files_dir/MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS
#delete an old existing file if it exists
echo "deleting old file if needed (ignore rm err if it doesn't exist)"
rm $overwrite_video_decoder_pts_cfg_file
#recreate it
touch $overwrite_video_decoder_pts_cfg_file

echo "Generating overwrite video decoder cfg file: " $overwrite_video_decoder_pts_cfg_file

cat $config_files_dir/MS.CFG.MOR | while read line; do 
    var=`echo $line | cut -d '=' -f 1 | tr -d " "`
    if [ "$var" == "UseVideoDecoderPTS" ] ; then	
	line="UseVideoDecoderPTS=False"
    fi
    echo $line >> $overwrite_video_decoder_pts_cfg_file
done

#===========================================================================================


#what about backup previous version of configuration?
echo "MS_PROJECT and CUSTOMER are: $MS_PROJECT $CUSTOMER"

case "$MS_PROJECT" in
    mor|pdl)
	#mor and PDL are same build system. choose config file
	#according to customer
	case "$NDS_PLATFORM" in
		"PACE_BCM_MIPS4K_LNUX_VIASAT_02"|"SAM_BCM_MIPS4K_LNUX_VIASAT_03"|"SAM_BCM_MIPS4K_LNUX_VIASAT_02"|"PACE_BCM_MIPS4K_LNUX_VIASAT_04")
                ms_config_file="MS.CFG.VIASAT_02"
                ;;		
		"SAM_BCM_BCM7252S_LNUX_VIASAT_01")
                ms_config_file="MS.CFG.VIASAT_4K"
                ;;		
		"PACE_BCM_MIPS4K_LNUX_AJS_02")
                ms_config_file="MS.CFG.AJS"
                ;;
		"TECHNICOLOR_BCM_MIPS4K_LNUX_AJS_02")
                ms_config_file="MS.CFG.AJS_ASPTB2"
                ;;
		"TECHNICOLOR_BRCM73625_LNUX_BEIN_01"|"HUMAX_BRCM73625_LNUX_BEIN_01")
                ms_config_file="MS.CFG.AJS_NFX"
                ;;
		"TECHNICOLOR_BRCM7252S_LNUX_BEIN_01")
                ms_config_file="MS.CFG.AJS_4K"
                ;;
		"KAON_BCM_72180_AARCH64_LINUX_BEIN_01")
                ms_config_file="MS.CFG.BEIN_BNPHYKB1_IVP"
                ;;
		"SAGEM_BRCM7252S_LNUX_OI_03")
                ms_config_file="MS.CFG.OITV_4K"
                ;;
		"SAM_BCM_MIPS4K_LNUX_ASTRO_02"|"SAM_BCM_MIPS4K_LNUX_ASTRO_05"|"PACE_BCM_MIPS4K_LNUX_ASTRO_04"|"SAM_BCM_MIPS4K_LNUX_ASTRO_06"|"SAM_BCM_MIPS4K_LNUX_ASTRO_07"|"PACE_BCM_MIPS4K_LNUX_ASTRO_05"|"SAM_BCM_AARCH64_LNUX_ASTRO_08"|"KAON_BCM73571_AARCH64_LNUX_ASTRO_01"|"SAM_BCM72180_AARCH64_LNUX_ASTRO_09")
                ms_config_file="MS.CFG.ASTRO2"
                ;;
		"MTK_K6_AARCH64_LNUX_UNO_01"|"MTK_K8_AARCH64_LNUX_UNO_01"|"SKYWORTH_MTK_K8_AARCH64_LNUX_UNO_01")
                ms_config_file="MS.CFG.UNO"
                ;;
		"SAM_BCM_MIPS4K_LNUX_MEDIASCAPE_02")
	 	ms_config_file="MS.CFG.MEDIASCAPE_PVR"
				;;
	        "PACE_BCM_MIPS4K_LNUX_ASTRO_03" | "TITAN_BCM97278_BCM7278_LNUX_01")
                ms_config_file="MS.CFG.ASTRO3"
                ;;
		"SKYNZ_KAONNS1120_BCM7356_LNUX_01")
                ms_config_file="MS.CFG.SKYNZ_IVP"
                ;;
		"KAON_BCM_MIPS4K_LNUX_SKYNZ_01")
                ms_config_file="MS.CFG.SKYNZ_IVP"
                ;;
		"KAON_BCM_MIPS4K_LNUX_NEWCO_02"|"NEWCO_KAONNS1010_BCM7358_LNUX_01")
                ms_config_file="MS.CFG.NEWCOPDLLITE"
                ;;
		"SAM_BCM_BCM7252S_LNUX_NEWCO_01")
                ms_config_file="MS.CFG.OSN_7252S"
                ;;
		"NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01")
                ms_config_file="MS.CFG.OSN_7356"
                ;;
		"NEWCO_HUMAXHDR1002S_BCM73565_LNUX_01")
                ms_config_file="MS.CFG.OSN_73565"
                ;;				
		"TECHNICOLOR_BCM_MIPS4K_LNUX_OI_01"|"SAGEM_STM_ST23_LNUX_OI_01"|"KAON_BCM_MIPS4K_LNUX_OI_01"|"SAGEM_STM_ST23_LNUX_OI_02"|"HOMECAST_BCM_MIPS4K_LNUX_OI_01"|"TECHNICOLOR_BCM_MIPS4K_LNUX_OI_02")
                  ms_config_file="MS.CFG.OITV_DVRLITE"
                  ;;
		"PACE_BCM_MIPS4K_LNUX_OI_01"|"KAON_BCM_MIPS4K_LNUX_OI_02")
                  ms_config_file="MS.CFG.OITV_PVR"		
                  ;;
		"TSKY_TECHNICOLOR_STM7111_LNUX_01"|"TSKY_TECHNICOLOR_STM7111_LNUX_02"|"TSKY_TECHNICOLOR_STM7111_LNUX_03"|"TSKY_TECHNICOLOR_STM_ST40_LNUX_01"|"TSKY_TECHNICOLOR_STM_ST40_LNUX_02")
	         ms_config_file="MS.CFG.TSKYHDZAPPER"
				  ;;		
	    *_ASTRO_*)
		ms_config_file="MS.CFG.ASTRO"
		;;

		"CISCO_BCM_MIPS4K_LNUX_MEGACABLE_01")
		ms_config_file="MS.CFG.MEGACABLE_01"
		;;
		"DBS_UECDSD4145_BCM7354_LNUX_01") 
		ms_config_file="MS.CFG.DBS_7354_01"
		;;
		"DBS_ADBYES4740SX_BCM7242_LNUX_01")
		ms_config_file="MS.CFG.DBS_7242_01"
		;;
		"DBS_UECDHR9803_BCM7449_LNUX_01")
		ms_config_file="MS.CFG.DBS_7449"
		;;
	    *DBS_*)
		ms_config_file="MS.CFG.DBS"
		;;
		"SKYWORTH_MSTAR_K1P_SGLMIPS_LNUX_BHARTI_01")
	        ms_config_file="MS.CFG.BHARTI_K1P"
	    	;;
	    "BHARTI_TECHNICOLOR_STM7111_LNUX_01")
	        ms_config_file="MS.CFG.BHARTI_ST"
	    	;;
	    "SKYWORTH_MTK_K8_AARCH64_LNUX_BHARTI_01")
	        ms_config_file="MS.CFG.BHARTI_IVP"
	        ;;
	    "DIXON_MTK_5711C_LNUX_BHARTI_01")
	        ms_config_file="MS.CFG.BHARTI_5711C"
	    	;;
	    *_BHARTI_*)
		ms_config_file="MS.CFG.BHARTI"
		;;
   	    "SAM_BCM_MIPS4K_LNUX_TSKY_01")
		ms_config_file="MS.CFG.TSKYHDPVR3"
		;;
		"PACE_BCM_MIPS4K_LNUX_TSKY_02")
		ms_config_file="MS.CFG.TSKYHDPVR2"
		;;
	    "HUMAX_BCM_MIPS4K_LNUX_TSKY_01"|"HUMAX_BCM_MIPS4K_LNUX_TSKY_02")
		ms_config_file="MS.CFG.TSKYHDZAPPER2"
		;;
		"TSKY_SKYWORTH_MSTAR_MIPS4K_LNUX_04")
		ms_config_file="MS.CFG.TSKY_5711C"
		;;
	    *_TSKY_*)
		ms_config_file="MS.CFG.TSKYHDPVR"
		;;
	    *PACE_BCM_MIPS4K_LNUX_GET_03*)
                ms_config_file="MS.CFG.GETZAPPER"
                ;;
	    "SKYWORTH_BCM_MIPS4K_LNUX_MEDIASCAPE_01")
                ms_config_file="MS.CFG.MEDIASCAPE"
                ;;
            *_GET_*)
		ms_config_file="MS.CFG.GET"
		;;
	    *_DOGAN_*)
	    	ms_config_file="MS.CFG.DOGANHDPVR"
		;;
	    *_SCTV_*)
		ms_config_file="MS.CFG.SCTV"
		;;
	    *_TELECOLUMBUS_*)
		ms_config_file="MS.CFG.TELECOLUMBUS"
		;;            
	    *_TRUEVISIONS_*)
		ms_config_file="MS.CFG.TRUEVISION"
		;;            
	    *_KBW_*)
                ms_config_file="MS.CFG.KBW"
                ;;
            *_DOXTV_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;
            *_BOOM_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;
            *_DEN_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;
            *_COMCOR_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;
            *_ASTER_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;
            *_DFU_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;

	    "KAON_BCM_MIPS4K_LNUX_SBB_03"|"KAON_BCM_MIPS4K_LNUX_SBB_04"|"KAON_BCM_MIPS4K_LNUX_SBB_05"|"COSHIP_STM_ST40_LNUX_SBB_01")
                ms_config_file="MS.CFG.MOR"
                ;;
            *_SBB_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;
            *_ROMTEL_*)
                ms_config_file="MS.CFG.MOR_OVERWRITE_VIDEO_DECODER_PTS"
                ;;
	    "VIDEOCON_MSTAR_SGLMIPS_LNUX_VIDEOCON_01"|"VIDEOCON_MSTAR_SGLMIPS_LNUX_VIDEOCON_02")
                ms_config_file="MS.CFG.VIDEOCON_MSTAR"
                ;;
	    *_VIDEOCON_*)
                ms_config_file="MS.CFG.VIDEOCON"
                ;;
            *_WENZHOU_*)
                ms_config_file="MS.CFG.WENZHOU"
                ;;
	    *_CHINADTH_*)
		ms_config_file="MS.CFG.CHINAPVR"
		;;  
		REF_*)
		ms_config_file="MS.CFG.REF"
		;; 	
	    *)
		ms_config_file="MS.CFG.MOR"
		;;
	esac
	;;
    fusion)
        #todo is there a way to check whether we are in fusion: darwin/GPVR?
	ms_config_file="MS.CFG.FUSION"
	;;
    fosh)
	echo "ERROR: Fosh does not need a per-project MS config file"
	exit 1
	;;
    *)
	echo "ERROR: unrecognized project $MS_PROJECT"
	exit 1
	;;
esac


echo "selected ms config file is $ms_config_file"

ms_config_file_path="$config_files_dir/$ms_config_file"
#check if config file from disk exists in the path
if [ ! -e "$ms_config_file_path"  ] ; then
    echo "ERROR: $ms_config_file_path - file not found"
    exit 1
fi


#check if symbolic link already exists
if [ -h "$target_config_file_name" ] ; then
    echo removing previous symbolic link
    rm -v $target_config_file_name
fi

echo "creating new symbolic link to MS config file"
ln -vs $ms_config_file_path $target_config_file_name
