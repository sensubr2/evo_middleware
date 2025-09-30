<?xml version="1.0" encoding="UTF-8"?>

<xsl:stylesheet version="1.0"
xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
xmlns:math="http://exslt.org/math">

<xsl:template match="/">
  <html>
  <body>
  <h2>PyTest Execution Report</h2>
  <h3>Summary</h3>
  <table border="1">
    <tr bgcolor="#9acdff">
      <th>Tests</th>
      <th>Passed</th>
      <th>Failures</th>
      <th>Error</th>
      <th>Skipped</th>
      <th>Time(sec)</th>
    </tr>
    <xsl:for-each select="testsuite">
      <xsl:variable name="tcount" select="count(testcase)" />
      <xsl:variable name="tfcount" select="count(testcase/failure)" />
      <xsl:variable name="tecount" select="count(testcase/error)" />
      <xsl:variable name="tscount" select="count(testcase/skipped)" />
    <tr>
      <td><xsl:value-of select="$tcount"/></td>
<!-- 	<xsl:choose>
	    <xsl:when test="$tfcount &lt; $tecount">
		<td><xsl:value-of select="$tcount - $tecount - $tscount"/></td> 
	        <td><xsl:value-of select="$tfcount"/></td>
	        <td><xsl:value-of select="$tecount"/></td>
	    </xsl:when>
	    <xsl:otherwise>
		<td><xsl:value-of select="$tcount - $tfcount - $tscount"/></td> 
	        <td><xsl:value-of select="$tfcount"/></td>
	    </xsl:otherwise>
	</xsl:choose> -->
	  <td><xsl:value-of select="$tcount - $tfcount - $tecount - $tscount"/></td> 
	  <td><xsl:value-of select="$tfcount"/></td>
	  <td><xsl:value-of select="$tecount"/></td>
      <td><xsl:value-of select="$tscount"/></td>
      <td><xsl:value-of select="@time"/></td>
    </tr>
    </xsl:for-each>
  </table>
  <h3>Details</h3>
  <table border="1">
    <tr bgcolor="#9acdff">
      <th>TestClassName</th>
      <th>TestName</th>
      <th>Status</th>
      <th>Time(sec)</th>
    </tr>
    <xsl:for-each select="testsuite/testcase">
    <tr>
      <td><xsl:value-of select="@classname"/></td>
      <td><xsl:value-of select="@name"/></td>
      <xsl:choose>
	  <xsl:when test="failure or error">
	     <td bgcolor="#ff0000">failed</td>
	  </xsl:when>
	  <xsl:otherwise>
	      <xsl:choose>
		  <xsl:when test="skipped">
		     <td bgcolor="#ffcd32">skipped</td>
		  </xsl:when>
		  <xsl:otherwise>
         	     <td bgcolor="#00ff00">passed</td>
		  </xsl:otherwise>
	      </xsl:choose>
	  </xsl:otherwise>
      </xsl:choose>
      <td><xsl:value-of select="@time"/></td>
    </tr>
    </xsl:for-each>
  </table>
  </body>
  </html>
</xsl:template>

</xsl:stylesheet>