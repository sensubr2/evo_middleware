<?xml version="1.0" encoding="iso-8859-1"?>

<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
  <xsl:variable name="product_name" select="//product[name]"/>
  <xsl:variable name ="passed" select ='count(//test[result="Passed"])'/>
  <xsl:variable name ="failed" select ='count(//test[result="Failed"])'/> 
  <xsl:variable name = "total_time" select ="sum(//testcase/timespan)"/>

  <xsl:template match ="/">
    <html>
      <body>
        <a name="top"/>
        <font face="Arial">
          <ol>
		  <a name="configuration"/>
            <h3>
              <li>Configuration</li>
            </h3>
            <table border="1">			          
            <tr>
                <th>Product Name</th>
                <td>
                  <xsl:value-of select="$product_name"/>
                </td>
              </tr>
			 <tr>
                <th>
                  Trace Log(s)
                </th>
                <td>
                  <xsl:for-each select="/testcase/tracelog">
                    <a href="{.}">
                      <xsl:value-of select ="."/>
                    </a>
                    <br/>
                  </xsl:for-each>				 
                </td>
              </tr>			 
			</table>			
			<a name="summary"/>
            <h3>
              <li>Summary</li>
            </h3>
			<table border="1">
              <tr>
                <th>Tests Passed</th>
                <td align="right">
                  <xsl:if test ='$passed>0'>
                    <a href="#passed">
                      &#160;<xsl:value-of select ="$passed"/>&#160;
                    </a>
                  </xsl:if>
                  <xsl:if test ='$passed&lt;=0'>
                    &#160;<xsl:value-of select ="$passed"/>&#160;
                  </xsl:if>
                </td>
              </tr>
              <tr>
                <th>Tests Failed</th>
                <td align="right">
                  <xsl:if test ="$failed>0">
                    <a href="#failed">
                      &#160;<xsl:value-of select ="$failed"/>&#160;
                    </a>
                  </xsl:if>
                  <xsl:if test ="$failed&lt;=0">
                    &#160;<xsl:value-of select ="$failed"/>&#160;
                  </xsl:if>
                </td>
              </tr>
              <tr>
                <th>&#160;Total Tests&#160;</th>
                <td align="right">
                  <a href='#all'>
                    &#160;<xsl:value-of select ="count(//test)"/>&#160;
                  </a>
                </td>
              </tr>
			  <tr>
                <th>
                  Total Time (seconds)
                </th>
                <td align="right">
                  <xsl:value-of select ='format-number($total_time, "#.##")'/>
                </td>
              </tr>            
            </table>			
            <a name="test_results"/>
            <h3>
              <li> Test Results</li>
            </h3>
            <a name="all"/>
            <h3>All</h3>
            <table border="1">
              <tr>
                <th>#</th>
                <th>Title</th>
				<th>URL</th>				
				<th>Result</th>
				 <th>Time</th>
              </tr>
              <xsl:apply-templates select ="/testcase/test"/>			  
            </table>
            <br/>
            <a href="#top">Top</a>
            <xsl:if test ='$passed>0'>
              <a name="passed"/>
              <h3>Passed</h3>
              <table border="1">
              <tr>
                <th>#</th>
                <th>Title</th>
				<th>URL</th>				
				<th>Result</th>
				 <th>Time</th>
              </tr>
                <xsl:apply-templates select='testcase/test[result="Passed"]'/>
              </table>
              <br/>
              <a href="#top">Top</a>
            </xsl:if>

            <xsl:if test ='$failed>0'>
              <a name="failed"/>
              <h3>Failed</h3>
              <table border="1">
              <tr>
                <th>#</th>
                <th>Title</th>
				<th>URL</th>				
				<th>Result</th>
				 <th>Time</th>
              </tr>
                <xsl:apply-templates select='testcase/test[result="Failed"]'/>			
              </table>
			<br/>
			<a href="#top">Top</a>
            </xsl:if>
		 </ol>
        </font>
      </body>
    </html>
  </xsl:template>
    <xsl:template match="/testcase/test">
	<xsl:variable name ="display_script_link"
                  select ="boolean(normalize-space(testcase/url) != '' and normalize-space(../../@path) != 'dynamic')"></xsl:variable>
    <tr>
      <td align="center">
        <!-- Displays the serial numbers-->
        &#160; <xsl:number value ="position()"/> &#160;
      </td>      
      <td>
            <xsl:value-of select = "title"/>
      </td>
      <td>
        <xsl:variable name ="URL" select ="./url"/>
		<a href ="{$URL}">
		<xsl:value-of select =" url"/> &#160;
		</a>
      </td>
      <!-- Color code test results which have not passed -->
      <xsl:if test ="result = 'Failed'">
        <td bgcolor="RED" align="center">
          <font color="WHITE">
            <xsl:value-of select = "result"/>
          </font>
        </td>
      </xsl:if>
      <xsl:if test ="result = 'Passed'">
        <td bgcolor="GREEN" align="center">
          <font color="WHITE">
            <xsl:value-of select = "result"/>			           
          </font>
        </td>
      </xsl:if>
	  <td>
            <xsl:value-of select = "timespan"/>
      </td>
    </tr>
  </xsl:template>
</xsl:stylesheet>
