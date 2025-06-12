#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Spec;
use File::Path;
use Cwd;


# Environment variables and tools (can be edited)
my $DEFAULT_CT_VOB_ROOT   = "/vobs";
my $LASTDELIVERY_FILENAME = "LastDelivery.txt";

# Global variable retrieved from the Configuration file (do not edit).
# These are considered invariants during the whole life of the scripts.
my $CMD_CLEARTOOL;
my $VOB_BUILD_ROOT;
my $CC_VOB;
my $CC_STREAM;
my $CC_PROJECT_BLD;
my $PATH_REPOSITORY_BASE;
my $TRIGGER_PATH_NAME;
my $REPORT_PATH;

# Global variables.
my $PROJECT_CONFIG;
my $BATCH_BUILDS_CFG_FILE;
my $CT_VOB_ROOT;
my $CT_VOB_TYPE;

# --- Main entry ------------------------------------------------------------------------

CheckArgs();
ReadConfig();
CheckEnvironment();
chdir( File::Spec->catfile( $CT_VOB_ROOT, $VOB_BUILD_ROOT ) );

{
    my ($lastDelivery, $lastRecommended);

    $lastDelivery    = getLastDelivery();
    $lastRecommended = getLastRecommendedBL();

    print( "Last delivery is " . $lastDelivery . ".\n" );
    print( "Last recommended is " . $lastRecommended . ".\n" );

    if ( $lastDelivery ne $lastRecommended ) {
        my $reportPathName;
        my $baselineSelector;

        print( "A delivery is required !\n" );

        # Send the trigger file for report generation.
        sendReportTrigger( $lastDelivery, $lastRecommended );

        # Rebase our compilation view to the requested Baseline.
        # For snapshot view: to ensure the view is exactly what in Clearcase,
        # delete the vob and retake it from Clearcase.
        $baselineSelector = "baseline:" . $CC_PROJECT_BLD . "_" . $lastRecommended . "_" . $CC_STREAM . "\@/vobs/" . $CC_VOB;
        chdir( $CT_VOB_ROOT );
        print( "\nRebase the stream...\n" );
        system( "$CMD_CLEARTOOL rebase -baseline $baselineSelector 2>&1" );
        print( "\nComplete rebase...\n" );
        system( "$CMD_CLEARTOOL rebase -complete 2>&1" );
        if ( $CT_VOB_TYPE eq "snapshot" ) {
            print( "\nDelete the snapshot view...\n" );
            chdir( ".." );
            rmtree( $CT_VOB_ROOT );
            print( "Update the snapshot view...\n\n" );
            system( "$CMD_CLEARTOOL update -force -overwrite 2>&1" );
        }
        else {
            print( "\nDynamic view: no need to update it.\n\n" );
        }
        chdir( File::Spec->catfile( $CT_VOB_ROOT, $VOB_BUILD_ROOT ) );
        print( "\n" );

        # Generate the report path name.
        $reportPathName = "BLReport_" . $CC_PROJECT_BLD . "_" . $lastRecommended . "_" . $CC_STREAM . ".html";
        $reportPathName = File::Spec->catfile( $REPORT_PATH, $reportPathName );

        # Launch the generation !
        if ( $BATCH_BUILDS_CFG_FILE ) {
            system( "./BuildTools/delivery.pl -batchbuilds ${BATCH_BUILDS_CFG_FILE} -auto -report ${reportPathName} -waitreport ${lastRecommended} 2>&1" );
        }
        else {
            system( "./BuildTools/delivery.pl -project ${PROJECT_CONFIG} -builds OfficialBuilds.txt -auto -report ${reportPathName} -waitreport ${lastRecommended} 2>&1" );
        }

        # Update the last delivery file.
        setLastDelivery( $lastRecommended );
    }
    else {
        print( "No delivery required today.\n" );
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
                    die( "ERROR: Missing project name after -project argument !\n" );
                }
            }
            elsif ( $arg eq "-batchbuilds" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $BATCH_BUILDS_CFG_FILE = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing project name after -project argument !\n" );
                }
            }
            elsif ( $arg eq "-help" ) {
                PrintUsage();
                exit;
            }
            else {
                die( "ERROR: Unknown argument \"$arg\" !\n" );
            }
        }
        else {
            die( "ERROR: Arguments malformed !\n" );
        }

        shift @ARGV;
    }

    # Check mandatory arguments.
    unless ( $PROJECT_CONFIG ) {
        die( "ERROR: No project provided !\n" );
    }
}


sub PrintUsage {
    print( "\n  triggerDelivery.pl -project <project> [-batchbuilds <batch cfg>] [-help]\n\n" );
    print( "    -project <project>        The project name to find configuration.\n" );
    print( "    -batchbuilds <batch cfg>  An optionnal configuration file containing the batch\n" );
    print( "                              builds definitions. This argument take a full path.\n" );
    print( "                              This option is given to deliver.pl if it exists.\n" );
    print( "    -help                     Display the script usage, do nothing else.\n\n" );
}


