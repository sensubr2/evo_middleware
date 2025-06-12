#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Spec;
use Cwd 'realpath';

my $TOOL_VERSION = "1.0.1";

# Global variables automatically filled during startup (do not edit)
# These are considered invariants during the whole life of the scripts.
my $PROJECT_CONFIG;
my $PROJECT;
my $MAP_FILE;
my $LOG_FILE_NAME;

# --- Main entry ------------------------------------------------------------------------

# Extract and check arguments.
CheckArgs();

# Load the project configuration file.
unless ( $PROJECT_CONFIG = ReadConfig(
        File::Spec->catfile( $Bin, "config", $PROJECT, "Config.txt" ),
        [ "REMOTE BUILD" ] ) ) {
    die( "ERROR: Unable to get the project configuration !\n" );
}

# Check configuration file content and environment.
CheckEnvironment() or die("\n");

{
    my $projectMap;

    # Read the map file.
    unless ( $projectMap = ReadMapFile( $MAP_FILE ) ) {
        die( "ERROR: Impossible to read the map file !\n" );
    }

    # Print the tool version (for logs).
    printf( "\n%s: remoteBuildMonitor.pl V%s.\n", GetLocalTimeStampString(), $TOOL_VERSION );

    # Main loop: check trigger file existence periodically and manage it
    #            when it appears. Do this endlessly.
    for ( ; ; ) {
        my $triggerInfo;

        # Monitor trigger file.
        MonitorTriggerFile();

        # Read and delete the trigger file data.
        unless ( $triggerInfo = PopTriggerFile() ) {
            printf( STDERR "%s: ERROR: Trigger file can't be managed, skip it !\n", GetLocalTimeStampString() );
            next;
        }

        # Log the request.
        LogRequest( $triggerInfo );

        # Launch the build.
        LaunchBuild( $triggerInfo->{"Project"}, $projectMap );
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
                    $PROJECT = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing project name after -project argument !\n" );
                }
            }
            elsif ( $arg eq "-map" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $MAP_FILE = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing map file name after -map argument !\n" );
                }
            }
            elsif ( $arg eq "-help" ) {
                PrintUsage();
                exit;
            }
            elsif ( $arg eq "-log" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $LOG_FILE_NAME = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing log file name after -log argument !\n" );
                }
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
    unless ( $PROJECT ) {
        die( "ERROR: No project provided !\n" );
    }
}


sub PrintUsage {
    printf( "\n  remoteBuildMonitor.pl V%s\n\n", $TOOL_VERSION );
    print(  "  Usage:\n" );
    print(  "    remoteBuildMonitor.pl -project <project> -map <file name> [-help] [-log <file name>]\n\n" );
    print(  "      -project <project>     The project name to find configuration.\n" );
    print(  "      -map <file name>       A file containing the mapping between project name and\n" );
    print(  "                             the local command to launch.\n" );
    print(  "      -help                  Display the script usage, do nothing else.\n" );
    print(  "      -log <file name>       Log all activity to the given file. If this option is\n" );
    print(  "                             not provided, no log occurs at all.\n\n" );
}


