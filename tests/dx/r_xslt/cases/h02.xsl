<?xml version="1.0"?>
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
<xsl:output method="html"/>
<xsl:template match="/">
    <html>
        <body>
            <p>a</p>
            <p>b <i>c</i>
            </p>
            <div><xsl:value-of select="lib/@name"/>
            </div>
        </body>
    </html>
</xsl:template>
</xsl:stylesheet>
