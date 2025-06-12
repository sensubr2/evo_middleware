#!/usr/bin/perl
#
# Populate a build tree with version.c files, with info from the current view
#
# Stephen Hughes-Bland  11/5/2009
#


use strict;
#use warnings;


# SteLib required Global Variables
my $TRUE  = 1;
my $FALSE = 0;
my $SLASH;		# automatically set
my $OS;			# automatically set
my $VOB_MOD;	# automatically set
my $CLEARTOOL;	# automatically set
my $MULTITOOL;	# automatically set



# DEBUG SYSTEM VARS
my $LOG_STARTED = $FALSE;
my $LOG_FILENAME;
my $DEBUG_MODE	= 2;			## 0 = doit, 1 = print and doit, 2 = just print


# Master safety switch
my $EXEC_MODE = $TRUE;


####################################################
setOS_Defaults();

#
# The reason behind having the cache file:
# It would be possible to check the actual files themselves for the version string and regenerate as required
# However to allow for a patching mechansim which patches code and updates these files, we should not directly check the version string
# incase we encouter a patched version


my $TEMPLATE   = "scripts/version_files/version_files.template";
my $FILES_LIST = "scripts/version_files/version_files.csv";
my $CACHEFILE  = "version_files.cache";


MAIN:
{
	if ($ARGV[0] eq "-clean")
	{
		print ("Clean Version files\n");
		cleanFiles();
	}
	else
	{
		print ("Creating <component>_version.c files\n");
		createFiles();
	}

}


sub cleanFiles()
{
	my @filesToDelete = loadFile($FILES_LIST);
	unshift (@filesToDelete, ",".$CACHEFILE);		# add cache file to list of items to be deleted

	foreach my $filedef (@filesToDelete)
	{
		my ($ccomp, $fcomp, $outfile) = split(/,/, $filedef);

		if (-e $outfile)
		{
			if (unlink $outfile)
			{
				print ("  Removed $outfile\n");
			}
			else
			{
				print ("  ERROR: Failed to remove $outfile\n");
			}
		      }
		  else
		  {
			print ("  Already gone : $outfile\n");
		}
	}
}


sub createFiles()
{
	my @outputCache;
	my %cache;


	# Are we in a view?
	my $inAView = areInAView();
	
	
	# Get currently used baselines
	my @res = exec_cmd_silent ("$CLEARTOOL catcs");
	my %baselines = extractBaselines(@res);
	

	# Load template file
	my @template = loadFile($TEMPLATE);
	

	# Load cache file, if present
	%cache = loadCacheFile($CACHEFILE);


	# Load list of files to generate
	my @filesToCreate = loadFile($FILES_LIST);
	shift @filesToCreate;		# ignore header line on spreadsheet


	# Loop through files to be generated
	my $noChanges = 0;
	foreach my $filedef (@filesToCreate)
	{
		my ($ccomp, $fcomp, $outfile,$comp_inc) = split(/,/, $filedef);
		my @output;
		my $baseline;

		if (defined ($baselines{$ccomp}))
		{
			# if a baseline has been located for the component, write out the file
			$baseline = $baselines{$ccomp};
		}
		else
		{
			# else write a file with 'UNKNOWN' for the baseline
			# This can also handle case where CC is not available
			# Component may not be in configuration
			$baseline = "UNKNOWN";
		}


		# If the file does not exist, then create.
		# If we are in a view then compare the baseline, and if different then create
		if ((! -f $outfile) || (($baseline ne $cache{$ccomp}) && ($inAView == $TRUE)) )
		{
			# comp + baseline combination not in cache -- so generate file
			@output = mergeTemplate($fcomp, "N/A", $baseline,$comp_inc,@template);
			$noChanges ++;


			# Only attempt to write file if target directory exists
			# So don't attempt to write files for components not in the configuration
			if (-e dirname($outfile))
			{
				if (writeFile($outfile, @output) == $TRUE)
				{
					print ("  Written $outfile\n");
				}
				else
				{
					# Could not write file - so override baseline in cache 
					# to force regeneration (attempt) next time
					$baseline = "COULD_NOT_WRITE";
				}
			}
			else
			{
				# Record in 'version_files.cache' that we don't think it is part of the config
				$baseline = "NOT_PRESENT";
			}
			
		}
		else
		{
			print ("  Skipping $outfile\n");
		}

		# Create new cache file  (won't be written unless there have actually been changes)
		push (@outputCache, "$ccomp,$baseline");
	}


	# Write new cache file if there have been modification
	# (note: this can never happen when not in a view)
	if (($noChanges > 0) && ($inAView == $TRUE))
	{
		writeFile($CACHEFILE, @outputCache);
	}
}


