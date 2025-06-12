#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Spec;
use File::Path;
use Cwd;
use Cwd 'realpath';
use Net::SMTP;

my $TOOL_VERSION = "1.0.2";

# Global variable retrieved from the Configuration file (do not edit).
# These are considered invariants during the whole life of the scripts.
my $CMD_CLEARTOOL;
my $CC_VOB;
my $CC_STREAM;
my $CC_PROJECT_BLD;
my $VOB_BUILD_ROOT;
my $LOCAL_BUILD_BASE;
my $SMTP_SERVER;
my $SMTP_DOMAIN;
my $MAILING_LISTS_FILENAME;
my $MAILING_REPLYTO;
my $MAIL_SUBJECT_TEST_BUILD_INFO;
my $MAIL_SUBJECT_TEST_BUILD_ERROR;
my $VERSION_REFERENCE_COMPONENT;
my @MONITORED_STREAMS = ();

# Mail recipients lists. Filled by GetMailRecipients().
my @MAIL_RECIPIENTS = ();
my @MAIL_BCC_RECIPIENTS = ();
my @EMERGENCY_MAIL_RECIPIENTS = ();

# Global variables automatically filled during startup (do not edit)
# These are considered invariants during the whole life of the scripts.
my $PROJECT_CONFIG;
my $SNVIEW_PATH;
my $INFO_MODE = 0;

# Other global variables (more dynamic, invariance not guaranteed).
my $MY_STREAM;
my %LATEST_BASELINES = ();
my %CURRENT_BASELINES = ();

# --- Main entry ------------------------------------------------------------------------

CheckArgs();
ReadConfig();
CheckEnvironment();
GetMailRecipients();

# Get the current Clearcase stream.
# Note that we store, in fact, stream@vobs (not only stream).
unless ( $MY_STREAM = GetCurrentStream() ) {
    die( "ERROR: Can't get the stream name !\n" );
}
print( "Stream: ${MY_STREAM}\n" );

# Check if the stream were we are is the project one as defined in the config file.
# Note this script must execute on a view of the project integration stream, not a
# development stream or other sub stream.
unless ( $MY_STREAM eq "${CC_STREAM}\@/vobs/${CC_VOB}" ) {
    die( "ERROR: You are not in the project integration stream !\n" );
}

# Get the latest baselines of our stream. Store them in a global hash
# that can be used by the whole script. The keys are the component names,
# the values are the baselines.
print( "Retrieve the stream latest baselines...\n" );
unless ( GetLatestBaselines( $MY_STREAM, \%LATEST_BASELINES ) ) {
    die( "ERROR: Can't get the latest baselines !\n" );
}

# Get the current baselines of our stream (the foundation baselines).
# Store them in a global hash where the keys are the component names and
# the values are the baselines of the relevant component.
print( "Retrieve the stream current baselines...\n" );
unless ( GetCurrentBaselines( $MY_STREAM, \%CURRENT_BASELINES ) ) {
    die( "ERROR: Unable to get the foundation baselines of the current stream !\n" );
}

