#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Spec;
use File::Basename;
use File::Path;
use File::Copy;
use File::Find;
use Cwd;
use Cwd 'realpath';
use Net::SMTP;
use Net::FTP;

use threads;
use threads::shared;

use Socket;
use IO::Handle;
use Fcntl qw(:flock);

my $TOOL_VERSION = "2.1.0";

# List of builds to do and deliver.
# Each entry contains a reference to a Hash that contains:
#   Key: "ProjectName",         Value: A string of the project name, as given with -project option.
#   Key: "ProjectConfig",       Value: A reference to a config Hash (same structure than a
#                                      Config.txt file).
#   Key: "LocalConfig",         Value: A reference to a local config Hash (same structure than a
#                                      local config file (-localconfig)).
#   Key: "Build",               Value: A reference to a build Hash (same structure than a
#                                      [BUILD] section of the builds config file).
#   Key: "Images",              Value: A reference to a list where each entry is an image
#                                      Hash (same structure than a [IMAGE BUILD] section of
#                                      the builds config file.
#   Key: "BuildResult",         Value: 1 if this build has succedded, 0 if it failed. This key does
#                                      not exists if the build has not been done or is running.
#   Key: "ImagesResults",       Value: A reference to a list of scalars containing the images results.
#                                      The array indices are the same than in the "Images" array. Array
#                                      values are 1 if the image generation has succedded, 0 if it failed,
#                                      undef if the image generation has not been done or is running.
#   Key: "BuildLogPathname",    Value: The log path+name of this build as returned by the builder. Not
#                                      defined until a builder return it.
#   Key: "ImagesLogsPathnames", Value: A reference to a list of strings containing the images logs path+name
#                                      as returned by the builders. The array indices are the same than in
#                                      the "Images" array. Each array value if undefined until a builder
#                                      return it.
my @BUILDS :shared = ();

# Hash table containing ref to the projects config file content.
#   Key  : Project name.
#   Value: Reference to a hash table containing the related config file content.
my %PROJECTS_CONFIG = ();

# Hash table containing ref to the projects local config files content.
#   Key  : Project name.
#   Value: Reference to a hash table containing the related local config file content.
my %LOCALS_CONFIG = ();

# Hash table containing ref to the projects mail recipients.
#   Key  : Project name.
#   Value: Reference to a hash table containing the related Mailing Lists content
#          (see GetMailRecipients()).
my %MAIL_RECIPIENTS = ();

# List containing the batch builds. Each value is a reference to a Hash containing
# a "BATCH BUILD xx" section content as found in the batch builds config file.
my @BATCH_BUILDS = ();

# List of references to a hash table that contains:
#   Key: "VOBRoot",       Value: Absolute path to the view root.
#   Key: "VOBType",       Value: "snapshot" or "dynamic".
#   Key: "ConfiguredFor", Value: Name of the project for which this view is currently configured
#                                for. Undefined if this view is not currently configured.
my @CC_VIEWS = ();

# List of references to a hash table that contains:
#   Key: "PID",      Value: Process id (result of fork()).
#   Key: "Index",    Value: Index (internal numerical identifier) of this Builder.
#   Key: "Socket",   Value: File Handle for communication from Parent to Child process.
#   Key: "Listener", Value: Thread id of the listener for this Builder.
my @BUILDERS = ();

# Global variables automatically filled during startup (do not edit)
# These are considered invariants during the whole life of the scripts.
my $PROJECT_NAME;
my $LOCAL_CFG_FILE;
my $BUILDS_CFG_FILE;
my $BATCH_BUILDS_CFG_FILE;
my $DELIVERY_VERSION;
my $LOCAL_BUILD_DIRNAME;
my $REPORT_PATH_FILE;
my $SUMMARY_PATH_FILE;
my $TEST_MODE         = 0;
my $NO_MAIL           = 0;
my $NO_FTP            = 0;
my $INFO_MODE         = 0;
my $DEBUG_MODE        = 0;
my $AUTO_MODE         = 0;
my $WAIT_REPORT_FILE  = 0;

# These globals variables usage is STRICTLY LIMITED to the scheduler functions,
# and are thread protected by the SCHEDULER_LOCK variable !
my $SCHEDULER_LOCK :shared = 0;
my $NEXT_BUILD_INDEX :shared;

# Global variables reserved for each Builder instance
# (must be initialized in the Builder entry function).
my $BUILDER_LOG_ID;
my $PARENT_SOCKET;
my $CURRENT_BUILD_INDEX;
my $CURRENT_IMAGE_INDEX;

# Internal variables.
my $GLOBAL_SOURCE_COPY;
my $GLOBAL_DEST_COPY;
my $CURRENT_GROUP_ID;

my $SCHEDULER_LOG_ID = "Scheduler";

my %CURRENT_PROJECT_CFG_CONTENT;
my %CURRENT_LOCAL_CFG_CONTENT;
my $CURRENT_PROJECT_NAME;


# --- Main entry ------------------------------------------------------------------------

CheckArgs();
CheckEnvironment();

# Display the tool header.
print(  "*****************************\n" );
printf( "** Starting deliver.pl V%s\n", $TOOL_VERSION );
print(  "*****************************\n" );

if ( defined($BATCH_BUILDS_CFG_FILE) ) {
    my $cfgRealPathName = realpath( $BATCH_BUILDS_CFG_FILE );

    # Get the CC views and Batch Builds from the -batchbuilds argument.
    ReadConfig( $cfgRealPathName, \&ProcessBatchBuildSectionContent );

    # Read each Batch Builds projects config file and Builds config file.
    foreach my $batchBuild (@BATCH_BUILDS) {
        my $projectName = $batchBuild->{"NAME"};
        my $cfgFilePathName;

        # Read the current Batch Build project config file.
        # Projects config are kept in a global hash: load them once per project.
        unless ( exists( $PROJECTS_CONFIG{$projectName} ) ) {
            undef( %CURRENT_PROJECT_CFG_CONTENT );
            $cfgFilePathName = File::Spec->catfile( $Bin, "config", $projectName, "Config.txt" );
            ReadConfig( $cfgFilePathName, \&ProcessCfgSectionContent );

            my %newPrjCfg :shared = %CURRENT_PROJECT_CFG_CONTENT;
            $PROJECTS_CONFIG{$projectName} = \%newPrjCfg;
        }

        # Read the current Batch Build local config file.
        # Locals config are kept in a global hash: load them once per project.
        unless ( exists( $LOCALS_CONFIG{$projectName} ) ) {
            if ( exists( $batchBuild->{"LOCAL_CONFIG"} ) ) {
                undef( %CURRENT_LOCAL_CFG_CONTENT );
                unless ( $cfgFilePathName = GetConfigFilePath( $projectName, $batchBuild->{"LOCAL_CONFIG"} ) ) {
                    die( "ERROR: Can't find the local configuration file \"$batchBuild->{\"LOCAL_CONFIG\"}\" !\n" );
                }
                ReadConfig( $cfgFilePathName, \&ProcessLocalCfgSectionContent );

                my %newLocalCfg :shared = %CURRENT_LOCAL_CFG_CONTENT;
                $LOCALS_CONFIG{$projectName} = \%newLocalCfg;
            }
            else {
                unless ( PopulateLocalCfgFromProjectCfg( $projectName ) ) {
                    die ( "ERROR: The project config file for ${projectName} seems to be of the new form, but no local config file is provided in the Batch Builds config file (key LOCAL_CONFIG) !\n" );
                }
            }
        }

        # Read the current Batch Build Builds config file.
        unless ( $cfgFilePathName = GetConfigFilePath( $projectName, $batchBuild->{"BUILDS"} ) ) {
            die( "ERROR: Can't find the builds configuration file \"$batchBuild->{\"BUILDS\"}\" !\n" );
        }
        $CURRENT_PROJECT_NAME = $projectName;
        ReadConfig( $cfgFilePathName, \&ProcessBuildSectionContent );
    }
}
else {
    my $cfgFilePathName;
    my $vobRoot;
    my %currentView = ();

    # Read the project config file from the -project argument.
    undef( %CURRENT_PROJECT_CFG_CONTENT );
    $cfgFilePathName = File::Spec->catfile( $Bin, "config", $PROJECT_NAME, "Config.txt" );
    ReadConfig( $cfgFilePathName, \&ProcessCfgSectionContent );

    my %newPrjCfg :shared = %CURRENT_PROJECT_CFG_CONTENT;
    $PROJECTS_CONFIG{$PROJECT_NAME} = \%newPrjCfg;

    # Read the local config file from the -localconfig argument.
    if ( $LOCAL_CFG_FILE ) {
        undef( %CURRENT_LOCAL_CFG_CONTENT );
        unless ( $cfgFilePathName = GetConfigFilePath( $PROJECT_NAME, $LOCAL_CFG_FILE ) ) {
            die( "ERROR: Can't find the local configuration file \"${LOCAL_CFG_FILE}\" !\n" );
        }
        ReadConfig( $cfgFilePathName, \&ProcessLocalCfgSectionContent );

        my %newLocalCfg :shared = %CURRENT_LOCAL_CFG_CONTENT;
        $LOCALS_CONFIG{$PROJECT_NAME} = \%newLocalCfg;
    }
    else {
        unless ( PopulateLocalCfgFromProjectCfg( $PROJECT_NAME ) ) {
            die ( "ERROR: The project config file seems to be of the new form, but no local config file is provided (-localconfig) !\n" );
        }
    }

    # Read the Builds config file from the -builds argument.
    unless ( $cfgFilePathName = GetConfigFilePath( $PROJECT_NAME, $BUILDS_CFG_FILE ) ) {
        die( "ERROR: Can't find the builds configuration file \"${BUILDS_CFG_FILE}\" !\n" );
    }
    $CURRENT_PROJECT_NAME = $PROJECT_NAME;
    ReadConfig( $cfgFilePathName, \&ProcessBuildSectionContent );

    # Get the cleartool command from any project config
    # (we take the one of the first Build for simplicity).
    my $ctCmd = $BUILDS[0]->{"LocalConfig"}->{"LOCAL HOST DEFINITION"}->{"CLEARTOOL"};

    # Use the current directory as a CC View.
    unless ( $vobRoot = GetVOBRoot($ctCmd) ) {
        die( "ERROR: Impossible to determine VOB Root !\n" );
    }

    $currentView{"VOBRoot"}       = $vobRoot;
    # Add this key to prevent view reconfiguration when not in Batch Builds mode.
    $currentView{"ConfiguredFor"} = $PROJECT_NAME;

    push( @CC_VIEWS, \%currentView );
}

# Determine the VOB Type of each CC View and check the VOB Root exists.
{
    # Get the cleartool command from any project config
    # (we take the one of the first Build for simplicity).
    my $ctCmd = $BUILDS[0]->{"LocalConfig"}->{"LOCAL HOST DEFINITION"}->{"CLEARTOOL"};

    foreach my $ccview (@CC_VIEWS) {
        my $vobRoot = $ccview->{"VOBRoot"};
        my $vobType;

        if ( -d $vobRoot ) {
            my $oldWD = cwd();
            unless ( chdir( $vobRoot ) ) {
                die( "ERROR: Impossible to change working dir to \"${vobRoot}\", (error: $!) !\n" );
            }
            unless ( $vobType = GetVOBType($ctCmd) ) {
                die( "ERROR: Impossible to get the VOB type of \"${vobRoot}\" !\n" );
            }
            chdir( $oldWD );
        }
        else {
            die( "ERROR: A view in batch builds config file does not exists (${vobRoot}) !\n" );
        }

        $ccview->{"VOBType"} = $vobType;
    }
}

print( "List of builds to do (in order of execution) :\n" );
foreach my $build (@BUILDS) {
    my $buildParams = $build->{"Build"};
    my $imagesList = $build->{"Images"};

    print( "  Build   : " . $buildParams->{"NAME"} . "\n" );

    foreach my $imageParams (@$imagesList) {
        print( "    Image : " . $imageParams->{"NAME"} . "\n" );
    }
}
print( "\n" );

unless ( $INFO_MODE ) {
    my $buildFailed = 0;
    my $blockingBuildFailed = 0;
    my $localBuildsLocks;
    my ($startTime, $endTime);

    $startTime = time();

    PrepareBuildsOutputBases();
    printf( "%s: Get the local builds locks for all projects...\n", GetLocalTimeStampString() );
    ($localBuildsLocks = LockLocalBuilds()) or die("\n");
    printf( "%s: Locks successfully optained !\n", GetLocalTimeStampString() );

    InitBuilders();
    ScheduleBuilds();

    printf( "%s: Main process now wait for builders to finish...\n", GetLocalTimeStampString() );
    WaitBuildersEnd();
    $endTime = time();
    printf( "%s: All builders finished !\n", GetLocalTimeStampString() );
    printf( "%s: The whole process took %s.\n", GetLocalTimeStampString(), GetElapsedTimeString( $startTime, $endTime ) );

    unless ( UnlockLocalBuilds( $localBuildsLocks ) ) {
        print( STDERR "WARNING: Not all local builds locks was released !\n" );
    }

    # Display the summary of the builds.
    print( "\nBuilds summary:\n" );
    foreach my $build (@BUILDS) {
        my $buildParams   = $build->{"Build"};
        my $buildResult   = $build->{"BuildResult"};
        my $imagesList    = $build->{"Images"};
        my $imagesResults = $build->{"ImagesResults"};
        my $buildStatus;

        # Update the failure status variables (will be used later).
        unless ( $buildResult ) {
            $buildFailed = 1;
            if ( lc($buildParams->{"BLOCKING_BUILD"}) eq "yes" ) {
                $blockingBuildFailed = 1;
            }
        }

        $buildStatus = defined($buildResult) ? ($buildResult ? "Ok" : "Failed") : "Not done";
        printf( "  %-47s: %s.\n", "Build " . $buildParams->{"NAME"}, $buildStatus );

        my $index = 0;
        foreach my $imageParams (@$imagesList) {
            my $imgResult = $imagesResults->[$index];

            # Update the failure status variables (will be used later).
            unless ( $imgResult ) {
                $buildFailed = 1;
                if ( lc($imageParams->{"BLOCKING_BUILD"}) eq "yes" ) {
                    $blockingBuildFailed = 1;
                }
            }

            $buildStatus = defined($imgResult) ? ($imgResult ? "Ok" : "Failed") : "Not done";
            printf( "    %-45s: %s.\n", "Image " . $imageParams->{"NAME"}, $buildStatus );
            $index++;
        }
    }
    print( "\n" );

    # Write the summary file if requested.
    if ( $SUMMARY_PATH_FILE ) {
        GenerateSummaryFile( $SUMMARY_PATH_FILE );
    }

    # Copy the report file to the repository.
    # If needed, wait for it to be ready.
    if ( $REPORT_PATH_FILE ) {
        if ( $WAIT_REPORT_FILE ) {
            WaitReportFile();
        }

        unless ( $TEST_MODE || $DEBUG_MODE ) {
            CopyFileToAllRepositories( $REPORT_PATH_FILE, "./" );
        }
    }

    # Close the repositories directories trees.
    unless ( $TEST_MODE || $DEBUG_MODE ) {
        CloseAllRepositories();
    }

    # Send the deliveries to FTP is needed.
    unless ( $NO_FTP || $TEST_MODE || $DEBUG_MODE ) {
        DeliverAllProjectsToFTP();
    }

    unless ( $NO_MAIL || $TEST_MODE || $DEBUG_MODE ) {
        # Load all mailing list contents to global %MAIL_RECIPIENTS.
        while ( my ($projectName,$projectConfig) = each(%PROJECTS_CONFIG) ) {
            my $mailSettings = $projectConfig->{"MAIL SETTINGS"};
            my $mailCfgFilePathName;
            my $mailRecipients;

            unless ( defined($mailSettings) ) {
                printf( STDERR "WARNING: No mail configuration for project %s, will not send mail for it.\n", $projectName );
                next;
            }

            # Build the mail config file name.
            $mailCfgFilePathName = File::Spec->catfile( $Bin, "config", $projectName, $mailSettings->{"MAILING_LISTS_FILENAME"} );

            # Get the mail recipients from the config file and add it to %MAIL_RECIPIENTS.
            if ( $mailRecipients = GetMailRecipients( $mailCfgFilePathName ) ) {
                $MAIL_RECIPIENTS{$projectName} = $mailRecipients;
            }
        }

        # Send notification mails to each project for end of delivery.
        while ( my ($projectName,$projectConfig) = each(%PROJECTS_CONFIG) ) {
            if ( exists($MAIL_RECIPIENTS{$projectName}) ) {
                printf( "Send notification mail to project %s...\n", $projectName );
                unless ( SendNotificationMail( $projectName, $MAIL_RECIPIENTS{$projectName} ) ) {
                    printf( STDERR "ERROR: Error while sending notification mail to project %s...\n", $projectName );
                }
            }
        }
    }

    # If a build failed, send a maintenance mail (in auto mode only).
    # Send only for projects that fails.
    if ( $buildFailed && $AUTO_MODE && ! $TEST_MODE && ! $NO_MAIL && ! $DEBUG_MODE ) {
        while ( my ($projectName,$projectConfig) = each(%PROJECTS_CONFIG) ) {
            my $mailSettings = $projectConfig->{"MAIL SETTINGS"};

            if ( defined($mailSettings) && exists($MAIL_RECIPIENTS{$projectName}) && IsProjectFailed($projectName) ) {
                my $subject = $mailSettings->{"SUBJECT_DAILY_BUILD_ERROR"};
                $subject =~ s/{VERSION}/${DELIVERY_VERSION}/g;

                printf( "Send maintenance mail to project %s...\n", $projectName );
                unless ( SendMaintenanceMail( $projectName, $MAIL_RECIPIENTS{$projectName}, $subject, \&MailContentBuildFailed ) ) {
                    printf( STDERR "ERROR: Error while sending maintenance mail to project %s...\n", $projectName );
                }
            }
        }
    }

    exit( $blockingBuildFailed ? 1 : 0 );
}

