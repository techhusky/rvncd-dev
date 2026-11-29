
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *IPEdit_Win;
static Object *IPEdit_Cycle;
static Object *IPEdit_Str[4];
static Object *btn_OK;
static Object *btn_Cancel;

static struct Config *IPEditCfg;

static const STR IPTypes[] = { "Allow", "Block", NULL };

// --

static S32 myGetOctet( Object *str )
{
S32 val;
STR s;

	s = NULL;

	get( str, MUIA_String_Contents, & s );

	if (( ! s ) || ( ! *s ) || ( strlen( s ) > 3 ))
	{
		return( -2 );
	}

	if ( s[0] == '*' )
	{
		return( -1 );
	}

	val = atol( s );

	if ( val > 255 )
	{
		return( -2 );
	}

	return( val );
}

// --

static void myIPEditClose( void )
{
	IPEditCfg->cfg_IPEditStat	= IPES_Unused;
	IPEditCfg->cfg_IPEditNode	= NULL;

	set( IPEdit_Win, MUIA_Window_Open, FALSE );
}

// --

S32 MUIGUI_IPEditID( struct Config *cfg, U32 id )
{
struct IPNode *node;
U32 active;
S32 oct[4];
S32 i;

	switch( id )
	{
		case GID_IPEdit_OK:
		{
			for( i=0; i<4; i++ )
			{
				oct[i] = myGetOctet( IPEdit_Str[i] );

				if ( oct[i] == -2 )
				{
					goto bailout;
				}
			}

			active = 0;

			get( IPEdit_Cycle, MUIA_Cycle_Active, & active );

			ObtainSemaphore( & cfg->IPSema );

			if ( cfg->cfg_IPEditStat == IPES_Edit )
			{
				node = (PTR) cfg->cfg_IPEditNode;
			}
			else
			{
				node = mem_AllocClr( sizeof( struct IPNode ));

				if ( node )
				{
					List_AddTail( & cfg->IPList, (PTR) node );
				}
			}

			if ( node )
			{
				node->ipn_Type	= ( active ) ? IPT_Block : IPT_Allow;
				node->ipn_A		= oct[0];
				node->ipn_B		= oct[1];
				node->ipn_C		= oct[2];
				node->ipn_D		= oct[3];
			}

			ReleaseSemaphore( & cfg->IPSema );

			myIPEditClose();

			MUIGUI_IPListRefresh( cfg );
			break;
		}

		case GID_IPEdit_Cancel:
		{
			myIPEditClose();
			break;
		}

		default:
		{
			return( FALSE );
		}
	}

bailout:

	return( TRUE );
}

// --

static Object *myOctetStr( void )
{
	return( MUI_NewObject( MUIC_String,
		MUIA_String_Accept,		"0123456789*",
		MUIA_String_MaxLen,		4,
		MUIA_FixWidthTxt,		"***",
	End );
}

// --

S32 MUIGUI_OpenIPEditWindow( struct Config *cfg )
{
struct IPNode *node;
char buf[8];
S32 i;

	if ( ! IPEdit_Win )
	{
		IPEdit_Win = MUI_NewObject( MUIC_Window,
			MUIA_Window_Title,		"Edit IP",
			MUIA_Window_ID,			MAKE_ID( 'I','P','E','D' ),
			WindowContents,			MUI_NewObject( MUIC_Group,

				MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
					MUIA_Group_Horiz,	TRUE,

					MUIA_Group_Child,	IPEdit_Cycle = Cycle( IPTypes ),

					MUIA_Group_Child,	IPEdit_Str[0] = myOctetStr(),
					MUIA_Group_Child,	IPEdit_Str[1] = myOctetStr(),
					MUIA_Group_Child,	IPEdit_Str[2] = myOctetStr(),
					MUIA_Group_Child,	IPEdit_Str[3] = myOctetStr(),
				End,

				MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
					MUIA_Group_Horiz,	TRUE,
					MUIA_Group_SameWidth,	TRUE,

					MUIA_Group_Child,	btn_OK		= SimpleButton( "OK" ),
					MUIA_Group_Child,	btn_Cancel	= SimpleButton( "Cancel" ),
				End,

			End,
		End;

		if ( ! IPEdit_Win )
		{
			goto bailout;
		}

		DoMethod( IPEdit_Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_IPEdit_Cancel );

		DoMethod( btn_OK, MUIM_Notify, MUIA_Pressed, FALSE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_IPEdit_OK );

		DoMethod( btn_Cancel, MUIM_Notify, MUIA_Pressed, FALSE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_IPEdit_Cancel );

		DoMethod( App, OM_ADDMEMBER, IPEdit_Win );
	}

	IPEditCfg = cfg;

	// -- populate from node or defaults

	node = NULL;

	if (( cfg->cfg_IPEditStat == IPES_Edit ) && ( cfg->cfg_IPEditNode ))
	{
		node = (PTR) cfg->cfg_IPEditNode;
	}

	set( IPEdit_Cycle, MUIA_Cycle_Active, ( node && node->ipn_Type == IPT_Block ) ? 1 : 0 );

	for( i=0; i<4; i++ )
	{
	S16 val;

		val = -1;

		if ( node )
		{
			/**/ if ( i == 0 )	val = node->ipn_A;
			else if ( i == 1 )	val = node->ipn_B;
			else if ( i == 2 )	val = node->ipn_C;
			else				val = node->ipn_D;
		}

		if ( val == -1 )
		{
			set( IPEdit_Str[i], MUIA_String_Contents, "*" );
		}
		else
		{
			snprintf( buf, sizeof( buf ), "%d", val );
			set( IPEdit_Str[i], MUIA_String_Contents, buf );
		}
	}

	set( IPEdit_Win, MUIA_Window_Open, TRUE );

	return( FALSE );

bailout:

	return( TRUE );
}

// --

void MUIGUI_CloseIPEditWindow( struct Config *cfg UNUSED )
{
	if ( IPEdit_Win )
	{
		set( IPEdit_Win, MUIA_Window_Open, FALSE );
	}
}

// --
