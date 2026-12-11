
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

#ifdef HAVE_AREXX

// --

#include "rVNCd.h"

#include <proto/rexxsyslib.h>
#include <rexx/storage.h>
#include <rexx/errors.h>

// --

#define AREXX_PORTNAME	"RVNCD"

static struct MsgPort *	myARexxPort		= NULL;
U32						ARexxBit		= 0;

struct RxsLib *			RexxSysBase		= NULL;

static struct Config *	ActiveConfig	= NULL;

// --

static void	ARexx_Dispatch(	struct RexxMsg *msg );
static S32	ARexx_IsCmd(		STR word, STR name );

static STR	ARexx_StartServer(		void );
static STR	ARexx_StopServer(		void );
static STR	ARexx_RestartServer(	void );
static STR	ARexx_ServerStatus(		void );
static STR	ARexx_Quit(				void );
static STR	ARexx_ForceQuit(		void );
static STR	ARexx_LoadConfig(		STR file );
static STR	ARexx_SaveConfig(		void );
static STR	ARexx_SaveASConfig(		STR file );
static STR	ARexx_SaveDefaultConfig(void );
static STR	ARexx_Help(				void );

// Ideas!!
// Users connected	.. 0-x .. if we expand it to a real sharing vnc server
// Disconnect user	.. disconnect a client if there is one (pjs)
// query user info	.. eg. ip address, connect time, online time, screen info

// CLIENTS
// QUERY # TYPE
// DISCONNECT #

// --

S32 ARexx_Init( struct Config *cfg )
{
S32 retval;

	// --

	retval = TRUE;

	// We only need rexxsyslib.library for CreateArgstring() so any
	// version will do. If ARexx is not installed we disable support
	// but let the server continue running.

	RexxSysBase = (PTR) OpenLibrary( "rexxsyslib.library", 0 );

	if ( ! RexxSysBase )
	{
		cfg->cfg_Program_DisableARexx = TRUE;
		Log_PrintF( cfg, LOGTYPE_Warning, "ARexx support not available, Disabling ARexx support" );
		goto bailout;
	}

	// --

	ActiveConfig = cfg;

	Forbid();

	if ( FindPort( AREXX_PORTNAME ))
	{
		Permit();
		Log_PrintF( cfg, LOGTYPE_Warning, "ARexx port '%s' already in use, Disabling ARexx support", AREXX_PORTNAME );
		cfg->cfg_Program_DisableARexx = TRUE;
		goto bailout;
	}

	myARexxPort = CreateMsgPort();

	if ( myARexxPort )
	{
		myARexxPort->mp_Node.ln_Name = AREXX_PORTNAME;
		myARexxPort->mp_Node.ln_Pri = 1;
		AddPort( myARexxPort );

		ARexxBit = 1L << myARexxPort->mp_SigBit;
	}
	else
	{
		Permit();
		Log_PrintF( cfg, LOGTYPE_Warning, "Error creating ARexx port, Disabling ARexx support" );
		cfg->cfg_Program_DisableARexx = TRUE;
		goto bailout;
	}

	Permit();

	Log_PrintF( cfg, LOGTYPE_Info, "ARexx host '%s' ready", AREXX_PORTNAME );

bailout:

	return( retval );
}

// --

void ARexx_Free( struct Config *cfg UNUSED )
{
	if ( myARexxPort )
	{
		struct RexxMsg *msg;

		Forbid();
		RemPort( myARexxPort );
		Permit();

		// Reply any pending messages
		while (( msg = (struct RexxMsg *) GetMsg( myARexxPort )))
		{
			msg->rm_Result1 = RC_FATAL;
			ReplyMsg( & msg->rm_Node );
		}

		DeleteMsgPort( myARexxPort );
		myARexxPort = NULL;
		ARexxBit = 0;
	}

	if ( RexxSysBase )
	{
		CloseLibrary( (PTR) RexxSysBase );
		RexxSysBase = NULL;
	}
}

// --

void ARexx_Sync( struct Config *cfg )
{
	if ( cfg->cfg_Program_DisableARexx )
	{
		if ( ARexxBit )
		{
			ARexx_Free( cfg );
		}
	}
	else if ( ! ARexxBit )
	{
		ARexx_Init( cfg );
	}
}

// --