{
    my @newBaselines = ();
    my @modifiedModComps;
    my $needNewBL = 0;
    my $newVersion;

    # For each stream to monitor, get its latest baseline and check if it is new.
    print( "Check each monitored stream for a new baseline...\n" );
    foreach my $entry (@MONITORED_STREAMS) {
        my ($lastRecBl, $currentBl);

        unless ( $lastRecBl = GetLastRecBaseline( $entry->[0], $entry->[1] , $entry->[2] ) ) {
            die( "ERROR: Can't get the last recommended baseline of \"$entry->[0]\" !\n" );
        }
        unless ( $currentBl = $CURRENT_BASELINES{"$entry->[0]\@$entry->[2]"} ) {
            die( "ERROR: Can't get the current baseline of \"$entry->[0]\" !\n" );
        }

        # If the current stream is the reference one, get a suggested version
        # for our potential future baseline.
        if ( $entry->[0] eq $VERSION_REFERENCE_COMPONENT ) {
            unless ( $newVersion = GetSuggestedVersion( $entry->[0], $entry->[1], $entry->[2], $lastRecBl ) ) {
                die( "ERROR: Can't generate a new version number !\n" );
            }
        }

        # If this stream has a new baseline, add this baseline to the list for future reconfiguration.
        if ( $lastRecBl ne $currentBl ) {
            $needNewBL = 1;

            # Add the new baseline to the list of baseline to take during the reconfiguration.
            push( @newBaselines, $lastRecBl );

            print( "Component " . $entry->[0] . " has changed:\n" );
            print( "  Currently used  : ${currentBl}\n" );
            print( "  Last recommended: ${lastRecBl}\n" );
        }
    }

    # Get the list of our stream modifiable components that changed.
    unless ( GetChangedModComps( $MY_STREAM, \@modifiedModComps ) )  {
        die( "ERROR: Unable to get modifiable components that changed !\n" );
    }

    # Display a user feedback on modifiable components.
    if ( @modifiedModComps > 0 ) {
        print( "The following modifiable component has changed:\n" );
        foreach my $comp (@modifiedModComps) {
            print( "  ${comp}\n" );
        }
        $needNewBL = 1;
    }
    else {
        print( "No modifiable component has changed.\n" );
    }


    if ( $needNewBL ) {
        print( "\nA new Baseline is required !\n" );
        print( "Proposed new version: ${newVersion}\n\n" );

        unless ( $INFO_MODE ) {
            my $cmd;
            my $summaryFileName;

            # Try to rebase the stream.
            if ( @newBaselines > 0 ) {
                print( "Rebase the stream with new components...\n" );
                unless ( RebaseStream( @newBaselines ) ) {
                    die( "ERROR: Can't rebase the stream !\n" );
                }
            }

            # Make the baseline.
            print( "Make the baseline...\n" );
            unless ( MakeBaseline( $newVersion ) ) {
                die( "ERROR: Can't make the baseline !\n" );
            }

            # Test if the new baseline compile.
            if ( $SNVIEW_PATH ) {
                print( "Test if the new baseline compile...\n" );
                $summaryFileName = File::Spec->catfile( $LOCAL_BUILD_BASE, "TestBuildSummary_" . $$ . ".txt" );
                if ( TestCompileStream( $SNVIEW_PATH, $newVersion, $summaryFileName ) ) {
                    # All is ok, recommend the new baseline.
                    print( "Recommend the baseline...\n" );
                    unless ( RecommendBaseline( $newVersion ) ) {
                        if ( -f $summaryFileName ) {
                            unlink( $summaryFileName );
                        }
                        die( "ERROR: Can't recommend the baseline !\n" );
                    }
                }
                else {
                    my $subject = $MAIL_SUBJECT_TEST_BUILD_ERROR;
                    $subject =~ s/{VERSION}/$newVersion/g;

                    SendMaintenanceMail( $subject, \&MailContentBuildFailed, $summaryFileName );
                    if ( -f $summaryFileName ) {
                        unlink( $summaryFileName );
                    }
                    die( "ERROR: The new baseline does not compile !\n" );
                }
            }
            else {
                print( "No -snview option provided: the compilation of the new baseline will not be tested.\n" );
                print( "Note that it will not be recommended because it is not tested. Recommend it yourself..\n" );
            }

            # Remove the summary file generated during the build test.
            if ( -f $summaryFileName ) {
                unlink( $summaryFileName );
            }

            # All is ok.
            print( "Finished, all is ok.\n" );
        }
    } else {
        print( "\nNo new Baseline required.\n\n" );
    }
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
            elsif ( $arg eq "-info" ) {
                $INFO_MODE = 1;
            }
            elsif ( $arg eq "-snview" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $SNVIEW_PATH = $ARGV[0];
                }
                else {
                    die "ERROR: Missing view path after -snview argument !\n";
                }
            }
            else {
                die "ERROR: Unknown argument \"$arg\" !\n";
            }
        }

        shift @ARGV;
    }

    # Check mandatory arguments.
    unless ( $PROJECT_CONFIG ) {
        die "ERROR: No project provided !\n";
    }
}


