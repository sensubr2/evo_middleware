#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Spec;
use File::Basename;

my $TOOL_VERSION = "1.0.0";

# Global variables automatically filled during startup (do not edit)
# These are considered invariants during the whole life of the scripts.
my $PROJECT_CONFIG;
my $PROJECT;
my $LIST_PROJECTS_MODE = 0;

# --- Main entry ------------------------------------------------------------------------

# Extract and check arguments.
CheckArgs();

# If list mode requested by the user, just
# list the possible projects and quit.
if ( $LIST_PROJECTS_MODE ) {
    ListProjects();
    exit( 0 );
}

# Load the project configuration file.
unless ( $PROJECT_CONFIG = ReadConfig(
        File::Spec->catfile( $Bin, "config", $PROJECT, "Config.txt" ),
        [ "REMOTE BUILD" ] ) ) {
    die( "ERROR: Unable to get the project configuration !\n" );
}

# Check configuration file content and environment.
CheckEnvironment() or die("\n");

# Set an interrupt handler for cleanup while exit unexpectidely.
$SIG{INT} = \&InterruptHandler;

# Write the communication file to the remote location.
SendTriggerFile() or die("\n");
printf( "Your request has been successfully transmitted to the server.\n" );

# --- End main entry --------------------------------------------------------------------

sub CheckArgs {
    # Parse each arguments to extract and manage options.
    while ( @ARGV > 0 ) {
        my $arg = $ARGV[0];

        if ( $arg =~ /^-.*/ ) {
            if ( $arg eq "-project" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $PROJECT = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing project name after -project argument !\n" );
                }
            }
            elsif ( $arg eq "-help" ) {
                PrintUsage();
                exit;
            }
            elsif ( $arg eq "-l" ) {
                $LIST_PROJECTS_MODE = 1;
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
    unless ( $PROJECT || $LIST_PROJECTS_MODE ) {
        die( "ERROR: No project provided !\n" );
    }
}


sub PrintUsage {
    printf( "\n  remoteBuild.pl V%s\n\n", $TOOL_VERSION );
    print(  "  Usage:\n" );
    print(  "    remoteBuild.pl -project <project> [-help] [-l]\n\n" );
    print(  "      -project <project>    The project name to find configuration.\n" );
    print(  "      -help                 Display the script usage, do nothing else.\n" );
    print(  "      -l                    List the possible values for -project option.\n\n" );
}


sub CheckEnvironment {
    my $result = 1;
    my $remoteCfg = $PROJECT_CONFIG->{"REMOTE BUILD"};

    # Check that all needed configuration keys are here.
    if ( $remoteCfg ) {
        unless ( $remoteCfg->{"REMOTE_PROJECT"} ) {
            print( STDERR "ERROR: No REMOTE_PROJECT key in REMOTE BUILD section of the configuration file !\n" );
            $result = 0;
        }
        unless ( $remoteCfg->{"REMOTE_USER"} ) {
            print( STDERR "ERROR: No REMOTE_USER key in REMOTE BUILD section of the configuration file !\n" );
            $result = 0;
        }
        unless ( $remoteCfg->{"REMOTE_HOST"} ) {
            print( STDERR "ERROR: No REMOTE_HOST key in REMOTE BUILD section of the configuration file !\n" );
            $result = 0;
        }
        unless ( $remoteCfg->{"REMOTE_PATH"} ) {
            print( STDERR "ERROR: No REMOTE_PATH key in REMOTE BUILD section of the configuration file !\n" );
            $result = 0;
        }
    }
    else {
        print( STDERR "ERROR: No section REMOTE BUILD in the configuration file !\n" );
        $result = 0;
    }

    # Check existence of "/tmp", on which this script depend on.
    unless ( -d "/tmp" ) {
        print( STDERR "ERROR: No \"/tmp\" directory exists on this system !\n" );
        $result = 0;
    }

    # Return the error code.
    return $result;
}


sub ReadConfig {
    my ($configPathName, $sectionsList) = @_;
    my $filterSections = 0;
    my %wantedSections = ();
    my $fh;
    my $sectionName;
    my %sectionContent = ();
    my %sectionsResult = ();

    # Open the given config file.
    unless ( open( $fh, "<$configPathName" ) ) {
        printf( STDERR "ERROR: Can't open the configuration file \"%s\"!\n", $configPathName );
        return undef;
    }

    # Convert the section list to an hash for simplicity
    # on the remaining code.
    if ( $sectionsList ) {
        foreach $sectionName (@$sectionsList) {
            $wantedSections{$sectionName} = 0;
        }
        $filterSections = 1;
    }

    # Read the config file line by line.
    while ( my $line = <$fh> ) {
        chomp( $line );

        # Ignore comments and blank lines.
        unless ( $line =~ /^\s*$/ || $line =~ /^#.*$/ ) {

            # When a new section is found, commit the preceding section if there is one
            # and if the user want it, and start a new section.
            if ( $line =~ /^\[(.*)\]/ ) {
                if ( $sectionName && (! $filterSections || exists($wantedSections{$sectionName})) ) {
                    if ( exists( $sectionsResult{$sectionName} ) )
                    {
                        printf( STDERR "WARNING: Section \"%s\" already exists in configuration file \"%s\", last occurence will replace preceding ones !\n",
                                $sectionName, $configPathName );
                    }

                    my %newSection = %sectionContent;
                    $sectionsResult{$sectionName} = \%newSection;
                }
                $sectionName = $1;
                %sectionContent = ();
            }
            # For key/values entries, add them to the current section hash.
            elsif ( $line =~ /^\s*(\S+)\s*=\s*\"(.*)\"\s*$/ )  {
                $sectionContent{$1} = $2;
            }
            elsif ( $line =~ /^\s*(\S+)\s*=\s*(\S+)\s*$/ )  {
                $sectionContent{$1} = $2;
            }
            else {
                printf( STDERR "ERROR: Syntax error in configuration file \"%s\", line $. !\n", $configPathName );
                return undef;
            }
        }
    }

    # If End of File, commit the current section if there
    # is one and if the user want it.
    if ( $sectionName && (! $filterSections || exists($wantedSections{$sectionName})) ) {
        if ( exists( $sectionsResult{$sectionName} ) )
        {
            printf( STDERR "WARNING: Section \"%s\" already exists in configuration file \"%s\", last occurence will replace preceding ones !\n",
                    $sectionName, $configPathName );
        }

        my %newSection = %sectionContent;
        $sectionsResult{$sectionName} = \%newSection;
    }

    # Close the config file and return the result hash.
    close( $fh );
    return \%sectionsResult;
}


sub ListProjects {
    my $projectsDir = File::Spec->catfile( $Bin, "config", "*" );

    print( "Possible projects are:\n" );
    while ( my $file = glob($projectsDir) ) {
        if ( -d $file ) {
            printf( "  %s\n", basename($file) );
        }
    }
}


sub GetUserInfo {
    my $userName;
    my $hostName;
    my $hostIP;
    my @cmdResult;

    # Get the User name.
    @cmdResult = qx{id -un};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the user name !\n" );
        return undef;
    }
    $userName = $cmdResult[0];
    chomp( $userName );

    # Get the Host name.
    @cmdResult = qx{hostname};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the host name !\n" );
        return undef;
    }
    $hostName = $cmdResult[0];
    chomp( $hostName );

    # Get the Host IP address.
    @cmdResult = qx{hostname -i};
    if ( ($? >> 8) != 0 ) {
        print( STDERR "ERROR: Can't get the host IP address !\n" );
        return undef;
    }
    $hostIP = $cmdResult[0];
    chomp( $hostIP );

    return( $userName, $hostName, $hostIP);
}


