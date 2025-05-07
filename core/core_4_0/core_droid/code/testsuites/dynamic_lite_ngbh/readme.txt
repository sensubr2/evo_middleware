All these test case are used for NGBH project(we only have tested them in SCTV project baseline, haven't tested in NGBH). under feature switch: FEATURE_NGBH_SUPPORT

------------ For test case 28001-28008:

1, Need some local changes before test:
(1)change function GetCriteriaFromContextExpression(MHC_BUILD\MHC_BuildTree\components\DynamicLite\code\src\dljsonconvert.c) from static to global.
(2)make the test cases avaliable by define macro TEST_DL_NGBH_STATIC_FUN.

------------ For test case 28009,28010:

1, Need some local changes before test:
(1)Hard code "f_dl_info.resolution_type = 1;" in DLAPIInitializeAdManager(MHC_BUILD\MHC_BuildTree\components\DynamicLite\code\src\dynamiclite.c)
As the prepared test_data are for HD, the resolution_type should be matched, otherwise the ads can't be find in metadate.
We need this hard code, because when call APIDavinci_SetInputResolution(DR_1280X720P) to set resolution, it will cause droid issue: droid screen shows out about 1s, then disappear, and test cases was stopped.

2, we need to copy the test data into /mnt/flash
(1)prepare these asserts, and copy them into test_data/ads folder(use the normal png/mpeg file will be ok, then renam them as below):
hd_banner_ad_tr1.png
hd_banner_ad_tr2.png
hd_Channel_number_AD_1.png
hd_guide_ad1.png
hd_guide_ad2.png
hd_mainmenu_adt_1.png
hd_Power_Up_ADs_1 .mpeg
hd_volume_ad_1.png

then copy test_data into NDS/bin before run ram image.

(2)remove the old data from STB flash
rm /mnt/flash/* -rf

(3)copy test data into /mnt/flash
cp test_data/* /mnt/flash/ -rf

(4)make sure the CMP and ADT file names are capital letters, otherwise they will not be find.
cp /mnt/flash/ads/cmp /mnt/flash/ads/CMP
cp /mnt/flash/ads/adt /mnt/flash/ads/ADT

(5)after test finished, json files will be generated in /mnt/flash/adv, copy them to usb, then check manually:
mkdir /NDS/bin/adv
cp /mnt/flash/adv/* /NDS/bin/adv


3, Need to do the manually check for:
(1)test case 28009: check the json file content, and the json contax
we can do more test for different scenario, like Chinese text if need, just replace the test_data.
(2)test case 28010: check the Splash screen display manually
we can do more test to check different mpeg file size, replace the mpeg file hd_Power_Up_ADs_1 .mpeg, 
we can do more test to check different mpeg file name length, replace the mpeg file, and change the file name in test_data/ads/adcatalog.bin.
e.g. for 99 bytes: 
a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a123.mpeg
105 bytes:
a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234.mpeg
127 bytes:
a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1234a1.mpeg