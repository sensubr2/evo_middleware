make NDS_PROJECT:=fusion2_upnp NDS_BUILD_ROOT:=d:/build/UPNP/adumaine_UPNP_MAIN_2_2/ NDS_PLATFORM:=NDS_INTEL_X86_WIN_STBS_02 NDS_BOOT_PROCESS:=SCD_Process NDS_BUILD_TYPE:=release NDS_CODE_ORIGIN:=TF NDS_LINT_upnp_common:=xml NDS_LINT_SCD_Process:=xml 2>&1 | tee fichierSortie_2_1

#lint_only