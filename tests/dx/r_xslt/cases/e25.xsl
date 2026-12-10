<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" >
<xsl:output method="text"/>
<xsl:template match="/"><xsl:value-of select="current()/x" /><xsl:apply-templates select="//book" mode="m"/></xsl:template><xsl:template match="book" mode="m"><xsl:value-of select="."/><xsl:value-of select="1 div"/></xsl:template>
</xsl:stylesheet>
