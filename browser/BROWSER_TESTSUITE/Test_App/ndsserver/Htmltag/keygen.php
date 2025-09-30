<?php
	$usr_name = $_GET['usr_name'];
	$security = $_GET['security'];
	
	$str = "<H2>Input was received as:</H2><br>";
	$str .= "usr_name=".$usr_name."&";
	$str .= "security=".$security."<br>";
	$str .= "This page was returned to you from the server. The server has processed your input and returned this answer.";
	echo $str;
?>
