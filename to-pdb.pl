#!/usr/bin/perl 

#
# This example shows how to copy a table to a new one. Note the new
# and drop that will ensure delete on previous copy. Then you use
# create as the method of the old table, so that you do not need to
# specify the fields. Then get_record and set_record in the new
# table in the while loop, skipping (next) those with _DELETED flag
# set.
#

use strict;
use XBase;
use Palm::Memo;

my $dir = "/home/nas/code/palm/inventory";

my $table = new XBase("$dir/arinvt01.dbf") or die XBase->errstr();
my @items=();
my @ums=();

my $sep = '|';
my $pdb = new Palm::Memo;
#$pdb->Load("$dir/idb.pdb");
$pdb->{"creator"}="ALLM";
$pdb->{"name"}="InventoryDB";
open ( FILE,  ">$dir/dump.csv" );
binmode(FILE);


for my $recno ( 0 .. $table->last_record()) {
    my %rec = $table->get_record_as_hash($recno) or die $table->errstr();

    next if ( $rec{'ITEM'} =~ /^\_/ );
    if ( $rec{'ISBN'}=~m/X/ && $rec{'ONHAND'} == 0 && $rec{'SEQ'}!~/S/ && $rec{'SEQ'}!~/SS/ ) {
	$rec{'ISBN'}=~m#\d+/\d+/(\d\d)#;
	if ( $1 && ( ( $1 <= 99 && $1 > 20 ) || $1 <= 2 ) )  {
	    next;
	}
    }
    $rec{'DESCRIP2'}=~s/\,//g;
    $rec{'ITEM'} =~ s/|//g;
    $rec{'ITEM'} =~ s/^\s+//;
    $rec{'DESCRIP2'} =~ s/|//g;
    $rec{'UNITMEASRE'} =~ s/|//g;
    push( @items, { 'item'=>uc($rec{'ITEM'}) , 'descrip'=> $rec{'DESCRIP2'} , 'um'=>$rec{'UNITMEASRE'} } );
}

my @sorted = sort { $a->{'item'} cmp $b->{'item'} } @items;

foreach my $item ( @sorted ) {
    my $line = pack( 'S',3 ). $item->{'item'} . $sep . $item->{'descrip'} . $sep . $item->{'um'};
    my $record = $pdb->append_Record;
    $record->{'data'}=$line;
    print FILE $item->{'item'} . $sep . $item->{'descrip'} . $sep . $item->{'um'}."\n";
}

$table->close() or die $table->errstr();

close ( FILE );

$pdb->Write("InventoryDB.pdb");


__END__
sub um_index {
    my $str = shift;
    my $indx=0;
    foreach my $el ( @ums ){
	if ( $el eq $str ){
	    return $indx;
	}
	++$indx;
    }
    push( @ums, $str );
    return $indx;
}

my $indx=0;
my $index_rec;
foreach my $el ( @ums ){
    $index_rec+=$sep.pack( 'S', $indx ).$el;
    ++$indx;
}

my $record = $pdb->append_Record;
$record->{'data'}=pack( 'S', scalar @ums ) . $index_rec;

