#!/usr/bin/perl -w
# Required to deal with build locations in CC when linked to BUILD_TOOLS via symlink (note different spelling of KLOCWORK)
BEGIN
{
   use Cwd qw(abs_path);
   use File::Basename qw(dirname);
   # Sets up, @INC to point to ./nds/...
   use lib abs_path(dirname($0));
   use lib abs_path(dirname($0)."/nds");
   
   use nds::startup;

   ValidatePerl();
}

use strict;
use nds::utils;
use nds::server;
use nds::constants;
use nds::klocwork;
use Data::Dumper;
use Cwd qw(getcwd);
use File::Basename qw(fileparse);
use File::Temp  qw(tempdir);
use IO::Handle;
use File::Path qw(rmtree);

require 'conf/scripts.d/options.pl';

our %OPTIONS;

my $ROOTPATH = 'conf/deploy.d';
my %OUTPUTFILES = ('checker' => 'problems_default.pconf.xml',
                   'compiler' => 'compiler.opt',
                   'linker' => 'linker.opt',
                   'override' => 'override.h',
                   'kb' => 'knowledgebase.kb',
                   'legacy' => 'legacy.lst',
                   'uconf' => 'usagerules.uconf');

# Get the configuration for the KWCHECKER files and assign to a global variables
our %CONFIG = GetConfig(\%OPTIONS);

# TODO: This is my local path - needs to be configured properly maybe - useful for MY debugging :-)
$CONFIG{kwexepath} = ($CONFIG{kwexepath}||'C:\ProgramFiles\Klocwork\Klocwork 9.2 Server');

#if the kwdatapath isnt set, try and derive it from kwexepath
if (!defined $CONFIG{kwdatapath}) {
	my @dirs = File::Spec->splitdir( $CONFIG{kwexepath} );
	#remove the last directory and replace with data
	if (pop @dirs eq "") { # needed if trailing /
		pop @dirs;
	}
	push @dirs, "data";
	$CONFIG{kwdatapath} = File::Spec->catdir( @dirs );
}

# Do they want help?
if (defined $CONFIG{usage})
{
   Usage();
   exit(RTN_INCORRECTUSAGE);
}

my $kwdataarg = '--kwdatapath='.$CONFIG{kwdatapath};

print "kwdatapath is $CONFIG{kwdatapath}\n";

print "Dumping server URL  to file server.cfg\n";
open FILE, '>', $CONFIG{buildroot}.'/server.cfg' or exit(RTN_ERROR);
print FILE $CONFIG{kwurl};
close FILE;

# Create temporary workspace folder
# TODO: clean up and rationalise better!
$CONFIG{buildroot} = ($CONFIG{buildroot} || tempdir(DIR => './tmp', CLEANUP => 0));
# Create some useful folders
mkdir $CONFIG{buildroot}.'/config';
# Clean out the tables directory if it exists
rmtree($CONFIG{buildroot}.'/tables', {keep_root => 1, error => \my $err});
mkdir $CONFIG{buildroot}.'/tables';
mkdir $CONFIG{buildroot}.'/builds';
mkdir $CONFIG{buildroot}.'/reports';

# redirect STDOUT and STDERR
open OUTPUT, '>', $CONFIG{buildroot}.'/builds/'.$CONFIG{kwproject}.'.stdout' or exit(RTN_FILEERRORSTDOUT);
open ERROR,  '>', $CONFIG{buildroot}.'/builds/'.$CONFIG{kwproject}.'.stderr' or exit(RTN_FILEERRORSTDERR);
STDOUT->fdopen( \*OUTPUT, 'w' ) or exit(RTN_FILEERRORSTDOUT);
STDERR->fdopen( \*ERROR,  'w' ) or exit(RTN_FILEERRORSTDERR);

# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "USER    :".`whoami`."\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};;

# Build the config files... checker compiler linker override etc
foreach my $key (keys(%OUTPUTFILES))
{
   my $opf = $CONFIG{buildroot}.'/config/'.$OUTPUTFILES{$key};
   system ($^X, $scriptpath.'/kwconfigbuilder.pl', '--kwconfig='.$key, '--output='.$opf, $kwdataarg );
   # I replace the file name with a full path to simplify things going forward
   $OUTPUTFILES{$key} = $opf;
}

print "All output files are stored here:\n".Dumper(\%OUTPUTFILES)."\n" if $CONFIG{verbose};

#change the srcroot to an absolute path
$CONFIG{'srcroot'} = abs_path($CONFIG{'srcroot'} || $CONFIG{'root'});


print "Final computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};;

# Now have full configs in %CONFIG and files in $OUTPUTFILES
# Lets do some Klocwork server side processing

# Processing steps:
# -----------------
#
# Notes:
# (a) Klocwork exe path
# (b) Not running incremental analysis as need to retain tables folders - not possible (yet) time is not critical yet!
#
# (1) Prepare the build specs
#  (1.1) Get the build specs X
#  (1.2) Remove legacy source code lines X
#  (1.3) Fix the SRC paths to point to the correct code X
#
# (3) Validation
#  (3.1) Source exists X
#  (3.2) Build name OK or create
#  (3.3) Servers exist
#  (3.4) Project exists on each of the requested servers
#
# (2) Configure the KW analysis environment.  Most of these files will havbe already been created and ready for pushing
#     into a command path, but for such things as checkers and overrides, this may require additional command exes
#  (2.1) Checkers > kwadmin <PRJ> import-config
#  (2.2) Compiler options > kwbuildproject CLI
#  (2.3) Linker options > kwbuildproject CLI
#  (2.4) Overrides > kwadmin <PRJ> import-config
#  (2.5) Create the temporary storage location (tables folder etc) X
#
#
# (4) Execution
#  (4.1) kwbuildproject
#  (4.2) kwadmin load (to all servers in list)
#  (4.3) kwinspectreport to generate all report files (output to where?)
#  (4.4) Clean up temp folders
#
# (5)
#  (5.1) Return appropriate information to callee
#
# (6) Exit!
#

