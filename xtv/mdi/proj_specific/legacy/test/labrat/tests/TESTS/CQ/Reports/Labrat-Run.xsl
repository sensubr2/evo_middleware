<?xml version='1.0'?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">

<!--   Variables  -->
  <xsl:variable name="varErrors">#varErrors</xsl:variable>
  <xsl:variable name="ReqToTestFile">
    <xsl:value-of select="ReqToTestFileName"/>
  </xsl:variable>
  <xsl:variable name="ReqSuiteTable">#ReqSuiteTable</xsl:variable>




  <!--Tag For LabRat_Report.XML-->
  <xsl:template match="ReportTableData">
    <html>
      <head>
        <title>Labrat - The Ultimate C Test Framework
        </title>
      </head>
      <body bgcolor="e0e0f0"><xsl:apply-templates/></body>
    </html>
  </xsl:template>

  

  
  <!--     LabRat_Report.XML - Heading     -->
  <xsl:template match="ReportTestTableHeader">
    <div align="center">
      <p>
        <b>
          <font size="5">Labrat - The Ultimate C Test Framework</font>
        </b>
        <br/>
        <u>
          <font size="4">
            Test Execution Results for Component Version: <xsl:value-of select="ComponentVersion"/>
          </font>
        </u>
        <br/>
        <font size="3">
          Execution Duration: <xsl:value-of select="StartTime"/>    ==>    <xsl:value-of select="EndTime"/>
        </font>
        <br/>
        <font size="2">
          <a href="{$varErrors}">Errors Summary</a>   |   <a href="{$ReqToTestFile}">Requirement Mapping</a>
        </font>
      </p>
    </div>
  </xsl:template>

  
  
  
  <!--     LabRat_Report.XML - Results Summary     -->
  <xsl:template match="ResultTestTable">
    <xsl:if test =  "type='Test Cases'">
      <br/>
      <br/>
      <hr width="45%" size="5"></hr>
      <br/>
      <br/>
      <table width="45%"  align="center">
          <tr>
            <td colspan="4" bgcolor="7B68EE" align="center">
              <font color="FFFFFF" size="4">
                <b>Overview</b>
              </font>
            </td>
          </tr>
          <tr>
            <td width="48%" bgcolor="add8e6" align="left">
              <b>Category</b>
            </td>
            <td width="14%" bgcolor="add8e6" align="center">
              <b>Total</b>
            </td>
            <td width="14%" bgcolor="add8e6" align="center">
              <b>Passed</b>
            </td>
            <td width="14%" bgcolor="add8e6" align="center">
              <b>Failed</b>
            </td>
          </tr>
      </table>
    </xsl:if>
    <table width="45%" align="center">
      <tr>
        <td width="48%" align="left" bgcolor="e0eee0">
          <xsl:value-of select="type"/>
        </td>
        <td width="14%" align="center" bgcolor="e0eee0">
          <xsl:value-of select="total"/>
        </td>
        <td width="14%" align="center" bgcolor="e0eee0">
          <xsl:value-of select="passed"/>
        </td>
        <td width="14%" align="center" bgcolor="e0eee0">
          <xsl:value-of select="failed"/>
        </td>
      </tr>
    </table>
  </xsl:template>




  <!--     LabRat_Report.XML - Results Details     -->
  <xsl:template match="ReportSubTestTable">
    <xsl:variable name="ErrRef">
      #<xsl:value-of select="subTestName"/>
    </xsl:variable>
    <table cols="2" width="90%" align="center">
      <td width="85%"/>
      <td width="15%"/>

      <!--     Start of execution list     -->
      <xsl:if test = "isFirst = 'true'">
        <br/>
        <br/>
        <br/>
        <hr width="50%" size="5"></hr>
        <br/>
        <br/>
        <tr bgcolor="ADD8E6" align="center">
          <td colspan="4" bgcolor="7B68EE" align="center">
            <font color="FFFFFF" size="4">
              <b>
                Test Execution List
              </b>
            </font>
          </td>
        </tr>
      </xsl:if>

      <xsl:if test = "isNewSuite = 'true'">
        <br></br>
        <!--     New test case header     -->
        <tr bgcolor="add8e6">
          <td>
            <font size="4">
              <b>
                 <xsl:value-of select="suiteName"/>.lrs 
              </b>
            </font>
          </td>
          <td  align="center">
            <b> <xsl:value-of select="testDuration"/></b>
          </td>
          <td></td>
        </tr>
    </xsl:if>
    <!--     Pass     -->
    <xsl:if test = "isPass = 'true'">
      <tr bgcolor="e0f0d0">
        <td  align="left">
          <xsl:value-of select="subTestName"/>
        </td>
        <td  align="center">
          <xsl:value-of select="subTestDuration"/>
        </td>
        <td align="center" bgcolor="90ee90">
          <b>Passed</b>
      </td>
      </tr>
    </xsl:if>
    <!--     Fail     -->
    <xsl:if test = "isPass = 'false'">
      <tr bgcolor="e0f0d0">
        <td  align="left">
          <a href="{$ErrRef}">
            <xsl:value-of select="subTestName"/>
          </a>
        </td>
        <td  align="center">
          <xsl:value-of select="subTestDuration"/>
        </td>
        <td align="center" bgcolor="ff9090">
          <a href="{$ErrRef}">
            <b>Failed</b>
          </a>
        </td>
      </tr>
    </xsl:if>
    </table>
  </xsl:template>


  
  <!--     LabRat_Report.XML - Errors Summary    -->
  <xsl:template match="ReportErrorTable">
    <table cols="4" width="90%" align="center">
      <td width="10%"/>
      <td width="40%"/>
      <td width="10%"/>
      <td width="40%"/>
      <xsl:if test = "isFirst = 'true'">
        <br/>
        <br/>
        <br/>
        <hr width="50%" size="5"></hr>
        <br/>
        <br/>
        <br/>
        <tr bgcolor="add8e6" align="center">
          <a name= "{$varErrors}">
            <td colspan="4" bgcolor="7B68EE" align="center">
              <font color="FFFFFF" size="4">
                <b>
                  Error Details List
                </b>
              </font>
            </td>
          </a>
        </tr>
      </xsl:if>
      <tr>
        <xsl:variable name="Name">
          <xsl:value-of select="subTestName"/>
        </xsl:variable>
        <a name= "{$Name}" >
          <td colspan="4" bgcolor="ff9090">
            <table width="100%">
              <tr>
                <th width="10%">Test Block (lrt)</th>
                <td width="50%" bgcolor="e0eee0">
                  <xsl:value-of select="subTestName"/>
                </td>
                <th width="5%">Step</th>
                <td width="35%" bgcolor="e0eee0">
                  (<xsl:value-of select="majorId"/>, <xsl:value-of select="executerName"/>, <xsl:value-of select="minorId"/>)
                </td>
              </tr>
              <tr  bgcolor="ff9090">
                <td bgcolor="ff9090">
                  <b>
                    Details
                  </b>
                </td>
                <td  colspan="3" bgcolor="e0eee0">
                  <xsl:value-of select="errorInfo"/>
                </td>
              </tr>
            </table>
          </td>
        </a>
      </tr>
    </table>
  </xsl:template>




  <xsl:template match="ReqSuiteTable">
    <!--Tag For LabRat_Report.XML-->
    <xsl:if test =  "reqIndex='0'">
      <br></br>
      <br></br>
      <table width="80%"  align="center">
        <tr>
          <xsl:variable name="Name1">ReqSuiteTable</xsl:variable>
          <a name= "{$Name1}" >
            <td width="80%"  align="left">
              <font size="4">Requirements:</font>
            </td>
          </a>
        </tr>
      </table>
      <table width="80%"  align="center">
        <tr>
          <td width="12%" bgcolor="ffffc0" align="left">
            <b>Prefix</b>
          </td>
          <td width="11%" bgcolor="ffffc0" align="center">
            <b>Component</b>
          </td>
          <td width="77%" bgcolor="ffffc0" align="center">
            <b>Name::Text</b>
          </td>
        </tr>
      </table>
    </xsl:if>
    <table width="80%" align="center">
      <tr>
        <td width="12%" align="left" bgcolor="e0f0f0">
          <xsl:value-of select="reqPrefix"/>
        </td>
        <td width="11%" align="center" bgcolor="e0f0f0">
          <xsl:value-of select="reqComp"/>
        </td>
        <td width="77%" align="left" bgcolor="e0f0f0">
          <xsl:value-of select="reqName"/>
          <xsl:value-of select="reqText"/>
        </td>
      </tr>
    </table>
  </xsl:template>


  <!-- Tagging For Reqs2Tests.XML -->
  <xsl:template match="REQ_TEST_TIEUP_REPORT">
    <html>
      <head>
        <title> Module Requirement to Test Correlation Report </title>

        <script type="text/javascript">
          function showContent(name)
          {
          var elements = document.getElementsByTagName("tr");
          for (i=0;i!=elements.length;i++)
          {
          if (elements[i].getAttribute("id") == "content"+name)
          {
          elements[i].style.display = "block";
          }
          }
          document.getElementById("show"+name).style.display = "none";
          document.getElementById("hide"+name).style.display = "inline";
          }

          function hideContent(name)
          {
          var elements = document.getElementsByTagName("tr");
          for (i=0;i!=elements.length;i++)
          {
          if (elements[i].getAttribute("id") == "content"+name)
          {
          elements[i].style.display = "none";
          }
          }
          document.getElementById("show"+name).style.display = "inline";
          document.getElementById("hide"+name).style.display = "none";
          }
        </script>

      </head>

      <body bgcolor="e0e0f0">
        <xsl:apply-templates/>
      </body>
    </html>
  </xsl:template>

  <xsl:template match="REQ_TEST_TIEUP_COMPONENT">
    <div align="center">
      <h3>
        <b>
          Requirement to Test Correlation for <xsl:apply-templates/>
        </b>
      </h3>
    </div>
  </xsl:template>

  <xsl:template match="REQ_TEST_TIEUP_DTG">
    <div align="center">
      <h4>
        <b>
          Produced at <xsl:apply-templates/>
        </b>
      </h4>
    </div>
  </xsl:template>

  <xsl:template match="REQ_TEST_RESULT_LISTING">
    <table cols="4" width="80%" align="center">
      <td width="15%"> </td>
      <td width="15%"> </td>
      <td width="10%"> </td>
      <td width="35%"> </td>
      <td width="25%"> </td>
      <xsl:apply-templates/>
    </table>
  </xsl:template>

  <xsl:template match="REQ_TEST_RECORD_PASS">
    <tr bgcolor="e0f0d0">
      <td bgcolor="50ff50">
        Passed
        <xsl:attribute name="name">
          <xsl:value-of select="REQ_TEST_REQ_NUM"/>
        </xsl:attribute>
        <a>
          <xsl:attribute name="href">
            #<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <xsl:attribute name="onclick">
            showContent("<xsl:value-of select="REQ_TEST_REQ_NUM"/>");
          </xsl:attribute>
          <xsl:attribute name="id">
            show<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <small> [Show Tests] </small>
        </a>
        <a style="display:none">
          <xsl:attribute name="href">
            #<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <xsl:attribute name="onclick">
            hideContent("<xsl:value-of select="REQ_TEST_REQ_NUM"/>");
          </xsl:attribute>
          <xsl:attribute name="id">
            hide<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <small> [Hide Tests] </small>
        </a>
      </td>
      <xsl:apply-templates/>
    </tr>
  </xsl:template>

  <xsl:template match="REQ_TEST_RECORD_UNTESTED">
    <tr bgcolor="e0f0d0">
      <td bgcolor="ffa050">
        Untested
      </td>
      <xsl:apply-templates/>
    </tr>
  </xsl:template>

  <xsl:template match="REQ_TEST_RECORD_FAIL">
    <tr bgcolor="e0f0d0">
      <td bgcolor="ff5050">
        Failed
        <xsl:attribute name="name">
          <xsl:value-of select="REQ_TEST_REQ_NUM"/>
        </xsl:attribute>
        <a>
          <xsl:attribute name="href">
            #<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <xsl:attribute name="onclick">
            showContent("<xsl:value-of select="REQ_TEST_REQ_NUM"/>");
          </xsl:attribute>
          <xsl:attribute name="id">
            show<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <small> [Show Tests] </small>
        </a>
        <a style="display:none">
          <xsl:attribute name="href">
            #<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <xsl:attribute name="onclick">
            hideContent("<xsl:value-of select="REQ_TEST_REQ_NUM"/>");
          </xsl:attribute>
          <xsl:attribute name="id">
            hide<xsl:value-of select="REQ_TEST_REQ_NUM"/>
          </xsl:attribute>
          <small> [Hide Tests] </small>
        </a>
      </td>
      <xsl:apply-templates/>
    </tr>
  </xsl:template>

  <xsl:template match="REQ_TEST_REQ_NAME">
    <td colspan="3">
      <xsl:apply-templates/>
    </td>
  </xsl:template>

  <xsl:template match="REQ_TEST_REQ_NUM">
    <td>
      <xsl:apply-templates/>
    </td>
  </xsl:template>

  <xsl:template match="REQ_TEST_TEST_RECORD">
    <xsl:apply-templates/>
  </xsl:template>

  <xsl:template match="REQ_TEST_TEST_FAIL">
    <tr style="display=none">
      <xsl:attribute name="id">
        content<xsl:value-of select="../../REQ_TEST_REQ_NUM"/>
      </xsl:attribute>
      <td > </td>
      <td bgcolor="ff5050" align="center">
        <small> Failed </small>
      </td>
      <td bgcolor="f0b0b0"> </td>
      <td colspan="2" bgcolor="f0b0b0">
        <small>
          <i> Test # : </i>
          <xsl:apply-templates/>
        </small>
      </td>
    </tr>
  </xsl:template>

  <xsl:template match="REQ_TEST_TEST_PASS">
    <tr style="display=none">
      <xsl:attribute name="id">
        content<xsl:value-of select="../../REQ_TEST_REQ_NUM"/>
      </xsl:attribute>
      <td > </td>
      <td bgcolor="50ff50" align="center">
        <small> Passed </small>
      </td>
      <td bgcolor="b0f0b0"> </td>
      <td colspan="2" bgcolor="b0f0b0">
        <small>
          <i> Test # : </i>
          <xsl:apply-templates/>
        </small>
      </td>
    </tr>
  </xsl:template>

</xsl:stylesheet>
