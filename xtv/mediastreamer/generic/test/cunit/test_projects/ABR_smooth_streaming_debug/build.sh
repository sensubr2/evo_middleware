#!/bin/sh

../scripts/build_fusion_cunit.sh -make-arg "MS_HIJACK_ABR=true" -make-arg "HOME_NETWORK_SETTINGS_ADD+=MS_SMOOTH_STREAMING HOME_NETWORK_OPT_SETTINGS+=MS_SMOOTH_STREAMING" $@
