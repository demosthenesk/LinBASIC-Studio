<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" >
<xsl:output method="text"/>
<xsl:template match="/"><xsl:choose><xsl:otherwise>a</xsl:otherwise><xsl:when test="1">b</xsl:when></xsl:choose></xsl:template>
</xsl:stylesheet>
