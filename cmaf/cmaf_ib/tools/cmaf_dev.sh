#!/bin/bash

echo 'Launching cmaf_dev...'
export G_SLICE="always-malloc"
export VIDEO_CLEAR_BACKGROUND="true"
export VIDEO_TEXTURE_OFF="true"
cd /usr/bin
./cmaf_dev -platform directfbegl_vssonrdk -plugin EvDevIr &