sub PrintUsage {
    printf( "\n  autoBaseline.pl V%s\n", $TOOL_VERSION );
    print(  "\n  autoBaseline.pl -project <project> [-help] [-info] [-snview <snview path>]\n\n" );
    print(  "    -project <project>      The project name to find configuration.\n" );
    print(  "    -help                   Display the script usage, do nothing else.\n" );
    print(  "    -info                   Gives only information on a potential rebase. Do not rebase,\n" );
    print(  "                            do not make baseline, do not compile. This option is only\n" );
    print(  "                            informative and modify nothing.\n" );
    print(  "    -snview <snview path>   A path to a snapshot view for build testing.\n" );
    print(  "                            If not provided, no build will be tested. Otherwise,\n" );
    print(  "                            the view will be deleted and updated, then the builds\n" );
    print(  "                            will be tested.\n\n" );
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

    # If a snapshot view path is given, test if it exists and is a valid snapshot view.
    unless ( ! $SNVIEW_PATH || -d $SNVIEW_PATH ) {
        die( "ERROR: The given snapshot view path does not exists !\n" );
    }
}


sub ReadConfig {
    my $configPathName = File::Spec->catfile( $Bin, "config", $PROJECT_CONFIG, "Config.txt" );
    my $sectionName = undef;
    my %sectionContent = ();

    open( MYFILE, "<$configPathName" ) or
        die( "ERROR: Can't open the configuration file \"$configPathName\"!\n" );

    while ( my $line = <MYFILE> ) {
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

    close( MYFILE );
}


sub ProcessSectionContent {
    my ($sectionName, $sectionContent) = @_;

    if ( $sectionName eq "PROJECT DEFINITION" ) {

        $CMD_CLEARTOOL = $sectionContent->{"CLEARTOOL"};
        if ( ! $CMD_CLEARTOOL ) {
            die( "ERROR: No CLEARTOOL specified in config file !\n" );
        }

        $VOB_BUILD_ROOT = $sectionContent->{"VOB_BUILD_ROOT"};
        if ( ! $VOB_BUILD_ROOT ) {
            die( "ERROR: No VOB_BUILD_ROOT specified in config file !\n" );
        }

        $CC_VOB = $sectionContent->{"CC_VOB"};
        if ( ! $CC_VOB ) {
            die( "ERROR: No CC_VOB specified in config file !\n" );
        }

        $CC_STREAM = $sectionContent->{"CC_STREAM"};
        if ( ! $CC_STREAM ) {
            die( "ERROR: No CC_STREAM specified in config file !\n" );
        }

        $CC_PROJECT_BLD = $sectionContent->{"CC_PROJECT_BLD"};
        if ( ! $CC_PROJECT_BLD ) {
            die( "ERROR: No CC_PROJECT_BLD specified in config file !\n" );
        }

        $LOCAL_BUILD_BASE = $sectionContent->{"LOCAL_BUILD_BASE"};
        if ( ! $LOCAL_BUILD_BASE ) {
            die( "ERROR: No LOCAL_BUILD_BASE specified in config file !\n" );
        }
    }
    elsif ( $sectionName eq "MAIL SERVICES" ) {

        $SMTP_SERVER = $sectionContent->{"SMTP_SERVER"};
        if ( ! $SMTP_SERVER ) {
            die( "ERROR: No SMTP_SERVER specified in config file !\n" );
        }

        $SMTP_DOMAIN = $sectionContent->{"SMTP_DOMAIN"};
        if ( ! $SMTP_DOMAIN ) {
            die( "ERROR: No SMTP_DOMAIN specified in config file !\n" );
        }

        $MAILING_LISTS_FILENAME = $sectionContent->{"MAILING_LISTS_FILENAME"};
        if ( ! $MAILING_LISTS_FILENAME ) {
            die( "ERROR: No MAILING_LISTS_FILENAME specified in config file !\n" );
        }

        $MAILING_REPLYTO = $sectionContent->{"MAILING_REPLYTO"};
        if ( ! $MAILING_REPLYTO ) {
            die( "ERROR: No MAILING_REPLYTO specified in config file !\n" );
        }

        $MAIL_SUBJECT_TEST_BUILD_INFO = $sectionContent->{"SUBJECT_TEST_BUILD_INFO"};
        if ( ! $MAIL_SUBJECT_TEST_BUILD_INFO ) {
            die( "ERROR: No SUBJECT_TEST_BUILD_INFO specified in config file !\n" );
        }

        $MAIL_SUBJECT_TEST_BUILD_ERROR = $sectionContent->{"SUBJECT_TEST_BUILD_ERROR"};
        if ( ! $MAIL_SUBJECT_TEST_BUILD_ERROR ) {
            die( "ERROR: No SUBJECT_TEST_BUILD_ERROR specified in config file !\n" );
        }
    }
    elsif ( $sectionName eq "AUTO BASELINE" ) {
        my $refComponentOk = 0;

        $VERSION_REFERENCE_COMPONENT = $sectionContent->{"VERSION_REFERENCE_COMPONENT"};
        if ( ! $VERSION_REFERENCE_COMPONENT ) {
            die( "ERROR: No VERSION_REFERENCE_COMPONENT specified in config file !\n" );
        }

        # Get each monitored stream in the section (sorted in alphabetical order).
        # For each, split it into fields, and stored this fields array reference
        # to the global MONITORED_STREAMS array.
        foreach my $key ( sort( keys(%$sectionContent) ) ) {
            if ( $key =~ /^MONITORED_STREAM_\d+/ ) {
                my $val = $sectionContent->{$key};
                my @entry;

                @entry = split( /,\s+/, $val );
                push( @MONITORED_STREAMS, \@entry );

                # Validity check: if we found the reference component, set
                # a flag to true to check is it is valid after the loop.
                if ( $entry[0] eq $VERSION_REFERENCE_COMPONENT ) {
                    $refComponentOk = 1;
                }
            }
        }

        # If the reference component is not in the monitored list, this is an error.
        unless ( $refComponentOk ) {
            die( "ERROR: The VERSION_REFERENCE_COMPONENT specified in config file is not part of a monitored stream !\n" );
        }
    }
}


sub GetMailRecipients {
    my $filePathName = File::Spec->catfile( $Bin, "config", $PROJECT_CONFIG, $MAILING_LISTS_FILENAME );
    my $currentList = \@MAIL_RECIPIENTS;

    open( MYFILE, "<$filePathName" ) or
        die "ERROR: Can't open the mailing list file \"$filePathName\"!\n";

    while ( my $line = <MYFILE> ) {
        chomp( $line );
        unless ( $line =~ /^\s*$/ || $line =~ /^#.*$/ ) {
            if ( $line =~ /\[STD_TO_MAILING_LIST\]/ ) {
                $currentList = \@MAIL_RECIPIENTS;
            }
            elsif ( $line =~ /\[STD_BCC_MAILING_LIST\]/ ) {
                $currentList = \@MAIL_BCC_RECIPIENTS;
            }
            elsif ( $line =~ /\[EMERGENCY_MAILING_LIST\]/ ) {
                $currentList = \@EMERGENCY_MAIL_RECIPIENTS;
            }
            elsif ( $line =~ /\[.*\]/ ) {
                die( "ERROR: Unkown mailing lists file section, line $. !\n" );
            }
            elsif ( $line =~ /^\s*(\S+)\s*$/ )  {
                push( @$currentList, $1 );
            }
            else {
                die( "ERROR: Syntax error in the mailing lists file, line $. !\n" );
            }
        }
    }

    close( MYFILE );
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


sub GetComponentFromBL {
    my ($baseline) = @_;
    my ($cmd, @cmdResult);
    my $component;

    # Get the component from the baseline from ClearCase.
    $cmd = "${CMD_CLEARTOOL} desc -fmt %[component]Xp baseline:${baseline}";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the component from the given baseline !\n" );
        print( STDERR "       baseline: \"${baseline}\" !\n" );
        return undef;
    }

    # Cleanup the result from ClearCase (chomp it and remove the "component:" header).
    if ( $component = $cmdResult[0] ) {
        chomp( $component );
        $component =~ s/^component://;
    }
    else {
        print( STDERR "ERROR: ClearCase returns no component for the given baseline !\n" );
        print( STDERR "       baseline: \"${baseline}\" !\n" );
        return undef;
    }

    # Return the component name.
    return $component;
}


sub GetLatestBaselines {
    my ($stream, $resultHashRef) = @_;
    my ($cmd, @cmdResult);
    my @latestBaselines = ();
    my %resultHash = ();

    # Get the latest baselines of the given stream.
    $cmd = "${CMD_CLEARTOOL} desc -fmt %[latest_bls]CXp stream:${stream}";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the latest baselines of the stream !\n" );
        print( STDERR "       stream: \"${stream}\" !\n" );
        return 0;
    }
    @latestBaselines = split( /,\s+/, $cmdResult[0] );

    # Get the component of each latest baseline of the stream, and store this
    # (component => latest baseline) in a global hash.
    foreach my $latestBl (@latestBaselines) {

        # Get the component of the current latest baseline.
        $cmd = "${CMD_CLEARTOOL} lsbl -fmt %[component]p ${latestBl}";
        @cmdResult = qx{$cmd};
        if ( ($? >> 8) != 0 ) {
            print( STDERR "ERROR: Can't get the component from the baseline !\n" );
            print( STDERR "       baseline: \"${latestBl}\" !\n" );
            return 0;
        }

        # Store it in our hash: the key is the component name, the value is its latest baseline.
        $latestBl =~ s/^baseline://;
        $resultHash{$cmdResult[0]} = $latestBl;
    }

    # Copy the result to hash ref given.
    %$resultHashRef = %resultHash;

    # All is ok.
    return 1;
}


