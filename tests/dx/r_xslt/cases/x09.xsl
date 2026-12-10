<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="text"/>
<xsl:template match="/">
<xsl:for-each select="//book"><xsl:choose><xsl:when test="price &gt; 20">dear</xsl:when><xsl:when test="price &gt; 8">mid</xsl:when><xsl:otherwise>cheap</xsl:otherwise></xsl:choose>
<xsl:if test="lang('en')"> en</xsl:if><xsl:if test="@year &lt; 2000 and author='Smith'"> oldsmith</xsl:if><xsl:text>&#10;</xsl:text></xsl:for-each>
<xsl:value-of select="generate-id(//book[1])=generate-id(/lib/book[1])"/>|<xsl:value-of select="generate-id(//book[1])=generate-id(//book[2])"/>|<xsl:value-of select="string-length(generate-id(/))&gt;0"/>
<xsl:text>&#10;</xsl:text><xsl:value-of select="system-property('xsl:version')"/>|<xsl:value-of select="system-property('xsl:vendor')"/>|<xsl:value-of select="system-property('xsl:vendor-url')"/>|<xsl:value-of select="system-property('msxsl:version')"/>
<xsl:text>&#10;</xsl:text><xsl:value-of select="element-available('xsl:for-each')"/>|<xsl:value-of select="element-available('xsl:nope')"/>|<xsl:value-of select="function-available('concat')"/>|<xsl:value-of select="function-available('msxsl:node-set')"/>|<xsl:value-of select="function-available('nope')"/>
<xsl:text>&#10;</xsl:text><xsl:value-of select="'a' &lt; 'b'"/>|<xsl:value-of select="'10' = 10.0"/>|<xsl:value-of select="//book/@id = 'b2'"/>|<xsl:value-of select="//book/@id != 'b2'"/>
</xsl:template>
</xsl:stylesheet>
