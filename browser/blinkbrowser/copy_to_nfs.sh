#!/bin/sh
red=${txtbld}`tput setaf 1`
green=${txtbld}`tput setaf 2`
yellow=${txtbld}`tput setaf 3`
reset=`tput sgr0`
print_error () {
  echo "$red $1 $reset"
}
print_warning () {
  echo "$yellow $1 $reset"
}
print_info () {
  echo "$green $1 $reset"
}
if [[ $1 == "--help" || $1 == "-h" ]]
then
  print_info  "Usage : To copy the Release binaries placed in the Cheetah FTP to the bgl-evo-bin1 directory"
  print_info  "Please enter the tag name of the Release to be copied, as a command line argument"
  print_info  "Example : ./copy_to_nfs.sh cisco-stable-4.0.0-12.1-45.0.2454"
else
  TAG=$1
  if [ ! -n "$TAG" ]; then
    print_error "Please enter tag as a command line argument"
    exit 0
  else
    if [ -d "$TAG" ]; then
      print_warning "$TAG directory already exists!"
      print_warning "Proceeding with the script shall overwrite the existing directory!"
      print_warning "Do you still want to proceed? (y/n) $reset"
      read answer
      if [ $answer == "n" ]; then
        exit 0
      elif [[ $answer == "y" ]]; then
        rm -rf $TAG
      else
        print_warning "Please enter a valid input!"
        exit 0
      fi
    fi
    print_info "Download of $TAG is starting."
    if wget -q -r -nH --cut-dirs=1 ftp://cheetah.in.nds.com/BlinkLibs/$TAG/; then
      print_info "Download of $TAG was successful!"
      for file in $(find $TAG/ -type d);do
       if [[ $file == *"release"* ]]
       then
         tar xvjf $file/lib.tar.bz2 -C $file > /dev/null
         if [[ $? -ne 0 ]]
         then
           print_error "Untarring failed in $file"
           exit 0
         else
           print_info "Untarring of $file was successful!"
           #TODO ramsivan Investigate tar option to preserve folder permission after untar
           # -p option is not working.
           chmod 755 $file
         fi
       fi
      done
      source_directory="`pwd`/$TAG"
      destination_directory="/auto/spvss-evo-bin1/Published/code/BlinkLibs/01/$TAG"
      python user_input_for_binary_upload.py $source_directory $destination_directory
    else
     print_error "wget from Cheetah FTP has failed"
     exit 0
    fi
  fi
fi
exit 0