sub GetCurrentBaselines {
    my ($stream, $resultBlRef) = @_;
    my ($cmd, @cmdResult);
    my @currentBlSels;

    # Get the foundation baselines of the given stream from ClearCase.
    $cmd = "${CMD_CLEARTOOL} desc -fmt %[found_bls]CXp stream:${stream}";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the foundation baselines for the given stream !\n" );
        print( STDERR "       stream: \"${stream}\" !\n" );
        return undef;
    }
    chomp( @cmdResult );
    @currentBlSels = split( /, /, $cmdResult[0] );

    # Cleanup each returned baseline name and store it in the given result hash.
    foreach my $blSel (@currentBlSels) {
        my $bl;
        my $component;

        $bl = $blSel;
        $bl =~ s/^baseline://;
        # The key of the hash is the complete component name.
        unless ( $component = GetComponentFromBL( $bl ) ) {
            return 0;
        }

        $resultBlRef->{$component} = $bl;
    }

    # All is ok.
    return 1;
}


sub GetLastRecBaseline {
    my ($component, $stream, $vob) = @_;
    my ($cmd, @cmdResult);
    my @recBls;
    my $foundBl = undef;

    # Get the recommended baselines of the given stream.
    $cmd = "${CMD_CLEARTOOL} desc -fmt %[rec_bls]CXp stream:${stream}\@${vob}";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the recommended baselines for the given stream !\n" );
        print( STDERR "       stream: \"${stream}\@${vob}\" !\n" );
        return undef;
    }
    chomp( @cmdResult );
    @recBls = split( /,\s+/, $cmdResult[0] );

    # For each recommended baseline of the given stream,
    # find the one that match the given component.
    foreach my $recBlSel (@recBls) {
        my $currentComp;
        my $recBl;

        $recBl = $recBlSel;
        $recBl =~ s/^baseline://;
        unless ( $currentComp = GetComponentFromBL( $recBl ) ) {
            return undef;
        }

        if ( $currentComp eq "${component}\@${vob}" ) {
            $foundBl = $recBl;
            last;
        }
    }

    # If we didn't found the component in the recommended baselines of the stream,
    # search it in all the baselines that depends on the recommended baselines.
    # This is to manage the composite baselines.
    if ( ! $foundBl ) {
        foreach my $recBl (@recBls) {
            $cmd = "${CMD_CLEARTOOL} desc -fmt %[depends_on_closure]Cp ${recBl}";
            @cmdResult = qx{$cmd};
            if ( ($? >> 8) != 0 ) {
                print( STDERR "ERROR: Can't get the dependent baselines of a recommended baseline !\n" );
                print( STDERR "       recommended baseline: \"${recBl}\" !\n" );
                return undef;
            }
            chomp( @cmdResult );

            if ( $cmdResult[0] ) {
                my @dependBls = split( /,\s+/, $cmdResult[0] );

                foreach my $dependBl (@dependBls) {
                    my $currentComp;

                    unless ( $currentComp = GetComponentFromBL( $dependBl ) ) {
                        return undef;
                    }

                    if ( $currentComp eq "${component}\@${vob}" ) {
                        $foundBl = $dependBl;
                        last;
                    }
                }
            }

            if ( $foundBl ) {
                last;
            }
        }
    }

    # Return the found baseline (undef if none was found).
    return $foundBl;
}


