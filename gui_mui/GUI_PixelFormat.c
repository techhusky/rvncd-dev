
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *Pix_Win;
static Object *Pix_Text;

// --

void MUIGUI_PixelRefresh( struct Config *cfg UNUSED, struct CommandPxlFmt *msg )
{
char buf[160];

	if ( ! Pix_Text )
	{
		goto bailout;
	}

	if ( msg )
	{
	struct PixelMessage *pm;

		pm = & msg->cpf_Format;

		snprintf( buf, sizeof( buf ),
			"BitsPerPixel: %u\nDepth: %u\nBigEndian: %s\nTrueColor: %s\n"
			"RedMax: %u   GreenMax: %u   BlueMax: %u\n"
			"RedShift: %u   GreenShift: %u   BlueShift: %u",
			pm->pm_BitsPerPixel,
			pm->pm_Depth,
			( pm->pm_BigEndian ) ? "Yes" : "No",
			( pm->pm_TrueColor ) ? "Yes" : "No",
			pm->pm_RedMax, pm->pm_GreenMax, pm->pm_BlueMax,
			pm->pm_RedShift, pm->pm_GreenShift, pm->pm_BlueShift
		);
	}
	else
	{
		snprintf( buf, sizeof( buf ), "No pixel format data" );
	}

	set( Pix_Text, MUIA_Text_Contents, buf );

bailout:

	return;
}

// --

S32 MUIGUI_OpenPixelWindow( struct Config *cfg UNUSED )
{
	if ( ! Pix_Win )
	{
		Pix_Win = MUI_NewObject( MUIC_Window,
			MUIA_Window_Title,		"rVNCd - Pixel Format",
			MUIA_Window_ID,			MAKE_ID( 'P','I','X','L' ),
			WindowContents,			MUI_NewObject( MUIC_Group,

				MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
					MUIA_Frame,			MUIV_Frame_Group,
					MUIA_FrameTitle,	"Client Pixel Format",

					MUIA_Group_Child,	Pix_Text = MUI_NewObject( MUIC_Text,
						MUIA_Text_Contents,	"No pixel format data",
					End,
				End,
			End,
		End;

		if ( ! Pix_Win )
		{
			goto bailout;
		}

		DoMethod( Pix_Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_WinPix_Close );

		DoMethod( App, OM_ADDMEMBER, Pix_Win );
	}

	set( Pix_Win, MUIA_Window_Open, TRUE );

	return( FALSE );

bailout:

	return( TRUE );
}

// --

void MUIGUI_ClosePixelWindow( struct Config *cfg UNUSED )
{
	if ( Pix_Win )
	{
		set( Pix_Win, MUIA_Window_Open, FALSE );
	}
}

// --
