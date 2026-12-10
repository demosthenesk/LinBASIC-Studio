<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="html"/>
<xsl:template match="/">
<html><head><title>Books</title></head><body>
<table border="1">
<xsl:for-each select="lib/book"><xsl:sort select="price" data-type="number" order="descending"/>
<tr><td><xsl:value-of select="title"/></td><td><xsl:value-of select="price"/></td></tr>
</xsl:for-each>
</table><br/><hr/><p>End</p></body></html>
</xsl:template>
</xsl:stylesheet>
