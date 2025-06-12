#!/usr/bin/perl -w
#parseUserAgentForMemoryStats.pl
#•	Process all 4 expected USER AGENT files
#•	Produce CSV files as output using the following column formats below
#•	UserAgentPerProcess.csv:TBD (including header row)
#•	UserAgentPerComponent.csv:TBD (including header row)
#
# Usage:
#        parseUserAgentForMemoryStats.pl <component_map_csv> <path_to_user_agent_files> <path_to_output_files>
#
# Where:
#        component_map_csv = location of the component to memory pool map
#        path_to_user_agent_files = path to search for relevant CSV files
#        path_to_output_files = where to generate the CSV files
#

use File::Find;
use File::Basename;
use File::Copy;

use File::Find;
use File::Basename;
use File::Copy;
use Cwd 'abs_path';
use Cwd 'getcwd';
#use XML::Simple;
use Data::Dumper; 

print "parseUserAgentForMemoryStats.pl version 1.0\n";
my $component_map_csv = shift || die "\$1 component map CSV file";
my $path_to_user_agent_files = shift || die "\$2 must be the root of the path to search for MAP files";
my $path_to_output_files = shift;
my $cwd = getcwd;

if (!defined $path_to_output_files)
{
  $path_to_output_files = $cwd;  
}

print "component map file is $component_map_csv\n";
print "path to USER AGENT files is $path_to_user_agent_files\n";
print "path to OUTPUT files is $path_to_output_files\n";
print "cwd is $cwd\n";

my $mappings = {
"memlog_CAK.csv" => "CA_Process",
"memlog_MWS.csv" => "MW_Process",
"memlog_APP.csv" => "APP_Process",
"memlog_SCD.csv" => "SCD_Process" 
};

my $component_pool_map = {};

open (INFILE, $component_map_csv) or die "Can't open $component_map_csv for input: $!\n";
while(<INFILE>)
{
  chomp;
  my @data = split(/,/);
  if (@data == 2)
  {
    if($data[0] ne "Pool")
    {
      print "Loaded mapping for $data[0] = $data[1]\n";
      $component_pool_map->{$data[0]} = "$data[1]"; 
    }
  } 
}
close INFILE;

my $process_data = {};
my $component_data = {};
my $pool_data = {};


sub callback {

  my $path_and_file = $File::Find::name;
  my $file = basename($File::Find::name);

  if(exists $mappings->{$file})
  {

    print "Processing $file\n";

    open (INFILE, $file)
      or die "Can't open $file for input: $!\n";

    while(<INFILE>)
    {
      chomp;
      my @data = split(/,/);
      if (@data == 5)
      {
        if($data[0] ne "Memory_pool_name")
        {
          # Process Mapping
          defined $process_data->{$mappings->{$file}} or $process_data->{$mappings->{$file}} = {total_size_in_bytes=>0, free_size_in_bytes=>0, max_allocated_in_bytes=>0};
          $process_data->{$mappings->{$file}}->{free_size_in_bytes} = $process_data->{$mappings->{$file}}->{free_size_in_bytes} + $data[1];  
          $process_data->{$mappings->{$file}}->{total_size_in_bytes} = $process_data->{$mappings->{$file}}->{total_size_in_bytes} + $data[2];  
          $process_data->{$mappings->{$file}}->{max_allocated_in_bytes} = $process_data->{$mappings->{$file}}->{max_allocated_in_bytes} + $data[4];

          if (!defined $component_pool_map->{$data[0]})
          {
            print "Unmapped memory pool found $data[0]\n";
            $component_pool_map->{$data[0]}="UNKNOWN";
          }
          # Component Mapping
          defined $component_data->{$component_pool_map->{$data[0]}} or $component_data->{$component_pool_map->{$data[0]}} = {total_size_in_bytes=>0, free_size_in_bytes=>0, max_allocated_in_bytes=>0};
          $component_data->{$component_pool_map->{$data[0]}}->{free_size_in_bytes} = $component_data->{$component_pool_map->{$data[0]}}->{free_size_in_bytes} + $data[1]; 
          $component_data->{$component_pool_map->{$data[0]}}->{total_size_in_bytes} = $component_data->{$component_pool_map->{$data[0]}}->{total_size_in_bytes} + $data[2]; 
          $component_data->{$component_pool_map->{$data[0]}}->{max_allocated_in_bytes} = $component_data->{$component_pool_map->{$data[0]}}->{max_allocated_in_bytes} + $data[4];

          # By Pool Name
          defined $pool_data->{$data[0]} or $pool_data->{$data[0]} = {free_size_in_bytes=>0, total_size_in_bytes=>0, block_header_size_in_bytes=>0, max_allocated_in_bytes=>0};
          $pool_data->{$data[0]}->{free_size_in_bytes} = $pool_data->{$data[0]}->{free_size_in_bytes} + $data[1];  
          $pool_data->{$data[0]}->{total_size_in_bytes} = $pool_data->{$data[0]}->{total_size_in_bytes} + $data[2];  
          $pool_data->{$data[0]}->{block_header_size_in_bytes} = $pool_data->{$data[0]}->{block_header_size_in_bytes} + $data[3];  
          $pool_data->{$data[0]}->{max_allocated_in_bytes} = $pool_data->{$data[0]}->{max_allocated_in_bytes} + $data[4];
          
        }
      }
    }
    close INFILE;
  }
}

find( \&callback, $path_to_user_agent_files);

open (OUTFILE, ">$path_to_output_files/UserAgentPerProcess.csv") or die "Can't open UserAgentPerProcess.csv for input: $!\n";
print OUTFILE "Process, Free, Total, Max Allocated\n";
foreach $process (keys %$process_data)
{
  print OUTFILE $process;
  print OUTFILE ",";
  print OUTFILE $process_data->{$process}->{free_size_in_bytes};
  print OUTFILE ",";
  print OUTFILE $process_data->{$process}->{total_size_in_bytes};
  print OUTFILE ",";
  print OUTFILE $process_data->{$process}->{max_allocated_in_bytes};
  print OUTFILE ",\n";
  
}
close OUTFILE;

open (OUTFILE, ">$path_to_output_files/UserAgentPerComponent.csv") or die "Can't open UserAgentPerComponent.csv for input: $!\n";
print OUTFILE "Component, Free, Total, Max Allocated\n";
foreach $component (keys %$component_data)
{
  print OUTFILE $component;
  print OUTFILE ",";
  print OUTFILE $component_data->{$component}->{free_size_in_bytes};
  print OUTFILE ",";
  print OUTFILE $component_data->{$component}->{total_size_in_bytes};
  print OUTFILE ",";
  print OUTFILE $component_data->{$component}->{max_allocated_in_bytes};
  print OUTFILE ",\n";

}
close OUTFILE;

open (OUTFILE, ">$path_to_output_files/UserAgentPerPool.csv") or die "Can't open UserAgentPerPool.csv for input: $!\n";
print OUTFILE "Pool Name, Free, Total, Block Header, Max Allocated\n";
foreach $pool (keys %$pool_data)
{
  print OUTFILE $pool;
  print OUTFILE ",";
  print OUTFILE $pool_data->{$pool}->{free_size_in_bytes};
  print OUTFILE ",";
  print OUTFILE $pool_data->{$pool}->{total_size_in_bytes};
  print OUTFILE ",";
  print OUTFILE $pool_data->{$pool}->{block_header_size_in_bytes};
  print OUTFILE ",";
  print OUTFILE $pool_data->{$pool}->{max_allocated_in_bytes};
  print OUTFILE ",\n";

}
close OUTFILE;

exit;
