/*
** SPDX-License-Identifier: GPL-3.0-or-later
** Copyright (c) 2023-2025 Rene W. Olsen < renewolsen @ gmail . com >
*/

// --

#include "rVNCd.h"

// --

// CLUT screens only store pen values, not RGB data.
// Fetch the screen palette so pens can be expanded
// into the chunky 0x00RRGGBB format ourselves.

static void myRead_Palette( struct Config *cfg, struct Screen *scr )
{
struct ColorMap *cm;
U32 *pal;
U32 *tab;
U32 n;
U32 i;

	cm = scr->ViewPort.ColorMap;

	if ( ! cm )
	{
		return;
	}

	n = cm->Count;

	if ( n > 256 )
	{
		n = 256;
	}

	tab = cfg->GfxRead_PaletteTab;

	GetRGB32( cm, 0, n, tab );

	pal = cfg->GfxRead_Palette;

	for( i=0 ; i<n ; i++ )
	{
		pal[i]	= (( tab[i*3+0] >>  8 ) & 0x00ff0000 )
				| (( tab[i*3+1] >> 16 ) & 0x0000ff00 )
				| (( tab[i*3+2] >> 24 ) & 0x000000ff );
	}

	for( ; i<256 ; i++ )
	{
		pal[i] = 0;
	}
}

// --

void myGet_Screen_Tile( struct Config *cfg, struct Screen *scr, U32 tilenr, U8 *buf1, S32 size )
{
struct RenderInfo ri;
struct TileInfo *ti;
S32 sx;
S32 sy;
S32 ts;

	ti = cfg->GfxRead_Screen_TileInfoBuffer;
	ts = cfg->GfxRead_Screen_TileSize;
	sx = ti[tilenr].X;
	sy = ti[tilenr].Y;

	if ( cfg->GfxRead_Screen_ViewMode == VIEWMODE_View )
	{
		if ( cfg->GfxRead_Screen_Adr->ViewPort.DxOffset < 0 )
		{
			sx -= cfg->GfxRead_Screen_Adr->ViewPort.DxOffset;
		}

		if ( cfg->GfxRead_Screen_Adr->ViewPort.DyOffset < 0 )
		{
			sy -= cfg->GfxRead_Screen_Adr->ViewPort.DyOffset;
		}
	}

	// We need to clear the tile first?
	if ( ti[tilenr].C )
	{
		memset( buf1, 0, size );
	}

	if ( cfg->GfxRead_Screen_Format == VNCPix_CLUT )
	{
		// Indexed (8bpp) clients get pen indices directly, no palette needed
		if ( cfg->GfxRead_Encode_Format == VNCPix_CLUT )
		{
			U8 *dst8;

			// ReadPixelArray8() returns pen values for both native
			// planar bitmaps and P96 chunky CLUT bitmaps, at any depth.
			// Rows are padded to RASSIZE( W, 1 ) bytes.

			struct RastPort *trp = cfg->GfxRead_TempRP;
			U8 *pens = cfg->GfxRead_PenBuffer;
			U32 W = ti[tilenr].W;
			U32 H = ti[tilenr].H;
			U32 stride;
			U32 x;
			U32 y;

			if ( trp && pens )
			{
				ReadPixelArray8(
					& scr->RastPort,		// rp
					(UWORD) sx,			// xstart
					(UWORD) sy,			// ystart
					(UWORD) ( sx + W - 1 ),	// xstop
					(UWORD) ( sy + H - 1 ),	// ystop
					pens,				// array
					trp					// temprp
				);

				// Rows are padded to a multiple of 16 bytes
				stride = ( W + 15 ) & ~15;
				dst8 = (PTR) buf1;

				for( y=0 ; y<ts ; y++ )
				{
					for( x=0 ; x<ts ; x++ )
					{
						dst8[y*ts+x] = ( ( x<W ) && ( y<H ) ) ? pens[y*stride+x] : 0;
					}
				}
			}
			else
			{
				memset( buf1, 0, size );
			}
		}
		else
		{
		U32 *pal;
		U32 *dst;

		// CLUT screens store pen values, not RGB data.
		myRead_Palette( cfg, scr );

		pal = cfg->GfxRead_Palette;
		dst = (PTR) buf1;

		{
			// ReadPixelArray8() returns pen values for both native
			// planar bitmaps and P96 chunky CLUT bitmaps, at any depth.
			// Rows are padded to RASSIZE( W, 1 ) bytes.

			struct RastPort *trp = cfg->GfxRead_TempRP;
			U8 *pens = cfg->GfxRead_PenBuffer;
			U32 W = ti[tilenr].W;
			U32 H = ti[tilenr].H;
			U32 stride;
			U32 x;
			U32 y;

			if ( trp && pens )
			{
				ReadPixelArray8(
					& scr->RastPort,		// rp
					(UWORD) sx,			// xstart
					(UWORD) sy,			// ystart
					(UWORD) ( sx + W - 1 ),	// xstop
					(UWORD) ( sy + H - 1 ),	// ystop
					pens,				// array
					trp					// temprp
				);

				// Rows are padded to a multiple of 16 bytes
				stride = ( W + 15 ) & ~15;

				for( y=0 ; y<ts ; y++ )
				{
					for( x=0 ; x<ts ; x++ )
					{
						dst[y*ts+x] = ( ( x<W ) && ( y<H ) ) ? pal[ pens[y*stride+x] ] : 0;
					}
				}
			}
			else
			{
				memset( buf1, 0, size );
			}
		}
		}
	}
	else
	{
		// P96
		ri.Memory		= buf1;
		ri.BytesPerRow	= cfg->GfxRead_Encode_FormatSize * ts;
		ri.RGBFormat	= cfg->GfxRead_Encode_Format2;

		p96ReadPixelArray(
			& ri, 				// ri
			0,					// DestX, 
			0,					// DestY, 
			& scr->RastPort,	// rp 
			sx,					// SrcX, 
			sy,					// SrcY, 
			ti[tilenr].W,		// SizeX (Width)
			ti[tilenr].H		// SizeY (Height)
		);
	}
}

// --
