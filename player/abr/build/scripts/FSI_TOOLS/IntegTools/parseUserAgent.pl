#!/usr/bin/perl -w

use strict;

use Cwd 'realpath';
use FindBin qw($RealBin);
use File::Spec;
use File::Path;
use File::Basename;

my $TOOL_VERSION = "1.5.1";

my $INPUT_FILEPATHNAME;
my $OUTPUT_FILEPATHNAME;
my $FEATURES_DICT_FILEPATHNAME;
my $COMPONENTS_DICT_FILEPATHNAME;
my $THREADS_DICT_FILEPATHNAME;
my $TEMPORAL_MODE   = 0;
my $TEMPORAL_COLUMN = "CurrentFilling";
my $HTML_REPORT     = 0;
my $CSV_REPORT      = 0;
my $USE_SVG         = 0;

# Pools Info Hash Table List.
#
# An array of Hash Table references, one per User Agent dump.
# Heach Hash Table is organised like this:
#
# Key  : <process name>_<pool name>.
# Value: Reference to an array containing:
#   0: Pool name.
#   1: Process name.
#   2: Pool status (as a string).
#   3: Pool size.
#   4: Pool peak filling.
#   5: Pool current filling.
#   6: Pool high watermark.
#   7: Pool biggest block.
#   8: Pool fragments number.
#   9: Block Header size.
my @POOLS_INFO = ();
my $CURRENT_POOL_INFO;
my $SORTING_POOL_INFO;

# Threads Info Hash Table List.
#
# An array of Hash Table references, one per User Agent dump.
# Heach Hash Table is organised like this:
#
# Key  : <process name>_<thread id (in hexa without 0x prefix)>.
# Value: Reference to an array containing:
#   0: Thread name.
#   1: Process name.
#   2: Thread Id.
#   3: Thread priority.
#   4: Thread stack base.
#   5: Thread stack size.
#   6: Thread stack peak usage.
my @THREADS_INFO = ();
my $CURRENT_THREAD_INFO;

# Optional feature dictionary.
# Let us to match a Process and a Pool to a Feature.
# This is a Hash Table with this structure:
#
# Key  : <process name>_<pool name>.
# Value: Feature name.
my %FEATURES_DICTIONARY = ();

# Optional component pool dictionary.
# Let us to match a Pool to a Component.
# This is a Hash Table with this structure:
#
# Key  : <pool name>.
# Value: Component name.
my %COMPONENTS_DICTIONARY = ();

# Optional component thread dictionary.
# Let us to match a Thread to a Component.
# This is a Hash Table with this structure:
#
# Key  : <thread name>.
# Value: Component name.
my %THREADS_DICTIONARY = ();

# Hash table containing general information found in the parsed log.
# These keys are undefined if not found in the log.
#   MWVersion      : The last version found in the log.
#   MWMode         : The last compilation mode found in the log.
#   EPGVersion     : The last EPG version found in the log.
#   LinuxKernelMem : The last Linux Kernel Memory configuration found in the log.
#                    The value is a reference to an array containing:
#                      0: Seen memory (the memory Linux can see).
#                      1: Available memory (the memory available for user allocations in the seen memory).
#                      2: Kernel Code.
#                      3: Kernel Data.
#                      4: Reserved memory (bigphys area).
#                      5: Init memory (this memory is freed after Linux boot and can then be used by users).
#                      6: High memory.
my %GENERAL_INFO = ();

my $POOLMETRICS_REGEX      = qr{NDS:\s+.*\s+!MIL\s+(?:-FATF_METRIC|-FSI_UA_METRIC)\s+.*Memory size\s+(\d+)\s+(\w+)\s+Process\s+(\w+)\s+(\w+)\s+(\d+)\s+(\d+)\s+(\d+)};
my $POOLFRAGMENTS_REGEX    = qr{NDS:\s+.*\s+!MIL\s+(?:-FATF_METRIC|-FSI_UA_METRIC)\s+.*Memory free blocks\s+\d+\s+(\w+)\s+Process\s+(\w+)\s+(\d+)\s+(\d+)};
my $POOL_DUMP_END_REGEX    = qr{NDS:\s+.*\s+!MIL\s+(?:-FATF_METRIC|-FSI_UA_METRIC)\s+.*Memory size\s+\d+\s+all processes\s+Total\s+\w+\s+\d+\s+\d+\s+\d+};
my $POOLMETRICS_V2_REGEX   = qr{NDS:\s+.*\s+!MIL\s+-FSI_UA_METRIC\s+.*\[\d+\] Pool (\w+)/(\w+):\s+status=(\w+),\s+size=(\d+),\s+current_use=(\d+),\s+peak=(\d+),\s+high_watermark=(\d+),\s+fragments=(\d+),\s+biggest_block=(\d+),\s+block_header_size=(\d+)};
my $POOL_DUMP_END_V2_REGEX = qr{NDS:\s+.*\s+!MIL\s+-FSI_UA_METRIC\s+.*\[\d+\] All processes total:\s+status=\w+,\s+size=\d+,\s+current_use=\d+,\s+peak=\d+};
my $THREADMETRICS_REGEX    = qr{NDS:\s+.*\s+!MIL\s+-FSI_UA_METRIC\s+.*\[\d+\]\s+\d+\s+process=(\w+),\s+thread_name=(\w+),\s+pid=(\w+),\s+tid=(\w+),\s+priority=(\d+),\s+stack_base=(\w+),\s+stack_size=(\d+),\s+stack_peak_usage=(\d+)};
my $THREAD_DUMP_END_REGEX  = qr{NDS:\s+.*\s+!MIL\s+-FSI_UA_METRIC\s+.*\[\d+\]\s+End of all threads.};
my $MW_RELEASE_INFO_REGEX  = qr{NDS:\s+.*\s+!MIL\s+-SCD\s+.*\s+Release:\s+(\S+)\s+\((\S+)\)};
my $MW_BUILD_DATE_REGEX    = qr{NDS:\s+.*\s+!MIL\s+-SCD\s+.*\s+Build date:\s+(.*)$};
my $EPG_VERSION_INFO_REGEX = qr{NDS:\s+.*\s+!WARN\s+-AFL\s+.*\s+From application: ############### version :\s+(\S+)};
my $LINUX_KERNEL_MEM_REGEX = qr{\[\s+\d+\.\d+\] Memory: (\d+)k/(\d+)k available \((\d+)k kernel code, (\d+)k reserved, (\d+)k data, (\d+)k init, (\d+)k highmem\)};


# Colors used to identify processes. If there is more than 5 processes, the color list loops.
# Note that these values are redundant with the CSS prologue: if you change one, change also the other...
my @PROCESSES_COLORS = ( 0xffb258, 0x58d2ff, 0xf99bff, 0xa1ffb3, 0xffc3d7 );


# --- Main entry ------------------------------------------------------------------------

checkArgs();

# Set the PLOTICUS_PREFABS environment variable for Ploticus.
$ENV{"PLOTICUS_PREFABS"} = File::Spec->catdir( $RealBin, "ploticus", "prefabs" );

# If the features dictionary is needed, load it.
if ( ($HTML_REPORT || $CSV_REPORT) && $FEATURES_DICT_FILEPATHNAME ) {
    unless ( loadFeaturesDictionary( $FEATURES_DICT_FILEPATHNAME ) ) {
        die( "ERROR: Error while loading features dictionary file !\n" );
    }
}

# If the components dictionary is needed, load it.
if ( ($HTML_REPORT || $CSV_REPORT) && $COMPONENTS_DICT_FILEPATHNAME ) {
    unless ( loadComponentsDictionary( $COMPONENTS_DICT_FILEPATHNAME ) ) {
        die( "ERROR: Error while loading components dictionary file !\n" );
    }
}

# If the threads dictionary is needed, load it.
if ( ($HTML_REPORT || $CSV_REPORT) && $THREADS_DICT_FILEPATHNAME ) {
    unless ( loadThreadsDictionary( $THREADS_DICT_FILEPATHNAME ) ) {
        die( "ERROR: Error while loading thread dictionary file !\n" );
    }
}

if ( ! loadInputData() ) {
    die( "ERROR: Can't load input data !\n" );
}

if ( @POOLS_INFO == 0 && @THREADS_INFO == 0 ) {
    die( "WARNING: No User Agent information found ! No report generated !\n" );
}

if ( $HTML_REPORT ) {
    dumpHTMLReport();
}
elsif ( $CSV_REPORT ) {
    dumpCSVReports();
}
else {
    if ( $TEMPORAL_MODE ) {
        dumpTemporalData();
    }
    else {
        dumpNonTemporalData();
    }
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
            elsif ( $arg eq "-version" ) {
                printVersion();
                exit;
            }
            elsif ( $arg =~ /^-temporal(?:=(\w+))?$/ ) {
                $TEMPORAL_MODE = 1;
                if ( $1 ) {
                    $TEMPORAL_COLUMN = $1;
                    if ( $TEMPORAL_COLUMN ne "CurrentFilling" && $TEMPORAL_COLUMN ne "PeakFilling"   &&
                         $TEMPORAL_COLUMN ne "PoolSize"       && $TEMPORAL_COLUMN ne "HighWatermark" &&
                         $TEMPORAL_COLUMN ne "BiggestBlock"   && $TEMPORAL_COLUMN ne "Fragments" )
                    {
                        die( "ERROR: Unknown temporal column \"$TEMPORAL_COLUMN\" !\n" );
                    }
                }
            }
            elsif ( $arg eq "-html" ) {
                $HTML_REPORT = 1;
            }
            elsif ( $arg eq "-csv" ) {
                $CSV_REPORT = 1;
            }
            elsif ( $arg eq "-features" ) {
                shift( @ARGV );
                if ( @ARGV > 0 ) {
                    $FEATURES_DICT_FILEPATHNAME = realpath( $ARGV[0] );
                }
                else {
                    die( "ERROR: Missing file name after -features argument !\n" );
                }
            }
            elsif ( $arg eq "-components" ) {
                shift( @ARGV );
                if ( @ARGV > 0 ) {
                    $COMPONENTS_DICT_FILEPATHNAME = realpath( $ARGV[0] );
                }
                else {
                    die( "ERROR: Missing file name after -components argument !\n" );
                }
            }
            elsif ( $arg eq "-threads" ) {
                shift( @ARGV );
                if ( @ARGV > 0 ) {
                    $THREADS_DICT_FILEPATHNAME = realpath( $ARGV[0] );
                }
                else {
                    die( "ERROR: Missing file name after -threads argument !\n" );
                }
            }
            elsif ( $arg eq "-svg" ) {
                $USE_SVG = 1;
            }
            elsif ( $arg eq "-o" ) {
                shift( @ARGV );
                if ( @ARGV > 0 ) {
                    $OUTPUT_FILEPATHNAME = realpath( $ARGV[0] );
                    unless ( $OUTPUT_FILEPATHNAME ) {
                        die( "ERROR: Path given to -o argument does not exists !\n" );
                    }
                }
                else {
                    die( "ERROR: Missing file name after -o argument !\n" );
                }
            }
            else {
                die( "ERROR: Unknown argument \"$arg\" !\n" );
            }
        }
        else {
            if ( @ARGV == 1 ) {
                $INPUT_FILEPATHNAME = realpath( $arg );
            }
            else {
                die( "ERROR: Arguments malformed !\n" );
            }
        }

        shift( @ARGV );
    }

    # Check that -o is present if -html is.
    if ( $HTML_REPORT && ! $OUTPUT_FILEPATHNAME ) {
        die( "ERROR: If you provide -html argument, you must also provide a -o one !\n" );
    }

    # Check that -html and -cvs are not used together.
    if ( $HTML_REPORT && $CSV_REPORT ) {
        die( "ERROR: Options -html and -csv can't be used together !\n" );
    }
}