# --- End main entry --------------------------------------------------------------------

sub CheckArgs {
    # Parse each arguments to extract and manage options.
    while ( @ARGV > 0 ) {
        my $arg = $ARGV[0];

        if ( $arg =~ /^-.*/ ) {
            if ( $arg eq "-project" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    unless( defined($BATCH_BUILDS_CFG_FILE) ) {
                        $PROJECT_NAME = $ARGV[0];
                    }
                }
                else {
                    die( "ERROR: Missing project name after -project argument !\n" );
                }
            }
            elsif ( $arg eq "-localconfig" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    unless( defined($BATCH_BUILDS_CFG_FILE) ) {
                        $LOCAL_CFG_FILE = $ARGV[0];
                    }
                }
                else {
                    die( "ERROR: Missing configuration file name after -localconfig argument !\n" );
                }
            }
            elsif ( $arg eq "-builds" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    unless( defined($BATCH_BUILDS_CFG_FILE) ) {
                        $BUILDS_CFG_FILE = $ARGV[0];
                    }
                }
                else {
                    die( "ERROR: Missing configuration file name after -builds argument !\n" );
                }
            }
            elsif ( $arg eq "-batchbuilds" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    undef( $PROJECT_NAME );
                    undef( $LOCAL_CFG_FILE );
                    undef( $BUILDS_CFG_FILE );
                    $BATCH_BUILDS_CFG_FILE = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing configuration file name after -batchbuilds argument !\n" );
                }
            }
            elsif ( $arg eq "-help" ) {
                PrintUsage();
                exit;
            }
            elsif ( $arg eq "-info" ) {
                $INFO_MODE = 1;
            }
            elsif ( $arg eq "-debug" ) {
                $DEBUG_MODE = 1;
            }
            elsif ( $arg eq "-auto" ) {
                $AUTO_MODE = 1;
            }
            elsif ( $arg eq "-test" ) {
                $TEST_MODE = 1;
            }
            elsif ( $arg eq "-nomail" ) {
                $NO_MAIL = 1;
            }
            elsif ( $arg eq "-noftp" ) {
                $NO_FTP = 1;
            }
            elsif ( $arg eq "-report" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $REPORT_PATH_FILE = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing report file name after -report argument !\n" );
                }
            }
            elsif ( $arg eq "-waitreport" ) {
                $WAIT_REPORT_FILE = 1;
            }
            elsif ( $arg eq "-summaryfile" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $SUMMARY_PATH_FILE = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing file name after -summaryfile argument !\n" );
                }
            }
            else {
                die( "ERROR: Unknown argument \"$arg\" !\n" );
            }
        }
        else {
            if ( @ARGV == 1 ) {
                $DELIVERY_VERSION = $arg;
            }
            else {
                die( "ERROR: Arguments malformed !\n" );
            }
        }

        shift @ARGV;
    }

    # Check mandatory arguments.
    unless ( $BATCH_BUILDS_CFG_FILE ) {
        unless ( $PROJECT_NAME ) {
            die( "ERROR: No project provided !\n" );
        }

        unless ( $BUILDS_CFG_FILE ) {
            die( "ERROR: No builds definition provided !\n" );
        }
    }

    unless ( $DELIVERY_VERSION ) {
        die( "ERROR: No delivery version provided !\n" );
    }
}


sub PrintUsage {
    printf( "\n  delivery.pl V%s\n\n", $TOOL_VERSION );
    print(  "  Usage:\n" );
    print(  "    delivery.pl -project <project> [-localconfig <config cfg>] -builds <builds cfg>\n" );
    print(  "                [-batchbuilds <batch cfg>] [-help] [-info] [-debug] [-auto] [-test] [-nomail]\n" );
    print(  "                [-noftp] [-report <report file>] [-waitreport] [-summaryfile <file>] <version>\n\n" );
    print(  "      -project <project>         The project name to find configuration.\n" );
    print(  "      -localconfig <config cfg>  The configuration file containing definitions relative to the.\n" );
    print(  "                                 host executing the script. This argument takes a file name in\n" );
    print(  "                                 the configuration directory or a full path to the file.\n" );
    print(  "      -builds <builds cfg>       The configuration file containing the builds definitions.\n" );
    print(  "                                 It is just a filename inside the project configuration directory.\n" );
    print(  "      -batchbuilds <batch cfg>   The configuration file containing the batch builds definitions.\n" );
    print(  "                                 This argument take a full path. If this argument exists, -project\n" );
    print(  "                                 and -builds are ignored.\n" );
    print(  "      -help                      Display the script usage, do nothing else.\n" );
    print(  "      -info                      Display the list of builds to do, but don't do any job.\n" );
    print(  "      -debug                     Debug mode: don't execute any compilation, any Clearcase command,\n" );
    print(  "                                 don't copy anything or deliver anything. The local directories\n" );
    print(  "                                 WILL be created, locked and cleaned. Display traces in places of\n" );
    print(  "                                 the non executed actions.\n" );
    print(  "      -auto                      Suppress all interactivity and make automatic choices.\n" );
    print(  "      -test                      Compile each target, but do not copy the results to the repository.\n" );
    print(  "                                 The script return code express the success or failure of the whole\n" );
    print(  "                                 builds. The builds status are printed at the end as usual, and you\n" );
    print(  "                                 can also use the -summaryfile option to get a parsable summary.\n" );
    print(  "      -nomail                    Do not send any mail (no maintenance mail also).\n" );
    print(  "      -noftp                     Do not upload any FTP (whatever configured in the config file).\n" );
    print(  "      -report <report file>      Copy the given delivery report to the repository (unless if -test\n" );
    print(  "                                 is specified).\n" );
    print(  "      -waitreport                If a report file is given with the -report option, don't check its\n" );
    print(  "                                 existence at startup, perform the builds, and wait the report is\n" );
    print(  "                                 ready before sending the mail.\n" );
    print(  "      -summaryfile <file>        A file path and name where to store the build summary in a easily\n" );
    print(  "                                 parsable form.\n" );
    print(  "      <version>                  Delivery version (for example: D29.0.83.9).\n\n" );
}


sub CheckEnvironment {
    my $localBase;

    # If a report file was given and -waitreport option not activated,
    # is the report file exists ?
    if ( ! $WAIT_REPORT_FILE && $REPORT_PATH_FILE && ! -f $REPORT_PATH_FILE ) {
        die "ERROR: The given report file \"$REPORT_PATH_FILE\" does not exists !\n";
    }

    # Choose the local dir name base depending on the test mode.
    if ( $TEST_MODE ) {
        $localBase = "testBuild_";
    }
    else {
        $localBase = "deliveryBuild_";
    }

    # Set the Build Directory path (based on the local dir name base and the user).
    if ( exists $ENV{"USER"} ) {
        $LOCAL_BUILD_DIRNAME = $localBase . $ENV{"USER"};
    }
    else {
        $LOCAL_BUILD_DIRNAME = $localBase . "default";
    }
}


sub GetConfigFilePath {
    my ($projectName, $cfgFile) = @_;
    my $realCfgFilePath;
    my $tmpFilePathName;

    $tmpFilePathName = realpath( $cfgFile );
    if ( -f $tmpFilePathName ) {
        $realCfgFilePath = $tmpFilePathName;
    }
    else {
        $tmpFilePathName = realpath( File::Spec->catfile( $Bin, "config", $projectName, $cfgFile ) );
        if ( -f $tmpFilePathName ) {
            $realCfgFilePath = $tmpFilePathName;
        }
    }

    return $realCfgFilePath;
}


sub ReadConfig {
    my ($configPathName, $sectionProcessingCallback) = @_;
    my $sectionName;
    my %sectionContent = ();

    open( MYFILE, "<$configPathName" ) or
        die( "ERROR: Can't open the configuration file \"$configPathName\"!\n" );

    while ( my $line = <MYFILE> ) {
        chomp( $line );
        unless ( $line =~ /^\s*$/ || $line =~ /^#.*$/ ) {
            if ( $line =~ /^\[(.*)\]/ ) {
                if ( $sectionName ) {
                    &$sectionProcessingCallback( $sectionName, \%sectionContent );
                }
                $sectionName = $1;
                %sectionContent = ();
            }
            elsif ( $line =~ /^\s*(\S+)\s*=\s*\"(.*)\"\s*$/ )  {
                $sectionContent{$1} = $2;
            }
            elsif ( $line =~ /^\s*(\S+)\s*=\s*(\S+)\s*$/ )  {
                $sectionContent{$1} = $2;
            }
            else {
                die( "ERROR: Syntax error in the configuration file, line $. !\n" );
            }
        }
    }

    if ( $sectionName ) {
        &$sectionProcessingCallback( $sectionName, \%sectionContent );
    }

    close( MYFILE );
}


sub ProcessBatchBuildSectionContent {
    my ($sectionName, $sectionContent) = @_;

    if ( $sectionName eq "CC BUILD VIEWS" ) {
        foreach my $key (sort( keys(%$sectionContent) )) {
            if ( $key =~ /^VIEW_\d+$/ ) {
                my %newView = ();

                $newView{"VOBRoot"} = $sectionContent->{$key};
                # TODO: Make a minimum of checking here, because nothing
                #       garanty that there is not an error in the cfg file,
                #       and that the given path is really a VOB...

                push( @CC_VIEWS, \%newView );
            }
        }
    }
    elsif ( $sectionName =~ /^BATCH BUILD \d+$/ ) {

        unless( $sectionContent->{"NAME"} ) {
            die( "ERROR: No NAME specified in ${sectionName} section of project config file !\n" );
        }
        unless( $sectionContent->{"BUILDS"} ) {
            die( "ERROR: No BUILDS specified in ${sectionName} section of project config file !\n" );
        }

        my %newBatchBuild = %$sectionContent;
        push( @BATCH_BUILDS, \%newBatchBuild );
    }
}


