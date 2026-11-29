
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *scr_Screen;
static Object *scr_Refresh;
static Object *scr_Switch;
static Object *scr_Tile;
static Object *scr_Delay;

#define MAX_SCREENPICKS	32

static char				ScreenCycleDisplay[MAX_SCREENPICKS][MAX_SCREENNAME+32];
static char				ScreenCycleValues[MAX_SCREENPICKS][MAX_SCREENNAME+16];
static STR				ScreenCycleEntryPtr[MAX_SCREENPICKS+1];
static U32				ScreenCycleCount;

// --

static S32 ScreenCycleFill( STR field )
{
struct Node *n;
struct List *plist;
struct Screen *scr;
struct Screen *next;
struct PubScreenNode *psn;
struct PubScreenNode *match;
S32 lock;
S32 num;
S32 scridx;
S32 i;
S32 w;
S32 h;

	// -- Build entries/values from the current screen list

	ScreenCycleCount = 1;
	strcpy( ScreenCycleDisplay[0], "(Default)" );
	strcpy( ScreenCycleValues[0], "" );

	plist = LockPubScreenList();

	lock = LockIBase( 0 );

	scr = IntuitionBase->FirstScreen;
	scridx = 0;

	while(( scr ) && ( ScreenCycleCount < MAX_SCREENPICKS ))
	{
		w		= scr->Width;
		h		= scr->Height;
		next	= scr->NextScreen;

		// Find the public screen name for this screen (if any)
		match = NULL;

		if ( plist )
		{
			for( n = plist->lh_Head ; n->ln_Succ ; n = n->ln_Succ )
			{
				psn = (PTR) n;

				if ( psn->psn_Screen == scr )
				{
					match = psn;
					break;
				}
			}
		}

		if ( match )
		{
			strncpy( ScreenCycleValues[ScreenCycleCount], match->psn_Node.ln_Name, MAX_SCREENNAME );
			ScreenCycleValues[ScreenCycleCount][ MAX_SCREENNAME ] = 0;

			strncpy( ScreenCycleDisplay[ScreenCycleCount], match->psn_Node.ln_Name, MAX_SCREENNAME+31 );
			ScreenCycleDisplay[ScreenCycleCount][ MAX_SCREENNAME+31 ] = 0;
		}
		else
		{
			// Custom screen : use its position in the screen list
			sprintf( ScreenCycleValues[ScreenCycleCount], "#%ld", (long) scridx );
			sprintf( ScreenCycleDisplay[ScreenCycleCount], "#%ld %ldx%ld", (long) scridx, (long) w, (long) h );
		}

		ScreenCycleCount++;

		scr = next;
		scridx++;
	}

	UnlockIBase( lock );

	if ( plist )
	{
		UnlockPubScreenList();
	}

	// --

	for( i=0 ; i<ScreenCycleCount ; i++ )
	{
		ScreenCycleEntryPtr[i] = ScreenCycleDisplay[i];
	}

	ScreenCycleEntryPtr[ScreenCycleCount] = NULL;

	// -- Find the entry matching the current setting

	num = 0;

	for( i=0 ; i<ScreenCycleCount ; i++ )
	{
		if ( ! strncmp( ScreenCycleValues[i], field, MAX_SCREENNAME ))
		{
			num = i;
			break;
		}
	}

	return( num );
}

// --