sub printUsage {
    printf( "\n  parseUserAgent.pl V%s\n\n", $TOOL_VERSION );
    print(  "  Usage:\n" );
    printf( "    parseUserAgent.pl [-help] [-version] [-temporal[=<column>]] [-html|-csv]\n" );
    printf( "                      [-features <dict. file>] [-components <dict. file>]\n" );
    printf( "                      [-svg] [-o <output file>] [<File to parse>]\n\n" );
    printf( "      -help                    Display the script usage, do nothing else.\n" );
    printf( "      -version                 Display the script version, do nothing else.\n" );
    printf( "      -temporal=<column>       By default, the script shows the one shot statistics of the last\n");
    printf( "                               pool dump found in the input file(s). With this option, the script\n" );
    printf( "                               shows all the statistic found over time. Note the output is very\n" );
    printf( "                               different between the two modes.\n" );
    printf( "                               The optional column sub argument let to choose which datum will\n" );
    printf( "                               be displayed. By default it is the current pool fill. Possible\n" );
    printf( "                               values are:\n" );
    printf( "                                 CurrentFilling The current pool occupation (the default).\n" );
    printf( "                                 PeakFilling    The maximum pool occupation.\n" );
    printf( "                                 PoolSize       The pool size (almost useless because fixed over time).\n" );
    printf( "                                 HighWatermark  The pool high watermark.\n" );
    printf( "                                 BiggestBlock   The largest free block in the pool.\n" );
    printf( "                                 Fragments      The number of free blocks in the pool (fragmentation).\n" );
    printf( "      -html                    Output a complete HTML report instead of standard output report.\n" );
    printf( "      -csv                     Output CSV reports (one CSV file per report type) instead of standard\n" );
    printf( "                               output report.\n" );
    printf( "      -features <dict. file>   For HTML and CSV reports only: add statistics per feature. Need a\n" );
    printf( "                               dictionary file to map pools on features.\n" );
    printf( "      -components <dict. file> For HTML and CSV reports only: add statistics per component. Need a\n" );
    printf( "                               dictionary file to map pools on components.\n" );
    printf( "      -threads <dict. file>    For HTML and CSV reports only: add statistics per thread. Need a\n" );
    printf( "                               dictionary file to map threads on components.\n" );
    printf( "      -svg                     For HTML output report, generate graphs as inline SVG instead of\n" );
    printf( "                               external PNG. This option has no effect for outputs other than HTML.\n" );
    printf( "      -o <output file or path> For default report format, this contains the path and file name of the\n" );
    printf( "                               report instead of stdout by default.\n" );
    printf( "                               For HTML output (-html), this argument is required and contains the\n" );
    printf( "                               path and file name of the HTML main report file. Note that, except with\n" );
    printf( "                               -svg option, an img directory will be created in the given path containing\n" );
    printf( "                               the graphs. Please create a specific directory for each report or you\n" );
    printf( "                               will overwrite graphs of other reports.\n" );
    printf( "                               For CSV output (-csv), this argument is required and contains the\n" );
    printf( "                               path where to output the produced CSV files (there is one file per\n" );
    printf( "                               stat type).\n" );
    printf( "      <File or Path to parse>  If this is a file, assume this is a DIAG log and parse it. If this is\n" );
    printf( "                               a directory, search and parse the files memlog_*.csv and threadlog_*.csv\n" );
    printf( "                               in it. If this argument is not given, assume a DIAG log on stdin (filter\n" );
    printf( "                               mode).\n\n" );
}


sub printVersion {
    printf( "%s\n", $TOOL_VERSION );
}


# --------------------------
# --   Parsing services   --
# --------------------------

sub loadFeaturesDictionary {
    my ($filename) = @_;
    my $fh;

    # Check if the dictionary file exists.
    unless ( -f $filename ) {
        printf( STDERR "ERROR: Features dictionary file \"%s\" does not exists !\n", $filename );
        return 0;
    }

    # Open the dictionary file.
    unless ( open( $fh, "<$filename" ) ) {
        printf( STDERR "ERROR: Can't open features dictionary file \"%s\" !\n", $filename );
        return 0;
    }

    while ( my $line = <$fh> ) {
        chomp( $line );

        # Comment line.
        if ( $line =~ /^\s*#.*$/ ) {
        }
        # Dictionary entry.
        elsif ( $line =~ /^(\S+)\s+(\S+)\s+(.+)$/ ) {
            my $key = $1 . "_" . $2;

            if ( exists($FEATURES_DICTIONARY{$key}) ) {
                print( STDERR "WARNING: Features dictionary entry duplicated !\n" );
            }

            $FEATURES_DICTIONARY{$key} = $3;
        }
    }

    # Close the dictionary file.
    close( $fh );

    return 1;
}


sub loadComponentsDictionary {
    my ($filename) = @_;
    my $fh;

    # Check if the dictionary file exists.
    unless ( -f $filename ) {
        printf( STDERR "ERROR: Components dictionary file \"%s\" does not exists !\n", $filename );
        return 0;
    }

    # Open the dictionary file.
    unless ( open( $fh, "<$filename" ) ) {
        printf( STDERR "ERROR: Can't open components dictionary file \"%s\" !\n", $filename );
        return 0;
    }

    while ( my $line = <$fh> ) {
        chomp( $line );

        # Comment line.
        if ( $line =~ /^\s*#.*$/ ) {
        }
        # Dictionary entry.
        elsif ( $line =~ /^(\S+)\s+(\S+)$/ ) {
            my ($key, $value) = ($1, $2);

            if ( exists($COMPONENTS_DICTIONARY{$key}) ) {
                print( STDERR "WARNING: Components dictionary entry duplicated !\n" );
            }

            $COMPONENTS_DICTIONARY{$key} = $value;
        }
    }

    # Close the dictionary file.
    close( $fh );

    return 1;
}



sub loadThreadsDictionary {
    my ($filename) = @_;
    my $fh;

    # Check if the dictionary file exists.
    unless ( -f $filename ) {
        printf( STDERR "ERROR: Threads dictionary file \"%s\" does not exists !\n", $filename );
        return 0;
    }

    # Open the dictionary file.
    unless ( open( $fh, "<$filename" ) ) {
        printf( STDERR "ERROR: Can't open threads dictionary file \"%s\" !\n", $filename );
        return 0;
    }

    while ( my $line = <$fh> ) {
        chomp( $line );

        # Comment line.
        if ( $line =~ /^\s*#.*$/ ) {
        }
        # Dictionary entry.
        elsif ( $line =~ /^(\S+)\s+(\S+)$/ ) {
            my ($key, $value) = ($1, $2);

            if ( exists($THREADS_DICTIONARY{$key}) ) {
                print( STDERR "WARNING: Threads dictionary entry duplicated !\n" );
            }

            $THREADS_DICTIONARY{$key} = $value;
        }
    }

    # Close the dictionary file.
    close( $fh );

    return 1;
}


sub loadInputData {

    if ( $INPUT_FILEPATHNAME && -d $INPUT_FILEPATHNAME ) {
        if ( ! loadUAMemLogs() ) {
            return 0;
        }
        if ( ! loadUAThreadLogs() ) {
            return 0;
        }
    }
    else {
        loadDiagLog();
    }

    return 1;
}


sub loadDiagLog {
    my $fh;

    # If an input file argument has been given by the user, open this file to read from it.
    # Else read from STDIN (filter mode).
    if ( $INPUT_FILEPATHNAME ) {
        open( $fh, "<$INPUT_FILEPATHNAME" ) or
            die( "ERROR: Can't open input file \"$INPUT_FILEPATHNAME\" !\n" );
    }
    else {
        $fh = *STDIN;
    }

    # Read each line of the input, searching for User Agent patterns and filling our arrays.
    while ( <$fh> ) {
        chomp;
        if ( /$POOLMETRICS_REGEX/ ) {
            my ($memorySize, $processName, $poolName, $poolStatus, $poolCurrentFilling, $poolPeakFilling, $poolSize) =
                ($1, $2, $3, $4, $5, $6, $7);
            my $poolStruct;

            if ( $poolName ne "Total" ) {
                # Get the pool structure.
                $poolStruct = getPoolStruct( $processName, $poolName );

                # Update the pool structure with extracted information.
                $$poolStruct[2] = $poolStatus;
                $$poolStruct[3] = $poolSize;
                $$poolStruct[4] = $poolPeakFilling;
                $$poolStruct[5] = $poolCurrentFilling;
            }
        }
        elsif ( /$POOLFRAGMENTS_REGEX/ ) {
            my ($processName, $poolName, $poolBiggestBlock, $poolFragments) = ($1, $2, $3, $4);
            my $poolStruct;

            if ( $poolName ne "Total" ) {
                # Get the pool structure.
                $poolStruct = getPoolStruct( $processName, $poolName );

                # Update the pool structure with extracted information.
                $$poolStruct[7] = $poolBiggestBlock;
                $$poolStruct[8] = $poolFragments;
            }
        }
        elsif ( /$POOLMETRICS_V2_REGEX/ ) {
            my ($processName, $poolName, $poolStatus, $poolSize, $poolCurrentFilling,
                $poolPeakFilling, $poolHighWatermark, $poolFragments, $poolBiggestBlock,
                $blockHeaderSize) = ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10);
            my $poolStruct;

            # Get the pool structure.
            $poolStruct = getPoolStruct( $processName, $poolName );

            # Update the pool structure with extracted information.
            $$poolStruct[2] = $poolStatus;
            $$poolStruct[3] = $poolSize;
            $$poolStruct[4] = $poolPeakFilling;
            $$poolStruct[5] = $poolCurrentFilling;
            $$poolStruct[6] = $poolHighWatermark;
            $$poolStruct[7] = $poolBiggestBlock;
            $$poolStruct[8] = $poolFragments;
            $$poolStruct[9] = $blockHeaderSize;
        }
        elsif ( /$THREADMETRICS_REGEX/ ) {
            my ($processName, $threadName, $pid, $tid, $threadPriority, $threadStackBase,
                $threadStackSize, $threadStackPeakUsage) = ($1, $2, $3, $4, $5, $6, $7, $8);
            my $threadStruct;

            # Get the thread structure.
            $threadStruct = getThreadStruct( $processName, hex($tid) );

            # Update the thread structure with extracted information.
            # (Fields 1 and 2 are already filled by getThreadStruct()).
            $$threadStruct[0] = $threadName;
            $$threadStruct[3] = $threadPriority;
            $$threadStruct[4] = hex($threadStackBase);
            $$threadStruct[5] = $threadStackSize;
            $$threadStruct[6] = $threadStackPeakUsage;
        }
        elsif ( /$POOL_DUMP_END_REGEX/ || /$POOL_DUMP_END_V2_REGEX/ ) {
            commitCurrentPoolInfo();
        }
        elsif ( /$THREAD_DUMP_END_REGEX/ ) {
            commitCurrentThreadInfo();
        }
        elsif ( /$MW_RELEASE_INFO_REGEX/ ) {
            $GENERAL_INFO{"MWVersion"} = $1;
            $GENERAL_INFO{"MWMode"}    = $2;
        }
        elsif ( /$MW_BUILD_DATE_REGEX/ ) {
            $GENERAL_INFO{"MWBuildDate"} = $1;
        }
        elsif ( /$EPG_VERSION_INFO_REGEX/ ) {
            $GENERAL_INFO{"EPGVersion"} = $1;
        }
        elsif ( /$LINUX_KERNEL_MEM_REGEX/ ) {
            my ($availableMem, $seenMem, $kernelCode, $reservedMem, $kernelData, $initMem, $highMem) =
                ($1, $2, $3, $4, $5, $6, $7);

            $GENERAL_INFO{"LinuxKernelMem"} = [$seenMem*1024, $availableMem*1024, $kernelCode*1024,
                                               $kernelData*1024, $reservedMem*1024, $initMem*1024,
                                               $highMem*1024];
        }
    }

    # If an input file has been opened, close it.
    if ( $INPUT_FILEPATHNAME ) {
        close( $fh );
    }
}