sub CheckEnvironment {
    my $result = 1;
    my $remoteCfg = $PROJECT_CONFIG->{"REMOTE BUILD"};

    # Check that all needed configuration keys are here.
    if ( $remoteCfg ) {
        unless ( $remoteCfg->{"REMOTE_PATH"} ) {
            print( STDERR "ERROR: No REMOTE_PATH key in REMOTE BUILD section of the configuration file !\n" );
            $result = 0;
        }
    }
    else {
        print( STDERR "ERROR: No section REMOTE BUILD in the configuration file !\n" );
        $result = 0;
    }

    # Check map file existence and convert it to real path.
    if( $MAP_FILE ) {
        if ( -f $MAP_FILE ) {
            $MAP_FILE = realpath( $MAP_FILE );
        }
        else {
            printf( STDERR "ERROR: Given map file \"%s\" does not exists !\n", $MAP_FILE );
            $result = 0;
        }
    }
    else {
        print( STDERR "ERROR: No map file provided !\n" );
        $result = 0;
    }

    # Check that the trigger directory exists.
    if ( exists($remoteCfg->{"REMOTE_PATH"}) )
    {
        my $triggerDir = File::Spec->catfile( $remoteCfg->{"REMOTE_PATH"}, "triggerDir" );

        unless ( -d $triggerDir ) {
            printf( STDERR "ERROR: Trigger directory \"%s\" does not exists !\n", $triggerDir );
            $result = 0;
        }
    }

    # Check log file accessibility and convert it to real path.
    if ( $LOG_FILE_NAME ) {
        my $fh;

        if ( open( $fh, ">>$LOG_FILE_NAME" ) ) {
            close( $fh );
            $LOG_FILE_NAME = realpath( $LOG_FILE_NAME );
        }
        else {
            printf( STDERR "ERROR: Given log file name \"%s\" can't be opened ! Cause: %s.\n", $LOG_FILE_NAME, $! );
            $result = 0;
        }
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


sub ReadMapFile {
    my ($mapFileName) = @_;
    my %resultHash;
    my $fh;
    my $mapFileError = 0;

    # Open the map file for reading.
    unless ( open( $fh, "<$mapFileName" ) ) {
        printf( STDERR "WARNING: Can't open log file \"%s\", don't log this request ! Cause: %s.\n",
            $LOG_FILE_NAME, $! );
        return undef;
    }

    # Read each map line.
    while ( my $line = <$fh> ) {
        chomp( $line );

        # Ignore comments (lines where the first significative chart is a #).
        if ( $line =~ /^\s*#/ ) {
            next;
        }
        # Map line (a line with a Project and a command line separated by separators).
        elsif ( $line =~ /^(\S+)\s+(\S+)$/ ) {
            $resultHash{$1} = $2;
        }
        # Unrecognise line: unknown format, assume a syntax error.
        else {
            printf( STDERR "ERROR: Syntax error in map file, line %d !\n", $. );
            $mapFileError = 1;
        }
    }

    # Close the map file.
    close( $fh );

    # Return the mapping hash or nothing if the file was wrong.
    if ( $mapFileError ) {
        return undef;
    }
    else {
        return \%resultHash;
    }
}


sub GetLocalTimeStampString {
    my ($sec, $min, $hour, $mday, $mon, $year, $wday, $yday, $isdst) = localtime();

    return sprintf( "%02d/%02d/%04d %02d:%02d:%02d",
        $mday, $mon+1, $year+1900, $hour, $min, $sec );
}


sub MonitorTriggerFile
{
    my $remoteCfg = $PROJECT_CONFIG->{"REMOTE BUILD"};
    my $triggerFile = File::Spec->catfile( $remoteCfg->{"REMOTE_PATH"}, "triggerDir", "remoteTrigger.txt" );
    my $tickCounter = 0;
    my $flushstate = $|;

    # Activate autoflush to be able to see the wating dots.
    $| = 1;

    # Wait for the triggerFile existence.
    printf( "%s: Wait trigger file...\n", GetLocalTimeStampString() );
    until ( -f $triggerFile ) {
        if ( $tickCounter >= 80 ) {
            printf( "\n", GetLocalTimeStampString() );
            $tickCounter = 0;
        }

        if ( $tickCounter == 0 ) {
            printf( "%s: ", GetLocalTimeStampString() );
        }

        print( "." );
        $tickCounter++;

        sleep( 10 );
    }

    # Defensive code: wait the file to be not empty,
    # and add an additionnal tempo.
    while ( -z $triggerFile ) {
        print( "#" );
        sleep( 2 );
    }
    print( "+\n" );
    sleep( 5 );

    printf( "%s: Trigger file detected !\n", GetLocalTimeStampString() );

    # Restore the autoflush state.
    $| = $flushstate;
}


sub PopTriggerFile
{
    my $remoteCfg = $PROJECT_CONFIG->{"REMOTE BUILD"};
    my $triggerFile = File::Spec->catfile( $remoteCfg->{"REMOTE_PATH"}, "triggerDir", "remoteTrigger.txt" );
    my $fh;
    my $triggerFileError = 0;
    my %resultHash;

    # Open the trigger file for reading.
    unless ( open( $fh, "<$triggerFile" ) ) {
        printf( STDERR "%s: ERROR: Can't open the trigger file \"%s\"!\n",
            GetLocalTimeStampString(), $triggerFile );
        return undef;
    }

    # Read the trigger file content.
    while ( my $line = <$fh> ) {
        chomp( $line );

        if ( $line =~ /^Project:\s+(.+)$/ ) {
            my $project = $1;

            $resultHash{"Project"} = $project;
        }
        elsif ( $line =~ /^Issuer:\s+(\S+)@(\S+)\s+\(IP:(\S+)\)$/ ) {
            my ($userName, $hostName, $hostIP) = ($1, $2, $3);

            $resultHash{"UserName"} = $userName;
            $resultHash{"HostName"} = $hostName;
            $resultHash{"HostIP"}   = $hostIP;
        }
        elsif ( $line =~ /^Issue timestamp:\s+(\S+)\s+(\S+)\s+\(GMT\)$/ ) {
            my ($date, $time) = ($1, $2);

            $resultHash{"IssueDate"} = $date;
            $resultHash{"IssueTime"} = $time;
        }
        elsif ( $line =~ /^Client version:\s+(\S+)$/ ) {
            my $clientVersion = $1;

            $resultHash{"ClientVersion"} = $clientVersion;
        }
        else {
            printf( STDERR "%s: ERROR: Syntax error in trigger file, line %d !\n", GetLocalTimeStampString(), $. );
            $triggerFileError = 1;
        }
    }

    # Close the config file and return the result hash.
    close( $fh );

    # Delete the trigger file.
    unless ( unlink( $triggerFile ) ) {
        printf( STDERR "%s: ERROR: Impossible to delete the trigger file ! Cause: %s.\n",
            GetLocalTimeStampString(), $! );
        return undef;
    }

    # Check the existence of all needed data.
    unless ( $triggerFileError )
    {
        my @requiredData = ( "Project", "UserName", "HostName", "HostIP",
                             "IssueDate", "IssueTime", "ClientVersion" );
        my @missingData = ();

        # Check data existence and fill the missing data list.
        foreach my $data (@requiredData) {
            exists($resultHash{$data}) or push( @missingData, $data );
        }

        # If some required data are missing, print an error message
        # for each of them, and exit with error.
        if ( @missingData > 0 ) {
            foreach my $data (@missingData) {
                printf( STDERR "%s: ERROR: Missing %s in trigger file !\n", GetLocalTimeStampString(), $data );
            }
            return undef;
        }
    }

    # Return result.
    return ($triggerFileError ? undef : \%resultHash);
}


sub LogRequest {
    my ($triggerInfo) = @_;

    # Log only if requested by the user.
    if ( $LOG_FILE_NAME ) {
        my $fh;
        my $newLog = 0;

        # Check if the log already exists or not.
        if ( ! -f $LOG_FILE_NAME || -z $LOG_FILE_NAME ) {
            $newLog = 1;
        }

        # Open the log file for appending.
        unless ( open( $fh, ">>$LOG_FILE_NAME" ) ) {
            printf( STDERR "%s: WARNING: Can't open log file \"%s\", don't log this request ! Cause: %s.\n",
                GetLocalTimeStampString(), $LOG_FILE_NAME, $! );
            return;
        }

        # If this is a new log file, print a header.
        if ( $newLog ) {
            printf( $fh "Time stamp (local time)  %-20s %-14s %-45s %-22s %s\n",
                "Project", "User", "Host name (IP adress)", "Issue timestamp (GMT)", "Client version" );
        }

        # Log the request.
        printf( $fh "%s      %-20s %-14s %-45s %-22s %s\n",
            GetLocalTimeStampString(), $triggerInfo->{"Project"}, $triggerInfo->{"UserName"},
            $triggerInfo->{"HostName"} . " (" . $triggerInfo->{"HostIP"} . ")",
            $triggerInfo->{"IssueDate"} . " " . $triggerInfo->{"IssueTime"},
            $triggerInfo->{"ClientVersion"} );

        # Close the log file.
        close( $fh );
    }
}


sub LaunchBuild {
    my ($project, $projectMap) = @_;
    my $cmd;

    # Check that the given project exists.
    unless ( exists( $projectMap->{$project} ) ) {
        printf( STDERR "%s: ERROR: Requested build for project \"%s\" does not exists !\n",
            GetLocalTimeStampString(), $project );
        return 0;
    }

    # Launch the shell command associated to this project.
    printf( "%s: Launch: \"%s\"...\n", GetLocalTimeStampString(), $projectMap->{$project} );
    system( $projectMap->{$project} );
    if ( ($? >> 8) != 0 ) {
        printf( STDERR "%s: ERROR: Command \"%s\" returns an error !\n",
            GetLocalTimeStampString(), $projectMap->{$project} );
        return 0;
    }
    else {
        printf( "%s: Command finished with success.\n", GetLocalTimeStampString() );
    }

    # All if ok.
    return 1;
}
