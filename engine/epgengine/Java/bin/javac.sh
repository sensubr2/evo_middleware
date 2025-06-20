# Dipankar Dey
echo "Shall i do the java compilation?"

echo "ANT_HOME = ${ANT_HOME}"
echo "JAVA_HOME = ${JAVA_HOME}"

java -version
${ANT_HOME}/bin/ant -version

# collect all the environment values
vmengsrc=`echo $1`
classes=`echo $2`
cacheFloc=`echo $3`

#echo $vmengsrc
#echo $classes
#echo $cacheFloc

flag=0

if [ ! -d ${cacheFloc} ]
then
	flag=1
else
	if [ ! -f ${cacheFloc}/classes.zip ]
	then
		flag=1
	fi
fi

if [ $flag -eq 0 ]
then
	echo "Started comparing...."
	old=`pwd`
	cd $vmengsrc

	find . -type f -mtime -3 -name *.java > ${cacheFloc}/a.txt

	FILE=${cacheFloc}/a.txt
	exec 3<&0
	exec 0<$FILE

	while read line
	do
		if [ ! -f ${line} ]
		then
			echo "not a file"
		else
			javatimestamp=`stat -c%Y ${line}`
			start=2
			len=`expr ${#line} - 5`
			str=`expr substr $line $start $len`
			str=${old}"/"${classes}$str"class"
			if [ ! -f ${str} ]
			then
				echo "I didn't find the file"
				flag=1
				break;
			fi
			classtimestamp=`stat -c%Y ${str}`
			diff=`expr $classtimestamp - $javatimestamp`
			if [ $diff -lt 0 ]
			then
				flag=1
				break;
			fi
		fi
	done

	exec 0<&3
	cd $old
else
	echo "Need to do clean build......"
	flag=1
fi

if [ $flag -eq 1 ]
then
	ant_args="--noconfig -buildfile ../Java/build/build.xml"
#	echo "FDCON path "$FDCON
	${ANT_HOME}/bin/ant ${ant_args}
fi

echo "Done..................."
