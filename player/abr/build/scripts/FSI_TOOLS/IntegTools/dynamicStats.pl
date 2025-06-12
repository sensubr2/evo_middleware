#!/usr/bin/perl -w

use strict;

use File::Spec;
use Cwd 'realpath';
use IPC::Open2;
use Time::HiRes qw( sleep );

my $TOOL_VERSION = "1.3.1";


# Static configuration.
# Change this to customize the script behaviour.
my @PROCESSES_FILTER = (
    "APP_Process",
    "MW_Process",
    "CA_Process",
    "SCD_Process",
    "xbmc.bin"
);

my @MOUNTED_FILE_SYSTEMS = (
    "/tmp",
    "/var"
);


# Features activation flags
# (set with script arguments, see checkArgs())
my $IP_ADDRESS;
my $TELNET_LOGIN;
my $CSV_REPORT           = 0;
my $OUTPUT_FILEPATH;
my $POLL_MODE            = 0;
my $TRIGGER_MODE         = 0;
my $TRIGGER_FILE         = "";
my $POLL_DELAY           = 5;
my $RAM_STATS            = 0;
my $PROCESSES_STATS      = 0;
my $PROCESSES_FULLSTATS  = 0;
my $MOUNTEDFS_STATS      = 0;
my $INTELGDL_STATS       = 0;


# Internal variables.
my $INTERRUPTED = 0;
my $MEMSTATS_CSV_INITIALIZED  = 0;
my %PROCESSES_CSV_INITIALIZED = ();
my %MOUNTEDFS_CSV_INITIALIZED = ();
my $INTELGDL_CSV_INITIALIZED  = 0;
my %PID_PROCESSES_MAP = ();    # Hash with key = PID name, value = Process name.


# --- Main entry ------------------------------------------------------------------------

checkArgs();

{
    # Open the telnet connection with the STB.
    my $telnetPID = openTelnet( $IP_ADDRESS );

    # Call the stats function depending on the requested
    # mode (poll or one shot) and report output (CSV or STDOUT).
    if ( $POLL_MODE ) {
        if ( $CSV_REPORT ) {
            dynStatsPollCSV();
        }
        else {
            dynStatsPollStdout();
        }
    }
    else {
        if ( $CSV_REPORT ) {
            dynStatsCSV();
        }
        else {
            dynStatsStdout();
        }
    }

    # Close the telnet connection.
    closeTelnet( $telnetPID );
}

# --- End main entry --------------------------------------------------------------------


# --------------------------
# --   Startup services   --
# --------------------------

sub checkArgs {
    # Parse each arguments to extract and manage options.
    while ( @ARGV > 0 ) {
        my $arg = $ARGV[0];

        if ( $arg =~ /^-.*/ ) {
            if ( $arg eq "-help" ) {
                printUsage();
                exit;
            }
            elsif ( $arg eq "-login" ) {
                shift( @ARGV );
                if ( @ARGV > 0 ) {
                    $TELNET_LOGIN = $ARGV[0];
                }
                else {
                    die( "ERROR: Missing login after -login argument !\n" );
                }
            }
            elsif ( $arg eq "-csv" ) {
                $CSV_REPORT = 1;
                shift( @ARGV );
                if ( @ARGV > 0 ) {
                    $OUTPUT_FILEPATH = realpath( $ARGV[0] );
                }
                else {
                    die( "ERROR: Missing path after -csv argument !\n" );
                }
            }
            elsif ( $arg =~ /-poll(?:=(\d+))?/ ) {
                $POLL_MODE = 1;
                if ( defined($1) ) {
                    $POLL_DELAY = $1;
                }
            }
            elsif ( $arg =~ /-trigger=(\S+)/ ) {
                $TRIGGER_MODE = 1;
                $TRIGGER_FILE = $1;
            }
            elsif ( $arg eq "-ram" ) {
                $RAM_STATS = 1;
            }
            elsif ( $arg =~ /-processes(?:=(\S+))?/ ) {
                $PROCESSES_STATS = 1;
                if ( defined($1) && ($1 eq "full") ) {
                    $PROCESSES_FULLSTATS = 1;
                }
            }
            elsif ( $arg eq "-mountedfs" ) {
                $MOUNTEDFS_STATS = 1;
            }
            elsif ( $arg eq "-intelgdl" ) {
                $INTELGDL_STATS = 1;
            }
            else {
                die( "ERROR: Unknown argument \"$arg\" !\n" );
            }
        }
        else {
            if ( @ARGV == 1 ) {
                $IP_ADDRESS = $arg;
            }
            else {
                die( "ERROR: Arguments malformed !\n" );
            }
        }

        shift( @ARGV );
    }

    # Check that the IP address argument was present.
    if ( ! $IP_ADDRESS ) {
        die( "ERROR: No ip address given !\n" );
    }
}


