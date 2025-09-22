<?xml version='1.0'?>
<xsl:stylesheet
	version="1.0"
	xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
       
	<xsl:template match="LLT_TEST_RUN_REPORT">
		<html>
	 	 	<head>
	 	 		<title> LLT - Test Run Summary Report </title>
	 	 	</head>
		 	 	
	 	 	<body>
	 	 		<xsl:apply-templates/>
	 	 	</body>
	 	 </html>
	</xsl:template>
	 	
	<xsl:template match="LLT_HEADER">
		<div align="center">
			<h2> <b> LLT - Test Run Summary Report </b><br/></h2>
		</div>	
	</xsl:template>
	 	
	<xsl:template match="LLT_RESULT_LISTING">
		<table cols="3" width="60%" align="center">
			<td width="45%"> </td>
			<td width="45%"> </td>
			<td width="10%"> </td>
			
			<xsl:apply-templates/>
		</table>	
	</xsl:template>
	
	
	
	
	
	
	<xsl:template match="LLT_RUN_TEST_PASSED">
		<tr bgcolor="50ff50">
			 <td colspan="2" > <xsl:apply-templates/> </td> <td> Passed </td>
		</tr>	
	</xsl:template>
	
	<xsl:template match="LLT_RUN_TEST_FAILED">
		<tr bgcolor="ff5050">
			 <td colspan="2"> <xsl:apply-templates/> </td>   <td> Failed </td>
		</tr>
	</xsl:template>
	
	<xsl:template match="LLT_RUN_TEST_NOT_RUN">
		<tr bgcolor="cdcdcd">
			 <td colspan="2"> <xsl:apply-templates/> </td>   <td> Not Run </td>
		</tr>
	</xsl:template>
	
	
	
 	
</xsl:stylesheet>
