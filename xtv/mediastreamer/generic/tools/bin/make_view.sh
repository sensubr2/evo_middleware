#!/bin/bash

if [ $# -ne 2 ] ; then
   echo "Usage: `basename $0` <stream_name> <new_view_name_tag>"
   echo "Example: `basename $0` joe_MSM_MAIN_Int@/vobs/CMS_MEDIA_SERVICES_PROJECTS my_view_name"
   exit 1
fi

echo Exucuting: cleartool mkview -stream $1 -tag $2 -stgloc multisite_views
cleartool mkview -stream $1 -tag $2 -stgloc multisite_views
exit $?