sub printUsage {
    print( "\n  dynamicStats.pl [-help] [-login <user>] [-csv <path>]\n" );
    print( "                  [-poll[=<delay in s>]] [-trigger=<file path+name>]\n" );
    print( "                  [-ram] [-processes] [-mountedfs] [-intelgdl]\n" );
    print( "                  <ip address>\n\n" );
    print( "    -help                      Display the script usage, do nothing else.\n" );
    print( "    -login <user>              If the STB telnet need a login, give it with this option.\n" );
    print( "    -csv <path>                Output stats in CSV files instead of stdout summary.\n" );
    print( "                               Put the files in the given directory.\n" );
    print( "    -poll[=<delay in s>]       Do polling on the requested stats, and get the\n" );
    print( "                               results as a table. Default delay is 5s.\n" );
    print( "    -trigger=<file path+name>  Trigger the stats on the existence of a file in the STB.\n" );
    print( "    -ram                       Get the general RAM statistics.\n" );
    print( "    -processes[=full]          Get the processes statistics (if =full is specified,\n" );
    print( "                               get the full processes stats, which is slow and can\n" );
    print( "                               also slow down the STB.\n" );
    print( "    -mountedfs                 Get the Mounted File Systems statistics.\n" );
    print( "    -intelgdl                  Get the Intel Display Driver buffers statistics.\n" );
    print( "    <ip address>               The ip address of the STB to get stats.\n\n" );
}


# ----------------------------------------------------
# --   Statistics production high level functions   --
# ----------------------------------------------------

sub dynStatsStdout {

    if ( $TRIGGER_MODE ) {
        waitTriggerFile();
    }

    if ( $RAM_STATS ) {
        my $memstats = getMemStats();
        printMemStats( $memstats );
    }

    if ( $PROCESSES_STATS ) {
        my $processesStats = getProcessesStats($PROCESSES_FULLSTATS);
        printProcessesStats( $processesStats );
    }

    if ( $MOUNTEDFS_STATS ) {
        my $mountedFSStats = getMountedFSStats();
        printMountedFSStats( $mountedFSStats );
    }

    if ( $INTELGDL_STATS ) {
        my $intelGDLStats = getIntelGDLStats();
        printIntelGDLStats( $intelGDLStats );
    }
}


sub dynStatsCSV {

    if ( $TRIGGER_MODE ) {
        waitTriggerFile();
    }

    if ( $RAM_STATS ) {
        my $memStats = getMemStats();
        exportPollMemStatsCSV( $memStats );
    }

    if ( $PROCESSES_STATS ) {
        my $processesStats = getProcessesStats($PROCESSES_FULLSTATS);
        exportPollProcessesStatsCSV( $processesStats );
    }

    if ( $MOUNTEDFS_STATS ) {
        my $mountedFSStats = getMountedFSStats();
        exportPollMountedFSStatsCSV( $mountedFSStats );
    }

    if ( $INTELGDL_STATS ) {
        my $intelGDLStats = getIntelGDLStats();
        exportPollIntelGDLStatsCSV( $intelGDLStats );
    }
}


sub dynStatsPollStdout {
    my @memStats       = ();
    my @processesStats = ();
    my @mountedFSStats  = ();
    my @intelGDLStats  = ();

    $SIG{INT} = \&InterruptHandler;
    print( "Press ^C to generate stats on stdout...\n" );

    while ( ! $INTERRUPTED ) {
        if ( $RAM_STATS ) {
            push( @memStats, getMemStats() );
        }

        if ( $PROCESSES_STATS ) {
            push( @processesStats, getProcessesStats($PROCESSES_FULLSTATS) );
        }

        if ( $MOUNTEDFS_STATS ) {
            push( @mountedFSStats, getMountedFSStats() );
        }

        if ( $INTELGDL_STATS ) {
            push( @intelGDLStats, getIntelGDLStats() );
        }

        sleep( $POLL_DELAY );
    }

    if ( $RAM_STATS ) {
        printPollMemStats( \@memStats );
    }

    if ( $PROCESSES_STATS ) {
        printPollProcessesStats( \@processesStats );
    }

    if ( $MOUNTEDFS_STATS ) {
        printPollMountedFSStats( \@mountedFSStats );
    }

    if ( $INTELGDL_STATS ) {
        printPollIntelGDLStats( \@intelGDLStats );
    }
}


