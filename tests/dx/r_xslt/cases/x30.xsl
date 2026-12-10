<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:template match="/">root</xsl:template><xsl:template match="book"><b><xsl:value-of select="@id"/>:<xsl:value-of select="count(preceding-sibling::*)"/>:<xsl:value-of select="name(/*)"/></b></xsl:template>
</xsl:stylesheet>
