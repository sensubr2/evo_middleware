#!/usr/bin/perl

use strict;
use warnings;

#use File::Find;
use File::Basename;

my($csv_path)=$ARGV[0]; #csv filename+path
my($build_path)=$ARGV[1]; #source path
my($component_name)=$ARGV[2]; #component name form t_componentdefinition

my($warning_count_src)=0;
my($warning_count_test)=0;
my($warning_count_all)=0;

my $dir = dirname($csv_path);
my $filename = basename($csv_path);

my @path = split /[\/\\]/,$build_path;# parse by forward or backward slash
my $component=$path[$#path-1];
my $complow=lc($component);

our $dms = 0;
our %sourcefiles;
our %testfiles;


if($component =~ /^integration$/)  # for DMS builds
{
    $component=$path[$#path-4];
    $complow=lc($component);
    $dms = 1;    
	print "component is NOW ".$component."\n";
    find(\&sourcescan, $build_path.'/../');
}
else
{
print "component is ".$component."\n";
print "scan " . $build_path . "/../inc\n";
    find(\&sourcescan, $build_path.'/../inc');
    find(\&sourcescan, $build_path.'/../src');
    find(\&testscan,   $build_path.'/../test');
}

print "component is ".$component."\n";

print "source files: \n";
foreach my $a (keys %sourcefiles)
{
    print ">> '$a' -- '$sourcefiles{$a}' <<\n";
}
print "test files: \n";
foreach my $a (keys %testfiles)
{
    print ">> '$a' -- '$testfiles{$a}' <<\n";
}

open(my $fh,"<",$csv_path) or die ("ERROR: $!");
open(CSVOUT,"> ".$dir."/".$component_name."_".$filename);

my $index=0;
while(my $line = <$fh>)
{
    if($line =~ /^[0-9]+,(.*?),/)
    {

        my $thisfile = $1;
        my $basefile = basename($thisfile);
    	#print $thisfile," == ";
    	# lets remove all the unwanted paths . ..
        $thisfile =~ s/^(.*\.\.\/)//g;
        $thisfile =~ s/^\.\///g;
    	#print $thisfile,"\n";
        
        #print "zz '$thisfile' zz '$basefile' zz '$sourcefiles{$basefile}' zz '$testfiles{$basefile}' zz\n";
        
		if( ($sourcefiles{$basefile}) 
			and ($thisfile =~ /$complow/ or not $thisfile =~ /SYSTEM_BIN/)
			and ($sourcefiles{$basefile} =~ /$thisfile$/)	
		)
        {
            $index++;
            $line =~ s/^\d+,/$index,src,/;
            print CSVOUT $line;
            $warning_count_src++;
        }
        elsif( ($testfiles{$basefile}) 
			and ($thisfile =~ /$complow/ or not $thisfile =~ /SYSTEM_BIN/)
			and ($testfiles{$basefile} =~ /$thisfile$/)	
		)
        {
            $index++;
            $line =~ s/^\d+,/$index,test,/;
            print CSVOUT $line;
            $warning_count_test++;
        }
        $warning_count_all++;
    }
    else
    {
        $line =~ s/sequence,/sequence,type,/;
        print CSVOUT $line;
    }
}

print "index: $index\n";
print "compiler_warning_count: $warning_count_all\n";
print "compiler_warning_count_src: $warning_count_src\n";
print "compiler_warning_count_test: $warning_count_test\n";
print "legacy_compiler_warning_count_src: NULL\n";
print "legacy_compiler_warning_count_test: NULL\n";


sub find
{
    my ($wanted, $dir) = @_;
    my $fname; #fullname
    my $name; #only the file name

    chdir ($dir);

    foreach (`find . -follow -type f`)
    {
        chomp;
        $fname = $_;
        $name = $fname;
        $name =~ s/.*\///;
        &$wanted($name, $fname);
    }
}

sub sourcescan 
{
    my ($name, $fname) = @_;

    if (/\.c$/ || /\.h$/)
    {
        if (( $fname =~ m/\/test\// ) or ($dms==1))
        {
            $testfiles{$name}=$fname;
        }
        else
        {
            $sourcefiles{$name}=$fname;
        }
    }
}

sub testscan 
{
    my ($name, $fname) = @_;

    if (/\.c$/ || /\.h$/)
    {
        $testfiles{$name}=$fname;
    }
}
