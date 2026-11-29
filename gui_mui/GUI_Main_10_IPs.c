
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

static Object *IPListObj;
static Object *btn_Edit;
static Object *btn_Delete;
static Object *btn_Up;
static Object *btn_Down;

static struct Config *IPCfg;

struct IPLabel
{
	struct Node		node;
	STR				str;
};

static struct VNCList IPLabels;

// --

static void myIPFreeLabels( void )
{
struct IPLabel *lbl;

	while(( lbl = (PTR) List_RemHead( & IPLabels )))
	{
		if ( lbl->str )
		{
			mem_Free( lbl->str );
		}

		mem_Free( lbl );
	}
}

// --

static struct IPNode *myIPNodeAt( struct Config *cfg, U32 idx )
{
struct IPNode *node;

	ObtainSemaphore( & cfg->IPSema );
	node = (PTR) List_GetHead( & cfg->IPList );

	while(( node ) && ( idx-- ))
	{
		node = (PTR) List_GetNext( (PTR) node );
	}

	ReleaseSemaphore( & cfg->IPSema );

	return( node );
}

// --

static U32 myIPActivePos( void )
{
U32 pos;

	pos = 0;

	if ( IPListObj )
	{
		get( IPListObj, MUIA_NList_Active, & pos );
	}
	else
	{
		pos = -1;
	}

	return( pos );
}

static void myIPUpdateButtons( void )
{
U32 pos;
U32 total;

	pos		= myIPActivePos();
	total	= 0;

	get( IPListObj, MUIA_NList_Entries, & total );

	set( btn_Edit,		MUIA_Disabled, ( pos == (U32) -1 ));
	set( btn_Delete,	MUIA_Disabled, ( pos == (U32) -1 ));
	set( btn_Up,		MUIA_Disabled, ( pos == (U32) -1 ) || ( pos == 0 ));
	set( btn_Down,		MUIA_Disabled, ( pos == (U32) -1 ) || ( pos >= total - 1 ));
}

// --

void MUIGUI_IPListRefresh( struct Config *cfg )
{
struct IPNode *node;
char str[64];
S32 len;

	if ( ! IPListObj )
	{
		goto bailout;
	}

	set( IPListObj, MUIA_NList_Quiet, TRUE );
	DoMethod( IPListObj, MUIM_NList_Clear );

	myIPFreeLabels();

	ObtainSemaphore( & cfg->IPSema );
	node = (PTR) List_GetHead( & cfg->IPList );

	while( node )
	{
		/**/ if ( node->ipn_Type == IPT_Allow )	sprintf( str, "Allow : " );
		else if ( node->ipn_Type == IPT_Block )	sprintf( str, "Block : " );
		else									sprintf( str, "Unknown : " );

		len = strlen( str );

		/**/ if ( node->ipn_A == -1 )	sprintf( & str[len], "*." );
		else							sprintf( & str[len], "%d.", node->ipn_A );

		len = strlen( str );

		/**/ if ( node->ipn_B == -1 )	sprintf( & str[len], "*." );
		else							sprintf( & str[len], "%d.", node->ipn_B );

		len = strlen( str );

		/**/ if ( node->ipn_C == -1 )	sprintf( & str[len], "*." );
		else							sprintf( & str[len], "%d.", node->ipn_C );

		len = strlen( str );

		/**/ if ( node->ipn_D == -1 )	sprintf( & str[len], "*" );
		else							sprintf( & str[len], "%d", node->ipn_D );

		struct IPLabel *lbl;

		lbl = mem_AllocClr( sizeof( struct IPLabel ));

		if ( lbl )
		{
			lbl->str = mem_AllocClr( strlen( str ) + 1 );

			if ( lbl->str )
			{
				strcpy( lbl->str, str );
				List_AddTail( & IPLabels, (PTR) lbl );

				DoMethod( IPListObj, MUIM_NList_InsertSingle, lbl->str, -1, MUIV_NList_Insert_Bottom, 0 );
			}
			else
			{
				mem_Free( lbl );
			}
		}

		node = (PTR) List_GetNext( (PTR) node );
	}

	ReleaseSemaphore( & cfg->IPSema );

	set( IPListObj, MUIA_NList_Quiet, FALSE );

	myIPUpdateButtons();

bailout:

	return;
}

// --

