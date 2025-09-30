#!/usr/bin/perl

=comments
	This script reads the current release version number for Netfront from console,
	and writes this in the file eblversion.h on the first line matching this format
	'#define NETFRONT_EBL_RELEASE_VERSION	SLIM_T("01.00.00")'
	It also updates the first matching line with the current date.
	'#define NETFRONT_EBL_RELEASE_DATE		SLIM_T("01.01.2008")'
	It searches for eblversion.h on the given path or in the current folder.
	
=usage
	netfront_libver.pl [eblversion_h_path]

=cut


## main
$path = $ARGV[0];
$path = "." unless $path;

$f = "$path/eblversion.h";
$f_out = "$f.out";

print "Netfront Release Version Number update script started with $f\n\n";

## open the input and output file
open(F, $f) || die("Could not open $f file!");
open(FOUT, ">$f_out") || die("Could not open $f_out file!");

$rls_ver_line_found = 0;
$rls_date_line_found = 0;

## read every line of the input file, parse it and write it to the output file
while ($line = <F>) {
	# test each line if matches the release version pattern
	if ($line =~ /\#define NETFRONT_EBL_RELEASE_VERSION/) {
		print "NETFRONT_EBL_RELEASE_VERSION line found\n";
		do {
			print "Please input the Netfront release version number in this format major.minor.bild (MM.mm.bb) : ";
			$version = <STDIN>;
			chop($version);
			# check if it fits the pattern [x]x.[x]x.[x]x
			if (($version =~ /([0-9]+)\.([0-9]+)\.([0-9]+)/) && (length($1)<=2) && (length($2)<=2) && (length($3)<=2)) {
				$rls_ver_line_found = 1;
			} else {
				print "\n\nERROR: Wrong release version number format !!!\n\n";
			}
		}
		while(0 == $rls_ver_line_found);
		
		if ($version =~ /([0-9]+)\.([0-9]+)\.([0-9]+)/) {
			$version = sprintf("%02d.%02d.%02d", $1, $2, $3);
		}
		$line = '#define NETFRONT_EBL_RELEASE_VERSION	SLIM_T("' . $version  . '")' . "\n";
		print "$line\n";
	} else {
		if ($line =~ /\#define NETFRONT_EBL_RELEASE_DATE/) {
			print "NETFRONT_EBL_RELEASE_DATE line found\n";	
			($sec,$min,$hour,$mday,$mon,$year,$wday,$yday,$isdst)=localtime(time);
			$year = $year + 1900;
			$mon = $mon + 1;
			$date = sprintf("%02d/%02d/%04d", $mday, $mon, $year);
			$line = '#define NETFRONT_EBL_RELEASE_DATE	SLIM_T("' . $date . '")' . "\n";
			print "$line\n";
			$rls_date_line_found = 1;
		}
	}
	print FOUT $line;
} 

close(FOUT);
close(F);

if (0 == $rls_ver_line_found) {
	print "Netfront Release Version Number update FAILED !!! \n";
	print "Netfront Release Version Number found NO VERSION NUMBER LINE in $f.\n";
} elsif (0 == $rls_date_line_found) {
	print "Netfront Release Version Number update FAILED !!! \n";
	print "Netfront Release Version Number found NO VERSION DATE LINE in $f.\n";
} else {
	use File::Copy;
	#delete any eblversion.h.old file
	print "Deleting any existent $f.old \n";
	unlink("$f.old");
	print "Renaming " . $f . ' to ' . "$f.old" . " \n";
	move($f, "$f.old");
	print "Copying " . $f_out .' to ' . $f. " \n";
	copy($f_out, $f);
	#print "Deleting " . $f_out . " \n";
	#unlink($f_out);

	# check in the new eblversion.h file
	print "Commiting " . $f . " into subversion repository \n";
	$result = system('svn -m "[NF352] Updated version number header file" ci ./eblversion.h');

	print "\nNetfront Release Version Number update SUCCESSFUL.\n";
}
