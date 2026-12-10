<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:template match="/"><r><xsl:apply-templates select="//book" /></r></xsl:template><xsl:template match="book[1]">first</xsl:template><xsl:template match="book[position()=last()]">last</xsl:template><xsl:template match="*[@lang='en']" priority="-1">en</xsl:template>
</xsl:stylesheet>