# Are we in a view?  Is clearcase available?
sub areInAView()
{
	my $retval = $FALSE;

	my ($res) = exec_cmd_silent("$CLEARTOOL -ver");
	if ($res =~ /ClearCase/)
	{
		# We have Clearcase -- but are we in a view?
		
		my ($res) = exec_cmd_silent("$CLEARTOOL lsstream -s -cview");	# does not error in base-view -- so OK
		if ($res !~ /cleartool: Error:/)
		{
			$retval = $TRUE;
		}
	}

	return $retval;
}


# Apply tag replacements on template file, and return array with output text
sub mergeTemplate
{
	my ($comp, $cvob, $base, $comp_inc, @template) = @_;

	my @result;
	my $lccomp = $comp_inc || lc ($comp);

	foreach my $line (@template)
	{
		# replace the following tags
		$line =~ s/<COMP>/$comp/g;
		$line =~ s/<LCCOMP>/$lccomp/g;
		$line =~ s/<CVOB>/$cvob/g;		
		$line =~ s/<BASELINE>/$base/g;	

		push (@result, $line);
	}

	return @result;
}


# Extract baseline info from a 'catcs' output
sub extractBaselines(@res)
{
	my (@data) = @_;
	my %results;
	

	foreach my $line (@data)
	{
		if ($line =~ /^element/ && $line !~ /\/LATEST/)
		{
			my ($blank1, $compMash, $base, $writable) = split (/\s+/, $line);
			$compMash =~ s#/vobs##g;
			my ($blank2, $cvob, $comp) = split (/[\\\/]/, $compMash);
			$cvob =~ s/\]//g;

			if (defined ($cvob))
			{
				if ($writable eq "-mkbranch")
				{
					# Read-write component - we can't know a baseline - as it may have been changed
					$results{"$comp"} = "WRITABLE";
				}
				else 
				{
					# Read-only component
					$results{"$comp"} = $base;
				}

				#debugecho ("Found $cvob :: $comp :: ".$results{"$comp"});
			}

		}
	}

	return (%results);
}


# Load file, split into associative array
sub loadCacheFile($file)
{
	my ($cfile) = @_;
	my @inputCachefile;
	my %output;

	if (-e $cfile)
	{
		# Load current known versions
		@inputCachefile = loadFile($cfile);

		foreach my $line (@inputCachefile)
		{
			my ($key, $value) = split (/,/, $line);
			$output{$key} = $value;
		}
	}

	return %output;
}


# Load file into an array
sub loadFile ($fname)
{
	my ($fname) = @_;

	my @filedata;

    open (FILE, $fname) || die("ERROR: Cannot Open File $fname for reading\n");
    my $stream = "FILE";

	while (my $line = <$stream>)
	{
		$line = schomp($line);
		push (@filedata, $line);
	}

	return @filedata;
}


# Write a file from an array
sub writeFile ($fname, @filedata)
{
	my ($fname, @filedata) = @_;
	my $res = $FALSE;

    if (open (FILE, ">$fname"))
    {
		foreach my $line (@filedata)
		{
			print FILE "$line\n";
		}

		$res = $TRUE;
		close(FILE);
	}
	else
	{
		print ("  ERROR: Unable to write to '$fname'\n");
	}

	return $res;
}


# get directory's name
sub dirname ($filename)
{
	my ($filename) = @_;
	my $dir     = $SLASH;
	my $tmpname = $filename;

	$tmpname =~ s#\\#/#g;		# ensure we're working with /
	my $pos = rindex($tmpname, '/');

	if ($pos > 0)
	{
		$dir = substr($filename, 0, $pos+1);
	}

	return $dir;
}

###########################
# Standard Routines
###########################

# excute command and return results as an array
# depending on debugmode - write results to log
sub exec_cmd
{
	my @result;
	my ($cmd) = @_;


	if ($OS eq "Windows")			# Real Perl vs CCperl
	{
		#$cmd =~ s#\\#\\\\#g;		# For 'real' perl on Windows
									# TODO Detect between perl and CCperl
	}
	

	if ($DEBUG_MODE == 0)			# quiet
	{
		@result = `$cmd 2>&1`;
	}
	elsif ($DEBUG_MODE == 1)		# debug
	{
		write_to_log ("EXEC ", "$cmd");
		@result = `$cmd 2>&1`;
	}
	elsif ($DEBUG_MODE == 2)		# extensive debug
	{
		write_to_log ("EXEC ", "$cmd");
		@result = `$cmd 2>&1`;
		write_to_log ("CMD  ", @result);
	}
	
	chomp @result;
		
	return @result;
}


