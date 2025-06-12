#!/usr/bin/perl -w
# Required to deal with build locations in CC when linked to BUILD_TOOLS via symlink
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
use Cwd qw(getcwd);
use File::Path qw(mkpath);
use File::Spec qw(splitpath);
use File::Basename;
use File::Temp  qw(tempdir);
use Data::Dumper;
use nds::constants;
use nds::utils;
use nds::klocwork;

require 'conf/scripts.d/options.pl';

our %OPTIONS;

# Get the configuration options
our %CONFIG = GetConfig(\%OPTIONS);

my $config = \%CONFIG;

$CONFIG{'kwexepath'} = ($CONFIG{'kwexepath'}||($CONFIG{'kwpath'} || '/srv/klocwork/user'));
$CONFIG{'srcroot'} = abs_path($CONFIG{'srcroot'} || $CONFIG{'root'});

# Do they want help?
if (defined $CONFIG{'usage'})
{
   Usage();
   exit(RTN_INCORRECTUSAGE);
}
elsif(! -d $CONFIG{'srcroot'})
{
   print "SRCROOT [".$CONFIG{'srcroot'}."] does not exist - not able to proceed\n";
   exit(RTN_SRCROOTDOESNOTEXIST);
}
elsif(! -d $CONFIG{'buildroot'})
{
   print "BUILDROOT [".$CONFIG{'buildroot'}."] does not exist - not able to proceed, its required!\n";
   exit(RTN_BUILDROOTDOESNOTEXIST);
}
elsif(! defined $CONFIG{'component'})
{
   print "COMPONENT [".$CONFIG{'component'}."] does not exist - not able to proceed, its required!\n";
   exit(RTN_COMPONENTDOESNOTEXIST);
}

# validate and derive the SRCROOT replacement string
# Rules are <SRCROOT>/PARENT_PROJECT/COMPONENT need to extract out the SRCROOT string
my $SRCROOT = "";
my $SRCROOTSTR = "\$(SRCROOT)";
if($CONFIG{'srcroot'} =~ m/^(.*)\/[^\/]+\/$CONFIG{'component'}$/)
{
   # Make it regex compliant
   $SRCROOT = quotemeta($1);   
}
else
{
   print "Unable to identify the correct path from the COMPONENT and SRCROOT supplied\n";
   print "COMPONENT: ".$CONFIG{'component'}."  SRCROOT: ".$CONFIG{'srcroot'}."\n";
   exit(RTN_INVALIDCOMPONENTDETAILS);
}

# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "CLI     : ".join(" ", @ARGV)."\n";
print "CWD     : ".getcwd()."\n\n";
print "Computed config parameters:\n".Dumper(\%CONFIG)."\n";


####################### END OF HEADER ####################### 

#############################################################
# Required tasks
# 1.  Create a generic and complete buildspec
# 2.  Translate all paths to absolute paths
# 3.  Process the component paths
# 3.a Does INCLUDE file exist, if so use that to create a <COMPONENT>_src
# 3.b If not, then capture all files in the src and inc folders of the and absolute path them
# 3.c If EXCLUDE file exists apply that to the computed file list
# 3.d Use the processed file list to generate the <COMPONENT>_src buildspec
# 4.  Add the $(SRCROOT) variable to the complete buildspec (and name it <COMPONENT>_all) and 
#     also the src buildspec 
# End
#  

# 1. create a buildspec
       
if(KW_CreateBuildSpec($CONFIG{'buildroot'}."/buildtrace", $CONFIG{'buildroot'}."/buildspec") == 0)
{
    print "Unable to create the source BUILDSPEC file\n";
    exit(RTN_BUILDSPECDOESNOTEXIST);
}

print "BUILDSPEC created here: ".$CONFIG{'buildroot'}."/buildspec\n";

# 2.  Translate all paths to absolute paths
# I know it is more efficient to do the translation and the filtering in 
# one loop, but I have kept it this way to be more structured.  
# In addition, comparing the use of awk and perl to do the same, resulted 
# in marginally better performance through PERL, so sticking with this 
# implmentation for now 

print "Creating the COMPONENT buildspec here: ".$CONFIG{'buildroot'}."/".$CONFIG{'component'}."_all.... ";