void ARexx_Handle( struct Config *cfg UNUSED )
{
struct Message *msg;

	while (( msg = GetMsg( myARexxPort )))
	{
		if ( IsRexxMsg( (struct RexxMsg *) msg ))
		{
			ARexx_Dispatch( (struct RexxMsg *) msg );
		}
		else
		{
			ReplyMsg( msg );
		}
	}
}

// --

static void ARexx_Dispatch( struct RexxMsg *msg )
{
char		buf[512];
STRPTR		cmd;
STRPTR		arg;
STR			result;
S32			rc;
ULONG		len;

	result = NULL;
	rc = RC_OK;

	if ( msg->rm_Args[0] == NULL )
	{
		rc = RC_ERROR;
		goto reply;
	}

	Log_PrintF( ActiveConfig, LOGTYPE_Info, "ARexx command: '%s' action=%08lx", msg->rm_Args[0], msg->rm_Action );

	// rm_Args[0] holds the entire command line as typed, copy it
	// into a local buffer before parsing so we don't modify the
	// original argstring.

	len = strlen( msg->rm_Args[0] );

	if ( len > ( sizeof( buf ) - 1 ))
	{
		len = sizeof( buf ) - 1;
	}

	memcpy( buf, msg->rm_Args[0], len );
	buf[len] = 0;

	// Skip leading blanks

	cmd = buf;

	while (( *cmd == ' ' ) || ( *cmd == '\t' ))
	{
		cmd++;
	}

	// Find the end of the command word

	arg = cmd;

	while (( *arg ) && ( *arg != ' ' ) && ( *arg != '\t' ))
	{
		arg++;
	}

	if ( *arg )
	{
		*arg++ = 0;
	}

	// The rest is the argument string, trim leading/trailing blanks

	while (( *arg == ' ' ) || ( *arg == '\t' ))
	{
		arg++;
	}

	len = strlen( arg );

	while (( len > 0 ) && (( arg[len - 1] == ' ' ) || ( arg[len - 1] == '\t' )))
	{
		arg[--len] = 0;
	}

	// Strip one layer of surrounding quotes from the argument

	if (( len > 1 ) && (( arg[0] == '"' ) || ( arg[0] == '\'' )))
	{
		if ( arg[len - 1] == arg[0] )
		{
			arg[len - 1] = 0;
			arg++;
			len -= 2;
		}
	}

	if ( len == 0 )
	{
		arg = NULL;
	}

	// --

	/**/ if ( ARexx_IsCmd( cmd, "STARTSERVER" ))
	{
		result = ARexx_StartServer();
	}
	else if ( ARexx_IsCmd( cmd, "STOPSERVER" ))
	{
		result = ARexx_StopServer();
	}
	else if ( ARexx_IsCmd( cmd, "RESTARTSERVER" ))
	{
		result = ARexx_RestartServer();
	}
	else if ( ARexx_IsCmd( cmd, "SERVERSTATUS" ))
	{
		result = ARexx_ServerStatus();
	}
	else if ( ARexx_IsCmd( cmd, "QUIT" ))
	{
		result = ARexx_Quit();
	}
	else if ( ARexx_IsCmd( cmd, "FORCEQUIT" ))
	{
		result = ARexx_ForceQuit();
	}
	else if ( ARexx_IsCmd( cmd, "LOADCONFIG" ))
	{
		result = ARexx_LoadConfig( arg );
	}
	else if ( ARexx_IsCmd( cmd, "SAVECONFIG" ))
	{
		result = ARexx_SaveConfig();
	}
	else if ( ARexx_IsCmd( cmd, "SAVEASCONFIG" ))
	{
		result = ARexx_SaveASConfig( arg );
	}
	else if ( ARexx_IsCmd( cmd, "SAVEDEFAULTCONFIG" ))
	{
		result = ARexx_SaveDefaultConfig();
	}
	else if ( ARexx_IsCmd( cmd, "SCREENS" ))
	{
		result = Func_ScreenList();
	}
	else if ( ARexx_IsCmd( cmd, "SCREEN" ))
	{
		if ( Func_ScreenSelect( ActiveConfig, arg ))
		{
			result = "Successful";
		}
		else
		{
			result = "Failed";
		}
	}
	else if ( ARexx_IsCmd( cmd, "HELP" ))
	{
		result = ARexx_Help();
	}
	else
	{
		rc = RC_ERROR;
		result = "Unknown command";
	}

reply:

	msg->rm_Result1 = rc;
	msg->rm_Result2 = 0;

	// Some ARexx versions do not set RXFF_RESULT in rm_Action but still
	// return rm_Result2 as the RESULT string, so always attach it.

	if (( rc == 0 ) && ( result != NULL ))
	{
		msg->rm_Result2 = (LONG) CreateArgstring( result, strlen( result ));
		msg->rm_Action |= RXFF_RESULT;
	}

	ReplyMsg( & msg->rm_Node );
}

