/******************************************************************************
 *
 * Copyright (c) 1999-2004 PalmSource, Inc. All rights reserved.
 *
 * File: AppMain.c
 *
 *****************************************************************************/

#include <PalmOS.h>
#include <StringMgr.h>
#include <PalmTypes.h>
#include <PalmCompatibility.h>
#include "inventory.h"

#define  SCANDATA_WIDTH	145

#include "utils.h"					// miscellaneous utility functions for this app
#include "scan-manager-defs.h"				// Scan Manager constant definitions
#include "scan-manager-struct.h"			// Scan Manager structure definitions 
#include "scan-manager.h"	 			// Scan Manager API function definitions

#define CreatorID 'ALLM'
#define DBName "InventoryDB"
#define DBType 'DATA'

static LocalID               dbID;
static DmOpenRef       	db;
static UInt16			dbCard;


char ItemCode[16];

/***********************************************************************
 *
 *	Entry Points
 *
 ***********************************************************************/


/***********************************************************************
 *
 *	Internal Constants
 *
 ***********************************************************************/
#define appFileCreator			'ALLM'	// register your own at http://www.palmos.com/dev/creatorid/
#define appVersionNum			0x01
#define appPrefID				0x00
#define appPrefVersionNum		0x01

#define MAX_RECORD_SIZE 100

#define MAX_DB_REC_CODE 15
#define MAX_DB_REC_DESC 65
#define MAX_DB_REC_UM   10
#define MAX_DB_REC_QTY  4
typedef struct DBRecordType
{
	char	code[ MAX_DB_REC_CODE ];
	char    desc[ MAX_DB_REC_DESC ];
	char    um[ MAX_DB_REC_UM ];
	Boolean valid;
	UInt16 index;
	UInt16  qty;
} DBRecordType;
#define SEPERATOR '|'
typedef DBRecordType*	DBRecordTypePtr;
static DBRecordType CurrentRecord;



void BlankFields( Boolean all );

/***********************************************************************
 *
 *	Internal Functions
 *
 ***********************************************************************/
static Err makeUpper(Char * outDstText, Char * inSrcText)
 {
   // I assume outDstText is at least as big as inSrcText
   UInt16 ioDstLength = StrLen(inSrcText);
   Err err;

   // convert string
   err = TxtTransliterate (inSrcText, StrLen(inSrcText),
     outDstText, &ioDstLength, translitOpUpperCase);

   // terminate the converted string
   if (!err)
     outDstText[ioDstLength] = '\0';
   return err;
 }


static Char* GetField( UInt16 fieldID)
{
	FormPtr 	frm;
	FieldPtr	fld;
	UInt16		obj;
	Char		*p;
	
	frm = FrmGetActiveForm();
	obj = FrmGetObjectIndex(frm, fieldID);
	fld = (FieldPtr)FrmGetObjectPtr(frm, obj);
	p = FldGetTextPtr(fld);
	return (p ? p : "");
}

char * SearchCode(){
	char *code = GetField(ItemInputField);
	makeUpper( ItemCode, code );
	return ItemCode;
}

Boolean
shouldSave(){
	return CurrentRecord.valid;
}




static FieldPtr SetField(  UInt16 fieldID, MemPtr str)
{
	FormPtr 	frm;
	UInt16		obj;
	FieldPtr	fld;
	CharPtr		p;
	VoidHand	h;
	
	frm = FrmGetActiveForm();
 
	obj = FrmGetObjectIndex(frm, fieldID);
	fld = (FieldPtr)FrmGetObjectPtr(frm, obj);
	h = (VoidHand)FldGetTextHandle(fld);
	if (h == NULL)
	{
		h = MemHandleNew (FldGetMaxChars(fld)+1);
		ErrFatalDisplayIf(!h, "No Memory");
	}
	
	p = (CharPtr)MemHandleLock(h);
	StrCopy(p, str);
	MemHandleUnlock(h);
	
	FldSetTextHandle(fld, (Handle)h);

	FrmDrawForm( frm );
	return fld;
}

