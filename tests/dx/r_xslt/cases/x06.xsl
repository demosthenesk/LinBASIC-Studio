<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="text"/>
<xsl:template match="/">
<xsl:for-each select="//title"><xsl:number level="any" format="1. "/><xsl:number level="any" format="a "/><xsl:number level="any" format="i "/><xsl:number level="any" format="I "/><xsl:number level="any" format="001 "/><xsl:value-of select="."/><xsl:text>&#10;</xsl:text></xsl:for-each>
<xsl:for-each select="lib/book"><xsl:number/>.<xsl:number count="book|magazine" format="(A)"/><xsl:text> </xsl:text></xsl:for-each>
<xsl:number value="1234567" grouping-separator="," grouping-size="3"/><xsl:text> </xsl:text><xsl:number value="0"/><xsl:text> </xsl:text><xsl:number value="3.6"/><xsl:text> </xsl:text><xsl:number value="28" format="a"/><xsl:text> </xsl:text><xsl:number value="1999" format="i"/>
</xsl:template>
</xsl:stylesheet>
