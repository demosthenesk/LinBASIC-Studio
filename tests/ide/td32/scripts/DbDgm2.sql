/*
   Πέμπτη, 10 Δεκεμβρίου 2026 2:12:47 μμ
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
ALTER TABLE dbo.Books
	DROP CONSTRAINT DF_Books_Pages
GO
CREATE TABLE dbo.Tmp_Books
	(
 	BookID int NOT NULL,
	Title nvarchar(100) NULL,
	AuID int NOT NULL,
	Yr smallint NULL,
	Price money NULL,
	Pages int NULL CONSTRAINT DF_Books_Pages DEFAULT (0),
	Isbn varchar(13) NULL
	) ON [PRIMARY]
GO
IF EXISTS(SELECT * FROM dbo.Books)
	 EXEC('INSERT INTO dbo.Tmp_Books(BookID, Title, AuID, Price, Pages, Isbn)
		SELECT BookID, Title, AuID, Price, Pages, Isbn FROM dbo.Books TABLOCKX')
GO
DROP TABLE dbo.Books
GO
EXECUTE sp_rename 'dbo.Tmp_Books', 'Books'
GO
ALTER TABLE dbo.Books ADD CONSTRAINT
	PK__Books__0EA330E9 PRIMARY KEY CLUSTERED 
	(
	BookID
	) ON [PRIMARY]
GO
CREATE NONCLUSTERED INDEX IX_Books_Title ON dbo.Books
	(
	Title
	) ON [PRIMARY]
GO
ALTER TABLE dbo.Books WITH NOCHECK ADD CONSTRAINT
	CK_Books_Price CHECK (([Price] >= 0))
GO
CREATE TRIGGER trBooksIns ON dbo.Books FOR INSERT AS UPDATE Books SET Pages = 0 WHERE Pages IS NULL
GO
COMMIT
