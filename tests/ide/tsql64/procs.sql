if object_id('lbt64_outer') is not null drop procedure lbt64_outer
go
if object_id('lbt64_inner') is not null drop procedure lbt64_inner
go
if object_id('lbt64_count') is not null drop procedure lbt64_count
go
if object_id('lbt64_items') is not null drop table lbt64_items
go
create table lbt64_items (ItemID int not null primary key, Name varchar(30) not null, Qty int not null)
insert lbt64_items values (1, 'Apple', 10)
insert lbt64_items values (2, 'Pear', 4)
insert lbt64_items values (3, 'Plum', 0)
insert lbt64_items values (4, 'Fig', 7)
go
create procedure lbt64_inner @x int, @y int output
as
	declare @z int
	select @z = @x * 2
	select @y = @y + @z + 1
	return @z
go
create procedure lbt64_outer @n int, @name varchar(30) = 'Fig', @total int output
as
	declare @i int, @r int, @msg varchar(40)
	select @i = 0, @total = 0
	while @i < @n
	begin
		select @i = @i + 1
		exec @r = lbt64_inner @i, @total output
	end
	if @total > 5
		select @msg = 'big'
	else
		select @msg = 'small'
	print 'total ' + convert(varchar(10), @total)
	update lbt64_items set Qty = Qty + 1 where Name = @name
	select ItemID, Name, Qty from lbt64_items where Name = @name
	return @r
go
create procedure lbt64_count
as
	declare @c int
	select @c = count(*) from lbt64_items
	if @c = 0 goto none
	select @c as Cnt
	return @c
none:
	print 'none'
	return 0
go
