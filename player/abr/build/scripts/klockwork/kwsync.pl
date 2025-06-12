#!/usr/bin/perl -w
# Required to deal with build locations in CC when linked to BUILD_TOOLS via symlink (note different spelling of KLOCWORK)
BEGIN
{
   use Cwd qw(abs_path);
   use File::Basename qw(dirname);
   # Sets up, @INC to point to ./nds/...
   use lib abs_path(dirname($0));
   use nds::startup;

   ValidatePerl();
   
   # Turn on autoflush
   $| = 1;
}

use strict;
use nds::utils;
use nds::constants;
use nds::klocwork;
use Data::Dumper;
use Cwd qw(getcwd);

require 'conf/scripts.d/options.pl';

our %OPTIONS;

# Config params:
# usage - get help
# kwurl - [LIST] which server(s) to work with 
# kwproject - [LIST] which project(s) to prune, default ALL
# dryrun - if set, show what woudl have been done, but don't do it, default "undef"
# kwexepath - where is klocwork installed? default /srv/klocwork/server
# verbose - do you want lots of information?

# Get the command line options passed in
our %CONFIG = GetConfig(\%OPTIONS);
$CONFIG{kwexepath} = ($CONFIG{kwexepath}||"/srv/klocwork/server");
$CONFIG{buildroot} = ($CONFIG{buildroot}||getcwd());

# Do they want help?
if (defined $CONFIG{usage})
{
   print "\n";
   print "kwsync.pl - USAGE\n";
   print "\n";
   print "Synchronises metadata between matching component projects on the single server\n";
   print "\n";
   print "\n";
   print "OPTIONS:\n";
   print "\n";
   print "--kwurl*    <KWSERVER_URL_LIST>    : KW server url http://<HOST>:<PORT>\n";
   print "--kwexepath <ABS_PATH_TO_KW>       : Path to KW application install (/srv/klocwork/server is default)\n";   
   print "--component <COMPONENT_LIST>       : Comma list of components to look for (note the KW naming convention!)\n";
   print "--buildroot <PATH_FOR_OUTPUT>      : ABSOLUTE path to an output directory (CWD used if not specified)\n";
   print "--dryrun                           : List projects being sync'd and exit\n";
   print "--verbose                          : More debug output\n";
   print "\n";
   print "* Mandatory\n";
   print "\n";
   print "Notes:\n";
   print "\n";
   print "KW project naming convention is as follows:\n";
   print "\n";
   print "  UPPERCASE(<COMPONENT_NAME>)_LOWERCASE(<PLATFORM_SHORTCODE>)_UPPERCASE(<KWPROFILE>)\n";
   print "\n";
   print "  e.g. DARWIN_PLANNER_fupd_pac0203_MISRA";
   print "\n";
   print "Example:\n";
   print "\n";
   print "perl ./kwsync.pl --kwurl http://ukklocwork.uk.nds.com:8090\n";
   print "     --kwexepath \"C:/Program Files/Klocwork/Server-9.2.2.10679\"\n"; 
   print "     --component DARWIN_PLANNER\n";
   print "     --verbose\n";
   print "\n";
   
   exit(RTN_INCORRECTUSAGE);
}
# Do some simple validation
elsif(!defined $CONFIG{kwurl})
{ 
   print "Incorrect usage of tool, try --usage for help\n";
   exit(RTN_INCORRECTUSAGE);
}

# save console STDOUT for later to restore...
open(my $SAVESTDOUT, ">&STDOUT");

# Now remap the output to files
open STDOUT, ">", $CONFIG{buildroot}.'/stdout.log' or exit(RTN_FILEERRORSTDOUT);
open STDERR, ">", $CONFIG{buildroot}.'/stderr.log' or exit(RTN_FILEERRORSTDERR);

# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd()."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};

#
# Ok, have all the details I need now, lets run the sync
#
# What does that look like?
#
# (1) Get the full project list and copy it to a "processing" array
# (2.a) Iterate through extracting first component name, then
# (2.b) Find all projects that include that component name
# (2.b.x) Include TIP projects in this sync (temporary)
# (2.c) Synchronise them all
# (3) Loop to completion

my @prjlist;
my @copyprjlist;
my %proclist;

# (1) Get the full list and copy it to a holding list
@prjlist = KW_GetProjectList($CONFIG{kwurl});

# (2.a, 2.b, 2.b.x) Iterate through the list and capture TIP projects too
my @usercomponents;
if(defined $CONFIG{component})
{
   @usercomponents = split(/\s*,\s*/, $CONFIG{component});
}

foreach my $kwprj (@prjlist)
{
   # Check to TIP projects first
   if($kwprj =~ m/^TIP_([A-Z_]+)_[a-z]+/ || $kwprj =~ m/^([A-Z_]+)_[a-z]+/)
   {
      # Is this a component I am interested (if component defined)?
      if((!defined $CONFIG{component}) || (grep($_ eq $1, @usercomponents)))
      {
         push(@{$proclist{$1}}, $kwprj);
      }
   }
}

# Have full list now sorted by component name
print "Grouped component/projects to be sync'd as follows:\n".Dumper(\%proclist)."\n" if $CONFIG{verbose};

# (2.c, 3) Synchronise the projects as per the grouping
foreach my $component (keys %proclist)
{
   if(scalar(@{$proclist{$component}}) > 1)
   {
      print "Sync'ing component projects [".$component."]\n";
      KW_SyncProjectList($CONFIG{kwurl}, $component, \@{$proclist{$component}}, $CONFIG{dryrun});   
   }
   else
   {
      print "Not sync'ing component projects [".$component."] as there is only one project in KW database\n";
   }
   
}

print "All DONE, returning OK\n";

# Unset STDOUT and spit these final results to the console
close(STDOUT);
close(STDERR);
open(STDOUT, ">&", $SAVESTDOUT);

exit(RTN_ALLOK);

