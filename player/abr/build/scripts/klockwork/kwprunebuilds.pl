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

my $emptyprjname = STR_NCOMPONENT."_".STR_NPLATFORM."_".STR_NPROFILE;

# Do they want help?
if (defined $CONFIG{usage})
{
   print "\n";
   print "kwprunebuilds.pl - USAGE\n";
   print "\n";
   print "Prune klocwork PROJECT builds per the rules outlined in MSCQ#589650\n";
   print "\n";
   print "Keep the following scans (derived from the 'kwurl' server list):\n";
   print "- The LAST scan (maintains at least 1 scan in the DB for ever, CI will always link correctly), then\n";
   print "- EVERY scan in the last two week period (from script run date) - provide some macro level trending, then\n";
   print "- ONE scan per four week period of 48 (12*4) weeks - enables approx., per iteration trending to be derived, then\n";
   print "- NOTHING\n";
   print "\n";
   print "OPTIONS:\n";
   print "\n";
   print "--kwurl*     [<KWSERVER_URL_LIST>]            : KW server list\n";
   print "--kwproject* [ALL_PROJECTS | <PROJECT_NAME>]  : Named project, or ALL_PROJECTS\n";
   print "--kwexepath* [ABS_PATH_TO_KW]                 : Path to KW application install\n";   
   print "--verbose                                     : More debug output\n";
   print "--dryrun                                      : Only tell me what you are going to do\n";
   print "\n";
   print "* Mandatory\n";
   print "\n";
   print "Example:\n";
   print "\n";
   print "perl ./kwprunebuilds.pl --kwurl http://ukklocwork.uk.nds.com:8090,http://ukklocwork1.uk.nds.com:9999\n";
   print "     --kwexepath \"C:/Program Files/Klocwork/Server-9.2.2.10679\" --kwproject --dryrun\n"; 
   print "     --verbose --kwproject ALL_PROJECTS\n";
   print "\n";
   
   exit(RTN_INCORRECTUSAGE);
}
# Do some simple validation
elsif(!defined $CONFIG{kwurl} || 
      !defined $CONFIG{kwproject} || 
      ($CONFIG{kwproject} eq '') ||
      grep(/$emptyprjname/i, $CONFIG{kwproject}))
{
   print "Incorrect usage of tool, try --usage for help\n";
   exit(RTN_INCORRECTUSAGE);
}

# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd()."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};

# Hold off doing anything for 10 seconds, just in case
if($CONFIG{kwproject} eq STR_PRUNEALLPROJECTS)
{
   print "** Pruning ALL projects on servers @ kwurl [".$CONFIG{kwurl}."]\n\n";
   print "I'll wait for 10 seconds, whilst you consider if this is what you ~really~ want to do\n";
   print "Hit CTRL+C to stop the script (for the faint hearted!)\n";
      
   for(my $i=0;$i<10;$i++)
   {
      sleep(1);
      print ".";
   }
   print "\n";
   print "OK, let's get busy...\n";
}

#
# We are now ready to proceed as per CQ#589650 details (repeated below)
# 
# Proposal
#
# Keep the following scans (derived from the 'kwurl' server list):
#
# The LAST scan (maintains at least 1 scan in the DB for ever, CI will always link correctly), then
# EVERY scan in the last two week period (from script run date) - provide some macro level trending, then
# ONE scan per four week period of 48 (12*4) weeks - enables approx., per iteration trending to be derived, then
# NOTHING
#
# Implementation
#
# * A single PERL script checked into the KWTOOLS project that is executed on a CRON job every week.  
# * Parameters will be the KW instance URL (kwurl) and a PROJECT definition (kwproject)
# * First run will be time consuming (lots to delete), subsequent runs will be much quicker. 
#
# Parameters
# 
# --kwurl is a comman seperated list of servers to contact and work on
# --kwproject is the name of a single project on the kwurl servers to act on, the special nameL ALL_PROJECTS implies "ALL" projects
# --dryrun will output what is happening and do nothing
# --verbose more verbose output 
#
# So:
# 
# Step 1: 
# (a) Iterate through the kwurl list, 
# (b) Verify that a server exists at each URL 
# 
# Step 2:
# (a) for each url, get the project list
# (b) confirm that the project needs to be acted on
# (c) Get the list of builds associated with that project
# 
# Step 3: 
# (a) For each project, iterate through each build
# (b) Get the date of each build and compare with TODAY
# (c.1) If the FIRST build in the list, KEEP (note that there is a date sort order check now, to always get the latest build)
# (c.2) If the build date is within the last two weeks, KEEP
# (c.3) If the build is on a 4 week boundary and within the last 12 4 week periods, KEEP
# (c.4) If none of the above, delete it
# 
# Step 4:
# End
#     

