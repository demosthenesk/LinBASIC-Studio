<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:x="urn:x">
<xsl:output method="text"/>
<xsl:param name="p1" select="'default'"/><xsl:param name="n" select="1"/><xsl:param name="ns" select="/.."/><xsl:param name="d"/><xsl:param name="b"/><xsl:param name="x:nsp" select="'none'"/><xsl:param name="bad"/>
<xsl:template match="/">p1=<xsl:value-of select="$p1"/> n=<xsl:value-of select="$n * 2"/> ns=<xsl:value-of select="count($ns)"/>,<xsl:value-of select="$ns[2]/@id"/> d=<xsl:value-of select="$d"/> b=<xsl:value-of select="$b"/> nsp=<xsl:value-of select="$x:nsp"/> root=<xsl:value-of select="name(*)"/></xsl:template>
<xsl:template match="/" mode="m">mode m <xsl:value-of select="count(//book)"/></xsl:template>
<xsl:template match="book">book <xsl:value-of select="@id"/> p1=<xsl:value-of select="$p1"/></xsl:template>
</xsl:stylesheet>
