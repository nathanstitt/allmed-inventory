#!/usr/bin/perl

use Palm::Memo;

&Palm::PDB::RegisterPDBHandlers("Palm::Memo",
                                [ "ALLM", "DATA" ],
                               );
$pdb = new Palm::PDB;


    $pdb->Load( "palm-app/pp.pdb" );

    foreach $record ( @{$pdb->{"records"}} ){
        ( $item, $desc, $um, $qty ) = split( /\|/, $record->{data} );

	print unpack("S", $record->{data})."\n";

        if ( $qty > 0 ){
            $items{ $item } += $qty;
        }
    }





foreach $key ( sort keys %items ){
    print $key . "\t" . $items{ $key } . "\n";
}