sub ProcessCfgSectionContent {
    my ($sectionName, $sectionContent) = @_;

    # Check mandatory keys existence.
    if ( $sectionName eq "PROJECT DEFINITION" ) {

        unless ( $sectionContent->{"VOB_BUILD_ROOT"} ) {
            die( "ERROR: No VOB_BUILD_ROOT specified in ${sectionName} section of project config file !\n" );
        }

    }
    elsif ( $sectionName eq "MAIL SERVICES" ) {

        unless ( $sectionContent->{"SMTP_SERVER"} ) {
            die( "ERROR: No SMTP_SERVER specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"SMTP_DOMAIN"} ) {
            die( "ERROR: No SMTP_DOMAIN specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"MAILING_LISTS_FILENAME"} ) {
            die( "ERROR: No MAILING_LISTS_FILENAME specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"MAILING_REPLYTO"} ) {
            die( "ERROR: No MAILING_REPLYTO specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"SUBJECT_STANDARD_RELEASE"} ) {
            die( "ERROR: No SUBJECT_STANDARD_RELEASE specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"SUBJECT_MAINTENANCE_RELEASE"} ) {
            die( "ERROR: No SUBJECT_MAINTENANCE_RELEASE specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"SUBJECT_DAILY_BUILD_ERROR"} ) {
            die( "ERROR: No SUBJECT_DAILY_BUILD_ERROR specified in ${sectionName} section of project config file !\n" );
        }
    }
    elsif ( $sectionName eq "FTP SERVICES" ) {
        # Note: the FTP SERVICES section is optionnal, but if provided,
        #       all these keys are mandatory.
        unless ( $sectionContent->{"SERVER"} ) {
            die( "ERROR: No SERVER specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"PORT"} ) {
            die( "ERROR: No PORT specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"LOGIN"} ) {
            die( "ERROR: No LOGIN specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"PASSWORD"} ) {
            die( "ERROR: No PASSWORD specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"ROOTPATH"} ) {
            die( "ERROR: No ROOTPATH specified in ${sectionName} section of project config file !\n" );
        }
    }

    # Add the current section content to the global current project config hash.
    my %newSection :shared = %$sectionContent; # Copy the Hash content, because sectionContent is reused.
    $CURRENT_PROJECT_CFG_CONTENT{$sectionName} = \%newSection;
}


sub ProcessLocalCfgSectionContent {
    my ($sectionName, $sectionContent) = @_;

    # Check mandatory keys existence.
    if ( $sectionName eq "PROJECT DEFINITION" ) {

        unless ( $sectionContent->{"REPOSITORY_BASE"} ) {
            die( "ERROR: No REPOSITORY_BASE specified in ${sectionName} section of project config file !\n" );
        }
        unless ( -d $sectionContent->{"REPOSITORY_BASE"} ) {
            my $dir = $sectionContent->{"REPOSITORY_BASE"};
            die( "ERROR: Repository base \"${dir}\" does not exists or is not a directory !\n" );
        }

        unless ( $sectionContent->{"LOGS_BASE"} ) {
            die( "ERROR: No LOGS_BASE specified in ${sectionName} section of project config filee !\n" );
        }
        unless ( -d $sectionContent->{"LOGS_BASE"} ) {
            my $dir = $sectionContent->{"LOGS_BASE"};
            die( "ERROR: Logs repository base \"${dir}\" does not exists or is not a directory !\n" );
        }

        unless ( $sectionContent->{"DELIVERY_GROUP"} ) {
            die( "ERROR: No DELIVERY_GROUP specified in ${sectionName} section of project config file !\n" );
        }

        unless ( $sectionContent->{"CLEARTOOL"} ) {
            die( "ERROR: No CLEARTOOL specified in ${sectionName} section of project config file !\n" );
        }
        unless ( -e $sectionContent->{"CLEARTOOL"} ) {
            my $ct = $sectionContent->{"CLEARTOOL"};
            die( "ERROR: Cleartool command \"${ct}\" does not exists !\n" );
        }

        unless ( $sectionContent->{"LOCAL_BUILD_BASE"} ) {
            die( "ERROR: No LOCAL_BUILD_BASE specified in ${sectionName} section of project config file !\n" );
        }
        unless ( -d $sectionContent->{"LOCAL_BUILD_BASE"} ) {
            my $dir = $sectionContent->{"LOCAL_BUILD_BASE"};
            die( "ERROR: Local build directory \"${dir}\" does not exists or is not a directory !\n" );
        }
    }

    # Add the current section content to the global current project config hash.
    my %newSection :shared = %$sectionContent; # Copy the Hash content, because sectionContent is reused.
    $CURRENT_LOCAL_CFG_CONTENT{$sectionName} = \%newSection;
}


sub ProcessBuildSectionContent {
    my ($sectionName, $sectionContent) = @_;

    if ( $sectionName eq "BUILD" ) {
        my %newBuild :shared;

        # Check existence of mandatory keys.
        unless ( exists $sectionContent->{"NAME"}              &&
                 exists $sectionContent->{"PLATFORM"}          &&
                 exists $sectionContent->{"MAKE_CMD"}          &&
                 exists $sectionContent->{"OUTPUT_ROOT_PATH"}  &&
                 exists $sectionContent->{"OUTPUT_FS_PATH"}    &&
                 exists $sectionContent->{"DELIVER_BASE_NAME"} ) {
            die( "ERROR: At least a mandatory field does not exists in the BUILD section \"" . $sectionContent->{"NAME"} . "\" !\n" );
        }

        # For each optionnal key, if it is not existing, create it with a default value.
        if ( !exists $sectionContent->{"BLOCKING_BUILD"} ) {
            $sectionContent->{"BLOCKING_BUILD"} = "Yes";
        }

        # Add the build to the list.
        my %buildParams :shared = %$sectionContent; # Copy the Hash content, because sectionContent is reused.
        my @imagesList :shared = ();
        my @imagesRsltList :shared = ();
        my @imagesLogsList :shared = ();
        $newBuild{"ProjectName"}         = $CURRENT_PROJECT_NAME;
        $newBuild{"ProjectConfig"}       = $PROJECTS_CONFIG{$CURRENT_PROJECT_NAME};
        $newBuild{"LocalConfig"}         = $LOCALS_CONFIG{$CURRENT_PROJECT_NAME};
        $newBuild{"Build"}               = \%buildParams;
        $newBuild{"Images"}              = \@imagesList;
        $newBuild{"ImagesResults"}       = \@imagesRsltList;
        $newBuild{"ImagesLogsPathnames"} = \@imagesLogsList;
        push( @BUILDS, \%newBuild );
    }
    elsif ( $sectionName eq "IMAGE BUILD" ) {
        my $lastBuildRef = $BUILDS[-1];
        my $imagesList = $lastBuildRef->{"Images"};

        if ( $lastBuildRef ) {
            # Check existence of mandatory keys.
            unless ( exists $sectionContent->{"NAME"}     &&
                     exists $sectionContent->{"MAKE_CMD"} &&
                     exists $sectionContent->{"DELIVER_BASE_NAME"} ) {
                die( "ERROR: At least a mandatory field does not exists in a BUILD section !\n" );
            }

            # For each optionnal key, if it is not existing, create it with a default value.
            if ( !exists $sectionContent->{"BLOCKING_BUILD"} ) {
                $sectionContent->{"BLOCKING_BUILD"} = "Yes";
            }

            # Add the image build to the last build of the build list.
            my %imageParams :shared = %$sectionContent; # Copy the Hash content, because sectionContent is reused.
            push( @$imagesList, \%imageParams );
        }
        else {
            die( "ERROR: IMAGE BUILD section without relevant BUILD in the configuration file !\n" );
        }
    }
}


sub PopulateLocalCfgFromProjectCfg
{
    my ($projectName) = @_;
    my $result = 1;
    my $projectCfg = $PROJECTS_CONFIG{$projectName};
    my %localCfg :shared = ();
    my $errorString = "ERROR: No %s specified in %s section of project config file and no local config file provided !\n";

    while ( my ($sectionName, $section) = each %$projectCfg ) {
        if ( $sectionName eq "PROJECT DEFINITION" ) {
            my %localSection :shared = ();

            if ( exists( $section->{"REPOSITORY_BASE"} ) ) {
                $localSection{"REPOSITORY_BASE"} = $section->{"REPOSITORY_BASE"};
            }
            else {
                printf( STDERR $errorString, "REPOSITORY_BASE", ${sectionName} );
                $result = 0;
            }

            if ( exists( $section->{"LOGS_BASE"} ) ) {
                $localSection{"LOGS_BASE"} = $section->{"LOGS_BASE"};
            }
            else {
                printf( STDERR $errorString, "LOGS_BASE", ${sectionName} );
                $result = 0;
            }

            if ( exists( $section->{"DELIVERY_GROUP"} ) ) {
                $localSection{"DELIVERY_GROUP"} = $section->{"DELIVERY_GROUP"};
            }
            else {
                printf( STDERR $errorString, "DELIVERY_GROUP", ${sectionName} );
                $result = 0;
            }

            if ( exists( $section->{"CLEARTOOL"} ) ) {
                $localSection{"CLEARTOOL"} = $section->{"CLEARTOOL"};
            }
            else {
                printf( STDERR $errorString, "CLEARTOOL", ${sectionName} );
                $result = 0;
            }

            if ( exists( $section->{"LOCAL_BUILD_BASE"} ) ) {
                $localSection{"LOCAL_BUILD_BASE"} = $section->{"LOCAL_BUILD_BASE"};
            }
            else {
                printf( STDERR $errorString, "LOCAL_BUILD_BASE", ${sectionName} );
                $result = 0;
            }

            $localCfg{"LOCAL HOST DEFINITION"} = \%localSection;
        }
        elsif ( $sectionName eq "MAIL SERVICES" ) {
            my %localSection :shared = ();

            if ( exists( $section->{"SMTP_SERVER"} ) ) {
                $localSection{"SMTP_SERVER"} = $section->{"SMTP_SERVER"};
            }
            else {
                printf( STDERR $errorString, "SMTP_SERVER", ${sectionName} );
                $result = 0;
            }


            if ( exists( $section->{"SMTP_DOMAIN"} ) ) {
                $localSection{"SMTP_DOMAIN"} = $section->{"SMTP_DOMAIN"};
            }
            else {
                printf( STDERR $errorString, "SMTP_DOMAIN", ${sectionName} );
                $result = 0;
            }

            $localCfg{"MAIL SERVICES"} = \%localSection;

            # In new config file, [MAIL SERVICES] as been renamed to [MAIL SETTINGS].
            # So in case of old config file format, copy the section content to [MAIL SETTINGS]
            # and remove [MAIL SERVICES].
            $projectCfg->{"MAIL SETTINGS"} = $section;
            delete( $projectCfg->{"MAIL SERVICES"} );
        }
        elsif ( $sectionName eq "FTP SERVICES" ) {
            my %localSection :shared = ();

            if ( exists( $section->{"SERVER"} ) ) {
                $localSection{"SERVER"} = $section->{"SERVER"};
            }
            else {
                printf( STDERR $errorString, "SERVER", ${sectionName} );
                $result = 0;
            }


            if ( exists( $section->{"PORT"} ) ) {
                $localSection{"PORT"} = $section->{"PORT"};
            }
            else {
                printf( STDERR $errorString, "PORT", ${sectionName} );
                $result = 0;
            }

            if ( exists( $section->{"LOGIN"} ) ) {
                $localSection{"LOGIN"} = $section->{"LOGIN"};
            }
            else {
                printf( STDERR $errorString, "LOGIN", ${sectionName} );
                $result = 0;
            }

            if ( exists( $section->{"PASSWORD"} ) ) {
                $localSection{"PASSWORD"} = $section->{"PASSWORD"};
            }
            else {
                printf( STDERR $errorString, "PASSWORD", ${sectionName} );
                $result = 0;
            }

            if ( exists( $section->{"ROOTPATH"} ) ) {
                $localSection{"ROOTPATH"} = $section->{"ROOTPATH"};
            }
            else {
                printf( STDERR $errorString, "ROOTPATH", ${sectionName} );
                $result = 0;
            }

            $localCfg{"FTP SERVICES"} = \%localSection;
        }
    }

    $LOCALS_CONFIG{$projectName} = \%localCfg;
    return $result;
}


sub GetMailRecipients {
    my ($cfgPathName) = @_;
    my $currentList;
    my (@toList, @bccList, @emergencyList);
    my %mailRecipients;
    my $fh;

    unless ( open( $fh, "<$cfgPathName" ) ) {
        printf( STDERR "ERROR: Can't open the mailing list file \"%s\"!\n", $cfgPathName );
        return undef;
    }

    while ( my $line = <$fh> ) {
        chomp( $line );
        unless ( $line =~ /^\s*$/ || $line =~ /^#.*$/ ) {
            if ( $line =~ /\[STD_TO_MAILING_LIST\]/ ) {
                $currentList = \@toList;
            }
            elsif ( $line =~ /\[STD_BCC_MAILING_LIST\]/ ) {
                $currentList = \@bccList;
            }
            elsif ( $line =~ /\[EMERGENCY_MAILING_LIST\]/ ) {
                $currentList = \@emergencyList;
            }
            elsif ( $line =~ /\[.*\]/ ) {
                printf( STDERR "ERROR: Unkown mailing lists file section, line %d !\n", $. );
                return undef;
            }
            elsif ( $line =~ /^\s*(\S+)\s*$/ )  {
                push( @$currentList, $1 );
            }
            else {
                printf( STDERR "ERROR: Syntax error in the mailing lists file, line %d !\n", $. );
                return undef;
            }
        }
    }

    $mailRecipients{"To"}        = \@toList;
    $mailRecipients{"Bcc"}       = \@bccList;
    $mailRecipients{"Emergency"} = \@emergencyList;

    close( $fh );
    return \%mailRecipients;
}


sub GetVOBType {
    my ($ctCmd) = @_;
    my @vobProperties = `${ctCmd} lsview -cview -prop -full 2>&1`;
    my $vobType;

    # Search the VOB type in the Clearcase properties of the current view.
    foreach my $ctline (@vobProperties) {
        if ( $ctline =~ /^Properties:\s+(.*)$/ ) {
            my @props = split( /\s+/, $1 );
            foreach my $prop (@props) {
                if ( $prop eq "snapshot" ) {
                    $vobType = "snapshot";
                    last;
                }
                elsif ( $prop eq "dynamic" ) {
                    $vobType = "dynamic";
                    last;
                }
            }
            last;
        }
    }

    # Return the result.
    return $vobType;
}


sub GetVOBRoot {
    my ($ctCmd) = @_;
    my $vobType;
    my $vobRoot;

    # First: get the VOB type (snapshot or dynamic).    
    unless ( $vobType = GetVOBType($ctCmd) ) {
        return undef;
    }

    # Then get the VOB root depending on the VOB type.
    if ( $vobType eq "snapshot" ) {
        $vobRoot = GetSnapshotVOBRoot($ctCmd);
    }
    else {
        $vobRoot = "/vobs";
    }

    # Return the result.
    return $vobRoot;
}


sub GetSnapshotVOBRoot {
    my ($ctCmd) = @_;
    my $workingDir;
    my ($vobRoot, $tmpVobRoot);
    my ($cmd, @cmdResult);
    my $viewWD;
    my (@dirs, @vobDirs);

    # Get the canonized working directory.
    $workingDir = cwd();
    $workingDir = realpath( $workingDir );

    # Get the Clearcase working view information.
    $cmd = "${ctCmd} pwv";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the Clearcase working view information !\n" );
        return undef;
    }

    # Extract the view working directory in the view information.
    foreach my $line (@cmdResult) {
        chomp( $line );
        if ( $line =~ /^Working directory view:\s+(.*)$/ ) {
            $viewWD = $1;
        }
    }

    # Build the view root path from the working directory:
    # Parse the working directory path to found a .view.dat file.
    # If found, store it on a temporary place and verify if it is
    # in the view working directory as returned by Clearcase. If yes,
    # consider we found the real root. Otherwise, continue until a
    # couple .view.dat / matching working dir is found.
    # At the end, if we found a .view.dat file but no match with the
    # view working directory, we keep the last path containing a
    # .view.dat file. This is not ideal, but correspond to some exotic
    # configurations already found...
    @dirs = File::Spec->splitdir( $workingDir );
    @vobDirs = ();
    foreach my $dir (@dirs) {
        my $viewDatFile;

        push( @vobDirs, $dir );
        $viewDatFile = File::Spec->catfile( @vobDirs, ".view.dat" );
        if ( -f $viewDatFile ) {
            $tmpVobRoot = File::Spec->catdir( @vobDirs, "vobs" );
            if ( $dir eq $viewWD ) {
                $vobRoot = $tmpVobRoot;
                last;
            }
        }
    }

    unless ( $vobRoot ) {
        $vobRoot = $tmpVobRoot;
        print( STDERR "WARNING: Exotic snapshot view, view root determined on a non reliable basis...\n" );
    }

    # Return the result.
    return $vobRoot;
}


sub GetElapsedTimeString {
    my ($starttime, $endtime) = @_;
    my ($hours, $minutes, $seconds);
    my $timediff;

    $timediff = $endtime - $starttime;

    $hours = int($timediff / 3600);
    $timediff -= $hours * 3600;
    $minutes = int($timediff / 60);
    $timediff -= $minutes * 60;
    $seconds = $timediff;

    return sprintf( "%02d:%02d:%02d", $hours, $minutes, $seconds );
}


sub PrepareBuildsOutputBases {
    my %localBuildBases = ();

    # For each project, prepare its Build Output base.
    # Do it once per unique directory (hence the hash table...).
    while ( my ($projectName,$localConfig) = each(%LOCALS_CONFIG) ) {
        my $localBuildBase = $localConfig->{"LOCAL HOST DEFINITION"}->{"LOCAL_BUILD_BASE"};

        unless ( exists($localBuildBases{$localBuildBase}) ) {
            PrepareProjectBuildOutputBase( $localBuildBase, $projectName, 0 );
            $localBuildBases{$localBuildBase} = 1;
        }
    }
}


sub PrepareProjectBuildOutputBase {
    my ($localBuildBase,$projectName,$cleanupBase) = @_;
    my $localBuildLock;
    my $localBaseDir;

    # Build the build base directory name.
    $localBaseDir = File::Spec->catdir( $localBuildBase, $LOCAL_BUILD_DIRNAME );

    # Check if the Local Build Directory path exists, ask the user if he want to reuse it.
    if ( -d $localBaseDir ) {
        if ( $cleanupBase ) {
            my $userAnswer;
            my $questionLoop = 1;

            if ( $AUTO_MODE ) {
                DeleteLocalBuild( $localBaseDir );
            }
            else {
                while ( $questionLoop ) {
                    print( "The local build directory already exists ! Do you want to reuse it ? (y/n) " );
                    $userAnswer = <>;
                    chomp( $userAnswer );
                    if ( $userAnswer eq "y" ) {
                        print( "The local build directory will be reused from a previous build.\n" );
                        $questionLoop = 0;
                    }
                    elsif ( $userAnswer eq "n" ) {
                        DeleteLocalBuild( $localBaseDir );
                        $questionLoop = 0;
                    }
                }
            }
        }
    }
    # If it does not exists, create it.
    else {
        unless ( mkdir($localBaseDir) ) {
            die( "ERROR : Can't create the Local Build Directory \"%s\" !\n", $localBaseDir );
        }
        chmod( 0755, $localBaseDir );
    }
}


sub LockLocalBuilds {
    my %locks = ();

    # Lock the local builds of each project.
    while ( my ($projectName,$projectConfig) = each(%PROJECTS_CONFIG) ) {
        my $localBuildBase = $LOCALS_CONFIG{$projectName}->{"LOCAL HOST DEFINITION"}->{"LOCAL_BUILD_BASE"};
        my $stream = $projectConfig->{"PROJECT DEFINITION"}->{"CC_STREAM"};
        my $hashKey = $localBuildBase . "_" . $stream;

        # Don't multi-lock the same local build (hence the choice of the hash key...).
        unless ( exists($locks{$hashKey}) ) {
            my $lockDir = File::Spec->catdir( $localBuildBase, $LOCAL_BUILD_DIRNAME );
            my $lockFileName = File::Spec->catfile( $lockDir, $stream . ".lock" );
            my $lockHandle;

            # If the local build dir does not exists, create it.
            unless ( -d $lockDir ) {
                unless( mkdir($lockDir) ) {
                    printf( STDERR "ERROR: Can't create local build directory \"%s\" ! (Cause: %s)\n",
                        $lockDir, $! );
                    return undef;
                }
            }
            chmod( 0755, $lockDir );

            # Create the lock file for this local build (if it already exists, keep it as is).
            unless( open( $lockHandle, '>>', $lockFileName ) ) {
                printf( STDERR "ERROR: Can't open the lock file \"%s\" ! (Cause: %s)\n",
                    $lockFileName, $! );
                return undef;
            }

            # Get an exclusive lock on the lock file.
            # If somebody already own the lock, this is the blocking point.
            unless( flock( $lockHandle, LOCK_EX ) ) {
                printf( STDERR "ERROR: Can't get lock on file \"%s\" ! (Cause: %s)\n",
                    $lockFileName, $! );
                close( $lockHandle );
                return undef;
            }

            # Add the lock handle to the hash table of locks.
            $locks{$hashKey} = $lockHandle;
        }
    }

    # Return the locks hash ref (the caller is not supposed to known
    # what it is exactly, it just need it to call UnlockLocalBuild()).
    return \%locks;
}


sub UnlockLocalBuilds {
    my ($locks) = @_;
    my $result = 1;

    # Try to release and close all given locks.
    # Event in case of error, all locks are managed.
    while ( my ($lockKey,$lockHandle) = each(%$locks) ) {

        # Try to release the current lock.
        # In case of failure, still try to close the file.
        unless( flock( $lockHandle, LOCK_UN ) ) {
            printf( STDERR "ERROR: Can't release local build lock ! (Cause: %s)\n", $! );
            $result = 0;
        }

        # Try to close the current lock file
        # (even if the lock release failed).
        unless ( close( $lockHandle ) ) {
            printf( STDERR "ERROR: Can't close local build lock file ! (Cause: %s)\n", $! );
            $result = 0;
        }
    }

    # Return the result.
    # Note: there is no way currently, for the caller,
    #       to known which locks release failed...
    return $result;
}


sub DeleteLocalBuild {
    my ($localBaseDir) = @_;

    if ( -d $localBaseDir ) {
        print( "Deleting the existing local build directory...\n" );

        # Delete the whole Local Build Directory.
        if ( 0 == rmtree( $localBaseDir ) ) {
            die( "ERROR: Can't remove the Local Build Directory !\n" );
        }

        # Re-create the Local Build Directory (now empty...).
        unless ( mkdir($localBaseDir) ) {
            die( "ERROR : Can't create the Local Build Directory !\n" );
        }

        print( "The local build directory has been deleted.\n" );
    }
}


sub GenerateSummaryFile {
    my ($filePathName) = @_;
    my $fh;

    # If the file already exists, delete it.
    if ( -f $filePathName ) {
        unlink( $filePathName );
    }

    # Open the file for writing.
    unless ( open( $fh, ">$filePathName" ) ) {
        print( STDERR "WARNING: Can't open the summary file \"$filePathName\" for writing, it will not be generated!\n" );
        return 0;
    }

    # Write the summary of the builds in the file, in a easily parsable form (CSV form).
    foreach my $build (@BUILDS) {
        my $buildParams   = $build->{"Build"};
        my $buildResult   = $build->{"BuildResult"};
        my $buildLog      = $build->{"BuildLogPathname"};
        my $imagesList    = $build->{"Images"};
        my $imagesResults = $build->{"ImagesResults"};
        my $imagesLogs    = $build->{"ImagesLogsPathnames"};
        my $buildStatus;

        $buildStatus = defined($buildResult) ? ($buildResult ? "Ok" : "Failed") : "Not done";
        printf( $fh "%s,%s,%s\n", $buildParams->{"NAME"}, $buildStatus,
            defined($buildLog) ? $buildLog : "<Unknown>" );

        my $index = 0;
        foreach my $imageParams (@$imagesList) {
            my $imgResult = $imagesResults->[$index];
            my $imgLog    = $imagesLogs->[$index];

            $buildStatus = defined($imgResult) ? ($imgResult ? "Ok" : "Failed") : "Not done";
            printf( $fh "%s,%s,%s\n", "  " . $imageParams->{"NAME"}, $buildStatus,
                defined($imgLog) ? $imgLog : "<Unknown>" );
            $index++;
        }
    }
    print( "\n" );

    # Close the file and exit.
    close( $fh );
    return 1;
}


sub WaitReportFile {
    my $flushstate = $|;

    # Activate autoflush to be able to see the wating dots.
    $| = 1;

    # Wait for the report file existence.
    print( "Waiting report file \"${REPORT_PATH_FILE}\"...\n" );
    until ( -f "$REPORT_PATH_FILE" ) {
        sleep( 10 );
        print( "." );
    }
    print( "\nReport file ready !\n" );
    sleep( 2 ); # Security guard time, to ensure the file is completely written.

    # Restore the autoflush state.
    $| = $flushstate;
}


sub InitBuilders {
    my $builderIndex = 0;

    foreach my $ccview (@CC_VIEWS) {
        CreateNewBuilder( $builderIndex, $ccview );
        $builderIndex++;
    }
}


sub CreateNewBuilder {
    my ($builderIndex, $ccview) = @_;
    my $childSocket;
    my $parentSocket;
    my $pid;

    unless ( socketpair( $childSocket, $parentSocket, AF_UNIX, SOCK_STREAM, PF_UNSPEC ) ) {
        die( "ERROR: Can't create builder socket ($!) !\n" );
    }

    $childSocket->autoflush(1);
    $parentSocket->autoflush(1);

    $pid = fork();
    unless( defined($pid) ) {
        die( "ERROR: Can't fork builder ($!) !\n" );
    }

    if ( $pid ) {
        my %builder = ();

        close( $parentSocket );
        $builder{"PID"}    = $pid;
        $builder{"Index"}  = $builderIndex;
        $builder{"Socket"} = $childSocket;
        push( @BUILDERS, \%builder );
    }
    else {
        my $returnCode;

        close( $childSocket );
        $returnCode = BuilderLoopEntry( $builderIndex, $parentSocket, $ccview );
        close( $parentSocket );
        exit( $returnCode );
    }
}


sub WaitBuildersEnd {

    foreach my $builder (@BUILDERS) {
        $builder->{"Listener"}->join();
    }
}


sub RepositoryCopy {
    my ($groupId, $source, $dest) = @_;
    my $dstfile;

    # Copy the source file to the destination.
    unless ( copy( $source, $dest ) ) {
        print( STDERR "ERROR: Copy \"$source\" to \"$dest\" failed ! (cause: $!)\n" );
        return 0;
    }

    # Determine the destination file path+name.
    if ( -d $dest ) {
        $dstfile = File::Spec->catfile( $dest, basename($source) );
    }
    else {
        $dstfile = $dest;
    }

    # Change the group ownership and file permissions.
    chown( -1, $groupId, $dstfile );
    chmod( 0444, $dstfile );

    # All is ok.
    return 1;
}


sub RepositoryCopyTree {
    my ($groupId, $source, $dest) = @_;

    # Check source existence and check if this is a directory.
    unless ( -d $source ) {
        print( STDERR "ERROR: Can't copy the tree, directory \"$source\" does not exists !\n" );
    }

    # Check destination existence and check if this is a directory.
    unless ( -d $dest ) {
        print( STDERR "ERROR: Can't copy the tree, directory \"$dest\" does not exists !\n" );
    }

    # Set some global variables for the find callbacks to find the needed information,
    $GLOBAL_SOURCE_COPY = $source;
    $GLOBAL_DEST_COPY = File::Spec->catdir( cwd(), $dest );

    # Recursively copy the directory tree from source to destination.
    $CURRENT_GROUP_ID = $groupId;
    find( \&RepositoryCopyTreeCB, $source );

    # Recursively "close" the tree from leafs to trunk.
    # Close means: change the directories permissions.
    finddepth( \&RepositoryCloseTreeCB, $dest );
}


sub RepositoryRemoveTree {
    my ($baseDir) = @_;

    # Check base dir existence and check if this is a directory.
    unless ( -d $baseDir ) {
        printf( STDERR "ERROR: Can't remove the tree \"%s\", it is not a directory !\n" );
        return 0;
    }

    # Recursively open the directory tree.
    # Open means: change the directories AND FILES permissions.
    find( \&RepositoryOpenTreeCB, $baseDir );

    # Recursively remove the tree.
    rmtree( $baseDir );

    return 1;
}


sub RepositoryClose {
    my ($baseDir) = @_;

    # Check base dir existence and check if this is a directory.
    unless ( -d $baseDir ) {
        printf( STDERR "ERROR: Can't close the tree \"%s\", it is not a directory !\n" );
        return 0;
    }

    # Recursively "close" the tree from leafs to trunk.
    # Close means: change the directories permissions.
    finddepth( \&RepositoryCloseTreeCB, $baseDir );

    return 1;
}


sub RepositoryCopyTreeCB {
    my $dest = $File::Find::dir;
    $dest =~ s/^$GLOBAL_SOURCE_COPY//;
    $dest = File::Spec->catfile( $GLOBAL_DEST_COPY, $dest, $_ );

    if ( -d $_ && $_ ne "." && $_ ne ".." ) {
        print( "  Make directory $_...\n" );
        unless( mkdir( $dest ) ) {
            die( "ERROR: Can't create directory \"$_\" when copying tree !\n" );
        }
        chown( -1, $CURRENT_GROUP_ID, $dest );
    }
    elsif ( -f $_ ) {
        print( "  Copy file $_...\n" );
        unless( copy( $_, $dest ) ) {
            die( "ERROR: Can't copy file \"$_\" when copying tree !\n" );
        }
        chown( -1, $CURRENT_GROUP_ID, $dest );
        chmod( 0444, $dest );
    }
}


sub RepositoryOpenTreeCB {
    if ( -d $_  ) {
        if ( $_ ne "." && $_ ne ".." ) {
            chmod( 0777, $_ );
        }
    }
    elsif ( -f $_ || -l $_ ) {
        chmod( 0666, $_ );
    }
}


sub RepositoryCloseTreeCB {
    if ( -d $_ && $_ ne "." && $_ ne ".." ) {
        chmod( 0555, $_ );
    }
}


sub CopyFileToAllRepositories {
    my ($file, $relativeDest) = @_;
    my %repositoriesBases = ();

    # TODO: Improve error return code. Keep track of errors, but do not return immediately:
    #       try to finish all projects then return 0 (like in DeliverAllProjectsToFTP()).
    #       Do the same for all repositories functions.

    while ( my ($projectName,$localConfig) = each(%LOCALS_CONFIG) ) {
        my $localDefs = $localConfig->{"LOCAL HOST DEFINITION"};
        my $basePath = File::Spec->catdir( $localDefs->{"REPOSITORY_BASE"}, $DELIVERY_VERSION );
        my $destPath = File::Spec->catdir( $basePath, $relativeDest );
        my $destFile;
        my $groupId;

        unless ( exists( $repositoriesBases{$basePath} ) ) {

            # Get the relevant UNIX group Id.
            unless ( $groupId = getgrnam( $localDefs->{"DELIVERY_GROUP"} ) ) {
                printf( STDERR "ERROR: You don't belong to the %s UNIX group !", $localDefs->{"DELIVERY_GROUP"} );
                return 0;
            }

            # Determine the destination file path+name.
            if ( -d $destPath ) {
                $destFile = File::Spec->catfile( $destPath, basename($file) );
            }
            else {
                $destFile = $destPath;
            }

            # Check if the destination file exists. If yes, delete it.
            if ( -e $destFile ) {
                chmod( 0666, $destFile );
                unlink( $destFile );
            }

            # Copy the source file to the destination.
            unless ( copy( $file, $destPath ) ) {
                printf( STDERR "ERROR: Copy \"%s\" to \"%s\" failed ! (cause: %s)\n", $file, $destPath, $! );
                return 0;
            }

            # Change the group ownership and file permissions.
            chown( -1, $groupId, $destFile );
            chmod( 0444, $destFile );

            # Add the base path to our local hash to avoid
            # multiple copies to the same repository.
            $repositoriesBases{$basePath} = 1;
        }
    }

    # All is ok.
    return 1;
}


sub CloseAllRepositories {
    my %repositoriesBases = ();

    while ( my ($projectName,$localConfig) = each(%LOCALS_CONFIG) ) {
        my $localDefs = $localConfig->{"LOCAL HOST DEFINITION"};
        my $basePath = File::Spec->catdir( $localDefs->{"REPOSITORY_BASE"}, $DELIVERY_VERSION );

        unless ( exists( $repositoriesBases{$basePath} ) ) {

            # Close this repository directories tree.
            RepositoryClose( $basePath );

            # Add the base path to our local hash to avoid
            # multiple copies to the same repository.
            $repositoriesBases{$basePath} = 1;
        }
    }

    # All is ok.
    return 1;
}


sub IsProjectFailed {
    my ($projectName) = @_;

    # Search the whole BUILDS list.
    foreach my $build (@BUILDS) {
        # Consider only projects that match the given argument.
        if ( $build->{"ProjectName"} eq $projectName ) {
            # Check if the build failed.
            # If not, check if any images failed.
            if ( $build->{"BuildResult"} ) {
                my $imgResults = $build->{"ImagesResults"};

                foreach my $imgResult (@$imgResults) {
                    unless ( $imgResult ) {
                        return 1;
                    }
                }
            }
            else {
                return 1;
            }
        }
    }

    # No failure detected for this project.
    return 0;
}


sub DeliverAllProjectsToFTP {
    my %remotePaths = ();
    my $result = 1;

    while ( my ($projectName,$projectConfig) = each(%PROJECTS_CONFIG) ) {
        my $projectDefs  = $projectConfig->{"PROJECT DEFINITION"};
        my $localDefs    = $LOCALS_CONFIG{$projectName}->{"LOCAL HOST DEFINITION"};
        my $ftpDefs      = $LOCALS_CONFIG{$projectName}->{"FTP SERVICES"};
        my $localTarPath = File::Spec->catdir( $localDefs->{"LOCAL_BUILD_BASE"}, $LOCAL_BUILD_DIRNAME );
        my $remotePath   = $ftpDefs->{"ROOTPATH"};

        # Check the existence of config file ROOTPATH key for FTP Section.
        unless ( defined( $remotePath ) ) {
            printf( "ERROR: No ROOTPATH specified in the FTP SERVICES of the local config file !\n" );
            $result = 0;
            next;
        }

        # Send to FTP only if this is the first time for this project remote directory
        # (keep track of this in our local hash table 'remotePaths').
        unless ( exists( $remotePaths{$remotePath} ) ) {

            # Build the local and remote file path+file name.
            my $localTarPathFilename = File::Spec->catfile( $localTarPath, $DELIVERY_VERSION . ".tar.gz" );
            my $remotePathFilename = File::Spec->catfile( $remotePath, $DELIVERY_VERSION . ".tar.gz" );

            printf( "Make \"%s\" tar file...\n", $localTarPathFilename );
            if ( MakeTar( $localDefs->{"REPOSITORY_BASE"}, $DELIVERY_VERSION, $localTarPathFilename ) ) {
                printf( "Send \"%s\" to FTP...\n", $localTarPathFilename );
                unless ( SendFTP( $projectName, $localTarPathFilename, $remotePathFilename ) ) {
                    print( STDERR "ERROR: FTP sending failed !\n" );
                    $result = 0;
                }
                unlink( $localTarPathFilename );
                printf( "Deliver to FTP for project %s done !\n", $projectName );
            }
            else {
                print( STDERR "ERROR: Can't make tar to send by FTP !\n" );
                $result = 0;
            }

            # Add the base path to our local hash to avoid
            # multiple copies to the same FTP destination.
            $remotePaths{$remotePath} = 1;
        }
    }

    return $result;
}


sub LogMsg {
    my ($src, $msg, @msgArgs) = @_;

    print( GetLogString($src, $msg, @msgArgs) );
}


sub LogError {
    my ($src, $msg, @msgArgs) = @_;

    print( STDERR GetLogString($src, $msg, @msgArgs) );
}


sub GetLocalTimeStampString {
    my ($sec, $min, $hour, $mday, $mon, $year, $wday, $yday, $isdst) = localtime();

    return sprintf( "%02d/%02d/%04d %02d:%02d:%02d",
        $mday, $mon+1, $year+1900, $hour, $min, $sec );
}


sub GetLogString {
    my ($src, $msg, @msgArgs) = @_;
    my $resolvedMsg;

    if ( @msgArgs > 0 ) {
        $resolvedMsg = sprintf( $msg, @msgArgs );
    }
    else {
        $resolvedMsg = $msg;
    }

    return sprintf( "%s: [%s] %s\n",
        GetLocalTimeStampString(), $src, $resolvedMsg );
}


sub MakeTar {
    my ($rootPath,$wildcards,$tarPathName) = @_;
    my $oldwd = cwd();
    my @files;

    # Check the given root path exists.
    unless ( -d "$rootPath" ) {
        printf( STDERR "ERROR: Tar root path \"%s\" does not exists !\n", $rootPath );
        return 0;
    }

    # Get the real tar path name and change working directory to the root path.
    unless ( $tarPathName = realpath( $tarPathName ) ) {
        print( STDERR "ERROR: Can't create the tar file where requested !\n" );
        return 0;
    }
    chdir( $rootPath );

    # Get the list of files to add to the tar.
    @files = glob( $wildcards );

    # If the tar exists, delete it.
    if ( -f $tarPathName ) {
        unlink( $tarPathName );
    }

    # Create the tar.
    system( "tar zcvf $tarPathName @files\n" );
    if ( ($? >> 8) != 0 ) {
        if ( -f $tarPathName ) {
            unlink( $tarPathName );
        }
        print( STDERR "ERROR: Can't create tar file !\n" );
        return 0;
    }

    # Restore the working directory and quit.
    chdir( $oldwd );
    return 1;
}


sub SendFTP {
    my($projectName,$filepathname,$remotefilepathname) = @_;
    my $ftpDefs = $LOCALS_CONFIG{$projectName}->{"FTP SERVICES"};
    my $ftp;

    # Check if there is an FTP definition in the project config file.
    unless ( defined($ftpDefs) ) {
        print( STDERR "ERROR: No FTP SERVICES section in the local config file !\n" );
        return 0;
    }

    # Check the existence of mandatory FTP definition entries.
    unless ( $ftpDefs->{"SERVER"} && $ftpDefs->{"PORT"} && $ftpDefs->{"LOGIN"} && $ftpDefs->{"PASSWORD"} ) {
        print( STDERR "ERROR: At least one mandatory FTP variable does not exists in the project config file !\n" );
        return 0;
    }

    # Check the given file exists.
    unless( -f $filepathname ) {
        printf( STDERR "ERROR: FTP transfert: the given file \"%s\" does not exists !\n", $filepathname );
        return 0;
    }

    # Log onto the FTP server.
    $ftp = Net::FTP->new( $ftpDefs->{"SERVER"}, Port => $ftpDefs->{"PORT"} );
    unless ( $ftp->login( $ftpDefs->{"LOGIN"}, $ftpDefs->{"PASSWORD"} ) ) {
        printf( STDERR "ERROR: FTP can't log to server \"%s\" on port %s !\n",
            $ftpDefs->{"SERVER"}, $ftpDefs->{"PORT"} );
        return 0;
    }

    # Prepare the transfert.
    $ftp->binary();

    # Send the file to the server.
    unless ( $ftp->put( $filepathname, $remotefilepathname ) ) {
        $ftp->delete( $remotefilepathname );
        printf( STDERR "ERROR: FTP Transfert failed for file \"%s\" !\n", $filepathname );
        return 0;
    }

    # End of FTP session.
    $ftp->quit;
    return 1;
}


sub SendNotificationMail {
    my ($projectName, $mailRecipients) = @_;
    my $mailSettings = $PROJECTS_CONFIG{$projectName}->{"MAIL SETTINGS"};
    my $mailSrv      = $LOCALS_CONFIG{$projectName}->{"MAIL SERVICES"};
    my $smtp;
    my $fh;

    unless ( defined($mailSettings) ) {
        printf( STDERR "MAIL ERROR: Mail configuration does not exist in the project config file for project %s !\n", $projectName );
        return;
    }

    unless ( defined($mailSrv) ) {
        printf( STDERR "MAIL ERROR: Mail configuration does not exist in the local config file for project %s !\n", $projectName );
        return;
    }

    # Open the SMTP transaction.
    unless ( $smtp = Net::SMTP->new( $mailSrv->{"SMTP_SERVER"} ) ) {
        print( STDERR "MAIL ERROR: Can't create a SMTP object !\n" );
        return;
    }
    unless ( $smtp->mail( $ENV{USER} . "\@" . $mailSrv->{"SMTP_DOMAIN"} ) ) {
        print( STDERR "MAIL ERROR: Mail creation error !\n" );
        return;
    }
    foreach my $recipient (@{$mailRecipients->{"To"}}) {
        unless ( $smtp->to( $recipient ) ) {
            printf( STDERR "MAIL ERROR: Impossible to declare the main recipient \"%s\" to the server !\n", $recipient );
            $smtp->quit();
            return;
        }
    }
    foreach my $recipient (@{$mailRecipients->{"Bcc"}}) {
        unless ( $smtp->to( $recipient ) ) {
            printf( STDERR "MAIL ERROR: Impossible to declare the BCC recipient \"%s\" to the server !\n", $recipient );
            $smtp->quit();
            return;
        }
    }

    # Start the mail content sending.
    unless ( $smtp->data() ) {
        print( STDERR "MAIL ERROR: Impossible to initiate data sending to the SMTP server !\n" );
        $smtp->quit();
        return;
    }

    # Generate the mail "To:" field.
    # Note: do not put the "Bcc" list here...
    {
        my $tofield = "To: ";
        my $firstentry = 1;

        foreach my $recipient (@{$mailRecipients->{"To"}}) {
            if ( $firstentry ) {
                $firstentry = 0;
            }
            else {
                $tofield .= ", ";
            }
            $tofield .= $recipient;
        }
        $smtp->datasend( "$tofield\n" );
    }

    # Generate the remaining of the SMTP header.
    $smtp->datasend( sprintf("From: %s\n", $mailSettings->{"MAILING_REPLYTO"}) );
    $smtp->datasend( sprintf("Sender: %s\n", $mailSettings->{"MAILING_REPLYTO"}) );
    $smtp->datasend( sprintf("Reply-To: %s\n", $mailSettings->{"MAILING_REPLYTO"}) );
    {
        my $subject;

        if ( $DELIVERY_VERSION =~ /^[\w\-\._]*[[:alpha:]\-\._]\d+\.\d+\.\d+\.\d+[[:alpha:]]$/ ) {
            $subject = $mailSettings->{"SUBJECT_MAINTENANCE_RELEASE"};
        }
        else {
            $subject = $mailSettings->{"SUBJECT_STANDARD_RELEASE"};
        }
        $subject =~ s/{VERSION}/${DELIVERY_VERSION}/g;
        $smtp->datasend( "Subject: ${subject}\n" );
    }
    $smtp->datasend( "Content-Type: text/html; charset=\"iso-8859-1\"" );
    $smtp->datasend( "\n" );

    # Generate a first mail body that contains main informations (TODO).

    # Get the HTML release note and send it to the SMTP server.
    if ( $REPORT_PATH_FILE && -f $REPORT_PATH_FILE ) {
        if ( open( $fh, "<$REPORT_PATH_FILE" ) ) {
            while ( my $line = <$fh> ) {
                chomp( $line );
                $smtp->datasend( "$line\n" );
            }

            close( $fh );
        }
        else {
            printf( "ERROR: Can't open report file for reading to send it by mail !\n" );
        }
    }

    # Close the SMTP transaction.
    $smtp->dataend();
    $smtp->quit();
}


sub SendMaintenanceMail {
    my ($projectName, $mailRecipients, $subject, $contentCallback) = @_;
    my $mailSettings = $PROJECTS_CONFIG{$projectName}->{"MAIL SETTINGS"};
    my $mailSrv      = $LOCALS_CONFIG{$projectName}->{"MAIL SERVICES"};
    my $smtp;

    unless ( defined($mailSettings) ) {
        printf( STDERR "MAIL ERROR: Mail configuration does not exist in the project config file for project %s !\n", $projectName );
        return;
    }

    unless ( defined($mailSrv) ) {
        printf( STDERR "MAIL ERROR: Mail configuration does not exist in the project config file for project %s !\n", $projectName );
        return;
    }

    # Open the SMTP transaction.
    unless ( $smtp = Net::SMTP->new( $mailSrv->{"SMTP_SERVER"} ) ) {
        print( STDERR "MAIL ERROR: Can't create a SMTP object !\n" );
        return;
    }
    unless ( $smtp->mail( $ENV{USER} . "\@" . $mailSrv->{"SMTP_DOMAIN"} ) ) {
        print( STDERR "MAIL ERROR: Mail creation error !\n" );
        return;
    }
    foreach my $recipient (@{$mailRecipients->{"Emergency"}}) {
        unless ( $smtp->to( $recipient ) ) {
            printf( STDERR "MAIL ERROR: Impossible to declare the main recipient \"%s\" to the server !\n", $recipient );
            $smtp->quit();
            return;
        }
    }

    # Start the mail content sending.
    unless ( $smtp->data() ) {
        print( STDERR "MAIL ERROR: Impossible to initiate data sending to the SMTP server !\n" );
        $smtp->quit();
        return;
    }

    # Generate the mail "To:" field.
    {
        my $tofield = "To: ";
        my $firstentry = 1;

        foreach my $recipient (@{$mailRecipients->{"Emergency"}}) {
            if ( $firstentry ) {
                $firstentry = 0;
            }
            else {
                $tofield .= ", ";
            }
            $tofield .= $recipient;
        }
        $smtp->datasend( "$tofield\n" );
    }

    # Generate the remaining of the SMTP header.
    $smtp->datasend( sprintf("From: %s\n", $mailSettings->{"MAILING_REPLYTO"}) );
    $smtp->datasend( sprintf("Sender: %s\n", $mailSettings->{"MAILING_REPLYTO"}) );
    $smtp->datasend( sprintf("Reply-To: %s\n", $mailSettings->{"MAILING_REPLYTO"}) );
    $smtp->datasend( sprintf("Subject: %s\n", $subject) );
    $smtp->datasend( "Content-Type: text/plain; charset=\"utf-8\"" );
    $smtp->datasend( "\n" );

    # Delegate the main mail content to the given callback function.
    &$contentCallback( $smtp, $projectName );

    # Close the SMTP transaction.
    $smtp->dataend();
    $smtp->quit();
}


sub MailContentBuildFailed {
    my ($smtp, $projectName) = @_;

    $smtp->datasend( "This is an automatic mail to warn you about a failure in the build of ${DELIVERY_VERSION}.\n\n" );

    $smtp->datasend( "At least one build of version ${DELIVERY_VERSION} has failed !\n\n" );
    $smtp->datasend( "Here is the summary, all failures has not been delivered:\n\n" );

    foreach my $build (@BUILDS) {
        my $buildParams   = $build->{"Build"};
        my $buildResult   = $build->{"BuildResult"};
        my $imagesList    = $build->{"Images"};
        my $imagesResults = $build->{"ImagesResults"};
        my $imagesLogs    = $build->{"ImagesLogsPathnames"};
        my $buildStatus;

        if ( $build->{"ProjectName"} eq $projectName ) {
            $buildStatus = defined($buildResult) ? ($buildResult ? "Ok" : "Failed") : "Not done";
            $smtp->datasend( sprintf( "  %-47s: %s.\n", "Build " . $buildParams->{"NAME"}, $buildStatus ) );
            if ( exists( $build->{"BuildLogPathname"} ) ) {
                $smtp->datasend( sprintf( "  [Log file: %s]\n", $build->{"BuildLogPathname"} ) );
            }

            my $index = 0;
            foreach my $imageParams (@$imagesList) {
                my $imgResult = $imagesResults->[$index];

                $buildStatus = defined($imgResult) ? ($imgResult ? "Ok" : "Failed") : "Not done";
                $smtp->datasend( sprintf( "    %-45s: %s.\n", "Image " . $imageParams->{"NAME"}, $buildStatus ) );
                if ( $imagesLogs->[$index] ) {
                    $smtp->datasend( sprintf( "    [Log file: %s]\n", $imagesLogs->[$index] ) );
                }
                $index++;
            }
        }
    }
    $smtp->datasend( "\n" );
}


# --------------------==========  Scheduler functions and threads  ==========--------------------

sub ScheduleBuilds {

    $NEXT_BUILD_INDEX = 0;

    # Launch a listener per Builder.
    foreach my $builder (@BUILDERS) {
        my $thread;

        unless ( $thread = threads->create( 'BuilderListener', $builder ) ) {
            print( STDERR "ERROR: Listener didn't launched !\n" );
        }
        $builder->{"Listener"} = $thread;
    }
}


sub BuilderListener {
    my ($builder) = @_;
    my $builderSocket = $builder->{"Socket"};

    while ( my $msg = <$builderSocket> ) {
        chomp( $msg );

        if ( $msg eq "Builder available" ) {
            lock( $SCHEDULER_LOCK );
            if ( $NEXT_BUILD_INDEX < scalar @BUILDS ) {
                printf( $builderSocket "Build: %d\n", $NEXT_BUILD_INDEX++ );
            }
            else {
                print( $builderSocket "No more job\n" );
            }
        }
        elsif ( $msg =~ /^Build result: buildIndex=(\d+), result=(\d+)$/ ) {
            LogMsg( $SCHEDULER_LOG_ID, "Builder %d report build result: %d", $builder->{"Index"}, $2 );
            lock( $SCHEDULER_LOCK );
            $BUILDS[$1]->{"BuildResult"} = $2;
        }
        elsif ( $msg =~ /^Build log pathname: buildIndex=(\d+) \[(.+)\]$/ ) {
            lock( $SCHEDULER_LOCK );
            $BUILDS[$1]->{"BuildLogPathname"} = $2;
        }
        elsif ( $msg =~ /^Image result: buildIndex=(\d+), imageIndex=(\d+) result=(\d+)$/ ) {
            LogMsg( $SCHEDULER_LOG_ID, "Builder %d report image result: %d", $builder->{"Index"}, $3 );
            lock( $SCHEDULER_LOCK );
            $BUILDS[$1]->{"ImagesResults"}->[$2] = $3;
        }
        elsif ( $msg =~ /^Image log pathname: buildIndex=(\d+), imageIndex=(\d+) \[(.+)\]$/ ) {
            lock( $SCHEDULER_LOCK );
            $BUILDS[$1]->{"ImagesLogsPathnames"}->[$2] = $3;
        }
        elsif ( $msg eq "Builder exit" ) {
            LogMsg( $SCHEDULER_LOG_ID, "Builder %d declare to exit.", $builder->{"Index"} );
            last;
        }
        else {
            LogError( $SCHEDULER_LOG_ID, "WARNING: Unknown message from builder %d (%s) !",
                $builder->{"Index"}, $msg );
        }
    }
}

# --------------------==========  End of Scheduler functions and threads  ==========--------------------


# --------------------==========  Builders Functions  ==========--------------------
# All functions in this section execute in a child fork() and should rely only
# on local variables and some global variables for reading only.

sub BuilderLoopEntry {
    my ($builderIndex, $parentSocket, $ccview) = @_;

    $BUILDER_LOG_ID = "Builder " . $builderIndex;
    $PARENT_SOCKET = $parentSocket;

    print( $parentSocket "Builder available\n" );
    while( my $msg = <$parentSocket> ) {
        chomp( $msg );

        if ( $msg =~ /^Build: (\d+)$/ ) {
            my $buildIndex = $1;

            LogMsg( $BUILDER_LOG_ID, "Builder asked to build %d.", $buildIndex );
            DoBuild( $buildIndex, $ccview );
            print( $parentSocket "Builder available\n" );
        }
        elsif ( $msg eq "No more job" ) {
            last;
        }
        else {
            LogError( $BUILDER_LOG_ID, "WARNING: Unknown message from scheduler (%s) !", $msg );
        }
    }

    print( $parentSocket "Builder exit\n" );
    return 0;
}


sub DoBuild {
    my ($buildIndex, $ccview) = @_;
    my $build = $BUILDS[$buildIndex];
    my $projectName = $build->{"ProjectName"};
    my $images = $build->{"Images"};
    my ($starttime, $endtime, $elapsedtime);
    my $buildResult = 1;

    $starttime = time();

    # Check if the given view if configured for the given project.
    # If not, we have to reconfigure the view.
    unless ( exists( $ccview->{"ConfiguredFor"} ) &&
             ($ccview->{"ConfiguredFor"} eq $projectName) ) {

        unless ( ConfigureView( $build, $ccview ) ) {
            LogError( $BUILDER_LOG_ID, "Impossible to configure View \"%s\" !", $ccview->{"VOBRoot"} );
            return 0;
        }
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "View \"%s\" does not need to be reconfigured.", $ccview->{"VOBRoot"} );
    }

    # Prepare the local build directory.
    unless ( PrepareLocalDir( $build ) ) {
        LogError( $BUILDER_LOG_ID, "Error while preparing the local build directory !" );
        return 0;
    }

    # Prepare the deliver repository.
    unless ( $TEST_MODE ) {
        unless ( PrepareRepository( $build ) ) {
            LogError( $BUILDER_LOG_ID, "Error while preparing the deliver repository !" );
            return 0;
        }
    }

    # Make the build.
    $CURRENT_BUILD_INDEX = $buildIndex;
    if ( MakeBuild( $build, $ccview ) ) {
        my $thisResult = 1;

        # If succeeded, try to deliver the build (if we are not in Test mode).
        unless ( $TEST_MODE ) {
            unless ( DeliverBuild( $build ) ) {
                $thisResult = 0;
            }
        }

        # Inform the main process of this build result and delivery status.
        printf( $PARENT_SOCKET "Build result: buildIndex=%d, result=%d\n", $buildIndex, $thisResult );

        # Make each image related to this build.
        my $imageIndex = 0;
        foreach my $imageParams (@$images) {
            my $thisImgResult = 0;
            $CURRENT_IMAGE_INDEX = $imageIndex;

            if ( MakeImage( $build, $imageParams, $ccview ) ) {
                $thisImgResult = 1;

                # If succeeded, try to deliver the build (if we are not in Test mode).
                unless ( $TEST_MODE ) {
                    unless ( DeliverImage( $build, $imageParams ) ) {
                        $thisImgResult = 0;
                    }
                }
            }
            else {
                $buildResult = 0;
            }

            # Inform the main process of this image result and delivery status.
            printf( $PARENT_SOCKET "Image result: buildIndex=%d, imageIndex=%d result=%d\n",
                $buildIndex, $imageIndex, $thisImgResult );

            $imageIndex++;
        }
    }
    else {
        # Inform the main process of this build failure.
        printf( $PARENT_SOCKET "Build result: buildIndex=%d, result=%d\n", $buildIndex, 0 );
        $buildResult = 0;
    }

    # Cleanup the local build directory, unless we are in Test mode
    # and a build failed (necessary to keep the logs).
    unless ( $TEST_MODE && ! $buildResult ) {
        unless ( CleanupLocalDir( $build ) ) {
            LogError( $BUILDER_LOG_ID, "WARNING: Error while cleaning up the local build directory (non fatal) !" );
        }
    }

    # Display whole build timing.
    $endtime = time();
    $elapsedtime = GetElapsedTimeString( $starttime, $endtime );
    LogMsg( $BUILDER_LOG_ID, "Whole build time (Build + Images + deliveries): %s", $elapsedtime );

    return $buildResult;
}


sub LockTree {
    my ($root) = @_;
    my $oldDir = cwd();
    my $lockHandle;
    my $lockFileName = ".deliveryLock";

    if ( -d $root ) {
        chdir( $root );

        unless ( open( $lockHandle, '>>', $lockFileName ) ) {
            # Impossible to open the lock file.
            LogError( $BUILDER_LOG_ID, "ERROR: Impossible to open the lock file on \"%s\" (cause: %s) !", $root, $! );
            chdir( $oldDir );
            return undef;
        }

        unless ( flock( $lockHandle, LOCK_EX ) ) {
            # Impossible to get the lock.
            LogError( $BUILDER_LOG_ID, "ERROR: Impossible to get the lock on \"%s\" (cause: %s) !",
                File::Spec->catfile( $root, $lockFileName ), $! );
            close( $lockHandle );
            chdir( $oldDir );
            return undef;
        }

        chdir( $oldDir );
    }
    else {
        # The given root does not exists.
        LogError( $BUILDER_LOG_ID, "ERROR: Impossible to lock the given tree \"%s\", it doesn't exists !", $root );
        return $lockHandle;
    }

    # All is ok.
    return $lockHandle;
}


sub UnlockTree {
    my ($lockHandle) = @_;

    unless( flock( $lockHandle, LOCK_UN ) ) {
        # Impossible to unlock the lock.
        LogError( $BUILDER_LOG_ID, "ERROR: Impossible to free the lock (cause: %s) !", $! );
        return 0;
    }

    unless( close( $lockHandle ) ) {
        # Impossible to close the lock file.
        LogError( $BUILDER_LOG_ID, "ERROR: Impossible to close the lock file (cause: %s) !", $! );
        return 0;
    }

    # All is ok.
    return 1;
}


sub PrepareLocalDir {
    my ($build) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my $images = $build->{"Images"};
    my @localDirList = (
            File::Spec->catdir( $localDefs->{"LOCAL_BUILD_BASE"}, $LOCAL_BUILD_DIRNAME ),
            $projectDefs->{"CC_STREAM"},
            $projectName,
            "BuildsOutput"
        );
    my @endDirList = ();
    my $endName;
    my $localLock;

    # Take the Build NAME in the config file, and replace FS special
    # characters by a '_'. We will use this as the build directory
    # name at the end of the tree hierarchy.
    $endName = $buildParams->{"NAME"};
    $endName =~ s/[^A-Za-z0-9_+-]/_/g;
    push( @endDirList, $endName );

    # Do the same thing for each images of the build.
    foreach my $imageParams (@$images) {
        $endName = $imageParams->{"NAME"};
        $endName =~ s/[^A-Za-z0-9_+-]/_/g;
        push( @endDirList, $endName );
    }

    # Take each directory of the hierarchy tree and verify if it exists.
    # If not, create it. By security, force the directories permissions.
    # Note: lock the whole hierarchy just after checking/creating the first
    #       level to protect multi instances or fork() running.
    my $currentDir = "";
    foreach my $currentSubDir (@localDirList) {
        $currentDir = File::Spec->catdir( $currentDir, $currentSubDir );

        unless ( -d $currentDir ) {
            unless ( mkdir($currentDir) ) {
                LogError( $BUILDER_LOG_ID, "ERROR : Can't create local build directory \"%s\" !\n", $currentDir );
                if ( $localLock ) {
                    UnlockTree( $localLock );
                }
                return 0;
            }
        }
        chmod( 0755, $currentDir );

        # If first level, lock it now (we are now sure it exists).
        if ( $currentDir eq $localDirList[0] ) {
            LogMsg( $BUILDER_LOG_ID, "Trying to acquire a lock on the local directory..." );
            unless ( $localLock = LockTree( $currentDir ) ) {
                LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the local directory (%s) !", $currentDir );
                return 0;
            }
            LogMsg( $BUILDER_LOG_ID, "Lock on the local directory acquired !" );
        }
    }

    # Now that the hierarchy exists, create the list of end directories, i.e.
    # the directory for the build and the directories for the images of this
    # build. All of them are created side by side.
    # If they already exists: delete and recreate them.
    foreach my $currentSubDir (@endDirList) {
        my $fullPath = File::Spec->catdir( $currentDir, $currentSubDir );

        if ( -d $fullPath ) {
            LogMsg( $BUILDER_LOG_ID, "Deleting local build directory \"%s\"...", $fullPath );
            rmtree( $fullPath );
        }

        unless ( mkdir($fullPath) ) {
            LogError( $BUILDER_LOG_ID, "ERROR : Can't create local build directory \"%s\" !\n", $fullPath );
            if ( $localLock ) {
                UnlockTree( $localLock );
            }
            return 0;
        }

        chmod( 0755, $fullPath );
    }

    # Unlock the local directory.
    unless ( UnlockTree( $localLock ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock the local directory \"%s\" !", $localDirList[0] );
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "Local directory unlocked." );
    }

    # Return success.
    return 1;
}


sub CleanupLocalDir {
    my ($build) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my $images = $build->{"Images"};
    my $baseDir;
    my @localDirList = (
            File::Spec->catdir( $localDefs->{"LOCAL_BUILD_BASE"}, $LOCAL_BUILD_DIRNAME ),
            $projectDefs->{"CC_STREAM"},
            $projectName,
            "BuildsOutput"
        );
    my @endDirList = ();
    my $endName;
    my $localLock;

    # Take the Build NAME in the config file, and replace FS special
    # characters by a '_'. We will use this as the build directory
    # name at the end of the tree hierarchy.
    $endName = $buildParams->{"NAME"};
    $endName =~ s/[^A-Za-z0-9_+-]/_/g;
    push( @endDirList, $endName );

    # Do the same thing for each images of the build.
    foreach my $imageParams (@$images) {
        $endName = $imageParams->{"NAME"};
        $endName =~ s/[^A-Za-z0-9_+-]/_/g;
        push( @endDirList, $endName );
    }

    # Build the path up to the NAME directories (we name it the base in this function).
    $baseDir = File::Spec->catdir( @localDirList );

    # Acquire a lock on the first level of the local dir.
    # Not very useful in fact, but not a problem neither.
    LogMsg( $BUILDER_LOG_ID, "Trying to acquire a lock on the local directory..." );
    unless ( $localLock = LockTree( $localDirList[0] ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the local directory (%s) !", $localDirList[0] );
        return 0;
    }
    LogMsg( $BUILDER_LOG_ID, "Lock on the local directory acquired !" );

    # Delete each NAME directory of this build (Buid+Images).
    foreach my $currentSubDir (@endDirList) {
        my $fullPath = File::Spec->catdir( $baseDir, $currentSubDir );

        if ( -d $fullPath ) {
            LogMsg( $BUILDER_LOG_ID, "Deleting local build directory \"%s\"...", $fullPath );
            rmtree( $fullPath );
        }
    }

    # Unlock the local directory.
    unless ( UnlockTree( $localLock ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock the local directory \"%s\" !", $localDirList[0] );
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "Local directory unlocked." );
    }

    # Return success.
    return 1;
}


sub GetBuildLocalDir {
    my ($build) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my @localDirList = (
            $localDefs->{"LOCAL_BUILD_BASE"},
            $LOCAL_BUILD_DIRNAME,
            $projectDefs->{"CC_STREAM"},
            $projectName,
            "BuildsOutput"
        );
    my $buildName;

    # Take the Build NAME in the config file, and replace FS special
    # characters by a '_'. This is the build directory name at the
    # end of the tree hierarchy.
    $buildName = $buildParams->{"NAME"};
    $buildName =~ s/[^A-Za-z0-9_+-]/_/g;
    push( @localDirList, $buildName );

    # Concatenate all the hierarchy tree and return the result.
    return File::Spec->catdir( @localDirList );
}


sub GetImageLocalDir {
    my ($build, $imageParams) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my @localDirList = (
            $localDefs->{"LOCAL_BUILD_BASE"},
            $LOCAL_BUILD_DIRNAME,
            $projectDefs->{"CC_STREAM"},
            $projectName,
            "BuildsOutput"
        );
    my $imageName;

    # Take the Build NAME in the config file, and replace FS special
    # characters by a '_'. This is the build directory name at the
    # end of the tree hierarchy.
    $imageName = $imageParams->{"NAME"};
    $imageName =~ s/[^A-Za-z0-9_+-]/_/g;
    push( @localDirList, $imageName );

    # Concatenate all the hierarchy tree and return the result.
    return File::Spec->catdir( @localDirList );
}


sub ConfigureView {
    my ($build, $ccview) = @_;
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $oldDir = cwd();
    my $buildPath;
    my @patchesList = ();
    my $cmd;
    my @cmdResult;

    LogMsg( $BUILDER_LOG_ID, "Reconfiguration of view %s...", $ccview->{"VOBRoot"} );

    # For Snapshot views only: delete it and reget from Clearcase.
    if ( $ccview->{"VOBType"} eq "snapshot" ) {

        # Change working directory one level below the VOB Root.
        chdir( File::Spec->catdir( $ccview->{"VOBRoot"}, ".." ) );

        # Remove the whole view.
        LogMsg( $BUILDER_LOG_ID, "  Remove the view..." );
        unless ( $DEBUG_MODE ) {
            rmtree( $ccview->{"VOBRoot"} );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "  [DEBUG]: Fake remove tree \"%s\"...", $ccview->{"VOBRoot"} );
        }

        # Reget the view content from Clearcase.
        LogMsg( $BUILDER_LOG_ID, "  Reget the view content from Clearcase..." );
        $cmd = sprintf ( "%s update -force -overwrite 2>&1 >/dev/null", $localDefs->{"CLEARTOOL"} );
        unless ( $DEBUG_MODE ) {
            @cmdResult = qx{$cmd};
            if ( ($? >> 8) != 0 ) {
                LogError( $BUILDER_LOG_ID, "ERROR: Failed to update the view \"%s\" !", $ccview->{"VOBRoot"} );
                chdir( $oldDir );
                return 0;
            }
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "  [DEBUG]: Fake execute \"%s\"...", $cmd );
        }
    }

    # Change the Working Directory to the CC View build dir.
    $buildPath = File::Spec->catdir( $ccview->{"VOBRoot"}, $projectDefs->{"VOB_BUILD_ROOT"} );
    chdir( $buildPath );

    # Apply patches.
    LogMsg( $BUILDER_LOG_ID, "  Apply patches..." );
    if ( exists( $projectDefs->{"PATCHES_TO_APPLY"} ) && exists( $projectDefs->{"PATCH_COMMAND"} ) ) {
        @patchesList = split( /\s+/, $projectDefs->{"PATCHES_TO_APPLY"} );
        $cmd = "./" . $projectDefs->{"PATCH_COMMAND"};

        foreach my $patch (@patchesList) {
            LogMsg( $BUILDER_LOG_ID, "*** Patching \"%s\"...", $patch );

            unless ( -d $patch ) {
                LogError( $BUILDER_LOG_ID, "ERROR: Patch directory \"%s\" does not exists !", $patch );
                chdir( $oldDir );
                return 0;
            }

            chdir( $patch );
            unless ( -f $cmd ) {
                LogError( $BUILDER_LOG_ID, "ERROR: Patch command \"%s\" does not exists in directory \"%s\" !", $cmd, $patch );
                chdir( $oldDir );
                return 0;
            }

            # TODO : The script "patch.sh" does not return a stable return code. It should be better
            #        if it return 0 for ok and non 0 for errors, then activate the return check here.
            unless ( $DEBUG_MODE ) {
                system( $cmd );
#                if ( ($? >> 8) != 0 ) {
#                    LogError( $BUILDER_LOG_ID, "ERROR: Can't apply patch \"%s\" !", $patch );
#                    chdir( $oldDir );
#                    return 0;
#                }
            }
            else {
                LogMsg( $BUILDER_LOG_ID, "  [DEBUG]: Fake execute \"%s\"...", $cmd );
            }
            chdir( $buildPath );
        }
    }

    # Mark the view has configured for this project.
    $ccview->{"ConfiguredFor"} = $build->{"ProjectName"};

    # Restore the working directory and exit with success.
    chdir( $oldDir );
    LogMsg( $BUILDER_LOG_ID, "  View reconfiguration done successfully !" );
    return 1;
}


sub PrepareRepository {
    my ($build) = @_;
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my $groupId;
    my $deliveryLock;
    my $logsLock;
    my $buildDeliverBasePath;
    my $logsDeliverBasePath;
    my $deliverBasename;
    my $buildDeliverPath;
    my $logsDeliverPath;

    # TODO: Manage closing and opening repository dirs.

    unless ( $groupId = getgrnam( $localDefs->{"DELIVERY_GROUP"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: You don't belong to the %s UNIX group !", $localDefs->{"DELIVERY_GROUP"} );
        return 0;
    }

    # Lock the delivery and logs repositories.
    LogMsg( $BUILDER_LOG_ID, "Trying to acquire a lock on the delivery and logs repositories..." );
    unless ( $deliveryLock = LockTree( $localDefs->{"REPOSITORY_BASE"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the delivery repository (%s) !", $localDefs->{"REPOSITORY_BASE"} );
        return 0;
    }
    unless ( $logsLock = LockTree( $localDefs->{"LOGS_BASE"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the logs repository (%s) !", $localDefs->{"LOGS_BASE"} );
        UnlockTree( $deliveryLock );
        return 0;
    }
    LogMsg( $BUILDER_LOG_ID, "Lock on the delivery and logs repositories acquired !" );

    # Build the Build and Logs deliver paths.
    $buildDeliverBasePath = File::Spec->catfile( $localDefs->{"REPOSITORY_BASE"}, $DELIVERY_VERSION );
    $logsDeliverBasePath = File::Spec->catfile( $localDefs->{"LOGS_BASE"}, $DELIVERY_VERSION );

    unless ( $DEBUG_MODE ) {
        # Create the Build deliver base directory if needed.
        unless ( -d $buildDeliverBasePath ) {
            unless( mkdir($buildDeliverBasePath) ) {
                UnlockTree( $logsLock );
                UnlockTree( $deliveryLock );
                LogError( $BUILDER_LOG_ID, "ERROR: Can't create the version directory in the repository (%s) !", $buildDeliverBasePath );
                return 0;
            }
        }
        chown( -1, $groupId, $buildDeliverBasePath );

        # Create the Logs deliver directory if needed.
        unless ( -d $logsDeliverBasePath ) {
            unless( mkdir($logsDeliverBasePath) ) {
                UnlockTree( $logsLock );
                UnlockTree( $deliveryLock );
                LogError( $BUILDER_LOG_ID, "ERROR: Can't create the version directory in the repository (%s) !", $logsDeliverBasePath );
                return 0;
            }
        }
        chown( -1, $groupId, $logsDeliverBasePath );
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake create if not exists \"%s\".", $buildDeliverBasePath );
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake create if not exists \"%s\".", $logsDeliverBasePath );
    }

    # Build the deliver base name : take the template from the build
    # parameters and substitute the variables.
    $deliverBasename = $buildParams->{"DELIVER_BASE_NAME"};
    $deliverBasename =~ s/\{VERSION\}/${DELIVERY_VERSION}/g;

    # Build the deliver paths names.
    $buildDeliverPath = File::Spec->catdir( $buildDeliverBasePath, $deliverBasename );
    $logsDeliverPath = File::Spec->catdir( $logsDeliverBasePath, $deliverBasename );

    # If this deliver already exists, remove it entirely !
    if ( -e $buildDeliverPath ) {
        unless ( $DEBUG_MODE ) {
            RepositoryRemoveTree( $buildDeliverPath );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake remove tree \"%s\".", $buildDeliverPath );
        }
    }

    if ( -e $logsDeliverPath ) {
        unless ( $DEBUG_MODE ) {
            RepositoryRemoveTree( $logsDeliverPath );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake remove tree \"%s\".", $logsDeliverPath );
        }
    }

    # Unlock the delivery and logs repositories.
    unless ( UnlockTree( $logsLock ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock logs repository \"%s\" !", $localDefs->{"LOGS_BASE"} );
    }
    unless ( UnlockTree( $deliveryLock ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock delivery repository \"%s\" !", $localDefs->{"REPOSITORY_BASE"} );
    }
    LogMsg( $BUILDER_LOG_ID, "Delivery and logs repositories unlocked." );

    return 1;
}


sub MakeBuild {
    my ($build, $ccview) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my $groupId;
    my $buildPath;
    my ($starttime, $endtime, $elapsedtime);
    my $oldWD = cwd();
    my $logsLock;
    my $outputDir;
    my $logPath;
    my $logPathName;
    my $deliverBasename;
    my $buildCmd;
    my $cmdResult;
    my $buildResult = 0;

    # Get the Unix group Id from the group name in the config file.
    unless ( $groupId = getgrnam( $localDefs->{"DELIVERY_GROUP"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: You don't belong to the %s UNIX group !", $localDefs->{"DELIVERY_GROUP"} );
        return 0;
    }

    # Change the Working Directory to the CC View build dir.
    $buildPath = File::Spec->catdir( $ccview->{"VOBRoot"}, $projectDefs->{"VOB_BUILD_ROOT"} );
    unless ( chdir( $buildPath ) ) {
        LogError( $BUILDER_LOG_ID, "Failed to change working directory to \"%s\" !", $buildPath );
        return 0;
    }
    LogMsg( $BUILDER_LOG_ID, "Working directory changed to \"%s\".", $buildPath );

    # Get the build output directory path.
    $outputDir = GetBuildLocalDir( $build );

    # Build the deliver base name : take the template from the build
    # parameters and substitute the variables.
    $deliverBasename = $buildParams->{"DELIVER_BASE_NAME"};
    $deliverBasename =~ s/\{VERSION\}/${DELIVERY_VERSION}/g;

    # Build the log path + name.
    # In Test mode, we generate the log on the local build dir,
    # otherwise we generate it directly to the repository.
    if ( $TEST_MODE ) {
        $logPath = $outputDir;
    }
    else {
        $logPath = File::Spec->catfile( $localDefs->{"LOGS_BASE"}, $DELIVERY_VERSION, $deliverBasename );
    }
    $logPathName = File::Spec->catfile( $logPath, $deliverBasename . "_CompilationLog.txt" );

    # Lock the logs repository (unless Test mode).
    unless ( $TEST_MODE ) {
        LogMsg( $BUILDER_LOG_ID, "Trying to acquire a lock on the logs repository..." );
        unless ( $logsLock = LockTree( $localDefs->{"LOGS_BASE"} ) ) {
            LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the logs repository (%s) !", $localDefs->{"LOGS_BASE"} );
            return 0;
        }
        LogMsg( $BUILDER_LOG_ID, "Lock on the logs repository acquired !" );

        # Create the logs deliver directory if necessary.
        unless ( $DEBUG_MODE ) {
            unless ( -d $logPath ) {
                unless ( mkdir( $logPath ) ) {
                    UnlockTree( $logsLock );
                    LogError( $BUILDER_LOG_ID, "ERROR: Can't create the logs deliver path \"%s\" !\n", $logPath );
                    return 0;
                }
            }
            chown( -1, $groupId, $logPath );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake create if not exists log path \"%s\".", $logPath );
        }

        # Unlock the logs repository.
        # Note: We unlock early, but the following does not need a lock:
        #       several process can deliver in their deliver sub directories.
        #       Only their creation must be protected.
        unless ( UnlockTree( $logsLock ) ) {
            LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock logs repository \"%s\" !", $localDefs->{"LOGS_BASE"} );
        }
        LogMsg( $BUILDER_LOG_ID, "Logs repository unlocked." );
    }

    # Delete the compilation log if there is already one.
    if ( -f $logPathName ) {
        unless ( $DEBUG_MODE ) {
            chmod( 0666, $logPathName );
            unlink( $logPathName );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake remove log file \"%s\".", $logPathName );
        }
    }

    # Report the log path + name to the Scheduler.
    printf( $PARENT_SOCKET "Build log pathname: buildIndex=%d [%s]\n", $CURRENT_BUILD_INDEX, $logPathName );

    # Build the make command.
    # We take the command line template from the build parameters,
    # then we substiture the variables with their values.
    $buildCmd = $buildParams->{"MAKE_CMD"};
    $buildCmd =~ s/\{PROJECT\}/${projectName}/g;
    $buildCmd =~ s/\{PLATFORM\}/$buildParams->{"PLATFORM"}/g;
    $buildCmd =~ s/\{OUTPUT_DIR\}/${outputDir}/g;
    $buildCmd =~ s/\{DELIVER_BASE_NAME\}/${deliverBasename}/g;

    # Launch the compilation.
    LogMsg( $BUILDER_LOG_ID, "Build of " . $buildParams->{"NAME"} . " started at " . localtime() . " with command:" );
    LogMsg( $BUILDER_LOG_ID, $buildCmd );

    $starttime = time();
    unless ( $DEBUG_MODE ) {
        $cmdResult = `${buildCmd} 2>&1 | tee ${logPathName} | grep -E -c \"MAKE[[:space:]]COMPLETED\"`;
        chomp( $cmdResult );
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake execute \"%s\".", $buildCmd );
        $cmdResult = "1";
        sleep( 2 );
    }
    $endtime = time();
    $elapsedtime = GetElapsedTimeString( $starttime, $endtime );

    if ( $cmdResult eq "1" ) {
        LogMsg( $BUILDER_LOG_ID, "Compilation ok (compilation time: %s).", $elapsedtime );
        $buildResult = 1;
    }
    else {
        LogError( $BUILDER_LOG_ID, "Compilation error, see log for details ! (compilation time: %s)", $elapsedtime );
    }

    # Protect the log file.
    if ( -f $logPathName ) {
        unless ( $DEBUG_MODE ) {
            chmod( 0444, $logPathName );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake chmod 444 \"%s\".", $logPathName );
        }
    }

    # Restore the working directory.
    chdir( $oldWD );

    return $buildResult;
}


sub MakeImage {
    my ($build, $imageParams, $ccview) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my $groupId;
    my $buildPath;
    my ($starttime, $endtime, $elapsedtime);
    my $oldWD = cwd();
    my $logsLock;
    my $buildOutputDir;
    my $imageOutputDir;
    my $logPath;
    my $logPathName;
    my $buildOutputRoot;
    my $fsPath;
    my $deliverBasename;
    my $buildCmd;
    my $logFH;
    my $cmdPipe;
    my $cmdResult;
    my $buildResult = 0;

    # Get the Unix group Id from the group name in the config file.
    unless ( $groupId = getgrnam( $localDefs->{"DELIVERY_GROUP"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: You don't belong to the %s UNIX group !", $localDefs->{"DELIVERY_GROUP"} );
        return 0;
    }

    # Change the Working Directory to the CC View build dir.
    $buildPath = File::Spec->catdir( $ccview->{"VOBRoot"}, $projectDefs->{"VOB_BUILD_ROOT"} );
    unless ( chdir( $buildPath ) ) {
        LogError( $BUILDER_LOG_ID, "Failed to change working directory to \"%s\" !", $buildPath );
        return 0;
    }
    LogMsg( $BUILDER_LOG_ID, "Working directory changed to \"%s\".", $buildPath );

    # Get the build and image output directories paths.
    $buildOutputDir = GetBuildLocalDir( $build );
    $imageOutputDir = GetImageLocalDir( $build, $imageParams );

    # Check the Build output dir exists (this should
    # always be true, otherwise this is an unrecoverable error).
    unless ( -d $buildOutputDir ) {
        LogError( $BUILDER_LOG_ID, "ERROR : The build output dir does not exists while trying to make an image with it for project " . $buildParams->{"NAME"} . " !\n" );
        chdir( $oldWD );
        return 0;
    }

    # Build the deliver base name : take the template from the image
    # parameters and substitute the variables.
    $deliverBasename = $imageParams->{"DELIVER_BASE_NAME"};
    $deliverBasename =~ s/\{VERSION\}/${DELIVERY_VERSION}/g;

    # Build the log path + name.
    # In Test mode, we generate the log on the local build dir,
    # otherwise we generate it directly to the repository.
    if ( $TEST_MODE ) {
        $logPath = $imageOutputDir;
    }
    else {
        $logPath = File::Spec->catfile( $localDefs->{"LOGS_BASE"}, $DELIVERY_VERSION, $deliverBasename );
    }
    $logPathName = File::Spec->catfile( $logPath, $deliverBasename . "_ImageLog.txt" );

    # Lock the logs repository (unless Test mode).
    unless ( $TEST_MODE ) {
        LogMsg( $BUILDER_LOG_ID, "Trying to acquire a lock on the logs repository..." );
        unless ( $logsLock = LockTree( $localDefs->{"LOGS_BASE"} ) ) {
            LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the logs repository (%s) !", $localDefs->{"LOGS_BASE"} );
            return 0;
        }
        LogMsg( $BUILDER_LOG_ID, "Lock on the logs repository acquired !" );

        # Create the logs deliver directory if necessary.
        unless ( $DEBUG_MODE ) {
            unless ( -d $logPath ) {
                unless ( mkdir( $logPath ) ) {
                    UnlockTree( $logsLock );
                    LogError( $BUILDER_LOG_ID, "ERROR: Can't create the logs deliver path \"%s\" !\n", $logPath );
                    return 0;
                }
            }
            chown( -1, $groupId, $logPath );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake create if not exists log path \"%s\".", $logPath );
        }

        # Unlock the logs repository.
        # Note: We unlock early, but the following does not need a lock:
        #       several process can deliver in their deliver sub directories.
        #       Only their creation must be protected.
        unless ( UnlockTree( $logsLock ) ) {
            LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock logs repository \"%s\" !", $localDefs->{"LOGS_BASE"} );
        }
        LogMsg( $BUILDER_LOG_ID, "Logs repository unlocked." );
    }

    # Delete the compilation log if there is already one.
    if ( -f $logPathName ) {
        unless ( $DEBUG_MODE ) {
            chmod( 0666, $logPathName );
            unlink( $logPathName );
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake remove log file \"%s\".", $logPathName );
        }
    }

    # Report the log path + name to the Scheduler.
    printf( $PARENT_SOCKET "Image log pathname: buildIndex=%d, imageIndex=%d [%s]\n",
        $CURRENT_BUILD_INDEX, $CURRENT_IMAGE_INDEX, $logPathName );

    # Build the build output root path (where the built tree is really created,
    # which is often deeper than the build output).
    $buildOutputRoot = $buildParams->{"OUTPUT_ROOT_PATH"};
    $buildOutputRoot =~ s/\{OUTPUT_DIR\}/${buildOutputDir}/g;
    $buildOutputRoot =~ s/\{PLATFORM\}/$buildParams->{"PLATFORM"}/g;

    # Build the FS path (where the built FS is).
    $fsPath = $buildParams->{"OUTPUT_FS_PATH"};
    $fsPath =~ s/\{OUTPUT_ROOT_PATH\}/${buildOutputRoot}/g;
    $fsPath =~ s/\{OUTPUT_DIR\}/${buildOutputDir}/g;

    # Build the make command.
    # We take the command line template from the build parameters,
    # then we substiture the variables with their values.
    $buildCmd = $imageParams->{"MAKE_CMD"};
    $buildCmd =~ s/\{PROJECT\}/${projectName}/g;
    $buildCmd =~ s/\{PLATFORM\}/$buildParams->{"PLATFORM"}/g;
    $buildCmd =~ s/\{OUTPUT_DIR\}/${imageOutputDir}/g;
    $buildCmd =~ s/\{FS_PATH\}/${fsPath}/g;
    $buildCmd =~ s/\{DELIVER_BASE_NAME\}/${deliverBasename}/g;
    $buildCmd .= " 2>&1";

    # Open the log file for writing.
    unless ( $DEBUG_MODE ) {
        unless ( open( $logFH, ">${logPathName}" ) ) {
            LogError( $BUILDER_LOG_ID, "ERROR: Can't create the image generation log file (${logPathName}) !\n" );
            chdir( $oldWD );
            return 0;
        }
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake open log file \"%s\" for writting.", $logPathName );
    }

    # Launch the image build.
    LogMsg( $BUILDER_LOG_ID, "Generating image " . $imageParams->{"NAME"} . "..." );
    LogMsg( $BUILDER_LOG_ID, "${buildCmd}" );

    $starttime = time();

    unless ( $DEBUG_MODE ) {
        unless ( open( $cmdPipe, "${buildCmd} |" ) ) {
            LogError( $BUILDER_LOG_ID, "ERROR: Can't launch the image generation command !\n" );
            chdir( $oldWD );
            return 0;
        }
        while ( my $line = <$cmdPipe> ) {
            chomp( $line );
            print( $logFH "${line}\n" );
        }
        close( $cmdPipe );
        $cmdResult = ($? >> 8);
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake execute \"%s\".", $buildCmd );
        $cmdResult = 0;
        sleep( 2 );
    }

    $endtime = time();
    $elapsedtime = GetElapsedTimeString( $starttime, $endtime );

    # Close the log file.
    unless ( $DEBUG_MODE ) {
        close( $logFH );
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake close log file \"%s\" for writting.", $logPathName );
    }

    if ( $cmdResult == 0 ) {
        LogMsg( $BUILDER_LOG_ID, "Image compilation ok (compilation time: %s).", $elapsedtime );
        $buildResult = 1;
    }
    else {
        LogError( $BUILDER_LOG_ID, "Image compilation error, see log for details ! (compilation time: %s)", $elapsedtime );
    }

    # Rename the result images.
    foreach my $key (sort( keys(%$imageParams) )) {
        if ( $key =~ /^RENAME_OUTPUT_\d+/ ) {
            my $val = $imageParams->{$key};
            my @renameParams;
            my ($destFileName, $destFilePathName);
            my $srcFilePathName;

            @renameParams = split( /\s+/, $val );
            if ( @renameParams != 2 ) {
                LogError( $BUILDER_LOG_ID, "ERROR: Field \"%s\" in the build configuration file is malformed !", $key );
            }

            $destFileName = $renameParams[1];
            $destFileName =~ s/\{VERSION\}/${DELIVERY_VERSION}/g;
            $destFileName =~ s/\{DELIVER_BASE_NAME\}/${deliverBasename}/g;
            $destFilePathName = File::Spec->catfile( $imageOutputDir, $destFileName );

            $srcFilePathName = File::Spec->catfile( $imageOutputDir, $renameParams[0] );

            unless ( $DEBUG_MODE ) {
                if ( -f $srcFilePathName ) {
                    if ( rename( $srcFilePathName, $destFilePathName ) ) {
                        LogMsg( $BUILDER_LOG_ID, "Renaming \"%s\" to \"%s\"... Ok", $renameParams[0], $destFileName );
                    }
                    else {
                        LogMsg( $BUILDER_LOG_ID, "Renaming \"%s\" to \"%s\"... Failed !", $renameParams[0], $destFileName );
                    }
                }
                else {
                    LogError( $BUILDER_LOG_ID, "ERROR: Image file \"%s\" does not exists while trying to rename it to \"%s\" !",
                        $srcFilePathName, $destFileName );
                    $buildResult = 0;
                }
            }
            else {
                LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake rename \"%s\" to \"%s\".", $srcFilePathName, $destFilePathName );
            }
        }
    }

    # Restore the working directory.
    chdir( $oldWD );

    return $buildResult;
}


