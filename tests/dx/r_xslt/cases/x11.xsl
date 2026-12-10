<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:import href="imp.xsl"/>
<xsl:include href="inc.xsl"/>
<xsl:output method="text"/>
<xsl:template match="/"><xsl:call-template name="inc"/><xsl:apply-templates select="//book[1]/*"/></xsl:template>
<xsl:template match="price">[main-price <xsl:apply-imports/>]</xsl:template>
<xsl:template match="author"/>
</xsl:stylesheet>
