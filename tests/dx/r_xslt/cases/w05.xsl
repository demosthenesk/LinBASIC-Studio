<?xml version="1.0"?>
<xsl:stylesheet xmlns:xsl="http://www.w3.org/TR/WD-xsl">
<xsl:template match="/"><r><xsl:for-each select="lib/book" order-by="author; - title"><i><xsl:value-of select="author"/>:<xsl:value-of select="title"/></i></xsl:for-each><xsl:value-of select="lib/book[end()]/@id"/><xsl:value-of select="lib/book[index() = 1]/@id"/><xsl:cdata>raw &lt;</xsl:cdata><xsl:entity-ref name="nbsp"/></r></xsl:template>
</xsl:stylesheet>
