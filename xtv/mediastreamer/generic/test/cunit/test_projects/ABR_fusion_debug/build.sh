#!/bin/sh

../scripts/build_fusion_cunit.sh -make-arg "MS_HIJACK_ABR=true" -make-arg "HOME_NETWORK_SETTINGS_ADD+=ABR_STREAMING HOME_NETWORK_OPT_SETTINGS+=ABR_STREAMING" $@