sub loadUAMemLogs {
    my $fileGlob = File::Spec->catfile( $INPUT_FILEPATHNAME, "memlog_*.csv" );
    my %poolInfo = ();

    # Search the memlogs in the given directory,
    # and for each one load it in POOLS_INFO.
    foreach my $memlogFileName ( glob($fileGlob) ) {
        if ( $memlogFileName =~ /memlog_(\S+)\.csv$/ ) {
            if ( ! loadUAMemLog( $memlogFileName, $1 ) ) {
                return 0;
            }
        }
    }

    # Commit the current pool info to the POOLS_INFO list.
    if ( $CURRENT_POOL_INFO ) {
        commitCurrentPoolInfo();
    }
    else {
        printf( STDERR "WARNING: No memlog files found (no pools statistics).\n" );
    }

    return 1;
}


sub loadUAMemLog {
    my ($filePathName, $processName) = @_;
    my $fh;

    # Open the CSV memory log for reading.
    open( $fh, "<$filePathName" ) or
        die( "ERROR: Can't open input file \"$filePathName\" !\n" );

    # Read the first line which is the header (we don't care about it).
    <$fh>;

    # Parse the file and fill the poolInfo Hash Table.
    while ( <$fh> ) {
        chomp;

        # Split the current line in CSV fields.
        my @fields = split( /,/, $_ );

        # CSV V1 file detection.
        if ( @fields == 5 ) {
            # Name the fields (for code readability only).
            my ($poolName, $poolFreeSize, $poolSize, $blockHeaderSize, $poolPeakFilling) = @fields;

            # Get the current pool structure and fill it with read data.
            my $poolStruct = getPoolStruct( $processName, $poolName );
            $$poolStruct[3] = $poolSize;
            $$poolStruct[4] = $poolPeakFilling;
            $$poolStruct[5] = $poolSize - $poolFreeSize;
            $$poolStruct[9] = $blockHeaderSize;
        }
        # CSV V2 file detection.
        elsif ( @fields == 9 ) {
            # Name the fields (for code readability only).
            my ($poolName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
                $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @fields;

            # Get the current pool structure and fill it with read data.
            my $poolStruct = getPoolStruct( $processName, $poolName );
            $$poolStruct[2] = $poolStatus;
            $$poolStruct[3] = $poolSize;
            $$poolStruct[4] = $poolPeakFilling;
            $$poolStruct[5] = $poolCurrentFilling;
            $$poolStruct[6] = $poolHighWatermark;
            $$poolStruct[7] = $poolBiggestBlock;
            $$poolStruct[8] = $poolFragments;
            $$poolStruct[9] = $blockHeaderSize;
        }
        # Unrecongnized format !
        else {
            printf( STDERR "ERROR: Unrecognize input CSV format in \"%s\" !\n", $filePathName );
            return 0;
        }
    }

    # Close the CSV memory log.
    close( $fh );
    return 1;
}


sub loadUAThreadLogs {
    my $fileGlob = File::Spec->catfile( $INPUT_FILEPATHNAME, "threadlog_*.csv" );
    my %threadInfo = ();

    # Search the threadlogs in the given directory,
    # and for each one load it in THREADS_INFO.
    foreach my $threadlogFileName ( glob($fileGlob) ) {
        if ( $threadlogFileName =~ /threadlog_(\S+)\.csv$/ ) {
            if ( ! loadUAThreadLog( $threadlogFileName, $1 ) ) {
                return 0;
            }
        }
    }

    # Commit the current thread info to the THREADS_INFO list.
    if ( $CURRENT_THREAD_INFO ) {
        commitCurrentThreadInfo();
    }
    else {
        printf( STDERR "WARNING: No threadlog files found (no threads statistics).\n" );
    }

    return 1;
}


sub loadUAThreadLog {
    my ($filePathName, $processName) = @_;
    my $fh;

    # Open the CSV thread log for reading.
    open( $fh, "<$filePathName" ) or
        die( "ERROR: Can't open input file \"$filePathName\" !\n" );

    # Read the first line which is the header (we don't care about it).
    <$fh>;

    # Parse the file and fill the threadInfo Hash Table.
    while ( <$fh> ) {
        chomp;

        # Split the current line in CSV fields.
        my @fields = split( /,/, $_ );

        # Check that the number of field is what we expect.
        if ( @fields != 6 ) {
            printf( STDERR "ERROR: Unrecognize input CSV format in \"%s\" !\n", $filePathName );
            return 0;
        }

        # Name the fields (for code readability only).
        my ($threadName, $threadId, $threadPriority, $threadStackBase,
            $threadStackSize, $threadStackPeakUsage) = @fields;

        # Get the current pool structure and fill it with read data.
        # (Fields 1 and 2 are filled by getThreadStruct()).
        my $poolStruct = getThreadStruct( $processName, hex($threadId) );
        $$poolStruct[0] = $threadName;
        $$poolStruct[3] = $threadPriority;
        $$poolStruct[4] = hex($threadStackBase);
        $$poolStruct[5] = $threadStackSize;
        $$poolStruct[6] = $threadStackPeakUsage;
    }

    # Close the CSV thread log.
    close( $fh );
    return 1;
}


# --------------------------------
# --   Stdout output services   --
# --------------------------------

sub dumpNonTemporalData {
    my $info = $POOLS_INFO[-1];
    my @poolList;
    my $reportFH;

    # If an output file argument has been given by the user, open this file to write to it.
    # Else write to STDOUT.
    if ( $OUTPUT_FILEPATHNAME ) {
        # If the file already exists, delete it.
        if ( -f $OUTPUT_FILEPATHNAME || -l $OUTPUT_FILEPATHNAME ) {
            unlink( $OUTPUT_FILEPATHNAME );
        }

        # Open it for writing.
        open( $reportFH, ">$OUTPUT_FILEPATHNAME" ) or
            die( "ERROR: Can't open output file \"$OUTPUT_FILEPATHNAME\" !\n" );
    }
    else {
        $reportFH = *STDOUT;
    }

    $SORTING_POOL_INFO = $info;
    @poolList = sort( sortByProcessAndName keys( %$info ) );
    undef( $SORTING_POOL_INFO);

    print( $reportFH "Pool name,Process name,Status,Pool size,Peak filling,Current filling,High watermark,Biggest block,Fragments,Block Header size\n" );
    foreach my $poolKey (@poolList) {
        my $poolStruct = $info->{$poolKey};

        printf( $reportFH "%s,%s,%s,%d,%d,%d,%d,%d,%d,%d\n", $$poolStruct[0], $$poolStruct[1],
            $$poolStruct[2], $$poolStruct[3], $$poolStruct[4], $$poolStruct[5],
            $$poolStruct[6], $$poolStruct[7], $$poolStruct[8], $$poolStruct[9] );
    }

    # If an output file has been opened, close it.
    if ( $OUTPUT_FILEPATHNAME ) {
        close( $reportFH );
    }
}


sub dumpTemporalData {
    my $firstInfo = $POOLS_INFO[0];
    my @poolList;
    my $columnIndice;
    my $firstFlag;
    my $reportFH;

    # If an output file argument has been given by the user, open this file to write to it.
    # Else write to STDOUT.
    if ( $OUTPUT_FILEPATHNAME ) {
        # If the file already exists, delete it.
        if ( -f $OUTPUT_FILEPATHNAME || -l $OUTPUT_FILEPATHNAME ) {
            unlink( $OUTPUT_FILEPATHNAME );
        }

        # Open it for writing.
        open( $reportFH, ">$OUTPUT_FILEPATHNAME" ) or
            die( "ERROR: Can't open output file \"$OUTPUT_FILEPATHNAME\" !\n" );
    }
    else {
        $reportFH = *STDOUT;
    }

    if ( $TEMPORAL_COLUMN eq "CurrentFilling" ) {
        $columnIndice = 5;
    }
    elsif ( $TEMPORAL_COLUMN eq "PeakFilling" ) {
        $columnIndice = 4;
    }
    elsif ( $TEMPORAL_COLUMN eq "PoolSize" ) {
        $columnIndice = 3;
    }
    elsif ( $TEMPORAL_COLUMN eq "HighWatermark" ) {
        $columnIndice = 6;
    }
    elsif ( $TEMPORAL_COLUMN eq "BiggestBlock" ) {
        $columnIndice = 7;
    }
    elsif ( $TEMPORAL_COLUMN eq "Fragments" ) {
        $columnIndice = 8;
    }

    $SORTING_POOL_INFO = $firstInfo;
    @poolList = sort( sortByProcessAndName keys( %$firstInfo ) );
    undef( $SORTING_POOL_INFO);

    # Print the pool names in CSV format in the order of the preceding sorting (CSV header).
    $firstFlag = 1;
    foreach my $poolKey (@poolList) {
        my $poolStruct = $firstInfo->{$poolKey};

        if ( $firstFlag ) {
            print( $reportFH $$poolStruct[0] );
            $firstFlag = 0;
        }
        else {
            print( $reportFH "," . $$poolStruct[0] );
        }
    }
    print( $reportFH "\n" );

    # Print each stored info in CSV for the requested collumn (CSV data).
    foreach my $poolInfo (@POOLS_INFO) {
        $firstFlag = 1;
        foreach my $poolKey (@poolList) {
            my $poolStruct = $poolInfo->{$poolKey};

            if ( $firstFlag ) {
                print( $reportFH $$poolStruct[$columnIndice] );
                $firstFlag = 0;
            }
            else {
                print( $reportFH "," . $$poolStruct[$columnIndice] );
            }
        }
        print( $reportFH "\n" );
    }

    # If an output file has been opened, close it.
    if ( $OUTPUT_FILEPATHNAME ) {
        close( $reportFH );
    }
}


# ------------------------------
# --   HTML output services   --
# ------------------------------

sub dumpHTMLReport {
    my ($outputFileName, $outputFilePath, $outputFileSuffix) = fileparse( $OUTPUT_FILEPATHNAME, qr{\.[^.]*} );
    my $reportFH;

    # Check that the report directory exists.
    unless ( -d $outputFilePath ) {
        die( "ERROR: The given report output directory \"$outputFilePath\" does not exists !\n" );
    }

    # Check if an old report already exists, delete it if there is one.
    if ( -f $OUTPUT_FILEPATHNAME || -l $OUTPUT_FILEPATHNAME ) {
        if ( 0 == unlink( $OUTPUT_FILEPATHNAME ) ) {
            die( "ERROR: Can't remove the old report \"$OUTPUT_FILEPATHNAME\" !\n" );
        }
    }

    # Non SVG reports need an "img" directory to get the graph files.
    unless ( $USE_SVG ) {
        my $imgPath;

        # Build the output image path (where the HTML embeded images will be generated).
        $imgPath = File::Spec->catdir( $outputFilePath, "img" );

        # If it already exists, remove it completely and recreate an empty new one.
        if ( -d $imgPath ) {
            if ( 0 == rmtree( $imgPath ) ) {
                die( "ERROR: Can't remove an old report image directory (${imgPath}) !\n" );
            }
        }
        unless ( mkdir( $imgPath ) ) {
            die( "ERROR: Can't create the image directory \"${imgPath}\" for HTML report !\n" );
        }
    }

    # Open the report file for writing.
    open( $reportFH, ">$OUTPUT_FILEPATHNAME" ) or
        die( "ERROR: Can't create the report file \"$OUTPUT_FILEPATHNAME\" !\n" );

    # Generate the HTML report.
    generateHTMLPrologue( $reportFH );
    generateHTMLTopTitle( $reportFH );
    generateHTMLGeneralInfo( $reportFH, \%GENERAL_INFO );
    if ( @POOLS_INFO > 0 ) {
        generateHTMLPoolProcessesSummary( $reportFH, $POOLS_INFO[-1] );
        if ( $FEATURES_DICT_FILEPATHNAME ) {
            generateHTMLPoolFeaturesSummary( $reportFH, $POOLS_INFO[-1] );
        }
        generateHTMLPoolStackGraphs( $reportFH, \@POOLS_INFO );
        generateHTMLPoolInfosTable( $reportFH, $POOLS_INFO[-1] );
    }
    generateHTMLEpilogue( $reportFH );

    # Close the report file.
    close( $reportFH );
}


# -----------------------------
# --   CSV output services   --
# -----------------------------

sub dumpCSVReports {
    my $outputFilePath = $OUTPUT_FILEPATHNAME;

    # Check that the report directory exists.
    unless ( -d $outputFilePath ) {
        die( "ERROR: The given report output directory \"$outputFilePath\" does not exists !\n" );
    }

    dumpCSVReport_Pools( $outputFilePath, "UserAgent_PerPool.csv" );
    dumpCSVReport_Threads( $outputFilePath, "UserAgent_PerThread.csv" );
    dumpCSVReport_Processes( $outputFilePath, "UserAgent_PerProcess.csv" );
    dumpCSVReport_Features( $outputFilePath, "UserAgent_PerFeature.csv" );
    dumpCSVReport_Components( $outputFilePath, "UserAgent_PerComponent.csv" );
    dumpCSVReport_LinuxKernelMem( $outputFilePath, "UserAgent_LinuxKernelMem.csv" );
}


sub dumpCSVReport_Pools {
    my ($outputPath, $outputFileName) = @_;
    my $reportFilePathName = File::Spec->catfile( $outputPath, $outputFileName );
    my $poolInfo = $POOLS_INFO[-1];
    my %poolsSummary = ();
    my $reportFH;

    # Open the report file for writing.
    open( $reportFH, ">" . $reportFilePathName ) or
        die( "ERROR: Can't create the report file \"$reportFilePathName\" !\n" );

    # For each pool, accumulate the stats in a temporary Hash Table.
    # (Group the stats of the pools with the same name whatever the process).
    foreach my $poolKey (keys %$poolInfo) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};

        # If the current pool name already exists in our temporary Hash Table,
        # accumulate the new stats with the preceding ones.
        if ( exists $poolsSummary{$poolName} ) {
            my $poolInfoSummary = $poolsSummary{$poolName};

            if ( lc($poolStatus) ne "ok" ) {
                $poolInfoSummary->[2] = $poolStatus;
            }
            $poolInfoSummary->[3] += $poolSize;
            $poolInfoSummary->[4] += $poolPeakFilling;
            $poolInfoSummary->[5] += $poolCurrentFilling;
            $poolInfoSummary->[6] += $poolHighWatermark;
            if ( $poolBiggestBlock > $poolInfoSummary->[7] ) {
                $poolInfoSummary->[7] = $poolBiggestBlock;
            }
            $poolInfoSummary->[8] += $poolFragments;
            $poolInfoSummary->[9] = $blockHeaderSize;
        }
        # If the current pool name does not exists in our temporary Hash Table,
        # create a new entry with a copy of the current pool stats.
        else {
            my @poolInfoSummary = @{$poolInfo->{$poolKey}};

            $poolsSummary{$poolName} = \@poolInfoSummary;
        }
    }

    # Print the CSV header line.
    print( $reportFH "Pool Name,Free,Total,Block Header,Max Allocated\n" );

    # Fill the CSV report with the accumulated stats of our temporary Hash Table.
    # Sort the stats by pool name in the report.
    foreach my $poolKey (sort {lc($a) cmp lc($b)} keys(%poolsSummary)) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolsSummary{$poolKey}};

        # Print the current statistic line.
        printf( $reportFH "%s,%d,%d,%d,%d\n", $poolName, $poolSize-$poolCurrentFilling,
            $poolSize, $blockHeaderSize, $poolPeakFilling );
    }

    # Close the report file.
    close( $reportFH );
}