# Create temporary workspace as well...
my $buildspec = GenerateBuildSpec($CONFIG{kwbuildspec},
                                  $CONFIG{buildroot}.'/builds',
                                  $OUTPUTFILES{legacy},
                                  $CONFIG{srcroot});
unless (defined $buildspec)
{
   print "Invalid files and paths defined, exiting!\n" if $CONFIG{verbose};
   exit(RTN_INVALIDPATHS);
}

# Check there is at least one compile line in the buildspec file before proceeding
open (BUILDSPEC, $buildspec);
if ((grep(/^compile;/, <BUILDSPEC>) > 0) && close (BUILDSPEC))
{
   my @validurl;

   foreach (split /,/, $CONFIG{kwurl})
   {
      my $url = $_;

      # Check server exists
      if (KW_ServerExists($url))
      {
         print "Server exists @ URL: ".$url."\n";
         # Set this server into the valid URL list
         push(@validurl, $url);

         # Check that the project exists on the server or create it
         if(KW_OpenProject($url, $CONFIG{kwproject}))
         {
            # Load the configurations
            KW_LoadConfig($url, $CONFIG{kwproject}, $OUTPUTFILES{override});
            KW_LoadConfig($url, $CONFIG{kwproject}, $OUTPUTFILES{checker});
            KW_LoadConfig($url, $CONFIG{kwproject}, $OUTPUTFILES{uconf});

            #  Verify the build name
            $CONFIG{kwbuild} = KW_CheckBuildName($url, $CONFIG{kwproject}, $CONFIG{kwbuild});

            unless(defined $CONFIG{kwbuild})
            {
               exit(RTN_KWBUILDEXISTS);
            }

            print "Actual buildname ($CONFIG{kwbuild}) OK\n" if $CONFIG{verbose};
         }
         else
         {
            print "Unable to open the requested project ($CONFIG{kwproject}) on KW server ($url)\n" if $CONFIG{verbose};
            exit(RTN_KWPROJECTCREATEFAILED);
         }
      }
      else
      {
         print "NO server @ URL (or need to run kwauth for it): ".$url."\n" if $CONFIG{verbose};
         exit(RTN_NOSERVERAVAILABLE)
      }

      print "Starting Klocwork analysis project: $CONFIG{kwproject} and build name: $CONFIG{kwbuild}\n" if $CONFIG{verbose};
      # Holds a KW URL that succeeded top upload the resultset to.... (for report generation)
      my $refurl = undef;

      foreach (@validurl)
      {
         my $url = $_;

         # Run kwbuildproject on the source
         print "Running analyis for project: $CONFIG{kwproject}\n" if $CONFIG{verbose};
         my $rtncode = KW_BuildProject($buildspec, $url, $CONFIG{kwproject}, $CONFIG{buildroot}, $CONFIG{srcroot}, $OUTPUTFILES{kb}, $OUTPUTFILES{compiler}, $OUTPUTFILES{linker});
#        Temporary ignore return code until KW analysis CLEF errors are resolved
#         if(KW_BuildProject($buildspec, $url, $CONFIG{kwproject}, $CONFIG{buildroot}.'/tables', $OUTPUTFILES{kb}, $OUTPUTFILES{compiler}, $OUTPUTFILES{linker}))
#         {
            # Now load it into the servers
            print "[".$rtncode."] Loading analysis for project: $CONFIG{kwproject} build:  $CONFIG{kwbuild} into server: $url\n" if $CONFIG{verbose};

            if(!KW_LoadBuildAnalysis($url, $CONFIG{kwproject}, $CONFIG{kwbuild}, $CONFIG{buildroot}.'/tables'))
            {
               print "The Klocwork load to server ($url) failed, sorry\n" if $CONFIG{verbose};
               exit(RTN_KWLOADANALYSISFAILED);
            }
            else
            {
               $refurl = $url if !defined $refurl;
            }
#         }
#         else
#         {
#            print "The Klocwork build project failed to analyse, sorry\n" if $CONFIG{verbose};
#            exit(RTN_KWBUILDPROJECTFAILED);
#         }
      }

      print "Creating analysis reports against build loaded to server [0]: ".$refurl."\n" if $CONFIG{verbose};

      unless(KW_GenerateReports($refurl, $CONFIG{kwproject}, $CONFIG{kwbuild}, $CONFIG{kwdatapath}, $CONFIG{buildroot}.'/reports'))
      {
         print "Unable to generate any reports!\n" if $CONFIG{verbose};
         exit(RTN_KWREPORTGENERATIONFAILED);
      }
   }
}
else
{
   print "The buildspec (".$buildspec.") does not contain a single 'compile' line so there is nothing to scan!\n" if $CONFIG{verbose};
}

unless(KW_ProcessResultsText($CONFIG{buildroot}."/reports/".STR_KWRESULTSFILETXT, $CONFIG{srcroot}, $CONFIG{component}))
{
   print "KW_ProcessResults failed\n" if $CONFIG{verbose};
   exit(RTN_KWPROCESSREPORTSFAILED);
}

close OUTPUT;
close ERROR;

print "Script completed successfully. Returning RTN_ALLOK (".RTN_ALLOK.")\n";

exit(RTN_ALLOK);