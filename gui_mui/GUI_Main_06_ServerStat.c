
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *txt_Stats_Accecpted;
static Object *txt_Stats_Rejected;
static Object *txt_Stats_Allowed;
static Object *txt_Stats_Blocked;
static Object *txt_Stats_Connect;
static Object *txt_Stats_Duration;

// --

static Object *StatsLabel( STR txt )
{
	return( MUI_NewObject( MUIC_Text,
		MUIA_Text_PreParse,		"\33l",
		MUIA_Text_Contents,		txt,
	End );
}

static Object *StatsValue( void )
{
	return( MUI_NewObject( MUIC_Text,
		MUIA_Text_PreParse,		"\33l",
		MUIA_Text_Contents,		"------------",
	End );
}

// --

Object *GUI_Main_06_ServerStat_Page( struct Config *cfg UNUSED )
{
Object *o;

	o = MUI_NewObject( MUIC_Group,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,				MUIV_Frame_Group,
			MUIA_FrameTitle,		"Server Stats",
			MUIA_Group_Columns,		2,

			MUIA_Group_Child,	StatsLabel( "Accepted" ),
			MUIA_Group_Child,	txt_Stats_Accecpted = StatsValue(),

			MUIA_Group_Child,	StatsLabel( "Rejected" ),
			MUIA_Group_Child,	txt_Stats_Rejected = StatsValue(),

			MUIA_Group_Child,	StatsLabel( "Allowed IPs" ),
			MUIA_Group_Child,	txt_Stats_Allowed = StatsValue(),

			MUIA_Group_Child,	StatsLabel( "Blocked IPs" ),
			MUIA_Group_Child,	txt_Stats_Blocked = StatsValue(),

			MUIA_Group_Child,	StatsLabel( "Started at" ),
			MUIA_Group_Child,	txt_Stats_Connect = StatsValue(),

			MUIA_Group_Child,	StatsLabel( "Duration" ),
			MUIA_Group_Child,	txt_Stats_Duration = StatsValue(),
		End,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
		End,

	End;

	return( o );
}

// --

void GUIFunc_RefreshStats( struct Config *cfg, struct CommandRefresh *msg UNUSED )
{
char buf[64];

	if ( ! txt_Stats_Accecpted )
	{
		goto bailout;
	}

	snprintf( buf, sizeof( buf ), "%lu", cfg->Connect_Accecpted );
	set( txt_Stats_Accecpted, MUIA_Text_Contents, buf );

	snprintf( buf, sizeof( buf ), "%lu", cfg->Connect_Rejected );
	set( txt_Stats_Rejected, MUIA_Text_Contents, buf );

	snprintf( buf, sizeof( buf ), "%lu", cfg->Connect_Allowed_IPs );
	set( txt_Stats_Allowed, MUIA_Text_Contents, buf );

	snprintf( buf, sizeof( buf ), "%lu", cfg->Connect_Blocked_IPs );
	set( txt_Stats_Blocked, MUIA_Text_Contents, buf );

	if ( cfg->cfg_ServerStatus != PROCESS_Stopped )
	{
		LogTime_GetConnectTime(  & cfg->Server_LogTime, buf, sizeof( buf ));
		set( txt_Stats_Connect, MUIA_Text_Contents, buf );

		LogTime_GetDurationTime( & cfg->Server_LogTime, buf, sizeof( buf ));
		set( txt_Stats_Duration, MUIA_Text_Contents, buf );
	}

bailout:

	return;
}

// --
