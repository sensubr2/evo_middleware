#!/bin/sh

if [ $# -lt 3 ] ; then
    echo "Error: usage is:"
    echo "-tar_to_text [tar filename] [text filename]"
    echo "-text_to_tar [text filename] [tar filename]"
    exit 1 
fi

if [ ! -f "$2" ] ; then
    echo "Error: no such file $2" 
    exit 1 
fi



if [ "$1" = "-tar_to_text" ] ; then
    rm -f $3
    touch $3
    mkdir /tmp/temp_env_work_dir$$
    tar -xvf $2 -C /tmp/temp_env_work_dir$$ > /dev/null
    tar -t --file=$2 | sort > /tmp/filenames.$$.txt
    while read line
      do
      cd /tmp/temp_env_work_dir$$
      SOURCE=`ls -l $line | awk '{print $9}'`
      DESTINATION=`ls -l $line | awk '{print $11}'`
      cd - > /dev/null
      if [ -z "$DESTINATION" ] ; then
          echo "#@#@#@$line" >> $3
	  cat /tmp/temp_env_work_dir$$/$line >> $3
	  echo >> $3
      else
	  echo "#@#@#@$SOURCE:$DESTINATION" >> $3
	  echo symlink >> $3
      fi 
    done < "/tmp/filenames.$$.txt"
    rm -rf /tmp/filenames.$$.txt
    rm -rf /tmp/temp_env_work_dir$$
fi



if [ "$1" = "-text_to_tar" ] ; then
    mkdir /tmp/t$$
    csplit -z -f /tmp/t$$/f $2 /#@#@#@/ {*} > /dev/null
    cd /tmp/t$$
    tar -cvf /tmp/env.$$.tar --files-from /dev/null
    for file in f*
    do
      SOURCE=`head -n 1 $file | tr -d '#' | tr -d '@' | tr ':' ' ' | awk '{ print $1 }'`
      DESTINATION=`head -n 1 $file | tr -d '#' | tr -d '@' | tr ':' ' ' | awk '{ print $2 }'`
      mkdir -p $SOURCE
      rmdir $SOURCE
      if [ -z "$DESTINATION" ] ; then 
 	  touch $SOURCE
	  cat $file | awk 'FNR>1' > $SOURCE
	  chmod 777 $SOURCE
      else
	  ln -s $DESTINATION $SOURCE 
      fi
      tar --append --file=/tmp/env.$$.tar $SOURCE
    done
    cd - > /dev/null
    mv /tmp/env.$$.tar $3
    rm -rf /tmp/t$$
fi