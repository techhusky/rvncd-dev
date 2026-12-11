
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

#include <workbench/startup.h>

// --

extern struct WBStartup *	ProgramWB;

struct Library *			MUIMasterBase		= NULL;

#ifdef _AOS4_
struct MUIMasterIFace * 	IMUIMaster			= NULL;
#endif

struct DiskObject *			ProgramIcon			= NULL;

Object *App;
static struct FileRequester *MenuAsl;

// --

S32 MUIGUI_WinsID( struct Config *cfg, U32 id )
{
	switch( id )
	{
		case GID_WinEnc_Close:	MUIGUI_CloseEncodingsWindow( cfg );	break;
		case GID_WinKey_Close:	MUIGUI_CloseKeyWindow( cfg );			break;
		case GID_WinSes_Close:	MUIGUI_CloseSessionWindow( cfg );		break;
		case GID_WinPix_Close:	MUIGUI_ClosePixelWindow( cfg );			break;
		default:				return( FALSE );
	}

	return( TRUE );
}

// --

static STR myMenuAslFilename( struct Config *cfg )
{
STR filename;
S32 len;

	filename = NULL;

	if ( ! MenuAsl )
	{
		MenuAsl = (PTR) AllocAslRequest( ASL_FileRequest, NULL );

		if ( ! MenuAsl )
		{
			goto bailout;
		}
	}

	if ( ! AslRequest( MenuAsl, NULL ))
	{
		goto bailout;
	}

	if (( MenuAsl->fr_Drawer ) && ( MenuAsl->fr_Drawer[0] ))
	{
		len = strlen( MenuAsl->fr_Drawer );

		if (( MenuAsl->fr_Drawer[len-1] == ':' ) || ( MenuAsl->fr_Drawer[len-1] == '/' ))
		{
			filename = mem_ASPrintF( "%s%s", MenuAsl->fr_Drawer, MenuAsl->fr_File );
		}
		else
		{
			filename = mem_ASPrintF( "%s/%s", MenuAsl->fr_Drawer, MenuAsl->fr_File );
		}
	}
	else
	{
		filename = mem_ASPrintF( "%s", MenuAsl->fr_File );
	}

bailout:

	return( filename );
}

// --

static void myMenuLoad( struct Config *cfg )
{
STR filename;
S32 err;

	filename = myMenuAslFilename( cfg );

	if ( filename )
	{
		Config_Reset( cfg );

		err = Config_Read( cfg, filename, TRUE );

		if ( err )
		{
			Log_PrintF( cfg, LOGTYPE_Error, "Failed to load '%s' Config file", FilePart( filename ));
		}
		else
		{
			if ( ActiveGUI.Refresh_Settings )
			{
				ActiveGUI.Refresh_Settings( cfg );
			}

			Log_PrintF( cfg, LOGTYPE_Info, "Config file '%s' loaded", FilePart( filename ));
		}

		mem_Free( filename );
	}
}

static void myMenuSaveAs( struct Config *cfg )
{
STR filename;

	filename = myMenuAslFilename( cfg );

	if ( filename )
	{
		Config_Save( cfg, filename );

		mem_Free( filename );
	}
}

static void myMenuReset( struct Config *cfg )
{
	Config_Reset( cfg );

	if ( ActiveGUI.Refresh_Settings )
	{
		ActiveGUI.Refresh_Settings( cfg );
	}
}

// --

// --

extern struct MUI_CustomClass *AppClass;

void 	GUIFunc_UpdateServerStatus(		struct Config *cfg, enum ProcessStat pstat );
//S32		GUIFunc_CheckSettings(			struct Config *cfg );

S32		AppClass_Init( struct Config *cfg );
void	AppClass_Free( struct Config *cfg );
S32		GUIFunc_Init(					struct Config *cfg );
void	GUIFunc_Free(					struct Config *cfg );
void	GUIFunc_Handle(					struct Config *cfg );
void	GUIFunc_Default_Config(			struct Config *cfg );