sub dynStatsPollCSV {

    print( "Generating stats in CSV files...\n" );
    $| = 1;  # Activate autoflush on STDOUT to see the printed dot on each stat.

    for ( ; ; ) {
        if ( $RAM_STATS ) {
            my $memStats = getMemStats();
            exportPollMemStatsCSV( $memStats );
        }

        if ( $PROCESSES_STATS ) {
            my $processesStats = getProcessesStats($PROCESSES_FULLSTATS);
            exportPollProcessesStatsCSV( $processesStats );
        }

        if ( $MOUNTEDFS_STATS ) {
            my $mountedFSStats = getMountedFSStats();
            exportPollMountedFSStatsCSV( $mountedFSStats );
        }

        if ( $INTELGDL_STATS ) {
            my $intelGDLStats = getIntelGDLStats();
            exportPollIntelGDLStatsCSV( $intelGDLStats );
        }

        print( "." );
        sleep( $POLL_DELAY );
    }
}


# ------------------------------------
# --   Telnet connection services   --
# ------------------------------------

sub openTelnet {
    my ($ipAddr) = @_;
    my $pid;

    # Launch a telnet and get its stdin and stdout.
    $pid = open2( \*CHILDOUT, \*CHILDIN, "telnet $ipAddr 2>/dev/null" );

    # Wait for the last line just before the prompt.
    while ( my $line = <CHILDOUT> ) {
        chomp( $line );
        if ( $line =~ /^Escape character is/ ) {
            last;
        }
    }

    # If a login is needed, send the login and wait for the prompt.
    # Note 1: For buffering reason, we will receive the login prompt here, not the final prompt.
    # Note 2: A short sleep is used just before sending the login because if we launch it too
    #         soon, telnet doesn't get it. The sleep value has been set by tests, there is no
    #         garanty it will always work...
    if ( $TELNET_LOGIN ) {
        sleep( 0.2 );
        printf( CHILDIN "%s\n", $TELNET_LOGIN );

        while ( my $line = <CHILDOUT> ) {
            chomp( $line );
            if ( $line =~ /^\S+\s+login:/ ) {
                last;
            }
        }
    }

    # Return the telnet child pid (needed for closing).
    return $pid;
}


sub closeTelnet {
    my ($pid) = @_;

    # Quit telnet and empty its stdout.
    print( CHILDIN "exit\n" );
    while ( <CHILDOUT> ) {}

    # Wait for the child to quit.
    waitpid( $pid, 0 );
}


# ---------------------------------------------------
# --     Statistics target retrieval functions     --
# ---------------------------------------------------

# ==========   Memory stats retrieval   ==========

sub getMemStats {
    my %memstats;

    # Launch commands to get the memory statistics.
    print( CHILDIN "echo 3 > /proc/sys/vm/drop_caches\n" );
    print( CHILDIN "cat /proc/meminfo\n" );
    print( CHILDIN "echo \"End of meminfo\"\n" );

    # Read the output of the preceding commands to extract the relevant information.
    while ( my $line = <CHILDOUT> ) {
        chomp( $line );
        if ( $line =~ /^MemTotal:\s+(\d+) kB/ ) {
            $memstats{"MemTotal"} = $1 * 1024;
        }
        elsif ( $line =~ /^MemFree:\s+(\d+) kB/ ) {
            $memstats{"MemFree"} = $1 * 1024;
        }
        elsif ( $line =~ /^End of meminfo/ ) {
            last;
        }
    }

    return \%memstats;
}


# ==========   Processes stats retrieval   ==========

sub getProcessesStats {
    my ($fullstats) = @_;
    my %processesStats = ();
    my %reversedPIDMap = ();

    # Update the PID map.
    updateProcessesPIDMap( \%PID_PROCESSES_MAP );

    # Build a local reversed PID map where key = process name and
    # value = process PID. Note that collisions are possible (duplicates).
    # In this case, the last returned by the Hash is kept (impredictable
    # result).
    while ( my ($key, $value) = each(%PID_PROCESSES_MAP) ) {
        $reversedPIDMap{$value} = $key;
    }

    # Get the stats for each requested processes (by name).
    foreach my $processName (@PROCESSES_FILTER) {
        my $pid = $reversedPIDMap{$processName};

        if ( defined($pid) ) {
            my $processStats = getProcessStats( $pid, $fullstats );

            if ( exists($processStats->{"Name"}) && ($processStats->{"Name"} eq $processName) ) {
                $processesStats{$processStats->{"Name"}} = $processStats;
            }
            else {
                delete( $PID_PROCESSES_MAP{$pid} );
                printf( STDERR "WARNING: PID map invalid for pid %d (\"%s\" in map, \"%s\" in reality).\n",
                    $pid, $processName, exists($processStats->{"Name"}) ? $processStats->{"Name"} : "" );
            }
        }
    }

    return \%processesStats;
}


