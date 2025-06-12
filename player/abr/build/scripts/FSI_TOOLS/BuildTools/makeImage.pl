#!/usr/bin/perl -w

use strict;

use FindBin qw($Bin);
use File::Spec;
use File::Copy;
use File::Path;
use Cwd;
use Cwd 'realpath';

my $TOOL_VERSION = "1.2.1";

# Environment variables and tools (can be edited)
my $DEFAULT_CT_VOB_ROOT = "/vobs";

# Global variable retrieved from the Configuration file (do not edit).
# These are considered invariants during the whole life of the scripts.
my $CMD_CLEARTOOL       = undef;
my $DEFAULT_IMAGE_DEF   = undef;
my %IMAGES_DEFS = ();

# Global variables.
my $PROJECT_CONFIG          = undef;
my $GIVEN_PLATFORM          = undef;
my $CT_VOB_ROOT             = undef;
my $FAST_MODE               = 0;
my $KERNEL_MODE             = "release";
my $BOOT_MODE               = "auto";
my $PATH_FILESYSTEM         = undef;
my $PATH_OUTPUT             = undef;
my $FORCE_VOB_ROOT_PATH     = undef;
my $OLD_MODE                = 0;
my $IMAGE_TYPE              = undef;


# --- Main entry ------------------------------------------------------------------------

unless ( CheckArgs() ) {
    print( STDERR "Use \"makeImage.pl -help\" to get the script usage.\n" );
    exit( 1 );
}

ReadConfig();

unless ( CheckEnvironment() ) {
    print( STDERR "Use \"makeImage.pl -help\" to get the script usage.\n" );
    exit( 1 );
}

