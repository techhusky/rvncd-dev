
/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

#define TEMP_RP_WIDTH	256

static void myTempRP_Free( struct Config *cfg )
{
	if ( cfg->GfxRead_TempRP )
	{
		if ( cfg->GfxRead_TempRP->BitMap )
		{
			WaitBlit();
			FreeBitMap( cfg->GfxRead_TempRP->BitMap );
		}

		mem_Free( cfg->GfxRead_TempRP );
		cfg->GfxRead_TempRP = NULL;
	}

	if ( cfg->GfxRead_PenBuffer )
	{
		mem_Free( cfg->GfxRead_PenBuffer );
		cfg->GfxRead_PenBuffer = NULL;
	}
}

// --

// Setup the temporary RastPort + pen buffer used by ReadPixelArray8()
// for native (non-RTG) chipset screens.

static void myTempRP_Init( struct Config *cfg, struct Screen *scr )
{
struct RastPort *trp;
struct BitMap *bm;

	myTempRP_Free( cfg );

	trp = mem_AllocClr( sizeof( struct RastPort ));

	if ( ! trp )
	{
		return;
	}

	InitRastPort( trp );

	bm = scr->RastPort.BitMap;

	if ( cfg->GfxRead_Screen_IsP96 )
	{
		// RTG bitmap : use P96 attributes, flags are not meaningful
		trp->BitMap = AllocBitMap( TEMP_RP_WIDTH, 1,
			p96GetBitMapAttr( bm, P96BMA_DEPTH ),
			0,
			NULL
		);
	}
	else
	{
		trp->BitMap = AllocBitMap( TEMP_RP_WIDTH, 1,
			bm->Depth,
			bm->Flags & BMF_INTERLEAVED,
			NULL
		);
	}

	if ( ! trp->BitMap )
	{
		mem_Free( trp );
		return;
	}

	// Max row stride is 256 bytes (16-byte aligned), max 256 rows
	cfg->GfxRead_PenBuffer = mem_Alloc( TEMP_RP_WIDTH * TEMP_RP_WIDTH );

	if ( ! cfg->GfxRead_PenBuffer )
	{
		WaitBlit();
		FreeBitMap( trp->BitMap );
		mem_Free( trp );
		return;
	}

	cfg->GfxRead_TempRP = trp;
}

// --

void myUpdate_Screen_Info( struct Config *cfg, struct Screen *scr )
{
	cfg->GfxRead_Screen_Adr			= scr;
	cfg->GfxRead_Screen_PageWidth	= scr->Width;
	cfg->GfxRead_Screen_PageHeight	= scr->Height;

	// P96 : is this an RTG managed bitmap ?

	#ifndef GFX_NATIVE

	if ( p96GetBitMapAttr( scr->RastPort.BitMap, P96BMA_ISP96 ))
	{
		// GFX v39
		U32 modeid = BestModeID( BIDTAG_ViewPort, & scr->ViewPort, TAG_END );

		// P96 
		RGBFTYPE pixfmt = p96GetBitMapAttr( scr->RastPort.BitMap, P96BMA_RGBFORMAT );

		if ( DoVerbose > 0 )
		{
			Log_PrintF( cfg, LOGTYPE_Info,
				"P96 screen pixfmt=%ld depth=%ld bpp=%ld colormap=%s count=%ld",
				(LONG) pixfmt,
				(LONG) p96GetBitMapAttr( scr->RastPort.BitMap, P96BMA_DEPTH ),
				(LONG) p96GetBitMapAttr( scr->RastPort.BitMap, P96BMA_BITSPERPIXEL ),
				scr->ViewPort.ColorMap ? "yes" : "no",
				scr->ViewPort.ColorMap ? (LONG) scr->ViewPort.ColorMap->Count : -1L
			);
		}

		// P96
		cfg->GfxRead_Screen_ModeID		= modeid;
		cfg->GfxRead_Screen_Format		= myConvert_P96_2_VNC_Mode( pixfmt );
		cfg->GfxRead_Screen_ViewWidth	= p96GetModeIDAttr( modeid, P96IDA_WIDTH );
		cfg->GfxRead_Screen_ViewHeight	= p96GetModeIDAttr( modeid, P96IDA_HEIGHT );
		cfg->GfxRead_Screen_IsP96		= TRUE;

		// CLUT screens : pens read via ReadPixelArray8(), same as native
		if ( cfg->GfxRead_Screen_Format == VNCPix_CLUT )
		{
			myTempRP_Init( cfg, scr );
		}
	}
	else
#endif // GFX_NATIVE
	{
		// Native chipset screen : indexed pens read via graphics.library.
		// No usable ModeID -> forces Page view mode in mySetScreen().

		cfg->GfxRead_Screen_ModeID		= 0;
		cfg->GfxRead_Screen_Format		= VNCPix_CLUT;
		cfg->GfxRead_Screen_ViewWidth	= scr->Width;
		cfg->GfxRead_Screen_ViewHeight	= scr->Height;
		cfg->GfxRead_Screen_IsP96		= FALSE;

		myTempRP_Init( cfg, scr );
	}
}

// --
