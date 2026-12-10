<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="text"/>
<xsl:param name="who" select="'World'"/>
<xsl:variable name="n" select="count(//book)"/>
<xsl:template match="/">Hello <xsl:value-of select="$who"/> <xsl:value-of select="$n"/>
<xsl:call-template name="fact"><xsl:with-param name="k" select="6"/></xsl:call-template>
<xsl:apply-templates select="//book" mode="m"/>
<xsl:apply-templates select="//title"/>
</xsl:template>
<xsl:template name="fact"><xsl:param name="k"/><xsl:param name="acc" select="1"/>
<xsl:choose><xsl:when test="$k &lt;= 1"> fact=<xsl:value-of select="$acc"/></xsl:when>
<xsl:otherwise><xsl:call-template name="fact"><xsl:with-param name="k" select="$k - 1"/><xsl:with-param name="acc" select="$acc * $k"/></xsl:call-template></xsl:otherwise></xsl:choose>
</xsl:template>
<xsl:template match="book" mode="m"> [m:<xsl:value-of select="@id"/>]</xsl:template>
<xsl:template match="title"> (t:<xsl:value-of select="."/>)</xsl:template>
<xsl:template match="book/title" priority="2"> (bt:<xsl:value-of select="."/>)</xsl:template>
</xsl:stylesheet>
