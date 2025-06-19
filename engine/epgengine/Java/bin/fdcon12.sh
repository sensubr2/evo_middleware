echo "fdcon12 - Creates fdr and JNI files."

dip=`echo $0 | tr '\\' '/'`
build=`echo $1 | tr '\\' '/'`
nativesrc=`echo $2 | tr '\\' '/'`

classeszip=${build}/classes.zip

if [ -f ${build}/classes.fdr ]
then
	a=`stat -c%Y ${build}/classes.fdr`
else
	a=0
fi

if [ -f ${build}/classes.zip ]
then
	b=`stat -c%Y ${build}/classes.zip`
else
	b=0
fi

c=`expr $b - $a`

fdcon_cmd=${dip}/../fdcon12.exe

if [ $c -lt 10 ] 
then
	echo "classes.zip and classes.fdr are up to date...skipping fdcon12.exe"
else
	echo "Executing fdcon12.exe.............."
	
	rm ${nativesrc}/base_be.h
	rm ${nativesrc}/base_le.h
	rm ${nativesrc}/basefdr_with_names.h
	rm ${nativesrc}/base_be_with_names.h
	rm ${nativesrc}/base_le_with_names.h
	
	$fdcon_cmd -d -N -buildbase -le -h ${nativesrc}/base_be.h ${classeszip} > out.txt
	if [ -f ${nativesrc}/base_be.h ]
	then 
		echo "Done base_be.h"
	else
		echo "Failed to create base_be.h"
	fi
	
	$fdcon_cmd -d -N -buildbase -le -h ${nativesrc}/base_le.h ${classeszip}  > out.txt	
	if [ -f ${nativesrc}/base_le.h ]
	then 
		echo "Done base_le.h"
	else
		echo "Failed to create base_le.h"
	fi
	
	$fdcon_cmd -d -buildbase -le -h ${nativesrc}/basefdr_with_names.h ${classeszip} > out.txt 	
	if [ -f "${nativesrc}/basefdr_with_names.h" ]
	then 
		echo "Done basefdr_with_names.h"
	else
		echo "Failed to create basefdr_with_names.h"
	fi
	
	$fdcon_cmd -d -buildbase -le -h ${nativesrc}/base_be_with_names.h ${classeszip} > out.txt
	if [ -f "${nativesrc}/base_be_with_names.h" ]
	then 
		echo "Done base_be_with_names.h"
	else
		echo "Failed to create base_be_with_names.h"
	fi
	
	$fdcon_cmd -d -buildbase -le -h ${nativesrc}/base_le_with_names.h ${classeszip} > out.txt
	if [ -f "${nativesrc}/base_le_with_names.h" ]
	then 
		echo "Done base_le_with_names.h"
	else
		echo "Failed to create base_le_with_names.h"
	fi
fi
