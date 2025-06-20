#!/bin/sh
echo "$1"
echo "$2"

# Go to the libs folder
#cd  $(EVO_MULTIPROCESS_ROOT)/$(ARTIFACTS)/$(NDS_PLATFORM)/fs/$(XMPP_SERVER_LIBS_CP_PATH)/libs
cd  $1

#Create the symbolic link files for all the required libraries
$2 libcrypto.so.1.0.0 libcrypto.so
$2 libicudata.so.51.2 libicudata.so
$2 libicudata.so.51.2 libicudata.so.51
$2 libicui18n.so.51.2 libicui18n.so
$2 libicui18n.so.51.2 libicui18n.so.51
$2 libicutu.so.51.2 libicutu.so
$2 libicutu.so.51.2 libicutu.so.51
$2 libicuuc.so.51.2 libicuuc.so
$2 libicuuc.so.51.2 libicuuc.so.51
$2 libssl.so.1.0.0 libssl.so

