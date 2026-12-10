<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="text" encoding="windows-1253"/>
<xsl:template match="/"><xsl:value-of select="//book[2]/title"/>-é-€</xsl:template>
</xsl:stylesheet>
