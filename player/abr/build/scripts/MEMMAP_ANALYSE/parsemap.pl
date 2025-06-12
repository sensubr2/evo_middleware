#!/usr/bin/perl -w
# Required to deal with build locations in CC when linked to BUILD_TOOLS via symlink etc
BEGIN
{
   use Cwd qw(abs_path);
   use File::Basename qw(dirname);
   # Sets up, @INC to point to ./lib/...
   use lib abs_path(dirname($0));
   use lib abs_path(dirname($0)."/..");
   use lib '..';
   use lib::startup;

   ValidatePerl();
}

use strict;
use Data::Dumper;
use lib::constants;
use lib::utils;
use File::Basename qw(fileparse);
use File::Copy;
use Cwd qw(getcwd);

require 'lib/options.pl';
our %OPTIONS;
my %CONFIG;

# Get all the commandline options and do some validation
GetOptionsEx(\%CONFIG, \%OPTIONS);

# Do they want help?
if(defined $CONFIG{help})
{
   Usage();
   exit(RTN_REQUESTEDHELP);
}

# Do some validation
# If no workdir specified use the current working directory
if(!defined $CONFIG{workdir})
{
   $CONFIG{workdir} = getcwd();
}

# If the workdir does not exist, create it
if(!-d $CONFIG{workdir})
{
   mkdir $CONFIG{workdir};
}

if(!defined $CONFIG{csvoutput})
{
   $CONFIG{csvoutput} = $CONFIG{mapfile}.".CSV"
}

if(!defined $CONFIG{xmloutput})
{
   $CONFIG{xmloutput} = $CONFIG{mapfile}.".XML"
}

# Output some useful debug stuff
# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "\n---------- START ----------\n";
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd()."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};

if(!defined($CONFIG{mapfile}) || !(-e $CONFIG{mapfile}))
{
   print "No map file defined or present: ".$CONFIG{mapfile}."\n";
   exit(RTN_NOMAPFILEDEFINED);
}
else
{
   # Copy the map file to the workdir
   copy($CONFIG{mapfile}, $CONFIG{workdir}."/".fileparse($CONFIG{mapfile}));
   $CONFIG{mapfile} = $CONFIG{workdir}."/".fileparse($CONFIG{mapfile});
   print "Copied the map file to: ".$CONFIG{mapfile}."\n" if $CONFIG{verbose};
}

if(defined($CONFIG{config}))
{
   if(!(-e $CONFIG{config}))
   {
      print "Config file not found: ".$CONFIG{config}."\n";
      exit(RTN_NOCONFIGFILEDEFINED);
   }
   else
   {
      my $configfile = $CONFIG{workdir}."/".fileparse($CONFIG{config});
      
      # Copy the config file to the workdir
      copy($CONFIG{config}, $configfile);
      $CONFIG{config} = $configfile;
      print "Copied the config file to: ".$CONFIG{config}."\n" if $CONFIG{verbose};
   }
}

# Now to the script proper!
#
#(1) Identify what compiler generated the MAP file
#(2) Load up the required file - dynamic based upon the name
#(3) Run the line by line segment/memory additive
#(4) Apply a config file to the result set
#(5) Output the file accordingly
#
my $compiler = IdentifyCompilerFromMap($CONFIG{mapfile});
if($compiler != COMPILER_UNDEFINED)
{
   # Start processing - load up the handler dynamically
   # There's an assumption that the handler files must exist
   eval "require compiler::".(COMPHANDLER)[$compiler];
   my $processor = new Compiler();
   
   # Add in the map file details to the class (if present)
   $processor->setMapFileName($CONFIG{mapfile});
   $processor->setConfigFileName($CONFIG{config});
   
   # OK Good to go, kick off the processor
   my $results = $processor->getMemoryDetails();
   
   $processor->toCSVFile($CONFIG{csvoutput}, $CONFIG{unmapped});  
   $processor->toXMLFile($CONFIG{xmloutput}, $CONFIG{unmapped});
   
   print "All done output here:\n";
   print "\t".$CONFIG{csvoutput}."\n";
   print "\t".$CONFIG{xmloutput}."\n";
}

print "---------- END ----------\n\n";