# execute quietly
sub exec_cmd_quiet
{
	my ($line) = @_;
	
	my $old_debug_level;
	my @res;

	$old_debug_level = $DEBUG_MODE;
	$DEBUG_MODE = 1;
	@res = exec_cmd ($line);
	$DEBUG_MODE = $old_debug_level;

	return @res;
}


# execute silent
sub exec_cmd_silent
{
	my ($line) = @_;
	
	my $old_debug_level;
	my @res;

	$old_debug_level = $DEBUG_MODE;
	$DEBUG_MODE = 0;
	@res = exec_cmd ($line);
	$DEBUG_MODE = $old_debug_level;

	return @res;
}


sub o_exec_cmd
{
	my ($cmd) = @_;
	my @res;
	
	if ($EXEC_MODE == $TRUE)
	{
		@res = exec_cmd($cmd);
	} else {
		debugecho ("WOULD EXEC : $cmd");
	}

	return @res;
}

sub o_exec_cmd_quiet
{
	my ($cmd) = @_;
	my @res;
	
	if ($EXEC_MODE == $TRUE)
	{
		@res = exec_cmd_quiet($cmd);
	} else {
		debugecho ("WOULD EXEC : $cmd");
	}

	return @res;
}

sub o_exec_cmd_silent
{
	my ($cmd) = @_;
	my @res;
	
	if ($EXEC_MODE == $TRUE)
	{
		@res = exec_cmd_silent($cmd);
	} else {
		debugecho ("WOULD EXEC : $cmd");
	}

	return @res;
}



# an alias for debug_print
sub debugecho 
{
	my ($line) = @_;
	debug_print ($line);
}


# write to log and STDOUT, depending on DEBUG_MODE
sub debug_print
{
	my ($line) = @_;
	
	#$line = time2iso(time())." : $line";
	write_to_log ("PRINT", $line);
	
}


# write array to STDOUT
sub debug_output_array
{
	my $line;
	my @res = @_;
	
	foreach $line (@res)
	{
		chomp $line;
		printf STDERR ("$line\n");
	}	
}


# write array to STDOUT
sub debug_output_hash
{
	my %res = @_;
	my $key;
	
	foreach $key (sort keys %res)
	{
		printf STDERR ("$key : $res{$key}\n");
	}	
}


# write array to STDOUT
sub debug_output_hash_of_hashes
{
	my %res = @_;
	my $key;
	my $sarray;
	my $shash;
	my $skey;
	
	
	foreach $key (sort keys %res)
	{
		if (ref($res{$key}) eq "HASH")
		{
			printf ("HASH $key:\n");
			$shash  = $res{$key};

			foreach $skey (sort keys %$shash)
			{
				printf ("->\t$skey : $$shash{$skey}\n");
			}
		}
		elsif (ref($res{$key}) eq "ARRAY")
		{
			printf ("ARRAY $key:\n");
			$sarray  = $res{$key};

			foreach $skey (@$sarray)
			{
				printf ("->\t$skey\n");
			}
		}
		elsif (ref($res{$key}) eq "SCALAR")
		{
			printf ("SCALAR $key:\n$res{$key}\n");
		}
		else 
		{
			printf ("UNKNOWN $key:\n".ref($res{$key})." : $res{$key}\n");
		}
	}	
}



sub check_and_create_dir
{
	my ($dirname) = @_;

	#hexDumpStr ($dirname);
	$dirname =~ s/[\\|\/]/$SLASH/g;
	
	if (! -e $dirname) {
		debug_print("Creating directory $dirname");

		if ($OS eq "Windows") {
			exec_cmd ("mkdir -p $dirname");		# 'Real' perl seems to find cygwin commands first
		} else {
			exec_cmd ("mkdir -p $dirname");
		}
		
		if (! -e $dirname) {
			hexDumpStr ($dirname);
			die "Could not create directory $dirname";
		}
	}
}


