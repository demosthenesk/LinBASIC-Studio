<?xml version="1.0"?>
<xsl:stylesheet xmlns:xsl="http://www.w3.org/TR/WD-xsl">
<xsl:template match="/"><r><xsl:for-each select="lib/book" order-by="- number(price)"><xsl:if test="@lang[.='en']"><en/></xsl:if><xsl:choose><xsl:when test="price[. $gt$ 10]"><dear><xsl:value-of select="price"/></dear></xsl:when><xsl:otherwise><cheap/></xsl:otherwise></xsl:choose></xsl:for-each><xsl:element name="made"><xsl:comment>c</xsl:comment><xsl:pi name="p">d</xsl:pi><xsl:copy/></xsl:element><xsl:apply-templates select="lib/book[0]/title"/></r></xsl:template>
<xsl:template match="title"><t><xsl:value-of select="."/></t></xsl:template>
</xsl:stylesheet>
