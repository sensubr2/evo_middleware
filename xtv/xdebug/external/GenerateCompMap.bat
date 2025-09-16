@rem= 'PERL for Windows NT -- ccperl must be in search path
@echo off
ccperl %0 %1 %2 %3 %4 %5 %6 %7 %8 %9
goto endofperl
@rem ';

##############################
# Begining of the Perl section

#!/usr/bin/perl -w

# ************************* Global variables *************************
my $infile;
my $outfile;

# ********************************** MAIN **********************************
if (@ARGV==2)
{
	# The first argument is the input .h file; the second is the output directory 
	($infile) = shift @ARGV;
	($outdir) = shift @ARGV;
	$outfile = $outdir . "/compressed_compmap.txt";
	if (($infile) =~ /.+\.h$/)
	{
		open(SOURCE, "$infile") or die "Cannot open $infile input file: $!\n";
		open(DEST, ">$outfile") or die "Cannot open $outfile output file: $!\n";
		print "Reading from $infile, writing to $outfile\n";
		my $enabled = 0;
		while (my $s = <SOURCE>)
		{
			if ($s =~ /START_GROUPS/) {
				$enabled = 1;
				next;
			}
			if ($s =~ /END_GROUPS/) {
				$enabled = 0;
				next;
			}	
			# Filter out everything that's not an XDEBUG_G_<whatever> followed by a number
			if (( $enabled == 1) && ($s =~ /^[ \t]*\#define[ \t]+XDEBUG_G_([_A-Za-z0-9]+)[ \t]+[0-9]+/)) {
				print DEST "$1\n"; 
			}
		}

		close(SOURCE);
		close(DEST);
		exit(0);
	}
}
print "Error in filenames! The first parameter must be an .h file (xdebug_external.h), and the second must be a compmap.txt output file\n";
exit(1);

# End of Perl section

__END__
:endofperl
