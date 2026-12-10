<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform" >
<xsl:output method="text"/>
<xsl:template match="/"><xsl:value-of select="concat(substring('12345',1.5,2.6),'|',substring('12345',0,3),'|',substring('12345',0 div 0,3),'|',substring('12345',-42,1 div 0),'|',substring('12345',-1 div 0, 1 div 0),'|',translate('bar','abc','ABC'),'|',translate('--aaa--','abc-','ABC'),'|',round(-2.5),'|',round(2.5),'|',round(-0.4),'|',string(-0),'|',1 div -0 ,'|',number(' 12 '),'|',number('1e2'),'|',number('.5'),'|',number('-'),'|',0.000001,'|',0.0000001,'|',123456789012345678901234567890,'|',1 div 7,'|',2 div 3 * 3,'|',-1.5 mod 1,'|',5 mod -2,'|',boolean(0 div 0),'|',string(1=1),'|',3 > 2 > 1,'|','10' &lt; '9','|',true() = 'false','|',//book/@id = //magazine/@id,'|',count(//@*),'|',sum(//nothing),'|',string-length(),'|',name(),'|',local-name(/*),'|',lang('en'))"/></xsl:template>
</xsl:stylesheet>
