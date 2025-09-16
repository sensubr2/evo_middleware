#!/usr/bin/perl
use strict;


#Begin of package declarations
use threads;
use threads::shared;
use Net::Telnet;
use Time::HiRes qw(sleep);
use File::Path;
use Switch;

###### End of package declarations ######

########################Modification History ##########################################
# Date	  		By whom					Description
# -------------------------------------------------------------------------------------
# 09/11/2009	 	Kalyanig			Created the file for XAutomation feature(Version 1.0)
# 09/11/2009	 	Snigdhad			Modified for loading box ,crash detection and merging XML Reports
# 13/01/2011      	Kalyanig            		Mapping of testset name to test set number
# 13/01/2011               Snigdhad	                   Added changes needed for CI team.Changes for evolution team
########################Modification History #########################################

####### Begin variable declarations #########
my $PROJ=$ARGV[0];
my $ip=$ARGV[1];
my $test=$ARGV[2]; 
my $serverpath=$ARGV[3]; 
my $imagename=$ARGV[4]; 
my $cireport=$ARGV[5]; 
my $ip2=$ip;
my $dir="C:\/XAPP_LOGS\/None";
my $finish = "\.\.\/libraries\/finish.txt";
my $xmlname = "\.\.\/libraries\/xmlname.txt";
my $listoffxmls	= "\.\.\/libraries\/listoffxmls.txt";
my $crashfile	= "\.\.\/libraries\/crash_recovery.txt";
my $crashscripts	= "\.\.\/libraries\/crashscripts.txt";
my $xmerge = "sh merge_report.sh";	
my $ciscriptrun = "sh CIscript.sh";
my $crash_count=0;
my $thr1;
my $thr2;
my $thr3;
my $finishTests:shared;
my $finishPoll:shared;
my $pscount:shared;
my $testset;
######  End variable declarations #######

$| = 1;

print " The IP is $ip\n";
print " The Test set is $test \n";
switch ($test){
  case("Set_scripts") { $testset = 1; }
  case("XTV_sanity") { $testset = 2; }
  case("MDI_sanity") { $testset = 3; }
  case("RB_sanity")  { $testset = 4; }
  case("ON_scripts") { $testset = 5; }
  case("RB_regression") { $testset = 7; }
  case("MR_basic") { $testset = 8; }
  case("Playback_basic") { $testset = 9; }
  case("New_scripts") { $testset = 10; }
  case("Demo_script") { $testset = 11; }
  case("XPVR_UnitTest") { $testset = 12; }
  case("RecordingTests") { $testset = 13; }
  case("AppendTests") { $testset = 14; }
  case("RCM_regression") { $testset = 15; }
  case("Stress_scripts") { $testset = 16; }
  case("xtv_sanity_singletuner") { $testset = 17; }
  case("ReRunCrashScripts") { $testset = 18; }
  case("ForTest") { $testset = 19; }
  case("Guardtime_Scripts"){$testset = 20; }
  case("XTV_sanity_set1"){$testset = 21; }
  case("XTV_sanity_set2"){$testset = 22; }
  case("XTV_sanity_set3"){$testset = 23; }
  case("XTV_sanity_set4"){$testset = 24; }
  case("XTV_sanity_set5"){$testset = 25; }
  else    { print "NO SCRIPT SET IN THE ARGUMENTS So Exiting...... \n"; 
            exit 0;
          }
  
}
print "The test set number is $testset for $test \n";
print " The $imagename will be loaded from path $serverpath\n";

############ Begin main  ################

print "Entering MAIN\n";
my $fin;
my $ret;
my $line;
my $crashscriptnum;
#Remove temporary file finish.txt from libraries folder
if (-e $finish)
{
	print " $finish exists .. removing it .. !! \n";
	system (" rm $finish");
  	$fin = $?;
	if ( $fin != 0 )
	{ 
	print " $finish not removed successfully\n"; 
  	}
	else
 	{ 
	 print " $finish removed successfully \n";  
	}
} 
else
{
	print " $finish Does Not exist\n";
}
#Remove temporary file xmlname.txt from libraries folder