sub getProcessStats {
    my ($pid, $fullstats) = @_;
    my %processStats = ();
    my @sectionsList = ();
    my $currentSectionStats;

    print( CHILDIN "cat /proc/${pid}/status ; echo \"End of process stats\"\n" );

    while ( my $line = <CHILDOUT> ) {
        chomp( $line );
        $line =~ s/\r//g;
        if ( $line =~ /^Name:\s+(.+)$/ ) {
            $processStats{"Name"} = $1;
        }
        elsif ( $line =~ /^Threads:\s+(\d+)/ ) {
            $processStats{"Threads"} = $1;
        }
        elsif ( $line =~ /^VmPeak:\s+(\d+)\s*kB/ ) {
            $processStats{"VmPeak"} = $1 * 1024;
        }
        elsif ( $line =~ /^VmSize:\s+(\d+)\s*kB/ ) {
            $processStats{"VmSize"} = $1 * 1024;
        }
        elsif ( $line =~ /^VmStk:\s+(\d+)\s*kB/ ) {
            $processStats{"VmStk"} = $1 * 1024;
        }
        elsif ( $line =~ /^VmExe:\s+(\d+)\s*kB/ ) {
            $processStats{"VmExe"} = $1 * 1024;
        }
        elsif ( $line =~ /^End of process stats/ ) {
            last;
        }
    }

    if ( $fullstats ) {
        print( CHILDIN "cat /proc/${pid}/smaps ; echo \"End of process stats\"\n" );

        while ( my $line = <CHILDOUT> ) {
            chomp( $line );
            if ( $line =~ /^([\da-fA-F]+)-([\da-fA-F]+)\s+\S+\s+\d+\s+\S+\s+(\d+)\s+(\S*)/ ) {
                my %sectionStats;

                $sectionStats{"StartAddress"}  = $1;
                $sectionStats{"EndAddress"}    = $2;
                $sectionStats{"inode"}         = $3;
                $sectionStats{"inodePathName"} = $4;

                if ( $currentSectionStats ) {
                    push( @sectionsList, $currentSectionStats );
                }
                $currentSectionStats = \%sectionStats;
            }
            elsif ( $line =~ /^Size:\s+(\d+)\s+kB/ ) {
                $currentSectionStats->{"Size"} = ($1 * 1024);
            }
            elsif ( $line =~ /^Rss:\s+(\d+)\s+kB/ ) {
                $currentSectionStats->{"Rss"} = ($1 * 1024);
            }
            elsif ( $line =~ /^Pss:\s+(\d+)\s+kB/ ) {
                $currentSectionStats->{"Pss"} = ($1 * 1024);
            }
            elsif ( $line =~ /^Shared_Clean:\s+(\d+)\s+kB/ ) {
                $currentSectionStats->{"Shared_Clean"} = ($1 * 1024);
            }
            elsif ( $line =~ /^Shared_Dirty:\s+(\d+)\s+kB/ ) {
                $currentSectionStats->{"Shared_Dirty"} = ($1 * 1024);
            }
            elsif ( $line =~ /^Private_Clean:\s+(\d+)\s+kB/ ) {
                $currentSectionStats->{"Private_Clean"} = ($1 * 1024);
            }
            elsif ( $line =~ /^Private_Dirty:\s+(\d+)\s+kB/ ) {
                $currentSectionStats->{"Private_Dirty"} = ($1 * 1024);
            }
            elsif ( $line =~ /^End of process stats/ ) {
                push( @sectionsList, $currentSectionStats );
                last;
            }
        }
        $processStats{"SectionsList"} = \@sectionsList;
    }

    return \%processStats;
}


sub getProcessNameFromPID {
    my ($pid) = @_;
    my $processName;

    print( CHILDIN "cat /proc/${pid}/stat\n" );
    print( CHILDIN "echo \"End of process stat\"\n" );

    while ( my $line = <CHILDOUT> ) {
        chomp( $line );
        if ( $line =~ /^\d+\s+\((.+)\)/ ) {
            $processName = $1;
        }
        elsif ( $line =~ /^End of process stat/ ) {
            last;
        }
    }

#    printf( STDERR "getProcessNameFromPID() pid=%d, processName=%s\n", $pid, $processName );

    return $processName;
}