sub dumpCSVReport_Threads {
    my ($outputPath, $outputFileName) = @_;
    my $reportFilePathName = File::Spec->catfile( $outputPath, $outputFileName );
    my $threadInfo = $THREADS_INFO[-1];
    my $reportFH;

    # Open the report file for writing.
    open( $reportFH, ">" . $reportFilePathName ) or
        die( "ERROR: Can't create the report file \"$reportFilePathName\" !\n" );

    # Print the CSV header line.
    print( $reportFH "Thread Name,Process Name,Thread Id,Priority,Stack Base,Stack Size,Stack Peak Usage\n" );

    # Fill the CSV report with the last thread info available.
    # Sort the stats by process and thread name in the report.
    foreach my $threadKey (sort {
            # First compare the Process name.
            my $appCmp = (lc($threadInfo->{$a}->[1]) cmp lc($threadInfo->{$b}->[1]));

            if ( 0 == $appCmp ) {
                # If the processes names are the same, compare the thread name.
                return (lc($threadInfo->{$a}->[0]) cmp lc($threadInfo->{$b}->[0]))
            }
            else {
                return $appCmp;
            }
        } keys(%$threadInfo)) {

        my ($threadName, $processName, $threadId, $threadPriority, $threadStackBase,
            $threadStackSize, $threadStackPeakUsage) = @{$threadInfo->{$threadKey}};

        # Print the current statistic line.
        printf( $reportFH "%s,%s,0x%08x,%d,0x%08x,%d,%d\n", $threadName, $processName,
            $threadId, $threadPriority, $threadStackBase, $threadStackSize, $threadStackPeakUsage );
    }

    # Close the report file.
    close( $reportFH );
}


sub dumpCSVReport_Processes {
    my ($outputPath, $outputFileName) = @_;
    my $reportFilePathName = File::Spec->catfile( $outputPath, $outputFileName );
    my $poolInfo = $POOLS_INFO[-1];
    my $threadInfo = $THREADS_INFO[-1];
    my $reportFH;

    # Processes summary Hash Table.
    # Key  : Process name.
    # Value: Reference to an array containing:
    #   0: Accumulated pool sizes.
    #   1: Accumulated current pools filling.
    #   2: Accumulated peak pools filling.
    #   3: Accumulated stack sizes.
    #   4: Accumulated peak stack usage.
    my %processesSummary = ();

    # Open the report file for writing.
    open( $reportFH, ">" . $reportFilePathName ) or
        die( "ERROR: Can't create the report file \"$reportFilePathName\" !\n" );

    # For each pool, accumulate the stats in a temporary Hash Table per Process.
    foreach my $poolKey (keys %$poolInfo) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};

        # If the current process name already exists in our temporary Hash Table,
        # accumulate the new stats with the preceding ones.
        if ( exists($processesSummary{$processName}) ) {
            my $processSummary = $processesSummary{$processName};

            $processSummary->[0] += $poolSize;
            $processSummary->[1] += $poolCurrentFilling;
            $processSummary->[2] += $poolPeakFilling;
        }
        # If the current process name does not exists in our temporary Hash Table,
        # create a new entry with the current stats.
        else {
            my @processSummary = ($poolSize, $poolCurrentFilling, $poolPeakFilling, 0, 0);
            $processesSummary{$processName} = \@processSummary;
        }
    }

    # For each thread, accumulate the stats in a temporary Hash Table per Process.
    foreach my $threadKey (keys %$threadInfo) {
        my ($threadName, $processName, $threadId, $threadPriority, $threadStackBase,
            $threadStackSize, $threadStackPeakUsage) = @{$threadInfo->{$threadKey}};

        # If the current process name already exists in our temporary Hash Table,
        # accumulate the new stats with the preceding ones.
        if ( exists($processesSummary{$processName}) ) {
            my $processSummary = $processesSummary{$processName};

            $processSummary->[3] += $threadStackSize;
            $processSummary->[4] += $threadStackPeakUsage;
        }
        # If the current process name does not exists in our temporary Hash Table,
        # create a new entry with the current stats.
        else {
            my @processSummary = (0, 0, 0, $threadStackSize, $threadStackPeakUsage);
            $processesSummary{$processName} = \@processSummary;
        }
    }

    # Print the CSV header line.
    print( $reportFH "Process,Free,Total,Max Allocated,Total Stack,Total Peak Stack\n" );

    # Fill the CSV report with the accumulated stats of our temporary Hash Table.
    # Sort the stats by process name in the report.
    foreach my $processName (sort {lc($a) cmp lc($b)} keys(%processesSummary)) {
        my ($poolsSize, $poolsCurrentFilling, $poolsPeakFilling,
            $threadStackSize, $threadStackPeakUsage) = @{$processesSummary{$processName}};

        printf( $reportFH "%s,%d,%d,%d,%d,%d\n", $processName, $poolsSize-$poolsCurrentFilling,
            $poolsSize, $poolsPeakFilling, $threadStackSize, $threadStackPeakUsage );
    }

    # Close the report file.
    close( $reportFH );
}