int
SetCurrentRecord(  char *rec ){
	UInt8 pos=0;
	UInt8 lastsep=0;

	if ( ! rec )
		return false;

	CurrentRecord.qty = *rec;

	for ( pos=0; pos<MAX_DB_REC_CODE; ++pos ){
		if ( rec[pos+2] != SEPERATOR ){
			CurrentRecord.code[pos] = rec[pos+2];
		} else {
			CurrentRecord.code[pos]='\0';
			lastsep=pos+3;
			break;
		}
	}

	if ( pos == MAX_DB_REC_CODE )
		return 1;

	for ( pos=0; pos<MAX_DB_REC_DESC; ++pos ){
		if ( rec[pos+lastsep] != SEPERATOR ){
			CurrentRecord.desc[pos] = rec[pos+lastsep];
		} else {
			CurrentRecord.desc[pos]='\0';
			lastsep+=pos+1;
			break;
		}
	}

	if ( pos == MAX_DB_REC_DESC )
		return 1;

	for ( pos=0; pos<MAX_DB_REC_UM; ++pos ){
		if ( rec[pos+lastsep] != SEPERATOR ){
			CurrentRecord.um[pos] = rec[pos+lastsep];
		} else {
			CurrentRecord.um[pos]='\0';
			lastsep+=pos+1;
			break;
		}
	}

	if ( pos == MAX_DB_REC_DESC )
		return 1;


	return 0;
}


static Boolean SelectRecord( UInt16 index  )
{
	MemHandle		recH;

	if ( ( recH = (MemHandle)DmQueryRecord(db, index) ) ) {
		SetCurrentRecord( MemHandleLock ( recH ) );
		CurrentRecord.index=index;
		MemHandleUnlock( recH );
		DmReleaseRecord(db, index, false);
		return true;
	} else {
		//	ErrAlert( DmGetLastErr() );
		// 		ErrDisplay( "Unable to seek to record that I JUST READ!" );
		return false;
	}
}


// static void ListDrawFunc(UInt itemNum, RectanglePtr bounds, CharPtr *data)
// {
// 	//	FormPtr     frm = FrmGetActiveForm();
// 	//	ListPtr     list = FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, ListBoxCtrl ));
// 	SelectRecord( (UInt16)itemNum );
// 	WinDrawChars( CurrentRecord.code, StrLen(CurrentRecord.code), bounds->topLeft.x, bounds->topLeft.y);
// }


static void
FindRecord( char *code ){
	UInt16 mid = 0;
	UInt16 btm = 0;
	UInt16 max = DmNumRecords(db);
	UInt16 top = max;
	Boolean stop = false;
	Int16 res;

//        	char msg[50];

	CurrentRecord.valid=false;
	while ( top >= btm ) {
		mid = (UInt16)( (float) ( top + btm ) / 2 + 0.5 );
			
		if ( ! top ) {
			stop = true;
		}


	
		if ( ! SelectRecord( mid ) ) {
			CurrentRecord.valid=false;
			break;
		}
		

		res = StrNCompare( CurrentRecord.code, code, MAX_DB_REC_CODE );
		if ( ! res ){
			CurrentRecord.valid=true;
			break;
		}

//    		StrPrintF( msg, "%i %i %i %i %s", btm, mid, top, res, CurrentRecord.code );
//    		ErrDisplay( msg );

		if ( res < 0 ) {
			btm = mid+1;
		} else {
			top = mid-1;
		}
	}
}










/***********************************************************************
 *
 * FUNCTION: 		OnDecoderData
 *
 * DESCRIPTION:	Called when the app receives a scanDecodeEvent, which
 * 					signals that a decode operation has been completed.
 * 					Calls the Scan Manager function "ScanGetDecodedData" 
 * 					to get the scan data and barcode type from the last 
 * 					scan.  Fills in the controls on the main form that 
 * 					display this information.
 *
 * RETURNED:		True if the event is handled, false otherwise.
 *
 ***********************************************************************/
Boolean OnDecoderData( Int16 extendedDataLength, Boolean extend )
{

	MESSAGE 		decodeDataMsg;
	Int16			status;
	MemHandle		hExtendedData;
	UInt8			*pExtendedData;
	Int16			extendedDataType;
	UInt16			numlines;

	if ( extend )	{
		hExtendedData = MemHandleNew( extendedDataLength );
		pExtendedData = (UInt8 *)MemHandleLock( hExtendedData );
		status = ScanGetExtendedDecodedData(extendedDataLength, &extendedDataType, pExtendedData);
	}
	else	{
		status = ScanGetDecodedData( &decodeDataMsg );
		extendedDataType = decodeDataMsg.type;
		extendedDataLength = decodeDataMsg.length;
		hExtendedData = MemHandleNew(extendedDataLength+1);
		pExtendedData = (UInt8 *)MemHandleLock( hExtendedData );
		pExtendedData[extendedDataLength] = '\0';
		MemMove( &pExtendedData[0], &decodeDataMsg.data[0], extendedDataLength+1 );		
	}
	
	if( status == STATUS_OK ) // if we successfully got the decode data from the API...
	{
		FieldPtr 		pField;
		// Check to see if this scan was a "No Data Read" (indicated by type of zero).
		if( extendedDataType == 0) {
			return false;
		} else {
		  	/* Set up data display field to display the memory */
			pField = (FieldPtr)GetObjectPtr(ItemInputField);

			FldDelete(pField, 0, FldGetTextLength(pField));		// clear out old data
			// hide field so we don't
			// see the data scroll in
			if (extendedDataLength > FldGetMaxChars(pField))	
				FldEraseField(pField);

			FldInsert(pField, (Char *)&pExtendedData[0], extendedDataLength);

			// move to top of scroll bar
			numlines = FldCalcFieldHeight((Char *)&pExtendedData[0], SCANDATA_WIDTH);

	
			FldDrawField(pField);								// show field
		}
	}

	MemHandleUnlock( hExtendedData );
	MemHandleFree( hExtendedData );

	return(0);	    			
}

