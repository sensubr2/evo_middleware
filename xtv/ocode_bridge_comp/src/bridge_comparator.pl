#!/usr/bin/perl -w

# basic template file for perl

#use strict;
#use warnings;
my $InFuncArray = 0;
open FH, "$ARGV[0]" or die "Cannot open $ARGV[0]\n";
open OUT, ">func_table.txt" or die "Cannot open func_table.txt";

while (<FH>)
{
	next unless (/NameTags/ || $InFuncArray );
	next if /^#/;
	next if /^\s*$/;
	s/^\s+//g;
	$InFuncArray++;
	
	if (/(FUNC_TABLE_SIZE|LAST_NAME_TAG)/)
	{
		$InFuncArray = 0 ;
		next;
	}

	print OUT;
}