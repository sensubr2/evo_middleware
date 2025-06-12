#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Find;
use File::Copy;
use File::Path;
use Cwd;
use Cwd 'realpath';

my $TOOL_VERSION = "1.2.6";

# Environment variables and tools (can be edited)

# Global variable retrieved from the Configuration file (do not edit).
# These are considered invariants during the whole life of the scripts.
my $CMD_CLEARTOOL;
my $CC_VOB;
my $CC_BASELINE_PREFIX;
my $VOB_BUILD_ROOT;
my $PATH_TMP_BASE;
my $VERSION_FILENAME;
my $VERSION_ROOT_PATH;
my $PROJECT_CQ;

# Global variables automatically filled during startup (do not edit)
# These are considered invariants during the whole life of the scripts.
my $PROJECT_CONFIG;
my $BASELINE_NAME;
my $BASELINE_PREFIX;
my $BLCOMMENT_FILENAME;
my $USER_BASELINE_PREFIX;
my @USER_BASELINE_VERSION;
my $PATH_TMP;
my $TEST_MODE      = 0;
my $AUTO_MODE      = 0;
my $UPDATE_VERSION = 1;

# Misc. global variables.
my $IS_ACTIVITY_GENERATED = 0;

# --- Main entry ------------------------------------------------------------------------

CheckArgs();
ReadConfig();
CheckEnvironment();

# Create the temp directory.
$PATH_TMP = File::Spec->catfile( $PATH_TMP_BASE, "MakeBaseline_" . $ENV{"USER"} );
if ( -d $PATH_TMP ) {
    print( "Delete an old tmp directory...\n" );
    if ( 0 == rmtree( $PATH_TMP ) ) {
        die "ERROR: Can't remove the tmp directory \"${PATH_TMP}\" !\n";
    }
}
unless ( mkdir $PATH_TMP ) {
    die "ERROR: Can't create the temp directory \"${PATH_TMP}\" !\n";
}

# If a comment file exists, filter it to the tmp directory.
if ( $BLCOMMENT_FILENAME ) {
    FilterCommentFile();
}

# If a comment file exists, display the comment to the user and ask to continue.
# Otherwise, proceed without displaying and asking anything to the user.
if ( ! $BLCOMMENT_FILENAME || DisplayComment() ) {

    # Modify version files in Clearcase.
    if ( $UPDATE_VERSION ) {
        ModifyVersionFiles();
        CheckIn();
    }

    # Interractively ask the user to make the baseline.
    # (if auto mode, force the baseline creation).
    my $questionLoop = 1;
    my $makebaseline = 0;
    if ( $AUTO_MODE ) {
        $makebaseline = 1;
    }
    else {
        while ( $questionLoop ) {
            print( "\nDo you want to make the Baseline ? (y/n) " );
            my $userAnswer = <>;
            chomp $userAnswer;
            if ( $userAnswer eq "y" ) {
                $questionLoop = 0;
                $makebaseline = 1;
            }
            elsif ( $userAnswer eq "n" ) {
                $questionLoop = 0;
            }
        }
    }

    # Make the Baseline.
    if ( $makebaseline ) {
        MakeBaseline();
    }
    else {
        print( "No baseline was set.\n" );
    }
}
else {
    print( "Abort.\n" );
}

# Remove the temp directory.
print( "Delete the tmp directory...\n" );
if ( 0 == rmtree( $PATH_TMP ) ) {
    die "ERROR: Can't cleanup the tmp directory \"${PATH_TMP}\" !\n";
}

# All is ok.
exit( 0 );

# --- End main entry --------------------------------------------------------------------