void SB (void *ptr, int len) { // it means SwapBytes
	char c;
	int i;
	i=len/2;
	while (i) {

    c=((char *)ptr)[i-1];

    ((char *)ptr)[i-1]=((char *)ptr)[len-i];

    ((char *)ptr)[len-i]=c;

   i--;
}

}

Boolean SaveRecord( char *new_qty ){
	void* recPtr;
	Err err;

	MemHandle rec;

 	if ( new_qty && StrLen( new_qty ) < 1 )
 		return false;

	rec = DmGetRecord( db, CurrentRecord.index );
	
	if ( ! rec )
		return false;
	if(!rec)
		return false;

	recPtr = MemHandleLock(rec);

	CurrentRecord.qty=StrAToI( new_qty );
	SB( &(CurrentRecord.qty), 2 );

	err = DmWrite( recPtr, 0, &(CurrentRecord.qty) , 2 );
	if ( err != errNone ){
		ErrAlert( err );
	}

	MemHandleUnlock(rec);
	DmReleaseRecord(db, CurrentRecord.index, false);
	return true;
}



static Boolean FindItem( void ){
	char qty[5];
  	if ( shouldSave() ){
  		SaveRecord( GetField( ItemQtyField ) );
  	}
  	FindRecord( SearchCode() );
  	if ( CurrentRecord.valid ){
 		SetField( ItemUMField, CurrentRecord.um );
 		SetField( ItemCodeField, CurrentRecord.code );
 		SetField( ItemDescField, CurrentRecord.desc );
		if ( CurrentRecord.qty ){
			StrIToA(qty,CurrentRecord.qty);
			SetField( ItemQtyField,qty );
		} else {
			SetField( ItemQtyField,"" );
		}
 		FrmSetFocus(  FrmGetActiveForm() ,
			      FrmGetObjectIndex( FrmGetActiveForm(), ItemQtyField ) );
  	} else {
 		SndPlaySystemSound( sndWarning );
 		BlankFields( false );
 	}
	return true;
}