{
    my $result = 1;
    my $oldWD = cwd();
    my $imageDef;
    my $workPath;
    my @resultFiles;
    my $uuid;
    my %vars;
    my @cmdResult;

    # Get the platform definition to use.
    if ( $GIVEN_PLATFORM ) {
        $imageDef = $IMAGES_DEFS{$GIVEN_PLATFORM};
    }
    else {
        $imageDef = $DEFAULT_IMAGE_DEF;
    }

    # Generate a UUID (for the build directory).
    @cmdResult = qx{"uuidgen"};
    if ( ($? >> 8) != 0 ) {
        die( "ERROR: Can't generate a uuid using \"uuidgen\" !\n" );
    }
    $uuid = $cmdResult[0];
    chomp( $uuid );

    # Initialize the variables hash that contain values of substituable variables
    # of string templates (from the config file for exemple).
    $vars{"PLATFORM"} = $imageDef->{"PLATFORM"};
    $vars{"UUID"}     = $uuid;
    $vars{"USER"}     = $ENV{"USER"};

    # Build the work path (substitute variables values to the work path
    # template retrieved from the config file).
    $workPath = $imageDef->{"WORK_PATH"};
    $workPath =~ s/\{UUID\}/${uuid}/g;
    $workPath =~ s/\{USER\}/$ENV{"USER"}/g;

    # Get the output files names.
    @resultFiles = split( /\s+/, $imageDef->{"RESULT_FILES"} );

    # Startup cleanup: delete the work path.
    {
        my @cleanupList = ( $workPath );
        unless ( Cleanup( \@cleanupList ) ) {
            die( "ERROR: Error during startup cleanup !\n" );
        }
    }

    # Ensure the environnement variable "VOBROOT" and "TMPROOT" are set to the good value.
    print( "Set VOBROOT to \"${CT_VOB_ROOT}\".\n" );
    $ENV{"VOBROOT"} = $CT_VOB_ROOT;
    print( "Set TMPROOT to \"${workPath}\".\n" );
    $ENV{"TMPROOT"} = $workPath;

    # Set the BASELINE_NAME environment variable to the uuid
    # to ensure a unique build directory (old mode only).
    if ( $OLD_MODE ) {
        $ENV{"BASELINE_NAME"} = $uuid;
    }

    # Go to the platform build directory (where we can make the image).
    chdir( File::Spec->catfile( $CT_VOB_ROOT, $imageDef->{"BUILD_PLATFORM_PATH"} ) );

    # Prepare the working directory.
    unless ( $OLD_MODE ) {
        print( "Prepare the build working directory...\n" );
        system( "./NDS_prepare_build_env.sh" );
    }

    # Go to the working directory build place.
    unless ( $OLD_MODE ) {
        my $newWD = File::Spec->catdir( $workPath, "src", "build_platform" );
        unless ( chdir( $newWD ) ) {
            die( "ERROR: Working directory \"${newWD}\" does not exists !\n" );
        }
    }

    # Generate a NDS.rc file suitable for us.
    print( "Generate the RC file...\n" );
    GenerateRCFile( $imageDef );

    # Cleanup the output files to avoid retrieving an old result.
    print( "Cleanup output...\n" );
    foreach my $resultFile (@resultFiles) {
        my $filePath;

        if ( $OLD_MODE ) {
            $filePath = File::Spec->catfile( $workPath, "tftpboot", $resultFile );
        }
        else {
            $filePath = File::Spec->catfile( $workPath, "output", $resultFile );
        }

        if ( -f $filePath || -l $filePath ) {
            print( "  Erasing ${filePath}...\n" );
            unlink( $filePath );
        }
    }

    # Launch the image generation.
    if ( $OLD_MODE ) {
        if ( $FAST_MODE && ($KERNEL_MODE ne "production") ) {
            print( "Generate the image for platform " . $imageDef->{"PLATFORM"} . " (fast mode)...\n" );
            system( "./images_with_precompiled.bash" );
        }
        else {
            print( "Generate the image for platform " . $imageDef->{"PLATFORM"} . " (slow mode)...\n" );
            if ( $KERNEL_MODE eq "production" ) {
                system( "./user_stb_config.sh all_production" );
            }
            elsif ( $KERNEL_MODE eq "debug" ) {
                system( "./user_stb_config.sh all_debug" );
            }
            else {
                system( "./user_stb_config.sh all_nondebug" );
            }
        }
    }
    else {
        print( "Generate the image for platform " . $imageDef->{"PLATFORM"} . " (new mode)...\n" );
        system( "./NDS_build_image.sh" );
    }

    # Copy the resulting files to the output directory.
    print( "Copy the result  files to the output directory...\n" );
    foreach my $resultFile (@resultFiles) {
        my $srcFilePath;
        my $dstFilePath = File::Spec->catfile( $PATH_OUTPUT, $resultFile );

        if ( $OLD_MODE ) {
            $srcFilePath = File::Spec->catfile( $workPath, "tftpboot", $resultFile );
        }
        else {
            $srcFilePath = File::Spec->catfile( $workPath, "output", $resultFile );
        }

        if ( -f $srcFilePath ) {
            print( "  Copying \"$resultFile\"...\n" );
            copy( $srcFilePath, $dstFilePath );
        }
        else {
            printf( STDERR "ERROR: Can't find the result file \"%s\" !\n", $resultFile );
            $result = 0;
        }
    }

    # Restore the old Working Directory.
    chdir( $oldWD );

    # Post cleanup: delete the work path.
    {
        my @cleanupList = ( $workPath );
        unless ( Cleanup( \@cleanupList ) ) {
            die( "ERROR: Error during post cleanup !\n" );
        }
    }

    printf( "%s\n", $result ? "Finished !" : "Finished with error(s) !" );
    exit( $result ? 0 : 1 );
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
                    print( STDERR "ERROR: Missing project name after -project argument !\n" );
                    return 0;
                }
            }
            elsif ( $arg eq "-platform" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $GIVEN_PLATFORM = $ARGV[0];
                }
                else {
                    print( STDERR "ERROR: Missing platform name after -platform argument !\n" );
                    return 0;
                }
            }
            elsif ( $arg eq "-help" ) {
                PrintUsage();
                exit;
            }
            elsif ( $arg eq "-vobroot" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $FORCE_VOB_ROOT_PATH = realpath( $ARGV[0] );
                }
                else {
                    print( STDERR "ERROR: Missing VOB path after -vobroot argument !\n" );
                    return 0;
                }
            }
            elsif ( $arg eq "-oldmode" ) {
                $OLD_MODE = 1;
            }
            elsif ( $arg eq "-fast" ) {
                $FAST_MODE = 1;
            }
            elsif ( $arg eq "-debug" ) {
                $KERNEL_MODE = "debug";
            }
            elsif ( $arg eq "-release" ) {
                $KERNEL_MODE = "release";
            }
            elsif ( $arg eq "-production" ) {
                $KERNEL_MODE = "production";
            }
            elsif ( $arg eq "-imagetype" ) {
                shift @ARGV;
                if ( @ARGV > 0 ) {
                    $IMAGE_TYPE = $ARGV[0];
                }
                else {
                    print( STDERR "ERROR: Missing image type after -imagetype argument !\n" );
                    return 0;
                }
            }
            elsif ( $arg eq "-auto" ) {
                $BOOT_MODE = "auto";
            }
            elsif ( $arg eq "-manual" ) {
                $BOOT_MODE = "manual";
            }
            else {
                printf( STDERR "ERROR: Unknown argument \"%s\" !\n", $arg );
                return 0;
            }
        }
        else {
            if ( @ARGV == 2 ) {
                $PATH_FILESYSTEM = realpath( $arg );
            }
            elsif ( @ARGV == 1 ) {
                $PATH_OUTPUT = realpath( $arg );
            }
            else {
                print( STDERR "ERROR: Arguments malformed !\n" );
                return 0;
            }
        }

        shift @ARGV;
    }

    # Check mandatory arguments.
    unless ( $PROJECT_CONFIG ) {
        print( STDERR "ERROR: No project provided !\n" );
        return 0;
    }

    # All is ok.
    return 1;
}


