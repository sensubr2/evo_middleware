#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Spec;
use File::Copy;
use Cwd;


# Environment variables and tools (can be edited)

# Global variable retrieved from the Configuration file (do not edit).
# These are considered invariants during the whole life of the scripts.
my $TRIGGER_PATH_NAME      = undef;
my $REPORT_PATH            = undef;
my $CC_VOB                 = undef;
my $CC_STREAM              = undef;
my $CC_PROJECT_BLD         = undef;
my $PROJECT_CQ             = undef;
my $BL_REPORT_WORKINGDIR   = undef;
my $BL_REPORT_RESULT       = undef;
my $BL_REPORT_CMD          = undef;

# Global variables.
my $PROJECT_CONFIG         = undef;
my $BL_VERSION_SOURCE      = undef;
my $BL_VERSION_DESTINATION = undef;


# --- Main entry ------------------------------------------------------------------------

&CheckArgs();
&ReadConfig();
&CheckEnvironment();

while ( 1 ) {
    &waitTrigger();
    &readTrigger();

    print( "New report requested between $BL_VERSION_SOURCE and $BL_VERSION_DESTINATION.\n" );
    &doReport();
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
                &PrintUsage();
                exit;
            }
            else {
                die "ERROR: Unknown argument \"$arg\" !\n";
            }
        }
        else {
            die "ERROR: Unknown argument \"$arg\" !\n";
        }

        shift @ARGV;
    }

    # Check mandatory arguments.
    unless ( $PROJECT_CONFIG ) {
        die "ERROR: No project provided !\n";
    }
}


sub PrintUsage {
    printf "\n  monitorBLReport.pl -project <project> [-help]\n\n";
    printf "    -project <project>   The project name to find configuration.\n";
    printf "    -help                Display the script usage, do nothing else.\n\n";
}


sub CheckEnvironment {

    # Currently nothing.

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
                    &ProcessSectionContent( $sectionName, \%sectionContent );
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
        &ProcessSectionContent( $sectionName, \%sectionContent );
    }

    close( MYFILE );
}


sub ProcessSectionContent {
    my ($sectionName, $sectionContent) = @_;

    if ( $sectionName eq "PROJECT DEFINITION" ) {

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

        $PROJECT_CQ = $sectionContent->{"PROJECT_CQ"};
        if ( ! $PROJECT_CQ ) {
            die( "ERROR: No PROJECT_CQ specified in config file !\n" );
        }
    }
    elsif ( $sectionName eq "BASELINE REPORT" ) {

        $BL_REPORT_WORKINGDIR = $sectionContent->{"BL_REPORT_WORKINGDIR"};
        if ( ! $BL_REPORT_WORKINGDIR ) {
            die( "ERROR: No BL_REPORT_WORKINGDIR specified in config file !\n" );
        }

        $BL_REPORT_RESULT = $sectionContent->{"BL_REPORT_RESULT"};
        if ( ! $BL_REPORT_RESULT ) {
            die( "ERROR: No BL_REPORT_RESULT specified in config file !\n" );
        }

        $BL_REPORT_CMD = $sectionContent->{"BL_REPORT_CMD"};
        if ( ! $BL_REPORT_CMD ) {
            die( "ERROR: No BL_REPORT_CMD specified in config file !\n" );
        }
    }
    elsif ( $sectionName eq "TRIGGER" ) {

        $TRIGGER_PATH_NAME = $sectionContent->{"TRIGGER_FILE_WINDOWS"};
        if ( ! $TRIGGER_PATH_NAME ) {
            die( "ERROR: No TRIGGER_FILE_WINDOWS specified in config file !\n" );
        }

        $REPORT_PATH = $sectionContent->{"REPORT_PATH_WINDOWS"};
        if ( ! $REPORT_PATH ) {
            die( "ERROR: No REPORT_PATH_WINDOWS specified in config file !\n" );
        }
    }
}


sub waitTrigger {

    # Wait for the trigger file existence.
    until ( -f "$TRIGGER_PATH_NAME" ) {
        sleep( 30 );
        print( "Check trigger...\n" );
    }
    print( "Triggered !\n" );

}


sub readTrigger {

    # Preventive pause to be sure the file content is completely written.
    sleep( 1 );

    # Open the trigger file.
    open( MYFILE, "<$TRIGGER_PATH_NAME" ) or
        die "ERROR: Can't open trigger !\n";

    # Read it and extract the BL versions.
    while ( my $line = <MYFILE> ) {
        chomp( $line );
        if ( $line =~ /^From: (\w.*)$/ ) {
            $BL_VERSION_SOURCE = $1;
        }
        elsif ( $line =~ /^To: (\w.*)$/ ) {
            $BL_VERSION_DESTINATION = $1;
        }
    }

    # Close the trigger file and delete it.
    close( MYFILE );
    unlink $TRIGGER_PATH_NAME;
}


sub doReport {
    my $backupWD = cwd();
    my $cmd;
    my $reportPathName;

    # The report script need to be executed from a particular directory.
    chdir( $BL_REPORT_WORKINGDIR );

    # Generate the report script command line.
    $cmd = $BL_REPORT_CMD;
    $cmd =~ s/\{CC_VOB\}/${CC_VOB}/g;
    $cmd =~ s/\{CC_STREAM\}/${CC_STREAM}/g;
    $cmd =~ s/\{CC_PROJECT_BLD\}/${CC_PROJECT_BLD}/g;
    $cmd =~ s/\{BL_VERSION_SOURCE\}/${BL_VERSION_SOURCE}/g;
    $cmd =~ s/\{BL_VERSION_DESTINATION\}/${BL_VERSION_DESTINATION}/g;
    $cmd =~ s/\{PROJECT_CQ\}/${PROJECT_CQ}/g;

    # Launch the report generation.
    print( "$cmd\n" );
    system( $cmd );

    # Copy the report file to the common location.
    $reportPathName = "BLReport_" . $CC_PROJECT_BLD . "_" . $BL_VERSION_DESTINATION . "_" . $CC_STREAM . ".html";
    $reportPathName = File::Spec->catfile( $BL_REPORT_RESULT, $reportPathName );
    if ( -f $reportPathName ) {
        copy( $reportPathName, $REPORT_PATH );
    }
    else {
        print( "ERROR: Can't find the BL report \"$reportPathName\" !\n" );
    }

    # Restore the original Working Directory and quit.
    chdir( $backupWD );
}
