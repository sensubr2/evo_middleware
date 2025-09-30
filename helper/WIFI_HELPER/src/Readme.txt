Wifi Helper API Library

Compilation Instructions
------------------------

1. To compile the Wifi Helper as a shared library using the NDS build system, use the makefile "Makefile.shared". 
	Please see "buildwifi_shared.sh" for more information.
    
	Syntax: 
		./buildwifi_shared.sh <PLATFORM_VOB_FOLDER_NAME> <NDS_PLATFORM> <WIFI_DONGLE_TYPE> <NO_OF_SCAN_ITERATIONS(Optional)> <WIFI_SCAN_DELAY(Optional)>
	
	Newco-Humax-B7356
	-----------------
		For only Celeno dongle: 
			run "./buildwifi_shared.sh MOROS NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01 CELENO"
		For only broadcom dongle: 
			run "./buildwifi_shared.sh MOROS NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01 BROADCOM"
		For both Celeno & broadcom dongles: 
			run "./buildwifi_shared.sh MOROS NEWCO_HUMAXHDR1002S_BCM7356_LNUX_01 CELENO,BROADCOM"
	
	Tsky-PACE-B7356-PVR
	-------------------
		For only broadcom dongle: 
			run "./buildwifi_shared.sh MOROS PACE_BCM_MIPS4K_LNUX_TSKY_02 BROADCOM"
	
	TataSky-PACE-B7335
	------------------
		For only broadcom dongle: 
			run "./buildwifi_shared.sh MOROS PACE_BCM_MIPS4K_LNUX_TSKY_01 BROADCOM"
	
	GET KAON
	--------
		For only celeno dongle: 
			run "./buildwifi_shared.sh FUSIONOS KAON_BCM_MIPS4K_LNUX_GET_01 CELENO 1 1"
	
	GET ASTRO
	--------
		For only celeno dongle: 
			run "./buildwifi_shared.sh MOROS PACE_BCM_MIPS4K_LNUX_ASTRO_03 CELENO 3"
	
	STUBBED WIFI_HELPER
	-------------------
	run "./buildwifi_shared_stub.sh <PLATFORM_VOB_FOLDER_NAME> <NDS_PLATFORM>"
		Ex: "./buildwifi_shared_stub.sh MOROS PACE_BCM_MIPS4K_LNUX_TSKY_01"
	
	Evolution platform owners should use this Makefile.shared for generating the library. Generated library should be checked into the platform.
   
2. To compile the WiFi Helper as a shared library without using the NDS build system.
	run "make -f Makefile.celeno" - Build WIFI_HELPER for Celeno dongle
	run "make -f Makefile.opensssl" - Build WIFI_HELPER for for Broadcom dongle with WPS(OPENSSL)
	run "make -f Makefile.noopensssl" - Build WIFI_HELPER for Broadcom dongle without WPS(OPENSSL)
	run "make -f Makefile.stub" - Build stubbed WIFI_HELPER library