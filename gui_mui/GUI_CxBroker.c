
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

#ifdef HAVE_CXBROKER

// --

#include "rVNCd.h"

// --

// Bases needed by the CxMsgType()/CxMsgID() calls

struct Library *			CxBase				= NULL;
struct CommoditiesIFace *	ICommodities		= NULL;

struct Hook					BrokerHook;
static U32					BrokerAction		= 0;

#define CXA_APPEAR			1
#define CXA_DISAPPEAR		2

// --

// Called by MUI between its GetMsg()/ReplyMsg() on the broker port.
// MUI replies the message itself, we must not ReplyMsg() it.
// MUI already handles Enable/Disable, Appear/Disappear (iconify) and
// Kill itself; we only need to open/close our windows.

static ULONG BrokerHook_Call( struct Hook *h, Object *obj UNUSED, CxMsg *msg )
{
	struct Config *cfg;

	cfg = (PTR) h->h_Data;

	if ( cfg )
	{
		if ( CxMsgType( msg ) == CXM_COMMAND )
		{
			switch( CxMsgID( msg ))
			{
				case CXCMD_APPEAR:
				case CXCMD_UNIQUE:
				{
					BrokerAction |= CXA_APPEAR;
					break;
				}

				case CXCMD_DISAPPEAR:
				{
					BrokerAction |= CXA_DISAPPEAR;
					break;
				}

				default:
				{
					break;
				}
			}
		}
	}

	return( 0 );
}

// --

S32 MUIGUI_CxBroker_Init( struct Config *cfg )
{
S32 retval;

	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "MUIGUI_CxBroker_Init\n" );
	}

	// --

	retval = FALSE;

	CxBase = OpenLibrary( "commodities.library", 40 );

	if ( ! CxBase )
	{
		Log_PrintF( cfg, LOGTYPE_Warning, "commodities.library not found, disabling CxBroker" );
		goto bailout;
	}

	#ifdef _AOS4_

	ICommodities = (PTR) GetInterface( CxBase, "main", 1, NULL );

	if ( ! ICommodities )
	{
		Log_PrintF( cfg, LOGTYPE_Warning, "commodities.library interface not found, disabling CxBroker" );
		CloseLibrary( CxBase );
		CxBase = NULL;
		goto bailout;
	}

	#endif

	BrokerHook.h_Entry = (ULONG (*)()) BrokerHook_Call;
	BrokerHook.h_Data = cfg;

	retval = TRUE;

bailout:

	return( retval );
}

// --

void MUIGUI_CxBroker_Free( struct Config *cfg UNUSED )
{
	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "MUIGUI_CxBroker_Free\n" );
	}

	// --

	#ifdef _AOS4_

	if ( ICommodities )
	{
		DropInterface( (PTR) ICommodities );
		ICommodities = NULL;
	}

	#endif

	if ( CxBase )
	{
		CloseLibrary( CxBase );
		CxBase = NULL;
	}
}

// --

// Called from GUIFunc_Handle() after MUI input is processed.
// The BrokerHook only sets flags; windows are opened/closed here,
// outside of the MUIM_Application_NewInput dispatch.

void MUIGUI_CxBroker_Handle( struct Config *cfg )
{
S32 cnt;

	if ( BrokerAction & CXA_APPEAR )
	{
		BrokerAction &= ~CXA_APPEAR;

		// Check for Open windows

		for( cnt=0 ; cnt<WIN_LAST ; cnt++ )
		{
			if ( cfg->cfg_WinData[cnt].Status == WINSTAT_Open )
			{
				break;
			}
		}

		// Always open one window, if all are closed

		if ( cnt == WIN_LAST )
		{
			cfg->cfg_WinData[WIN_Main].Status = WINSTAT_Open;
		}

		// Now open windows

		for( cnt=0 ; cnt<WIN_LAST ; cnt++ )
		{
			if (( cfg->cfg_WinData[cnt].OpenWin )
			&&	( cfg->cfg_WinData[cnt].Status != WINSTAT_Close ))
			{
				cfg->cfg_WinData[cnt].OpenWin( cfg );
			}
		}
	}

	if ( BrokerAction & CXA_DISAPPEAR )
	{
		BrokerAction &= ~CXA_DISAPPEAR;

		for( cnt=0 ; cnt<WIN_LAST ; cnt++ )
		{
			if (( cfg->cfg_WinData[cnt].CloseWin )
			&&	( cfg->cfg_WinData[cnt].Status != WINSTAT_Close ))
			{
				cfg->cfg_WinData[cnt].CloseWin( cfg );
			}
		}
	}
}

// --

#endif // HAVE_CXBROKER
