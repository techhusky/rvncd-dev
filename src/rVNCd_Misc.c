
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

void PrintProgramHeader( void )
{
	static S32 ProgramInfo = FALSE;

	if ( ! ProgramInfo )
	{
		ProgramInfo = TRUE;
		SHELLBUF_PRINTF( "\n" );
		SHELLBUF_PRINTF2( "  %s (%s)\n", VERS, DATE );
		SHELLBUF_PRINTF( "    by Rene W. Olsen\n" );
		SHELLBUF_PRINTF( "\n" );
	}
}

// --

S32 StopServer( struct Config *cfg )
{
S32 error;

	SHELLBUF_PRINTF( "StopServer\n" );

	error = FALSE;

	myStop_Server( cfg );

	return( error );
}

// --

S32 StartServer( struct Config *cfg )
{
S32 error;

	SHELLBUF_PRINTF( "StartServer\n" );

	error = myStart_Server( cfg );

	return( error );
}

// --

S32 RestartServer( struct Config *cfg )
{
S32 error;

	SHELLBUF_PRINTF( "RestartServer\n" );

	myStop_Server( cfg );

	error = myStart_Server( cfg );

	return( error );
}

// --

#ifndef _AOS4_
// AOS3 version of the "user(s) connected" quit confirmation.
// Returns TRUE if the user confirmed the quit.
// EasyRequest returns 0 for the rightmost gadget (_Yes).

static S32 myQuitRequest( struct Config *cfg )
{
struct EasyStruct es;
LONG args[1];
S32 rc;

	args[0] = cfg->UserCount;

	es.es_StructSize	= sizeof( struct EasyStruct );
	es.es_Flags			= 0;
	es.es_Title			= "rVNCd";
	es.es_TextFormat	= "There are %ld user(s) connected\nAre you sure you want to Quit?";
	es.es_GadgetFormat	= "_No|_Yes";

	rc = EasyRequestArgs( NULL, & es, NULL, (APTR) & args );

	return( rc == 0 );
}
#endif

// --

void Func_Quit( struct Config *cfg )
{
	// Todo .. started on Quit gui .. but never finished it
	//
	// Idea is to open Quit window with a 10s timer
	// also check if last user disconnect
	// but only if a User is connected

	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "Func_Quit\n" );
	}

	if ( cfg->UserCount )
	{
		//
		//	if ( ! cfg->cfg_WinData[WIN_Quit].OpenWin( cfg ))
		//	{
		//		if ( TimedDosRequesterTags(
		//			TDR_Window, cfg->cfg_WinData[WIN_Main].WindowAdr,
		//			TDR_ImageType, TDRIMAGE_QUESTION,
		//			TDR_TitleString, "rVNCd",
		//			TDR_FormatString, "There are %ld user(s) connected\nAre you sure you want to Quit?",
		//			TDR_GadgetString, "_No|_Yes",
		//			TDR_Arg1, cfg->UserCount,
		//			TAG_END ) == 0 )
		//		{
		//			Signal( Program_Task, SIGBREAKF_CTRL_C );
		//			Program_Running = FALSE;
		//		}
		//	}
		//

		#ifdef _AOS4_
		if ( TimedDosRequesterTags(
//			TDR_Window, cfg->cfg_WinData[WIN_Main].WindowAdr,
			TDR_ImageType, TDRIMAGE_QUESTION,
			TDR_TitleString, "rVNCd",
			TDR_FormatString, "There are %ld user(s) connected\nAre you sure you want to Quit?",
			TDR_GadgetString, "_No|_Yes",
			TDR_Arg1, cfg->UserCount,
			TAG_END ) == 0 )
		#else
		if ( myQuitRequest( cfg ))
		#endif
		{
			#ifndef _AOS3_
			Signal( Program_Task, SIGBREAKF_CTRL_C );
			#endif
			Program_Running = FALSE;
		}
	}
	else
	{
		#ifndef _AOS3_
		Signal( Program_Task, SIGBREAKF_CTRL_C );
		#endif
		Program_Running = FALSE;
	}
}

