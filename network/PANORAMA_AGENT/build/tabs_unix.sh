FILES=`fgrep -l -e "    " -r  --include="*.[ch]" ../src/*`
for i in $FILES
do
	cleartool co -nc $i
	sleep 2
	dos2unix $i
	sleep 1
	sed -i "s/    /\t/g" $i
done
