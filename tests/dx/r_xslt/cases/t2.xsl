<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:o="urn:obj">
<xsl:output method="text"/>
<xsl:template match="/"><xsl:value-of select="o:Twice(21)"/>|<xsl:value-of select="o:Twice(number(//price[1]))"/>|<xsl:value-of select="o:Hello(string(//author[1]))"/>|<xsl:value-of select="o:get-Prefix()"/>|<xsl:value-of select="o:Count(//book)"/>|<xsl:value-of select="o:Kind(1)"/>|<xsl:value-of select="o:Kind('s')"/>|<xsl:value-of select="o:Kind(true())"/>|<xsl:value-of select="o:Kind(//book)"/></xsl:template>
</xsl:stylesheet>
