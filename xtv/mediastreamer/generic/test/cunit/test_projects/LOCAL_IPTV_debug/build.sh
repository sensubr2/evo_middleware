#!/bin/sh

../scripts/build_fusion_cunit.sh -make-arg MS_ENABLE_IPTV_LIVE=true -make-arg MS_ENABLE_IPTV_LIVE_HIJACKS=true -make-arg MS_TEST_NCM_SIM=true -make-arg ENABLE_DRM_SUPPORT=true $@
