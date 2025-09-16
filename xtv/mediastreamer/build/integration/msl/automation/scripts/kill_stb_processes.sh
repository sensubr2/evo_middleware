#!/bin/sh
#this script is designed to run on stb(s)
#it can work also on Linux server but notice it kills only what appears in 'ps' and not all the server

#abort if there is no process to kill
test $# -lt 1 && echo "no process to kill" && exit 1

#===================
#get input argument and arranged them as "P1|P2|P3|P1" 
#the duplicity P1x2 is to avoid str to look like "P1|P2|" where everything is acceptable
#the duplicity doesn't bother anything
str=''
for i in $@
do
	str=$str"$i|"
done
str=$str$1

#===================
#test -eq accepts only integers, otherwise error occurs
is_int() 
{ 
	test $1 -eq $1 > /dev/null 2>&1
}

#===================
#show the coresponding processes
ps | egrep "$str" | egrep -v "kill_stb_processes.sh|grep"
echo "#####################"

#start open season on pids
#store old IFS
OIFS=$IFS
IFS=$'\n'
for i in `ps | egrep "$str" | egrep -v "kill_stb_processes.sh|grep"`
do
	#echo "\$i is $i" #debug
	#the next sed removes leading spaces so the first cut arg is the pid
	pid=`echo $i | sed 's/^[ \t]*//;s/[ \t]*$//'| cut -d' ' -f 1`
	is_int $pid
	test $? -eq 0 && echo "killing $pid..." && kill $pid
done
IFS=$OIFS
