
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"
#include "rVNCd_Action.h"

// --

struct Act
{
	U8 *			en;
	STR				buf;
	Object *		mark;
	Object *		str;
	U32				gid_en;
	U32				gid_str;
};

static struct Act Acts[6];

// --

static Object *myAction( struct Act *a, STR title )
{
Object *o;

	a->mark = CheckMark( * a->en );

	a->str = MUI_NewObject( MUIC_String,
		MUIA_String_MaxLen,		MAX_ACTIONBUFFER,
		MUIA_String_Contents,	a->buf,
		MUIA_Disabled,			( * a->en == 0 ),
	End;

	if ( a->mark )
	{
		DoMethod( a->mark, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, a->gid_en );
	}

	if ( a->str )
	{
		DoMethod( a->str, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, a->gid_str );
	}


	o = MUI_NewObject( MUIC_Group,
		MUIA_Frame,			MUIV_Frame_Group,
		MUIA_FrameTitle,	title,
		MUIA_Group_Horiz,	TRUE,
		MUIA_Group_Child,	a->mark,
		MUIA_Group_Child,	a->str,
	End;

	return( o );
}

// --

S32 MUIGUI_ActionID( struct Config *cfg UNUSED, U32 id )
{
S32 ret;
S32 idx;
U32 val;
STR s;

	ret	= TRUE;
	idx	= -1;
	s	= NULL;
	val	= 0;

	switch( id )
	{
		case GID_Act_ProgStart_En:	idx = 0; break;
		case GID_Act_ProgStart_Str:	idx = 0; goto isstr;
		case GID_Act_ProgStop_En:	idx = 1; break;
		case GID_Act_ProgStop_Str:	idx = 1; goto isstr;
		case GID_Act_ServStart_En:	idx = 2; break;
		case GID_Act_ServStart_Str:	idx = 2; goto isstr;
		case GID_Act_ServStop_En:	idx = 3; break;
		case GID_Act_ServStop_Str:	idx = 3; goto isstr;
		case GID_Act_UserConn_En:	idx = 4; break;
		case GID_Act_UserConn_Str:	idx = 4; goto isstr;
		case GID_Act_UserDisc_En:	idx = 5; break;
		case GID_Act_UserDisc_Str:	idx = 5; goto isstr;
		default:					ret = FALSE; break;
	}

	if ( idx >= 0 )
	{
		get( Acts[ idx ].mark, MUIA_Selected, & val );

		* Acts[ idx ].en = ( val ) ? 1 : 0;

		set( Acts[ idx ].str, MUIA_Disabled, ( ! val ));
	}

	goto bailout;

isstr:

	if ( idx >= 0 )
	{
		get( Acts[ idx ].str, MUIA_String_Contents, & s );

		if ( s )
		{
			strncpy( Acts[ idx ].buf, s, MAX_ACTIONBUFFER - 1 );
			Acts[ idx ].buf[ MAX_ACTIONBUFFER - 1 ] = 0;
		}
	}

bailout:

	return( ret );
}

// --

Object *GUI_Main_03_Action_Page( struct Config *cfg )
{
Object *o;

	Acts[0].en		= & cfg->cfg_ActionsProgramStartEnable;
	Acts[0].buf		= ActionBuffer_ProgramStart;
	Acts[0].gid_en	= GID_Act_ProgStart_En;
	Acts[0].gid_str	= GID_Act_ProgStart_Str;

	Acts[1].en		= & cfg->cfg_ActionsProgramStopEnable;
	Acts[1].buf		= ActionBuffer_ProgramStop;
	Acts[1].gid_en	= GID_Act_ProgStop_En;
	Acts[1].gid_str	= GID_Act_ProgStop_Str;

	Acts[2].en		= & cfg->cfg_ActionsServerStartEnable;
	Acts[2].buf		= ActionBuffer_ServerStart;
	Acts[2].gid_en	= GID_Act_ServStart_En;
	Acts[2].gid_str	= GID_Act_ServStart_Str;

	Acts[3].en		= & cfg->cfg_ActionsServerStopEnable;
	Acts[3].buf		= ActionBuffer_ServerStop;
	Acts[3].gid_en	= GID_Act_ServStop_En;
	Acts[3].gid_str	= GID_Act_ServStop_Str;

	Acts[4].en		= & cfg->cfg_ActionsUserConnectEnable;
	Acts[4].buf		= ActionBuffer_UserConnect;
	Acts[4].gid_en	= GID_Act_UserConn_En;
	Acts[4].gid_str	= GID_Act_UserConn_Str;

	Acts[5].en		= & cfg->cfg_ActionsUserDisconnectEnable;
	Acts[5].buf		= ActionBuffer_UserDisconnect;
	Acts[5].gid_en	= GID_Act_UserDisc_En;
	Acts[5].gid_str	= GID_Act_UserDisc_Str;


	o = MUI_NewObject( MUIC_Group,
		MUIA_Group_Horiz,	TRUE,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,			MUIV_Frame_Group,
			MUIA_FrameTitle,	"Program",

			MUIA_Group_Child,	myAction( & Acts[0], "Program Start" ),
			MUIA_Group_Child,	myAction( & Acts[1], "Program Stop" ),

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,			MUIV_Frame_Group,
			MUIA_FrameTitle,	"Server",

			MUIA_Group_Child,	myAction( & Acts[2], "Server Start" ),
			MUIA_Group_Child,	myAction( & Acts[3], "Server Stop" ),

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,			MUIV_Frame_Group,
			MUIA_FrameTitle,	"User",

			MUIA_Group_Child,	myAction( & Acts[4], "User Connect" ),
			MUIA_Group_Child,	myAction( & Acts[5], "User Disconnect" ),

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

	End;

	return( o );
}

// --
