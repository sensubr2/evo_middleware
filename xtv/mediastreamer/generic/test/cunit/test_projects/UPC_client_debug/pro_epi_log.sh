#!/bin/bash

RunProLog()
{
    echo "running prolog function"
}

RunEpiLog()
{
    echo "running epilog function"
    echo "HOST_BIN_PATH = $HOST_BIN_PATH"
    
    HOST_CONFIG_PATH=$HOST_BIN_PATH/../config/MS.CFG

    echo "as compiling as server going to copy the client config file $HOST_CONFIG_PATH "

    echo "/bin/cp -f $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.UPC_CLIENT $HOST_BIN_PATH/../config/MS.CFG"
    /bin/cp -f $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.UPC_CLIENT $HOST_BIN_PATH/../config/MS.CFG
# gpvr stream pids
#    sed -i "s|AudioPidForTestApp=0|AudioPidForTestApp=2341|" $HOST_CONFIG_PATH
#    sed -i "s|VideoPidForTestApp=0|VideoPidForTestApp=2340|" $HOST_CONFIG_PATH
# upc stream pids
    sed -i "s|AudioPidForTestApp=0|AudioPidForTestApp=2562|" $HOST_CONFIG_PATH
    sed -i "s|VideoPidForTestApp=0|VideoPidForTestApp=2561|" $HOST_CONFIG_PATH

}