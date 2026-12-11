/* SPDX-License-Identifier: GPL-3.0-or-later */
#version 450

layout(binding = 0) uniform sampler2D currentSnapshot;
layout(binding = 1) uniform sampler2D previousSnapshot;
layout(std140, binding = 2) uniform Capture
{
	ivec2 captureSize;
	int tileSize;
};
layout(location = 0) out vec4 flag;

// One fragment compares up to 8x8 source pixels inside a single tile.
// The target dimensions are ceil(captureSize / tileSize) * blocksPerTile.
void main()
{
	const int blockSize = 8;
	int blocksPerTile = (tileSize + blockSize - 1) / blockSize;
	ivec2 block = ivec2(gl_FragCoord.xy);
	ivec2 tile = block / blocksPerTile;
	ivec2 tileOrigin = tile * tileSize;
	ivec2 first = tileOrigin + (block - tile * blocksPerTile) * blockSize;
	ivec2 end = min(first + blockSize, min(tileOrigin + tileSize, captureSize));

	flag = vec4(0.0);
	for (int y = first.y; y < end.y; ++y)
	{
		for (int x = first.x; x < end.x; ++x)
		{
			ivec2 pixel = ivec2(x, y);
			if (any(notEqual(texelFetch(currentSnapshot, pixel, 0),
			                 texelFetch(previousSnapshot, pixel, 0))))
			{
				flag.r = 1.0;
				return;
			}
		}
	}
}