sub PrintUsage {
    printf( "\n  makeImage.pl V%s\n\n", $TOOL_VERSION );
    print(  "  Usage:\n" );
    print(  "    makeImage.pl -project <project> [-platform <platform>] [-help] [-vobroot <vob root path>]\n" );
    print(  "                 [-oldmode] [-fast] [-debug|-release|-production] [-imagetype <image type>]\n" );
    print(  "                 [-auto|-manual] <FileSystem path> <Output dir>\n\n" );
    print(  "      -project <project>           The project name to find configuration.\n" );
    print(  "      -platform <platform>         An optional platform reference. If omitted, take the\n" );
    print(  "                                   first one defined in the Config.txt config file (section\n" );
    print(  "                                   [FLASHABLE IMAGE DEFINITION])\n" );
    print(  "      -help                        Display the script usage, do nothing else.\n" );
    print(  "      -vobroot <vob root path>     On some configurations it is impossible to automatically\n" );
    print(  "                                   determine the Clearcase VOB root. In this case, use this\n" );
    print(  "                                   option to force a VOB root. You can put here an absolute path\n" );
    print(  "                                   or a path relative to where you call the script. This option\n" );
    print(  "                                   overwrite all automatic attempts to determine the VOB root.\n" );
    print(  "      -oldmode                     Temporary option for Pace platforms (waiting for conversion).\n" );
    print(  "      -fast                        Use precompiled platform, which is really faster.\n" );
    print(  "                                   Ignored if \"-production\" is used.\n" );
    print(  "                                   Note this option does not work everywhere.\n" );
    print(  "      -debug|-release|-production  Choose between debug, release or production\n" );
    print(  "                                   kernel/drivers. Default to release.\n" );
    print(  "      -imagetype <image type>      Change the image type produced. The option value is given as is\n" );
    print(  "                                   to NDS_IMAGE_TYPE in NDS.rc, so the value depend on the platform.\n" );
    print(  "                                   For example for UPC, it can be \"squashfs\" or \"initramfs\".\n" );
    print(  "      -auto|-manual                Choose between auto or manual boot. Default to auto.\n" );
    print(  "      <FileSystem path>            Path to the middleware File System to embed in the image.\n" );
    print(  "                                   This is the root of the embedded FS, where \"start.sh\" is.\n" );
    print(  "      <Output dir>                 The path where to store the resulting image.\n\n" );
}


