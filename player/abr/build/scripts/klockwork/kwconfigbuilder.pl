#!/usr/bin/perl
# Required to deal with build locations in CC when linked to BUILD_TOOLS via symlink (note different spelling of KLOCWORK)
BEGIN
{
   use Cwd qw(abs_path);
   use File::Basename qw(dirname);
   # Sets up, @INC to point to ./nds/...
   use lib abs_path(dirname($0));
   use nds::startup;

   ValidatePerl();
}

use strict;
use nds::utils;
use Data::Dumper;
use Cwd qw(getcwd);
use File::Basename qw(fileparse);

require 'conf/scripts.d/options.pl';

our %OPTIONS;

my $ROOTPATH = abs_path(dirname($0)).'/conf/deploy.d';

# Get the configuration for the KWCHECKER files and assign to a global variables
our %CONFIG = GetConfig(\%OPTIONS);

# Do they want help?
if (defined $CONFIG{usage})
{
   usage();
   exit();
}

# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd()."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};


# Validate the config parameters and do any actions??

# Now do some processing.... and retrieve the correct checker file
my $content = GetKwConfigContent(abs_path($ROOTPATH), $CONFIG{kwconfig});

# Write to a file if requested to
if (defined $CONFIG{output})
{
   my $fname = $CONFIG{output};
   print "Writing output to: ".$fname."\n" if $CONFIG{verbose};

   open  CFGFILE, ">", $fname;
   print CFGFILE $content;
   close CFGFILE;
}
else
{
   print "Result:\n" if $CONFIG{verbose};
   print $content;
}
