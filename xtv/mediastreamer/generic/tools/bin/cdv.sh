#!/bin/bash


if [ $# != 1 ] ; then
   echo -n "cdv will change directory (cd) to the same path you are currently are, "
   echo "but in the given destination view"
   echo "Usage:     cdv.sh <destination_view_name>"
   echo "Usage: e.g cdv.sh ybarros_ms_comp_int"
   echo "Usage:     cdv.sh /view/shmor_ms_comp_int/"
   return 1
fi

#argument can be just view name, or in the form /view/view_name
#trim everything to leave only view name
dest_view=`echo $1 | sed "s|/view/||g" | sed "s|/$||g"`

#make sure this view really exist and is started
if [ ! -d "/view/$dest_view" ] ; then 
    echo "ERROR: $dest_view - view does not exist or not started"
    return 1 
fi


#check that we are running from within a view
cur_view=`cleartool lsview -cview -s`
if [ $? != 0 ] ; then
    echo "ERROR: cvd must be run from within a view"
    return 1 
fi

#find the current path (omitting the view name)
path=`echo $PWD | sed "s|/view/$cur_view||g"`

# cd to the current path in the destination view, if exists
if [ -d /view/$dest_view$path ] ; then
    cd /view/$dest_view$path
    return 0
fi  

#path wasn't found
echo "cdv: path /view/$dest_view$path does not exist"
return 1


