<?xml version="1.0" encoding="UTF-8"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" >

<xsl:output method="xml" version="1.0" encoding="UTF-8" indent="yes"/>

<xsl:template match="text()|@*"/>

<xsl:template match="TestResult">
	<xsl:apply-templates select="node()"/>
</xsl:template>

<xsl:template match="TestSuite">
	<xsl:element name="testsuite">
		<xsl:attribute name="errors"><xsl:value-of select="0"/></xsl:attribute>
		<xsl:attribute name="failures"><xsl:value-of select="@test_cases_failed"/></xsl:attribute>
		<xsl:attribute name="name"><xsl:value-of select="@name"/></xsl:attribute>
		<xsl:attribute name="tests"><xsl:value-of select="count(*)"/></xsl:attribute>
		<xsl:attribute name="time"><xsl:value-of select="0.0"/></xsl:attribute>
		<properties>
		</properties>
		<xsl:apply-templates select="node()"/>
		<system-out><![CDATA[]]></system-out>
		<system-err><![CDATA[]]></system-err>
	</xsl:element>
</xsl:template>

<xsl:template match="TestCase">
	<xsl:element name="testcase">
		<xsl:attribute name="classname"><xsl:value-of select="@name"/></xsl:attribute>
		<xsl:attribute name="name"><xsl:value-of select="@name"/></xsl:attribute>
		<xsl:attribute name="time"><xsl:value-of select="0"/></xsl:attribute>
		<xsl:if test="@result!='passed'">
			<xsl:element name="failure">
				<xsl:attribute name="type">AssertionFailedError</xsl:attribute>
				assertions_passed="<xsl:value-of select="@assertions_passed"/>"
				assertions_failed="<xsl:value-of select="@assertions_failed"/>"
				expected_failures="<xsl:value-of select="@expected_failures"/>"
			</xsl:element>
		</xsl:if>
	</xsl:element>
</xsl:template>

</xsl:stylesheet>

