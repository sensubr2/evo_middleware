#!/bin/sh

../scripts/build_fusion_cunit.sh -make-arg ENABLE_DYNAMIC=false -make-arg MS_ENABLE_STREAM_TO_NETWORK=true -make-arg MS_ENABLE_MDI_RECORD_SYNC=true -make-arg MS_ENABLE_UDP_CLIENT=true -pc-compilation $@
