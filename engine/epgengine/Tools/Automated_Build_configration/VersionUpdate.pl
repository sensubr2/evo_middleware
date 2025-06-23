############################################################################################################################
#
# Script Name 				: version_update.pl
# Description 				: The Script for the version automation process.It automates the checkin of the version file  with the updated version number.The version file tempelate is fixed and kep in a specific folder
#
# Name        				: enginebuild  
# Date        				: 
#############################################################################################################################

$ct="\"C:\\Program Files\\Rational\\ClearCase\\bin\\cleartool.exe\"";
$cprompt="\"C:\\Program Files\\Rational\\ClearCase\\bin\\clearprompt.exe\"";
#####################################################
#The version.cfg file contains the information in the below format
# view|component|version_file_path<including the path >|version define|version_file name|
# ####################################################
open(FILE,"c:\\Automated_Build_configration\\Version.cfg") || die "Error:- Cannot open version.cfg file";
#skip the format define in the version.cfg file
$temp=<FILE>;
@version_file=<FILE>;
close(FILE);
#create a temporary for reading the input of verion string
$vesion_str_input ="c:\\Automated_Build_configration\\temp";
foreach $line (@version_file)
{
	chomp($line);
	#read the information from version.cfg in the format view|component|version_file_path<including the path >|version define|version_file name|
	($view_name,$component,$version_file_path,$version_template_str,$version_file,$activity_name)=split(/\|/,$line);
	$output=`$cprompt text -outfile $vesion_str_input -prompt "Enter the version number (format a.b.c) for $component"`;
	if (! -e $vesion_str_input)
	{
		# promt a warning that version file is not changed
		`$cprompt proceed -type warning -default proceed -prompt "Version Change is not done for the $component " -mask abort `;		
	}
	else
	{	
		
		`$ct startview $view_name`;    #start the view.This view is used to checkout/checkin of the version file		
		$view_path ="M:\\"."$view_name"; 
		chdir $view_path or die "unable to change dir for $build_path"; #change the directory to the view
		#open the tempelate of the version file
		open(FILE,"c:\\Automated_Build_configration\\version\\$version_file") || die "Error:- Cannot open template $version_file file";
		@raw_data=<FILE>;		#read the template data
		close(FILE);
		open(FILE2,">>c:\\Automated_Build_configration\\version.c") || die "Error:- Cannot open version.c file";	#open a temporary file
		
		open(FILE,"$vesion_str_input") or die "Cannot read the baseline value from a file:$vesion_str. Baseline cannot be created";
		$version_update_str=<FILE>;
		close(FILE);
		# unlink and delete the file
		`del $vesion_str_input`;
		unlink "$vesion_str_input";
		# removing the leading, trailing spaces and new line char
		$version_update_str=~ s/^\s+//;
		$version_update_str=~ s/\s+$//;			
		$keyword = "update";
		$version_template_str=~ s/$keyword/$version_update_str/g;
		#create a activity for version upate
		#$activity_name="version_upate_"."$version_update_str";	
		#`$ct mkactivity -nset -headline $activity_name -f`;
		
		`$ct setactivity  -view $view_name $activity_name`;		
		#checkout the file for the version update	
		`$ct checkout -c version_change $version_file_path`;	
		#for psclite component the version needs to be appended after the templelate
		if($version_file eq "epgs_ver.h")
		{ 
			print FILE2 "@raw_data";
			print FILE2 "$version_template_str\n";	#append the version after the templetate
		}
		else
		{
			print FILE2 "$version_template_str\n"; #append the version before the templetate
			print FILE2 "@raw_data";		
		}
		`copy c:\\Automated_Build_configration\\version.c $version_file_path /Y`;		
		close(FILE2);
		`del c:\\Automated_Build_configration\\version.c`;
		
		`$ct checkin -c version_change $version_file_path`;
		$keyword = ".";
		$version_update_str=~ s/\./_/g;
		#print "****$version_update_str*****"
		`$ct mkbl -c "Automated baseline" -component $component -full -view $view_name $version_update_str `;
	}
}
open(FILE,"c:\\Automated_Build_configration\\CompositeLable.cfg") || die "Error:- Cannot open version.cfg file";
#skip the format define in the version.cfg file
$temp=<FILE>;
@composite_lable=<FILE>;
close(FILE);
$label ="c:\\Automated_Build_configration\\temp";
foreach $line (@composite_lable)
{
	chomp($line);
	#read the information from version.cfg in the format view|component|
	($view_name,$component)=split(/\|/,$line);	
	$output=`$cprompt text -outfile $label -prompt "Enter the composite  base label(foramt a_b_c) for $component"`;	
	if (! -e $label)
	{
		`$cprompt proceed -type warning -default proceed -prompt "Not creating the baseline for the $component " -mask abort `;
	}
	else
	{
		open(FILE,"$label") or die "Cannot read the baseline value from a file:$vesion_str. Baseline cannot be created";
		$label_str=<FILE>;
		close(FILE);
		# unlink and delete the file
		`del $label`;
		unlink "$label";
		# removing the leading, trailing spaces and new line char
		$label_str=~ s/^\s+//;
		$label_str=~ s/\s+$//;
		#create the composite baseline
		#print "$output = `$ct mkbl -c Automated baseline -component $component -full -view $view_name -nact $label_str `";
		#`$ct mkbl -c "Automated baseline" -component $component -full -view $view_name -nact $label_str `;
		`$ct mkbl -c "Automated baseline" -component $component -full -view $view_name -nact $label_str `;
		
	}
}