
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

enum
{
	Srv_Check,
	Srv_Num,
	Srv_Str,
};

struct Srv
{
	U32				gid;
	Object *		obj;
	PTR				field;
	U32				type;
	U32				max;
};

static struct Srv Srvs[11];

// --

static Object *ServerCheck( STR label, U8 *field, U32 gid, U32 idx )
{
Object *o;
Object *mark;


	o = MUI_NewObject( MUIC_Group,
		MUIA_Group_Horiz,	TRUE,

		MUIA_Group_Child,	mark = CheckMark( *field ),

		MUIA_Group_Child,	MUI_NewObject( MUIC_Text,
			MUIA_Text_Contents,		label,
		End,

	End;

	if ( mark )
	{
		Srvs[ idx ].gid		= gid;
		Srvs[ idx ].obj		= mark;
		Srvs[ idx ].field	= field;
		Srvs[ idx ].type	= Srv_Check;

		DoMethod( mark, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

static Object *ServerLabel( STR txt )
{
	return( MUI_NewObject( MUIC_Text,
		MUIA_Text_PreParse,		"\33r",
		MUIA_Text_Contents,		txt,
		MUIA_FixWidthTxt,		"Send Tile Buffer",
	End );
}

static Object *ServerNum( U32 *field, U32 gid, U32 idx )
{
Object *o;

	o = MUI_NewObject( MUIC_String,
		MUIA_String_Integer,	*field,
		MUIA_String_Accept,		"0123456789",
		MUIA_String_MaxLen,		8,
		MUIA_FixWidthTxt,		"012345678",
	End;

	if ( o )
	{
		Srvs[ idx ].gid		= gid;
		Srvs[ idx ].obj		= o;
		Srvs[ idx ].field	= field;
		Srvs[ idx ].type	= Srv_Num;

		DoMethod( o, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

static Object *ServerStr( STR field, U32 max, S32 secret, U32 gid, U32 idx )
{
Object *o;

	o = MUI_NewObject( MUIC_String,
		MUIA_String_MaxLen,		max + 1,
		MUIA_String_Contents,	field,
		MUIA_String_Secret,		secret,
		MUIA_FixWidthTxt,		"0123456789012345678901234567890",
	End;

	if ( o )
	{
		Srvs[ idx ].gid		= gid;
		Srvs[ idx ].obj		= o;
		Srvs[ idx ].field	= field;
		Srvs[ idx ].type	= Srv_Str;
		Srvs[ idx ].max		= max;

		DoMethod( o, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

// --

S32 MUIGUI_ServerID( struct Config *cfg UNUSED, U32 id )
{
struct Srv *s;
S32 ret;
U32 val;
STR str;
S32 i;

	ret	= FALSE;
	val	= 0;
	str	= NULL;
	s	= NULL;

	for( i=0; i<11; i++ )
	{
		if ( Srvs[ i ].gid == id )
		{
			s = & Srvs[ i ];
			ret = TRUE;
			break;
		}
	}

	if (( ! s ) || ( ! s->obj ) || ( ! s->field ))
	{
		ret = FALSE;
		goto bailout;
	}

	switch( s->type )
	{
		case Srv_Check:
		{
			get( s->obj, MUIA_Selected, & val );
			* (U8 *) s->field = ( val ) ? 1 : 0;
			break;
		}

		case Srv_Num:
		{
			get( s->obj, MUIA_String_Integer, & val );
			* (U32 *) s->field = val;
			break;
		}

		case Srv_Str:
		{
			get( s->obj, MUIA_String_Contents, & str );

			if ( str )
			{
				strncpy( (PTR) s->field, str, s->max );
				((STR) s->field)[ s->max ] = 0;
			}
			break;
		}
	}

bailout:

	return( ret );
}

// --

Object *GUI_Main_05_Server_Page( struct Config *cfg )
{
Object *o;


	o = MUI_NewObject( MUIC_Group,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,				MUIV_Frame_Group,
			MUIA_FrameTitle,		"Server",

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ServerLabel( "Port" ),
				MUIA_Group_Child,	ServerNum( & cfg->cfg_Disk_Settings.Port, GID_Srv_Port, 0 ),
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ServerLabel( "Name" ),
				MUIA_Group_Child,	ServerStr( cfg->cfg_Disk_Settings.Name, MAX_SERVERNAME, FALSE, GID_Srv_Name, 1 ),
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ServerLabel( "Password" ),
				MUIA_Group_Child,	ServerStr( cfg->cfg_Disk_Settings.Password, MAX_SERVERPASSWORD, TRUE, GID_Srv_Password, 2 ),
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,				MUIV_Frame_Group,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ServerLabel( "Send Tile Buffer" ),
				MUIA_Group_Child,	ServerNum( & cfg->cfg_Disk_Settings.TileBufferKB, GID_Srv_TileBuf, 3 ),
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Group_Horiz,	TRUE,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Frame,			MUIV_Frame_Group,

				MUIA_Group_Child,	ServerCheck( "Disable Blanker",	& cfg->cfg_Disk_Settings.DisableBlanker,	GID_Srv_Blanker,	4 ),
				MUIA_Group_Child,	ServerCheck( "Send Clipboard",	& cfg->cfg_Disk_Settings.SendClipboard,	GID_Srv_SendClip,	5 ),
				MUIA_Group_Child,	ServerCheck( "Read Clipboard",	& cfg->cfg_Disk_Settings.ReadClipboard,	GID_Srv_ReadClip,	6 ),
				MUIA_Group_Child,	ServerCheck( "Send Bell",		& cfg->cfg_Disk_Settings.SendBell,		GID_Srv_Bell,		7 ),
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Frame,			MUIV_Frame_Group,
				MUIA_FrameTitle,	"Server Support",

				MUIA_Group_Child,	ServerCheck( "RRE",				& cfg->cfg_Disk_Settings.RRE,			GID_Srv_RRE,		8 ),
				MUIA_Group_Child,	ServerCheck( "ZLib",			& cfg->cfg_Disk_Settings.ZLib,			GID_Srv_ZLib,		9 ),
				MUIA_Group_Child,	ServerCheck( "Rich Cursor",		& cfg->cfg_Disk_Settings.RichCursor,	GID_Srv_RichCur,	10 ),

				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
		End,

	End;

	return( o );
}

// --
