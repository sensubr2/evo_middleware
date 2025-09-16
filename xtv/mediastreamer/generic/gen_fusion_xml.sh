#!/bin/sh

#Usage: this script generate a fusion xml config file according to the list of profiles below to stdout
#in order to get MS.XML please run ./gen_fusion_xml.sh >> MS.XML

BasesetFile=config_files/BASE.CFG

PROFILES[1]=BSKYB_HD_PVR
PROFILES_CHANGES_FILE[1]=config_files/FUSION_CHANGES_ADSMART.CFG
PROFILES[2]=SKYD_HD_PVR
PROFILES_CHANGES_FILE[2]=config_files/FUSION_CHANGES_GPVR.CFG
PROFILES[3]=SKIT_HD_PVR
PROFILES_CHANGES_FILE[3]=config_files/FUSION_CHANGES_SKIT.CFG
PROFILES[4]=UPC_GATEWAY
PROFILES_CHANGES_FILE[4]=config_files/FUSION_CHANGES_UPC_SERVER.CFG
PROFILES[5]=UPC_IPCLIENT
PROFILES_CHANGES_FILE[5]=config_files/FUSION_CHANGES_UPC_CLIENT.CFG
PROFILES[6]=PRODUCT_XSI_HD_PVR
PROFILES_CHANGES_FILE[6]=config_files/FUSION_CHANGES_XSI.CFG
PROFILES[7]=BSKYB_HD_PVR_LEGACY
PROFILES_CHANGES_FILE[7]=config_files/FUSION_CHANGES_DARWIN.CFG
PROFILES[8]=COGECO_GATEWAY
PROFILES_CHANGES_FILE[8]=config_files/FUSION_CHANGES_COGECO_SERVER.CFG
PROFILES[9]=COGECO_GATEWAY_SAMSUNG
PROFILES_CHANGES_FILE[9]=config_files/FUSION_CHANGES_COGECO_SERVER_SAMSUNG.CFG
PROFILES[10]=COGECO_IPCLIENT
PROFILES_CHANGES_FILE[10]=config_files/FUSION_CHANGES_COGECO_CLIENT.CFG
PROFILES[11]=ROGERS_GATEWAY
PROFILES_CHANGES_FILE[11]=config_files/FUSION_CHANGES_ROGERS.CFG
PROFILES[12]=CANAL_D_GATEWAY 
PROFILES_CHANGES_FILE[12]=config_files/FUSION_CHANGES_CANAL_DIGITAL.CFG
PROFILES[13]=STAR
PROFILES_CHANGES_FILE[13]=config_files/FUSION_CHANGES_STAR.CFG
PROFILES[14]=GET_GATEWAY 
PROFILES_CHANGES_FILE[14]=config_files/FUSION_CHANGES_GET_GATEWAY.CFG
PROFILES[15]=GET_IPTV_GATEWAY
PROFILES_CHANGES_FILE[15]=config_files/FUSION_CHANGES_GET_IPTV_GATEWAY.CFG
PROFILES[16]=TNC_HD_PVR
PROFILES_CHANGES_FILE[16]=config_files/FUSION_CHANGES_TNC_HD_PVR.CFG
PROFILES[17]=VOO_HD_PVR
PROFILES_CHANGES_FILE[17]=config_files/FUSION_CHANGES_VOO_HD_PVR.CFG
PROFILES[18]=ZIGGO_GATEWAY
PROFILES_CHANGES_FILE[18]=config_files/FUSION_CHANGES_ZIGGO.CFG
PROFILES[19]=SKYNZ_HD_PVR
PROFILES_CHANGES_FILE[19]=config_files/FUSION_CHANGES_SKYNZ.CFG
PROFILES[20]=PRODUCT_DVB_MH_HD_PVR
PROFILES_CHANGES_FILE[20]=config_files/FUSION_CHANGES_DVBMH.CFG
PROFILES[21]=CANAL_D_IPCLIENT
PROFILES_CHANGES_FILE[21]=config_files/FUSION_CHANGES_CANALD_CLIENT.CFG
PROFILES[22]=GET_IPCLIENT
PROFILES_CHANGES_FILE[22]=config_files/FUSION_CHANGES_GET_CLIENT.CFG
PROFILES[23]=CANAL_D_HEADED_GW_IPCLIENT
PROFILES_CHANGES_FILE[23]=config_files/FUSION_CHANGES_CANALD_HEAEDER_GW_CLIENT.CFG
PROFILES[24]=VGW_IPCLIENT
PROFILES_CHANGES_FILE[24]=config_files/FUSION_CHANGES_COGECO_CLIENT.CFG
PROFILES[25]=VGW_GATEWAY
PROFILES_CHANGES_FILE[25]=config_files/FUSION_CHANGES_VGW_GATEWAY.CFG
PROFILES[26]=BSKYB_GATEWAY
PROFILES_CHANGES_FILE[26]=config_files/FUSION_CHANGES_BSKYB_ETHAN_GATEWAY.CFG
PROFILES[27]=BSKYB_IPCLIENT
PROFILES_CHANGES_FILE[27]=config_files/FUSION_CHANGES_BSKYB_ETHAN_IPCLIENT.CFG


