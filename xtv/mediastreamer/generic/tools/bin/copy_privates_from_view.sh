#!/bin/bash

# Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage:"
echo "Usage: $0 <copy_from_view_name>"
echo "Usage: [must be run from within a view]"
echo "Usage: for each private file (eclipsed/private/symlink) in the view <copy_from_view_name> create the "
echo "Usage: matching file in current view, and replace the current view's file with it"
}

if [ $# != 1 ]
     then
      echo "ERROR: missing arguments, $# is not enough!"
      Usage
     exit 0;
fi

from_view=$1

#to be run from view on which to do the eclipse
cur_view=`cleartool lsview -s -cview`
echo "cur_view is: $cur_view"

echo "Cleaning up generated files from previous run of the script"
cd /view/$cur_view/vobs
cleartool lsprivate | grep generated_by_copy_privates_script > /tmp/old_privates_$USER.$$
for i in `cat /tmp/old_privates_$USER.$$` ; 
do
  /bin/rm -f $i
  file=`echo $i | sed "s|\.generated_by_copy_privates_script||g"`
  echo "Removing $file"
  /bin/rm -f $file
done  
echo "Done removing old files"
/bin/rm -f /tmp/old_privates_$USER.$$


echo "finding eclipsed files from view $from_view..."
# cut only file names without the "file element" at the beginning 
# or the "@@ [[eclipsed]" at the end
cd /view/$from_view/vobs && find_eclipsed | cut -d " " -f 3- | cut -d "@" -f 1 | tr -d " " > /tmp/eclipsed_file_$USER.$$ 

cd /view/$cur_view/vobs

for i in `cat /tmp/eclipsed_file_$USER.$$` ; 
do
  file=`echo $i | sed "s|/view/$from_view/\(.*\)|\1|g"`
  
  if [ "$SLIENT_CHANGE_CS" = "y" ] ; then
      ans=y
  else
      echo -n "eclipse and replace file: /view/$cur_view/$file ? (y/n) [y] "
      read ans
  fi
  while [ "$ans" != "y" ] && [ "$ans" != "n" ] && [ ! -z "$ans" ] ; do
      echo -n "Please answer (y/n) [y] "
      read ans
  done
  if [ "$ans" == "n" ] ; then
      continue
  fi
  
  echo eclipse /view/$cur_view/$file
  eclipse /view/$cur_view/$file
  echo /bin/cp $i /view/$cur_view/$file
  /bin/cp $i /view/$cur_view/$file
  touch /view/$cur_view/$file.generated_by_copy_privates_script
done

rm /tmp/eclipsed_file_$USER.$$



cd /view/$from_view/vobs && cleartool lsprivate | grep requires_private_copy | sed 's|\.requires_private_copy||' > /tmp/private_files_$USER.$$

cd /view/$cur_view/vobs

for i in `cat /tmp/private_files_$USER.$$` ; 
do
  file=`echo $i | sed "s|/view/$from_view/\(.*\)|\1|g"`

  if [ "$SLIENT_CHANGE_CS" = "y" ] ; then
      ans=y
  else      
      echo -n "Copy private file: /view/$cur_view/$file ? (y/n) [y] "
      read ans
  fi
  while [ "$ans" != "y" ] && [ "$ans" != "n" ] && [ ! -z "$ans" ] ; do
      echo -n "Please answer (y/n) [y] "
      read ans
  done
  if [ "$ans" == "n" ] ; then
      continue
  fi
  
  echo /bin/cp $i /view/$cur_view/$file
  /bin/cp $i /view/$cur_view/$file
  touch /view/$cur_view/$file.generated_by_copy_privates_script
done

rm /tmp/private_files_$USER.$$



cd /view/$from_view/vobs && cleartool lsprivate | grep requires_sym_link | sed 's|\.requires_sym_link||' > /tmp/sym_links_$USER.$$

cd /view/$cur_view/vobs

for i in `cat /tmp/sym_links_$USER.$$` ; 
do
  dir=`echo $i | sed "s|/view/$from_view/\(.*/\)\(.*\)|\1|g"`
  file=`echo $i | sed "s|/view/$from_view/\(.*/\)\(.*\)|\2|g"`
  link=`ls -l $i | cut -d '>' -f 2 | tr -d ' '` 

  if [ "$SLIENT_CHANGE_CS" = "y" ] ; then
      ans=y
  else
      echo -n "Create symbolic link : /view/$from_view/$dir/$file -> $link ? (y/n) [y] "
      read ans
  fi
  while [ "$ans" != "y" ] && [ "$ans" != "n" ] && [ ! -z "$ans" ] ; do
      echo -n "Please answer (y/n) [y] "
      read ans
  done
  if [ "$ans" == "n" ] ; then
      continue
  fi
    
  pwd
  echo cd /view/$cur_view/$dir
  cd /view/$cur_view/$dir
  pwd
  echo ln -s $link $file 
  ln -s $link $file
  touch $file.generated_by_copy_privates_script
  echo cd - 
  cd - 
done

rm /tmp/sym_links_$USER.$$