sub GetChangedModComps {
    my ($stream, $resultCompsRef) = @_;
    my ($cmd, @cmdResult);
    my (@modComps, @latestBls);
    my @resultComps = ();

    # Get the modifiable components of the stream.
    $cmd = "${CMD_CLEARTOOL} desc -fmt %[mod_comps]Cp stream:${stream}";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the modifiable components of the stream !\n" );
        print( STDERR "       stream: \"${stream}\" !\n" );
        return 0;
    }
    @modComps = split( /,\s+/, $cmdResult[0] );

    # For each modifiable component, search the corresponding last baseline, and
    # check if it changed from the current stream.
    foreach my $modComp (@modComps) {
        my $latestBl;
        my $compModified = 1;
        my $diffLineDetected = 0;

        # Get the latest baseline of this component.
        if ( exists $LATEST_BASELINES{$modComp} ) {
            $latestBl = $LATEST_BASELINES{$modComp};
        }
        else {
            print( STDERR "ERROR: Can't find the latest baseline of the component \"${modComp}\" !\n" );
            return 0;
        }

        # Diff the stream and the baseline.
        $cmd = "${CMD_CLEARTOOL} diffbl stream:${stream} baseline:${latestBl}";
        @cmdResult = qx{$cmd};
        if ( ($? >> 8) != 0 ) {
            print( STDERR "ERROR: Can't diff the baseline and the stream !\n" );
            print( STDERR "       baseline: \"${latestBl}\" !\n" );
            print( STDERR "       stream  : \"${stream}\" !\n" );
            return 0;
        }

        # Parse the diff result. If we have two lines of the form:
        # Differences:
        #   none
        # There is no difference. Otherwise, there is at least one.
        foreach my $line (@cmdResult) {
            if ( $line =~ /^Differences:/ ) {
                $diffLineDetected = 1;
            }
            elsif ( $diffLineDetected && $line =~ /^\s+none/ ) {
                $compModified = 0;
                $diffLineDetected = 0;
                last;
            }
        }

        # If a difference was detected, add this component to the result list.
        if ( $compModified ) {
            push( @resultComps, $modComp );
        }
    }

    # Copy the list of modified components to the reference list given by the caller,
    # and return that all is ok.
    @$resultCompsRef = @resultComps;
    return 1;
}