sub CheckArgs {
    # Parse each arguments to extract and manage options.
    while ( @ARGV > 0 ) {
        my $arg = $ARGV[0];

        if ( $arg =~ /^-.*/ ) {
            if ( $arg eq "-project" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $PROJECT_CONFIG = $ARGV[0];
                }
                else {
                    die "ERROR: Missing project name after -project argument !\n";
                }
            }
            elsif ( $arg eq "-help" ) {
                PrintUsage();
                exit;
            }
            elsif ( $arg eq "-test" ) {
                $TEST_MODE = 1;
            }
            elsif ( $arg eq "-auto" ) {
                $AUTO_MODE = 1;
            }
            elsif ( $arg eq "-noversion" ) {
                $UPDATE_VERSION = 0;
            }
            elsif ( $arg eq "-comment" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $BLCOMMENT_FILENAME = realpath( $ARGV[0] );
                }
                else {
                    die "ERROR: Missing comment file after -comment argument !\n";
                }
            }
            else {
                die "ERROR: Unknown argument \"$arg\" !\n";
            }
        }
        else {
            if ( @ARGV == 1 ) {
                $BASELINE_NAME = $arg;
            }
            else {
                die "ERROR: Arguments malformed !\n";
            }
        }

        shift @ARGV;
    }

    # Check mandatory arguments.
    unless ( $PROJECT_CONFIG ) {
        die "ERROR: No project provided !\n";
    }

    unless ( $BASELINE_NAME ) {
        die "ERROR: No delivery version provided !\n";
    }

    unless ( ExtractVersion( $BASELINE_NAME ) ) {
        die "ERROR: Baseline name malformed !\n";
    }
}


sub PrintUsage {
    printf( "\n  makeBaseline.pl V%s\n", $TOOL_VERSION );
    print(  "\n  makeBaseline.pl -project <project> [-help] [-auto] [-noversion] [-comment <comment file>]\n" );
    print(  "                  <baseline version>\n\n" );
    print(  "    -project <project>       The project name to find configuration.\n" );
    print(  "    -help                    Display the script usage, do nothing else.\n" );
    print(  "    -test                    Test mode, for debug purpose. Only display info and commands\n" );
    print(  "                             but don't execute them and don't make any baseline.\n" );
    print(  "    -auto                    Suppress all interactivity and make automatic choices.\n" );
    print(  "    -noversion               Do not change the version files.\n" );
    print(  "    -comment <comment file>  An ASCII file containing the baseline comments.\n" );
    print(  "    <baseline version>       Baseline version (for example: 57.0.14.2). A prefix is\n" );
    print(  "                             also accepted (for example: U57.0.14.2), however it is\n" );
    print(  "                             now considered obsolete and should be provided in the\n" );
    print(  "                             configuration file instead (CC_BASELINE_PREFIX key).\n\n" );
}


sub CheckEnvironment {
    my $workingDir = cwd();

    # Is this script executed from the project build directory ?
    unless ( $workingDir =~ m:.*${VOB_BUILD_ROOT}$: ) {
        die( "ERROR: This script must be executed from the \"${VOB_BUILD_ROOT}\" build directory !\n" );
    }

    # Is cleartool available ?
    unless ( -f $CMD_CLEARTOOL ) {
        die( "ERROR: Cleartool not available !\n" );
    }

    # Is the Baseline comment file exists ?
    if ( $BLCOMMENT_FILENAME && ! -f $BLCOMMENT_FILENAME ) {
        die( "ERROR: Can't find the comment file !\n" );
    }

    # Choose the baseline prefix to use (priority to the configuration file).
    # If no baseline prefix is defined in the configuration file nor
    # in the baseline version argument, can't do anything !
    if ( $CC_BASELINE_PREFIX || $USER_BASELINE_PREFIX ) {
        $BASELINE_PREFIX = $CC_BASELINE_PREFIX ? $CC_BASELINE_PREFIX : $USER_BASELINE_PREFIX;
    }
    else {
        die( "ERROR: You didn't provided a baseline prefix in the baseline version argument, and your configuration file don't have one defined neither !\n" );
    }

    # If there is a baseline prefix in the config file and the user also provide one in
    # the last argument and both don't match, print a warning saying to the user that
    # its prefix will not be used.
    if ( $CC_BASELINE_PREFIX && $USER_BASELINE_PREFIX ) {
        if ( $CC_BASELINE_PREFIX ne $USER_BASELINE_PREFIX ) {
            printf( STDERR "WARNING: You give a baseline prefix (%s) that don't match the project baseline\n         prefix defined in the configuration file (%s).\n",
                $USER_BASELINE_PREFIX, $CC_BASELINE_PREFIX );
            printf( STDERR "         Prefix \"%s\" will be used instead of yours.\n", $CC_BASELINE_PREFIX );
        }
    }
}


