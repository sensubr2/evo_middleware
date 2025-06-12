echo
echo "Building and scanning KW for MISRA..."
echo


KW_BUILDROOT=$PWD/build_out/KW_BUILDROOT

echo "KW_BUILDROOT: "$KW_BUILDROOT

if [ ! -d "$KW_BUILDROOT" ]; then
    mkdir -p $KW_BUILDROOT
    echo "Calling for makecomponent since it's the first time..."
    (./makecomponent.sh --buildroot $KW_BUILDROOT --platform fupd-pac0302 --buildtype release -k=none --clean --extra "RUN_KW:=YES") > /dev/null 2>&1
fi

mkdir -p $KW_BUILDROOT/KW_RESULTS
mkdir -p $KW_BUILDROOT/KW_RESULTS/MISRA
mkdir -p $KW_BUILDROOT/KW_RESULTS/CRITICAL

(../../../NDS_TOOLSETS/KWTOOLS/KW-SUPPORT/kwuser.pl --platform=fupd-pac0302 --srcroot=$PWD/../../../../vobs --component=AVCU --kwurl=http://ukklocwork1.uk.nds.com:9982 --kwexepath=/users/softlib/LINUX/3rdparty/kw/kwuser/kw-9.6.3.9106  --kwprofile=misra --buildroot=$KW_BUILDROOT/KW_RESULTS/MISRA --kwbuildspec=$KW_BUILDROOT/FUSION_PACE865_BCM7335_LNUX_01/KW/AVCU_all --verbose) > /dev/null 2>&1



AVCU_MISRA=`/users/softlib/LINUX/3rdparty/kw/kwuser/kw-9.6.3.9106/bin/kwcheck list --system --project-dir $KW_BUILDROOT/KW_RESULTS/MISRA/klocwork/.kwlp ../src | grep Summary`
AVCU_MISRA_LOCAL=`echo $AVCU_MISRA | cut -d"L" -f1 | cut -d":" -f2 | cut -d" " -f2`
AVCU_MISRA_SYSTEM=`echo $AVCU_MISRA | cut -d"," -f2 | cut -d"S" -f1 | cut -d" " -f2`

(../../../NDS_TOOLSETS/KWTOOLS/KW-SUPPORT/kwuser.pl --platform=fupd-pac0302 --srcroot=$PWD/../../../../vobs --component=AVCU --kwurl=http://ukklocwork1.uk.nds.com:9982 --kwexepath=/users/softlib/LINUX/3rdparty/kw/kwuser/kw-9.6.3.9106  --kwprofile=critical --buildroot=$KW_BUILDROOT/KW_RESULTS/CRITICAL --kwbuildspec=$KW_BUILDROOT/FUSION_PACE865_BCM7335_LNUX_01/KW/AVCU_all --verbose) > /dev/null 2>&1
AVCU_CRIT=`/users/softlib/LINUX/3rdparty/kw/kwuser/kw-9.6.3.9106/bin/kwcheck list --system --project-dir $KW_BUILDROOT/KW_RESULTS/CRITICAL/klocwork/.kwlp/ ../src | grep Summary`
AVCU_CRIT_LOCAL=`echo $AVCU_CRIT | cut -d"L" -f1 | cut -d":" -f2 | cut -d" " -f2`
AVCU_CRIT_SYSTEM=`echo $AVCU_CRIT | cut -d"," -f2 | cut -d"S" -f1 | cut -d" " -f2`

echo

FMT0="      |     %-8s  |   %-13s \n"
FMT="%-5s | %-6s %-6s | %-6s %-6s \n"
FMT2="%-5s | %-6s %-6s | %-6s %-6s \n"
printf "$FMT0" MISRA CRITICAL
printf "$FMT2" Comp. System Local System Local 
echo "------------------------------------"
comp1="AVCU"
printf "$FMT" $comp1 $AVCU_MISRA_SYSTEM $AVCU_MISRA_LOCAL $AVCU_CRIT_SYSTEM $AVCU_CRIT_LOCAL


echo
echo "Full list of MISRA issues:"
echo "$KW_BUILDROOT/KW_RESULTS/MISRA/klocwork/kwresults.txt"
echo "Full list of CRITICAL issues: "
echo "$KW_BUILDROOT/KW_RESULTS/CRITICAL/klocwork/kwresults.txt"
echo