sub GetSuggestedVersion {
    my ($refComponent, $refStream, $refVob, $refBaseline) = @_;
    my ($myVersion, $refVersion);

    # Get the project baseline (it contains our current version).
    unless ( exists $LATEST_BASELINES{$CC_PROJECT_BLD} ) {
        print( STDERR "ERROR: Can't find our project baseline in the latest stream baselines !\n" );
        return 0;
    }

    # Extract my baseline version.
    $myVersion = $LATEST_BASELINES{$CC_PROJECT_BLD};
    if ( $myVersion =~ /^${CC_PROJECT_BLD}_(.*)_${MY_STREAM}/ ) {
        $myVersion = $1;
    }
    else {
        print( STDERR "ERROR: Main baseline format unrecognised !\n" );
        print( STDERR "       baseline: \"${myVersion}\"\n" );
        return undef;
    }

    # Extract the reference Baseline version.
    if ( $refBaseline =~ /^${refComponent}_(.*)_${refStream}\@${refVob}/ ) {
        $refVersion = $1;
    }
    else {
        print( STDERR "ERROR: Reference baseline format unrecognised !\n" );
        print( STDERR "       baseline: \"${refBaseline}\"\n" );
        return undef;
    }

    # Generate a new version and return it.
    return GenerateNewVersion( $myVersion, $refVersion );
}