# Step 1: (a), (b)
foreach (split /,/, $CONFIG{kwurl})
{
   my $url = $_;

   # Check server exists
   if (!KW_ServerExists($url))
   {
      print "NO server @ URL: ".$url."\n" if $CONFIG{verbose};
   }
   else
   {
      print "Server exists @ URL: ".$url."\n" if $CONFIG{verbose};
      
      # Step 2: (a), (b), (c)
      foreach(KW_GetProjectList($url))
      {
         my $prj = $_;

         # Only decide on prune if kwproject is not defined or the project is set to "", 
         # or it is listed in the kwproject list (converted)
         if(!defined $CONFIG{kwproject} || 
           ($CONFIG{kwproject} eq STR_PRUNEALLPROJECTS) || 
           ($CONFIG{kwproject} =~ /\b$prj\b/))
         {
            my @buildlist = KW_GetBuildList($url, $prj);
            
            # Skip project if there are no builds in it
            if(scalar(@buildlist) <=0 )
            {
               print "Skipping the project (no builds uploaded [".scalar(@buildlist)."]): ".$prj."\n" if $CONFIG{verbose};         
            }
            else
            {
               my $buildcntr = 0;
               my $nowtime = time();
               my $lastbuild4week = 0;
   
               print "\nProcessing the project: http://".$url."/".$prj." (now: ".localtime($nowtime).")\n";
               # Confirm the sort order of the builds - is it first == newest, last == oldest
               # or vice versa?
               # Get first and last build times and compare them
               my %firstbuild = KW_GetBuildDetails($url, $prj, $buildlist[0]);
               my %lastbuild = KW_GetBuildDetails($url, $prj, $buildlist[@buildlist-1]);
               my $iszerolatest = 1;
               
               if($firstbuild{"timeStamp"} < $lastbuild{"timeStamp"})
               {
                  $iszerolatest = 0;
               }
               
               foreach(@buildlist)
               {
                  my $build = $_;
                  my $deletebuild = 1;
                  my %buildprops = KW_GetBuildDetails($url, $prj, $build);
                  # Note that KW time is in milliseconds, and perl not running at that resolution
                  my $buildtime = int($buildprops{"timeStamp"}/1000);
                  my $thisbuild4week = int($buildtime / (60 * 60 * 24 * 7 * 4));
                 
                  if((($buildcntr == 0) && $iszerolatest) || (($buildcntr == (@buildlist-1)) && !$iszerolatest)) 
                  {
                     # First build, always keep
                     $deletebuild = 0;
                     print "KEEP: ".$build." - First build (".gmtime($buildtime).") - [sorting: ".($iszerolatest?"LATEST FIRST":"LATEST LAST")."]\n";
                  }
                  # (c.2) - is the build in than last two weeks?
                  elsif(($nowtime - $buildtime) < (60 * 60 * 24 * 7 * 2))
                  {
                     $deletebuild = 0;
                     print "KEEP: ".$build." - In the last two weeks (".gmtime($buildtime).")\n";
                  }
                  # (c.3), (c.4) - is the build on a month change, if yes, keep? and within the last year
                  elsif(($thisbuild4week != $lastbuild4week) && (($nowtime - $buildtime) < (60 * 60 * 24 * 365)))
                  {
                     $deletebuild = 0;
                     print "KEEP: ".$build." - 4 week change within the year (".gmtime($buildtime).")\n";
                  }
                  
                  if($deletebuild != 0)
                  {
                     print "DELETE: ".$build." (".gmtime($buildtime).")\n";
                     # Delete this build if not dryrun   
                     if(!defined $CONFIG{dryrun})
                     {
                        if(KW_DeleteBuild($url, $prj, $build) != 0)
                        {
                           print "KW_DeleteBuild(".$url.", ".$prj.", ".$build.") raised an error, why?\n" if $CONFIG{verbose};
                        }
                     }
                  }
                  
                  # Increment the build counter
                  $buildcntr++;
                  $lastbuild4week = int($buildtime / (60 * 60 * 24 * 7 * 4));
               }
            }
         }
         else
         {
            print "Skipping the project: ".$prj."\n" if $CONFIG{verbose};
         }
      }         
   }
}