sub updateProcessesPIDMap {
    my ($pidMapRef) = @_;
    my @pendingPids = ();

    # Copy the old PID Map.
    my %oldPidMap = %$pidMapRef;

    # Empty the current PID map, we will rebuild it from scratch.
    %$pidMapRef = ();

    # Get the current PIDs list from /proc.
    print( CHILDIN "ls -1x --color=none /proc/\n" );
    print( CHILDIN "echo \"End of processes pids\"\n" );

    while ( my $line = <CHILDOUT> ) {
        chomp( $line );
        $line =~ s/\r//g;
        if ( $line =~ /^(\d+)/ ) {
            # If this PID existed in the old map, copy the mapping directly
            # from the old map to the new one. Note that the mapping is not
            # necessarily good, but this is not a problem here, because the
            # mapping will be verified before used.
            if ( exists($oldPidMap{$1}) ) {
                $pidMapRef->{$1} = $oldPidMap{$1};
            }
            # If this PID doesn't exists in the old map, this is a new one:
            # reserve it, we will resolve it just later.
            else {
                push( @pendingPids, $1 );
            }
        }
        elsif ( $line =~ /^End of processes pids/ ) {
            last;
        }
    }

    # Resolve the new PIDs found and update the new map.
    foreach my $pid (@pendingPids) {
        my $processName = getProcessNameFromPID($pid);

        if ( defined($processName) ) {
            $pidMapRef->{$pid} = $processName;
        }
    }
}


# ==========   Mounted File Systems stats retrieval   ==========

sub getMountedFSStats {
    my %mountedFSStats = ();

    foreach my $fs (@MOUNTED_FILE_SYSTEMS) {
        $mountedFSStats{$fs} = getFSStats($fs);
    }

    return \%mountedFSStats;
}


sub getFSStats {
    my ($fs) = @_;
    my %fsStats = ();

    printf( CHILDIN "df -k -P %s ; echo \"End of mounted FS stats\"\n", $fs );

    while ( my $line = <CHILDOUT> ) {
        chomp( $line );
        if ( $line =~ /^\S+\s+(\d+)\s+(\d+)\s+(\d+)\s+\d+%\s+\S+/ ) {
            $fsStats{"Size"} = $1;
            $fsStats{"Used"} = $2;
            $fsStats{"Free"} = $3;
        }
        elsif ( $line =~ /^End of mounted FS stats/ ) {
            last;
        }
    }

    return \%fsStats;
}


# ==========   Intel GDL stats retrieval   ==========

sub getIntelGDLStats {
    my @gdlStats = ();
    my $currentIdStats = {};

    print( CHILDIN "echo \"/tmp/gdl_mem.txt\" >/proc/gdl/memory ; cat /tmp/gdl_mem.txt ; echo \"End of gdl stats\"\n" );

    while ( my $line = <CHILDOUT> ) {
        chomp( $line );
        $line =~ s/[\r\n]//g;
        if ( $line =~ /^(\S+)\s+:\s+(.+)$/ ) {
            my ($key, $value) = ($1, $2);

            if ( $key eq "id" ) {
                if ( %$currentIdStats ) {
                    push( @gdlStats, $currentIdStats );
                    $currentIdStats = {};
                }
            }
            elsif ( $key eq "width"  ||
                    $key eq "height" ||
                    $key eq "size" ) {
                $currentIdStats->{$key} = $value;
            }
            elsif ( $key eq "pix_fmt" ) {
                if ( $value =~ /\d+\s+\((.+)\)/ ) {
                    $currentIdStats->{$key} = $1;
                }
            }
            elsif ( $key eq "allocated" ) {
                # Ignore entries for which 'allocated' is NO.
                if ( uc($value) eq "NO" ) {
                    $currentIdStats = {};
                }
            }
        }
        elsif ( $line =~ /^End of gdl stats/ ) {
            last;
        }
    }

    if ( %$currentIdStats ) {
        push( @gdlStats, $currentIdStats );
    }

    print( CHILDIN "rm /tmp/gdl_mem.txt\n" );

    return \@gdlStats;
}


# ------------------------------
# --   Miscelanous services   --
# ------------------------------

sub InterruptHandler {
    $INTERRUPTED = 1;
}


sub waitTriggerFile {
    my ($filepathname) = @_;
    my $triggered = 0;

    while ( ! $triggered ) {
        # Launch commands to check the trigger existence.
        printf( CHILDIN "test -f %s\n", $TRIGGER_FILE );
        print(  CHILDIN "echo \$?\n" );
        print(  CHILDIN "echo \"End of trigger\"\n" );

        # Read the output of the preceding commands to extract the relevant information.
        while ( my $line = <CHILDOUT> ) {
            chomp( $line );
            if ( $line =~ /^(\d+)/ ) {
                if ( $1 == 0 ) {
                    $triggered = 1;
                }
            }
            elsif ( $line =~ /^End of trigger/ ) {
                last;
            }
        }

        # Make a 1s pause before checking again.
        if ( ! $triggered ) {
            sleep( 1 );
        }
    }

    # Launch commands to remove the trigger file.
    printf( CHILDIN "rm -f %s\n", $TRIGGER_FILE );
}


