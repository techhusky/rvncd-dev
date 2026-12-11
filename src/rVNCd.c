
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

STR							OrgTaskName			= NULL;
struct Task *				Program_Task		= NULL;
struct WBStartup *			ProgramWB			= NULL;

S32 Program_Running	 = FALSE;
U32 Program_SigFlags = 0;
U32 Program_SigMask	 = 0;
S32 Program_Signal	 = 0;

static const USED STR MyVersion = VERSTAG;

struct VNCList			 LogStringList;
struct VNCList			 KeyLoggerList;
struct CommandEncoding * ActiveEncoding = NULL;

// --

int
main ( S32 argc, STR * argv )
{
	struct Config * cfg;
	struct Task *	task;
	U32				mask;
	BPTR			olddir;
	BPTR			newdir;

	cfg = NULL;

	// -- Program Duplication Check

	Forbid ();

	Program_Task				  = FindTask ( NULL );
	OrgTaskName					  = Program_Task->tc_Node.ln_Name;
	Program_Task->tc_Node.ln_Name = "<NULL>";

	task = FindTask ( "rVNCd" );

	if ( task )
	{
		Program_Task->tc_Node.ln_Name = OrgTaskName;
		Signal ( task, SIGBREAKF_CTRL_D | SIGBREAKF_CTRL_E );
		Permit ();
		// Can't use SHELLPRINT here
		printf( "rVNCd is already running\n" );
		return( 0 );
	}

	Program_Task->tc_Node.ln_Name = "rVNCd";

	Permit ();

	// --
	// If running from CLI, DoVerbose defaults to 1
	// so WB don't get the 'Loading '%s' config..' message pr default

	if ( ( (struct Process *)Program_Task )->pr_CLI )
	{
		DoVerbose = 1;
	}

	// --

	Program_Signal	= AllocSignal ( -1 );
	Program_SigMask = 1UL << Program_Signal;

	// --

	// Disable CTRL+C in c lib
	signal ( SIGINT, SIG_IGN );

#ifndef _AOS4_
	// Classic legacy VNC challenge generator.
	srand ( time ( NULL ) );
#endif

	// Set Default Dir to progdir:
	newdir = Lock ( "progdir:", ACCESS_READ );
	olddir = SETCURRENTDIR ( newdir );

	List_Init ( &KeyLoggerList );
	List_Init ( &LogStringList );

	InitSemaphore ( &ActionSema );

	// ----
	// Start Shell Buffer
	if ( ! SHELLBUF_INIT () )
	{
		goto bailout;
	}

	// ----
	// Parse Config

	cfg = Config_Init ();

	if ( ! cfg )
	{
		SHELLBUF_PRINTF ( "Error creating Config struct\n" );
		goto bailout;
	}

	if ( Config_Parse ( cfg, argc, argv ) )
	{
		SHELLBUF_PRINTF ( "Error parsing Config file\n" );
		goto bailout;
	}

	// ----
	// Commands

	if ( ! Cmd_Init ( cfg ) )
	{
		goto bailout;
	}

	// ----
	// Basic System

	if ( ! System_Startup ( cfg ) )
	{
		SHELLBUF_PRINTF ( "System_Startup() failed\n" );
		goto bailout;
	}

	if ( cfg->cfg_LogProgramStart )
	{
		Log_PrintF ( cfg, LOGTYPE_Info | LOGTYPE_Event, "Program : v%ld.%ld : Starting up .. ", VERSION, REVISION );
	}

	// ----
	// Start Shell Buffer Process
	if ( myStart_ShellBuf ( cfg ) )
	{
		SHELLBUF_PRINTF ( "myStart_ShellBuf() failed\n" );
		goto bailout;
	}

	// ----
	// Application

	ProgramWB = ( argc == 0 ) ? (PTR) argv : NULL;

	#ifdef HAVE_APPLIB

	if ( ! App_Init( cfg, ProgramWB ))
	{
		SHELLBUF_PRINTF ( "App_Init() failed\n" );
		goto bailout;
	}

#endif // HAVE_APPLIB

	// ----
	// GUI

	if ( ( ! cfg->cfg_Program_DisableGUI ) && ( ActiveGUI.GUI_Init ) )
	{
		if ( ! ActiveGUI.GUI_Init ( cfg ) )
		{
			SHELLBUF_PRINTF ( "GUI_Init() failed\n" );
			goto bailout;
		}
	}

	// ----
	// ARexx
	// (AOS4 MUI has ARexx built in, the makefile does not define
	// HAVE_AREXX for that combination, so no GUI guard is needed here)
	#ifdef HAVE_AREXX

	if ( ! cfg->cfg_Program_DisableARexx )
	{
		if ( ! ARexx_Init ( cfg ) )
		{
			SHELLBUF_PRINTF ( "ARexx_Init() failed\n" );
			goto bailout;
		}
	}

#endif // HAVE_AREXX

#ifndef GUI_MUI
	// MUI have CxBroker buildin

	// ----
	// CxBroker
	#ifdef HAVE_CXBROKER

	if ( ! cfg->cfg_Program_DisableCxBroker )
	{
		if ( ! CxBroker_Init ( cfg ) )
		{
			SHELLBUF_PRINTF ( "CxBroker_Init() failed\n" );
			goto bailout;
		}
	}

#endif // HAVE_CXBROKER
// --
#endif // GUI_MUI

	// --
	// Patch Beep
	if ( 1 )
	{
		Beep_Patch_Install ( cfg );
	}

	// ----
	// Start GUI

	if ( cfg->cfg_ActionsProgramStartEnable )
	{
		DoAction_ProgramStart ( cfg );
	}

#ifdef WIN_LAST
	if ( ! cfg->cfg_Program_DisableGUI )
	{

#ifdef WIN_Main
		cfg->cfg_WinData[WIN_Main].Status = cfg->MainWinState;
#endif

		for ( S32 cnt = 0; cnt < WIN_LAST; cnt++ )
		{
			if ( ( cfg->cfg_WinData[cnt].OpenWin ) && ( cfg->cfg_WinData[cnt].Status != WINSTAT_Close ) )
			{
				cfg->cfg_WinData[cnt].OpenWin ( cfg );
			}
		}
	}
#endif

	// ----
	// Start Server

	if ( cfg->AutoStart )
	{
		StartServer ( cfg );
	}

	// ----
	// Start Timer

	Timer_Start ();

	// ----
	// Main Loop

	Program_Running = TRUE;

	while ( Program_Running )
	{
		mask = SIGBREAKF_CTRL_D | SIGBREAKF_CTRL_E | SIGBREAKF_CTRL_C |

#ifdef HAVE_APPLIB
			   AppBit |
#endif // HAVE_APPLIB

				#ifdef HAVE_AREXX
				ARexxBit |
				#endif // HAVE_AREXX

				#ifndef GUI_MUI
				#ifdef HAVE_CXBROKER
				CxBrokerMsgPort.vmp_SignalBit |
				#endif // HAVE_CXBROKER
				#endif // GUI_MUI

			   Program_SigMask | ActiveGUI.gui_SignalBits | CmdMsgPort.vmp_SignalBit | TimerMsgPort.vmp_SignalBit;

		mask = Wait ( mask );

		// VBCC's clib do not like we use CTRL+C
		// SIGINT is ignored above so stdio wont abort,
		// but handle the break signal ourself so the
		// program can always be killed from CLI.
		if ( mask & SIGBREAKF_CTRL_C )
		{
			Func_Quit ( cfg );
		}

#if defined( _AOS3_ ) && defined( GUI_NONE )
		// BREAK <process> D requests orderly shutdown on Classic headless builds.
		if ( ( mask & ( SIGBREAKF_CTRL_D | SIGBREAKF_CTRL_E ) ) == SIGBREAKF_CTRL_D )
		{
			Func_ForceQuit ( cfg );
		}
#endif

		if ( ( mask & ( SIGBREAKF_CTRL_D | SIGBREAKF_CTRL_E ) ) == ( SIGBREAKF_CTRL_D | SIGBREAKF_CTRL_E ) )
		{
			// Someone tryed to start us again.

			if ( DoVerbose > 2 )
			{
				SHELLBUF_PRINTF( "Reopen request\n" );
			}

			#ifdef WIN_Main
			cfg->cfg_WinData[WIN_Main].Status = WINSTAT_Open;

			if ( cfg->cfg_WinData[WIN_Main].OpenWin )
			{
				cfg->cfg_WinData[WIN_Main].OpenWin ( cfg );
			}
#endif // WIN_Main
		}

		if ( mask & Program_SigMask )
		{
			U32 flags		 = Program_SigFlags;
			Program_SigFlags = 0;

			if ( ( flags & PRGFLAG_Refresh_Settings ) && ( ActiveGUI.Check_Settings ) )
			{
				ActiveGUI.Check_Settings ( cfg );
			}

			if ( ( flags & PRGFLAG_Refresh_Status ) && ( ActiveGUI.Server_Status_Change ) )
			{
				ActiveGUI.Server_Status_Change ( cfg, cfg->cfg_ServerStatus );
			}
		}

#ifdef HAVE_APPLIB
		if ( mask & AppBit )
		{
			App_Handle ( cfg );
		}
#endif // HAVE_APPLIB

		#ifdef HAVE_AREXX
		if ( mask & ARexxBit )
		{
			ARexx_Handle ( cfg );
		}
		#endif // HAVE_AREXX

#ifndef GUI_MUI
		// MUI have CxBroker buildin
		#ifdef HAVE_CXBROKER
		if ( mask & CxBrokerMsgPort.vmp_SignalBit )
		{
			CxBroker_Handle ( cfg );
		}
		#endif // HAVE_CXBROKER
#endif // GUI_MUI

		if ( mask & ActiveGUI.gui_SignalBits )
		{
			if ( ActiveGUI.GUI_Handle )
			{
				ActiveGUI.GUI_Handle ( cfg );
			}
		}

		if ( mask & CmdMsgPort.vmp_SignalBit )
		{
			Cmd_Handle ( cfg );
		}

		if ( mask & TimerMsgPort.vmp_SignalBit )
		{
			Timer_Handle ( cfg );
		}

		#ifdef HAVE_AREXX
		// Reconcile ARexx state with cfg_Program_DisableARexx
		// in case it was changed while running
		ARexx_Sync( cfg );
		#endif // HAVE_AREXX
	}

	// --

	SHELLBUF_FLUSH ();

	Timer_Stop ();

	// -- --

	SHELLBUF_FLUSH ();

	StopServer ( cfg );

	// -- --

bailout:

	SHELLBUF_FLUSH ();

	// --

	if ( cfg )
	{
		Beep_Patch_Remove ( cfg );

		if ( cfg->cfg_ActionsProgramStopEnable )
		{
			DoAction_ProgramStop ( cfg );
		}

		if ( cfg->cfg_LogProgramStop )
		{
			Log_PrintF ( cfg, LOGTYPE_Info | LOGTYPE_Event, "Program : Shutting down .." );
		}

		for ( S32 cnt = 0; cnt < WIN_LAST; cnt++ )
		{
			if ( ( cfg->cfg_WinData[cnt].CloseWin ) && ( cfg->cfg_WinData[cnt].Status != WINSTAT_Close ) )
			{
				cfg->cfg_WinData[cnt].CloseWin ( cfg );
			}
		}

		#ifdef HAVE_AREXX
		ARexx_Free( cfg );
		#endif // HAVE_AREXX

#ifndef GUI_MUI
		// MUI have CxBroker buildin
		#ifdef HAVE_CXBROKER
		CxBroker_Free( cfg );
		#endif // HAVE_CXBROKER
#endif // GUI_MUI

		if ( ActiveEncoding )
		{
			mem_Free ( ActiveEncoding );
			ActiveEncoding = NULL;
		}

#ifdef HAVE_APPLIB
		App_Free ();
#endif // HAVE_APPLIB

		Cmd_Free ();

		if ( ActiveGUI.GUI_Free )
		{
			ActiveGUI.GUI_Free ( cfg );
		}

		// ----
		// Stop Shell Buffer Process
		myStop_ShellBuf ( cfg );

		// Also Free's config
		System_Shutdown ( cfg );
	}

	// ----
	// Release Buffer
	SHELLBUF_FREE ();

	// --

	FreeSignal ( Program_Signal );

	// --

	SETCURRENTDIR ( olddir );
	UnLock ( newdir );

	Program_Task->tc_Node.ln_Name = OrgTaskName;

	return ( 0 );
}

// --
