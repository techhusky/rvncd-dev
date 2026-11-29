
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *Key_Win;
static Object *Key_List;

// --

void MUIGUI_KeyLoggerRefresh( struct Config *cfg UNUSED, struct CommandKey *msg UNUSED )
{
struct CommandKey *ck;
char buf[80];

	if ( ! Key_List )
	{
		goto bailout;
	}

	set( Key_List, MUIA_NList_Quiet, TRUE );
	DoMethod( Key_List, MUIM_NList_Clear );

	// -- rebuild from the shared key log list

	ck = (PTR) List_GetHead( & KeyLoggerList );

	while( ck )
	{
		snprintf( buf, sizeof( buf ), "%s  ->  %s", ck->ck_Client, ck->ck_Amiga );

		DoMethod( Key_List, MUIM_NList_InsertSingle, buf, -1, MUIV_NList_Insert_Bottom, 0 );

		ck = (PTR) List_GetNext( (PTR) ck );
	}

	set( Key_List, MUIA_NList_Quiet, FALSE );

bailout:

	return;
}

// --

S32 MUIGUI_OpenKeyWindow( struct Config *cfg UNUSED )
{
	if ( ! Key_Win )
	{
		Key_Win = MUI_NewObject( MUIC_Window,
			MUIA_Window_Title,		"rVNCd - Key Logger",
			MUIA_Window_ID,			MAKE_ID( 'K','E','Y','L' ),
			WindowContents,			MUI_NewObject( MUIC_Group,

				MUIA_Group_Child,	MUI_NewObject( MUIC_NListview,
					MUIA_NListview_NList,	Key_List = MUI_NewObject( MUIC_NList,
						MUIA_NList_ConstructHook,	MUIV_NList_ConstructHook_String,
						MUIA_NList_DestructHook,	MUIV_NList_DestructHook_String,
					End,
				End,
			End,
		End;

		if ( ! Key_Win )
		{
			goto bailout;
		}

		DoMethod( Key_Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_WinKey_Close );

		DoMethod( App, OM_ADDMEMBER, Key_Win );
	}

	MUIGUI_KeyLoggerRefresh( cfg, NULL );

	set( Key_Win, MUIA_Window_Open, TRUE );

	return( FALSE );

bailout:

	return( TRUE );
}

// --

void MUIGUI_CloseKeyWindow( struct Config *cfg UNUSED )
{
	if ( Key_Win )
	{
		set( Key_Win, MUIA_Window_Open, FALSE );
	}
}

// --