sub GetGMTTimeStampString {
    my ($sec, $min, $hour, $mday, $mon, $year, $wday, $yday, $isdst) = gmtime();

    return sprintf( "%02d/%02d/%04d %02d:%02d:%02d",
        $mday, $mon+1, $year+1900, $hour, $min, $sec );
}


sub InterruptHandler {

    # Do nothing currently. Just prevent script exit.
    # This will lead external command, like scp, to
    # exit on Ctrl^C without exiting the script.

}


sub SendTriggerFile {
    my $remoteCfg = $PROJECT_CONFIG->{"REMOTE BUILD"};
    my $remoteFile = File::Spec->catfile( $remoteCfg->{"REMOTE_PATH"}, "triggerDir", "remoteTrigger.txt" );
    my $localTmpFile = File::Spec->catfile( "/tmp", "remoteTrigger_$$.txt" );
    my ($userName, $hostName, $hostIP);
    my $fh;
    my $cmd;

    # Open the local temporary file.
    unless ( open( $fh, ">$localTmpFile" ) ) {
        printf( STDERR "ERROR: Can't open the local temporary file \"%s\" for writting! Cause: %s.\n", $remoteFile, $! );
        return 0;
    }

    # Write the remote file content.
    printf( $fh "Project: %s\n", $remoteCfg->{"REMOTE_PROJECT"} );

    # Write the issuer information.
    ($userName, $hostName, $hostIP) = GetUserInfo();
    printf( $fh "Issuer: %s@%s (IP:%s)\n", $userName, $hostName, $hostIP );

    # Write the issue time stamp.
    printf( $fh "Issue timestamp: %s (GMT)\n", GetGMTTimeStampString() );

    # Write this script version.
    printf( $fh "Client version: %s\n", $TOOL_VERSION );

    # Close the remote file.
    close( $fh );

    # Send the local temporary file through SSH to the remote location.
    $cmd = sprintf( "scp -q %s %s@%s:%s", $localTmpFile,
            $remoteCfg->{"REMOTE_USER"}, $remoteCfg->{"REMOTE_HOST"}, $remoteFile );
    system( $cmd );
    if ( ($? >> 8) != 0 ) {
        printf( STDERR "ERROR: Error while copying trigger file to \"%s@%s:%s\" !\n",
            $remoteCfg->{"REMOTE_USER"}, $remoteCfg->{"REMOTE_HOST"}, $remoteFile );
        unlink( $localTmpFile );
        return 0;
    }

    # Remove the local temporary file.
    unlink( $localTmpFile );

    # All is ok.
    return 1;
}
