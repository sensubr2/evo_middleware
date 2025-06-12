#!/usr/bin/perl -w

use strict;

use File::Basename;

my $TOOL_VERSION = "1.0.0";


# Features activation flags
# (set with script arguments, see checkArgs())
my @MAP_FILES = ();


# Internal variables.
my %HLSECTIONS_MAPPING = (
        ".text"          => "Code",
        ".bss"           => "UninitData",
        ".data"          => "InitData",
        ".rodata"        => "InitData",
        ".debug_abbrev"  => "Debug",
        ".debug_aranges" => "Debug",
        ".debug_frame"   => "Debug",
        ".debug_info"    => "Debug",
        ".debug_line"    => "Debug",
        ".debug_loc"     => "Debug",
        ".debug_ranges"  => "Debug",
        ".debug_str"     => "Debug"
    );

my @HLSECTIONS_PRINT = (
        "Code",
        "InitData",
        "UninitData",
        "Debug",
        "Other"
    );


# --- Main entry ------------------------------------------------------------------------

&checkArgs();

{
    my $sections;

    foreach my $mapfile (@MAP_FILES) {
        $sections = &parseMapFile( $mapfile );
        &printMapSections( $mapfile, $sections );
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
                &printUsage();
                exit;
            }
            else {
                die( "ERROR: Unknown argument \"$arg\" !\n" );
            }
        }
        else {
            if ( -f $arg ) {
                push( @MAP_FILES, $arg );
            }
            else {
                die( "ERROR: File \"$arg\" does not exists !\n" );
            }
        }

        shift( @ARGV );
    }
}


sub printUsage {
    print( "\n  staticStats.pl [-help] <map files>\n\n" );
    print( "    -help             Display the script usage, do nothing else.\n" );
    print( "    <map files>       A list of map files separated by spaces.\n\n" );
}


# ------------------------------
# --   Miscelanous services   --
# ------------------------------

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


# ----------------------------------
# --   Mapfile parsing services   --
# ----------------------------------

sub parseMapFile {
    my ($mapfilename) = @_;
    my %sections = ();

    # Open map file for reading.
    open( MYMAPFILE, "<${mapfilename}" ) or
        die( "ERROR: Can't open ${mapfilename} file !\n" );

    # Parse the map file.
    while ( my $line = <MYMAPFILE> ) {
        chomp( $line );

        if ( $line =~ /^(\.\S+)\s+0x\S+\s+(0x\S+)$/ ) {
            if ( exists $sections{$1} ) {
                $sections{$1} += hex($2);
            }
            else {
                $sections{$1} = hex($2);
            }
        }
    }

    # Close the map file.
    close( MYMAPFILE );

    # Return the sections stats.
    return \%sections;
}


# -----------------------------------
# --   Statistic output services   --
# -----------------------------------

sub printMapSections {
    my ($mapfilename, $sections) = @_;
    my %highLevelMap = ();
    my $totalSize = 0;

    printf( "Statistics for \"%s\":\n", basename($mapfilename) );

    foreach my $section (sort keys %$sections) {
        my $hlsection;

        $hlsection = $HLSECTIONS_MAPPING{$section};
        if ( ! defined($hlsection) ) {
            $hlsection = "Other";
        }

#        printf( "  %-16s: %s\n", $section, &getHumanSize($sections->{$section}) );

        if ( exists( $highLevelMap{$hlsection} ) ) {
            $highLevelMap{$hlsection} += $sections->{$section};
        }
        else {
            $highLevelMap{$hlsection} = $sections->{$section};
        }
    }

    foreach my $hlsection (@HLSECTIONS_PRINT) {
        my $size = $highLevelMap{$hlsection};

        if ( defined($size) ) {
            $totalSize += $size;
            printf( "  %-11s: %s\n", $hlsection, &getHumanSize($size) );
        }
        else {
            printf( "  %-11s: %s\n", $hlsection, "<none>" );
        }
    }
    printf( "  %-11s: %s\n", "Total", &getHumanSize($totalSize) );

    print( "\n" );
}
