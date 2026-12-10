<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:msxsl="urn:schemas-microsoft-com:xslt">
<xsl:output method="text"/>
<xsl:variable name="rtf"><a>1</a><a>2</a><a>3</a></xsl:variable>
<xsl:template match="/"><xsl:value-of select="count(msxsl:node-set($rtf)/a)"/>|<xsl:value-of select="sum(msxsl:node-set($rtf)/a)"/>|<xsl:value-of select="$rtf"/>|<xsl:value-of select="msxsl:format-date('2004-03-05','yyyy MMM dd')"/>|<xsl:value-of select="msxsl:string-compare('a','B')"/></xsl:template>
</xsl:stylesheet>