sub dumpCSVReport_Features {
    my ($outputPath, $outputFileName) = @_;
    my $reportFilePathName = File::Spec->catfile( $outputPath, $outputFileName );
    my $poolInfo = $POOLS_INFO[-1];
    my $reportFH;

    # Processes summary Hash Table.
    # Key  : Feature name.
    # Value: Reference to an array containing:
    #   0: Accumulated pool sizes.
    #   1: Accumulated current pools filling.
    #   2: Accumulated peak pools filling.
    my %featuresSummary = ();

    # Open the report file for writing.
    open( $reportFH, ">" . $reportFilePathName ) or
        die( "ERROR: Can't create the report file \"$reportFilePathName\" !\n" );

    # For each pool, accumulate the stats in a temporary Hash Table per Feature.
    foreach my $poolKey (keys %$poolInfo) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};
        my $featureKey = $processName . '_' . $poolName;
        my $feature;

        # Determine the Feature name for the current pool stats.
        $feature = $FEATURES_DICTIONARY{$featureKey};
        if ( ! defined($feature) ) {
            printf( STDERR "WARNING: No feature found in dictionary for pool %s of process %s.\n", $poolName, $processName );
            $feature = "Unknown";
        }

        # If the current feature name already exists in our temporary Hash Table,
        # accumulate the new stats with the preceding ones.
        if ( exists($featuresSummary{$feature}) ) {
            my $featureSummary = $featuresSummary{$feature};

            $featureSummary->[0] += $poolSize;
            $featureSummary->[1] += $poolCurrentFilling;
            $featureSummary->[2] += $poolPeakFilling;
        }
        # If the current feature name does not exists in our temporary Hash Table,
        # create a new entry with the current stats.
        else {
            my @featureSummary = ($poolSize, $poolCurrentFilling, $poolPeakFilling);
            $featuresSummary{$feature} = \@featureSummary;
        }
    }

    # Print the CSV header line.
    print( $reportFH "Feature,Free,Total,Max Allocated\n" );

    # Fill the CSV report with the accumulated stats of our temporary Hash Table.
    # Sort the stats by feature name in the report.
    foreach my $feature (sort {lc($a) cmp lc($b)} keys(%featuresSummary)) {
        my ($poolsSize, $poolsCurrentFilling, $poolsPeakFilling) = @{$featuresSummary{$feature}};

        printf( $reportFH "%s,%d,%d,%d\n", $feature, $poolsSize-$poolsCurrentFilling,
            $poolsSize, $poolsPeakFilling );
    }

    # Close the report file.
    close( $reportFH );
}


sub dumpCSVReport_Components {
    my ($outputPath, $outputFileName) = @_;
    my $reportFilePathName = File::Spec->catfile( $outputPath, $outputFileName );
    my $poolInfo = $POOLS_INFO[-1];
    my $threadInfo = $THREADS_INFO[-1];
    my $reportFH;

    # Processes summary Hash Table.
    # Key  : Component name.
    # Value: Reference to an array containing:
    #   0: Accumulated pool sizes.
    #   1: Accumulated current pools filling.
    #   2: Accumulated peak pools filling.
    #   3: Accumulated stack sizes.
    #   4: Accumulated peak stack usage.
    my %componentsSummary = ();

    # Open the report file for writing.
    open( $reportFH, ">" . $reportFilePathName ) or
        die( "ERROR: Can't create the report file \"$reportFilePathName\" !\n" );

    # For each pool, accumulate the stats in a temporary Hash Table per Component.
    foreach my $poolKey (keys %$poolInfo) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};
        my $component;

        # Determine the Component name for the current pool stats.
        $component = $COMPONENTS_DICTIONARY{$poolName};
        if ( ! defined($component) ) {
            printf( STDERR "WARNING: No component found in dictionary for pool %s.\n", $poolName );
            $component = "Unknown";
        }

        # If the current component name already exists in our temporary Hash Table,
        # accumulate the new stats with the preceding ones.
        if ( exists($componentsSummary{$component}) ) {
            my $componentSummary = $componentsSummary{$component};

            $componentSummary->[0] += $poolSize;
            $componentSummary->[1] += $poolCurrentFilling;
            $componentSummary->[2] += $poolPeakFilling;
        }
        # If the current component name does not exists in our temporary Hash Table,
        # create a new entry with the current stats.
        else {
            my @componentSummary = ($poolSize, $poolCurrentFilling, $poolPeakFilling, 0, 0);
            $componentsSummary{$component} = \@componentSummary;
        }
    }

    # For each thread, accumulate the stats in a temporary Hash Table per Component.
    foreach my $threadKey (keys %$threadInfo) {
        my ($threadName, $processName, $threadId, $threadPriority, $threadStackBase,
            $threadStackSize, $threadStackPeakUsage) = @{$threadInfo->{$threadKey}};
        my $component;

        # Determine the Component name for the current thread stats.
        $component = $THREADS_DICTIONARY{$threadName};
        if ( ! defined($component) ) {
            printf( STDERR "WARNING: No component found in dictionary for thread %s.\n", $threadName );
            $component = "Unknown";
        }

        # If the current component name already exists in our temporary Hash Table,
        # accumulate the new stats with the preceding ones.
        if ( exists($componentsSummary{$component}) ) {
            my $componentSummary = $componentsSummary{$component};

            $componentSummary->[3] += $threadStackSize;
            $componentSummary->[4] += $threadStackPeakUsage;
        }
        # If the current component name does not exists in our temporary Hash Table,
        # create a new entry with the current stats.
        else {
            my @componentSummary = (0, 0, 0, $threadStackSize, $threadStackPeakUsage);
            $componentsSummary{$component} = \@componentSummary;
        }
    }

    # Print the CSV header line.
    print( $reportFH "Component,Free,Total,Max Allocated,Total Stack,Total Peak Stack\n" );

    # Fill the CSV report with the accumulated stats of our temporary Hash Table.
    # Sort the stats by component name in the report.
    foreach my $component (sort {lc($a) cmp lc($b)} keys(%componentsSummary)) {
        my ($poolsSize, $poolsCurrentFilling, $poolsPeakFilling,
            $threadStackSize, $threadStackPeakUsage) = @{$componentsSummary{$component}};

        printf( $reportFH "%s,%d,%d,%d,%d,%d\n", $component, $poolsSize-$poolsCurrentFilling,
            $poolsSize, $poolsPeakFilling, $threadStackSize, $threadStackPeakUsage );
    }

    # Close the report file.
    close( $reportFH );
}


sub dumpCSVReport_LinuxKernelMem {
    my ($outputPath, $outputFileName) = @_;
    my $reportFilePathName = File::Spec->catfile( $outputPath, $outputFileName );
    my $poolInfo = $POOLS_INFO[-1];
    my $reportFH;

    # Open the report file for writing.
    open( $reportFH, ">" . $reportFilePathName ) or
        die( "ERROR: Can't create the report file \"$reportFilePathName\" !\n" );

    # Print the CSV header line.
    print( $reportFH "Seen memory,Available memory,Kernel code,Kernel data,Reserved memory,Init memory,High memory\n" );

    # Print the data.
    if ( exists($GENERAL_INFO{LinuxKernelMem}) ) {
        my $kernelMem = $GENERAL_INFO{LinuxKernelMem};

        printf( $reportFH "%d,%d,%d,%d,%d,%d,%d\n", $kernelMem->[0], $kernelMem->[1], $kernelMem->[2],
            $kernelMem->[3], $kernelMem->[4], $kernelMem->[5], $kernelMem->[6] );
    }

    # Close the report file.
    close( $reportFH );
}


# ------------------------------
# --  Miscellaneous services  --
# ------------------------------

sub getPoolStruct {
    my ($processName, $poolName) = @_;
    my $poolStruct;
    my $hashKey = $processName . '_' . $poolName;

    unless ( $CURRENT_POOL_INFO ) {
        my %poolInfoHash;
        $CURRENT_POOL_INFO = \%poolInfoHash;
    }

    if ( exists $CURRENT_POOL_INFO->{$hashKey} ) {
        $poolStruct = $CURRENT_POOL_INFO->{$hashKey};
    }
    else {
        # Struct = Pool Name, Process Name, Status, Pool Size, Peak Filling,
        #          Current Filling, Biggest block, Fragments, Block Header size.
        $poolStruct = [ $poolName, $processName, "", 0, 0, 0, 0, 0, 0, 0 ];

        # Set the default structure reference to the pool Hash Table.
        $CURRENT_POOL_INFO->{$hashKey} = $poolStruct;
    }

    return $poolStruct;
}


sub getThreadStruct {
    my ($processName, $threadId) = @_;
    my $threadStruct;
    my $hashKey = sprintf( "%s_%08X", $processName, $threadId );

    unless ( $CURRENT_THREAD_INFO ) {
        my %threadInfoHash;
        $CURRENT_THREAD_INFO = \%threadInfoHash;
    }

    if ( exists $CURRENT_THREAD_INFO->{$hashKey} ) {
        $threadStruct = $CURRENT_THREAD_INFO->{$hashKey};
    }
    else {
        # Struct = Thread Name, Process Name, Thread Id, Thread priority,
        #          Thread stack base, Thread stack size, Thread stack peak usage.
        $threadStruct = [ "", $processName, $threadId, 0, 0, 0, 0 ];

        # Set the default structure reference to the pool Hash Table.
        $CURRENT_THREAD_INFO->{$hashKey} = $threadStruct;
    }

    return $threadStruct;
}


sub commitCurrentPoolInfo {
    if ( $CURRENT_POOL_INFO ) {
        push( @POOLS_INFO, $CURRENT_POOL_INFO );
        undef( $CURRENT_POOL_INFO );
    }
    else {
        die( "INTERNAL ERROR: Try to commit an unexisting Pool Info !\n" );
    }
}


sub commitCurrentThreadInfo {
    if ( $CURRENT_THREAD_INFO ) {
        push( @THREADS_INFO, $CURRENT_THREAD_INFO );
        undef( $CURRENT_THREAD_INFO );
    }
    else {
        die( "INTERNAL ERROR: Try to commit an unexisting Thread Info !\n" );
    }
}