sub hexDumpStr
{
	my ($str) = @_;
	my @chars;
	my $byte;
	my $ret;
	my $char;

	@chars = split (//, $str);
	$ret = "";

	foreach $char (@chars)
	{
		$byte = ord($char);
		$ret .= sprintf ("%02X ", $byte);
	}

	debugecho ("HEX : $ret");

	return $ret;
}


# write array, or single line to log
# TAG, line/array
sub write_to_log			## assume log_text will be pre-chomped
{
	my $line;
	
	my ($tag, @res) = @_;
	
	foreach $line (@res)
	{
		chomp $line;
		$line = $tag." : ".$line."\n";

		if ($DEBUG_MODE > 0)		# extensive debug
		{
			print STDERR $line;
		}		

		if ($LOG_STARTED == $TRUE)
		{
			open(DAT,">>$LOG_FILENAME") || die("Cannot Open File $LOG_FILENAME for writing");
			print DAT "$line"; 
			close(DAT);			
		}
	}	
}


#  Without a call to this nothing will get written to disk
sub write_to_log_to_disk
{
	my $logfilename;
	my ($logDir, $logName, $message) = @_;
	my $text;

	check_and_create_dir ($logDir);
	
	my ($second, $minute, $hour, $dayOfMonth, $month, $yearOffset, $dayOfWeek, $dayOfYear, $daylightSavings) = localtime();
	$logfilename = sprintf("%s_%d-%02d-%02d.txt", $logName, $yearOffset+1900, $month+1, $dayOfMonth);
	$logfilename = $logDir.$SLASH.$logfilename;
	
	$LOG_FILENAME = $logfilename;
	$LOG_STARTED  = $TRUE;
	

	$text  = "====================================================\n";
	$text .= "Time: ".time2iso(time())."\n\n$message\n\n";

	open(DAT,">>$LOG_FILENAME") || die("Cannot Open File $LOG_FILENAME for writing");
	print DAT "$text\n"; 
	close(DAT);	
}


# Returns text from $input_text cut from $start to $end - where $start/$end are regular expressions
# --or until the end of text is reached
# list_cut ($start, $end, @text)
sub list_cut
{
	my $pos;
	my $exit;
	my $found;
	my $line;
	my ($start, $end, @text) = @_;

	$pos = 0;
	$exit = $FALSE;
	my @outtext;

	# search for start
	$found = $FALSE;
	while ($pos < @text)
	{
		$line = $text[$pos++];
		if ($line =~ /$start/) {
			$found = $TRUE;
			last;
		}
	}

	if ($found == $TRUE)			## if we found string then look for end
	{
		$found = $FALSE;
		while ($pos < @text)
		{
			$line = $text[$pos++];

			if ($line =~ /$end/) {		## last line found -- so exit
				$found = $TRUE;
				last;
			}

			push @outtext, $line;
		}
		
	}
		
	return @outtext;
}


# Extract vobname -- removes all slashes and '/vobs/' stuff
sub getVobName 
{
	my ($vob) = @_;
	$vob = schomp($vob);
	
	if ($vob =~ /@/)
	{	
		$vob =~ /@(.*)/;
		$vob = $1;
	}
	$vob =~ s#/vobs/##g;
	$vob =~ s#[\\|/]##g;
	return $vob;
}

sub getFullVobName 
{
	my ($name) = @_;

	$name = getVobName($name);
	$name = "$VOB_MOD$SLASH$name";

	return $name;
}

sub getTextBeforeVob
{
	my ($str) = @_;
	$str =~ s/\@.*//;
	return $str;
}

sub getStandardName 
{
	my ($str) = @_;
	my $name = getTextBeforeVob($str)."\@".getFullVobName($str);
	return $name;
}

sub getSite()
{	
	my $vob  = getFullVobName("STB_GL_ADMIN");			# STB_GL_ADMIN is available at all sites
	my @res  = exec_cmd_silent("$CLEARTOOL desc vob:$vob");
	my $line = getParameter("replica name:", @res);
	my $site = substr($line, 0, 2);
	return $site;
}



sub setOS_Defaults
{
	# Include OS type in delivery file
	$OS = $ENV{"OS"};
	if (!defined($OS)){
		$OS="";				# remove warnings...
	}
	
	if ($OS =~ /[Ww]indows*/ )
	{	
		$OS       = "Windows";
		$SLASH    = "\\";
		$VOB_MOD  = "";		
		$CLEARTOOL= "cleartool";
		$MULTITOOL= "multitool";
	} else {
		$OS       = "Unix";
		$SLASH    = "/";	
		$VOB_MOD  = "/vobs";
		$CLEARTOOL= "/opt/rational/clearcase/bin/cleartool";
		$MULTITOOL= "/opt/rational/clearcase/bin/multitool";
	}
}


# get rid of \n, \r, and trailing whitespace
sub schomp
{
	my ($line) = @_;
	$line =~ s#\s+$##g;
	return $line;
}



# Extracts parameter from a cleartool command
# e.g. $myVar = getParameter("Type:", @res);
sub getParameter
{
	my ($pattern, @array) = @_;
	my ($line) = grep /$pattern/, @array;

	my ($bl, $res) = split(/$pattern/, $line);
	$res =~ s/^\s+//g;							# space before
	$res = schomp($res);

	return $res;
}