sub CheckEnvironment {
    my $workingDir = cwd();

    # Is the HOME environment variable exists ?
    unless ( exists $ENV{"HOME"} ) {
        print( STDERR "ERROR: The \"HOME\" environment variable is not set !\n" );
        return 0;
    }

    # Is the USER environment variable exists ?
    unless ( exists $ENV{"USER"} ) {
        print( STDERR "ERROR: The \"USER\" environment variable is not set !\n" );
        return 0;
    }

    # If CMD_CLEARTOOL defined, is it available ?
    # If not: just undef the cleartool variable.
    # The script will do without it.
    if ( defined($CMD_CLEARTOOL) && ! -f $CMD_CLEARTOOL ) {
        $CMD_CLEARTOOL = undef;
    }

    # Set the CT_VOB_ROOT variable.
    unless ( $CT_VOB_ROOT = GetVOBRoot() ) {
        print( STDERR "ERROR: Can't determine the VOB root !\n" );
        return 0;
    }

    # Is the VOB root exists ?
    unless ( $CT_VOB_ROOT && -d $CT_VOB_ROOT ) {
        printf( STDERR "ERROR: The VOB root \"%s\" does not exists !\n", $CT_VOB_ROOT );
        return 0;
    }

    # Is at least a platform defined ?
    unless ( $DEFAULT_IMAGE_DEF ) {
        print( "ERROR: No platform defined in the config file !\n" );
        return 0;
    }

    # Is the given platform known ?
    if ( $GIVEN_PLATFORM ) {
        unless ( exists $IMAGES_DEFS{$GIVEN_PLATFORM} ) {
            printf( "ERROR: The given platform \"%s\" is not defined in the config file !\n", $GIVEN_PLATFORM );
            return 0;
        }
    }

    # Is the given Output directory exists ?
    unless ( $PATH_FILESYSTEM && -d $PATH_FILESYSTEM ) {
        if ( $PATH_FILESYSTEM ) {
            printf( STDERR "ERROR: Given File System \"%s\" does not exists !\n", $PATH_FILESYSTEM );
        }
        else {
            print( STDERR "ERROR: No File System given !\n" );
        }
        return 0;
    }

    # Is the given File System exists ?
    unless ( $PATH_OUTPUT && -d $PATH_OUTPUT ) {
        printf( STDERR "ERROR: Given output directory \"%s\" does not exists !\n", $PATH_OUTPUT );
        return 0;
    }

    # All is ok.
    return 1;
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

        # Note: cleartool is not mandatory for this script,
        #       however will be better with it.
        $CMD_CLEARTOOL = $sectionContent->{"CLEARTOOL"};
    }
    elsif ( $sectionName eq "FLASHABLE IMAGE DEFINITION" ) {
        my %imageDefinition = %$sectionContent;

        # Check existence of mandatory keys.
        unless ( exists $imageDefinition{"PLATFORM"}            &&
                 exists $imageDefinition{"BUILD_PLATFORM_PATH"} &&
                 exists $imageDefinition{"WORK_PATH"}           &&
                 exists $imageDefinition{"RESULT_FILES"} ) {
            die( "ERROR: At least a mandatory field does not exists in the FLASHABLE IMAGE DEFINITION section for platform \"" . $imageDefinition{"PLATFORM"} . "\" !\n" );
        }

        # Add the image definition to the global list,
        # and eventually as the default if it is the first found.
        unless ( exists $IMAGES_DEFS{$imageDefinition{"PLATFORM"}} ) {
            $IMAGES_DEFS{$imageDefinition{"PLATFORM"}} = \%imageDefinition;
        }
        else {
            die( "ERROR: Platform " . $imageDefinition{"PLATFORM"} . " defined at least twice in config file !\n" );
        }
        unless ( $DEFAULT_IMAGE_DEF ) {
            $DEFAULT_IMAGE_DEF = \%imageDefinition;
        }
    }
}


sub GetVOBRoot {
    my $vobType;
    my $vobRoot;

    # If the user forced a VOB Root path, use it.
    # Otherwise, determine it automatically.
    if ( $FORCE_VOB_ROOT_PATH ) {
        $vobRoot = $FORCE_VOB_ROOT_PATH;
    }
    else {
        # First: get the VOB type (snapshot or dynamic).    
        unless ( $vobType = GetVOBType() ) {
            return undef;
        }

        # Then get the VOB root depending on the VOB type.
        if ( $vobType eq "snapshot" ) {
            $vobRoot = GetSnapshotVOBRoot();
        }
        else {
            $vobRoot = $DEFAULT_CT_VOB_ROOT;
        }
    }

    # Return the result.
    return $vobRoot;
}


sub GetSnapshotVOBRoot {
    my $workingDir;
    my ($vobRoot, $tmpVobRoot);
    my ($cmd, @cmdResult);
    my $viewWD;
    my (@dirs, @vobDirs);

    # Get the canonized working directory.
    $workingDir = realpath( cwd() );

    # If cleartool is available, get the view working directory from it.
    # Otherwise, the viewWD variable will be undefined.
    if ( defined($CMD_CLEARTOOL) ) {
        # Get the Clearcase working view information.
        $cmd = "$CMD_CLEARTOOL pwv";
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
    }

    # Build the view root path from the working directory.
    # If cleartool is available:
    #   Parse the working directory path to found a .view.dat file.
    #   If found, store it on a temporary place and verify if it is
    #   in the view working directory as returned by Clearcase. If yes,
    #   consider we found the real root. Otherwise, continue until a
    #   couple .view.dat / matching working dir is found.
    #   At the end, if we found a .view.dat file but no match with the
    #   view working directory, we keep the last path containing a
    #   .view.dat file. This is not ideal, but correspond to some exotic
    #   configurations already found...
    # If cleartool is not available:
    #   Use an empiric method: simply parse the working directory, and
    #   retains the last "vobs" directory encountered. We consider the
    #   last occurence instead of the first one, because there is less
    #   likelyhood that there is a "vobs" directory in the Fusion hierarchy
    #   than in a user hierarchy (before Fusion root).
    @dirs = File::Spec->splitdir( $workingDir );
    @vobDirs = ();
    foreach my $dir (@dirs) {
        push( @vobDirs, $dir );

        if ( defined($viewWD) ) {
            my $viewDatFile = File::Spec->catfile( @vobDirs, ".view.dat" );

            if ( -f $viewDatFile ) {
                $tmpVobRoot = File::Spec->catdir( @vobDirs, "vobs" );
                if ( $dir eq $viewWD ) {
                    $vobRoot = $tmpVobRoot;
                    last;
                }
            }
        }
        else {
            if ( $dir eq "vobs" ) {
                $tmpVobRoot = File::Spec->catdir( @vobDirs );
            }
        }
    }

    unless ( $vobRoot ) {
        $vobRoot = $tmpVobRoot;
        if ( $vobRoot ) {
            if ( defined($viewWD) ) {
                print( STDERR "WARNING: Exotic snapshot view, view root determined on a non reliable basis.\n" );
            }
            else {
                print( STDERR "WARNING: cleartool not available, view root determined with an empiric method which can lead to a bad result.\n" );
            }
        }
    }

    # Return the result.
    return $vobRoot;
}


