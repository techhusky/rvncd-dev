
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *About_Win;
static Object *btn_OK;

// --

S32 MUIGUI_AboutID( struct Config *cfg UNUSED, U32 id )
{
S32 ret;

	ret = TRUE;

	switch( id )
	{
		case GID_About_OK:
		{
			if ( About_Win )
			{
				set( About_Win, MUIA_Window_Open, FALSE );
			}
			break;
		}

		default:
		{
			ret = FALSE;
			break;
		}
	}

	return( ret );
}

// --

S32 MUIGUI_OpenAboutWindow( struct Config *cfg UNUSED )
{
	if ( ! About_Win )
	{
		About_Win = MUI_NewObject( MUIC_Window,
			MUIA_Window_Title,		"About",
			MUIA_Window_ID,			MAKE_ID( 'A','B','O','U' ),
			WindowContents,			MUI_NewObject( MUIC_Group,

				MUIA_Group_Child,	MUI_NewObject( MUIC_Text,
					MUIA_Text_Contents,		& VERSTAG[7],
				End,

				MUIA_Group_Child,	MUI_NewObject( MUIC_Text,
					MUIA_Text_Contents,		"Copyright (c) 2023-2025 Rene W. Olsen",
				End,

				MUIA_Group_Child,	MUI_NewObject( MUIC_Text,
					MUIA_Text_Contents,		"VNC Server for AmigaOS",
				End,

				MUIA_Group_Child,	btn_OK = SimpleButton( "OK" ),

			End,
		End;

		if ( ! About_Win )
		{
			goto bailout;
		}

		DoMethod( About_Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_About_OK );

		DoMethod( btn_OK, MUIM_Notify, MUIA_Pressed, FALSE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_About_OK );

		DoMethod( App, OM_ADDMEMBER, About_Win );
	}

	set( About_Win, MUIA_Window_Open, TRUE );

	return( FALSE );

bailout:

	return( TRUE );
}

// --

void MUIGUI_CloseAboutWindow( struct Config *cfg UNUSED )
{
	if ( About_Win )
	{
		set( About_Win, MUIA_Window_Open, FALSE );
	}
}

// --
