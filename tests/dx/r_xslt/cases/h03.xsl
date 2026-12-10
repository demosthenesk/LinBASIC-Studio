<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="html"/>
<xsl:template match="/"><html><head><title>A &amp; B</title></head><body>
<table>
<xsl:for-each select="//book">
<tr>
<td><xsl:value-of select="@id"/></td>
<td>
<xsl:value-of select="title"/>
</td>
</tr>
</xsl:for-each>
</table>
</body></html></xsl:template>
</xsl:stylesheet>
