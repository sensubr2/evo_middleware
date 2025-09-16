#! /bin/sh
BUILD_TYPE=$1
LRT_COMP_GROUP=.
TARGET=nsnp
LRT_COMP=rcm
PROJECTS=$2

case $PROJECTS in
		all) PROJECTS="foxtel_iq2_4sr foxtel_pvod mor orchid pdl sky_plus_pvod sky_plus_dualtv";;
		*) break;;
esac

export RCM_BUILD="TRUE"
export RCM_PROJ=

for proj in $PROJECTS ; 
do
	RCM_PROJ=$proj
	echo Now build $proj 
	./scripts/labrat.sh $BUILD_TYPE nsnp rcm $proj
done