//void	GUIFunc_RefreshSettings(		struct Config *cfg );
//void	GUIFunc_AddLogMsg(				struct Config *cfg, struct CommandLogString *msg );
//void	GUIFunc_SessionMessage(			struct Config *cfg, struct CommandSession *msg );
//void	GUIFunc_RefreshMessage(			struct Config *cfg, struct CommandRefresh *msg );
void	GUIFunc_RefreshStats(			struct Config *cfg, struct CommandRefresh *msg );
//void	GUIFunc_PxlFmtMessage(			struct Config *cfg, struct CommandPxlFmt *msg );

struct GUIFunctions ActiveGUI =
{
	.Server_Status_Change	= GUIFunc_UpdateServerStatus,
	.GUI_Init				= GUIFunc_Init,
	.GUI_Free				= GUIFunc_Free,
	.GUI_Handle				= GUIFunc_Handle,
	.Set_Default_Config		= GUIFunc_Default_Config,
	.GUI_RefreshStats		= GUIFunc_RefreshStats,
	.GUI_SessionMessage		= MUIGUI_SessionRefresh,
	.GUI_PxlFmtMessage		= MUIGUI_PixelRefresh,
	.GUI_KeyMessage			= MUIGUI_KeyLoggerRefresh,
	.GUI_EncodingMessage	= MUIGUI_EncodingsRefresh,
};

// --

enum
{
	MENU_FILE=1,
	MENU_OPEN,
	MENU_EXIT,
	MENU_ICONIFY,
	MENU_ABOUT,
	MENU_LOAD,
	MENU_SAVE,
	MENU_SAVEAS,
	MENU_SAVEDEF,
	MENU_RESET,
	MENU_ENCS,
	MENU_KEY,
	MENU_PIX,
	MENU_SES,
	MENU_SESSION,
};

static struct NewMenu MenuStr[]=
{
	{ NM_TITLE,	"File",				 0 , 0, 0,  (PTR) MENU_FILE   },
	{ NM_ITEM,	"About",			"?", 0, 0,  (PTR) MENU_ABOUT  },
	{ NM_ITEM,	"Iconify",			"I", 0, 0,  (PTR) MENU_ICONIFY },
	{ NM_ITEM,	NM_BARLABEL,		 0 , 0, 0,  (PTR) 0           },
	{ NM_ITEM,	"Quit",				"Q", 0, 0,  (PTR) MENU_EXIT   },

    { NM_TITLE,	"Windows",			 0 , 0, 0,  (PTR) MENU_FILE   },
	{ NM_ITEM,	"Encodings",		 0 , 0, 0,  (PTR) MENU_ENCS   },
	{ NM_ITEM,	"Key Logger",		 0 , 0, 0,  (PTR) MENU_KEY    },
	{ NM_ITEM,	"Pixel Format",		 0 , 0, 0,  (PTR) MENU_PIX    },
	{ NM_ITEM,	"Session Info",		 0 , 0, 0,  (PTR) MENU_SES    },

	{ NM_TITLE,	"Settings",			 0 , 0, 0,  (PTR) MENU_FILE   },
	{ NM_ITEM,	"Load Setting",		 0 , 0, 0,  (PTR) MENU_LOAD   },
	{ NM_ITEM,	NM_BARLABEL,		 0 , 0, 0,  (PTR) 0           },
	{ NM_ITEM,	"Save Setting",		 0 , 0, 0,  (PTR) MENU_SAVE   },
	{ NM_ITEM,	"Save Setting as",	 0 , 0, 0,  (PTR) MENU_SAVEAS   },
	{ NM_ITEM,	"Save Default",		 0 , 0, 0,  (PTR) MENU_SAVEDEF   },
	{ NM_ITEM,	NM_BARLABEL,		 0 , 0, 0,  (PTR) 0           },
	{ NM_ITEM,	"Reset",			 0 , 0, 0,  (PTR) MENU_RESET   },
	{ NM_END,	NULL,				 0 , 0, 0,  (PTR) 0           },
};

// --

