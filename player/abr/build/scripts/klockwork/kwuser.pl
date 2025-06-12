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
use nds::constants;
use nds::klocwork;
use Data::Dumper;
use Cwd qw(getcwd);
use File::Temp  qw(tempdir);
use File::Path qw(rmtree);
use File::Basename qw(fileparse);

sub show_results($);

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

# Do they want help?
if (defined $CONFIG{usage})
{
   usage();
   exit(RTN_INCORRECTUSAGE);
}

# Config params:
# buildroot - the scan working directory, will create a klocwork folder in this (clean)
# clean - remove existing klocwork folder or do a rescan
# kwexepath - where is the KW installation
# verbose
# srcroot - where are your sources?  This value will replace the SRCROOT variable in the build spec
# component - the name of the component [optional]
# kwbuildspec - location of the buildspec of interest
# kwprofile - what profile you want, MISRA? [optional]
# kwurl - URL of project to sync to [optional]


# Create temporary workspace folder
$CONFIG{buildroot} = (($CONFIG{buildroot}."/klocwork") || tempdir(DIR => './tmp', CLEANUP => 0));

unless(!defined $CONFIG{clean} && (-d $CONFIG{buildroot}))
{
   rmtree($CONFIG{buildroot}, {keep_root => 1, error => \my $err});
   mkdir $CONFIG{buildroot};
   mkdir $CONFIG{buildroot}.'/config';
   # Override this parameter as the folders needed to be created
   $CONFIG{clean} = 1;
}

# redirect STDOUT and STDERR
open OUTPUT, '>', $CONFIG{buildroot}.'/stdout.log' or exit(RTN_FILEERRORSTDOUT);
open ERROR,  '>', $CONFIG{buildroot}.'/stderr.log' or exit(RTN_FILEERRORSTDERR);
# save console STDOUT for later to restore...
open(my $SAVESTDOUT, ">&STDOUT");

# Now remap the output to files
STDOUT->fdopen( \*OUTPUT, 'w' ) or exit(RTN_FILEERRORSTDOUT);
STDERR->fdopen( \*ERROR,  'w' ) or exit(RTN_FILEERRORSTDERR);

$CONFIG{kwexepath} = ($CONFIG{kwexepath}||"");

print "Dumping server URL  to file server.cfg\n";
open FILE, '>', $CONFIG{buildroot}.'/server.cfg' or exit(RTN_ERROR);
print FILE $CONFIG{kwurl};
close FILE;

# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "USER    :".`whoami`."\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd()."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};

# Build the config files... checker compiler linker override etc
foreach my $key (keys(%OUTPUTFILES))
{
   my $opf = $CONFIG{buildroot}.'/config/'.$OUTPUTFILES{$key};
   system ($^X, $scriptpath.'/kwconfigbuilder.pl', '--kwconfig='.$key, '--output='.$opf);
   # I replace the file name with a full path to simplify things going forward
   $OUTPUTFILES{$key} = $opf;
}

print "All output files are stored here:\n".Dumper(\%OUTPUTFILES)."\n" if $CONFIG{verbose};



# Now have full configs in %CONFIG and files in $OUTPUTFILES
# Lets do some Klocwork processing

# What needs to be done?
# 1. Need buildspec - this should be coming out of the makecomponent directly, and will be supplied via the kwbuildspec option
# 2. Process the build spec to the required component entries (as per kwserver.pl processing) Need component name etc and also replace
#    any SRCROOT values with the input src details (srcroot) value.
# 3. Create the scan container using the URL if provided.  Only do this step if the user specifies clean and the script has NOT created
#    the input folders
# 3.a Import any config files if not running a sync'd scan
# 4. Generate the output reports and provide a simple count of system issues and local issues
#