sub getHumanSize {
    my ($size) = @_;
    my @units = ( "Bytes", "KiB", "MiB", "GiB" );
    my ($result, $resultunit, $tmpresult);

    $result     = $size;
    $resultunit = shift( @units );

    foreach my $unit (@units) {
        $tmpresult = $result / 1024;
        if ( $tmpresult >= 1 ) {
            $result     = $tmpresult;
            $resultunit = $unit;
        }
        else {
            last;
        }
    }

    return sprintf( "%.2f %s", $result, $resultunit );
}


# ----------------------------------------
# --   Print one shot stats on STDOUT   --
# ----------------------------------------

sub printMemStats {
    my ($memStats) = @_;

    my $usedMem = $memStats->{"MemTotal"} - $memStats->{"MemFree"};
    my $freeMem = $memStats->{"MemFree"};

    print(  "General memory:\n" );
    printf( "  Total mem: %s\n", getHumanSize($memStats->{"MemTotal"}) );
    printf( "  Used mem : %s (%.1f%%)\n",
        getHumanSize($usedMem),
        ($usedMem*100.0)/$memStats->{"MemTotal"} );
    printf( "  Free mem : %s (%.1f%%)\n",
        getHumanSize($freeMem),
        ($freeMem*100.0)/$memStats->{"MemTotal"} );
    print( "\n" );
}

sub printProcessesStats {
    my ($processesStats) = @_;

    foreach my $processName (@PROCESSES_FILTER) {
        my $processStats = $processesStats->{$processName};
        my $rss = 0;
        my $pss = 0;
        my $privateRss = 0;
        my $sharedRss = 0;

        if ( defined($processStats) ) {
            printf( "Process %s:\n", $processStats->{"Name"} );
            printf( "  Exe size      : %s\n", getHumanSize($processStats->{"VmExe"}) );
            printf( "  Threads       : %d\n", $processStats->{"Threads"} );
            printf( "  VmSize        : %s\n", getHumanSize($processStats->{"VmSize"}) );
            printf( "  VmPeak        : %s\n", getHumanSize($processStats->{"VmPeak"}) );

            if ( exists($processStats->{"SectionsList"}) ) {
                foreach my $section (@{$processStats->{"SectionsList"}}) {
                    $rss        += $section->{"Rss"};
                    $pss        += $section->{"Pss"};
                    $privateRss += $section->{"Private_Clean"} + $section->{"Private_Dirty"};
                    $sharedRss  += $section->{"Shared_Clean"} + $section->{"Shared_Dirty"};
                }
                printf( "  Rss           : %s\n", getHumanSize($rss) );
                printf( "  Pss           : %s\n", getHumanSize($pss) );
                printf( "  Private       : %s\n", getHumanSize($privateRss) );
                printf( "  Shared        : %s\n", getHumanSize($sharedRss) );
            }

            print( "\n" );
        }
    }
}


sub printMountedFSStats {
    my ($mountedFSStats) = @_;

    print( "File Systems usage:\n" );

    foreach my $fs (@MOUNTED_FILE_SYSTEMS) {
        my $fsStats = $mountedFSStats->{$fs};

        printf( "  %s: %s used out of %s (%.2f%%)\n",
            $fs,
            getHumanSize($fsStats->{"Used"}),
            getHumanSize($fsStats->{"Size"}),
            $fsStats->{"Used"}*100.0 / $fsStats->{"Size"}
        );
    }
    print( "\n" );
}


sub printIntelGDLStats {
    my ($gdlStats) = @_;
    my $totalSize = 0;

    print( "Intel Display Driver statistics:\n" );

    foreach my $stat (@$gdlStats) {
        printf( "  Buffer %4d x %4d %-12s %s\n",
            $stat->{"width"}, $stat->{"height"},
            "(" . getHumanSize($stat->{"size"}) . ")", $stat->{"pix_fmt"} );
        $totalSize += $stat->{"size"};
    }
    printf( "  Total size: %s\n\n", getHumanSize($totalSize) );
}


# ---------------------------------------
# --   Print polling stats on STDOUT   --
# ---------------------------------------

sub printPollMemStats {
    my ($memStats) = @_;

    print( "General memory:\n" );
    print( "MemFree\n" );

    foreach my $currentStats (@$memStats) {
        printf( "%d\n", $currentStats->{"MemFree"} );
    }
    print( "\n" );
}