// --

void Func_ForceQuit( struct Config *cfg UNUSED )
{
	if ( DoVerbose > 2 )
	{
		SHELLBUF_PRINTF( "Func_ForceQuit\n" );
	}

	#ifndef _AOS3_
	Signal( Program_Task, SIGBREAKF_CTRL_C );
	#endif
	Program_Running = FALSE;
}

// --
// Called from NetSend task

void Func_Blanker_Enable( struct Config *cfg )
{
	Log_PrintF( cfg, LOGTYPE_Info, "Enabling Blanker" );

	#ifdef HAVE_APPLIB

	SetApplicationAttrs( AppID,
		APPATTR_AllowsBlanker, TRUE,
		TAG_END
	);

	#endif // HAVE_APPLIB
}

// --
// Called from NetSend task

void Func_Blanker_Disable( struct Config *cfg )
{
	Log_PrintF( cfg, LOGTYPE_Info, "Disabling Blanker" );

	#ifdef HAVE_APPLIB

	SendApplicationMsg( AppID, 0, NULL, APPLIBMT_BlankerUnBlank );

	SetApplicationAttrs( AppID,
		APPATTR_AllowsBlanker, FALSE,
		TAG_END
	);

	#endif // HAVE_APPLIB
}

// -- Get a Temp Filename
// Get a temp filename in same path,
// that is not in use.

STR Func_GetTempFilename( STR path )
{
char buf[10];
STR str;
STR dup;
STR tmp;
S32 cnt;
S32 i;
S32 h;

	str = NULL;

	if ( path )
	{
		dup = mem_Strdup( path );
	}
	else
	{
		// Use progdir: or just "" ??
		dup = mem_Strdup( "progdir:" );
	}

	if ( dup )
	{
		// -- Remove Filename

		 tmp = (PTR) FilePart( dup );
		*tmp = 0; 

		// -- Find Unique Path+Filename

		for( cnt=0 ; cnt<15 ; cnt++ )
		{
			// -- Init Random Buffer

			for( i=0 ; i<8 ; i++ )
			{
				buf[i] = ( rand() % 26 ) + 'a';
			}	buf[i] = 0;

			// -- Build Filename String

			str = mem_ASPrintF( "%stmp_%s", dup, buf );

			if ( ! str )
			{
//				SHELLBUF_PRINTF( "%s:%04d: Error out of mem\n", __FILE__, __LINE__ );
				break;
			}

			// -- Check if the File Exists

			h = Lock( str, ACCESS_READ );

			if ( ! h )
			{
				// Found a Unique Filename
				break;
			}

			// -- No its in use, loop and try again

			UnLock( h );
			mem_Free( str );
			str = NULL;
		}

		mem_Free( dup );
	}
//	else
//	{
//		SHELLBUF_PRINTF( "%s:%04d: Error out of mem\n", __FILE__, __LINE__ );
//	}

	return( str );
}

// -- Same String
// TRUE  = Same String (excluding NULL,NULL)
// FALSE = Diffrent Strings

S32 Func_SameString( STR str1, STR str2 )
{
	if (( ! str1 ) && ( ! str2 ))
	{
		return( FALSE );
	}

	if (( ! str1 ) && ( str2 ))
	{
		return( FALSE );
	}

	if (( str1 ) && ( ! str2 ))
	{
		return( FALSE );
	}

	if ( strcmp( str1, str2 ))
	{
		return( FALSE );
	}

	return( TRUE );
}

// --

