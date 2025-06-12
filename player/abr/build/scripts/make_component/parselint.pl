#!/usr/bin/perl

use File::Find;
use File::Basename;
use File::Copy;

my($lint_dir)=$ARGV[0];
my($component_src)=$ARGV[1];

my($lint_count_src)=0;
my($misra_count_src)=0;
my($lint_count_test)=0;
my($misra_count_test)=0;
my($misra_count_legacy)=0;
my($lint_count_legacy)=0;

open(LINTOUT_SRC,"> lint_src.xml");
open(LINTOUT_TEST,"> lint_test.xml");

if (-e $component_src."/../build/legacy_src_files.txt")
{
	open(LINTOUT_LEGACY,"> lint_legacy.xml");
	open(LEGACYIN,"< ".$component_src."/../build/legacy_src_files.txt");
	while(<LEGACYIN>)
	{
		$legacyfile=$_;
		chomp($legacyfile);
		$legacy_array{$legacyfile}=$legacyfile;
	}
	close LEGACYIN;
	
	print LINTOUT_LEGACY '<?xml version="1.0"?>'."\n";
	print LINTOUT_LEGACY '<?xml-stylesheet type="text/xsl" href="res/lint.xsl"?>'."\n";
	print LINTOUT_LEGACY '<nds component="component">'."\n";
}

$component_src =~ /.*[\\\/](.*)[\\\/]build.*/;
my($component_name) = $1;
open(LINTOUT_LINTGREP,"> $lint_dir/lint_commands_in_$component_name.txt");

print LINTOUT_SRC '<?xml version="1.0"?>'."\n";
print LINTOUT_SRC '<?xml-stylesheet type="text/xsl" href="res/lint.xsl"?>'."\n";
print LINTOUT_SRC '<nds component="component">'."\n";

print LINTOUT_TEST '<?xml version="1.0"?>'."\n";
print LINTOUT_TEST '<?xml-stylesheet type="text/xsl" href="res/lint.xsl"?>'."\n";
print LINTOUT_TEST '<nds component="component">'."\n";

find({wanted => \&sourcescan, follow => 1, follow_skip => 2}, "$component_src");
find({wanted => \&testscan, follow => 1, follow_skip => 2}, "$component_src/../test");
find({wanted => \&lintscan, follow => 1, follow_skip => 2}, "$lint_dir");

if (-e $component_src."/../build/legacy_src_files.txt")
{
	find({wanted =>\&legacyscan,follow => 1, follow_skip => 2}, "$lint_dir");	
	print "lint_count_legacy=$lint_count_legacy\n";
	print "misra_count_legacy=$misra_count_legacy\n";	
	if($lint_count_legacy > 0 )
	{
		print LINTOUT_LEGACY '</file>'."\n";
	}
	print LINTOUT_LEGACY '</nds>'."\n";
	close(LINTOUT_LEGACY);
}

buildscan();

print "lint_count_src=$lint_count_src\n";
print "misra_count_src=$misra_count_src\n";
print "lint_count_test=$lint_count_test\n";
print "misra_count_test=$misra_count_test\n";


if( $lint_count_src > 0 )
{
	print LINTOUT_SRC '</file>'."\n";
}
print LINTOUT_SRC '</nds>'."\n";
close(LINTOUT_SRC);

if($lint_count_test > 0 )
{
	print LINTOUT_TEST '</file>'."\n";
}
print LINTOUT_TEST '</nds>'."\n";
close(LINTOUT_TEST);

close(LINTOUT_LINTGREP);


