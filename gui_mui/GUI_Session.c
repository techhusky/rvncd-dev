
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *Ses_Win;
static Object *Ses_Text;

// --

void MUIGUI_SessionRefresh( struct Config *cfg, struct CommandSession *msg )
{
char buf[96];
char conn[64];

	if ( ! Ses_Text )
	{
		goto bailout;
	}

	if (( msg ) && ( msg->cs_Starting ))
	{
		LogTime_GetConnectTime( & cfg->SessionStatus.si_LogTime, conn, sizeof( conn ));

		snprintf( buf, sizeof( buf ), "User 1: %ld.%ld.%ld.%ld  (%s)",
			cfg->SessionStatus.si_IPAddr[0],
			cfg->SessionStatus.si_IPAddr[1],
			cfg->SessionStatus.si_IPAddr[2],
			cfg->SessionStatus.si_IPAddr[3],
			conn
		);
	}
	else
	{
		snprintf( buf, sizeof( buf ), "User 1:" );
	}

	set( Ses_Text, MUIA_Text_Contents, buf );

bailout:

	return;
}

// --

S32 MUIGUI_OpenSessionWindow( struct Config *cfg )
{
	if ( ! Ses_Win )
	{
		Ses_Win = MUI_NewObject( MUIC_Window,
			MUIA_Window_Title,		"rVNCd - Session Information",
			MUIA_Window_ID,			MAKE_ID( 'S','E','S','S' ),
			WindowContents,			MUI_NewObject( MUIC_Group,

				MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
					MUIA_Frame,			MUIV_Frame_Group,
					MUIA_FrameTitle,	"Session",

					MUIA_Group_Child,	Ses_Text = MUI_NewObject( MUIC_Text,
						MUIA_Text_Contents,	"User 1:",
					End,
				End,
			End,
		End;

		if ( ! Ses_Win )
		{
			goto bailout;
		}

		DoMethod( Ses_Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_WinSes_Close );

		DoMethod( App, OM_ADDMEMBER, Ses_Win );
	}

	set( Ses_Win, MUIA_Window_Open, TRUE );

	return( FALSE );

bailout:

	return( TRUE );
}

// --

void MUIGUI_CloseSessionWindow( struct Config *cfg UNUSED )
{
	if ( Ses_Win )
	{
		set( Ses_Win, MUIA_Window_Open, FALSE );
	}
}

// --