static Object *ScreenSelect( STR field, U32 gid )
{
Object *o;
S32 num;

	num = ScreenCycleFill( field );

	o = MUI_NewObject( MUIC_Cycle,
		MUIA_Font,				MUIV_Font_Button,
		MUIA_Cycle_Entries,		ScreenCycleEntryPtr,
		MUIA_FixWidthTxt,		"(Default) 0000x0000",
	End;

	if ( o )
	{
		set( o, MUIA_Cycle_Active, num );

		DoMethod( o, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

// --

static Object *ScreenLabel( STR txt )
{
	return( MUI_NewObject( MUIC_Text,
		MUIA_Text_PreParse,		"\33r",
		MUIA_Text_Contents,		txt,
		MUIA_FixWidthTxt,		"Delay Frequency",
	End );
}

// --

S32 MUIGUI_ScreenID( struct Config *cfg, U32 id )
{
S32 ret;
U32 val;

	ret	= TRUE;
	val	= 0;

	switch( id )
	{
		case GID_Screen_Refresh:
		{
			if ( scr_Screen )
			{
				val = ScreenCycleFill( cfg->cfg_Disk_Settings.ScreenName );

				set( scr_Screen, MUIA_Cycle_Entries, ScreenCycleEntryPtr );
				set( scr_Screen, MUIA_Cycle_Active, val );
			}
			break;
		}

		case GID_Screen_Switch:
		{
			// Apply the screen currently selected in the cycle
			// and force the capture to re-resolve it now

			strncpy( cfg->cfg_Active_Settings.ScreenName, cfg->cfg_Disk_Settings.ScreenName, MAX_SCREENNAME );
			cfg->cfg_Active_Settings.ScreenName[MAX_SCREENNAME] = 0;

			cfg->GfxRead_Screen_Selected		= NULL;
			cfg->GfxRead_Screen_SelectedName[0]	= 0;
			break;
		}

		case GID_Screen_Name:
		{
			if ( scr_Screen )
			{
				get( scr_Screen, MUIA_Cycle_Active, & val );

				if ( val < ScreenCycleCount )
				{
					strncpy( cfg->cfg_Disk_Settings.ScreenName, ScreenCycleValues[val], MAX_SCREENNAME );
					cfg->cfg_Disk_Settings.ScreenName[MAX_SCREENNAME] = 0;
				}
			}
			break;
		}

		case GID_Screen_TileSize:
		{
			get( scr_Tile, MUIA_String_Integer, & val );
			cfg->cfg_Disk_Settings.TileSize = (S32) val;
			break;
		}

		case GID_Screen_Delay:
		{
			get( scr_Delay, MUIA_Numeric_Value, & val );
			cfg->GfxRead_DelayFrequency = (S32) val;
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

Object *GUI_Main_04_Screen_Page( struct Config *cfg )
{
Object *o;

	o = MUI_NewObject( MUIC_Group,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,				MUIV_Frame_Group,
			MUIA_FrameTitle,		"Screen",

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ScreenLabel( "Screen" ),
				MUIA_Group_Child,	scr_Screen = ScreenSelect( cfg->cfg_Disk_Settings.ScreenName, GID_Screen_Name ),
				MUIA_Group_Child,	scr_Refresh = MUI_NewObject( MUIC_Text,
					MUIA_Frame,				MUIV_Frame_Button,
					MUIA_Text_Contents,		"Refresh",
					MUIA_Text_PreParse,		"\33c",
					MUIA_InputMode,			MUIV_InputMode_RelVerify,
					MUIA_Background,		MUII_ButtonBack,
				End,
				MUIA_Group_Child,	scr_Switch = MUI_NewObject( MUIC_Text,
					MUIA_Frame,				MUIV_Frame_Button,
					MUIA_Text_Contents,		"Switch To",
					MUIA_Text_PreParse,		"\33c",
					MUIA_InputMode,			MUIV_InputMode_RelVerify,
					MUIA_Background,		MUII_ButtonBack,
				End,
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ScreenLabel( "Tile Size" ),
				MUIA_Group_Child,	scr_Tile = MUI_NewObject( MUIC_String,
					MUIA_String_Integer,	cfg->cfg_Disk_Settings.TileSize,
					MUIA_String_Accept,		"0123456789",
					MUIA_String_MaxLen,		5,
					MUIA_FixWidthTxt,		"01234",
				End,
				MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_Child,	ScreenLabel( "Delay Frequency" ),
				MUIA_Group_Child,	scr_Delay = MUI_NewObject( MUIC_Slider,
					MUIA_Numeric_Min,	0,
					MUIA_Numeric_Max,	500,
					MUIA_Numeric_Value,	cfg->GfxRead_DelayFrequency,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Rectangle,
			End,
		End,

	End;

	if ( scr_Refresh )
	{
		DoMethod( scr_Refresh, MUIM_Notify, MUIA_Pressed, FALSE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Screen_Refresh );
	}

	if ( scr_Switch )
	{
		DoMethod( scr_Switch, MUIM_Notify, MUIA_Pressed, FALSE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Screen_Switch );
	}

	if ( scr_Tile )
	{
		DoMethod( scr_Tile, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Screen_TileSize );
	}

	if ( scr_Delay )
	{
		DoMethod( scr_Delay, MUIM_Notify, MUIA_Numeric_Value, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_Screen_Delay );
	}

	return( o );
}

// --
