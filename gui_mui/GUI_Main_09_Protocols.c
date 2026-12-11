
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *prot_33;
static Object *prot_37;
static Object *prot_38;

// --

static Object *ProtCheck( STR label, U8 sel, U32 gid, Object **ptr )
{
Object *o;
Object *mark;

	o = MUI_NewObject( MUIC_Group,
		MUIA_Group_Horiz,	TRUE,

		MUIA_Group_Child,	mark = CheckMark( sel ),

		MUIA_Group_Child,	MUI_NewObject( MUIC_Text,
			MUIA_Text_Contents,		label,
		End,

	End;

	if ( mark )
	{
		* ptr = mark;

		DoMethod( mark, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

// --

S32 MUIGUI_ProtocolID( struct Config *cfg, U32 id )
{
S32 ret;
U32 val;

	ret	= TRUE;
	val	= 0;

	switch( id )
	{
		case GID_Prot_33:
		{
			get( prot_33, MUIA_Selected, & val );
			cfg->cfg_Disk_Settings.Protocol33 = ( val ) ? 1 : 0;
			break;
		}

		case GID_Prot_37:
		{
			get( prot_37, MUIA_Selected, & val );
			cfg->cfg_Disk_Settings.Protocol37 = ( val ) ? 1 : 0;
			break;
		}

		case GID_Prot_38:
		{
			get( prot_38, MUIA_Selected, & val );
			cfg->cfg_Disk_Settings.Protocol38 = ( val ) ? 1 : 0;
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

Object *GUI_Main_09_Protocol_Page( struct Config *cfg )
{
Object *o;

	o = MUI_NewObject( MUIC_Group,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,				MUIV_Frame_Group,
			MUIA_FrameTitle,		"Protocols",

			MUIA_Group_Child,	ProtCheck( "Protocol v3.3", cfg->cfg_Disk_Settings.Protocol33, GID_Prot_33, & prot_33 ),
			MUIA_Group_Child,	ProtCheck( "Protocol v3.7", cfg->cfg_Disk_Settings.Protocol37, GID_Prot_37, & prot_37 ),
			MUIA_Group_Child,	ProtCheck( "Protocol v3.8", cfg->cfg_Disk_Settings.Protocol38, GID_Prot_38, & prot_38 ),

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

	End;

	return( o );
}

// --