sub sortByProcessAndUnusedMem {
    my $poolStructA = $SORTING_POOL_INFO->{$a};
    my $poolStructB = $SORTING_POOL_INFO->{$b};

    # If both Process Name are the same, sort by unused space in the pool (Pool Size - Peak Filling).
    if ( $$poolStructA[1] eq $$poolStructB[1] ) {
        ($$poolStructB[3] - $$poolStructB[4]) <=> ($$poolStructA[3] - $$poolStructA[4]);
    }
    # Otherwise, sort by Process Name.
    else {
        $$poolStructA[1] cmp $$poolStructB[1];
    }
}


sub sortByProcessAndCriticalMem {
    my $poolStructA = $SORTING_POOL_INFO->{$a};
    my $poolStructB = $SORTING_POOL_INFO->{$b};

    # If both Process Name are the same, sort by critical space in the pool
    # (biggest Peak Filling proportion).
    if ( $$poolStructA[1] eq $$poolStructB[1] ) {
        # Protection against division by 0.
        if ( $$poolStructA[3] == 0 ) {
            return 1;
        }
        if ( $$poolStructB[3] == 0 ) {
            return -1;
        }

        # If no risk of division by 0, do the arithmetic comparison.
        (($$poolStructB[4] * 100.0) / $$poolStructB[3]) <=> (($$poolStructA[4] * 100.0) / $$poolStructA[3]);
    }
    # Otherwise, sort by Process Name.
    else {
        $$poolStructA[1] cmp $$poolStructB[1];
    }
}


sub sortByProcessAndName {
    my $poolStructA = $SORTING_POOL_INFO->{$a};
    my $poolStructB = $SORTING_POOL_INFO->{$b};

    # If both Process Name are the same, sort by pool Name.
    if ( $$poolStructA[1] eq $$poolStructB[1] ) {
        $$poolStructA[0] cmp $$poolStructB[0];
    }
    # Otherwise, sort by Process Name.
    else {
        $$poolStructA[1] cmp $$poolStructB[1];
    }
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


sub getLocalTime {
    my ($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst) = localtime();

    # Return the current time as a string with format "DD/MM/YYYY HH:MM:SS".
    return sprintf( "%02d/%02d/%04d %02d:%02d:%02d", $mday, $mon+1, $year+1900, $hour, $min, $sec );
}


sub getTimeFromGcc {
    my ($gccTime) = @_;
    my %monthOffset = (
            jan => 1,
            feb => 2,
            mar => 3,
            apr => 4,
            may => 5,
            jun => 6,
            jul => 7,
            aug => 8,
            sep => 9,
            oct => 10,
            nov => 11,
            dec => 12
        );

    # If the given string is identified as a Gcc preprocessor __DATE__ and __TIME__, convert
    # it to a "DD/MM/YYYY HH:MM:SS" string.
    if ( $gccTime =~ /^(\w+)\s+(\d+)\s+(\d+)\s+(\d+):(\d+):(\d+)/ ) {
        my ($month, $mday, $year, $hour, $min, $sec) = ($1, $2, $3, $4, $5, $6);

        unless ( exists( $monthOffset{lc($month)} ) ) {
            return $gccTime;
        }

        return sprintf( "%02d/%02d/%04d %02d:%02d:%02d", $mday, $monthOffset{lc($month)}, $year, $hour, $min, $sec );
    }
    # If the given string is unrecognised, return it without modification.
    else {
        return $gccTime;
    }
}


sub generateBitmapStackGraph {
    my ($poolName, $processName, $poolsInfo) = @_;
    my $poolSize;
    my $poolKey = $processName . '_' . $poolName;
    my ($outputFileName, $outputFilePath, $outputFileSuffix) = fileparse( $OUTPUT_FILEPATHNAME, qr{\.[^.]*} );
    my $imgPathName;
    my ($cmd, $cmdargs);
    my ($pid, $pipe);
    my $samplesNber;
    my $stackarea;
    my ($xinc, $xnumeric);

    $imgPathName = File::Spec->catfile( $outputFilePath, "img", "PoolUsage_" .
                                        $processName . '_' . $poolName . ".png" );

    $poolSize = $poolsInfo->[-1]->{$poolKey}[3];
    $samplesNber = scalar(@$poolsInfo);
    $stackarea = (@$poolsInfo > 3) ? "yes" : "no";

    if ( $samplesNber <= 10 ) {
        $xinc = 1;
        $xnumeric = "no";
    }
    else {
        $xinc = int($samplesNber/10);
        $xnumeric = "yes";
    }

    $cmd = File::Spec->catfile( $RealBin, "ploticus", "bin" , "pl" );
    $cmdargs = sprintf( "-png -prefab stack data=- delim=comma autow=no " .
                "ylbl=\"bytes\" ylbldistance=0.7 ygridskip=min yrange=\"0 %d\" ygrid=yes " .
                "xrange=\"1 %d\" xnumeric=%s xinc=%d " .
                "x=1 y=2 y2=3 y3=4 color=red color2=orange color3=green outline=yes stackarea=%s " .
                "legendfmt=across reverseleg=yes legend=\"-10 max\" name=Used name2=Peak name3=Unused -o %s\n",
            ($poolSize > 0) ? $poolSize : 1, $samplesNber, $xnumeric, $xinc, $stackarea, $imgPathName
        );

    $pid = open( $pipe, "|-" );
    $SIG{PIPE} = sub { die( "ERROR: Ploticus pipe broke !" ) };

    if ( $pid ) { # parent
        my $sampleCount = 1;

        foreach my $poolInfo (@$poolsInfo) {
            my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
                $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};

            print( $pipe
                $sampleCount . ',' .$poolCurrentFilling . ',' . 
                ($poolPeakFilling - $poolCurrentFilling) . ',' . ($poolSize - $poolPeakFilling) . "\n" );

            $sampleCount++;
        }
        close( $pipe ) or warn( "Ploticus exited $?" );
    } else { # child
        open( STDERR, ">/dev/null" );
        exec( $cmd . ' ' . $cmdargs ) or
            die( "ERROR: Can't exec Ploticus: $!" );
        # NOTREACHED
    }

#    if ( ($? >> 8) != 0 ) {
#        print( STDERR "WARNING: Ploticus failed to generate bargraph for pool ${poolName} of process ${processName} !\n" );
#        print( STDERR "         This may lead to a broken link in the generated report.\n" );
#    }
}


sub generateSVGStackGraph {
    my ($reportFH, $indentSpaces, $graphHeight, $poolName, $processName, $poolsInfo) = @_;

    # Graph hard coded metrics.
    my $graphMargin    = 10;
    my $barWidth       = 50;
    my $barMargin      = 10;
    my $yLabelBaseline = 10;

    # Other local variables.
    my $poolKey = $processName . '_' . $poolName;
    my $poolSize = $poolsInfo->[-1]->{$poolKey}[3];
    my $poolSizeMultiplier = ($poolSize != 0) ? ($graphHeight - (2*$graphMargin)) / $poolSize : 1;
    my $nbData = @$poolsInfo;
    my $currentDataX;
    my $initialDataX;
    my $dataXIncrement;
    my $stubsWidth;
    my $graphWidth;
    my $loop;
    my (@freeVals, @peakVals, @currentVals);

    my @yGrid = getYAxisGrid( $graphHeight-(2*$graphMargin)-1, $poolSize );

    $stubsWidth = (length($yGrid[1] * (@{$yGrid[2]} - 1)) * 12) + 6;
    if ( $nbData > 3 ) {
        $graphWidth = int(($graphHeight * 1.5) + 1);
        $initialDataX = $graphMargin + $yLabelBaseline + $stubsWidth + 2;
        $dataXIncrement = ($graphWidth - (2*$graphMargin) - $yLabelBaseline - $stubsWidth - 2) / ($nbData-1);
    }
    else {
        $graphWidth = $graphMargin*2 + $yLabelBaseline + $stubsWidth + 2 +
                      ($barWidth+(2*$barMargin)) * $nbData;
        $initialDataX = $graphMargin + $yLabelBaseline + $stubsWidth + 2 + $barMargin + 0.5;
        $dataXIncrement = $barWidth + (2*$barMargin);
    }

    # SVG header.
    printf( $reportFH "%*s<svg width=\"%dpx\" height=\"%dpx\" viewBox=\"0 0 %d %d\" xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\">\n",
        $indentSpaces, "", $graphWidth, $graphHeight, $graphWidth, $graphHeight );

    # Main background.
    printf( $reportFH "%*s  <rect x=\"0\" y=\"0\" width=\"%d\" height=\"%d\" fill=\"white\" />\n",
        $indentSpaces, "", $graphWidth, $graphHeight );

    # Vertical grid.
    foreach my $y (@{$yGrid[2]}) {
        my $graphY = ($graphHeight - $graphMargin - $y) - 0.5;

        printf( $reportFH "%*s  <line class=\"VertGrid\" x1=\"%d\" y1=\"%.1f\" x2=\"%d\" y2=\"%.1f\" />\n",
            $indentSpaces, "",
            $graphMargin + $yLabelBaseline + $stubsWidth + 2, $graphY,
            $graphWidth - $graphMargin, $graphY );
    }

    # Draw each bars or accumulate stack free/current/peak data if stacked curve.
    # Stacked curve instead of bars is selected automatically if the number of data
    # is beyond a treshold (currently hard coded to 3).
    $loop = 0;
    foreach my $poolInfo (@$poolsInfo) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};

        $currentDataX = $initialDataX + ($dataXIncrement*$loop);

        if ( $nbData <=3 ) {
            printf( $reportFH "%*s  <rect class=\"BarBoxElement\" x=\"%.1f\" y=\"%.1f\" width=\"%d\" height=\"%d\" fill=\"red\" />\n",
                $indentSpaces, "",
                $currentDataX,
                int($graphHeight - $graphMargin - ($poolCurrentFilling*$poolSizeMultiplier) + 0.5) - 0.5,
                $barWidth,
                int(($poolCurrentFilling*$poolSizeMultiplier) + 0.5) );
            printf( $reportFH "%*s  <rect class=\"BarBoxElement\" x=\"%.1f\" y=\"%.1f\" width=\"%d\" height=\"%d\" fill=\"orange\" />\n",
                $indentSpaces, "",
                $currentDataX,
                int($graphHeight - $graphMargin - ($poolPeakFilling*$poolSizeMultiplier) + 0.5 ) - 0.5,
                $barWidth,
                int((($poolPeakFilling-$poolCurrentFilling)*$poolSizeMultiplier) + 0.5) );
            printf( $reportFH "%*s  <rect class=\"BarBoxElement\" x=\"%.1f\" y=\"%.1f\" width=\"%d\" height=\"%d\" fill=\"green\" />\n",
                $indentSpaces, "",
                $currentDataX,
                $graphMargin + 0.5,
                $barWidth,
                int((($poolSize-$poolPeakFilling)*$poolSizeMultiplier) + 0.5) );
        }
        else {
            push( @freeVals,    $poolSize );
            push( @peakVals,    $poolPeakFilling );
            push( @currentVals, $poolCurrentFilling );
        }

        $loop++;
    }

    # If stacked curve selected, draw the curves with the data accumulated during
    # the preceding step.
    if ( $nbData > 3 ) {
        my @stackData = (
                [\@freeVals,    "green"],
                [\@peakVals,    "orange"],
                [\@currentVals, "red"]
            );

        foreach my $data (@stackData) {
            printf( $reportFH "%*s  <polygon class=\"StackedCurveElement\" points=\"", $indentSpaces, "" );

            for ( my $i = 0 ; $i < @$poolsInfo ; $i++ ) {
                printf( $reportFH "%.1f,%.1f,",
                    $initialDataX + ($dataXIncrement*$i),
                    $graphHeight - $graphMargin - ($data->[0][$i]*$poolSizeMultiplier) );
            }

            printf( $reportFH "%.1f,%.1f,%.1f,%.1f",
                $initialDataX + ($dataXIncrement*(@$poolsInfo-1)), $graphHeight - $graphMargin,
                $initialDataX , $graphHeight - $graphMargin );
            printf( $reportFH "\" fill=\"%s\" />\n", $data->[1] );
        }
    }

    # Draw the X/Y axes.
    printf( $reportFH "%*s  <polyline class=\"Axes\" points=\"%.1f,%.1f,%.1f,%.1f,%.1f,%.1f\" />\n",
        $indentSpaces, "",
        $graphMargin + $yLabelBaseline + $stubsWidth + 2 + 0.5, $graphMargin,
        $graphMargin + $yLabelBaseline + $stubsWidth + 2 + 0.5, $graphHeight - $graphMargin - 0.5,
        $graphWidth - $graphMargin, $graphHeight - $graphMargin - 0.5 );

    # Draw y axis tic marks and stubs.
    $loop = 0;
    foreach my $y (@{$yGrid[2]}) {
        my $graphY = ($graphHeight - $graphMargin - $y) - 0.5;

        printf( $reportFH "%*s  <line class=\"VertAxisTick\" x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" />\n",
            $indentSpaces, "",
            $graphMargin + $yLabelBaseline + $stubsWidth + 0.5, $graphY,
            $graphMargin + $yLabelBaseline + $stubsWidth + 4 + 0.5, $graphY );
        printf( $reportFH "%*s  <text class=\"VertAxisText\" x=\"%.1f\" y=\"%.1f\" fill=\"black\">%d</text>\n",
            $indentSpaces, "",
            $graphMargin + $yLabelBaseline + $stubsWidth - 1, $graphY, $yGrid[1]*$loop );

        $loop++;
    }

    # Draw y axis label.
    printf( $reportFH "%*s  <text class=\"VertLabel\" x=\"0\" y=\"0\" transform=\"rotate(-90),translate(%.1f,%d)\">Size in %s</text>\n",
        $indentSpaces, "",
        -((($graphHeight - (2*$graphMargin)) / 2) + $graphMargin), $graphMargin + $yLabelBaseline, $yGrid[0] );

    # Close SVG.
    printf( $reportFH "%*s</svg>\n", $indentSpaces, "" );
}