# prints the key from the give config file (base or changes)
PrintKeys()
{
    file=$1
    indent=$2
    cat $file | while read line; do 
	# process only non comment only lines
	if [ -z "`echo $line | grep -e '^ *#.*$'`" ] ; then
	    var=`echo $line | cut -d '=' -f 1 | tr -d " "`
	    if [ ! -z "$var" ] ; then
		value=`echo $line | cut -d '=' -f 2 | sed 's|\([^#]*\).*|\1|g' | sed 's|[ tab]*$||g'`
		nodigits="`echo $value | sed 's|[[:digit:]]||g'`"
		noBoolean="`echo $value | sed 's|true||i' | sed 's|false||i'`"
		echo -n "$indent"
		if [ -z "$nodigits" ] ; then # if did not find any non digit characters, then we have an integer
		    echo "<key name=\"$var\" type=\"INTEGER\" value=\"$value\">"	    		
		elif [ -z "$noBoolean" ] ; then # if did not find anything other than true of false, then it is a boolean
		    echo "<key name=\"$var\" type=\"BOOLEAN\" value=\"$value\">"
		else # else this is a string
		    echo "<key name=\"$var\" type=\"STRING\" value=$value>"
		fi
		echo -n "$indent"
		echo "</key>"
	    fi
	fi	
    done
}

echo '<?xml version="1.0" encoding="UTF-8"?>'
echo '<?xml-stylesheet type="text/xsl" href="FusionConfigTree.xsl"?>'
echo '<fusion_config_database>'
echo ' <include_path name="" />'
echo ' <baseset name="BASESET">'
echo '  <file name="MS.CFG">'
echo '   <section name="MS_SYSTEMCONFIG_SECTION">'
PrintKeys $BasesetFile '    '
echo '   </section>'
echo '  </file>'
echo '  <file name="diag.cfg">'
echo '   <section name="OVERRIDDEN_VALUES">'
echo '    <key name="TRACE_LEVEL_MSM_MS" type="STRING" value="AFEWM">'
echo '    </key>'
echo '   </section>'
echo '  </file>'
echo ' </baseset>'
echo ' <profiles>'
    i=1
    # find the params of that STB
    while [ $i -le ${#PROFILES[*]} ] ; do
	echo "  <profile name=\"${PROFILES[$i]}\">"
	echo "   <file name=\"MS.CFG\">"
	echo "    <section name=\"MS_SYSTEMCONFIG_SECTION\">"
	PrintKeys ${PROFILES_CHANGES_FILE[$i]} '     '
	echo "    </section>"
	echo "   </file>"
	echo "  </profile>"
	i=$(($i+1))
    done    
echo ' </profiles>'
echo '</fusion_config_database>'
