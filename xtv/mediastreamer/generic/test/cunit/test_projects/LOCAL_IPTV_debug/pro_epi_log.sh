#!/bin/bash

RunProLog()
{
    echo "running prolog function"
}

RunEpiLog()
{
    echo "running epilog function"

    HOST_CONFIG_PATH=$HOST_BIN_PATH/../config/MS.CFG

    echo "EXE: cp -f $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.ROGERS $HOST_CONFIG_PATH"
    cp -f $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.ROGERS $HOST_CONFIG_PATH

    echo "going to sed the config file $HOST_CONFIG_PATH "
    sed -i "s|ProcfsVideoDecoderFilePath=\"/proc/callisto/cdi/video_decoder\"|ProcfsVideoDecoderFilePath=\"/proc/oberon/cdi/decoder/video_decoder\"|" $HOST_CONFIG_PATH
    sed -i "s|ProcfsAudioDecoderFilePath=\"/proc/callisto/cdi/audio_decoder\"|ProcfsAudioDecoderFilePath=\"/proc/oberon/cdi/decoder/audio_decoder\"|" $HOST_CONFIG_PATH

}