static void myIPDoEdit( void )
{
struct IPNode *node;
U32 pos;

	pos = myIPActivePos();

	if ( pos == (U32) -1 )
	{
		return;
	}

	node = myIPNodeAt( IPCfg, pos );

	if ( node )
	{
		IPCfg->cfg_IPEditStat	= IPES_Edit;
		IPCfg->cfg_IPEditNode	= (PTR) node;

		MUIGUI_OpenIPEditWindow( IPCfg );
	}
}

static void myIPMove( S32 dir )
{
struct IPNode *node;
struct Node *other;
U32 pos;
U32 newpos;

	pos = myIPActivePos();

	if ( pos == (U32) -1 )
	{
		return;
	}

	node = myIPNodeAt( IPCfg, pos );

	if ( ! node )
	{
		return;
	}

	other = ( dir < 0 ) ? List_GetPrev( (PTR) node ) : List_GetNext( (PTR) node );

	if ( ! other )
	{
		return;
	}

	ObtainSemaphore( & IPCfg->IPSema );

	if ( dir < 0 )
	{
		Remove( other );
		List_Insert( & IPCfg->IPList, other, (PTR) node );
	}
	else
	{
		Remove( (PTR) node );
		List_Insert( & IPCfg->IPList, (PTR) node, other );
	}

	ReleaseSemaphore( & IPCfg->IPSema );

	newpos = pos + dir;

	MUIGUI_IPListRefresh( IPCfg );

	set( IPListObj, MUIA_NList_Active, newpos );
	set( IPListObj, MUIA_NList_First, newpos );

	myIPUpdateButtons();
}

// --

S32 MUIGUI_IPsID( struct Config *cfg, U32 id )
{
struct IPNode *node;
U32 pos;

	switch( id )
	{
		case GID_IP_Select:
		{
			myIPUpdateButtons();
			break;
		}

		case GID_IP_Add:
		{
			cfg->cfg_IPEditStat	= IPES_Add;
			cfg->cfg_IPEditNode	= NULL;

			MUIGUI_OpenIPEditWindow( cfg );
			break;
		}

		case GID_IP_Edit:
		{
			myIPDoEdit();
			break;
		}

		case GID_IP_Delete:
		{
			pos = myIPActivePos();

			if ( pos != (U32) -1 )
			{
				node = myIPNodeAt( cfg, pos );

				if ( node )
				{
					ObtainSemaphore( & cfg->IPSema );
					Remove( (PTR) node );
					ReleaseSemaphore( & cfg->IPSema );

					mem_Free( node );
				}
			}

			MUIGUI_IPListRefresh( cfg );
			break;
		}

		case GID_IP_Up:
		{
			myIPMove( -1 );
			break;
		}

		case GID_IP_Down:
		{
			myIPMove( 1 );
			break;
		}

		default:
		{
			return( FALSE );
		}
	}

	return( TRUE );
}

// --

static Object *IPButton( STR label, U32 gid )
{
Object *o;

	o = SimpleButton( label );

	if ( o )
	{
		DoMethod( o, MUIM_Notify, MUIA_Pressed, FALSE,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, gid );
	}

	return( o );
}

// --

Object *GUI_Main_10_IPs_Page( struct Config *cfg )
{
Object *o;

	IPCfg = cfg;

	List_Init( & IPLabels );

	o = MUI_NewObject( MUIC_Group,

		MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
			MUIA_Frame,			MUIV_Frame_Group,
			MUIA_FrameTitle,	"IP List",

			MUIA_Group_Child,	MUI_NewObject( MUIC_NListview,
				MUIA_NListview_NList,	IPListObj = MUI_NewObject( MUIC_NList,
				End,
			End,

			MUIA_Group_Child,	MUI_NewObject( MUIC_Group,
				MUIA_Group_Horiz,	TRUE,
				MUIA_Group_SameWidth, TRUE,

				MUIA_Group_Child,	IPButton( "Add",	GID_IP_Add ),
				MUIA_Group_Child,	btn_Edit   = IPButton( "Edit",	GID_IP_Edit ),
				MUIA_Group_Child,	btn_Delete = IPButton( "Delete",	GID_IP_Delete ),
				MUIA_Group_Child,	btn_Up	   = IPButton( "Up",		GID_IP_Up ),
				MUIA_Group_Child,	btn_Down   = IPButton( "Down",	GID_IP_Down ),
			End,
		End,

	End;

	if ( IPListObj )
	{
		DoMethod( IPListObj, MUIM_Notify, MUIA_NList_Active, MUIV_EveryTime,
			MUIV_Notify_Application, 2, MUIM_Application_ReturnID, GID_IP_Select );

		MUIGUI_IPListRefresh( cfg );
	}

	return( o );
}

// --
