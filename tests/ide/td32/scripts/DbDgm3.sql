/*
   Πέμπτη, 10 Δεκεμβρίου 2026 2:15:35 μμ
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
ALTER TABLE dbo.Books ADD CONSTRAINT
	FK_Books_Authors FOREIGN KEY
	(
	AuID
	) REFERENCES dbo.Authors
	(
	AuID
	)
GO
COMMIT
