#! /bin/sh

TARGET=$1
# more flags that will pass to all compoents of xapp tool

FLAGS=$2
MSBUILD=$WINDIR/Microsoft.NET/Framework/v2.0.50727/msbuild.exe
SLN_FILE="..\\xapp_plus.sln"

Usage()
{
echo "Usage: xapp_tool_build.sh <Traget (\"foxtel_iq2_sr\"|\"orchid\"|\"mor\")> <flags i.e. \"XAPP_HEARTBEAT;MILS;\" > "
}
# check that this is a legit project in xapp soultion file.

case "$TARGET" in
#those aren't supported by xapp , yet
#(sky_plus_pvod) , (sky_plus_pull_vod , (pdl) , (sky_plus_sr5) ,(sky_plus_dualtv)  directv  (pr6)  pr7  dogan  hot  viasat  yes  xsb

	"foxtel_iq2_2sr")
        PROJECT=""XTV6 FOXTEL UDP""
		break ;;
		
	"foxtel_iq1_5")
        PROJECT=""XTV6 FOXTEL UDP""
        break ;;
        
	"sky_nz")
        PROJECT=""XTV6 FOXTEL UDP""
        break ;;

	"foxtel_iq2_4sr")
		PROJECT="XTV6 FOXTEL 4SR"
        break ;;

	"foxtel_pvod")
		PROJECT="XTV6 FOXTEL"
        break ;;

	"skit_pvod")
		PROJECT="XTV6 SKIT"
		break ;;

	"orchid")
		PROJECT="XTV6"
        break ;;
       #snigdhad:Added for command line build of xapp,.exe for three different projects 
	"MOR_DBS")
		PROJECT="XTV6 MOR"
		cp ..\\gui\\channels_dbs.txt ..\\gui\\channels.txt
		echo " channels.txt file coiped"
		break;;

	"MOR_VIASAT")
		PROJECT="XTV6 MOR"
		cp ..\\gui\\channels_viasat.txt ..\\gui\\channels.txt
		echo " channels.txt file coiped"
		break;;

	"MOR_ASTRO")
		PROJECT="XTVSER CONFIG PROJECT DVRLITE SINGLETUNER"
		cp ..\\gui\\channels_astro.txt ..\\gui\\channels.txt
		echo " channels.txt file coiped"
		break;;
	"EVOLUTION_ENPPB6")
		PROJECT="XTV6 EvolutionProject"
		cp ..\\gui\\channels_evolution.txt ..\\gui\\channels.txt
		echo " channels.txt file coiped"
		break;;
		
    *)
        echo "Unexpected target / Xapp isn't supported for this  - <$TARGET>"
		Usage
		exit 1
esac

tasklist | grep xapp.exe
if [ $? -ne 0 ]
then
		
	echo " XAPP not running";		
else
	echo " XAPP IS running .. Killing it ";
	taskkill /F /im xapp.exe
fi

echo "Starting building xapp PC tool"
echo "$MSBUILD $SLN_FILE /v:m /p:Configuration=\"$PROJECT\" /p:DefineConstants=\"$FLAGS\""
$MSBUILD $SLN_FILE /t:Rebuild  /p:Configuration="$PROJECT" /p:DefineConstants="$FLAGS"
if [ $? -ne 0 ]
then
	for i in 1 2  
	do
	echo "building xapp PC tool again"
	echo "$MSBUILD $SLN_FILE /v:m /p:Configuration=\"$PROJECT\" /p:DefineConstants=\"$FLAGS\""
	$MSBUILD $SLN_FILE /t:Rebuild  /p:Configuration="$PROJECT" /p:DefineConstants="$FLAGS"
 if [ $? -ne 0 ]
  then
    break;
 fi
	done
fi

if [ $? -ne 0 ]
then
	echo "XAPP PC Tool BUILD FAILED!!!"
	exit 1
fi