sub GenerateNewVersion {
    my ($currentVersion, $refVersion ) = @_;
    my ($cv_1, $cv_2, $cv_3, $cv_4 );
    my ($rv_1, $rv_2, $rv_3 );
    my $versionPrefix;
    my $resultVersion;

    # Extract the current version sub numbers.
    if ( $currentVersion =~ /^([\w\-\._]*[[:alpha:]\-\._])(\d+)\.(\d+)\.(\d+)\.(\d+)[a-z]?$/ ) {
        $versionPrefix = $1;
        $cv_1 = $2;
        $cv_2 = $3;
        $cv_3 = $4;
        $cv_4 = $5;
    } else {
        print( STDERR "ERROR: Current version has not a good format: \"${currentVersion}\" !\n" );
        return undef;
    }

    # Extract the reference version sub numbers.
    if ( $refVersion =~ /^\w(\d+)\.(\d+)\.(\d+)$/ ) {
        $rv_1 = $1;
        $rv_2 = $2;
        $rv_3 = $3;
    } else {
        print( STDERR "ERROR: Reference version has not a good format: \"${refVersion}\" !\n" );
        return undef;
    }

    # Generate the new version depending on the current version and the reference one.
    if ( ($cv_1 == $rv_1) &&
         ($cv_2 == $rv_2) &&
         ($cv_3 == $rv_3) ) {

        $resultVersion = $versionPrefix . $cv_1 . "." . $cv_2 . "." . $cv_3 . "." . ($cv_4+1);
    }
    else {
        $resultVersion = $versionPrefix . $rv_1 . "." . $rv_2 . "." . $rv_3 . "." . 0;
    }

    # Return the resulting new version.
    return $resultVersion;
}


sub RebaseStream {
    my @baselines = @_;
    my $cmd;
    my $rebaseList;

    # Display a feedback message.
    print( "\nWe are about to rebase the stream with:\n" );
    foreach my $bl (@baselines) {
        print( "  - ${bl}\n" );
    }
    print( "\n" );

    # Concatenate the baselines selectors for cleartool.
    foreach my $bl (@baselines) {
        $bl = "baseline:" . $bl;
    }
    $rebaseList = join( ",", @baselines );

    # Rebase the stream with the given foundations baselines.
    print( "Rebasing...\n" );
    $cmd = "${CMD_CLEARTOOL} rebase -baseline ${rebaseList}";
    qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't rebase the stream !\n" );
        return 0;
    }

    # Complete the rebase.
    print( "Complete rebase...\n" );
    $cmd = "${CMD_CLEARTOOL} rebase -complete";
    qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't complete the stream rebase !\n" );
        return 0;
    }

    # All is ok.
    print( "Rebase done !\n" );
    return 1;
}


sub MakeBaseline {
    my ($version) = @_;
    my $cmd;

    # Make the baseline.
    $cmd = "${Bin}/makeBaseline.pl -project ${PROJECT_CONFIG} -auto ${version}";
    system( $cmd );
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: makeBaseline.pl failed !\n" );
        return 0;
    }

    # All is ok.
    return 1;
}


sub RecommendBaseline {
    my ($version) = @_;
    my $cmd;

    # Recommend the baseline.
    $cmd = "${CMD_CLEARTOOL} chstream -recommended baseline:${CC_PROJECT_BLD}_${version}_${CC_STREAM}\@/vobs/${CC_VOB} stream:${CC_STREAM}\@/vobs/${CC_VOB}";
    system( $cmd );
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Baseline recommendation failed !\n" );
        return 0;
    }

    # All is ok.
    return 1;
}


