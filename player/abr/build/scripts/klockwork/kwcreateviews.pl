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
   
   # Turn on autoflush
   $| = 1;
}

use strict;
use FileHandle;
use Cwd qw(getcwd);
use JSON qw( decode_json );     # From CPAN
use Data::Dumper;               # Perl core module
use URI::Escape;

use nds::utils;
use nds::constants;
use nds::klocwork;

require 'conf/scripts.d/options.pl';

our %OPTIONS;

# Config params:
# usage - get help
# kwurl - which server to work with.
# kwconfig - file containing the SRC (also used for *default*) and TEST view search string 
# kwprofile - the authenticating users fully qualified domain, e.g. uk.nds.com (default) 
# component - component to set views for
# dryrun - if set, show what would have been done, but don't do it, default "undef"
# verbose - do you want lots and lots of information?

# Get the command line options passed in
our %CONFIG = GetConfig(\%OPTIONS);
$CONFIG{output} = ($CONFIG{output}||getcwd());
$CONFIG{kwprofile} = ($CONFIG{kwprofile}||"uk.nds.com");

# Do they want help?
if (defined $CONFIG{usage})
{
   print "\n";
   print "kwcreateviews.pl - USAGE\n";
   print "\n";
   print "Sets initial views up for a component\n";
   print "\n";
   print "\n";
   print "OPTIONS:\n";
   print "\n";
   print "--kwurl* <KWSERVER_URL>          : KW server url e.g. http://<HOST>:<PORT>\n";
   print "--kwconfig* <ABS_PATH_TO_CONFIG> : Path to view config file (see notes below for file format)\n";   
   print "--component* <COMPONENT_LIST>    : Component to set up views for\n";
   print "--kwprofile <Username domain>    : the authenticating users fully qualified domain, e.g. uk.nds.com (default)\n";
   print "--output <PATH_FOR_OUTPUT>       : ABSOLUTE path to an output directory (CWD used if not specified)\n";
   print "--dryrun                         : Show what would be done but don't actually do it (feeling nervous?)\n";
   print "--verbose                        : Lots of debug output\n";
   print "\n";
   print "* Mandatory\n";
   print "\n";
   print "Notes:\n";
   print "\n";
   print "Config file format is as follows:\n";
   print "  VIEW_SEARCH_STRING_FOR_SRC\n";
   print "  VIEW_SEARCH_STRING_FOR_TEST\n";
   print "  VIEW_SEARCH_STRING_FOR_ALL_SRC\n";
   print "blank line\n";
   print "\n";
   print "Example:\n";
   print "\n";
   print "perl ./kwcreateviews.pl --kwurl http://ukklocwork.uk.nds.com:9999\n";
   print "     --kwconfig \"/home/NDS-UK/yagim/viewconfig.cfg\"\n"; 
   print "     --component BEM\n";
   print "     --verbose\n";
   print "\n";
   
   exit(RTN_INCORRECTUSAGE);
}

# Do some simple validation, need a kwurl and kwconfig at least
elsif((!defined $CONFIG{kwurl})||(!defined $CONFIG{kwconfig})||(!defined $CONFIG{component}))
{ 
   print "Incorrect usage of tool, try --usage for help\n";
   exit(RTN_INCORRECTUSAGE);
}

# save console STDOUT for later to restore...
open(my $SAVESTDOUT, ">&STDOUT");

# Now remap the output to files
open STDOUT, ">", $CONFIG{output}.'/stdout.log' or exit(RTN_FILEERRORSTDOUT);
open STDERR, ">", $CONFIG{output}.'/stderr.log' or exit(RTN_FILEERRORSTDERR);

# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd()."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n" if $CONFIG{verbose};


#get the query strings for the view from the config file
open FILE, $CONFIG{kwconfig} or die;
my $view_query_src = <FILE>;
chomp($view_query_src);
print "SRC view query string:".$view_query_src."\n" if $CONFIG{verbose};
my $view_query_tst = <FILE>;
chomp($view_query_tst);
print "TEST view query string:".$view_query_tst."\n" if $CONFIG{verbose};
my $view_query_all = <FILE>;
chomp($view_query_all);
print "ALL SRC view query string:".$view_query_all."\n" if $CONFIG{verbose};


print "checking klocwork token file....";
if ( -e $ENV{"HOME"} . "/.klocwork/ltoken" ) {
    print "yes ,it exists!\n" if $CONFIG{verbose};
}