sub getYAxisGrid {
    my ($axisHeight, $maxValue) = @_;
    my @units = ( "Bytes", "KiB", "MiB", "GiB" );
    my $unit;
    my @grid = ();
    my $scaledValue;
    my $increment;
    my $shift;
    my $valToPixMultiplier;

    $scaledValue = $maxValue;
    $shift = 0;
    while ( $scaledValue >= 1024 ) {
        $scaledValue /= 1024;
        $shift++;
    }

    if ( $shift > 3 ) {
        die( "ERROR: Shift overflow..." );
    }

    $unit = $units[$shift];
    if ( $scaledValue <= 10 ) {
        $increment = 1;
    }
    else {
        $increment = 2**int((log($scaledValue/10) / log(2)) + 1.0);
    }

    if ( $scaledValue != 0 ) {
        $valToPixMultiplier = $axisHeight / $scaledValue;
        for ( my $val = 0 ; $val <= $scaledValue ; $val += $increment ) {
            push( @grid, int($val*$valToPixMultiplier + 0.5) );
        }
    }

    return ($unit, $increment, \@grid);
}


# -------------------------------
# -- HTML generation functions --
# -------------------------------

sub outputFileContent {
    my ($reportFH, $filePathName) = @_;
    my $readFH;

    open( $readFH, "<$filePathName" ) or return 0;

    while ( my $line = <$readFH> ) {
        chomp( $line );
        print( $reportFH $line . "\n" );
    }

    close( $readFH );
    return 1;
}


sub generateHTMLPrologue {
    my ($reportFH) = @_;
    my $prologuePathName = File::Spec->catfile( $RealBin, "parseUserAgent_HTMLPrologue.txt" );

    outputFileContent( $reportFH, $prologuePathName ) or
        die( "ERROR: Can't open the HTML prologue file \"$prologuePathName\"!\n" );
}


sub generateHTMLEpilogue {
    my ($reportFH) = @_;
    my $epiloguePathName = File::Spec->catfile( $RealBin, "parseUserAgent_HTMLEpilogue.txt" );

    outputFileContent( $reportFH, $epiloguePathName ) or
        die( "ERROR: Can't open the HTML epilogue file \"$epiloguePathName\"!\n" );
}


sub generateHTMLTopTitle {
    my ($reportFH) = @_;

    print(  $reportFH "    <div class=\"TopTitle\">\n" );
    print(  $reportFH "      User Agent pools usage report.<br />\n" );
    printf( $reportFH "      <div class=\"ToolVersion\">parseUserAgent.pl V%s</div>\n", $TOOL_VERSION );
    print(  $reportFH "    </div>\n" );
}


sub generateHTMLGeneralInfo {
    my ($reportFH, $generalInfo) = @_;

    print(  $reportFH "    <h1>Report summary:</h1>\n" );
    print(  $reportFH "      <div>\n" );

    print(  $reportFH "        <table class=\"InfoHeader\">\n" );
    print(  $reportFH "          <tr>\n" );
    print(  $reportFH "            <td class=\"Head\">Middleware version:</td>\n" );
    printf( $reportFH "            <td class=\"Data\">%s</td>\n", exists($generalInfo->{"MWVersion"}) ? $generalInfo->{"MWVersion"} : "&lt;Unknown&gt;" );
    print(  $reportFH "          </tr>\n" );
    print(  $reportFH "          <tr>\n" );
    print(  $reportFH "            <td class=\"Head\">Compilation mode:</td>\n" );
    printf( $reportFH "            <td class=\"Data\">%s</td>\n", exists($generalInfo->{"MWMode"}) ? $generalInfo->{"MWMode"} : "&lt;Unknown&gt;" );
    print(  $reportFH "          </tr>\n" );
    print(  $reportFH "          <tr>\n" );
    print(  $reportFH "            <td class=\"Head\">Build date:</td>\n" );
    printf( $reportFH "            <td class=\"Data\">%s</td>\n", exists($generalInfo->{"MWBuildDate"}) ? getTimeFromGcc($generalInfo->{"MWBuildDate"}) : "&lt;Unknown&gt;" );
    print(  $reportFH "          </tr>\n" );
    print(  $reportFH "          <tr>\n" );
    print(  $reportFH "            <td class=\"Head\">EPG version:</td>\n" );
    printf( $reportFH "            <td class=\"Data\">%s</td>\n", exists($generalInfo->{"EPGVersion"}) ? $generalInfo->{"EPGVersion"} : "&lt;Unknown&gt;" );
    print(  $reportFH "          </tr>\n" );
    print(  $reportFH "          <tr>\n" );
    print(  $reportFH "            <td class=\"Head\">Report generation date:</td>\n" );
    printf( $reportFH "            <td class=\"Data\">%s</td>\n", getLocalTime() );
    print(  $reportFH "          </tr>\n" );
    print(  $reportFH "        </table>\n" );

    print(  $reportFH "      </div>\n" );
}


sub generateHTMLPoolProcessesSummary {
    my ($reportFH, $poolInfo) = @_;
    my @poolList;
    my @summaryList; # List of references to this list: (Process Name, Pools size sum, Peaks usage sum, Never used)
    my $currentProcess = undef;
    my $currentProcessCSSClass = 1;
    my ($poolsSizeSum, $poolPeaksFillingSum, $poolFreeSpaceSum) = (0, 0, 0);
    my ($totalPoolsSize, $totalPeaksSize, $totalFreeSpace) = (0, 0, 0);

    $SORTING_POOL_INFO = $poolInfo;
    @poolList = sort( sortByProcessAndName keys( %$poolInfo ) );
    undef( $SORTING_POOL_INFO);

    foreach my $poolKey (@poolList) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};

        if ( ! $currentProcess || ($processName ne $currentProcess) ) {
            if ( $currentProcess ) {
                push( @summaryList, [ $currentProcess, $poolsSizeSum, $poolPeaksFillingSum, $poolFreeSpaceSum ] );
            }

            $totalPoolsSize += $poolsSizeSum;
            $totalPeaksSize += $poolPeaksFillingSum;
            $totalFreeSpace += $poolFreeSpaceSum;

            $currentProcess = $processName;
            ($poolsSizeSum, $poolPeaksFillingSum, $poolFreeSpaceSum) = (0, 0, 0);
        }

        $poolsSizeSum        += $poolSize;
        $poolPeaksFillingSum += $poolPeakFilling;
        $poolFreeSpaceSum    += ($poolSize - $poolPeakFilling);
    }
    push( @summaryList, [ $currentProcess, $poolsSizeSum, $poolPeaksFillingSum, $poolFreeSpaceSum ] );
    $totalPoolsSize += $poolsSizeSum;
    $totalPeaksSize += $poolPeaksFillingSum;
    $totalFreeSpace += $poolFreeSpaceSum;

    print( $reportFH "    <h1>Processes usage summary:</h1>\n" );
    print( $reportFH "    <div class=\"SummaryTable\">\n" );

    print( $reportFH "      <table>\n" );

    # Add a table header.
    print( $reportFH "        <tr>\n" );
    print( $reportFH "          <th>Process name</th>\n" );
    print( $reportFH "          <th>Pools size</th>\n" );
    print( $reportFH "          <th>Peak usage</th>\n" );
    print( $reportFH "          <th>Never used</th>\n" );
    print( $reportFH "        </tr>\n" );

    foreach my $summary (@summaryList) {
        printf( $reportFH "        <tr class=\"p%d\">\n", $currentProcessCSSClass );
        printf( $reportFH "          <td>%s</td>\n", $$summary[0] );
        printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n", getHumanSize($$summary[1]), ($totalPoolsSize == 0) ? 100.0 : ($$summary[1] * 100.0) / $totalPoolsSize );
        printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n", getHumanSize($$summary[2]), ($$summary[1] == 0) ? 100.0 : ($$summary[2] * 100.0) / $$summary[1] );
        printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n", getHumanSize($$summary[3]), ($$summary[1] == 0) ? 100.0 : ($$summary[3] * 100.0) / $$summary[1] );
        print(  $reportFH "        </tr>\n" );

        $currentProcessCSSClass = ($currentProcessCSSClass >= 5) ? 1 : ($currentProcessCSSClass+1);
    }

    # Generate the "Total" table line.
    print(  $reportFH "        <tr class=\"Total\">\n" );
    print(  $reportFH "          <td>Total:</td>\n" );
    printf( $reportFH "          <td class=\"Number\">%s</td>\n", getHumanSize($totalPoolsSize) );
    printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n", getHumanSize($totalPeaksSize), ($totalPoolsSize == 0) ? 100.0 : ($totalPeaksSize * 100.0) / $totalPoolsSize );
    printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n", getHumanSize($totalFreeSpace), ($totalPoolsSize == 0) ? 100.0 : ($totalFreeSpace * 100.0) / $totalPoolsSize );
    print(  $reportFH "        </tr>\n" );

    print( $reportFH "      </table>\n" );
    print( $reportFH "    </div>\n" );
}


