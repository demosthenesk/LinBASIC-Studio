<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" >
<xsl:output method="text"/>
<xsl:template match="/"><xsl:for-each select="//w"><xsl:sort select="."/><xsl:value-of select="."/>,</xsl:for-each>|<xsl:for-each select="//w"><xsl:sort select="." order="descending"/><xsl:value-of select="."/>,</xsl:for-each>|<xsl:for-each select="//w"><xsl:sort select="." lang="el"/><xsl:value-of select="."/>,</xsl:for-each>|<xsl:for-each select="//w"><xsl:sort select="string-length(.)" data-type="number" order="descending"/><xsl:sort select="." case-order="lower-first"/><xsl:value-of select="."/>,</xsl:for-each></xsl:template>
</xsl:stylesheet>
