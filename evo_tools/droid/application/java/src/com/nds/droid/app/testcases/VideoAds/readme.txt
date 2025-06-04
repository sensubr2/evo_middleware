1.In Dynamiclite.c: Modify the function DL_GetResolution_Type(), return 1. This is because when run droid ram image, the BOX can not get correct resolution type, as Siyu said, will re-design this later.
2.In Nativenuittest.c change status = DROID_API_Execute_XTVTestSuite(testcase_id) to status = OK;
3.when you run testcase2 to play local assets, please copy the assets to /mnt/flash or you can config any docroot at /NDS/config/httpserver.cfg.--SERVER_DOCROOT_VALUE="/mnt/flash".           # Default docroot
4.when reboot STB can not record the sequence number. So case 7 can not run more than 1 sequence.
5.Droid 2.0 framework is necessary.
6.Projects\sctvzapper\box\Client.h   #define CLIENT_AD_CONTROL_APP_INFO       {"NDSDynamic", 1, 0x7D, 5}

