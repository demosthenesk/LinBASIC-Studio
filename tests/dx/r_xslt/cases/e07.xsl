<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" >
<xsl:output method="text"/>
<xsl:template match="/"><xsl:for-each select="//book"><xsl:value-of select="@id"/><xsl:sort select="."/></xsl:for-each></xsl:template>
</xsl:stylesheet>
