<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="text"/>
<xsl:key name="by-author" match="book" use="author"/>
<xsl:template match="/">
<xsl:for-each select="//book[generate-id()=generate-id(key('by-author',author)[1])]">
<xsl:value-of select="author"/>: <xsl:for-each select="key('by-author',author)"><xsl:value-of select="@id"/><xsl:if test="position()!=last()">,</xsl:if></xsl:for-each><xsl:text>&#10;</xsl:text>
</xsl:for-each>
<xsl:value-of select="count(key('by-author','Nobody'))"/>
</xsl:template>
</xsl:stylesheet>
