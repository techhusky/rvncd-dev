
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *Enc_Win;
static Object *Enc_List;

// --

static const STR myEncName( U32 id )
{
	// Compression Level 0xFFFFFF00-0xFFFFFF09 ( -256 .. -247 )

	if (( 0xFFFFFF00 <= id ) && ( id <= 0xFFFFFF09 ))
	{
		return( "CompLevel" );
	}

	// JPEG Quality Level 0xFFFFFFE0-0xFFFFFFE9 ( -32 .. -23 )

	if (( 0xFFFFFFE0 <= id ) && ( id <= 0xFFFFFFE9 ))
	{
		return( "JPEGQuality" );
	}

	// Tight Subsampling Level 0xFFFFFD00-0xFFFFFD05 ( -768 .. -763 )

	if (( 0xFFFFFD00 <= id ) && ( id <= 0xFFFFFD05 ))
	{
		return( "Subsampling" );
	}

	// UltraVNC custom messages

	if (( 0xFFFE0000 <= id ) && ( id <= 0xFFFEFFFF ))
	{
		return( "UltraMsg" );
	}

	if (( 0xFFFF8000 <= id ) && ( id <= 0xFFFF80FF ))
	{
		return( "UltraExt" );
	}

	switch( id )
	{
		case 0:				return( "Raw" );
		case 1:				return( "CopyRect" );
		case 2:				return( "RRE" );
		case 4:				return( "CoRRE" );
		case 5:				return( "Hextile" );
		case 6:				return( "ZLib" );
		case 7:				return( "Tight" );
		case 8:				return( "Ultra" );
		case 9:				return( "ZLibHex" );
		case 15:			return( "TRLE" );
		case 16:			return( "ZRLE" );
		case 17:			return( "ZYWRLE" );
		case 0xFFFFFF03:	return( "CutText" );
		case 0xFFFFFF10:	return( "XCursor" );
		case 0xFFFFFF11:	return( "RichCursor" );
		case 0xFFFFFF18:	return( "MousePos" );
		case 0xFFFFFF20:	return( "LastRect" );
		case 0xFFFFFF21:	return( "NewFBSize" );
		case 0xFFFFFEFF:	return( "SupportedMsgs" );
		case 0xFFFFFEFE:	return( "SupportedEncs" );
		case 0xFFFFFEFD:	return( "ServerIdent" );
		case 0xFFFFFECC:	return( "ExtDesktopSize" );
		case 0xFFFFFECB:	return( "QEMUKeyEvent" );
		case 0x574D5669:	return( "VMware" );
		default:			return( "Unknown" );
	}
}

// --

void MUIGUI_EncodingsRefresh( struct Config *cfg UNUSED, struct CommandEncoding *msg )
{
char buf[64];
S32 cnt;

	if ( ! Enc_List )
	{
		goto bailout;
	}

	set( Enc_List, MUIA_NList_Quiet, TRUE );
	DoMethod( Enc_List, MUIM_NList_Clear );

	if ( msg )
	{
		for( cnt=0; cnt < msg->ce_Encodings; cnt++ )
		{
			snprintf( buf, sizeof( buf ), "%s  (%08lx)", myEncName( msg->ce_Data[cnt] ), msg->ce_Data[cnt] );

			DoMethod( Enc_List, MUIM_NList_InsertSingle, buf, -1, MUIV_NList_Insert_Bottom, 0 );
		}
	}

	set( Enc_List, MUIA_NList_Quiet, FALSE );

bailout:

	return;
}

// --

S32 MUIGUI_OpenEncodingsWindow( struct Config *cfg UNUSED )
{
	if ( ! Enc_Win )
	{
		Enc_Win = MUI_NewObject( MUIC_Window,
			MUIA_Window_Title,		"rVNCd - Encodings Information",
			MUIA_Window_ID,			MAKE_ID( 'E','N','C','O' ),
			WindowContents,			MUI_NewObject( MUIC_Group,

				MUIA_Group_Child,	MUI_NewObject( MUIC_NListview,
					MUIA_NListview_NList,	Enc_List = MUI_NewObject( MUIC_NList,
						MUIA_NList_ConstructHook,	MUIV_NList_ConstructHook_String,
						MUIA_NList_DestructHook,	MUIV_NList_DestructHook_String,
					End,
				End,
			End,
		End;

		if ( ! Enc_Win )
		{
			goto bailout;
		}

		DoMethod( Enc_Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_WinEnc_Close );

		DoMethod( App, OM_ADDMEMBER, Enc_Win );
	}

	// -- populate from current encoding data

	MUIGUI_EncodingsRefresh( cfg, ActiveEncoding );

	set( Enc_Win, MUIA_Window_Open, TRUE );

	return( FALSE );

bailout:

	return( TRUE );
}

// --

void MUIGUI_CloseEncodingsWindow( struct Config *cfg UNUSED )
{
	if ( Enc_Win )
	{
		set( Enc_Win, MUIA_Window_Open, FALSE );
	}
}

// --
