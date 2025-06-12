#!/usr/bin/perl

use warnings;
use strict;
use File::Find;
use File::Basename;

my($inputcsv)=$ARGV[0];
my($component_src)=$ARGV[1];
my($platform)=$ARGV[2];
my ($component)=$ARGV[3];

my @path = split /[\/\\]/,$component_src;
my $workdir=dirname($inputcsv);

$inputcsv = $component."_compiler_warnings_in_".$platform."-release.csv";

my $fusioncsv="FUSION_compiler_warnings_in_".$platform."-release.csv";
my $legacycsv="LEGACY_compiler_warnings_in_".$platform."-release.csv";

my %legacyfiles;
if (-e $component_src."/../build/legacy_src_files.txt")
{
    open (my $fusionout,">",$fusioncsv) or die ("ERROR: $!");
    open (my $legacyout,">",$legacycsv) or die ("ERROR: $!");
    open (my $legacyfilelist,"<",$component_src."/../build/legacy_src_files.txt") or die ("ERROR: $!");

    while(my $line =<$legacyfilelist>)
    {
        $line =~ s/\r\n/\n/g;
        chomp($line);
        $legacyfiles{$line} = 1;
        print "#$line#\n";
    }

    print $fusionout "sequence,type,file,line,severity,errorid, description\n";
    print $legacyout "sequence,type,file,line,severity,errorid, description\n";

    open (my $fh,"<",$inputcsv) or die ("ERROR: $!\nERROR: file not found: $inputcsv\n");
    my $fusionindex=0;
    my $fusioncountsrc=0;
    my $fusioncounttest=0;
    my $legacyindex=0;
    my $legacycountsrc=0;
    my $legacycounttest=0;

    while (my $line = <$fh>)
    {
        chomp $line;

        if ($line =~ /^\d/)
        {
            $line =~ /^\d+,(.+?),(.+?),(.+)/;
            my $type = $1;
            my $fullpath = $2;
            my $restofline = $3;

            my $filename = $fullpath;
            $filename =~ s/.*\///;

            if (exists $legacyfiles{$filename})
            {
                $legacyindex++;
                if ($type =~ /src/)
                {
                    $legacycountsrc++;
                }
                else
                {
                    $legacycounttest++;
                }					
                print $legacyout $legacyindex.",".$type.",".$fullpath.",".$restofline."\n";
            }
            else
            {
                $fusionindex++;
                if ($type =~ /src/)
                {
                    $fusioncountsrc++;
                }
                else
                {
                    $fusioncounttest++;
                }	
                print $fusionout $fusionindex.",".$type.",".$fullpath.",".$restofline."\n";
            }
        }
    }

    print "compiler_warning_count_src: $fusioncountsrc\n";
    print "compiler_warning_count_test: $fusioncounttest\n";
    print "legacy_compiler_warning_count_src: $legacycountsrc\n";
    print "legacy_compiler_warning_count_test: $legacycounttest\n";

    open (my $statsin,"<",$workdir."/warning_count.txt") or die ("ERROR: $!");
    my $total=0;
    my $src=0;
    my $test=0;
    while (my $line2 = <$statsin>)
    {
        if ($line2 =~ /compiler_warning_count:/)
        {
            $line2 =~/compiler_warning_count:\s+(\d+)/;
            $total=$1;
        }
        if ($line2 =~ /compiler_warning_count_src/)
        {
            $line2 =~/compiler_warning_count_src:\s+(\d+)/;
            $src=$1;
        }
        if ($line2 =~ /compiler_warning_count_test/)
        {
            $line2 =~/compiler_warning_count_test:\s+(\d+)/;
            $test=$1;
        }
    }
    close $statsin;

    open (my $statsout,">",$workdir."/warning_count.txt") or die ("ERROR: $!");
    print $statsout "compiler_warning_count: $total\n";
    print $statsout "compiler_warning_count_src: $fusioncountsrc\n";
    print $statsout "compiler_warning_count_test: $fusioncounttest\n";
    print $statsout "legacy_compiler_warning_count_src: $legacycountsrc\n";
    print $statsout "legacy_compiler_warning_count_test: $legacycounttest\n";


}
