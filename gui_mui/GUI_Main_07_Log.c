
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *logMarks[9];
static U8 *logFields[9];

// --

static Object *myCheckMark( STR label, U8 *field, U32 gid, U32 idx )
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
		logMarks[ idx ]		= mark;
		logFields[ idx ]	= field;

		DoMethod( mark, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

// --

S32 MUIGUI_LogID( struct Config *cfg UNUSED, U32 id )
{
S32 ret;
S32 idx;
U32 val;

	ret	= TRUE;
	idx	= -1;
	val	= 0;

	switch( id )
	{
		case GID_Log_ProgStart:		idx = 0; break;
		case GID_Log_ProgStop:		idx = 1; break;
		case GID_Log_ServStart:		idx = 2; break;
		case GID_Log_ServStop:		idx = 3; break;
		case GID_Log_UserConn:		idx = 4; break;
		case GID_Log_UserDisc:		idx = 5; break;
		case GID_Log_Infos:			idx = 6; break;
		case GID_Log_Warnings:		idx = 7; break;
		case GID_Log_Errors:		idx = 8; break;
		default:					ret = FALSE; break;
	}

	if ( idx >= 0 )
	{
		get( logMarks[ idx ], MUIA_Selected, & val );

		* logFields[ idx ] = ( val ) ? 1 : 0;
	}

	return( ret );
}

// --

Object *GUI_Main_07_Log_Page( struct Config *cfg )
{
Object *o;


	o = MUI_NewObject( MUIC_Group,
		MUIA_Group_Horiz,	TRUE,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,			MUIV_Frame_Group,
			MUIA_FrameTitle,	"Log Events",

			MUIA_Group_Child,	myCheckMark( "Program Start",	& cfg->cfg_LogProgramStart,		GID_Log_ProgStart,	0 ),
			MUIA_Group_Child,	myCheckMark( "Program Stop",	& cfg->cfg_LogProgramStop,		GID_Log_ProgStop,	1 ),
			MUIA_Group_Child,	myCheckMark( "Server Start",	& cfg->cfg_LogServerStart,		GID_Log_ServStart,	2 ),
			MUIA_Group_Child,	myCheckMark( "Server Stop",		& cfg->cfg_LogServerStop,		GID_Log_ServStop,	3 ),
			MUIA_Group_Child,	myCheckMark( "User Connect",	& cfg->cfg_LogUserConnect,		GID_Log_UserConn,	4 ),
			MUIA_Group_Child,	myCheckMark( "User Disconnect",	& cfg->cfg_LogUserDisconnect,	GID_Log_UserDisc,	5 ),
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,			MUIV_Frame_Group,
			MUIA_FrameTitle,	"Log Types",

			MUIA_Group_Child,	myCheckMark( "Infos",			& cfg->cfg_ProgramLogInfos,		GID_Log_Infos,		6 ),
			MUIA_Group_Child,	myCheckMark( "Warnings",		& cfg->cfg_ProgramLogWarnings,	GID_Log_Warnings,	7 ),
			MUIA_Group_Child,	myCheckMark( "Errors",			& cfg->cfg_ProgramLogErrors,	GID_Log_Errors,		8 ),

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

	End;

	return( o );
}

// --
