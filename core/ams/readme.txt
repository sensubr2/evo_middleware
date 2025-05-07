The possible command line parameters are as following:
ant [-emacs -logger org.apache.tools.ant.NoBannerLogger]
-DAMSRoot.dir=<Application root directory - full path>
-Dconfig=<name of configuration; DIRECTV_PVR_DSNH or DIRECTV_PVR_THOMSON>
-DTreeRoot.dir=<full path to the directory containing the tree>
======================== Optional Parameters: ========================
[-Dcompile_mode=<Build mode (case insensitive):
    d - debug mode without usage of debug utilities,
    r (default) - release mode without usage of debug utilities,
[-Dfull=<true - rebuild | false (default) - incremental build>]
[-DVersion=<version number for What.exe | default - Dev>]
[-DBuildConfig.dir=<full path to the Application Ant configuration - subdirectory *ant*
    (default - relative path from the EPG/Application root directory)>]
[The log level is controlled by ANT switches: -q (quiet), -v (verbose) or -d (debug)>]
[Use -logger org.apache.tools.ant.NoBannerLogger to suppress printing empty targets>]