sub generateHTMLPoolFeaturesSummary {
    my ($reportFH, $poolInfo) = @_;
    # Feature Hash Table, will contain:
    # Key  : Feature name (from the Features Dictionary).
    # Value: A reference to an array containing:
    #   0: Accumulated pools size for this feature,
    #   1: Accumulated current pool usage for this feature,
    #   2: Accumulated peak pool usage for this feature.
    my %featuresHash = ();
    my ($totalPoolsSize, $totalPeaksSize, $totalFreeSpace) = (0, 0, 0);

    foreach my $poolKey (keys %$poolInfo) {
        my $feature;
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};

        if ( exists($FEATURES_DICTIONARY{$poolKey}) ) {
            $feature = $FEATURES_DICTIONARY{$poolKey};
        }
        else {
            $feature = "Unknown";
        }

        if ( exists($featuresHash{$feature}) ) {
            my $featureData = $featuresHash{$feature};

            $featureData->[0] += $poolSize;
            $featureData->[1] += $poolCurrentFilling;
            $featureData->[2] += $poolPeakFilling;
        }
        else {
            my @featureData = ( $poolSize, $poolCurrentFilling, $poolPeakFilling );

            $featuresHash{$feature} = \@featureData;
        }

        $totalPoolsSize += $poolSize;
        $totalPeaksSize += $poolPeakFilling;
        $totalFreeSpace += $poolSize - $poolPeakFilling;
    }

    print( $reportFH "    <h1>Feature usage summary:</h1>\n" );
    print( $reportFH "    <div class=\"SummaryTable\">\n" );

    print( $reportFH "      <table>\n" );

    # Add a table header.
    print( $reportFH "        <tr>\n" );
    print( $reportFH "          <th>Feature</th>\n" );
    print( $reportFH "          <th>Pools size</th>\n" );
    print( $reportFH "          <th>Peak usage</th>\n" );
    print( $reportFH "          <th>Never used</th>\n" );
    print( $reportFH "        </tr>\n" );

    # Create each table row.
    foreach my $feature (sort {$featuresHash{$b}->[0] <=> $featuresHash{$a}->[0]} keys(%featuresHash)) {
        my ($featurePoolSize, $featurePoolCurrentFilling, $featurePoolPeakFilling) = @{$featuresHash{$feature}};
        my $featureFreeSpace = $featurePoolSize - $featurePoolPeakFilling;

        print(  $reportFH "        <tr>\n" );
        printf( $reportFH "          <td>%s</td>\n", $feature );
        printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n",
            getHumanSize($featurePoolSize),
            ($totalPoolsSize == 0) ? 0.0 : ($featurePoolSize * 100.0) / $totalPoolsSize );
        printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n",
            getHumanSize($featurePoolPeakFilling),
            ($featurePoolPeakFilling == 0) ? 0.0 : ($featurePoolPeakFilling * 100.0) / $totalPeaksSize );
        printf( $reportFH "          <td class=\"Number\">%s (%.2f%%)</td>\n",
            getHumanSize($featureFreeSpace),
            ($featureFreeSpace == 0) ? 0.0 : ($featureFreeSpace * 100.0) / $totalFreeSpace );
        print(  $reportFH "        </tr>\n" );
    }

    print( $reportFH "      </table>\n" );
    print( $reportFH "    </div>\n" );
}


sub generateHTMLPoolInfosTable {
    my ($reportFH, $poolInfo) = @_;
    my @poolList;
    my $currentProcess = undef;
    my $currentProcessCSSClass = 0;
    my $trAlt = "";

    $SORTING_POOL_INFO = $poolInfo;
    @poolList = sort( sortByProcessAndName keys( %$poolInfo ) );
    undef( $SORTING_POOL_INFO);

    print( $reportFH "    <h1>Pools details:</h1>\n" );
    print( $reportFH "    <div class=\"PoolTable\">\n" );

    print( $reportFH "      <table>\n" );

    foreach my $poolKey (@poolList) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolInfo->{$poolKey}};

        # If we change the process, change also the CSS class to adapt colors to the new process.
        # Reset also the table row "alt" and add a new table header.
        if ( ! $currentProcess || ($processName ne $currentProcess) ) {
            $currentProcess = $processName;
            $trAlt = "";
            if ( $currentProcessCSSClass >= 5 ) {
                $currentProcessCSSClass = 1;
            }
            else {
                $currentProcessCSSClass++;
            }

            # Add a table header (always the same, it is just to improve readability).
            print( $reportFH "        <tr>\n" );
            print( $reportFH "          <th>Pool name</th>\n" );
            print( $reportFH "          <th>Process name</th>\n" );
            print( $reportFH "          <th>Status</th>\n" );
            print( $reportFH "          <th>Pool size</th>\n" );
            print( $reportFH "          <th>Peak filling</th>\n" );
            print( $reportFH "          <th>Current filling</th>\n" );
            print( $reportFH "          <th>High Watermark</th>\n" );
            print( $reportFH "          <th>Biggest block</th>\n" );
            print( $reportFH "          <th>Fragments</th>\n" );
            print( $reportFH "          <th>Block Header size</th>\n" );
            print( $reportFH "        </tr>\n" );
        }

        printf( $reportFH "        <tr class=\"p%d%s\">\n", $currentProcessCSSClass, $trAlt );
        printf( $reportFH "          <td><a href=\"\#%s\">%s</a></td>\n", "Graph_" . $processName . '_' . $poolName, $poolName );
        printf( $reportFH "          <td>%s</td>\n", $processName );
        printf( $reportFH "          <td class=\"%s%s\">%s</td>\n", (lc($poolStatus) eq "ok" || $poolStatus eq "") ? "StatusOk" : "StatusNok", $trAlt, $poolStatus );
        printf( $reportFH "          <td class=\"Number\">%d</td>\n", $poolSize );
        printf( $reportFH "          <td class=\"Number\">%d</td>\n", $poolPeakFilling );
        printf( $reportFH "          <td class=\"Number\">%d</td>\n", $poolCurrentFilling );
        printf( $reportFH "          <td class=\"Number\">%d</td>\n", $poolHighWatermark );
        printf( $reportFH "          <td class=\"Number\">%d</td>\n", $poolBiggestBlock );
        printf( $reportFH "          <td class=\"Number\">%d</td>\n", $poolFragments );
        printf( $reportFH "          <td class=\"Number\">%d</td>\n", $blockHeaderSize );
        print(  $reportFH "        </tr>\n" );

        # Swap the alt / non-alt class for each row.
        if ( $trAlt eq "" ) {
            $trAlt = "alt";
        }
        else {
            $trAlt = "";
        }
    }

    print( $reportFH "      </table>\n" );
    print( $reportFH "    </div>\n" );
}


sub generateHTMLPoolStackGraphs {
    my ($reportFH, $poolsInfo) = @_;
    my $currentProcess = undef;
    my $currentProcessColor = 0;
    my @poolList;

    $SORTING_POOL_INFO = $poolsInfo->[-1];
    @poolList = sort( sortByProcessAndCriticalMem keys( %{$poolsInfo->[-1]} ) );
    undef( $SORTING_POOL_INFO);

    print( $reportFH "    <h1>Graphical pools usage overview:</h1>\n" );

    foreach my $poolKey (@poolList) {
        my ($poolName, $processName, $poolStatus, $poolSize, $poolPeakFilling, $poolCurrentFilling,
            $poolHighWatermark, $poolBiggestBlock, $poolFragments, $blockHeaderSize) = @{$poolsInfo->[-1]->{$poolKey}};

        if ( ! $currentProcess || ($processName ne $currentProcess) ) {
            # Set the process current color.
            if ( $currentProcess ) {
                $currentProcessColor = ($currentProcessColor >= 4) ? 0 : $currentProcessColor+1;
                print(  $reportFH "    <div style=\"clear:both;\"></div>\n" );
            }

            $currentProcess = $processName;
            printf( $reportFH "    <h2>Process %s:</h2>\n", $processName );
        }

        printf( $reportFH "    <div class=\"PoolGraph\" id=\"%s\" style=\"background-color:\#%06x\">\n",
            "Graph_" . $processName . '_' . $poolName,
            $PROCESSES_COLORS[$currentProcessColor] );
        print(  $reportFH "      <div class=\"ImgContainer\">\n" );
        if ( $USE_SVG ) {
            generateSVGStackGraph( $reportFH, 8, 280, $poolName, $processName, $poolsInfo );
        }
        else {
            printf( $reportFH "        <img src=\"%s\" alt=\"%s\" />\n",
                File::Spec->catfile( "img", "PoolUsage_" . $processName . '_' . $poolName . ".png" ),
                "Usage of pool " . $poolName . " of process " . $processName . '.' );
        }
        print(  $reportFH "      </div>\n" );
        printf( $reportFH "      <div class=\"Desc\">Pool %s of process %s (%s).<br /><div class=\"Legend\" style=\"background-color:red\"></div>Current filling: %s (%.2f%%)<br /><div class=\"Legend\" style=\"background-color:orange\"></div>Peak filling: %s (%.2f%%)<br /><div class=\"Legend\" style=\"background-color:green\"></div>Never used: %s (%.2f%%)</div>\n",
            $poolName, $processName, getHumanSize($poolSize),
            getHumanSize($poolCurrentFilling), ($poolSize == 0) ? 100.0 : ($poolCurrentFilling * 100.0) / $poolSize,
            getHumanSize($poolPeakFilling), ($poolSize == 0) ? 100.0 : ($poolPeakFilling * 100.0) / $poolSize,
            getHumanSize($poolSize-$poolPeakFilling), ($poolSize == 0) ? 100.0 : (($poolSize-$poolPeakFilling) * 100.0) / $poolSize );
        print(  $reportFH "    </div>\n" );

        if ( ! $USE_SVG ) {
            generateBitmapStackGraph( $poolName, $processName, $poolsInfo );
        }
    }
    print(  $reportFH "    <div style=\"clear:both;\"></div>\n" );
}