sub sourcescan 
{
   if (/\.c$/)
   {
	$fname = $File::Find::name;
		if ( $fname =~ m/\/test\// )
		{
 	     	$testfiles{$_}=$fname;
		}
		else
		{
 	     	$sourcefiles{$_}=$File::Find::name;
		}
		greplint($_);
   }
  if (/\.h$/)
  {
	greplint($_);
  }
  if (/\.lnt$/)
  {
	copylint($_);
  }
}

sub testscan 
{
   if (/\.c$/)
   {
      $testfiles{$_}=$File::Find::name;
      greplint($_);
   }

  if (/\.h$/)
  {
	greplint($_);
  }  
  if (/\.lnt$/)
  {
	copylint($_);
  }
}

sub buildscan
{
  opendir(BUILD_DIR, "$component_src/../build");
  while($file = readdir BUILD_DIR) 
  {
	if ($file =~ /([^\\\/]*\.lnt)$/) {
	mkdir $lint_dir."/lnt";
	$src_file = $component_src."/../build/$file";
	$dst_file = $lint_dir."/lnt/$component_name--build--$1";
	copy($src_file, $dst_file);
  	}
  }
  closedir(BUILD_DIR);
}

sub greplint
{
	$fname = $File::Find::name;
	$line_no = 0;
	open(LINTIN,"< $_");
      while(<LINTIN>)
      {
	$line_no++;
		if (/(.*?)lint(.*?)/)
		{
			print LINTOUT_LINTGREP $fname.":".$line_no.": ".$_;
		}
	}
	close(LINTIN)
}

sub copylint($_)
{
	$fullname=$File::Find::name;
	$fullname =~ /(.*)[\\\/](.*)[\\\/](.*)[\\\/](.*\.lnt$)/;
	$dst_file = $lint_dir."/lnt/".$2."--".$3."--".$4;
	mkdir $lint_dir."/lnt";
	copy($fullname, $dst_file);  
}


sub lintscan
{
   $lintname = $_;
   $lintpath = $File::Find::name;
   if( $lintname =~ /(.*?)\.lint\.xml/ )
   {
      $sourcename = $1.'.c';
      if( $sourcefiles{$sourcename} || (!$allsourcefiles{$sourcename}))
      {
         open(LINTIN,"< $lintname");
         while(<LINTIN>)
         {
            if( /\<file\ name\=\"(\S+)\"\>/ )
            {
               $thisfile=$1;
            }
            if( /\<issue\ file\=\"(.*?)\".*\/\>/ )
            {
               #$sourcefile = $1;
               $sourcefile = basename($thisfile);
               if( ($sourcefiles{$sourcefile}) && !($legacy_array{$sourcefile}))
               {
                  unless( $sourcefile =~ /^$lastsrcfile$/ )
                  {
                     if( $lastsrcfile )
                     {
                        print LINTOUT_SRC '</file>'."\n";
                     }
                     print LINTOUT_SRC '<file name="'.$sourcefile.'">'."\n";
                     $lastsrcfile = $sourcefile;
                  }
                  print LINTOUT_SRC $_;

                  $lint_count_src++;
         	      if( /\<issue\ file\=.*MISRA.*\/\>/ )
                  {
                     $misra_count_src++;
                  }
               }
            }
         }
      }
	if( $testfiles{$sourcename} || (!$allsourcefiles{$sourcename}))
      {
         open(LINTIN,"< $lintname");
         while(<LINTIN>)
         {
            if( /\<file\ name\=\"(\S+)\"\>/ )
            {
               $thisfile=$1;
            }
            if( /\<issue\ file\=\"(.*?)\".*\/\>/ )
            {
               #$sourcefile = $1;
               $sourcefile = basename($thisfile);
               if( $testfiles{$sourcefile} )
               {
                  unless( $sourcefile =~ /^$lasttestfile$/ )
                  {
                     if( $lasttestfile )
                     {
                        print LINTOUT_TEST '</file>'."\n";
                     }
                     print LINTOUT_TEST '<file name="'.$sourcefile.'">'."\n";
                     $lasttestfile = $sourcefile;
                  }
                  print LINTOUT_TEST $_;

                  $lint_count_test++;
         	      if( /\<issue\ file\=.*MISRA.*\/\>/ )
                  {
                     $misra_count_test++;
                  }
               }
            }
         }
      }

   }
}

sub legacyscan
{
   $lintname = $_;
   $lintpath = $File::Find::name;

   if( $lintname =~ /(.*?)\.lint\.xml/ )
   {
      $sourcename = $1.'.c';
      if( $sourcefiles{$sourcename} || (!$allsourcefiles{$sourcename}))
      {
         open(LINTIN,"< $lintname");
         while(<LINTIN>)
         {
			if( /\<file\ name\=\"(\S+)\"\>/ )
            {
               $thisfile=$1;
            }
            if( /\<issue\ file\=\"(.*?)\".*\/\>/ )
            {
               #$sourcefile = $1;
               $sourcefile = basename($thisfile);
               if($legacy_array{$sourcefile})
               {
				  unless( $sourcefile =~ /^$lastlegacyfile$/ )
                  {
                     if( $lastlegacyfile )
                     {
                        print LINTOUT_LEGACY '</file>'."\n";
                     }
                     print LINTOUT_LEGACY '<file name="'.$sourcefile.'">'."\n";
                     $lastlegacyfile = $sourcefile;
                  }
                  print LINTOUT_LEGACY $_;

                  $lint_count_legacy++;
         	      if( /\<issue\ file\=.*MISRA.*\/\>/ )
                  {
                     $misra_count_legacy++;
                  }
               }
            }
         }
      }
	}
}