# Tasks (1) and (2)
my $buildspec = GenerateBuildSpec($CONFIG{kwbuildspec},
                                  $CONFIG{buildroot},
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
    # Task (3) - create the scan container if requied (i.e. ! clean)
    if(defined $CONFIG{clean})
    {
       # Reset kwurl to force an unsync'd scan if:
       #  - The sever is not present
       #  - The project is not present
       if(defined($CONFIG{kwurl}) && defined($CONFIG{kwproject}) && !KW_UserProjectExists($CONFIG{kwurl}, $CONFIG{kwproject}))
       {
          print "The project (".$CONFIG{kwproject}.") does not exist on the server (".$CONFIG{kwurl}."). Running an UNSYNC'd scan\n" if $CONFIG{verbose};
          # Project doesn't exist on the server, clear everything
          undef($CONFIG{kwurl});
          undef($CONFIG{kwproject});
       }
       # Now continue...
       
       unless(KW_CreateUserContainer($CONFIG{buildroot}, $CONFIG{kwurl}, $CONFIG{kwproject}))
       {
          print "Unable to create the scan container - maybe it has not been cleaned or you have not logged in locally if\n" if $CONFIG{verbose};
          # Get KW server root URL (need to drop the project name)
          $CONFIG{kwurl} =~ m/(http:\/\/[^\/]*)/;
          print "setting up a sync.d scan.  Try executing: ".$CONFIG{kwexepath}."/bin/kwauth --url ".$1."/\n" if $CONFIG{verbose};
          exit(RTN_KWCHECKCREATEFAIL);
       }

       # Setup the configuration files if it is NOT a sync'd scan
       if(!defined $CONFIG{kwurl})
       {
          # ..and if it not a sync'd scan, upload the config files
          KW_LoadUserConfig($CONFIG{buildroot}, $OUTPUTFILES{override});
          KW_LoadUserConfig($CONFIG{buildroot}, $OUTPUTFILES{kb});
          KW_LoadUserConfig($CONFIG{buildroot}, $OUTPUTFILES{checker});
          KW_LoadUserConfig($CONFIG{buildroot}, $OUTPUTFILES{uconf});
       }
    }

    # Task (4) - run a scan
    unless(KW_RunUserScan($CONFIG{buildroot}, $buildspec))
    {
       print "KWCHECK scan failed\n";
       exit(RTN_KWCHECKSCANFAIL);
    }

    # Task (5) - generate a report and parse the result into something sensible for the command output
    unless(KW_GenerateUserReports($CONFIG{buildroot}, $CONFIG{srcroot}, $CONFIG{component}))
    {
       print "Unable to generate reports\n";
       exit(RTN_KWREPORTGENERATIONFAILED);
    }
}
else
{
   print "The buildspec (".$buildspec.") does not contain a single 'compile' line so there is nothing to scan!\n" if $CONFIG{verbose};
}

my %results = ();
unless(KW_ProcessUserResultsText($CONFIG{buildroot}."/".STR_KWRESULTSFILETXT, $CONFIG{srcroot}, $CONFIG{component}, \%results))
{
   print "KW_ProcessUserResults failed\n";
   exit(RTN_KWPROCESSREPORTSFAILED);
}


show_results(\%results);

# Unset STDOUT and spit these final results to the console
close(STDOUT);
open(STDOUT, ">&", $SAVESTDOUT);

show_results(\%results);

exit(RTN_ALLOK);

sub show_results($)
{
    my ($results_statistics) = @_;

    print "Scan completed successfully\n";

    for my $issue_source ( (STR_KWSOURCEFILES), (STR_KWTESTFILES) )
    {
        for my $issue_scope ( (STR_KWISSUESCOPESYSTEM), (STR_KWISSUESCOPELOCAL) )
        {
            printf ("%18s issues: ", $issue_source.' '.$issue_scope );
            printf("%s=%-8s", STR_KWREPORTTOTAL, $results_statistics->{$issue_source}->{$issue_scope}->{(STR_KWREPORTTOTAL)});

            for my $issue_state ( sort keys %{ $results_statistics->{$issue_source}->{$issue_scope}} )
            {
                if ($issue_state ne STR_KWREPORTTOTAL)
                {
                    printf("%s=%-8s", $issue_state, $results_statistics->{$issue_source}->{$issue_scope}->{$issue_state});
                }
            }
            print "\n";
        }

        printf ("%18s issues: %s\n", $issue_source.' '.(STR_KWREPORTTOTAL), $results_statistics->{$issue_source}->{(STR_KWREPORTTOTAL)});
        print "Full report here:\n    ".$results_statistics->{$issue_source}->{(STR_KWREPORTNAME)}."\n";
    }

    print "Script completed successfully\n";
}