if (-e $xmlname)
{
 	 print " $xmlname exists .. removing it .. !! \n";
  	system (" rm $xmlname");
 	 $fin = $?;
  	if ( $fin != 0 )
 	 { 
  	  print " $xmlname not removed successfully\n"; 
  	 }
      else
	 { 
	   print " $xmlname removed successfully \n";  
	 }
} 
else
{
	print " $xmlname Does Not exist\n";
}

#Remove temporary file listoffxml.txt from libraries folder

if (-e $listoffxmls)
{
	 print " $listoffxmls exists .. removing it .. !! \n";
	system (" rm $listoffxmls");
	 $fin = $?;
	  if ( $fin != 0 )
	  { 
	    print " $listoffxmls not removed successfully\n"; 
	  }
	 else
	 { 
	   print " $listoffxmls removed successfully \n";  
	 }
	} 
	else
	{
	print "$listoffxmls Does Not exist\n";
}
#Remove temporary file crash_recovey.txt from libraries folder
if (-e $crashfile )
{
	  print " $crashfile exists .. removing it .. !! \n";
	  system (" rm $crashfile");
	  $fin = $?;
	  if ( $fin != 0 )
		  { 
		    print " $crashfile not removed successfully\n"; 
		  }
	 else
		 { 
		   print " $crashfile removed successfully \n";  
		 }
} 
else
{
	print "$crashfile Does Not exist\n";
}
#Remove None directory

if (-d $dir )
{
	  print " $crashfile exists .. removing it .. !! \n";
	  system (" rm -rf $dir");
	  $fin = $?;
	  if ( $fin != 0 )
		  { 
		    print " $dir not removed successfully\n"; 
		  }
	 else
		 { 
		   print " $dir removed successfully \n";  
		 }
} 
else
{
	print "$dir Does Not exist\n";
}

 $ip =~ s/\./\\./g;
if($ARGV[6])
{
build();
}
while(!-e $finish)
{
  print "MAIN::Before calling load()\n";
  rebootbox();
  sleep (120);
  switch($PROJ){
  case "MOR_VIASAT"  {load();}
  case "MOR_DBS"      { load_DBS_BOX();}
  case "MOR_ASTRO"      { load_Astro();}
  case "EVOLUTION_ENPPB6"      { load_Evolution_Enppb6();}
  else                      {print "Not supported by xautomation";exit 0}
  
  }
  print "MAIN::After calling load()\n";
  sleep(10);
  $finishTests = 0;
  $finishPoll = 0;
  $pscount=0;
  sleep(2);
  print "MAIN: Creating launchXapp thread\n";
  $thr3 = threads->new(\&launchXapp);
  print "MAIN: after creating lacnhxapp thread\n";
  print "MAIN:: Before creating runTests Thread1\n";
  $thr1 = threads->new(\&runTests);
  print "MAIN :: After creating Thread1\n";
  print "MAIN:: Before creating crashPoll Thread2\n";
  $thr2 = threads->new(\&crashPoll);
  print "MAIN:: After creating crashPoll Thread2\n";
  
  sleep 120;
	if(-d $dir )
	{
	print "Found $dir....Removing\n";
	rmtree($dir);
	rebootbox();
	}
	else
	{
	print "not Found $dir\n";
	}
  
  $ret = $thr1->join;
  $thr2->join;

  print "Both threads exited sucessfully\n";
  if($ret == 0)
  {
    print "Tests competed sucssfully, exting....\n";
   	if($crash_count gt 0)
	{
	 print "Box had crashed ...so we need to merge report\n";
	system("$xmerge $cireport");
      }
	else
	{
	 print "Box did not crash..Test Run is smooth\n";
	 print "Creating CI report $cireport\n";
	 system("$ciscriptrun $cireport");
	}	
	exit 0;
  }
  else 
  {    
	$crash_count ++;
	print "System has crashed.    ";
	open HANDLE_XML,$xmlname ||die("Cannot Open File"); 
	open HANDLE_CRASHRECFILE,$crashfile ||die("Cannot Open File"); 
	$line= <HANDLE_XML>; 
	$crashscriptnum=<HANDLE_CRASHRECFILE>;
	open(HANDLE_XML_LIST,">>$listoffxmls") || die("Cannot Open File");
	open(HANDLE_CRASHSCRIPT,">>$crashscripts") || die("Cannot Open File");
	print HANDLE_XML_LIST "$line\n"; 
	print HANDLE_CRASHSCRIPT "$crashscriptnum\n"; 
	close(HANDLE_XML_LIST); 
	close( HANDLE_XML);
	sleep(4);
  }
}
print "MAIN:: After while loop\n";
print "End of MAIN\n";