/***********************************************************************
 *
 * FUNCTION:    MainFormDoCommand
 *
 * DESCRIPTION: This routine performs the menu command specified.
 *
 * PARAMETERS:  command  - menu item id
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Boolean MainFormDoCommand(UInt16 command)
{
	Boolean handled = false;
//	FormType * pForm;

	switch (command) {
// 		case MainOptionsAboutStarterApp:
// 			pForm = FrmInitForm(AboutForm);
// 			FrmDoDialog(pForm);					// Display the About Box.
// 			FrmDeleteForm(pForm);
// 			handled = true;
// 			break;

	}
	
	return handled;
}


// Boolean updateItemsList(){
// 	char *item = GetField( ItemQtyField );
// 	FormPtr     frm=FrmGetActiveForm();
// 	ListPtr     list = FrmGetObjectPtr(frm, FrmGetObjectIndex(frm, ListBoxCtrl ));
// 	FindRecord( item );
// 	LstSetSelection( list, CurrentRecord.index );
// 	return true;
// }

static Boolean NewSearch(){
	if ( shouldSave() ){
 		SaveRecord( GetField( ItemQtyField ) );
 	}
	BlankFields( true );

	return true;
}

Boolean IncrementQty(){
 	char qty[5];
	if ( ! 	CurrentRecord.valid ){
		return false;
	}
	StrIToA(qty, StrAToI( GetField( ItemQtyField ) ) + 1 );
	SetField( ItemQtyField,qty );
	return true;
};

Boolean MinusQty(){
 	char qty[5];
	UInt16 nq;
	if ( ! 	CurrentRecord.valid ){
		return false;
	}
	nq = StrAToI( GetField( ItemQtyField ) );
	if ( nq ){
		StrIToA(qty, nq - 1 );
		SetField( ItemQtyField,qty );
		return true;
	} else {
		return false;
	}
};

void BlankFields( Boolean all ){
	CurrentRecord.valid=false;
	if ( all ){
		SetField( ItemInputField, "" );
	}
	SetField( ItemUMField, "" );
	SetField( ItemCodeField,"" );
	SetField( ItemDescField, "");
	SetField( ItemQtyField, "" );
	FrmSetFocus(  FrmGetActiveForm() ,
		      FrmGetObjectIndex( FrmGetActiveForm(), ItemInputField ) );
}
/***********************************************************************
 *
 * FUNCTION:    MainFormHandleEvent
 *
 * DESCRIPTION: This routine is the event handler for the 
 *              "MainForm" of this application.
 *
 * PARAMETERS:  pEvent  - a pointer to an EventType structure
 *
 * RETURNED:    true if the event has handle and should not be passed
 *              to a higher level handler.
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Boolean MainFormHandleEvent(EventPtr event)
{
	Boolean 	handled = false;
	FormType  *form  = FrmGetActiveForm();
	Int16 index;

	if ( event->eType == ctlSelectEvent) {
		switch ( event->data.ctlSelect.controlID ){
		case FindButton:
			handled=FindItem();
			break;
		case QtyPlusButton:
			handled=true;
			IncrementQty();
			break;
		case QtyMinusButton:
			handled=true;
			MinusQty();
			break;
		case DoneButton:
			handled=true;
			if ( shouldSave() ){
				SaveRecord( GetField( ItemQtyField ) );
			}
			BlankFields( true );
			break;
		default:
			ErrDisplay( "Got Unkown Ctrl Event" );
		}
	} else if ( event->eType == scanDecodeEvent ) {
			OnDecoderData( (Int16)(((ScanEventPtr)event)->scanData.scanGen.data2 ), 
				((ScanEventPtr)event)->scanData.scanGen.data1 & EXTENDED_DATA_FLAG);
			handled=FindItem();
			if ( CurrentRecord.valid ){
				IncrementQty();
			}
	} else if ( event->eType == keyDownEvent ) {
		index = FrmGetFocus( form );
		switch ( FrmGetObjectId( form, index ) ) {
		case ItemInputField:
			if ( event->data.keyDown.chr == '\n' ) {
				handled=FindItem();
			} else {
// 				updateItemsList();
				handled=false;
			}
			break;
		case ItemQtyField:
			if ( event->data.keyDown.chr == '\n' ) {	
				NewSearch();
				SetField( ItemInputField, "" );
			}
			handled=false;
			break;
		};
		
	} else if ( event->eType == menuEvent ) {
			handled = MainFormDoCommand(event->data.menu.itemID);
	} else if ( event->eType == frmOpenEvent ) {
// 		ListPtr list = FrmGetObjectPtr(form,FrmGetObjectIndex(form, ListBoxCtrl ));
// 		LstSetListChoices(list, NULL, DmNumRecords(db) );
// 		LstSetDrawFunction(list, (ListDrawDataFuncPtr)ListDrawFunc );
		FrmDrawForm( form );
		handled = true;
	}
	
	return handled;
}


/***********************************************************************
 *
 * FUNCTION:    AppHandleEvent
 *
 * DESCRIPTION: This routine loads form resources and set the event
 *              handler for the form loaded.
 *
 * PARAMETERS:  event  - a pointer to an EventType structure
 *
 * RETURNED:    true if the event has handle and should not be passed
 *              to a higher level handler.
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Boolean AppHandleEvent(EventType* pEvent)
{
	UInt16 		formId;
	FormType* 	pForm;
	Boolean		handled = false;

	if (pEvent->eType == frmLoadEvent) {
		// Load the form resource.
		formId = pEvent->data.frmLoad.formID;
		
		pForm = FrmInitForm(formId);
		FrmSetActiveForm(pForm);
		FrmSetFocus(pForm,FrmGetObjectIndex(pForm,ItemInputField));
		
		// Set the event handler for the form.  The handler of the currently
		// active form is called by FrmHandleEvent each time is receives an
		// event.
		switch (formId) {
			case MainForm:
				FrmSetEventHandler(pForm, MainFormHandleEvent);
				break;

			default:
				break; 
		}
		handled = true;
	}
	
	return handled;
}


/***********************************************************************
 *
 * FUNCTION:     AppStart
 *
 * DESCRIPTION:  Get the current application's preferences.
 *
 * PARAMETERS:   nothing
 *
 * RETURNED:     Err value errNone if nothing went wrong
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Err AppStart(void)
{
	Err error;

	FrmGotoForm(MainForm);


	// Make sure we're running on Symbol hardware before attempting to 
	// open the decoder or call any other Scan Manager functions.
	if (ScanIsPalmSymbolUnit())
	{
		// Now, open the scan manager library	
		error = ScanOpenDecoder();

		if (!error)
		{
			// Set decoder parameters we care about...
			ScanCmdScanEnable(); 				// enable scanning
			ScanSetTriggeringModes( HOST ); 	// allow software-triggered scans (from our Scan button)
			ScanSetBarcodeEnabled( barUPCA, true ); 	// Enable any barcodes to be scanned
			ScanSetBarcodeEnabled( barUPCE, true );
			ScanSetBarcodeEnabled( barUPCE1, true );
			ScanSetBarcodeEnabled( barEAN13, true );
			ScanSetBarcodeEnabled( barEAN8, true );
			ScanSetBarcodeEnabled( barBOOKLAND_EAN, true);
			ScanSetBarcodeEnabled( barCOUPON, true);
			ScanSetBarcodeEnabled( barPDF417, true);

			// We've set our parameters...
			// Now call "ScanCmdSendParams" to send them to the decoder
			//			ScanCmdSendParams( No_Beep); 
		}
	}


	if ( ( db = DmOpenDatabaseByTypeCreator(DBType, CreatorID, dmModeReadWrite | dmModeShowSecret) ) ) {
		DmOpenDatabaseInfo( db, &dbID, NULL, NULL, &dbCard, NULL);
		
	} else {

		/* create DB */		
		if ( ( error = DmCreateDatabase(0, DBName, CreatorID, DBType, false) ) )
			return error;

		if (!(db = DmOpenDatabaseByTypeCreator(DBType, CreatorID, dmModeReadWrite | dmModeShowSecret)))
			return dmErrCantOpen;

		// Set the backup bit.  This is to aid syncs with non Palm software.
	}

	CurrentRecord.valid = false;

	return errNone;
}


