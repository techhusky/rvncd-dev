
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

#include <dos/rdargs.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>

// --

S32	DoVerboseLocked	= FALSE;
S32	DoVerbose = 0;

// --

static void Config_Usage( void )
{
	SHELLBUF_PRINTF( "\n" );
	SHELLBUF_PRINTF( "Usage: rVNCd [options]\n" );
	SHELLBUF_PRINTF( "\n" );
	SHELLBUF_PRINTF( "Options:\n" );
	SHELLBUF_PRINTF( "\n" );
	SHELLBUF_PRINTF( "  VERBOSE=<0-3>   Set output verbose level\n" );
	SHELLBUF_PRINTF( "  CONFIG=<file>   Specify the config file\n" );
	SHELLBUF_PRINTF( "  PORT=<port>     Specify the network port to listen on\n" );
	SHELLBUF_PRINTF( "  SCREEN=<name>   Screen to capture (\"#n\" = screen list index)\n" );
	SHELLBUF_PRINTF( "  KEYBOARD=<name> Keyboard map (\"Mac\" = Mac client keymap)\n" );

	#ifdef __HAVE__RVNCD__GUI__
	SHELLBUF_PRINTF( "  NOGUI           Disables GUI\n" );
	SHELLBUF_PRINTF( "  SHOWGUI         Opens the GUI window at startup\n" );
	#endif // __HAVE__RVNCD__GUI__

	#ifdef HAVE_AREXX
	SHELLBUF_PRINTF( "  NOAREXX         Disables ARexx\n" );
	#endif // HAVE_AREXX

	#ifdef HAVE_CXBROKER
	SHELLBUF_PRINTF( "  NOCXBROKER      Disables Commodities Broker\n" );
	#endif // HAVE_CXBROKER

	SHELLBUF_PRINTF( "  HELP            Display this help message\n" );
	SHELLBUF_PRINTF( "\n" );
	SHELLBUF_PRINTF( "When started from Workbench, icon tooltypes\n" );
	SHELLBUF_PRINTF( "are used instead of command line arguments.\n" );
	SHELLBUF_PRINTF( "\n" );
}

// --

enum
{
	ARG_CONFIG = 0,
	ARG_PORT,
	ARG_VERBOSE,

	#ifdef __HAVE__RVNCD__GUI__
	ARG_NOGUI,
	ARG_SHOWGUI,
	#endif // __HAVE__RVNCD__GUI__

	#ifdef HAVE_AREXX
	ARG_NOAREXX,
	#endif // HAVE_AREXX

	#ifdef HAVE_CXBROKER
	ARG_NOCXBROKER,
	#endif // HAVE_CXBROKER

	ARG_SCREEN,
	ARG_KEYBOARD,
	ARG_HELP,
	ARG_LAST
};

static const STR ArgTemplate =
	"CONFIG/K,"
	"PORT/N/K,"
	"VERBOSE/N/K,"

	#ifdef __HAVE__RVNCD__GUI__
	"NOGUI/S,"
	"SHOWGUI/S,"
	#endif // __HAVE__RVNCD__GUI__

	#ifdef HAVE_AREXX
	"NOAREXX/S,"
	#endif // HAVE_AREXX

	#ifdef HAVE_CXBROKER
	"NOCXBROKER/S,"
	#endif // HAVE_CXBROKER

	"SCREEN/K,"
	"KEYBOARD/K,"
	"HELP/S";

static struct RDArgs *	ParsedRD	= NULL;
static LONG				ParsedArgs[ ARG_LAST ];
static LONG				WBToolNums[ ARG_LAST ];
static struct DiskObject *	WBToolDObj	= NULL;

// --

static S32 WBStricmp( STR a, STR b )
{
S32 ca;
S32 cb;

	while( 1 )
	{
		ca = tolower( (U8) * a++ );
		cb = tolower( (U8) * b++ );

		if (( ca != cb ) || ( ! ca ))
		{
			return( ca == cb );
		}
	}
}

// --

struct WBToolArg
{
	STR				Name;
	U32				ArgID;
	U32				Type;	// 'K' = string, 'N' = number, 'S' = switch
};

