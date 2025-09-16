# No hashbang here... we always call it with ccperl

#REM 'PERL for Windows NT -- ccperl must be in search path
#REM ccperl is included with ClearCase
#REM Original File by Olga Bondurchek, Itzhak Briskman, and Michael Rochkind
#REM Maintained and modified by Mike Miller

use strict;

sub strip_text;
sub parse_log_entry;

my ($filename, $new_filename, $outdir) = @ARGV;

my $file_no_name = $outdir . "/compressed_file_no.txt";
my $file_no = `cat $file_no_name`;
my $filemap_name = $outdir . "/compressed_file_map.txt";
my $mapfile = $outdir . "/compressed_strmap.txt";

$file_no = $file_no + 1;
`echo $file_no > $file_no_name`;
`echo $file_no $filename >> $filemap_name`;

open(SOURCE, $filename) or die "Cannot open source file $filename: $!\n";
open(DEST, ">$new_filename") or die "Cannot open destination file >$new_filename: $!\n";
open(STRINGS, ">>$mapfile") or die "Cannot open string map file: $!\n";

my @log_patterns = qw / XDEBUG_TRACE1 XDEBUG_TRACE2 XDEBUG_TRACE3 XDEBUG_FLD_LOG XDEBUG_LAB_LOG XDBG_Printf MetaUtlPrintf OCP_LOG XDEBUG_MILESTONE XDEBUG_LOW_REPORT XDEBUG_HIGH_REPORT XDEBUG_API XDEBUG_MSG XDEBUG_EVENT /;

my %ocp_comp = ( "TRACE_TREC"       => "TREC",
                 "TRACE_PLAY"       => "PLAY",
                 "TRACE_PVP"        => "PVP",
                 "TRACE_CQUEUE"     => "CQUEUE",
                 "TRACE_LOCPARSER"  => "LOCPARSER",
                 "TRACE_SEMS"       => "SEMS",
                 "TRACE_EMH"        => "EMH",
                 "TRACE_EMA"        => "EMA",
                 "TRACE_LEDDRV"     => "LEDDRV",
                 "TRACE_XSIMAN"     => "XSIMAN",
                 "TRACE_OCP"        => "OCP",
                 "TRACE_CORE11FUNC" => "CORE11",
                 "TRACE_OCPES"      => "SUBTTL",
                 "TRACE_PIPEMAN"    => "PIPEMAN",
                 "TRACE_UTILS"      => "UTILS" );


my $i = 0;
my $func_name = "";
my $file_short_name = "";
my $in_log_pattern = 0;
my $log_entry = "";
my $current_pattern = "";
LINE: while (my $line = <SOURCE>)
{
  $i++;

  # skip comments
  if ($line =~ /\s*\/\//)
  {
    print DEST $line;
    next LINE;
  }

  if ($in_log_pattern)
  {
      $log_entry .= $line;
      if ($line =~ /\).*;/)
      {
        parse_log_entry($log_entry, $current_pattern);
        $in_log_pattern = 0;
        $log_entry = "";
        $current_pattern = "";
      }
      next LINE;
  }

  foreach my $log_pattern (@log_patterns)
  {
    if ($line =~ /.*$log_pattern\_?[[:digit:]]*[[:space:]]*\(/)
    {
      # one-liner
      if ($line =~ /.*$log_pattern\_?[[:digit:]]*[[:space:]]*\(.*\"\s*,.*\)/ || $line =~ /.*$log_pattern\_?[[:digit:]]*[[:space:]]*\(.*\"\s*\)/)
      {
        parse_log_entry($line, $log_pattern);
        next LINE;
      }

      $log_entry .= $line;
      $current_pattern = $log_pattern;
      $in_log_pattern = 1;
      next LINE;
    }
  }

	# OCP Function declaration
  if ($line =~ /(.*OCP_FUNC_NAME\(\")(.*)(\"\).*)/)
  {
    $func_name = $2;
  }

  # OCP file  name
	if ($line =~ /.*COMPONENT_TYPE\((.*)\)/)
  {
      $file_short_name = $1;
  }

	# Legacy XDebug Function declaration
	if ($line =~ /(.*XDEBUG_DEFINE_FUNC_INFO\(\")(.*)(\"\).*)/)
  {
      $func_name = $2;
  }
	if ($line =~ /(.*XDEBUG_DEFINE_FUNC_INFO_N\(\")(.*)(\"\).*)/)
  {
      $func_name = $2;
  }

	# XDebug NG Function declaration
	if ($line =~ /(.*XDEBUG_DEFINE_FUNC\()(.*)(\).*)/)
  {
      $func_name = $2;
  }
	
  # Legacy XDebug file name
	if ($line =~ /XDEBUG_DEFINE_FILE_INFO.*\"(.*)\"/)
  {
      $file_short_name = $1;
  }

	# New XDebug file name
  if ($line =~ /\#define[ \t]+_FILE_NAME_[ \t].*\"(.*)\"/)
  {
      $file_short_name = $1;
  }

  # Legacy XDebug file name
	if ($line =~ /XDEBUG_DEFINE_FILE.*\"(.*)\"/)
  {
      $file_short_name = $1;
  }



  print DEST $line;
}

close(SOURCE);
close(DEST);

exit(0);

#----------------------------------------------------------------------
sub strip_text
{
  my $full_string = shift @_;
  my $short_string = "";
#  print "BEGIN: $full_string\n";
  while ($full_string =~ /%(\W*\w+)(.*)$/)
  {
    $full_string = $2;
    $short_string .= "%$1&";
#    print "FS: $full_string\n";
#    print "$1\n";
#    print "SS: $short_string\n";
  }
  $short_string =~ s/\&$//s;
#  print "FINAL: $short_string\n";
  return $short_string;
}

#----------------------------------------------------------------------
sub parse_log_entry
{
  my ($log_entry, $log_pattern) = @_;

  # No pattern string - nothing to parse
  if (!($log_entry =~ /\"/))
  {
    print DEST $log_entry;
    return;
  }

  my $string_pattern = "";

  my @parts = split "\"", $log_entry;
  my $first = shift @parts;

  # extract pattern string
  my $p1;
  while (my $part = shift @parts)
  {
    # part ends with '\', which means there was a \" inside pattern string - add to pattern string
    if ($part =~ /\\$/)
    {
      $string_pattern .= "\"" . $part;
    }
    # , or ) - string pattern
    elsif ($parts[0] =~ /^(\s*,)/ || $parts[0] =~ /^(\s*\))/)
    {
      $string_pattern .= $part;
      last;
    }
    # string pattern is longer than one line - just glue the parts
    elsif (($p1 = shift @parts) && defined($p1) && $p1 =~ /^\s*$/s)
    {
      $string_pattern .= $part;
    }
  }

  my $third = join "\"", @parts;

  my $comp_name;
  if ($log_pattern eq "OCP_LOG")
  {
    $comp_name = $ocp_comp{$file_short_name};
  }
  else
  {
    $comp_name = $file_short_name;
  }

  print STRINGS "$file_no, $filename, $log_pattern, $comp_name, $i, $func_name: $string_pattern\n" ;
  my $short_string = &strip_text($string_pattern);
  print DEST "$first\"$file_no,$i:$short_string\"$third";

}