sub CheckEnvironment {
    my $workingDir = cwd();

    # Is cleartool available ?
    unless ( -f $CMD_CLEARTOOL ) {
        die "ERROR: Cleartool not available !\n";
    }

    # Set the CT_VOB_ROOT variable.
    if ( exists $ENV{"VOBROOT"} ) {
        $CT_VOB_ROOT = $ENV{"VOBROOT"};
    }
    else {
        $CT_VOB_ROOT = $DEFAULT_CT_VOB_ROOT;
    }

    # Determine the VOB type and check its validity.
    chdir( $CT_VOB_ROOT );
    GetVOBType();
    unless ( $CT_VOB_TYPE ) {
        die "ERROR: Unknown VOB type !\n";
    }
    chdir( $workingDir );

    # Is the repository exists ?
    unless ( -d $PATH_REPOSITORY_BASE ) {
        die "ERROR: Repository does not exists !\n";
    }

    # Is Last Delivery file name exists ?
    unless ( -f File::Spec->catfile( $PATH_REPOSITORY_BASE, $LASTDELIVERY_FILENAME ) ) {
        die "ERROR: Last Delivery file does not exists in the repository !\n";
    }

    # If a Trigger file exists, delete it.
    if ( -f $TRIGGER_PATH_NAME ) {
        unlink $TRIGGER_PATH_NAME;
    }

    # Is the Report directory exists ?
    unless ( -d $REPORT_PATH ) {
        die "ERROR: Report directory does not exists !\n";
    }
}


sub ReadConfig {
    my $configPathName = File::Spec->catfile( $Bin, "config", $PROJECT_CONFIG, "Config.txt" );
    my $sectionName = undef;
    my %sectionContent = ();

    open( MYFILE, "<$configPathName" ) or
        die "ERROR: Can't open the configuration file \"$configPathName\"!\n";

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

        $PATH_REPOSITORY_BASE = $sectionContent->{"REPOSITORY_BASE"};
        if ( ! $PATH_REPOSITORY_BASE ) {
            die( "ERROR: No REPOSITORY_BASE specified in config file !\n" );
        }
    }
    elsif ( $sectionName eq "TRIGGER" ) {

        $TRIGGER_PATH_NAME = $sectionContent->{"TRIGGER_FILE_UNIX"};
        if ( ! $TRIGGER_PATH_NAME ) {
            die( "ERROR: No TRIGGER_FILE_UNIX specified in config file !\n" );
        }

        $REPORT_PATH = $sectionContent->{"REPORT_PATH_UNIX"};
        if ( ! $REPORT_PATH ) {
            die( "ERROR: No REPORT_PATH_UNIX specified in config file !\n" );
        }
    }
}


sub GetVOBType {
    my @vob_properties = `$CMD_CLEARTOOL lsview -cview -prop -full 2>&1`;

    foreach my $ctline (@vob_properties) {
        if ( $ctline =~ /^Properties:/ ) {
            if ( $ctline =~ /.* snapshot .*/ ) {
                $CT_VOB_TYPE = "snapshot";
            }
            elsif ( $ctline =~ /.* dynamic .*/ ) {
                $CT_VOB_TYPE = "dynamic";
            }
            else {
                $CT_VOB_TYPE = undef;
            }
        }
    }
}


sub getLastDelivery {
    my $lastDelivery = undef;
    my $ldFilePathName;

    $ldFilePathName = File::Spec->catfile( $PATH_REPOSITORY_BASE, $LASTDELIVERY_FILENAME );

    if ( -f $ldFilePathName ) {
        open( MYFILE, "<$ldFilePathName" ) or
            die "ERROR: Can't open last delivery version file !\n";

        while ( my $line = <MYFILE> ) {
            chomp( $line );
            if ( $line =~ /^(\w.*)$/ ) {
                $lastDelivery = $1;
            }
        }

        close( MYFILE );
    }
    else {
        die "ERROR: Can't find last delivery version file !\n";
    }

    return $lastDelivery;
}


sub getLastRecommendedBL {
    my $lastRecommended = undef;
    my $cmd;
    my $cmdReturn;

    $cmd = $CMD_CLEARTOOL . " desc -fmt %[rec_bls]CXp stream:" . $CC_STREAM . "\@/vobs/" . $CC_VOB . " 2>&1";
    $cmdReturn = `$cmd`;

    if ( $cmdReturn =~ /^baseline:${CC_PROJECT_BLD}_(\w.*)_${CC_STREAM}\@\/vobs\/${CC_VOB}$/ ) {
        $lastRecommended = $1;
    }
    else {
        die "ERROR: Unrecognized cleartool return format !\n";
    }

    return $lastRecommended;
}


sub sendReportTrigger {
    my ($fromVersion, $toVersion) = @_;

    if ( -f $TRIGGER_PATH_NAME ) {
        die "ERROR: Unexpected exitence of trigger file !\n";
    }

    open( MYFILE, ">$TRIGGER_PATH_NAME" ) or
        die "ERROR: Can't create trigger file !\n";

    print( MYFILE "From: $fromVersion\n" );
    print( MYFILE "To: $toVersion\n" );

    close( MYFILE );
}


sub setLastDelivery {
    my ($lastVersion) = @_;
    my $ldFilePathName;

    $ldFilePathName = File::Spec->catfile( $PATH_REPOSITORY_BASE, $LASTDELIVERY_FILENAME );

    if ( -f $ldFilePathName ) {
        unlink( $ldFilePathName );
    }

    open( MYFILE, ">$ldFilePathName" ) or
        die "ERROR: Can't create last delivery version file !\n";

    print( MYFILE "$lastVersion\n" );

    close( MYFILE );
}
