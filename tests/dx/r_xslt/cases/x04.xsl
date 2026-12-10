<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="xml" indent="yes" encoding="ISO-8859-1" omit-xml-declaration="no"/>
<xsl:template match="/"><out><xsl:for-each select="//book"><b n="{@id}"><t><xsl:value-of select="title"/></t></b></xsl:for-each><e/></out></xsl:template>
</xsl:stylesheet>