// --

static S32 ARexx_IsCmd( STR word, STR name )
{
	return(( strlen( word ) == strlen( name )) && ( Func_Strnicmp( word, name, strlen( name )) == 0 ));
}

// --

static STR ARexx_StartServer( void )
{
	if ( StartServer( ActiveConfig ))
	{
		return( "Failed" );
	}

	return( "Successful" );
}

// --

static STR ARexx_StopServer( void )
{
	if ( StopServer( ActiveConfig ))
	{
		return( "Failed" );
	}

	return( "Successful" );
}

// --

static STR ARexx_RestartServer( void )
{
	if ( RestartServer( ActiveConfig ))
	{
		return( "Failed" );
	}

	return( "Successful" );
}

// --

static STR ARexx_ServerStatus( void )
{
	/**/ if ( ActiveConfig->cfg_ServerStatus == PROCESS_Stopped )
	{
		return( "Stopped" );
	}
	else if ( ActiveConfig->cfg_ServerStatus == PROCESS_Starting )
	{
		return( "Starting" );
	}
	else if ( ActiveConfig->cfg_ServerStatus == PROCESS_Running )
	{
		return( "Running" );
	}
	else if ( ActiveConfig->cfg_ServerStatus == PROCESS_Stopping )
	{
		return( "Shutting down" );
	}

	return( "Unknown" );
}

// --

static STR ARexx_Quit( void )
{
	Func_Quit( ActiveConfig );

	return( "Exiting Program" );
}

// --

static STR ARexx_ForceQuit( void )
{
	Func_ForceQuit( ActiveConfig );

	return( "Exiting Program" );
}

// --

static STR ARexx_LoadConfig( STR file )
{
struct CommandMessage *cmsg;
S32 err;

	if ( file == NULL )
	{
		return( "Failed" );
	}

	Config_Reset( ActiveConfig );
	err = Config_Read( ActiveConfig, file, TRUE );

	if ( err )
	{
		Log_PrintF( ActiveConfig, LOGTYPE_Error, "Failed to load '%s' Config file", FilePart( file ));
		return( "Failed" );
	}

	Log_PrintF( ActiveConfig, LOGTYPE_Info, "Config file '%s' loaded", FilePart( file ) );

	if ( ActiveGUI.Refresh_Settings )
	{
		ActiveGUI.Refresh_Settings( ActiveConfig );
	}

	if ( ActiveGUI.Check_Settings )
	{
		#ifdef DEBUG
		ActiveGUI.Check_Settings( ActiveConfig, __FILE__, __LINE__ );
		#else
		ActiveGUI.Check_Settings( ActiveConfig );
		#endif
	}

	// --

	cmsg = mem_AllocClr( sizeof( struct CommandMessage ) );

	if ( cmsg )
	{
		cmsg->cm_Command = CMD_RefreshGUI;

		MsgPort_PutMsg( & CmdMsgPort, & cmsg->cm_Message );
	}

	return( "Successful" );
}

// --

static STR ARexx_SaveConfig( void )
{
	Config_Save( ActiveConfig, ActiveConfig->cfg_Config_Filename );

	return( "Successful" );
}

// --

static STR ARexx_SaveASConfig( STR file )
{
	if ( file == NULL )
	{
		return( "Failed" );
	}

	Config_Save( ActiveConfig, file );

	return( "Successful" );
}

// --

static STR ARexx_SaveDefaultConfig( void )
{
	Config_Save( ActiveConfig, NULL );

	return( "Successful" );
}

// --

static STR ARexx_Help( void )
{
	return(
	"STARTSERVER"
	" STOPSERVER"
	" RESTARTSERVER"
	" SERVERSTATUS"
	" QUIT"
	" FORCEQUIT"
	" LOADCONFIG <file>"
	" SAVECONFIG"
	" SAVEASCONFIG <file>"
	" SAVEDEFAULTCONFIG"
	" SCREENS"
	" SCREEN <name|#n>"
	" HELP"
	);
}

// --

#endif // HAVE_AREXX