S32 GUIFunc_Init( struct Config *cfg )
{
UBYTE iconbuf[256];
S32 retval;
#ifdef HAVE_CXBROKER
S32 cxok = FALSE;
#endif // HAVE_CXBROKER
Object *menu;
Object *quitItem;
Object *sessionItem;

	retval = FALSE;

	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "GUIFunc_Init : MUI\n" );
	}

	// --

	#ifdef _AOS3_

	MUIMasterBase = OpenLibrary( "muimaster.library", 0 );

	if ( ! MUIMasterBase )
	{
		SHELLBUF_PRINTF( "Error opening mui master\n" );
		goto bailout;
	}

	#endif

	#ifdef _AOS4_

	MUIMasterBase = OpenLibrary( "muimaster.library", 0 );
	IMUIMaster = (PTR) GetInterface( MUIMasterBase, "main", 1, NULL );

	if ( ! IMUIMaster )
	{
		SHELLBUF_PRINTF( "Error opening mui master\n" );
		goto bailout;
	}

	#endif

	// --

	if ( ! AppClass_Init( cfg ))
	{
		goto bailout;
	}

	// --

	// Try the executable's own icon first (full path),
	// then the exe name in the current directory (the
	// launch drawer's icon), then plain "rVNCd.info"

	iconbuf[0] = 0;

	if ( GetProgramName( iconbuf, sizeof( iconbuf )))
	{
		ProgramIcon = (PTR) GetDiskObjectNew( iconbuf );

		if ( ! ProgramIcon )
		{
			ProgramIcon = (PTR) GetDiskObjectNew( FilePart( iconbuf ));
		}
	}

	if ( ! ProgramIcon )
	{
		ProgramIcon = (PTR) GetDiskObjectNew( "rVNCd" );
	}

	// Last resort: the icon Workbench used to launch us

	if ( ! ProgramIcon && ProgramWB && ( ProgramWB->sm_NumArgs > 0 ))
	{
	BPTR olddir;

		olddir = CurrentDir( ProgramWB->sm_ArgList[0].wa_Lock );
		ProgramIcon = (PTR) GetDiskObjectNew( ProgramWB->sm_ArgList[0].wa_Name );
		CurrentDir( olddir );
	}

	// --

	#ifdef HAVE_CXBROKER
	if ( ! cfg->cfg_Program_DisableCxBroker )
	{
		cxok = MUIGUI_CxBroker_Init( cfg );
	}
	#endif // HAVE_CXBROKER

	// --

	menu = MUI_MakeObject( MUIO_MenustripNM, MenuStr, 0 );

	// --

	App = NewObject( AppClass->mcc_Class, NULL,
		MUIA_Application_Author,		"Rene W. Olsen",
		MUIA_Application_Base,			"rVNCd",
		MUIA_Application_Copyright,		"© 2024-2025 Rene W. Olsen",
		MUIA_Application_Description,	"Amiga VNC Server",
		MUIA_Application_Title,			"rVNCd",
		MUIA_Application_Version,		& VERSTAG[1],
		MUIA_Application_Menustrip,		menu,
		( ProgramIcon ) ? MUIA_Application_DiskObject : TAG_IGNORE,	ProgramIcon,
		#ifdef HAVE_CXBROKER
		MUIA_Application_UseCommodities,	! cfg->cfg_Program_DisableCxBroker,
		( cxok ) ? MUIA_Application_BrokerHook : TAG_IGNORE,	& BrokerHook,
		#endif // HAVE_CXBROKER
		TAG_END
	);

	if ( ! App )
	{
		goto bailout;
	}

	// Menu items send their UserData as ReturnID by default, no
	// notification on MUIA_Application_MenuAction is needed.

	DoMethod( App, MUIM_Notify, MUIA_Application_Iconified, MUIV_EveryTime,
		App, 2, MUIM_Application_ReturnID, GID_AppIconified );

	quitItem = menu ? (PTR) DoMethod( menu, MUIM_FindUData, MENU_EXIT ) : NULL;
	if ( quitItem )
	{
		DoMethod( quitItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
			App, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit );
	}

	sessionItem = menu ? (PTR) DoMethod( menu, MUIM_FindUData, MENU_SES ) : NULL;
	if ( sessionItem )
	{
		DoMethod( sessionItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
			App, 2, MUIM_Application_ReturnID, GID_OpenSession );
	}
	DoMethod( App, MUIM_Application_NewInput, & ActiveGUI.gui_SignalBits );

	// --

	retval = TRUE;