open (BUILDSPEC, "<", $CONFIG{'buildroot'}."/buildspec");
open (BUILDSPEC_ALL, ">", $CONFIG{'buildroot'}."/".$CONFIG{'component'}."_all");
my $symlinks_file; # dump any changes to absolute paths to this file for tracability
open ($symlinks_file, ">", $CONFIG{'buildroot'}."/".$CONFIG{'component'}."_rpaths");
while (<BUILDSPEC>)
{
	my $line = $_;
	my @ln = split(";", $line);
	
	if($ln[0] eq "compile")
	{
		# First process any includes in buildspec to be absolute paths
		# loop through $ln[5] to end of array looking for -I or -I-I NOT followed by a / (scrap any whitespace)
		# if the file/path doesn't exist then use the original value. 
		# resolved/unresolved links are dumped to a file for easy inspection/aid debugging and problem triage
		# code needs tidying up as it could be much better
		for (my $index = 5; $index <= $#ln; $index++) 
		{
			my $entry = $ln[$index];
			# Remove leading and trailing whitespace
			$entry = trim($entry);
			#remove any whitespace after an -I-I
			$entry =~ s/-I-I\s*/-I-I/; 
			#remove any whitespace after an -I
			$entry =~ s/-I\s*/-I/; 
			if ($entry =~ m/-I-I[^\/]/) #match if it is "-I-I" with no following /
			{
				$entry =~ s/^-I-I//; #remove the leading "-I-I"
				my $rfile = $ln[1]."/".$entry; #make full path from working directory
				# now get the absolute path
				my $afile = abs_path($rfile);
				if (!defined $afile)
				{
					#file/path not found: leave the file/path as-is and record in rlinks file
					print $symlinks_file "Missing file:".$rfile."\n";
				} else 
				{
					chomp($afile);
					if ($afile ne $rfile)
					{
						print $symlinks_file $rfile.";".$afile."\n";
					}
					$afile = ($afile || $rfile);
					$ln[$index] = "-I-I".$afile; # write back the new "-I" entry with absolute path
				}
			} elsif ($entry =~ m/-I[^\/]/) #match if it is "-I" with no following /
			{
				$entry =~ s/^-I//; #remove the leading "-I"
				my $rfile = $ln[1]."/".$entry; #make full path from working directory
				# now get the absolute path
				my $afile = abs_path($rfile);
				if (!defined $afile)
				{
					#file/path not found: leave the file/path as-is and record in rlinks file
					print $symlinks_file "Missing file:".$rfile."\n";
				} else
				{
					chomp($afile);
					if ($afile ne $rfile)
					{
						print $symlinks_file $rfile.";".$afile."\n";
					}
					$afile = ($afile || $rfile);
					$ln[$index] = "-I".$afile; # write back the new "-I" entry with absolute path
				}
			}
		}
		#Now make the working directory and file to be with full absolute paths too
		my $rfile = $ln[1]."/".$ln[4];
		# Get the absolute path
		my $afile = abs_path($rfile);
		if (!defined $afile)
		{
			#file/path not found: leave the file/path as-is and record in rlinks file
			print $symlinks_file "Missing file:".$rfile."\n";
			$afile = $rfile; #just leave it as it is
		}
		chomp($afile);
		if ($afile ne $rfile)
		{
			print $symlinks_file $rfile.";".$afile."\n";
		}
		$afile = ($afile || $rfile);
		
		# Now break apart the path into its seperate file and dir sections
		my ($vol,$dir,$fname) = File::Spec->splitpath( $afile );
		
		$ln[1] = $dir;
		$ln[4] = $fname;
		
		# Recombine
		$line = join(";", @ln);
	}

   # Replace the path srcroot suffix with $(SRCROOT)
   $line =~ s/$SRCROOT/$SRCROOTSTR/g;

   #if there is no trailing \n (due to the processing above that strips them) add one
   if ($line =~ m/.*\n/) #match 
      {
	   # Output to the new buildspec file
		print BUILDSPEC_ALL $line;
      } else
      {
	   # Output to the new buildspec file
		print BUILDSPEC_ALL $line."\n";
      }
   
}

close(BUILDSPEC);
close(BUILDSPEC_ALL);
print "DONE!\n";
# Now have two buildspecs, <COMPONENT>_all is the realink'd path

# Now I need to create the component buildspec using some cunning library calls that I 
# need to write!

###################### START OF FOOTER #######################

print "All DONE, returning OK\n";

exit(RTN_ALLOK);


