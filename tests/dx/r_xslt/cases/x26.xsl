<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="text"/>
<xsl:decimal-format name="eu" decimal-separator="," grouping-separator="." NaN="nichts" infinity="unendlich" minus-sign="~" percent="%" zero-digit="0"/>
<xsl:template match="/"><xsl:value-of select="format-number(1234567.891,'#.##0,00','eu')"/>|<xsl:value-of select="format-number(-0.5,'#.##0,0','eu')"/>|<xsl:value-of select="format-number('abc','#','eu')"/>|<xsl:value-of select="format-number(1 div 0,'#','eu')"/>|<xsl:value-of select="format-number(0.256,'0.0%')"/>|<xsl:value-of select="format-number(1234.5,'0000000.000')"/>|<xsl:value-of select="format-number(-12.5,'#;(#)')"/>|<xsl:value-of select="format-number(0.5,'#')"/>|<xsl:value-of select="format-number(1.5,'#')"/>|<xsl:value-of select="format-number(2.5,'#')"/>|<xsl:value-of select="format-number(12345,'#,###')"/>|<xsl:value-of select="format-number(5,'00.##')"/>|<xsl:value-of select="format-number(0.000123,'0.0###')"/></xsl:template>
</xsl:stylesheet>