sub printPollProcessesStats {
    my ($processesStats) = @_;

    print( "Processes stats:\n" );

    foreach my $processName (@PROCESSES_FILTER) {
        printf( "%s\n", $processName );
        print( "VmSize;VmPeak;Rss;Pss;Private;Shared\n" );

        foreach my $currentStats (@$processesStats) {
            my $processStats = $currentStats->{$processName};
            my $vmSize = 0;
            my $vmPeak = 0;
            my $rss = 0;
            my $pss = 0;
            my $privateRss = 0;
            my $sharedRss = 0;

            if ( defined($processStats) ) {
                $vmSize = $processStats->{"VmSize"};
                $vmPeak = $processStats->{"VmPeak"};

                if ( exists($processStats->{"SectionsList"}) ) {
                    foreach my $section (@{$processStats->{"SectionsList"}}) {
                        $rss        += $section->{"Rss"};
                        $pss        += $section->{"Pss"};
                        $privateRss += $section->{"Private_Clean"} + $section->{"Private_Dirty"};
                        $sharedRss  += $section->{"Shared_Clean"} + $section->{"Shared_Dirty"};
                    }
                }
            }

            printf( "%d;%d;%d;%d;%d;%d\n",
                $vmSize, $vmPeak, $rss, $pss, $privateRss, $sharedRss );
        }
        print( "\n" );
    }
}


sub printPollMountedFSStats {
    my ($mountedFSStats) = @_;

    print( "File systems usage:\n" );
    foreach my $fs (@MOUNTED_FILE_SYSTEMS) {
        print( $fs );
        if ( $fs ne $MOUNTED_FILE_SYSTEMS[-1] ) {
            print( ";" );
        }
    }
    print( "\n" );

    foreach my $currentStats (@$mountedFSStats) {
        foreach my $fs (@MOUNTED_FILE_SYSTEMS) {
            my $stat = $currentStats->{$fs};

            print( $stat->{"Used"} );
            if ( $fs ne $MOUNTED_FILE_SYSTEMS[-1] ) {
                print( ";" );
            }
        }
        print( "\n" );
    }
    print( "\n" );
}


sub printPollIntelGDLStats {
    my ($gdlStats) = @_;

    print( "Intel Display Driver statistics:\n" );
    print( "Number of buffers;Buffers size\n" );
    foreach my $currentStats (@$gdlStats) {
        my $totalSize = 0;

        foreach my $stat (@$currentStats) {
            $totalSize += $stat->{"size"};
        }
        printf( "%d;%d\n", scalar @$currentStats, $totalSize );
    }
}


# ----------------------------------------
# --      Print stats in CSV files      --
# ----------------------------------------

sub exportPollMemStatsCSV {
    my ($memStats) = @_;
    my $filePathName = File::Spec->catfile( $OUTPUT_FILEPATH, "dynstats_LinuxMem.csv" );
    my $reportFileMode;
    my $fh;

    # Open the report file for writing.
    # If this is the first access to this report, create a new one
    # (if an older exists, it will be deleted).
    # Otherwise append a new CSV line to the existing report.
    $reportFileMode = $MEMSTATS_CSV_INITIALIZED ? ">>" : ">";
    open( $fh, $reportFileMode . $filePathName ) or
        die( "ERROR: Can't open the CSV file \"$filePathName\" !\n" );

    # If this is the first access to this report, print the CSV header.
    unless ( $MEMSTATS_CSV_INITIALIZED ) {
        print( $fh "Total memory,Free memory\n" );
    }

    # Append a CSV line for the given stats in the CSV report file.
    printf( $fh "%d,%d\n", $memStats->{"MemTotal"}, $memStats->{"MemFree"} );

    # Mark the report as already initialized and close the report file.
    $MEMSTATS_CSV_INITIALIZED = 1;
    close( $fh );
}


