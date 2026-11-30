/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "rVNCd.h"

struct JPEGComHandle;
struct RVNCJpegInterface;

/* jpeg.library 6.2, main interface version 1, from OS4Depot jpeg_lib.lha. */
struct RVNCJpegInterface
{
	struct InterfaceData data;
	APTR standardAndDecompressMethods[9];
	ULONG APICALL (*allocCompress)(struct RVNCJpegInterface *, struct JPEGComHandle **, struct TagItem *);
	APTR allocCompressVarargs;
	ULONG APICALL (*freeCompress)(struct RVNCJpegInterface *, struct JPEGComHandle *);
	ULONG APICALL (*compress)(struct RVNCJpegInterface *, struct JPEGComHandle *, struct TagItem *);
};

#define JPEG_TAG_BASE (TAG_USER + 0x80000)
#define JPEG_DEST_BUFFER (JPEG_TAG_BASE + 3)
#define JPEG_DEST_LENGTH (JPEG_TAG_BASE + 4)
#define JPEG_SRC_RGB (JPEG_TAG_BASE + 12)
#define JPEG_WIDTH (JPEG_TAG_BASE + 20)
#define JPEG_HEIGHT (JPEG_TAG_BASE + 21)
#define JPEG_QUALITY (JPEG_TAG_BASE + 25)

static struct Library *jpegLibrary;
static struct RVNCJpegInterface *jpegInterface;

void RFBJPEGInit( void )
{
	jpegLibrary = OpenLibrary( "jpeg.library", 6 );
	if ( jpegLibrary )
	{
		jpegInterface = (PTR) GetInterface( jpegLibrary, "main", 1, NULL );
		if ( ! jpegInterface )
			RFBJPEGFree();
	}
}

void RFBJPEGFree( void )
{
	if ( jpegInterface )
	{
		DropInterface( (PTR) jpegInterface );
		jpegInterface = NULL;
	}
	if ( jpegLibrary )
	{
		CloseLibrary( jpegLibrary );
		jpegLibrary = NULL;
	}
}

S32 RFBJPEGAvailable( void )
{
	return( jpegInterface != NULL );
}

S32 RFBEncodeJPEG( const U8 *rgb, U32 width, U32 height, U32 quality, U8 *out, U32 capacity )
{
	struct JPEGComHandle *handle = NULL;
	UBYTE *stream = NULL;
	ULONG length = 0;
	S32 result = 0;

	if ( ! jpegInterface )
		return( 0 );

	struct TagItem destination[] =
	{
		{ JPEG_DEST_BUFFER, (ULONG) &stream },
		{ JPEG_DEST_LENGTH, (ULONG) &length },
		{ TAG_END, 0 }
	};
	struct TagItem source[] =
	{
		{ JPEG_SRC_RGB, (ULONG) rgb },
		{ JPEG_WIDTH, width },
		{ JPEG_HEIGHT, height },
		{ JPEG_QUALITY, quality },
		{ TAG_END, 0 }
	};

	if ( ! jpegInterface->allocCompress( &handle, destination ))
	{
		ULONG error = jpegInterface->compress( handle, source );
		jpegInterface->freeCompress( handle );

		if ( ! error && stream && length <= capacity )
		{
			memcpy( out, stream, length );
			result = length;
		}
	}
	if ( stream )
		FreeVec( stream );

	return( result );
}
