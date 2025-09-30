=================
    Overview
=================
xAppHelper Test Framework is Stand Alone Test Application used to test xapp_helper library interfaces with respective to a particular OTT Application.
This Test Framework is applicable for projects using Native xapp_helper library which interacts with NAB(Native Application Binder) to achieve these functionalities.
This Test Framework can be used as Pre-Validation before releasing the FOSH-xAppHelper Package, while integrating a new OTT Application on a new platform/project.
As in most cases, during this phase the actual OTT Application may be available so a Stub NAB Client library/ Stub target OTT Application is used in tandem to validate.

=================
 Build Procedure
=================
Once basic OTT Apps related project configuration are enabled in the given platform, the xAppHelper Test Framework, can be built by enabling XAPP_TEST_FRAMEWORK=on in the build command.
The xAppHelper Test Framework Application will be built while compiling CMAF process.

=================
 Preparing Image
=================
The xAppHelper Test Framework Application Executable (xAppHelperTestFramework) will be built and available at build/{TARGET}/CMAF/{BUILD_TYPE}/{NDS_PLATFORM}/fs/NDS/bin

------------
For Example:
------------
build/bnphykb1_IVP/CMAF/select/KAON_BCM_72180_AARCH64_LINUX_BEIN_01/fs/NDS/bin/

COPY the required binaries in the respective paths. Refer below Folder Structure shared.

NDS
 | ----- bin
 |        | -------- dbus-daemon
 |        | -------- dbus-launch
 |        | -------- xAppHelperTestFramework
 |        | -------- NDS_SCRIPT.sh
 |        |
 | ----- services
 |        | -------- nab.service
 |        | -------- dbus.service
 |        | -------- startup.target
 |        | -------- xapphelpertestfw.service
 |        |
 | ----- config
 |        | -------- dbus.cfg
 |        | -------- system.env
 |        |
 | ----- etc
 |        | -------- device.properties
 |        | -------- dbus-1
 |        |           | ------- session.conf
 |        |           | ------- system.conf
 |        |           | ------- system.d
 |        |           | ------- session.d
 |        |           | ------- tmp
 |        |           | ------- session-local.conf
 |        |
 | ----- lib
 |        | -------- libdbus-1.so
 |        | -------- libdbus-1.so.3
 |        | -------- libdbus-1.so.3.8.14
 |        | -------- libdbus-c++-1.so
 |        | -------- libdbus-c++-1.so.0
 |        | -------- libdbus-c++-1.so.0.0.0
 |        | -------- libexpat.so
 |        | -------- libexpat.so.1
 |        | -------- libexpat.so.1.6.6
 |        | -------- libciscosafec.so
 |        | -------- libciscosafec.so.4
 |        | -------- libciscosafec.so.4.0.1
 |        | -------- libxapp_helper.so
 |        | -------- libYouTubeLauncherInterface.so
 |        |
 | ---- apps
 |        | ------- nab
 |        |          | --------- lib
 |        |          |            | ------ libdbus-c++-1.so
 |        |          |            | ------ libdbus-c++-1.so.0
 |        |          |            | ------ libdbus-c++-1.so.0.0.0
 |        |          |            | ------ libdbus-1.so
 |        |          |            | ------ libdbus-1.so.3
 |        |          |            | ------ libdbus-1.so.3.8.14
 |        |          |
 |        |          | --------- config
 |        |          |            | ------ nab.cfg
 |        |          |
 |        |          | --------- bin
 |        |                       | ------ NAB
 |        |
 |        | ------- cobalt
 |        |          | --------- EpgSettings.ini

=================
 Running Image
=================
The sample NDS_SCRIPT file is available at code/cmaf_ib/AppFrameworkManager/libXappHelper/test/scripts/NDS_SCRIPT.sh for reference.
Modify the NDS_SCRIPT file as per required OTT Application.

=================
 Test Options
=================
Below are the list of the options available for xAppHelper Test Framework Application.

==============================================
==== XAPPHELPER YOUTUBE TEST App Options =====
==============================================
1 - Launch YouTube App
2 - Req State Change for YouTube App
3 - Send Keys to YouTube App Selected
4 - Reset YouTube App
5 - Send update Payload for YouTube App
6 - Modify Settings Data Selected
7 - Exit Test Framework
==============================================