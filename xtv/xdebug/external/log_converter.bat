@rem= 'PERL for Windows NT -- ccperl must be in search path
@ccperl %0 %1 %2 %3 %4 %5 %6 %7 %8 %9
@goto endofperl
@rem= ';
@rem =""; # avoid "main::rem" used only once


#REM Original File by Olga Bondurchek, Itzhak Briskman, and Michael Rochkind
#REM Maintained and modified by Mike Miller

###########################################
# Begin of Perl section

#!/usr/bin/perl -w

# ************************* Functions declarations *************************
sub get_params;
sub replace_hex;
sub get_strings;
sub load_globals;
# ************************* Global variables *************************
# In order to support the DLL, none of the global variables are initialized here; all initializations are in load_globals

my %strings;
my %locations;
my @levels = ();
my $logfile ="";

# Initializations
get_strings;
load_globals;

($logfile) = shift @ARGV;

if (defined ($logfile) )
{
	open(SOURCE_LOG, "$logfile") or die "Cannot open $logfile file: $!\n";
	open(DEST_LOG, ">$logfile.full") or die "Cannot open $logfile.full file: $!\n";


	print "Converting $logfile to $logfile.full\n";

	while (my $line = <SOURCE_LOG>)
	{
		my $result = &LogConverter($line);
		print DEST_LOG "$result\n";
	}  
	print "Convertion Complete!\n";

	close(SOURCE_LOG);
	close(DEST_LOG);
}
else 
{
# We had a parameter given, but it wasn't a filename

	while (my $line = <STDIN>)
	{
		my $result=&LogConverter($line);
		chomp($result);
		print "$result\n";
	}
}
exit(0);

# ***************************** Functions *****************************

sub LogConverter()
{
	my $line=shift;
	my $result_string;
	if(defined($line))
	{
		# A full string with a header and parameters
		if ($line =~ /^(\d+)\^(\d+)\!(\d+)\-([[:alnum:]_]+)\>(\d+)\,(\d+):(.*)/ && (my $s = $strings{$5 . "," . $6}))
		{
			my $s1;
			my @my_args = split "&", $7;
			my $count = ($s =~ tr/%//);
			my $count2 = $#my_args + 1;
			# If the number of format strings is not equal to the number of arguments (and they're not both 0)
			if ($count != ($#my_args + 1) && (!((count == 0) && ($#my_args == 0))))
			{
				$s1 = "$7";
			}
			else
			{
				&replace_hex($s, \@my_args);
				$s =~ s/%c/%s/g;
				foreach my $arg (@my_args)
				{
					$arg = $1 if ($arg =~ /^([\d]+)l/)
				}
				$s1 = sprintf($s, @my_args);
			}

			my $level = $levels[$3];
			my $comp = $4;

			my $loc = $locations{$5 . "," . $6};
			$loc = "" if !defined($loc);

			chomp($s1);
			if ($comp eq "OCP")
			{
				$result_string = sprintf("%-4s ^%-8s !%-3s -%-4s %s>%s",$1,$2,$level,$comp,$loc,$s1);
			}
			elsif ($loc eq "")
			{
				$result_string = sprintf("%-4s ^%-8s !%-3s -%-4s >%s",$1,$2,$level,$comp,$s1);
			}
			else
			{
				$result_string = sprintf("%-4s ^%-8s !%-3s -%-4s <%s>%s",$1,$2,$level,$comp,$loc,$s1);
			}
		}
		# Just a header with no parameters (a RAW message)
		elsif ($line =~ /^(\d+)\,(\d+):(.*)/ && (my $s = $strings{$1 . "," . $2}))
		{
			my $s1;
			my @my_args = split "&", $3;
			my $count = ($s =~ tr/%//);
			my $count2 = $#my_args + 1;
			# If the number of format strings is not equal to the number of arguments (and they're not both 0)
			if ($count != ($#my_args + 1) && (!((count == 0) && ($#my_args == 0))))
			{
				$s1 = "$3";
			}
			else
			{
				&replace_hex($s, \@my_args);
				$s =~ s/%c/%s/g;
				foreach my $arg (@my_args)
				{
					$arg = $1 if ($arg =~ /^([\d]+)l/)
				}
				$s1 = sprintf($s, @my_args);
			}

			my $loc = $locations{$1 . "," . $2};
			$loc = "" if !defined($loc);

			$result_string = sprintf("%s",$s1);
		}
		# Compressed header with a string (either uncompressed string, or no parameters)
		elsif ($line =~ /^(\d+)\^(\d+)\!(\d+)\-([[:alnum:]_]+)\>(.*)/)
		{
			my $level = $levels[$3];
			my $comp = $4;
			$result_string = sprintf("%-4s ^%-8s !%-3s -%-4s >%s",$1,$2,$level,$comp,$5);

		}
		else
		{
			$result_string=$line;
		}
		chomp($result_string);
		$result_string .= "\n";

		return $result_string;	
	}
}

sub get_strings
{
	open(STRINGS, "w:\\build_artifacts\\compressed_strmap.txt") or die "Cannot open compressed_mapstr.txt file: $!\n";
	my $index = "";

	while (my $s = <STRINGS>)
	{
		if ($s =~ /^[^\d]/)   # continuation of a previous string
		{
			$strings{$index} .= $s;
			next;
		}

		$s =~ /([^:]+):(.*)/s;
		my ($location, $str) = ($1, $2);
		my @locs = split ", ", $location;
		$str =~ s/\\n//g;
		$str =~ s/\\r//g;
		$str =~ s/\\t/\t/g;
		$index = $locs[0] . "," . $locs[4];
		$strings{$index} = $str;
		$locs[5] = "" if (!defined($locs[5]));
# OCP is not quite LQQ-350 Compliant
		if ($s =~ /OCP_LOG/)
		{
			$locations{$index} = "$locs[3]: $locs[5]";
		} 
		else 
		{
			$locations{$index} = "";
			if (defined($locs[3]) && $locs[3] ne "")
			{
				$locations{$index} .= "F:" . $locs[3] . " ";
			}
			else
# We might not have a file if it was declared in a common file, but we always know the filename...
			{
				$locations{$index} .= "F:" . $locs[1] . " ";
			}

			if (defined($locs[5]) && $locs[5] ne "")
			{
				$locations{$index} .= " P:" . $locs[5];
			}

			$locations{$index} .= "L:" . $locs[4];

		}
	}
	close(STRINGS);
}

#----------------------------------------------------------------------
sub replace_hex
{
	my ($str, $list) = @_;
	my @strings = split /\%/, $str;
	shift @strings if ($strings[0] ne "");
	my $i = 0;
	foreach my $s (@strings)
	{
		if ($s =~ /^[\d]*x/i)
		{
			$list->[$i] =~ s/\s//g;
			$list->[$i] = hex($list->[$i]);
		}
		$i++;
	}
}

# We need this since the DLL doesn't load the globals.. ~sigh~
sub load_globals
{
	@levels = qw/ FTL ERR WRN CTN MIL LOW HI OLD MSG API EVN UD0 UD1 UD2 UD3 UD4 /;
}

# End of Perl section

__END__
:endofperl