my $username = getpwuid( $< )."\@".$CONFIG{kwprofile};
print "username is: $username\n" if $CONFIG{verbose};

my $API = "/review/api";
 
my @platforms = qw ( fupd_pac0302 fupv_pac0302 fuze_pac0302 fupd_sam0203 );
my @kwprofiles = qw ( SECURE CRITICAL MISRA v1_SECURE v1_CRITICAL v1_MISRA v2_SECURE v2_CRITICAL v2_MISRA);
my $viewnamesrc = qw ( CI_DUMMY_SRC );
my $viewnametst = qw ( CI_DUMMY_TEST );
my $viewnameall = qw ( ALL_SRC );

#get the authentication ltoken from the .klocwork directory, otherwise fail...
print "getting token from klocwork settings folder ltoken file" if $CONFIG{verbose};
my $ltoken = undef;
open FILE, $ENV{"HOME"} . "/.klocwork/ltoken";
while (my $line = <FILE>) {
	 chomp($line);
	 my @fields = split /;/, $line;
	 print "host: $fields[0] port: $fields[1] token: $fields[3] found\n" if $CONFIG{verbose};
	 if ($CONFIG{kwurl} eq ("http://".$fields[0].":".$fields[1])) {
		$ltoken = $fields[3];
	 }
 }
close FILE;
print "token to use is: $ltoken\n" if $CONFIG{verbose};

if (defined $ltoken) {

   
	# Build URL
	$CONFIG{kwurl} = $CONFIG{kwurl}.$API;
	my $encodedquerysrc = uri_escape($view_query_src);
	my $encodedquerytst = uri_escape($view_query_tst);
	my $encodedqueryall = uri_escape($view_query_all);

	foreach my $platform (@platforms) 
	{
	#	print "Platform ".$platform."\n" ;
		foreach my $kwprofile (@kwprofiles)
		{
			my $projectname = $CONFIG{component}."_".$platform."_".$kwprofile;
			print "Making views for ".$projectname."\n";
			#modify default view first
			print "modifying default view\n";
			my $kwURL = "--data \"action=update_view&user=$username&ltoken=$ltoken&project=$projectname&name=*default*&query=$encodedquerysrc \" \"$CONFIG{kwurl}\"";
			print "URL is: $kwURL\n" if $CONFIG{verbose};

			my $createresult = `curl -s $kwURL`if !($CONFIG{dryrun});
			print Dumper $createresult if ($createresult ne(""));

			#add the standard CI views for SRC
			my $viewname = $viewnamesrc;
			$viewname =~ s/DUMMY/$CONFIG{component}/;
			print "creating view name:".$viewname."\n";
			$kwURL = "--data \"action=create_view&is_public=true&user=$username&ltoken=$ltoken&project=$projectname&name=$viewname&query=$encodedquerysrc \" \"$CONFIG{kwurl}\"";
			print "URL is: $kwURL\n" if $CONFIG{verbose};
			$createresult = `curl -s $kwURL` if !($CONFIG{dryrun});
			print Dumper $createresult if ($createresult ne(""));
			  
			#add the standard CI views for TEST
			$viewname = $viewnametst;
			$viewname =~ s/DUMMY/$CONFIG{component}/;
			print "creating view name:".$viewname."\n";
			$kwURL = "--data \"action=create_view&is_public=true&user=$username&ltoken=$ltoken&project=$projectname&name=$viewname&query=$encodedquerytst \" \"$CONFIG{kwurl}\"";
			print "URL is: $kwURL\n" if $CONFIG{verbose};
			$createresult = `curl -s $kwURL` if !($CONFIG{dryrun});
			print Dumper $createresult if ($createresult ne(""));
		   
			#add the standard view for ALL SRC
			$viewname = $viewnameall;
			$viewname =~ s/DUMMY/$CONFIG{component}/;
			print "creating view name:".$viewname."\n";
			$kwURL = "--data \"action=create_view&is_public=true&user=$username&ltoken=$ltoken&project=$projectname&name=$viewname&query=$encodedqueryall \" \"$CONFIG{kwurl}\"";
			print "URL is: $kwURL\n" if $CONFIG{verbose};
			$createresult = `curl -s $kwURL` if !($CONFIG{dryrun});
			print Dumper $createresult if ($createresult ne(""));
		}
	}
	
	
}




