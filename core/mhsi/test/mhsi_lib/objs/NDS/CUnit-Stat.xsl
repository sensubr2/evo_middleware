<?xml version='1.0'?>
<xsl:stylesheet	version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">

   <xsl:template match="CUNIT_STAT_LIST_REPORT">
        <html>
	    <head>
	 	<title> Test Statistics Report </title>

                <script type="text/javascript">

                    var FreeMemory = 0

                    function SumMemory(AmountFree)
                    {
                        DeltaValue = 0;
                        if (FreeMemory != 0)
                        {
                            DeltaValue = ((AmountFree * 100) / FreeMemory);
                        }
                        FreeMemory = AmountFree;
                        DeltaValue = parseInt(DeltaValue) - 100;

                        if ((DeltaValue == -100) || (DeltaValue == 0))
                        {
                                return "";
                        }
                        else
                        {
                            return DeltaValue + "%";
                        }
                    }


                </script>

            </head>

	    <body bgcolor="e0e0f0">
                <xsl:apply-templates/>
	    </body>
        </html>
    </xsl:template>

  	<xsl:template match="CUNIT_HEADER">
 		<div align="center">
 			<h3> <b> CUnit - A Unit testing framework for C. </b>
 			<br/> <a href="http://cunit.sourceforge.net/"> http://cunit.sourceforge.net/ </a> </h3>
	 	</div>
 	</xsl:template>

 	<xsl:template match="CUNIT_FOOTER">
 		<p/>
 		<hr align="center" width="90%" color="red" />
		<h5 align="center">
 			<xsl:apply-templates/>
 		</h5>
 	</xsl:template>


 	<xsl:template match="CUNIT_STAT_TOTAL_SUMMARY">
 		<p/>
 		<table align="center" width="50%">
 			<xsl:apply-templates/>
 		</table>
 	</xsl:template>

 	<xsl:template match="CUNIT_STAT_TOTAL_SUMMARY_RECORD">
 		<tr>
 			<td bgcolor="f0f0e0" width="70%">
 				<xsl:value-of select="CUNIT_STAT_TOTAL_SUMMARY_RECORD_TEXT" />
 			</td>
 			<td bgcolor="f0e0e0" align="center">
 				<xsl:value-of select="CUNIT_STAT_TOTAL_SUMMARY_RECORD_VALUE" />
 			</td>
 		</tr>
 	</xsl:template>



    <xsl:template match="CUNIT_ALL_UNIT_STAT_LISTING">
	<table cols="3" width="90%" align="center">
	    <td width="70%"> Test</td>
	    <td width="15%"> Freemem (bytes)</td>
	    <td width="15%"> Time (uS)</td>
	    <xsl:apply-templates/>
	</table>
    </xsl:template>

    <xsl:template match="CUNIT_STAT_LISTING">
	    <tr bgcolor="e0f0d0">
	    <xsl:apply-templates/>
        </tr>
    </xsl:template>

    <xsl:template match="SUITE_NAME">
        <td>
        <xsl:apply-templates/>
        </td>
    </xsl:template>

    <xsl:template match="FREEMEM">
        <td>
            <xsl:apply-templates/>
            <script type="text/javascript">
                document.write(" " + SumMemory(<xsl:value-of select="."/>));
            </script>
        </td>
    </xsl:template>

    <xsl:template match="EXTIME">
        <td> <xsl:apply-templates/> </td>
    </xsl:template>


</xsl:stylesheet>

