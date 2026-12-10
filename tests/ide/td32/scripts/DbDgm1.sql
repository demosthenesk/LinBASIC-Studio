/*
   Πέμπτη, 10 Δεκεμβρίου 2026 2:08:31 μμ
   User: 
   Server: (local)
   Database: LBVDT
   Application: 
*/

BEGIN TRANSACTION
SET QUOTED_IDENTIFIER ON
GO
SET TRANSACTION ISOLATION LEVEL SERIALIZABLE
GO
COMMIT
BEGIN TRANSACTION
ALTER TABLE dbo.Books ADD
	Isbn varchar(13) NULL
GO
ALTER TABLE dbo.Books ADD CONSTRAINT
	DF_Books_Pages DEFAULT (0) FOR Pages
GO
COMMIT