sub GetVOBType {
    my $vobType;

    if ( defined($CMD_CLEARTOOL) ) {
        my @vobProperties = `$CMD_CLEARTOOL lsview -cview -prop -full 2>&1`;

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
    }
    else {
        # If cleartool is not available, assume a snapshot view.
        # This will induce a call to GetSnapshotVOBRoot() that
        # will determine the VOB root with an empiric method.
        $vobType = "snapshot";
    }

    # Return the result.
    return $vobType;
}


sub Cleanup {
    my ($paths) = @_;
    my $result = 1;

    # Cleanup: delete all the files or directory in the given array reference.
    foreach my $path (@$paths) {
        if ( -d $path ) {
            print( "Delete directory \"$path\"...\n" );
            if ( 0 == rmtree( $path ) ) {
                printf( STDERR "ERROR: Can't remove \"%s\" directory !\n", $path );
                $result = 0;
            }
        }
        elsif ( -f $path || -l $path ) {
            print( "Delete file or symlink \"$path\"...\n" );
            if ( 0 == unlink( $path ) ) {
                print( STDERR "ERROR: Can't remove \"%s\" file or symlink !\n", $path );
                $result = 0;
            }
        }
    }

    # Return true on success, false on error.
    return $result;
}


sub GenerateRCFile {
    my ($imageDef) = @_;

    # If the file NDS.rc exists, delete it.
    if ( -f "NDS.rc" ) {
        unlink( "NDS.rc" );
    }

    # Open NDS.rc.template for reading.
    open( MYSRCFILE, "<NDS.rc.template" ) or
        die( "ERROR: Can't open NDS.rc.template file !\n" );

    # Open NDS.rc for writing.
    open( MYDSTFILE, ">NDS.rc" ) or
        die "ERROR: Can't create NDS.rc file !\n";

    # Transform the input file to the destination file by setting some variables to a new value.
    while ( my $line = <MYSRCFILE> ) {
        chomp( $line );
        if ( $line =~ /export\s*NDS_APPLICATION\s*=/ ) {
            printf( MYDSTFILE "export NDS_APPLICATION=\"%s\"\n", ${PATH_FILESYSTEM} );
        }
        elsif ( $line =~ /export\s*NDS_BOOT_TYPE\s*=/ ) {
            print( MYDSTFILE "export NDS_BOOT_TYPE=${BOOT_MODE}\n" );
        }
        elsif ( $line =~ /export\s*NDS_BOOT_CMD\s*=/ ) {
            print( MYDSTFILE "export NDS_BOOT_CMD=\"/NDS/start.sh\"\n" );
        }
        elsif ( $line =~ /export\s*NDS_USE_PRECOMPILED\s*=/ ) {
            my $val = $FAST_MODE ? "yes" : "no";
            print( MYDSTFILE "export NDS_USE_PRECOMPILED=${val}\n" );
        }
        elsif ( $line =~ /export\s*NDS_PRECOMPILED_TYPE\s*=/ ) {
            print( MYDSTFILE "export NDS_PRECOMPILED_TYPE=${KERNEL_MODE}\n" );
        }
        elsif ( $line =~ /export\s*NDS_IMAGE_TYPE\s*=/ ) {
            if ( $IMAGE_TYPE ) {
                printf( MYDSTFILE "export NDS_IMAGE_TYPE=%s\n", $IMAGE_TYPE );
            }
            else {
                print( MYDSTFILE "$line\n" );
            }
        }
        else {
            print( MYDSTFILE "$line\n" );
        }
    }

    # Close both files.
    close( MYDSTFILE );
    close( MYSRCFILE );
}
