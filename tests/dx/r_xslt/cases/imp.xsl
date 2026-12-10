<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:template match="title">[imp:<xsl:value-of select="."/>]</xsl:template>
<xsl:template match="price">[imp-price]</xsl:template>
<xsl:variable name="v">from-import</xsl:variable>
</xsl:stylesheet>
