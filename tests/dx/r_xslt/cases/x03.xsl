<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="text"/>
<xsl:template match="/">
<xsl:for-each select="lib/*">
<xsl:value-of select="concat(position(),'/',last(),' ',name(),' ',@id,' ',title)"/>
<xsl:text> fn=</xsl:text><xsl:value-of select="format-number(price,'#,##0.00')"/>
<xsl:text> len=</xsl:text><xsl:value-of select="string-length(title)"/>
<xsl:text> tr=</xsl:text><xsl:value-of select="translate(title,'aeiou','AEIOU')"/>
<xsl:text> sb=</xsl:text><xsl:value-of select="substring-before(title,' ')"/>|<xsl:value-of select="substring-after(title,' ')"/>|<xsl:value-of select="substring(title,2,3)"/>
<xsl:text> r=</xsl:text><xsl:value-of select="round(price)"/>,<xsl:value-of select="floor(price)"/>,<xsl:value-of select="ceiling(price)"/>,<xsl:value-of select="price * 3 div 4"/>,<xsl:value-of select="price mod 4"/>
<xsl:text>&#10;</xsl:text>
</xsl:for-each>
<xsl:value-of select="concat('sum=',sum(//price),' count=',count(//book),' avg=',sum(//book/price) div count(//book))"/>
<xsl:text>&#10;</xsl:text><xsl:value-of select="concat(1 div 0,' ',-1 div 0,' ',0 div 0,' ',number('x'),' ',1.5e3,' ',0.1+0.2,' ',100000000000000000000,' ',1 div 3)"/>
<xsl:text>&#10;</xsl:text><xsl:value-of select="normalize-space('  a   b  ')"/>|<xsl:value-of select="starts-with('abc','ab')"/>|<xsl:value-of select="contains('abc','z')"/>|<xsl:value-of select="boolean('')"/>|<xsl:value-of select="not(1)"/>|<xsl:value-of select="string(true())"/>
</xsl:template>
</xsl:stylesheet>
