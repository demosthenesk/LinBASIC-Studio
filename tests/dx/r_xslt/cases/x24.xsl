<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:template match="/"><r>
<xsl:copy-of select="//book[@id='b2']/title"/>
<c><xsl:for-each select="//price"><xsl:value-of select="name(..)"/>:<xsl:value-of select="count(ancestor::*)"/>:<xsl:value-of select="count(preceding-sibling::*)"/>:<xsl:value-of select="count(following::price)"/>;</xsl:for-each></c>
<d><xsl:value-of select="count(id('b1'))"/>|<xsl:value-of select="local-name(//book[last()]/following-sibling::*[1])"/>|<xsl:value-of select="namespace-uri(/*)"/>|<xsl:value-of select="name(//@lang[.='el']/..)"/></d>
<e><xsl:for-each select="//book"><xsl:value-of select="count(//book[price &gt; current()/price])"/></xsl:for-each></e>
</r></xsl:template>
</xsl:stylesheet>