S32 Func_GetFileSize( STR name, S32 *size )
{
FILE *file;
S32 retval;
S64 fs;

	fs = 0;

//	if ( DoVerbose > 1 )
//	{
//		SHELLBUF_PRINTF( "Func_GetFileSize : Name %s\n", name );
//	}

	SetIoErr( 0 );

	file = fopen( name, "rb" );

	if ( ! file )
	{
		retval = 0; // Not found
		goto bailout;
	}

	fseek( file, 0, SEEK_END );
	fs = ftell( file );
	*size = (S32) fs;
	fclose( file );

	retval = 1; // Found

bailout:

	if ( DoVerbose > 1 )
	{
		if ( retval )
		{
			SHELLBUF_PRINTF2( "FileSize %s, %ld Bytes\n", name, (S32) fs );
		}
		else
		{
			SHELLBUF_PRINTF2( "FileSize %s not found (%d)\n", name, (S32) IoErr() );
		}
	}

	return( retval );
}

// --

S32 Func_Strnicmp( STR s1, STR s2, size_t n )
{
	while (n-- > 0) 
	{
		unsigned char c1 = (unsigned char)tolower((unsigned char)*s1);
		unsigned char c2 = (unsigned char)tolower((unsigned char)*s2);
		
		if ( c1 != c2 || c1 == '\0' || c2 == '\0' ) 
		{
			return c1 - c2;
		}

		s1++;
		s2++;
	}

	return 0;
}

// --
// Well building my own strerror()
// as newlib or clib2 do not have those

struct ErrString
{
	S32		errcode;
	STR	errstring;
};

static struct ErrString myStrings[] =
{
{ EPERM,			"Operation not permitted" },
{ ENOENT,			"No such file or directory" },
{ ESRCH,			"No such process" },
{ EINTR,			"Interrupted system call" },
{ EIO,				"Input/output error" },
{ ENXIO,			"Device not configured" },
{ E2BIG,			"Argument list too long" },
{ ENOEXEC,			"Exec format error" },
{ EBADF,			"Bad file descriptor" },
{ ECHILD,			"No child processes" },
{ EDEADLK,			"Resource deadlock avoided" },
{ ENOMEM,			"Cannot allocate memory" },
{ EACCES,			"Permission denied" },
{ EFAULT,			"Bad address" },
{ ENOTBLK,			"Block device required" },
{ EBUSY,			"Device busy" },
{ EEXIST,			"File exists" },
{ EXDEV,			"Cross-device link" },
{ ENODEV,			"Operation not supported by device" },
{ ENOTDIR,			"Not a directory" },
{ EISDIR,			"Is a directory" },
{ EINVAL,			"Invalid argument" },
{ ENFILE,			"Too many open files in system" },
{ EMFILE,			"Too many open files" },
{ ENOTTY,			"Inappropriate ioctl for device" },
{ ETXTBSY,			"Text file busy" },
{ EFBIG,			"File too large" },
{ ENOSPC,			"No space left on device" },
{ ESPIPE,			"Illegal seek" },
{ EROFS,			"Read-only file system" },
{ EMLINK,			"Too many links" },
{ EPIPE,			"Broken pipe" },
{ EDOM,				"Numerical argument out of domain" },
{ ERANGE,			"Result too large" },
{ EAGAIN,			"Resource temporarily unavailable" },
{ EINPROGRESS,		"Operation now in progress" },
{ EALREADY,			"Operation already in progress" },
{ ENOTSOCK,			"Socket operation on non-socket" },
{ EDESTADDRREQ,		"Destination address required" },
{ EMSGSIZE,			"Message too long" },
{ EPROTOTYPE,		"Protocol wrong type for socket" },
{ ENOPROTOOPT,		"Protocol not available" },
{ EPROTONOSUPPORT,	"Protocol not supported" },
{ ESOCKTNOSUPPORT,	"Socket type not supported" },
{ EOPNOTSUPP,		"Operation not supported on socket" },
{ EPFNOSUPPORT,		"Protocol family not supported" },
{ EAFNOSUPPORT,		"Address family not supported by protocol family" },
{ EADDRINUSE,		"Address already in use" },
{ EADDRNOTAVAIL,	"Can't assign requested address" },
{ ENETDOWN,			"Network is down" },
{ ENETUNREACH,		"Network is unreachable" },
{ ENETRESET,		"Network dropped connection on reset" },
{ ECONNABORTED,		"Software caused connection abort" },
{ ECONNRESET,		"Connection reset by peer" },
{ ENOBUFS,			"No buffer space available" },
{ EISCONN,			"Socket is already connected" },
{ ENOTCONN,			"Socket is not connected" },
{ ESHUTDOWN,		"Can't send after socket shutdown" },
{ ETOOMANYREFS,		"Too many references: can't splice" },
{ ETIMEDOUT,		"Connection timed out" },
{ ECONNREFUSED,		"Connection refused" },
{ ELOOP,			"Too many levels of symbolic links" },
{ ENAMETOOLONG,		"File name too long" },
{ EHOSTDOWN,		"Host is down" },
{ EHOSTUNREACH,		"No route to host" },
{ ENOTEMPTY,		"Directory not empty" },
{ EPROCLIM,			"Too many processes" },
{ EUSERS,			"Too many users" },
{ EDQUOT,			"Disc quota exceeded" },
{ ESTALE,			"Stale NFS file handle" },
{ EREMOTE, 			"Too many levels of remote in path" },
{ EBADRPC, 			"RPC struct is bad" },
{ ERPCMISMATCH,		"RPC version wrong" },
{ EPROGUNAVAIL, 	"RPC prog. not avail" },
{ EPROGMISMATCH,	"Program version wrong" },
{ EPROCUNAVAIL,		"Bad procedure for program" },
{ ENOLCK,			"No locks available" },
{ ENOSYS,			"Function not implemented" },
{ EFTYPE,			"Inappropriate file type or format" },
{ EAUTH,			"Authentication error" },
{ ENEEDAUTH,		"Need authenticator" },
{ EIDRM,			"Identifier removed" },
{ ENOMSG,			"No message of the desired type" },
{ EOVERFLOW,		"Value too large to be stored in data type" },
{ EILSEQ,			"Encoding error detected" },
{ ENOTSUP,			"Not supported" },
{ 0,				"" },
};

