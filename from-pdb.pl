#!/usr/bin/perl

use Palm::Memo;

&Palm::PDB::RegisterPDBHandlers("Palm::Memo",
                                [ "ALLM", "DATA" ],
                               );
$pdb = new Palm::PDB;


    $pdb->Load( "./InventoryDB.pdb" );

    foreach $record ( @{$pdb->{"records"}} ){
#	print $record->{data} . "\n";
#        ( $item, $desc, $um ) = split(/0/, $record->{data} );

 	($qty,$rest,$desc,$um ) =  unpack("SZ*Z*A*", $record->{data});

	print $qty."\t".$rest."\t".$desc."\t".$um."\n";

#         if ( $qty > 0 ){
#             $items{ $item } += $qty;
#         }
    }





foreach $key ( sort keys %items ){
    print $key . "\t" . $items{ $key } . "\n";
}