sub exportPollProcessesStatsCSV {
    my ($processesStats) = @_;

    foreach my $processName (@PROCESSES_FILTER) {
        my $processFileName = "dynstats_Process_" . $processName . ".csv";
        $processFileName =~ s/\s/_/g;
        my $reportFileMode;

        my $filePathName = File::Spec->catfile( $OUTPUT_FILEPATH, $processFileName );
        my $fh;

        # Open the report file for writing.
        # If this is the first access to this report, create a new one
        # (if an older exists, it will be deleted).
        # Otherwise append a new CSV line to the existing report.
        $reportFileMode = exists($PROCESSES_CSV_INITIALIZED{$processFileName}) ? ">>" : ">";
        open( $fh, $reportFileMode . $filePathName ) or
            die( "ERROR: Can't create the CSV file \"$filePathName\" !\n" );

        # If this is the first access to this report, print the CSV header.
        unless ( exists($PROCESSES_CSV_INITIALIZED{$processFileName}) ) {
            print( $fh "VmSize;VmPeak;Rss;Pss;Private;Shared\n" );
        }

        # Append a CSV line for the given stats in the CSV report file.
        # Note that if there is no stat for the current process, we export
        # a line with all 0 (we always export something: this let to keep
        # different processes reports in sync and identify where a process
        # exited).
        {
            my $processStats = $processesStats->{$processName};
            my $vmSize = 0;
            my $vmPeak = 0;
            my $rss = 0;
            my $pss = 0;
            my $privateRss = 0;
            my $sharedRss = 0;

            if ( defined($processStats) ) {
                $vmSize = $processStats->{"VmSize"};
                $vmPeak = $processStats->{"VmPeak"};

                if ( exists($processStats->{"SectionsList"}) ) {
                    foreach my $section (@{$processStats->{"SectionsList"}}) {
                        $rss        += $section->{"Rss"};
                        $pss        += $section->{"Pss"};
                        $privateRss += $section->{"Private_Clean"} + $section->{"Private_Dirty"};
                        $sharedRss  += $section->{"Shared_Clean"} + $section->{"Shared_Dirty"};
                    }
                }
            }

            printf( $fh "%d;%d;%d;%d;%d;%d\n",
                $vmSize, $vmPeak, $rss, $pss, $privateRss, $sharedRss );
        }

        # Mark the report as already initialized and close the report file.
        $PROCESSES_CSV_INITIALIZED{$processFileName} = 1;
        close( $fh );
    }
}


sub exportPollMountedFSStatsCSV {
    my ($mountedFSStats) = @_;
    my $filePathName = File::Spec->catfile( $OUTPUT_FILEPATH, "dynstats_MountedFS.csv" );
    my $reportFileMode;
    my $fh;

    foreach my $fs (@MOUNTED_FILE_SYSTEMS) {
        my $processFileName = "dynstats_MountedFS_" . $fs . ".csv";
        $processFileName =~ s/\s/_/g;
        $processFileName =~ s/\//_/g;
        my $reportFileMode;
        my $stat = $mountedFSStats->{$fs};

        my $filePathName = File::Spec->catfile( $OUTPUT_FILEPATH, $processFileName );
        my $fh;

        # Open the report file for writing.
        # If this is the first access to this report, create a new one
        # (if an older exists, it will be deleted).
        # Otherwise append a new CSV line to the existing report.
        $reportFileMode = exists($MOUNTEDFS_CSV_INITIALIZED{$fs}) ? ">>" : ">";
        open( $fh, $reportFileMode . $filePathName ) or
            die( "ERROR: Can't create the CSV file \"$filePathName\" !\n" );

        # If this is the first access to this report, print the CSV header.
        unless ( exists($MOUNTEDFS_CSV_INITIALIZED{$fs}) ) {
            print( $fh "Size,Used,Free\n" );
        }

        # Append a CSV line for the given stats in the CSV report file.
        # Note that if there is no stat for the current process, we export
        # a line with all 0 (we always export something: this let to keep
        # different processes reports in sync and identify where a process
        # exited).
        printf( $fh "%d;%d;%d\n", $stat->{"Size"}, $stat->{"Used"}, $stat->{"Free"} );

        # Mark the report as already initialized and close the report file.
        $MOUNTEDFS_CSV_INITIALIZED{$fs} = 1;
        close( $fh );
    }
}


sub exportPollIntelGDLStatsCSV {
    my ($gdlStats) = @_;
    my $filePathName = File::Spec->catfile( $OUTPUT_FILEPATH, "dynstats_IntelGDL.csv" );
    my $reportFileMode;
    my $fh;
    my $buffersSize = 0;

    # Open the report file for writing.
    # If this is the first access to this report, create a new one
    # (if an older exists, it will be deleted).
    # Otherwise append a new CSV line to the existing report.
    $reportFileMode = $INTELGDL_CSV_INITIALIZED ? ">>" : ">";
    open( $fh, $reportFileMode . $filePathName ) or
        die( "ERROR: Can't open the CSV file \"$filePathName\" !\n" );

    # If this is the first access to this report, print the CSV header.
    unless ( $INTELGDL_CSV_INITIALIZED ) {
        print( $fh "Nb of buffers,Buffers size\n" );
    }

    # Sum the buffers sizes to get the current size
    # of the fill part of the GDL memory area.
    foreach my $buffer (@$gdlStats) {
        $buffersSize += $buffer->{"size"};
    }

    # Append a CSV line for the given stats in the CSV report file.
    printf( $fh "%d,%d\n", scalar @$gdlStats, $buffersSize );

    # Mark the report as already initialized and close the report file.
    $INTELGDL_CSV_INITIALIZED = 1;
    close( $fh );
}