############# End of MAIN ################

sub  build
{
  my $buildstat;
  print "Building xapp.exe for $PROJ \n";
  my $xapp_build = "sh xapp_tool_build.sh $PROJ &";
  print " building XAPP for xapp_tool_build.sh $PROJ \n";
  system($xapp_build);
  $buildstat = $?;
  sleep (2);
  if ($buildstat != 0)
  {
  print "Building XAPP image NOT successful :-( \n";
  exit 0;
  }
  else
  {
  print "Building XAPP image  successful :-)\n";
  }
}


sub load()
{
print "Loading XAPP Image on to the STB .... \n";
my   $telnet;
print "Telneting box $ip2 to Load the box\n";
$telnet = new Net::Telnet ( Timeout=>20,
errmode =>sub {&error});
$telnet->open($ip2);
print $telnet->waitfor('/login:/i');
print	 $telnet->cmd('root');
sleep 2;
print	 $telnet->cmd("mount $serverpath /NDS");
sleep 2;
print $telnet->cmd("killall -9 $imagename");
sleep 2;
print $telnet->cmd('chmod 777 /NDS');
sleep 2;
print $telnet->cmd('cd /NDS/bin');
sleep 2;
print $telnet->cmd('ls');
sleep 2;
print $telnet->cmd('klogd -c 1');
sleep 2;  
print $telnet->cmd('ulimit -c unlimited');
sleep 2;
print  $telnet->cmd("$imagename >>log.txt &");
sleep 2;
$telnet->close;
print " Loading image ....wait\n";
sleep (180);
print " Loading image Done \n";
}


sub launchXapp()
{  
chdir ("..");
chdir ("libraries");
print "Launching XApp\n";
system("xapp.exe \-ip $ip2 \-rs $testset");
chdir ("..");
chdir ("build");
print " Exiting from launchXapp thread\n"; 
}

sub runTests()
{
  
  while(1)
  {
    print "Thread-1 runTests: about to check FINISH\n";
    if($finishPoll == 1)
    {
    print "runTests ::: finishPoll = $finishPoll \n";
    print "Thread-1 runTests: Box crashed stop running tests\n";
    `tasklist | grep xapp.exe`;
		if ($?)
		{
			print " XAPP not running\n";
		}
		else
		{
			print " XAPP IS running .. Killing it \n";
			system("taskkill /F /im xapp.exe");
		}
       return 1;
    } 
    
    elsif(-e $finish)
    {
      print "Thread-1 runTests: XAPP is no more running .. Tests might be finished \n";
      $finishTests = 1;
        `tasklist | grep xapp.exe`;
		if ($?)
		{
			print " XAPP not running\n";
		}
		else
		{
			print " XAPP IS running .. Killing it \n";
			system("taskkill /F /im xapp.exe");
		}
      return 0;
    }
    else
    {
      print "Thread-1 runTests: XAPP is running tests ..lets sleep for 5 sec\n";
      sleep(5);
    }
 }
 $finishTests = 1;
 print "Finisehd Thread-1 runTests- This shoud not happen\n";
}

