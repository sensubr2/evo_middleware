#!/bin/sh

../scripts/build_fusion_cunit.sh -make-arg MS_WARNINGS_AS_ERRORS=true -make-arg MS_ENABLE_DRM_WITH_CRYPTO_DMA=true -make-arg MS_ENABLE_DRM=true $@

