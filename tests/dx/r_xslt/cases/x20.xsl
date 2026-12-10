<?xml version="1.0"?>
<xsl:stylesheet xmlns:xsl="http://www.w3.org/TR/WD-xsl">
<xsl:template match="/"><list><xsl:for-each select="lib/book" order-by="+ title"><i><xsl:value-of select="title"/></i></xsl:for-each></list></xsl:template>
</xsl:stylesheet>