sub crashPoll()
{
print "Begin Thread-2 crashPoll\n";
my   $telnet;
my @output;
my $crashStatus;
my $count;
my $STR="mor_testpsc_";
sleep(2); 	
my $num;
while(1)
  {
	$num=0;
	$count=0;
 	print "Telneting box $ip to check Box status with TOP command \n";
 	$telnet = new Net::Telnet ( Timeout=>20,errmode =>sub {&error});
	$telnet->open($ip2);
	$telnet->waitfor('/login:/i');
	sleep 2;
	print $telnet->cmd('root');
	sleep 2;
	@output= $telnet->cmd(" top -n1|grep -v top |grep -v init|grep $STR");
	sleep 2;
	$num=$#output;
	print @output;
	if ($num)
	{
	$count=grep /$STR/i, @output;
	}
	else
	{	
	print "We will detect the crash ...Wait\n";
	}
	if($count gt 0) 
	{
	print "CrashPoll Thread:Image Running:Found $imagename\n";
	$crashStatus =0;
   	}
	else
	{
	print "CrashPoll Thread:Box might have crashed..Not Found $imagename in TOP output ..we will check PS output now\n";
	Execute_ps();#chk ps output 
	sleep(60);
	if ( $pscount eq 1 )
	{
	print "Still running and sleping Image process there in the box ..So Box is running\n";
	$crashStatus =0;
	}
	else
	{
	if ( $pscount eq 0 )
	{
	print " Box has crashed... Imagethreads not in 'D' state.....reboot the box to load box\n";
	rebootbox();
	$crashStatus =1;
	}

	if ( $pscount eq -1 )
	{
	print "Box has crashed but all threads in 'D' State------so we would reboot the box\n";
	$crashStatus =1;
	rebootbox();
	}
	}

	}           
        
if($finishTests == 1)
      {
      print "Thread-2 crashPoll Running tests over, exiting crashPoll\n";
      return 0;
      }
elsif($crashStatus == 1)
      {
      print "Thread-2 crashPoll System crashed exiting crashPoll\n";
      $finishPoll = 1;
      return 1; 
      }
else 
     {
      print "Thread-2 crashPoll NO crash sleeping........\n";    
     }
     sleep(180); 
  }
print "Finished Thread-2 crashPoll - this should not happen\n";
}

#Procedure for reboot the box
sub rebootbox
{ 
my   $telnet;
print "Telneting box $ip to reboot the box\n";
$telnet = new Net::Telnet ( Timeout=>20,errmode =>sub {&error});
$telnet->open($ip2);
$telnet->waitfor('/login:/i');
$telnet->cmd('root');
$telnet->cmd('reboot -f');
$telnet->close;
}

#Procedure for printing error message when telnet fails
sub error 
{ 
print "$ip2 Connection Failed! Either it is rebooted or check the IP conncetion\n"; 
sleep 60;
}


#If top output shows that image in not running ..we assume a crash.
#In this case this function is called to execute ps command to check 
#if all threads of the image is in 'D' state  in which case we need to do reboot

sub Execute_ps
{ 
my   $telnet;
my @psoutput;
my $string= $imagename;
my $num=0;
my $run_sleep=0;
my $defunc=0;
my $count;
my @LIST;
print "Telneting box $ip to Execute ps command \n";
$telnet = new Net::Telnet ( Timeout=>20,errmode =>sub {&error});
$telnet->open($ip2);
$telnet->waitfor('/login:/i');
sleep 2;
print $telnet->cmd('root');
sleep 2;
print $telnet->cmd("ps -eaf|grep $string |grep -v grep");
sleep 2;
@psoutput= $telnet->cmd("ps -eaf|grep $string |grep -v grep");
sleep 2;
$num=$#psoutput;
print "PS OUTPUT:$num\n@psoutput\n";

if($num	)
{
for ($count = 0; $count < $num; $count++) 
{
	$psoutput[$count] =~ s/^\s+//g;		#remove space from beginning
	$psoutput[$count] =~ s/\s+/ /g;		#remove all space with single space
	$psoutput[$count] =~ s/ /%/g;			#remove  space with %space

	@LIST=split ('%',$psoutput[$count],4);	#split on % so that we can get the state of the process
	print "$LIST[1]\n";

	if ($LIST[1] eq 'S' ||$LIST[1] eq 'R')
		{
		$run_sleep++;
		}
	if ($LIST[1] eq 'Z' ||$LIST[1] eq 'D')
		{
		$defunc++;
		}
 }

print "IMAGE STATUS ON BOX:\nSleeping & Running Processes :=$run_sleep \n Defunct Processes:=$defunc";
	
	if( $run_sleep gt 0) 
		{
		print "Image Running:Found $string\n";
		$pscount=1;		
   		}

	else
		{
		if( $defunc gt 0 && $run_sleep le 0)
		{
		print "Defunc state....So we would do a reboot\n";
		$pscount=-1;
		}
		}
}
else
{
print "No output from PS...Box might have crashed\n";
$pscount=0;
}
}


