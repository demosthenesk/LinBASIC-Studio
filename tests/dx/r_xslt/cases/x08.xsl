<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:p="urn:p" xmlns:q="urn:q" exclude-result-prefixes="q">
<xsl:template match="/">
<root xmlns:r="urn:r">
<xsl:for-each select="//book"><xsl:element name="{concat('item-',@id)}"><xsl:attribute name="year"><xsl:value-of select="@year"/></xsl:attribute><xsl:attribute name="p:lang"><xsl:value-of select="@lang"/></xsl:attribute><xsl:value-of select="title"/></xsl:element></xsl:for-each>
<xsl:comment> a comment </xsl:comment><xsl:processing-instruction name="pi">x="1"</xsl:processing-instruction>
<raw><xsl:text disable-output-escaping="yes">&lt;b&gt;bold&lt;/b&gt; &amp; </xsl:text><xsl:text>&lt;esc&gt; &amp; "q" 'a'</xsl:text></raw>
<p:x q:y="1" a="{lib/@name}-{{x}}"/>
<xsl:element name="p:made" namespace="urn:other"/><xsl:element name="plain" namespace="urn:def"/>
</root>
</xsl:template>
</xsl:stylesheet>
