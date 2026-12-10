<?xml version="1.0"?>
<xsl:stylesheet xmlns:xsl="http://www.w3.org/TR/WD-xsl">
<xsl:template match="/"><out><xsl:apply-templates select="lib/*"/></out></xsl:template>
<xsl:template match="book"><b id="x"><xsl:attribute name="n"><xsl:value-of select="@id"/></xsl:attribute><xsl:value-of select="title"/></b></xsl:template>
<xsl:template match="magazine"><m><xsl:value-of/></m></xsl:template>
</xsl:stylesheet>