STR Func_StrError( S32 err )
{
S32 pos;

	pos = 0;

	while( myStrings[pos].errcode )
	{
		if ( myStrings[pos].errcode == err )
		{
			break;
		}
		else
		{
			pos++;
		}
	}

	return( myStrings[pos].errstring );
}

// --

S32 Func_NetRead( struct Config *cfg, PTR buf, S32 len, S32 flag )
{
//struct SocketIFace *ISocket;
S32 err;
S32 max;
S32 cnt;
S32 rc;
S32 s;

	// During startup we read From Send socket

	#ifdef _AOS4_

	struct SocketIFace *ISocket;

	if ( cfg->NetRead_Idle )
	{
		s = cfg->NetSend_ClientSocket;

		ISocket = cfg->NetSend_ISocket;
	}
	else
	{
		s = cfg->NetRead_ClientSocket;

		ISocket = cfg->NetRead_ISocket;
	}

	#else

	struct Library *SocketBase;

	if ( cfg->NetRead_Idle )
	{
		s = cfg->NetSend_ClientSocket;

		SocketBase = cfg->NetSend_SocketBase;
	}
	else
	{
		s = cfg->NetRead_ClientSocket;

		SocketBase = cfg->NetRead_SocketBase;
	}

	#endif

	cnt = 0;
	max = 3;

	while( TRUE )
	{
		rc = recv( s, buf, len, flag );

		if ( rc == -1 )
		{
			err = Errno();

			if (( err == EINTR ) && ( cnt++ < max ))
			{
				Log_PrintF( cfg, LOGTYPE_Warning, "Failed to read data '%s' (%ld) Retyring %ld/%ld", Func_StrError(err), err, cnt, max );
				continue;
			}
			else
			{
				if ( ! cfg->cfg_NetReason )
				{
					cfg->cfg_NetReason = mem_ASPrintF( "Failed to read data (%ld)", err );
				}

				Log_PrintF( cfg, LOGTYPE_Error, "Failed to read data '%s' (%ld)", Func_StrError(err), err );
				goto bailout;
			}
		}

		break;
	}

	if ( rc == 0 )
	{
		if ( ! cfg->cfg_NetReason )
		{
			cfg->cfg_NetReason = mem_ASPrintF( "Client closed connection" );
		}

		if ( cfg->cfg_LogUserDisconnect )
		{
			Log_PrintF( cfg, LOGTYPE_Info|LOGTYPE_Event, "User disconnect" );
		}

		goto bailout;
	}

	if (( rc != len ) && ( flag & MSG_WAITALL ))
	{
		Log_PrintF( cfg, LOGTYPE_Error, "Func_NetRead : Invalid data length (%ld != %ld)", rc, len );
		rc = -2;
		goto bailout;
	}

	ObtainSemaphore( & cfg->Server_UpdateSema );
	cfg->SessionStatus.si_Read_Bytes += rc;
	ReleaseSemaphore( & cfg->Server_UpdateSema );

bailout:

	return( rc );
}

