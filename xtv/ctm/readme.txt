The possible command line parameters are as following:
ant [-emacs -logger org.apache.tools.ant.NoBannerLogger]
-DXTVRoot.dir=<XTV root directory - full path to the 'nds' subdirectory>
-Dconfig=<name of configuration; BSKYB_HERMES_BROADCOM>
-DCompilersRoot.dir=<full path to the directory containing the compilers>
-DGBSBuild.dir=<full path to the EPG_Build subdirectory>
======================== Optional Parameters: ========================
[-Dcompile_mode=<Build mode (case insensitive):
    d - debug mode without usage of debug utilities,
    r (default) - release mode without usage of debug utilities,
[-Dfull=<true - rebuild | false (default) - incremental build>]
[The log level is controlled by ANT switches: -q (quiet), -v (verbose) or -d (debug)>]
[Use -logger org.apache.tools.ant.NoBannerLogger to suppress printing empty targets>]