bailout:

	return( retval );
}

// --

void GUIFunc_Free( struct Config *cfg UNUSED )
{
	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "GUIFunc_Free\n" );
	}

	// --

	ActiveGUI.gui_SignalBits = 0;

	if ( App )
	{
		MUIGUI_CloseSessionWindow( cfg );
		MUI_DisposeObject( App );
		App = NULL;
	}

	#ifdef HAVE_CXBROKER
	MUIGUI_CxBroker_Free( cfg );
	#endif // HAVE_CXBROKER

	AppClass_Free( cfg );

	if ( MenuAsl )
	{
		FreeAslRequest( MenuAsl );
		MenuAsl = NULL;
	}

	if ( ProgramIcon )
	{
		FreeDiskObject( ProgramIcon );
		ProgramIcon = NULL;
	}

	#ifdef _AOS4_

	if ( IMUIMaster )
	{
		DropInterface( (PTR) IMUIMaster );
		IMUIMaster = NULL;
	}

	#endif

	if ( MUIMasterBase )
	{
		CloseLibrary( MUIMasterBase );
		MUIMasterBase = NULL;
	}
}

// --

void GUIFunc_Handle( struct Config *cfg UNUSED )
{
U32 mask;
U32 id;

	if ( ! App )
	{
		goto bailout;
	}

	do
	{
		id = DoMethod( App, MUIM_Application_NewInput, & ActiveGUI.gui_SignalBits );

		switch( id )
		{
			case MUIV_Application_ReturnID_Quit:
			{
				Func_Quit( cfg );
				break;
			}

			case MENU_EXIT:
			{
				Program_Running = FALSE;
				break;
			}

			case MENU_ICONIFY:
			{
				set( App, MUIA_Application_Iconified, TRUE );
				break;
			}

			case GID_AppIconify:
			{
				set( App, MUIA_Application_Iconified, TRUE );
				break;
			}

			case GID_AppIconified:
			{
			U32 iconified;

				iconified = TRUE;
				get( App, MUIA_Application_Iconified, & iconified );

				if ( DoVerbose > 2 )
				{
					SHELLBUF_PRINTF1( "Iconify changed : %ld\n", iconified );
				}

				if (( ! iconified ) && ( Main_Win ))
				{
					set( Main_Win, MUIA_Window_Open, TRUE );
				}
				break;
			}

			case MENU_ABOUT:
			{
				MUIGUI_OpenAboutWindow( cfg );
				break;
			}

			case MENU_ENCS:
			{
				cfg->cfg_WinData[WIN_Encodings].Status = WINSTAT_Open;
				MUIGUI_OpenEncodingsWindow( cfg );
				break;
			}

			case MENU_KEY:
			{
				cfg->cfg_WinData[WIN_KeyLogger].Status = WINSTAT_Open;
				MUIGUI_OpenKeyWindow( cfg );
				break;
			}

			case MENU_PIX:
			{
				cfg->cfg_WinData[WIN_PixelFormat].Status = WINSTAT_Open;
				MUIGUI_OpenPixelWindow( cfg );
				break;
			}

			case MENU_SES:
			{
				cfg->cfg_WinData[WIN_Session].Status = WINSTAT_Open;
				MUIGUI_OpenSessionWindow( cfg );
				break;
			}

			case MENU_LOAD:
			{
				myMenuLoad( cfg );
				break;
			}

			case MENU_SAVE:
			{
				Config_Save( cfg, cfg->cfg_Config_Filename );
				break;
			}

			case MENU_SAVEAS:
			{
				myMenuSaveAs( cfg );
				break;
			}

			case MENU_SAVEDEF:
			{
				Config_Save( cfg, NULL );
				break;
			}

			case MENU_RESET:
			{
				myMenuReset( cfg );
				break;
			}

			case GID_StartServer:
			{
				SHELLBUF_PRINTF( "GID_StartServer\n" );
				myStart_Server( cfg );
				break;
			}		

			case GID_StopServer:
			{
				SHELLBUF_PRINTF( "GID_StopServer\n" );
				myStop_Server( cfg );
				break;
			}

			case GID_PageSwitched:
			{
				MUIGUI_PageSwitched( cfg );
				break;
			}

			case GID_OpenSession:
				MUIGUI_OpenSessionWindow( cfg );
				break;

			case GID_CloseSession:
				MUIGUI_CloseSessionWindow( cfg );
				break;

			default:
			{
				if ( MUIGUI_ActionID( cfg, id ))	break;
				if ( MUIGUI_LogID( cfg, id ))		break;
				if ( MUIGUI_ScreenID( cfg, id ))	break;
				if ( MUIGUI_ServerID( cfg, id ))	break;
				if ( MUIGUI_IPsID( cfg, id ))		break;
				if ( MUIGUI_IPEditID( cfg, id ))	break;
				if ( MUIGUI_ProgramID( cfg, id ))	break;
				if ( MUIGUI_MouseID( cfg, id ))		break;
				if ( MUIGUI_ProtocolID( cfg, id ))	break;
				if ( MUIGUI_AboutID( cfg, id ))		break;
				if ( MUIGUI_WinsID( cfg, id ))		break;

				if ( id )
				{
					SHELLBUF_PRINTF1( "MUIID: %08" PRIx32 "\n", id );
				}
				break;
			}
		}
	}
	while( id );

	#ifdef HAVE_CXBROKER
	MUIGUI_CxBroker_Handle( cfg );
	#endif // HAVE_CXBROKER

bailout:

	return;
}

