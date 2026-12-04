
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static const STR VerboseEntries[] =
{
	"0 : Off",
	"1 : Normal",
	"2 : Extra",
	"3 : Even More",
	NULL
};

static const STR WinStatEntries[] =
{
	"Closed",
	"Opened",
	"Iconified",
	NULL
};

// --

static Object *prog_Verbose;
static Object *prog_WinStat;
static Object *prog_AutoStart;
static Object *prog_DisARexx;
static Object *prog_DisCxBroker;
static Object *prog_DisGUI;

// --

static Object *ProgLabel( STR txt )
{
	return( MUI_NewObject( MUIC_Text,
		MUIA_Text_PreParse,		"\33r",
		MUIA_Text_Contents,		txt,
		MUIA_FixWidthTxt,		"Window State",
	End );
}

// --

static Object *ProgCheck( STR label, U8 sel, U32 gid, S32 disabled, Object **ptr )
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

		set( mark, MUIA_Disabled, disabled );

		DoMethod( mark, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

// --

S32 MUIGUI_ProgramID( struct Config *cfg, U32 id )
{
S32 ret;
U32 val;

	ret	= TRUE;
	val	= 0;

	switch( id )
	{
		case GID_Prog_Verbose:
		{
			get( prog_Verbose, MUIA_Cycle_Active, & val );
			DoVerbose = (S32) val;
			break;
		}

		case GID_Prog_WinStat:
		{
			get( prog_WinStat, MUIA_Cycle_Active, & val );
			cfg->MainWinState = (U8) val;
			break;
		}

		case GID_Prog_AutoStart:
		{
			get( prog_AutoStart, MUIA_Selected, & val );
			cfg->AutoStart = ( val ) ? 1 : 0;
			break;
		}

		case GID_Prog_DisARexx:
		{
			get( prog_DisARexx, MUIA_Selected, & val );
			cfg->cfg_Program_DisableARexx = ( val ) ? 1 : 0;
			break;
		}

		case GID_Prog_DisCxBroker:
		{
			get( prog_DisCxBroker, MUIA_Selected, & val );
			cfg->cfg_Program_DisableCxBroker = ( val ) ? 1 : 0;
			break;
		}

		case GID_Prog_DisGUI:
		{
			get( prog_DisGUI, MUIA_Selected, & val );
			cfg->cfg_Program_DisableGUI = ( val ) ? 1 : 0;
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

Object *GUI_Main_02_Program_Page( struct Config *cfg )
{
Object *o;
S32 arexx_dis;
S32 cxbroker_dis;

	#ifdef HAVE_AREXX
	arexx_dis = FALSE;
	#else
	arexx_dis = TRUE;
	#endif // HAVE_AREXX

	#ifdef HAVE_CXBROKER
	cxbroker_dis = FALSE;
	#else
	cxbroker_dis = TRUE;
	#endif // HAVE_CXBROKER

	o = MUI_NewObject( MUIC_Group,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,				MUIV_Frame_Group,
			MUIA_FrameTitle,		"Program",

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ProgLabel( "Verbose" ),
				MUIA_Group_Child,	prog_Verbose = Cycle( VerboseEntries ),
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ProgLabel( "Window State" ),
				MUIA_Group_Child,	prog_WinStat = Cycle( WinStatEntries ),
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	ProgCheck( "AutoStart",			cfg->AutoStart,					GID_Prog_AutoStart,		FALSE,	& prog_AutoStart ),
			MUIA_Group_Child,	ProgCheck( "Disable ARexx",		cfg->cfg_Program_DisableARexx,	GID_Prog_DisARexx,		arexx_dis,	& prog_DisARexx ),
			MUIA_Group_Child,	ProgCheck( "Disable CxBroker",	cfg->cfg_Program_DisableCxBroker,GID_Prog_DisCxBroker,	cxbroker_dis,	& prog_DisCxBroker ),
			MUIA_Group_Child,	ProgCheck( "Disable GUI",		cfg->cfg_Program_DisableGUI,	GID_Prog_DisGUI,		FALSE,	& prog_DisGUI ),

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

	End;

	if ( prog_Verbose )
	{
		set( prog_Verbose, MUIA_Cycle_Active, DoVerbose );

		DoMethod( prog_Verbose, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Prog_Verbose );
	}

	if ( prog_WinStat )
	{
		set( prog_WinStat, MUIA_Cycle_Active, cfg->MainWinState );

		DoMethod( prog_WinStat, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Prog_WinStat );
	}

	return( o );
}

// --