/***********************************************************************
 *
 * FUNCTION:    AppStop
 *
 * DESCRIPTION: Save the current state of the application.
 *
 * PARAMETERS:  nothing
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static void AppStop(void)
{
	// Close all the open forms.
	FrmCloseAllForms();
	if (ScanIsPalmSymbolUnit())
	{
		// Disable the scanner and Close Scan Manager shared library
		ScanCmdScanDisable(); 			
		ScanCloseDecoder(); 	
	}
	DmCloseDatabase(db);
}


/***********************************************************************
 *
 * FUNCTION:    AppEventLoop
 *
 * DESCRIPTION: This routine is the event loop for the application.  
 *
 * PARAMETERS:  nothing
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static void AppEventLoop(void)
{
	Err		error;
	EventType	event;
//    	char keyval[5];
	do {
		EvtGetEvent(&event, evtWaitForever);
		
		if (  event.eType == keyDownEvent ){
			UInt16 key = event.data.keyDown.chr;
			if ( 518 == key || 519 == key || 11 == key ){
				SndPlaySystemSound( sndClick );
				IncrementQty();
				continue;
			} else if ( 517 == key || 516 == key || 12 == key ){
				SndPlaySystemSound( sndClick );
				MinusQty();
				continue;
			}
//    			StrIToA( keyval , key );
//    			ErrDisplay( keyval );
// 			continue;
		}
		
		if (SysHandleEvent(&event))
			continue;
			
		if (MenuHandleEvent(0, &event, &error))
			continue;
			
		if (AppHandleEvent(&event))
			continue;

		FrmDispatchEvent(&event);

	} while (event.eType != appStopEvent);
}


/***********************************************************************
 *
 * FUNCTION:    PilotMain
 *
 * DESCRIPTION: This is the main entry point for the application.
 *
 * PARAMETERS:  cmd - word value specifying the launch code. 
 *              cmdPB - pointer to a structure that is associated with the launch code. 
 *              launchFlags -  word value providing extra information about the launch.
 * RETURNED:    Result of launch
 *
 * REVISION HISTORY: 
 *
 *
 ***********************************************************************/
UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
	Err error = errNone;

	switch (cmd) {
		case sysAppLaunchCmdNormalLaunch:
			if ((error = AppStart()) == 0) {			
				AppEventLoop();
				AppStop();
			}
			break;

		default:
			break;
	}
	
	return error;
}