static const struct WBToolArg WBToolArgs[] =
{
	{ "CONFIG",		ARG_CONFIG,		'K' },
	{ "PORT",		ARG_PORT,		'N' },
	{ "VERBOSE",	ARG_VERBOSE,	'N' },

	#ifdef __HAVE__RVNCD__GUI__
	{ "NOGUI",		ARG_NOGUI,		'S' },
	{ "SHOWGUI",	ARG_SHOWGUI,	'S' },
	#endif // __HAVE__RVNCD__GUI__

	#ifdef HAVE_AREXX
	{ "NOAREXX",	ARG_NOAREXX,	'S' },
	#endif // HAVE_AREXX

	#ifdef HAVE_CXBROKER
	{ "NOCXBROKER",	ARG_NOCXBROKER,	'S' },
	#endif // HAVE_CXBROKER

	{ "SCREEN",		ARG_SCREEN,		'K' },
	{ "KEYBOARD",	ARG_KEYBOARD,	'K' },
	{ "HELP",		ARG_HELP,		'S' },

	{ NULL, 0, 0 }
};

// --

static S32 WBToolValueOff( STR val )
{
	// Switch tooltypes : presence enables, "0"/"false" disables

	if ( ! val )
	{
		return( TRUE );
	}

	while( *val == ' ' )
	{
		val++;
	}

	if (( val[0] == '0' ) && ( val[1] == 0 ))
	{
		return( FALSE );
	}

	if (( tolower( (U8) val[0] ) == 'f' ) && WBStricmp( val, "false" ))
	{
		return( FALSE );
	}

	return( TRUE );
}

// --

// Parse icon tooltypes ("KEYWORD=value") into ParsedArgs,
// using the same argument ids as the command line template.
// Only valid when started from Workbench (argc == 0).

static void Config_WBToolTypes( STR *argv )
{
struct WBStartup *wb;
struct DiskObject *dobj;
const struct WBToolArg *ta;
STRPTR *tt;
STR eq;
STR val;
STR kwbuf;
BPTR olddir;
S32 i;
S32 klen;
S32 ownicon;

	if ( ! argv )
	{
		return;
	}

	wb = (struct WBStartup *) argv;

	if (( ! wb->sm_ArgList ) || ( wb->sm_NumArgs < 1 ))
	{
		return;
	}

	// -- icon.library may not be open yet (Config runs before System_Startup)

	ownicon = FALSE;

	if ( ! IconBase )
	{
		IconBase = (PTR) OpenLibrary( "icon.library", 39 );

		if ( IconBase )
		{
			ownicon = TRUE;
		}
	}

	if ( ! IconBase )
	{
		return;
	}

	// -- Get the DiskObject of the icon we were started from

	olddir = CurrentDir( wb->sm_ArgList[0].wa_Lock );

	dobj = GetDiskObject( wb->sm_ArgList[0].wa_Name );

	CurrentDir( olddir );

	if ( ! dobj )
	{
		goto out;
	}

	tt = dobj->do_ToolTypes;

	if ( ! tt )
	{
		FreeDiskObject( dobj );
		goto out;
	}

	// Keep the DiskObject : ParsedArgs points into its strings

	WBToolDObj = dobj;

	for( i=0 ; tt[i] ; i++ )
	{
		// -- Split "KEYWORD=value" (value may be empty)

		eq		= strchr( tt[i], '=' );
		klen	= ( eq ) ? (S32) ( eq - tt[i] ) : (S32) strlen( tt[i] );

		while(( klen > 0 ) && ( tt[i][klen-1] == ' ' ))
		{
			klen--;
		}

		if ( klen <= 0 )
		{
			continue;
		}

		kwbuf = mem_Alloc( klen + 1 );

		if ( ! kwbuf )
		{
			break;
		}

		memcpy( kwbuf, tt[i], klen );
		kwbuf[klen] = 0;

		val = NULL;

		if ( eq )
		{
			val = eq + 1;

			while( *val == ' ' )
			{
				val++;
			}
		}

		// -- Match against known arguments

		for( ta = WBToolArgs ; ta->Name ; ta++ )
		{
			if ( ! WBStricmp( kwbuf, ta->Name ))
			{
				continue;
			}

			switch( ta->Type )
			{
				case 'K':
				{
					if ( val )
					{
						ParsedArgs[ ta->ArgID ] = (LONG) val;
					}
					break;
				}

				case 'N':
				{
					if ( val )
					{
						WBToolNums[ ta->ArgID ] = atoi( val );
						ParsedArgs[ ta->ArgID ] = (LONG) & WBToolNums[ ta->ArgID ];
					}
					break;
				}

				case 'S':
				{
					if ( WBToolValueOff( val ))
					{
						ParsedArgs[ ta->ArgID ] = TRUE;
					}
					break;
				}
			}

			break;
		}

		mem_Free( kwbuf );
	}

out:

	if (( ownicon ) && ( IconBase ))
	{
		CloseLibrary( IconBase );
		IconBase = NULL;
	}
}

