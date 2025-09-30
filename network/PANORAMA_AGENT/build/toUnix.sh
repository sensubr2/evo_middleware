FILES=`fgrep -l -e " " -r  --include="*.[c]" ../src/*` 
for i in $FILES
do	
	echo $i ${i}.new
	../../../SYSTEM_BIN_3/python2.7_linux/bin/python toUnix.py <$i >${i}.new
	if ! diff $i ${i}.new >/dev/null
	then
		cleartool co -nc $i
		mv -f -b ${i}.new $i
	fi
done