// --

S32 Func_NetSend( struct Config *cfg, PTR buf, S32 len )
{
//struct SocketIFace *ISocket;
S32 rc;
S32 max;
S32 cnt;
S32 err;

//	ISocket = cfg->NetSend_ISocket;

	#ifdef _AOS4_
	struct SocketIFace *ISocket = cfg->NetSend_ISocket;
	#else
	struct Library *SocketBase = cfg->NetSend_SocketBase;
	#endif

	cnt = 0;
	max = 3;

	while( TRUE )
	{
		rc = send( cfg->NetSend_ClientSocket, buf, len, 0 );

		if ( rc == -1 )
		{
			err = Errno();

			if (( err == EINTR ) && ( cnt++ < max ))
			{
				Log_PrintF( cfg, LOGTYPE_Warning, "Failed to send data '%s' (%ld) Retyring %ld/%ld", Func_StrError(err), err, cnt, max );
				continue;
			}
			else
			{
				if ( ! cfg->cfg_NetReason )
				{
					cfg->cfg_NetReason = mem_ASPrintF( "Failed to send data (%ld)", err );
				}

				Log_PrintF( cfg, LOGTYPE_Error, "Failed to send data '%s' (%ld)", Func_StrError(err), err );
				goto bailout;
			}
		}

		break;
	}

	if ( rc == 0 )
	{
		if ( ! cfg->cfg_NetReason )
		{
			cfg->cfg_NetReason = mem_ASPrintF( "Client closed connection" );
		}

		if ( cfg->cfg_LogUserDisconnect )
		{
			Log_PrintF( cfg, LOGTYPE_Info|LOGTYPE_Event, "User disconnect" );
		}

		goto bailout;
	}

	ObtainSemaphore( & cfg->Server_UpdateSema );
	cfg->SessionStatus.si_Send_Bytes += rc;
	ReleaseSemaphore( & cfg->Server_UpdateSema );

bailout:

	return( rc );
}

// --

// -- Bring the captured screen to the front so it receives input

void myScreenActivate( struct Config *cfg )
{
struct Screen *scr;
S32 lock;

	scr = cfg->GfxRead_Screen_Adr;

	if ( ! scr )
	{
		return;
	}

	lock = LockIBase( 0 );

	if ( IntuitionBase->FirstScreen == scr )
	{
		UnlockIBase( lock );
		return;
	}

	UnlockIBase( lock );

	ScreenToFront( scr );
}

// --

// -- Build a newline separated list of screens, one per line, in the
// same format Func_ScreenSelect() accepts : public screens by name,
// private screens as "#n WxH" (n = position in the screen list).
// Rebuilt on every call so it always reflects the current screen list.

