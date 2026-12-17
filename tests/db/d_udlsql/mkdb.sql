IF NOT EXISTS (SELECT * FROM master..sysdatabases WHERE name = 'LbUdlTest') CREATE DATABASE LbUdlTest
GO
USE LbUdlTest
GO
IF OBJECT_ID('T') IS NULL CREATE TABLE T (id int NOT NULL PRIMARY KEY, name varchar(20) NULL)
GO
