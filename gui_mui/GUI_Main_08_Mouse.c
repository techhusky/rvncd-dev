
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static const STR MouseTypes[] =
{
	"Built-in",
	"Custom",
	NULL
};

// --

static Object *mouse_Type;
static Object *mouse_File;
static Object *mouse_FileBtn;

// --

static Object *MouseLabel( STR txt )
{
	return( MUI_NewObject( MUIC_Text,
		MUIA_Text_PreParse,		"\33r",
		MUIA_Text_Contents,		txt,
		MUIA_FixWidthTxt,		"Pointer File",
	End );
}

// --

S32 MUIGUI_MouseID( struct Config *cfg, U32 id )
{
S32 ret;
U32 val;
STR str;

	ret	= TRUE;
	val	= 0;
	str	= NULL;

	switch( id )
	{
		case GID_Mouse_Type:
		{
			get( mouse_Type, MUIA_Cycle_Active, & val );

			cfg->cfg_Disk_Settings.PointerType = (U8) val;

			set( mouse_File,	MUIA_Disabled, ( val == 0 ));
			set( mouse_FileBtn,	MUIA_Disabled, ( val == 0 ));
			break;
		}

		case GID_Mouse_FileBtn:
		{
		struct FileRequester *req;
		char buf[256];

			req = (PTR) AllocAslRequest( ASL_FileRequest, NULL );

			if ( ! req )
			{
				break;
			}

			if ( AslRequest( req, NULL ))
			{
				strncpy( buf, req->fr_Drawer, sizeof( buf ) - 1 );
				buf[ sizeof( buf ) - 1 ] = 0;

				AddPart( buf, req->fr_File, sizeof( buf ));

				set( mouse_File, MUIA_String_Contents, buf );

				if ( cfg->cfg_PointerFilename )
				{
					mem_Free( cfg->cfg_PointerFilename );
				}

				cfg->cfg_PointerFilename = mem_Strdup( buf );
			}

			FreeAslRequest( req );
			break;
		}

		case GID_Mouse_File:
		{
			get( mouse_File, MUIA_String_Contents, & str );

			if ( str )
			{
				if ( cfg->cfg_PointerFilename )
				{
					mem_Free( cfg->cfg_PointerFilename );
				}

				cfg->cfg_PointerFilename = mem_Strdup( str );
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

Object *GUI_Main_08_Mouse_Page( struct Config *cfg )
{
Object *o;

	o = MUI_NewObject( MUIC_Group,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,				MUIV_Frame_Group,
			MUIA_FrameTitle,		"Mouse Pointer",

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	MouseLabel( "Pointer Type" ),
				MUIA_Group_Child,	mouse_Type = Cycle( MouseTypes ),
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	MouseLabel( "Pointer File" ),
				MUIA_Group_Child,	mouse_File = MUI_NewObject( MUIC_String,
					MUIA_String_MaxLen,		128,
					MUIA_String_Contents,	cfg->cfg_PointerFilename,
					MUIA_Disabled,			( cfg->cfg_Disk_Settings.PointerType == 0 ),
				End,
				MUIA_Group_Child,	mouse_FileBtn = MUI_NewObject( MUIC_Text,
					MUIA_Text_Contents,		"...",
					MUIA_Frame,				MUIV_Frame_Button,
					MUIA_Background,		MUII_ButtonBack,
					MUIA_InputMode,			MUIV_InputMode_RelVerify,
					MUIA_FixWidthTxt,		" ... ",
				End,
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

	End;

	if ( mouse_Type )
	{
		set( mouse_Type, MUIA_Cycle_Active, cfg->cfg_Disk_Settings.PointerType );

		DoMethod( mouse_Type, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Mouse_Type );
	}

	if ( mouse_File )
	{
		DoMethod( mouse_File, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Mouse_File );
	}

	if ( mouse_FileBtn )
	{
		set( mouse_FileBtn, MUIA_Disabled, ( cfg->cfg_Disk_Settings.PointerType == 0 ));

		DoMethod( mouse_FileBtn, MUIM_Notify, MUIA_Pressed, FALSE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Mouse_FileBtn );
	}

	return( o );
}

// --