sub ReadConfig {
    my $configPathName = File::Spec->catfile( $Bin, "config", $PROJECT_CONFIG, "Config.txt" );
    my $sectionName = undef;
    my %sectionContent = ();
    my $cfgFile;

    open( $cfgFile, "<$configPathName" ) or
        die "ERROR: Can't open the configuration file \"$configPathName\"!\n";

    while ( my $line = <$cfgFile> ) {
        chomp( $line );
        unless ( $line =~ /^\s*$/ || $line =~ /^#.*$/ ) {
            if ( $line =~ /^\[(.*)\]/ ) {
                if ( $sectionName ) {
                    ProcessSectionContent( $sectionName, \%sectionContent );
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
        ProcessSectionContent( $sectionName, \%sectionContent );
    }

    close( $cfgFile );
}


sub ProcessSectionContent {
    my ($sectionName, $sectionContent) = @_;

    if ( $sectionName eq "PROJECT DEFINITION" ) {

        $CMD_CLEARTOOL = $sectionContent->{"CLEARTOOL"};
        if ( ! $CMD_CLEARTOOL ) {
            die( "ERROR: No CLEARTOOL specified in config file !\n" );
        }

        $CC_VOB = $sectionContent->{"CC_VOB"};
        if ( ! $CC_VOB ) {
            die( "ERROR: No CC_VOB specified in config file !\n" );
        }

        $CC_BASELINE_PREFIX = $sectionContent->{"CC_BASELINE_PREFIX"};

        $VOB_BUILD_ROOT = $sectionContent->{"VOB_BUILD_ROOT"};
        if ( ! $VOB_BUILD_ROOT ) {
            die( "ERROR: No VOB_BUILD_ROOT specified in config file !\n" );
        }

        $PATH_TMP_BASE = $sectionContent->{"TMP_BASE"};
        if ( ! $PATH_TMP_BASE ) {
            die( "ERROR: No TMP_BASE specified in config file !\n" );
        }

        $VERSION_FILENAME = $sectionContent->{"VERSION_FILENAME"};
        if ( ! $VERSION_FILENAME ) {
            die( "ERROR: No VERSION_FILENAME specified in config file !\n" );
        }

        $VERSION_ROOT_PATH = $sectionContent->{"VERSION_ROOT_PATH"};
        if ( ! $VERSION_ROOT_PATH ) {
            die( "ERROR: No VERSION_ROOT_PATH specified in config file !\n" );
        }

        $PROJECT_CQ = $sectionContent->{"PROJECT_CQ"};
        if ( ! $PROJECT_CQ ) {
            die( "ERROR: No PROJECT_CQ specified in config file !\n" );
        }
    }
}


sub FilterCommentFile {
    my ($srcFile, $dstFile);
    my $tmpCommentFilename = File::Spec->catfile( ${PATH_TMP}, "comment.txt" );

    # Open the original comment file for reading.
    open( $srcFile, "<${BLCOMMENT_FILENAME}" ) or
        die "ERROR: Can't open the comment file !\n";

    # Open the new destination comment file for writing.
    open( $dstFile, ">${tmpCommentFilename}" ) or
        die "ERROR: Can't create tmp file \"${tmpCommentFilename}\" !\n";

    # Transform the input file to the destination file:
    #   - Convert to Unix (LF)
    while ( my $line = <$srcFile> ) {
        $line =~ s/\r?\n|\r/\n/g;
        print( $dstFile "$line" );
    }

    # Close both files.
    close( $dstFile );
    close( $srcFile );
}


sub DisplayComment {
    my $commentFile;
    my $tmpCommentFilename = File::Spec->catfile( ${PATH_TMP}, "comment.txt" );
    my $userAnswer;
    my $questionLoop = 1;
    my $returnval = 0;

    # Open the filtered comment file for reading.
    open( $commentFile, "<${tmpCommentFilename}" ) or
        die "ERROR: Can't open the filtered comment file \"${tmpCommentFilename}\" !\n";

    # Display the comment to the user.
    printf( "\nYou are about to create the Baseline %s with the following comment:\n\n", getBaselineName() );
    print( "----- Baseline Comment ----------------------------------------------\n" );
    while ( my $line = <$commentFile> ) {
        print( "$line" );
    }
    print( "---------------------------------------------------------------------\n" );

    # Ask the user if it is ok, or force to ok if auto mode.
    if ( $AUTO_MODE ) {
        $returnval = 1;
    }
    else {
        while ( $questionLoop ) {
            print( "\nDo you want to proceed ? (y/n) " );
            $userAnswer = <>;
            chomp $userAnswer;
            if ( $userAnswer eq "y" ) {
                $questionLoop = 0;
                $returnval = 1;
            }
            elsif ( $userAnswer eq "n" ) {
                $questionLoop = 0;
            }
        }
    }

    # Close the file.
    close( $commentFile );

    return $returnval;
}


sub ModifyVersionFiles {

    find( \&FoundVersionFile, glob($VERSION_ROOT_PATH) );

}


sub FoundVersionFile {

    if ( /^${VERSION_FILENAME}$/ ) {
        my ($cmd, @cmdResult);
        my $newVersion = sprintf( "%s.%s%s.%s",
            $USER_BASELINE_VERSION[0], $USER_BASELINE_VERSION[1],
            $USER_BASELINE_VERSION[2], $USER_BASELINE_VERSION[3] );
        my $fileChanged = 0;
        my $tmpFileName = $_ . "_tmp";
        my ($srcFile, $dstFile);

        # Open the version file for reading.
        open( $srcFile, "<$_" ) or
            die( "ERROR: Can't open version file \"$File::Find::name\" !\n" );

        # Open a temporary file for writing.
        open( $dstFile, ">" . $tmpFileName ) or
            die( "ERROR: Can't create tmp version file !\n" );

        # Create the temporary file with modifications.
        while ( my $line = <$srcFile> ) {
            chomp $line;

            if ( $line =~ /^NDS_SW_VERSION\s+=\s+\"([[:alnum:]]+-(?:\d+-|\d))(\d+)\.(\d+)\.(\d+[[:alpha:]]?)\"/ ) {
                my $oldVersion = sprintf( "%s.%s.%s", $2, $3, $4 );
                if ( $oldVersion ne $newVersion ) {
                    CreateActivity();
                    $fileChanged = 1;
                }
                printf( $dstFile "NDS_SW_VERSION = \"%s%s\"\n", $1, $newVersion );
            }
            else {
                printf( $dstFile "%s\n", $line );
            }
        }

        # Close both files.
        close( $dstFile );
        close( $srcFile );

        # If the file has changed, commit it.
        # Otherwise, delete the temporary file.
        if ( $fileChanged ) {
            if ( $TEST_MODE ) {
                printf( "[Test mode]: File \"%s\" would normally be changed to:\n", $File::Find::name );
                print( "-----\n" );

                open( $srcFile, "<$tmpFileName" ) or
                    die( "ERROR: Can't open file \"$tmpFileName\" !\n" );

                while( my $line = <$srcFile> ) {
                    print( $line );
                }

                close( $srcFile );
                print( "-----\n" );

                unlink( $tmpFileName );
            }
            else {
                print "Modifying \"$File::Find::name\"...\n";

                # Check out the original file.
                $cmd = "${CMD_CLEARTOOL} co -nc $_";
                @cmdResult = qx{$cmd};
                if ( ($? >> 8) != 0 ) {
                    die( "ERROR: Can't check out file \"$_\" !\n" );
                }

                # Substitute the original file with the temporary one.
                move( $tmpFileName, $_ );
            }
        }
        else {
            unlink( $tmpFileName );
        }
    }
}


sub CreateActivity {
    my ($cmd, @cmdResult);
    my $activityName;

    unless ( $IS_ACTIVITY_GENERATED ) {
        # Get the user stream name.
        my $userStream = GetCurrentStream();
        $userStream =~ s/(.*)@.*/$1/; # Remove the VOB part of the stream selector.
        unless ( $userStream ) {
            die( "ERROR: Can't determine the user Clearcase stream !\n" );
        }

        # Create the activity name.
        $activityName = sprintf( "MSCQ%s_Update_baseline_version_of_%s_for_stream_%s",
            $PROJECT_CQ, getBaselineName(), $userStream );

        # Create the Clearcase activity.
        $cmd = "${CMD_CLEARTOOL} mkact ${activityName}";
        if ( $TEST_MODE ) {
            printf( "[Test mode]: Would normally create a clearcase activity with:\n%s\n", $cmd );
        }
        else {
            @cmdResult = qx{$cmd};
            if ( ($? >> 8) != 0 ) {
                die( "ERROR: Can't create the Clearcase activity !\n" );
            }
        }

        # Give an headline to the activity.
        $cmd = "${CMD_CLEARTOOL} chact -headline \"${activityName}\" activity:${activityName}\@/vobs/${CC_VOB}";
        if ( $TEST_MODE ) {
            printf( "[Test mode]: Would normally change the clearcase activity headline with:\n%s\n", $cmd );
        }
        else {
            @cmdResult = qx{$cmd};
            if ( ($? >> 8) != 0 ) {
                # Try to delete the activity before quiting.
                $cmd = "${CMD_CLEARTOOL} rmactivity activity:${activityName}\@/vobs/${CC_VOB}";
                @cmdResult = qx{$cmd};
                die( "ERROR: Can't change the Clearcase activity !\n" );
            }
        }

        # Set the activity creation flag to true.
        $IS_ACTIVITY_GENERATED = 1;
    }
}


sub CheckIn {

    if ( $IS_ACTIVITY_GENERATED && ! $TEST_MODE ) {
        my ($cmd, @cmdResult);

        # Check in the file.
        $cmd = "${CMD_CLEARTOOL} ci -nc -cact";
        @cmdResult = qx{$cmd};
        if ( ($? >> 8) != 0 ) {
            die( "ERROR: Can't check in the Clearcase activity !\n" );
        }
    }
}


sub GetCurrentStream {
    my ($cmd, @cmdResult);
    my $stream;
    my $oid;

    # Get the config spec from Clearcase.
    $cmd = "${CMD_CLEARTOOL} catcs";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the config spec !\n" );
        return undef;
    }

    # Extract the stream oid.
    foreach my $line (@cmdResult) {
        if ( $line =~ /^identity UCM.Stream (oid:\S+)\s+.*$/ ) {
            $oid = $1;
            last;
        }
    }

    unless ( $oid ) {
        print( STDERR "ERROR: Can't find the stream oid in the config spec !\n" );
        return undef;
    }

    # Get the stream name from its oid.
    $cmd = "${CMD_CLEARTOOL} desc -fmt %[name]Xp ${oid}";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the stream name from the config spec oid !\n" );
        return undef;
    }
    $stream = $cmdResult[0];
    chomp( $stream );
    $stream =~ s/^stream://;

    # All is ok, return the found stream.
    return $stream;
}


sub ExtractVersion {
    my ($versionStr) = @_;

    if ( $versionStr =~ /^([\w\-\._]*[[:alpha:]\-\._])(\d+)\.(\d+)\.(\d+)\.(\d+[[:alpha:]]?)$/ ) {
        $USER_BASELINE_PREFIX = $1;
        @USER_BASELINE_VERSION = ( $2, $3, $4, $5 );
        return 1;
    }
    elsif ( $versionStr =~ /^(\d+)\.(\d+)\.(\d+)\.(\d+[[:alpha:]]?)$/ ) {
        @USER_BASELINE_VERSION = ( $1, $2, $3, $4 );
        return 1;
    }
    else {
        return 0;
    }
}


sub getBaselineName {
    return sprintf( "%s%s.%s.%s.%s", $BASELINE_PREFIX,
        $USER_BASELINE_VERSION[0], $USER_BASELINE_VERSION[1],
        $USER_BASELINE_VERSION[2], $USER_BASELINE_VERSION[3] );
}


sub MakeBaseline {
    my ($cmd, @cmdResult);
    my $blName = getBaselineName();

    # Build the cleartool command (with or without comment file
    # depending if the user gives one).
    if ( $BLCOMMENT_FILENAME ) {
        my $tmpCommentFilename = File::Spec->catfile( ${PATH_TMP}, "comment.txt" );

        $cmd = "${CMD_CLEARTOOL} mkbl -cfile ${tmpCommentFilename} ${blName}";
    }
    else {
        $cmd = "${CMD_CLEARTOOL} mkbl ${blName}";
    }

    # Create the Baseline.
    if ( $TEST_MODE ) {
        printf( "[Test mode]: Would normally create a baseline with:\n%s\n", $cmd );
    }
    else {
        print( "Create the baseline...\n" );
        @cmdResult = qx{ $cmd };
        if ( ($? >> 8) != 0 ) {
            print( STDERR "ERROR: Can't create the baseline !\n" );
            print( STDERR "       Cleartool says:\n" );
            print( STDERR "--------------------------------------------------------------------------------\n" );
            print( STDERR @cmdResult );
            print( STDERR "--------------------------------------------------------------------------------\n" );
            die( "Exit with error (no baseline created) !\n" );
        }
    }
}
