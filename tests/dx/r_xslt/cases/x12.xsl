<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:m="urn:map">
<xsl:output method="text"/>
<m:lang code="en">English</m:lang><m:lang code="el">Greek</m:lang>
<xsl:template match="/"><xsl:for-each select="//book"><xsl:variable name="c" select="@lang"/><xsl:value-of select="document('')//m:lang[@code=$c]"/>;</xsl:for-each><xsl:value-of select="count(document('lib.xml')//book)"/></xsl:template>
</xsl:stylesheet>