sub DeliverBuild {
    my ($build) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my $groupId;
    my $oldWD = cwd();
    my $deliveryLock;
    my $outputDir;
    my $buildDeliverPath;
    my $tarballName;
    my $tarballPathName;
    my $buildOutputRoot;
    my $fsPath;
    my $deliverBasename;
    my $deliverCmd;
    my $cmdResult;
    my $deliverResult = 0;

    # TODO: deliverResult not rigorous in this function...

    # Get the Unix group Id from the group name in the config file.
    unless ( $groupId = getgrnam( $localDefs->{"DELIVERY_GROUP"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: You don't belong to the %s UNIX group !", $localDefs->{"DELIVERY_GROUP"} );
        return 0;
    }

    # Get the build output directory path.
    $outputDir = GetBuildLocalDir( $build );

    # Build the deliver base name : take the template from the build
    # parameters and substitute the variables.
    $deliverBasename = $buildParams->{"DELIVER_BASE_NAME"};
    $deliverBasename =~ s/\{VERSION\}/${DELIVERY_VERSION}/g;

    # Build the deliver path name.
    $buildDeliverPath = File::Spec->catdir( $localDefs->{"REPOSITORY_BASE"}, $DELIVERY_VERSION, $deliverBasename );

    # Lock the delivery repository.
    LogMsg( $BUILDER_LOG_ID, "Trying to acquire a lock on the delivery repository..." );
    unless ( $deliveryLock = LockTree( $localDefs->{"REPOSITORY_BASE"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the delivery repository (%s) !", $localDefs->{"REPOSITORY_BASE"} );
        return 0;
    }
    LogMsg( $BUILDER_LOG_ID, "Lock on the delivery repository acquired !" );

    # Create the deliver directory if necessary.
    unless ( $DEBUG_MODE ) {
        unless ( -d $buildDeliverPath ) {
            unless ( mkdir( $buildDeliverPath ) ) {
                UnlockTree( $deliveryLock );
                LogError( $BUILDER_LOG_ID, "ERROR: Can't create the deliver path \"%s\" !\n", $buildDeliverPath );
                return 0;
            }
        }
        chown( -1, $groupId, $buildDeliverPath );
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake create if not exists deliver directory \"%s\".", $buildDeliverPath );
    }

    # Unlock the delivery repository.
    # Note: We unlock early, but the following does not need a lock:
    #       several process can deliver in their deliver sub directories.
    #       Only their creation must be protected.
    unless ( UnlockTree( $deliveryLock ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock delivery repository \"%s\" !", $localDefs->{"REPOSITORY_BASE"} );
    }
    LogMsg( $BUILDER_LOG_ID, "Delivery repository unlocked." );

    # Build the tarball name.
    $tarballName = $deliverBasename . ".tar.gz";

    # Build the build output root path (where the built tree is really created,
    # which is often deeper than the build output).
    $buildOutputRoot = $buildParams->{"OUTPUT_ROOT_PATH"};
    $buildOutputRoot =~ s/\{OUTPUT_DIR\}/${outputDir}/g;
    $buildOutputRoot =~ s/\{PLATFORM\}/$buildParams->{"PLATFORM"}/g;

    # Build the FS path (where the built FS is).
    $fsPath = $buildParams->{"OUTPUT_FS_PATH"};
    $fsPath =~ s/\{OUTPUT_ROOT_PATH\}/${buildOutputRoot}/g;
    $fsPath =~ s/\{OUTPUT_DIR\}/${outputDir}/g;

    # Go to the FS directory and make the tarball directly to the repository.
    $tarballPathName = File::Spec->catfile( $buildDeliverPath, $tarballName );
    $deliverCmd = sprintf( "tar zcf %s *", $tarballPathName );
    chdir( $fsPath );
    LogMsg( $BUILDER_LOG_ID, "Making tarball to the repository..." );
    LogMsg( $BUILDER_LOG_ID, $deliverCmd );
    unless ( $DEBUG_MODE ) {
        qx{ $deliverCmd };
        $cmdResult = ($? >> 8);
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake execute \"%s\".", $deliverCmd );
        $cmdResult = 0;
        sleep( 1 );
    }

    if ( $cmdResult == 0 ) {
        LogMsg( $BUILDER_LOG_ID, "Tarball can be found here: \"%s\".", File::Spec->catfile( $buildDeliverPath, $tarballName ) );
        $deliverResult = 1;
    }
    else {
        LogError( $BUILDER_LOG_ID, "ERROR: Tar error, main tarball not produced !" );
        if ( -e $tarballPathName ) {
            unlink( $tarballPathName );
        }
    }

    unless ( $DEBUG_MODE ) {
        if ( -f $tarballPathName ) {
            chown( -1, $groupId, $tarballPathName );
            chmod( 0444, $tarballPathName );
        }
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake chown/chmod \"%s\".", $tarballPathName );
    }

    # If the unstripped processes exist, make a tarball of them in the repository.
    if ( $deliverResult && -d File::Spec->catfile( $buildOutputRoot, "unstripped_processes" ) ) {
        my $destPathName = File::Spec->catfile( $buildDeliverPath, "unstripped_processes.tar.gz" );
        my $cmd = sprintf( "tar zcf %s unstripped_processes", $destPathName );

        chdir( $buildOutputRoot );
        LogMsg( $BUILDER_LOG_ID, "Making tarball of the unstripped processes to the repository..." );
        LogMsg( $BUILDER_LOG_ID, $cmd );
        unless ( $DEBUG_MODE ) {
            qx{ $cmd };
            $cmdResult = ($? >> 8);
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake execute \"%s\".", $cmd );
            $cmdResult = 0;
        }

        if ( $cmdResult == 0 ) {
            unless ( $DEBUG_MODE ) {
                if ( -f $destPathName ) {
                    chown( -1, $groupId, $destPathName );
                    chmod( 0444, $destPathName );
                }
            }
            else {
                LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake chown/chmod \"%s\".", $destPathName );
            }
        }
        else {
            LogError( $BUILDER_LOG_ID, "ERROR: Tar error, unstripped processes tarball not produced !\n" );
            if ( -e $destPathName ) {
                unlink( $destPathName );
            }
        }
    }

    # If the diag_binary directory exist, make a tarball of it in the repository.
    # TODO: Can be mutualized with unstripped processes code above (almost same code).
    if ( $deliverResult && -d File::Spec->catfile( $buildOutputRoot, "diag_binary" ) ) {
        my $destPathName = File::Spec->catfile( $buildDeliverPath, "diag_binary.tar.gz" );
        my $cmd = sprintf( "tar zcf %s diag_binary", $destPathName );

        chdir( $buildOutputRoot );
        LogMsg( $BUILDER_LOG_ID, "Making tarball of the diag binary to the repository..." );
        LogMsg( $BUILDER_LOG_ID, $cmd );
        unless ( $DEBUG_MODE ) {
            qx{ $cmd };
            $cmdResult = ($? >> 8);
        }
        else {
            LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake execute \"%s\".", $cmd );
            $cmdResult = 0;
        }

        if ( $cmdResult == 0 ) {
            unless ( $DEBUG_MODE ) {
                if ( -f $destPathName ) {
                    chown( -1, $groupId, $destPathName );
                    chmod( 0444, $destPathName );
                }
            }
            else {
                LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake chown/chmod \"%s\".", $destPathName );
            }
        }
        else {
            LogError( $BUILDER_LOG_ID, "ERROR: Tar error, diag binary tarball not produced !" );
            if ( -e $destPathName ) {
                unlink( $destPathName );
            }
        }
    }

    # Restore the working directory.
    chdir( $oldWD );

    return $deliverResult;
}


