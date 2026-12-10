<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" >
<xsl:output method="text"/>
<xsl:template match="/"><xsl:call-template name="t"><xsl:with-param name="p" select="1"/><xsl:with-param name="p" select="2"/></xsl:call-template></xsl:template><xsl:template name="t">t</xsl:template>
</xsl:stylesheet>
