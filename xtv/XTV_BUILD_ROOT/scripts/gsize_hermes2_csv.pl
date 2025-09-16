# Note: Run with ccperl
# I. Briskman 6-Dec-07 created: takes Hermes map file and  calculates footprint of each component
# I. Briskman 13-Dec-07 added difference option
# T. Harris 13-Dec-07 changed output from plain text table to comma-separated-value (CSV) for Excel use

use strict;
use Switch;
#use Call;

my ($file_name1);
my ($file_name2);

if ($#ARGV+1 > 0)
{
  $file_name1 = $ARGV[0];
}

if ($#ARGV+1 > 1) 
{
  $file_name2 = $ARGV[1];
}

die "Usage: \
  perl sum_size.pl <map_file_name1> - calculates footprint of each component \
  perl sum_size.pl <map_file_name1> <map_file_name2> - calculates DIFF (file2-file1) of footprints for each component\n" 
if !defined($file_name1);

my %components_footprint1;
my %components_footprint2;

&BuildTable($file_name1, \%components_footprint1);
if (defined($file_name2))
{
    &BuildTable($file_name2, \%components_footprint2);
}


if (!defined($file_name2))
{
    print "Print out $file_name1...\n";
    &PrintTable(\%components_footprint1);
}
else
{
    PrintDiffTable(\%components_footprint1,\%components_footprint2);
}

sub BuildTable
{
    my ($file_name, $components_footprint)=@_;    

    open(MAPFILE, $file_name);
    while (my $line = <MAPFILE>)
    {
      if(($line =~ "_debug") || ($line =~ "_nondebug"))
      {
      if ($line =~ /(\w+)\s+\.(\w+)\s+(\w+)/)
      {
          chomp $line;
          #print "$1 $2 $3\n";

          if (!$components_footprint->{$3})
          {
            my @fields = (0, 0, 0, 0);
            $components_footprint->{$3} = [ @fields ];
          }

          switch ($2)
          {
            case "bss" 
              { $components_footprint->{$3}->[0] += hex($1); }
            case "data"
              { $components_footprint->{$3}->[1] += hex($1); }
            case "rodata"
              { $components_footprint->{$3}->[2] += hex($1); }
            case "text"
              { $components_footprint->{$3}->[3] += hex($1); }
          }    
      }
      }
    }
    close MAPFILE;
}

sub PrintTable
{
    my ($components_footprint)=@_;
   
    my @total_per_segment = (0,0,0,0);
    print "\"module name\",\"bss\",\"data\",\"rodata\",\"text\",\"total\"\n";
    foreach my $module (sort keys %$components_footprint)
    {
      my $total = $components_footprint->{$module}->[0] + $components_footprint->{$module}->[1] + $components_footprint->{$module}->[2] + $components_footprint->{$module}->[3];
      printf "\"%s\",\"%7d\",\"%7d\",\"%7d\",\"%7d\",\"%7d\"\n", $module, $components_footprint->{$module}->[0], $components_footprint->{$module}->[1], $components_footprint->{$module}->[2], $components_footprint->{$module}->[3], $total;
      $total_per_segment[0]+=$components_footprint->{$module}[0];
      $total_per_segment[1]+=$components_footprint->{$module}[1];
      $total_per_segment[2]+=$components_footprint->{$module}[2];
      $total_per_segment[3]+=$components_footprint->{$module}[3];
    }
    printf "\"%s\",\"%7d\",\"%7d\",\"%7d\",\"%7d\",\"%7d\"\n" ,"total", $total_per_segment[0], $total_per_segment[1], $total_per_segment[2], $total_per_segment[3],($total_per_segment[0]+$total_per_segment[1]+$total_per_segment[2]+$total_per_segment[3]);
    print "\n";
}

sub PrintDiffTable
{
    my ($comp_fp1, $comp_fp2)=@_;
    my ($diff1,$diff2,$diff3,$diff4);
    my @total_per_segment = (0,0,0,0);

    print "\"module name\",\"bss\",\"data\",\"rodata\",\"text\",\"total\"\n";
    foreach my $module (sort keys %$comp_fp2)
    {
      if (!$comp_fp1->{$module})
      {
        my @fields = (0, 0, 0, 0);
        $comp_fp1->{$module} = [@fields];
      }

      $diff1 = $comp_fp2->{$module}->[0] - $comp_fp1->{$module}->[0];
      #print "$module:$diff1 = $comp_fp2->{$module}->[0] - $comp_fp1->{$module}->[0]\n";
      
      $diff2 = $comp_fp2->{$module}->[1] - $comp_fp1->{$module}->[1];
      #print "$module:$diff2 = $comp_fp2->{$module}->[1] - $comp_fp1->{$module}->[1]\n";
      
      $diff3 = $comp_fp2->{$module}->[2] - $comp_fp1->{$module}->[2];
      #print "$module:$diff3 = $comp_fp2->{$module}->[2] - $comp_fp1->{$module}->[2]\n";
      
      $diff4 = $comp_fp2->{$module}->[3] - $comp_fp1->{$module}->[3];
      #print "$module:$diff4 = $comp_fp2->{$module}->[3] - $comp_fp1->{$module}->[3]\n";

      my $total = $diff1+$diff2+$diff3+$diff4;
      printf "\"%s\",\"%7d\",\"%7d\",\"%7d\",\"%7d\",\"%7d\"\n", 
             $module, 
             $diff1,
             $diff2,
             $diff3,
             $diff4,
             $total;
      $total_per_segment[0]+=$diff1;
      $total_per_segment[1]+=$diff2;
      $total_per_segment[2]+=$diff3;
      $total_per_segment[3]+=$diff4;
    }
    printf "\"%s\",\"%7d\",\"%7d\",\"%7d\",\"%7d\",\"%7d\"\n" ,"total", $total_per_segment[0], $total_per_segment[1], $total_per_segment[2], $total_per_segment[3],($total_per_segment[0]+$total_per_segment[1]+$total_per_segment[2]+$total_per_segment[3]);
    print "\n";
}