sub DeliverImage {
    my ($build, $imageParams) = @_;
    my $projectName = $build->{"ProjectName"};
    my $projectDefs = $build->{"ProjectConfig"}->{"PROJECT DEFINITION"};
    my $localDefs   = $build->{"LocalConfig"}->{"LOCAL HOST DEFINITION"};
    my $buildParams = $build->{"Build"};
    my $groupId;
    my $deliveryLock;
    my $imageOutputDir;
    my $buildOutputDir;
    my $buildDeliverPath;
    my $buildOutputRoot;
    my $fsPath;
    my $deliverBasename;
    my $buildCmd;
    my $logFH;
    my $cmdPipe;
    my $cmdResult;
    my $deliverResult = 0;

    unless ( $groupId = getgrnam( $localDefs->{"DELIVERY_GROUP"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: You don't belong to the %s UNIX group !", $localDefs->{"DELIVERY_GROUP"} );
        return 0;
    }

    # Get the build output and image output directories paths.
    $buildOutputDir = GetBuildLocalDir( $build );
    $imageOutputDir = GetImageLocalDir( $build, $imageParams );

    # Build the deliver base name : take the template from the image
    # parameters and substitute the variables.
    $deliverBasename = $imageParams->{"DELIVER_BASE_NAME"};
    $deliverBasename =~ s/\{VERSION\}/${DELIVERY_VERSION}/g;

    # Build the deliver path name.
    $buildDeliverPath = File::Spec->catdir( $localDefs->{"REPOSITORY_BASE"}, $DELIVERY_VERSION, $deliverBasename );

    # Lock the delivery repository.
    LogMsg( $BUILDER_LOG_ID, "Trying to acquire a lock on the delivery repository..." );
    unless ( $deliveryLock = LockTree( $localDefs->{"REPOSITORY_BASE"} ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't lock the delivery repository (%s) !", $localDefs->{"REPOSITORY_BASE"} );
        return 0;
    }
    LogMsg( $BUILDER_LOG_ID, "Lock on the delivery repository acquired !" );

    # Create the deliver directory if necessary.
    unless ( $DEBUG_MODE ) {
        unless ( -d $buildDeliverPath ) {
            unless ( mkdir( $buildDeliverPath ) ) {
                UnlockTree( $deliveryLock );
                LogError( $BUILDER_LOG_ID, "ERROR: Can't create the deliver path \"${buildDeliverPath}\" !\n" );
                return 0;
            }
        }
        chown( -1, $groupId, ${buildDeliverPath} );
    }
    else {
        LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake create if not exists deliver directory \"%s\".", $buildDeliverPath );
    }

    # Unlock the delivery repository.
    # Note: We unlock early, but the following does not need a lock:
    #       several process can deliver in their deliver sub directories.
    #       Only their creation must be protected.
    unless ( UnlockTree( $deliveryLock ) ) {
        LogError( $BUILDER_LOG_ID, "ERROR: Can't unlock delivery repository \"%s\" !", $localDefs->{"REPOSITORY_BASE"} );
    }
    LogMsg( $BUILDER_LOG_ID, "Delivery repository unlocked." );

    # Build the build output root path (where the built tree is really created,
    # which is often deeper than the build output).
    $buildOutputRoot = $buildParams->{"OUTPUT_ROOT_PATH"};
    $buildOutputRoot =~ s/\{OUTPUT_DIR\}/${buildOutputDir}/g;
    $buildOutputRoot =~ s/\{PLATFORM\}/$buildParams->{"PLATFORM"}/g;

    # Build the FS path (where the built FS is).
    $fsPath = $buildParams->{"OUTPUT_FS_PATH"};
    $fsPath =~ s/\{OUTPUT_ROOT_PATH\}/${buildOutputRoot}/g;
    $fsPath =~ s/\{OUTPUT_DIR\}/${buildOutputDir}/g;

    # Copy the images to the repository.
    $deliverResult = 1;
    foreach my $key (sort( keys(%$imageParams) )) {
        if ( $key =~ /^RENAME_OUTPUT_\d+/ ) {
            my $val = $imageParams->{$key};
            my @renameParams;
            my ($srcFileName, $srcFilePathName);

            @renameParams = split( /\s+/, $val );
            if ( @renameParams != 2 ) {
                LogError( $BUILDER_LOG_ID, "ERROR: Field \"%s\" in the build configuration file is malformed !", $key );
            }

            $srcFileName = $renameParams[1];
            $srcFileName =~ s/\{VERSION\}/${DELIVERY_VERSION}/g;
            $srcFileName =~ s/\{DELIVER_BASE_NAME\}/${deliverBasename}/g;
            $srcFilePathName = File::Spec->catfile( $imageOutputDir, $srcFileName );

            unless ( $DEBUG_MODE ) {
                if ( -f $srcFilePathName ) {
                    LogMsg( $BUILDER_LOG_ID, "Copy image %s to the repository...", $srcFileName );
                    RepositoryCopy( $groupId, $srcFilePathName, $buildDeliverPath );
                }
                else {
                    LogError( $BUILDER_LOG_ID, "ERROR: Image \"%s\" does not exists while trying to copy it to the repository !",
                        $srcFilePathName );
                    $deliverResult = 0;
                }
            }
            else {
                LogMsg( $BUILDER_LOG_ID, "[DEBUG]: Fake copy image \"%s\" to the repository.", $srcFileName );
            }
        }
    }

    return $deliverResult;
}

# --------------------==========  End of Builders Functions  ==========--------------------
