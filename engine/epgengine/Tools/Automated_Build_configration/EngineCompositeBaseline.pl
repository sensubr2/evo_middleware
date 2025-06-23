############################################################################################################################
#
# Script Name 				: Component_label.pl
# Description 				: The Script for the version automation process.It automates the checkin of the version file  with the updated version number.The version file tempelate is fixed and kep in a specific folder
#
# Name        				: enginebuild  
# Date        				: 
#############################################################################################################################
$ct="\"C:\\Program Files\\Rational\\ClearCase\\bin\\cleartool.exe\"";
$cprompt="\"C:\\Program Files\\Rational\\ClearCase\\bin\\clearprompt.exe\"";
open(FILE,"c:\\Automated_Build_configration\\CompositeEngineBaseline.cfg") || die "Error:- Cannot open version.cfg file";

$view_name =<FILE>;
chomp($view_name);
$component =<FILE>;
chomp($component);
$temp=<FILE>;
@com_basline_dep=<FILE>;
close(FILE);
$count = 0;
#create a temporary for reading the input of verion string
$baseline_name ="c:\\Automated_Build_configration\\temp";
foreach $row (@com_basline_dep)
{
	chomp($line);	
	($compnent_name)=split(/\|/,$row);
	`$cprompt text -outfile $baseline_name -prompt "Enter the label (foramt a_b_c) for $compnent_name"`;
	if (! -e $baseline_name)
	{
		unlink "$baseline_name";
		`$cprompt proceed -type warning -default proceed -prompt "It is compulsory to enter baseline $component.Exiting the script" -mask abort `;
		exit 1;
	}
	open(FILE,"$baseline_name") or die "Cannot read the baseline value from a file:$vesion_str. Baseline cannot be created";
	$baseline_name_str=<FILE>;
	close(FILE);
	# unlink and delete the file
	`del $baseline_name`;
	unlink "$baseline_name";
	# removing the leading, trailing spaces and new line char
	$baseline_name_str=~ s/^\s+//;
	$baseline_name_str=~ s/\s+$//;
	if($count eq 0)
	{
		$comp_baseline=$baseline_name_str;
		$count=1;
	}
	else
	{
		$comp_baseline="$comp_baseline".","."$baseline_name_str";
	}
}
`$ct startview $view_name`;
 #print "$ct rebase -baseline $comp_baseline -view $view_name -complete";
`$ct rebase -baseline $comp_baseline -view $view_name -complete`;

`$cprompt text -outfile $baseline_name -prompt "Enter the base label for $component"`;
if (! -e $baseline_name)
	{
		unlink "$baseline_name";
		`$cprompt proceed -type warning -default proceed -prompt "It is compulsory to enter baseline $component.Exiting the script" -mask abort `;
		exit 1;
	}
else
{
	open(FILE,"$baseline_name") or die "Cannot read the baseline value from a file:$vesion_str. Baseline cannot be created";
	$baseline_name_str=<FILE>;
	close(FILE);
	# unlink and delete the file
	`del $baseline_name`;
	unlink "$baseline_name";
	# removing the leading, trailing spaces and new line char
	$baseline_name_str=~ s/^\s+//;
	$baseline_name_str=~ s/\s+$//;	
	# " creating baseline with label:$lable \n";
	` $ct mkbl -nc -component $component -view $view_name $baseline_name_str `;
}
	
