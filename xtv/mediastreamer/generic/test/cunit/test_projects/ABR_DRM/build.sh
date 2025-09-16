#!/bin/sh

../scripts/build_fusion_cunit.sh -make-arg MS_DRM_VIDEOGUARD_SIM=true -make-arg MS_ENABLE_DRM=true -make-arg MS_ENABLE_DRM_WITH_CRYPTO_DMA=true -make-arg MS_TEST_NCM_SIM=true -make-arg "MS_HIJACK_ABR=true" -make-arg "HOME_NETWORK_SETTINGS_ADD+=ABR_STREAMING HOME_NETWORK_OPT_SETTINGS+=ABR_STREAMING" $@