// --

void myGUI_AddKeyMessage( struct Config *cfg UNUSED, struct CommandKey *msg UNUSED )
{
	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "myGUI_AddKeyMessage\n" );
	}

	// --
}

// --

void myGUI_EncodingMessage( struct Config *cfg UNUSED, struct CommandEncoding *msg UNUSED )
{
	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "myGUI_EncodingMessage\n" );
	}

	// --
}

// --

void myGUI_PxlFmtRefresh( struct Config *cfg UNUSED )
{
	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "myGUI_PxlFmtRefresh\n" );
	}

	// --
}

// --
// Set Default Config

void GUIFunc_Default_Config( struct Config *cfg )
{
	// --

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "GUIFunc_Default_Config\n" );
	}

	// --

	cfg->MainWinState = WINSTAT_Open;
	cfg->cfg_WinData[WIN_Main].Status = WINSTAT_Open;
//	cfg->cfg_WinData[WIN_Main].BusyWin = MUIGUI_BusyMainWindow;
	cfg->cfg_WinData[WIN_Main].OpenWin = MUIGUI_OpenMainWindow;
	cfg->cfg_WinData[WIN_Main].CloseWin = MUIGUI_CloseMainWindow;
//	cfg->cfg_WinData[WIN_Main].HandleWin = MUIGUI_HandleMainWindow;

	cfg->cfg_WinData[WIN_About].Status = WINSTAT_Close;
//	cfg->cfg_WinData[WIN_About].BusyWin = MUIGUI_BusyAboutWindow;
	cfg->cfg_WinData[WIN_About].OpenWin = MUIGUI_OpenAboutWindow;
	cfg->cfg_WinData[WIN_About].CloseWin = MUIGUI_CloseAboutWindow;
//	cfg->cfg_WinData[WIN_About].HandleWin = MUIGUI_HandleAboutWindow;

	cfg->cfg_WinData[WIN_Encodings].Status = WINSTAT_Close;
//	cfg->cfg_WinData[WIN_Encodings].BusyWin = MUIGUI_BusyEncodingsWindow;
	cfg->cfg_WinData[WIN_Encodings].OpenWin = MUIGUI_OpenEncodingsWindow;
	cfg->cfg_WinData[WIN_Encodings].CloseWin = MUIGUI_CloseEncodingsWindow;
//	cfg->cfg_WinData[WIN_Encodings].HandleWin = MUIGUI_HandleEncodingsWindow;

	cfg->cfg_WinData[WIN_KeyLogger].Status = WINSTAT_Close;
