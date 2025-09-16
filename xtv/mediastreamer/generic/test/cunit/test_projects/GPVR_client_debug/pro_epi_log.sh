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

    echo "going to sed the config file $HOST_CONFIG_PATH "

# gpvr stream pids
#    sed -i "s|AudioPidForTestApp=0|AudioPidForTestApp=2341|" $HOST_CONFIG_PATH
#    sed -i "s|VideoPidForTestApp=0|VideoPidForTestApp=2340|" $HOST_CONFIG_PATH
# upc stream pids
    sed -i "s|AudioPidForTestApp=0|AudioPidForTestApp=2562|" $HOST_CONFIG_PATH
    sed -i "s|VideoPidForTestApp=0|VideoPidForTestApp=2561|" $HOST_CONFIG_PATH
    sed -i "s|MaxStreamsFromNetwork=0|MaxStreamsFromNetwork=1|" $HOST_CONFIG_PATH
    sed -i "s|NetworkInternalProtocolVersion=0|NetworkInternalProtocolVersion=3|" $HOST_CONFIG_PATH
    sed -i "s|IsPlaybackPushBySize=False|IsPlaybackPushBySize=True|" $HOST_CONFIG_PATH
    sed -i "s|TotalThreadMemoryFromNetworkPoolSize=65536|TotalThreadMemoryFromNetworkPoolSize=131072|" $HOST_CONFIG_PATH
    
}