// --

S32 Config_ParseArgs( struct Config *cfg, S32 argc, STR *argv, S32 early )
{
S32 error;
S32 val;

	error = TRUE;

	if ( early )
	{
		memset( ParsedArgs, 0, sizeof( ParsedArgs ));

		if ( argc == 0 )
		{
			// Started from Workbench : icon tooltypes act as arguments

			memset( WBToolNums, 0, sizeof( WBToolNums ));

			Config_WBToolTypes( argv );
		}
		else
		{
			ParsedRD = (PTR) ReadArgs( (STR) ArgTemplate, ParsedArgs, NULL );

			if ( ! ParsedRD )
			{
				PrintFault( IoErr(), "rVNCd" );
				goto bailout;
			}
		}

		if ( ParsedArgs[ARG_HELP] )
		{
			Config_Usage();
			goto bailout;
		}

		if ( ParsedArgs[ARG_VERBOSE] )
		{
			val = *(S32 *) ParsedArgs[ARG_VERBOSE];

			if (( val < 0 ) || ( val > 3 ))
			{
				SHELLBUF_PRINTF1( "\nInvalid Verbose level : %ld\n", val );
				Config_Usage();
				goto bailout;
			}

			DoVerboseLocked	= TRUE;
			DoVerbose = val;

			PrintProgramHeader();
		}

		if ( ParsedArgs[ARG_CONFIG] )
		{
			if ( cfg->cfg_Startup_Config_Filename )
			{
				mem_Free( cfg->cfg_Startup_Config_Filename );
			}

			cfg->cfg_Startup_Config_Filename = mem_Strdup( (STR) ParsedArgs[ARG_CONFIG] );

			if ( cfg->cfg_Startup_Config_Filename == NULL )
			{
				Log_PrintF( cfg, LOGTYPE_Error, "Error allocating memory" );
				goto bailout;
			}
		}
	}
	else
	{
		if ( ParsedArgs[ARG_PORT] )
		{
			val = *(S32 *) ParsedArgs[ARG_PORT];

			if (( val < 0 ) || ( 65535 < val ))
			{
				Log_PrintF( cfg, LOGTYPE_Error, "Invalid Port number (%ld)", val );
				goto bailout;
			}

			cfg->cfg_Disk_Settings.Port = val;
		}

		#ifdef __HAVE__RVNCD__GUI__

		if ( ParsedArgs[ARG_NOGUI] )
		{
			cfg->cfg_Program_DisableGUI = TRUE;
		}

		if ( ParsedArgs[ARG_SHOWGUI] )
		{
			cfg->cfg_Program_DisableGUI = FALSE;
			cfg->MainWinState = WINSTAT_Open;
		}

		#endif // __HAVE__RVNCD__GUI__

		#ifdef HAVE_AREXX

		if ( ParsedArgs[ARG_NOAREXX] )
		{
			cfg->cfg_Program_DisableARexx = TRUE;
		}

		#endif // HAVE_AREXX

		#ifdef HAVE_CXBROKER

		if ( ParsedArgs[ARG_NOCXBROKER] )
		{
			cfg->cfg_Program_DisableCxBroker = TRUE;
		}

		#endif // HAVE_CXBROKER

		if ( ParsedArgs[ARG_SCREEN] )
		{
			strncpy( cfg->cfg_Disk_Settings.ScreenName, (STR) ParsedArgs[ARG_SCREEN], MAX_SCREENNAME );
			cfg->cfg_Disk_Settings.ScreenName[ MAX_SCREENNAME ] = 0;
		}

		if ( ParsedArgs[ARG_KEYBOARD] )
		{
			strncpy( cfg->cfg_Disk_Settings.KeyboardName, (STR) ParsedArgs[ARG_KEYBOARD], MAX_KEYBOARDMODE );
			cfg->cfg_Disk_Settings.KeyboardName[ MAX_KEYBOARDMODE ] = 0;
		}

		if ( ParsedRD )
		{
			FreeArgs( ParsedRD );
			ParsedRD = NULL;
		}
	}

	error = FALSE;

bailout:

	return( error );
}

// --