//	cfg->cfg_WinData[WIN_KeyLogger].BusyWin = MUIGUI_BusyKeyWindow;
	cfg->cfg_WinData[WIN_KeyLogger].OpenWin = MUIGUI_OpenKeyWindow;
	cfg->cfg_WinData[WIN_KeyLogger].CloseWin = MUIGUI_CloseKeyWindow;
//	cfg->cfg_WinData[WIN_KeyLogger].HandleWin = MUIGUI_HandleKeyWindow;

	cfg->cfg_WinData[WIN_Session].Status = WINSTAT_Close;
//	cfg->cfg_WinData[WIN_Session].BusyWin = MUIGUI_BusySessionWindow;
	cfg->cfg_WinData[WIN_Session].OpenWin = MUIGUI_OpenSessionWindow;
	cfg->cfg_WinData[WIN_Session].CloseWin = MUIGUI_CloseSessionWindow;
	cfg->cfg_WinData[WIN_Session].TimerTick = MUIGUI_RefreshSessionWindow;
//	cfg->cfg_WinData[WIN_Session].HandleWin = MUIGUI_HandleSessionWindow;

	cfg->cfg_WinData[WIN_PixelFormat].Status = WINSTAT_Close;
//	cfg->cfg_WinData[WIN_PixelFormat].BusyWin = MUIGUI_BusyPixelWindow;
	cfg->cfg_WinData[WIN_PixelFormat].OpenWin = MUIGUI_OpenPixelWindow;
	cfg->cfg_WinData[WIN_PixelFormat].CloseWin = MUIGUI_ClosePixelWindow;
//	cfg->cfg_WinData[WIN_PixelFormat].HandleWin = MUIGUI_HandlePixelWindow;

	cfg->cfg_WinData[WIN_IPEdit].Status = WINSTAT_Close;
//	cfg->cfg_WinData[WIN_IPEdit].BusyWin = MUIGUI_BusyIPEditWindow;
	cfg->cfg_WinData[WIN_IPEdit].OpenWin = MUIGUI_OpenIPEditWindow;
	cfg->cfg_WinData[WIN_IPEdit].CloseWin = MUIGUI_CloseIPEditWindow;
//	cfg->cfg_WinData[WIN_IPEdit].HandleWin = MUIGUI_HandleIPEditWindow;

	cfg->cfg_WinData[WIN_Quit].Status = WINSTAT_Close;
//	cfg->cfg_WinData[WIN_Quit].BusyWin = MUIGUI_BusyQuitWindow;
	cfg->cfg_WinData[WIN_Quit].OpenWin = MUIGUI_OpenQuitWindow;
	cfg->cfg_WinData[WIN_Quit].CloseWin = MUIGUI_CloseQuitWindow;
//	cfg->cfg_WinData[WIN_Quit].HandleWin = MUIGUI_HandleQuitWindow;
}

// --

#ifdef DEBUG
void GUIFunc_UpdateServerStatus( struct Config *cfg, enum ProcessStat pstat, STR file UNUSED, U32 line UNUSED )
#else
void GUIFunc_UpdateServerStatus( struct Config *cfg, enum ProcessStat pstat )
#endif
{
S32 stat;

	if ( ! Main_Win )
	{
		goto bailout;
	}

	// --

	// 0 = off, 1 = starting, 2 = running, 3 = shutting down
//	stat = ( cfg->cfg_ServerStatus == PROCESS_Stopped ) ? FALSE : TRUE ;

	stat = ( pstat == PROCESS_Stopped ) ? FALSE : TRUE ;
	set( btn_Server_On, MUIA_Disabled, stat );

	// --

	// 0 = off, 1 = starting, 2 = running, 3 = shutting down
//	stat = ( cfg->cfg_ServerStatus == PROCESS_Running ) ? FALSE : TRUE ;

	stat = ( pstat == PROCESS_Running ) ? FALSE : TRUE ;
	set( btn_Server_Off, MUIA_Disabled, stat );

	// --

bailout:

	return;
}

// --
