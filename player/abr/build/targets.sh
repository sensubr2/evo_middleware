#! /bin/bash

echo Including generic targets

NDS_TARGET_PLATFORMS=(fug1-sam0601 UPCH_SAMVGW_INTELGRV_LNUX_01 " " "" default UPC_GATEWAY
                      fugm-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " "" default PRODUCT_DVB_MH_HD_PVR_2
                      fugw-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " "" default PRODUCT_DVB_MH_HD_PVR_2
                      fupd-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " darwin default PRODUCT_XSI_HD_PVR
                      fupd-sam0203 SAM_BCM_MIPS4K_LNUX_DARWIN_03 " " darwin default BSKYB_HD_PVR
                      fupd-sbs0102 NDS_INTEL_X86_WIN_STBS_02 " " darwin default PRODUCT_XSI_HD_PVR
					  fuph-hmx0201 HMX_BCM_MIPS4K_LNUX_EPVRCAB_01 " " gpvr default SKYD_HD_PVR_X_MV
                      fuph-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " darwin default PRODUCT_XSI_HD_PVR
                      fuph-sam0701 FUSION_PACE865_BCM7335_LNUX_01 " " skit default SKIT_HD_PVR
                      fupv-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " gpvr default PRODUCT_DVB_MH_HD_PVR
                      fupv-pac0401 PACE_BCM_MIPS4K_LNUX_GPVR_02 " " gpvr default SKYD_HD_PVR_X
                      fupv-pac0402 PACE_BCM_MIPS4K_LNUX_GPVR_02 " " gpvr default SKYD_HD_PVR_X
                      fupv-sbs0102 NDS_INTEL_X86_WIN_STBS_02 " " gpvr default PRODUCT_DVB_MH_HD_PVR
                      fusu-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " gpvr default SUNRISE
                      fupv-sam0203 SAM_BCM_MIPS4K_LNUX_DARWIN_03 " " "" default PRODUCT_DVB_MH_HD_PVR_2
                      fuze-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " "" default PRODUCT_IP_CLIENT
                      pmd1-pac0102 PACE_BCM_MIPS4K_LNUX_GPVR_01 " " gpvr default SKYD_HD_PVR_SIMSQL
                      pmd1-pac0301 PACE_BCM_MIPS4K_LNUX_GPVR_02 " " gpvr default SKYD_HD_PVR_SIMSQL
                      pmph-hmx0201 HMX_BCM_MIPS4K_LNUX_EPVRCAB_01 " " gpvr default SKYD_HD_PVR_X_MV
                      pmph-hmx0202 HMX_BCM_MIPS4K_LNUX_EPVRCAB_01 " " gpvr default SKYD_HD_PVR_X_MV
                      pmpv-flp0101 NDS_INTEL_X86_LNUX_FLIP_01 " " gpvr default SKYD_HD_PVR
                      pmpv-pac0301 PACE_BCM_MIPS4K_LNUX_GPVR_02 " " gpvr default SKYD_HD_PVR
                      pmpv-pac0401 PACE_BCM_MIPS4K_LNUX_GPVR_02 " " gpvr default SKYD_HD_PVR_X
                      pmpv-pac0402 PACE_BCM_MIPS4K_LNUX_GPVR_02 " " gpvr default SKYD_HD_PVR_X
                      pmpv-sbs0102 NDS_INTEL_X86_WIN_STBS_02 " " gpvr default SKYD_HD_PVR
                      pmpv-sbs0103 NDS_INTEL_X86_WIN_STBS_02 " " gpvr default SKYD_HD_PVR
                      siph-pac0103 PACE_BCM_MIPS4K_LNUX_F2_01 " " darwin default SKIT_HD_PVR
                      siph-sam0701 SKIT_SAM990V_BCM7401_LNUX_01 " " skit default SKIT_HD_PVR
                      skpd-ams0101 AMS_NXP_ARM9_LNUX_DARWIN_01 " " darwin default BSKYB_HD_PVR
                      skpd-ams0102 AMS_NXP_ARM9_LNUX_DARWIN_03 " " darwin default BSKYB_HD_PVR
                      skpd-ams0201 AMS_BCM_MIPS4K_LNUX_DARWIN_01 " " darwin default BSKYB_HD_PVR
                      skpd-flp0101 NDS_INTEL_X86_LNUX_FLIP_01 " " darwin default BSKYB_HD_PVR
                      skpd-pac0102 PACE_BCM_MIPS4K_LNUX_DARWIN_02 " " darwin default BSKYB_HD_PVR
                      skpd-sam0203 SAM_BCM_MIPS4K_LNUX_DARWIN_03 " " darwin default BSKYB_HD_PVR
                      skpd-sbs0102 NDS_INTEL_X86_WIN_STBS_02 " " darwin default BSKYB_HD_PVR
                      skpd-sbs0103 NDS_INTEL_X86_WIN_STBS_02 " " darwin default BSKYB_HD_PVR
                      skpd-tmm0102 TMM_BCM_MIPS4K_LNUX_DARWIN_02 " " darwin default BSKYB_HD_PVR
                      skpr-sam0203 SAM_BCM_MIPS4K_LNUX_DARWIN_03 " " darwin default BSKYB_PROACTIVE
                      skzh-ams0201 AMS_BCM_MIPS4K_LNUX_DARWIN_01 " " darwin default BSKYB_HD_PVR
                      skzh-sky0101 DARWIN_SKYDRX595_BCM97350_LNUX_01 " " darwin default BSKYB_HD_PVR
                      supd-pac0105 SUNRISE_PACE_BCM7401_LNUX_01 " " darwin default SUNRISE
                      supd-pac0305 SUNRISE_PACE865_BCM7335_LNUX_01 " " gpvr default SUNRISE
                      upgm-pac0301 UPCH_PACE_BCM7335_LNUX_01 " " "" default UPC_GATEWAY_MHSI
                      upgw-pac0301 UPCH_PACE_BCM7335_LNUX_01 " " "" default UPC_GATEWAY
                      upgw-sam0601 UPCH_SAMVGW_INTELGRV_LNUX_01 " " "" default UPC_GATEWAY
                      upph-pac0303 UPCH_PACE_BCM7335_LNUX_01 " " "" default UPC_INTERACTIVE_X
                      upph-pac0304 UPCH_PACE_BCM7335_LNUX_01 " " "" default UPC_INTERACTIVE_X
                      upph-sam0501 UPCH_SAMVGW_INTELGRV_LNUX_01 " " "" default UPC_INTERACTIVE_X
                      upph-sam0502 UPCH_SAMVGW_INTELGRV_LNUX_01 " " "" default UPC_INTERACTIVE_X
                      upze-pac0301 UPCH_PACE_BCM7335_LNUX_01 " " "" default UPC_IPCLIENT_SAT
                      upze-sam0401 UPCH_SAMVGW_INTELGRV_LNUX_01 " " "" default UPC_IPCLIENT)

for elem in $(seq 0 $((${#NDS_TARGET_PLATFORMS[@]} - 1)))
do \
  if [ "${NDS_TARGET_PLATFORMS[$elem]}" = "${TARGET_NAME}" ]; 
    then \
    NDS_PLATFORM=${NDS_TARGET_PLATFORMS[$((elem+1))]}
    TARGET_ARGS=${NDS_TARGET_PLATFORMS[$((elem+2))]}
    VGV_ARGS=${NDS_TARGET_PLATFORMS[$((elem+3))]}
    CONFIG_PROFILE=${CONFIG_PROFILE/%/ ${NDS_TARGET_PLATFORMS[$((elem+4))]}}
    MW_PROJ=${NDS_TARGET_PLATFORMS[$((elem+5))]}
  fi
done