STR Func_ScreenList( void )
{
static char buf[ 48 * ( MAX_SCREENNAME + 32 )];
struct List *plist;
struct Screen *scr;
struct Screen *next;
struct PubScreenNode *psn;
struct Node *n;
char *p;
S32 lock;
S32 scridx;
S32 count;
S32 len;

	plist = LockPubScreenList();

	lock = LockIBase( 0 );

	p = buf;

	scr = IntuitionBase->FirstScreen;
	scridx = 0;
	count = 0;

	while(( scr ) && ( count < 48 ))
	{
		if (( buf + sizeof( buf )) - p < ( MAX_SCREENNAME + 32 ))
		{
			break;
		}

		next = scr->NextScreen;

		// Public screen ? listed by name, private : "#n WxH"

		psn = NULL;

		if ( plist )
		{
			for( n = plist->lh_Head ; n->ln_Succ ; n = n->ln_Succ )
			{
				if ((( struct PubScreenNode *) n)->psn_Screen == scr )
				{
					psn = (PTR) n;
					break;
				}
			}
		}

		if ( psn )
		{
			len = strlen( psn->psn_Node.ln_Name );

			if ( len > MAX_SCREENNAME )
			{
				len = MAX_SCREENNAME;
			}

			memcpy( p, psn->psn_Node.ln_Name, len );
			p += len;
			*p++ = '\n';
		}
		else
		{
			p += sprintf( p, "#%ld %ldx%ld\n",
				(long) scridx, (long) scr->Width, (long) scr->Height );
		}

		count++;
		scr = next;
		scridx++;
	}

	UnlockIBase( lock );

	if ( plist )
	{
		UnlockPubScreenList();
	}

	*p = 0;

	return( buf );
}

// --

// -- Select the screen to capture, using the same ScreenName setting
// semantics as the GUI : "" or "DEFAULT" = default screen, "#n" =
// position in the screen list (0 = topmost), otherwise a public
// screen name or a private screen title (case insensitive).
// Returns TRUE if the selection was accepted.

S32 Func_ScreenSelect( struct Config *cfg, STR arg )
{
struct Screen *scr;
struct Screen *pscr;
STR name;
S32 idx;
S32 orig;
S32 lock;
char numbuf[24];

	if (( arg == NULL ) || ( ! arg[0] ))
	{
		arg = "";
	}

	// --

	name = arg;

	if (( arg[0] == '#' ) && ( arg[1] >= '0' ) && ( arg[1] <= '9' ))
	{
		// "#n" is positional : validate it exists now, store the
		// canonical form so trailing text (eg "#1 1024x768") is dropped

		orig = atoi( arg + 1 );
		idx = orig;

		lock = LockIBase( 0 );

		scr = IntuitionBase->FirstScreen;

		while(( scr ) && ( idx > 0 ))
		{
			scr = scr->NextScreen;
			idx--;
		}

		UnlockIBase( lock );

		if ( ! scr )
		{
			return( FALSE );
		}

		sprintf( numbuf, "#%ld", (long) orig );
		name = numbuf;
	}
	else if (( arg[0] == 'D' ) || ( arg[0] == 'd' ))
	{
		if ( Func_Strnicmp( arg, "DEFAULT", 8 ) != 0 )
		{
			goto checkname;
		}

		name = "";
	}
	else if ( arg[0] )
	{
checkname:

		// Public screen name ?

		pscr = LockPubScreen( arg );

		if ( pscr )
		{
			UnlockPubScreen( NULL, pscr );
		}
		else
		{
			// Private screen : match the screen title

			lock = LockIBase( 0 );

			scr = IntuitionBase->FirstScreen;

			while( scr )
			{
				if (( scr->Title )
				&&  ( Func_Strnicmp( scr->Title, arg, strlen( arg ) + 1 ) == 0 ))
				{
					break;
				}

				scr = scr->NextScreen;
			}

			UnlockIBase( lock );

			if ( ! scr )
			{
				return( FALSE );
			}
		}
	}

	// --

	strncpy( cfg->cfg_Active_Settings.ScreenName, name, MAX_SCREENNAME );
	cfg->cfg_Active_Settings.ScreenName[MAX_SCREENNAME] = 0;

	// Force the capture loop to re-resolve the screen

	cfg->GfxRead_Screen_Selected		= NULL;
	cfg->GfxRead_Screen_SelectedName[0]	= 0;

	return( TRUE );
}

// --