sub TestCompileStream {
    my ($snviewPath, $version, $summaryFile) = @_;
    my ($cmd, @cmdResult);
    my $oldDir;

    # Change working directory to the snapshot view base.
    $oldDir = cwd();
    chdir( $snviewPath );

    # Update the snapshot view to reflect the stream.
    chdir( ".." );
    print( "  Removing old view...\n" );
    rmtree( $snviewPath );
    print( "  Update the view...\n" );
    $cmd = "${CMD_CLEARTOOL} update -force -overwrite";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't update the snapshot view !\n" );
        chdir( $oldDir );
        return 0;
    }

    # Change working directory to the build directory.
    chdir( File::Spec->catfile( $snviewPath, $VOB_BUILD_ROOT ) );

    # Try to compile the test builds usind deliver.pl in "buildonly" mode.
    print( "  Compilation test (this can take a while)...\n" );
    $cmd = "${Bin}/delivery.pl -project ${PROJECT_CONFIG} -auto -builds AutoTestBuilds.txt -test -summaryfile ${summaryFile} ${version}";
    @cmdResult = qx{$cmd};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: The test build failed !\n" );
        chdir( $oldDir );
        return 0;
    }

    # All is ok.
    print( "  Compilation test OK.\n" );
    chdir( $oldDir );
    return 1;
}


sub SendMaintenanceMail {
    my ($subject, $contentCallback, $contentCallbackParam) = @_;
    my $smtp;

    # Open the SMTP transaction.
    unless ( $smtp = Net::SMTP->new( $SMTP_SERVER ) ) {
        print( STDERR "MAIL ERROR: Can't create a SMTP object !\n" );
        return;
    }
    unless ( $smtp->mail( $ENV{USER} . "\@" . $SMTP_DOMAIN ) ) {
        print( STDERR "MAIL ERROR: Mail creation error !\n" );
        return;
    }
    foreach my $recipient (@EMERGENCY_MAIL_RECIPIENTS) {
        unless ( $smtp->to( $recipient ) ) {
            print( STDERR "MAIL ERROR: Impossible to declare the main recipient \"$recipient\" to the server !\n" );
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

        foreach my $recipient (@EMERGENCY_MAIL_RECIPIENTS) {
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
    $smtp->datasend( "Sender: ${MAILING_REPLYTO}\n" );
    $smtp->datasend( "Reply-To: ${MAILING_REPLYTO}\n" );
    $smtp->datasend( "Subject: ${subject}\n" );
    $smtp->datasend( "Content-Type: text/plain; charset=\"utf-8\"" );
    $smtp->datasend( "\n" );

    # Delegate the main mail content to the given callback function.
    &$contentCallback( $smtp, $contentCallbackParam );

    # Close the SMTP transaction.
    $smtp->dataend();
    $smtp->quit();
}


sub MailContentBuildFailed {
    my ($smtp, $summaryFileName) = @_;

    # Send a first explanation of what this mail is.
    $smtp->datasend( "This new baseline has been automatically generated, and it does not compile.\n" );
    $smtp->datasend( "Please see compilation logs to see what is the problem, and fix it for the next\n" );
    $smtp->datasend( "baseline.\n\n" );

    # Check is the summary file exists.
    unless ( -f $summaryFileName ) {
        $smtp->datasend( "  Sorry, no build diagnostic available. This should be because a step of\n" );
        $smtp->datasend( "autoBaseline.pl failed before compilation test. See the auto baseline logs.\n\n" );
        return;
    }

    # Put a summary diagnostic in the mail.
    unless ( open( MYFILE, "<${summaryFileName}" )  ) {
        print( STDERR "WARNING: Can't open the test build summary file \"${summaryFileName}\" !\n" );
        return;
    }

    while ( my $line = <MYFILE> ) {
        my @fields;
        chomp( $line );

        @fields = split( /,/, $line );

        if ( $fields[1] eq "Failed" ) {
            $smtp->datasend( "  Build " . $fields[0] . " failed. See log file:\n" );
            $smtp->datasend( "    " . $fields[2] . "\n\n" );
        }
        else {
            $smtp->datasend( "  Build " . $fields[0] . " is OK.\n\n" );
        }
    }

    close( MYFILE );
}
