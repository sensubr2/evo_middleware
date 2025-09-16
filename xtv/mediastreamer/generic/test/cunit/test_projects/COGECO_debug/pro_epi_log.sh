#!/bin/bash

RunProLog()
{
    echo "running prolog function"
}

RunEpiLog()
{
    echo "running epilog function"
    HOST_CONFIG_PATH=$HOST_BIN_PATH/../config/MS.CFG

    echo "going to sed the config file $HOST_CONFIG_PATH "

# in order to support easly HN functionality work in clear mode.
    sed -i "s|UsePassthroughModeInGPDMA=False|UsePassthroughModeInGPDMA=True|" $HOST_CONFIG_PATH
    sed -i "s|UseVideoDecoderMpeg2IframeIndexing=True|UseVideoDecoderMpeg2IframeIndexing=False|" $HOST_CONFIG_PATH
}