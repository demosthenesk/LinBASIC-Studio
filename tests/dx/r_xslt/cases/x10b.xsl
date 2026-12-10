<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:strip-space elements="*"/>
<xsl:preserve-space elements="title"/>
<xsl:template match="/"><r><xsl:copy-of select="lib/book[1]"/></r></xsl:template>
</xsl:stylesheet>