sub load_DBS_BOX()
{
print "Loading XAPP Image on to the STB .... \n";
my   $telnet;
print "Telneting box $ip2 to Load the box\n";
$telnet = new Net::Telnet ( Timeout=>20,
errmode =>sub {&error});
$telnet->open($ip2);
print $telnet->waitfor('/login:/i');
print	 $telnet->cmd('root');
sleep 2;
print	 $telnet->cmd("mount $serverpath /NDS");
sleep 2;
print $telnet->cmd("killall -9 $imagename");
sleep 2;
print $telnet->cmd('chmod 777 /NDS');
sleep 2;
print $telnet->cmd('cd /NDS/drivers/modules');
sleep 2;
print $telnet->cmd('insmod BCMSM.ko');
sleep 2;
print $telnet->cmd('insmod callisto_adb_bios.ko');
sleep 2;  
print $telnet->cmd('insmod callisto_97401.ko');
sleep 2;
print $telnet->cmd('insmod callisto_adb_periph.ko');
sleep 2;
print $telnet->cmd('insmod callisto_periph.ko');
sleep 2;  
print $telnet->cmd('insmod callisto_tuner.ko');
sleep 2;
print $telnet->cmd('cd /NDS/drivers/scripts');
sleep 2;
print $telnet->cmd('./jhmknods_adb_pvr.sh');
sleep 2;  
print $telnet->cmd('./bumpup.sh');
sleep 2;
print $telnet->cmd('cd /NDS/bin');
sleep 2;
print $telnet->cmd('klogd -c 1');
sleep 2;
print $telnet->cmd('ulimit -c unlimited');
sleep 2;
print $telnet->cmd('ulimit -c unlimited');
sleep 2;
print  $telnet->cmd("./$imagename >>log.txt &");
sleep 2;
$telnet->close;
print " Loading image ....wait\n";
sleep (180);
print " Loading image Done \n";
}

sub load_Astro()
{
print "Loading XAPP Image on to the STB .... \n";
my   $telnet;
print "Telneting box $ip2 to Load the box\n";
$telnet = new Net::Telnet ( Timeout=>20,
errmode =>sub {&error});
$telnet->open($ip2);
print $telnet->waitfor('/login:/i');
print	 $telnet->cmd('root');
sleep 2;
print	 $telnet->cmd("mount $serverpath /NDS");
sleep 2;
print $telnet->cmd("killall -9 $imagename");
sleep 2;
print $telnet->cmd('chmod 777 /NDS');
sleep 2;
print $telnet->cmd('cd /NDS/bin');
sleep 2;
print $telnet->cmd('ls');
sleep 2;
print $telnet->cmd('klogd -c 1');
sleep 2;  
print $telnet->cmd('ulimit -c unlimited');
sleep 2;
print  $telnet->cmd("$imagename >>log.txt &");
sleep 2;
$telnet->close;
print " Loading image ....wait\n";
sleep (240);
print " Loading image Done \n";
}

sub load_Evolution_Enppb6()
{
print "Loading XAPP Image on to the STB .... \n";
my   $telnet;
print "Telneting box $ip2 to Load the box\n";
$telnet = new Net::Telnet ( Timeout=>20,
errmode =>sub {&error});
$telnet->open($ip2);
print $telnet->waitfor('/login:/i');
print	 $telnet->cmd('root');
sleep 2;
print $telnet->cmd("mount -t nfs -o nolock $serverpath /NDS");
sleep 2;
print $telnet->cmd("killall -9 $imagename");
sleep 2;
print $telnet->cmd('chmod 777 /NDS');
sleep 2;
print $telnet->cmd('cd /NDS/config');
sleep 2;
print $telnet->cmd('chmod -R 777 *');
sleep 2;
print $telnet->cmd('echo "HDI_BCA_CA_IDENT_NO=0x88A4D00C" >> userIO.cfg ');
sleep 2;
print $telnet->cmd("sed -i 's/FAKE_IDS=0/FAKE_IDS=1/g' userIO.cfg");
sleep 2;
print $telnet->cmd('cd /NDS/bin');
sleep 2;
print $telnet->cmd('ls');
sleep 2;
print $telnet->cmd('klogd -c 1');
sleep 2;  
print $telnet->cmd('ulimit -c unlimited');
sleep 2;
print  $telnet->cmd("$imagename >>log.txt &");
sleep 2;
$telnet->close;
print " Loading image ....wait\n";
sleep (240);
print " Loading image Done \n";


}