#!/bin/sh

../scripts/build_fusion_cunit.sh -make-arg MS_WARNINGS_AS_ERRORS=true -make-arg MS_ENABLE_STREAM_FROM_NETWORK=true  $@
