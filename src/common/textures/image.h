/*
** image.h
**
** The base texture class
**
**---------------------------------------------------------------------------
**
** Copyright 2004-2016 Marisa Heit
** Copyright 2005-2018 Christoph Oelckers
** Copyright 2017-2025 GZDoom Maintainers and Contributors
** Copyright 2025-2026 UZDoom Maintainers and Contributors
**
** SPDX-License-Identifier: GPL-3.0-or-later
**
**---------------------------------------------------------------------------
**
** Code written prior to 2026 is also licensed under:
**
** SPDX-License-Identifier: BSD-3-Clause
**
**---------------------------------------------------------------------------
**
*/

#pragma once

#include <stdint.h>
#include "tarray.h"
#include "bitmap.h"
#include "memarena.h"

#include "common/utility/basics.h"

#ifndef MAKE_ID
#ifndef __BIG_ENDIAN__
#define MAKE_ID(a,b,c,d)	((uint32_t)((a)|((b)<<8)|((c)<<16)|((d)<<24)))
#else
#define MAKE_ID(a,b,c,d)	((uint32_t)((d)|((c)<<8)|((b)<<16)|((a)<<24)))
#endif
#endif

class FImageSource;
namespace FileSys { class FileReader; }
using FileSys::FileReader;	// [DDS] FImageSource::ReadCompressedPixels (files.h has the same using)
using PrecacheInfo = TMap<int, std::pair<int, int>>;
extern FMemArena ImageArena;

// Pixel store wrapper that can either own the pixels itself or refer to an external store.
struct PalettedPixels
{
	friend class FImageSource;
	TArrayView<uint8_t> Pixels;
private:
	TArray<uint8_t> PixelStore;

public:
	PalettedPixels() = default;
	PalettedPixels(unsigned size)
	{
		PixelStore.Resize(size);
		Pixels.Set(PixelStore.Data(), PixelStore.Size());
	}
	PalettedPixels(uint8_t* data, unsigned size)
	{
		Pixels.Set(data, size);
	}
	bool ownsPixels() const
	{
		return Pixels.Data() == PixelStore.Data();
	}
	uint8_t* Data() const { return Pixels.Data(); }
	unsigned Size() const { return Pixels.Size(); }

	uint8_t& operator[] (size_t index) const
	{
		assert(index < Size());
		return Pixels[index];
	}

};

// This represents a naked image. It has no high level logic attached to it.
// All it can do is provide raw image data to its users.
class FImageSource
{
	friend class FBrightmapTexture;
protected:

	static TArray<FImageSource *>ImageForLump;
	static int NextID;

	int SourceLump;
	int Width = 0, Height = 0;
	int LeftOffset = 0, TopOffset = 0;			// Offsets stored in the image.
	bool bUseGamePalette = false;				// true if this is an image without its own color set.
	int ImageID = -1;
	int NumOfFrames = 1;

	// Internal image creation functions. All external access should go through the cache interface,
	// so that all code can benefit from future improvements to that.

	virtual PalettedPixels CreatePalettedPixels(int conversion, int frame = 0);
	int CopyTranslatedPixels(FBitmap *bmp, const PalEntry *remap, int frame = 0);


public:
	virtual bool SupportRemap0() { return false; }		// Unfortunate hackery that's needed for Hexen's skies. Only the image can know about the needed parameters
	virtual bool IsRawCompatible() { return true; }		// Same thing for mid texture compatibility handling. Can only be determined by looking at the composition data which is private to the image.

	// [DDS] Compressed DDS textures (GZSelaco 9d6ab015a7, 1c5f0b120d; Selaco's names).
	// IsGPUOnly: the stored pixels are already in a GPU block-compressed format (getVKFormat,
	// getGLFormat) and carry their own mip levels, so VkHardwareTexture uploads them as they are
	// when the device has the format. In Selaco such an image could only live on the GPU; here
	// the CPU decoders still read it, for a device without the format and for anything that
	// changes its pixels (a translation, the sprite frame).
	virtual bool IsGPUOnly() { return false; }
	virtual int getGLFormat() const { return 0; }
	virtual int getVKFormat() const { return 0; }
	// [ATLASBC7] What a reader that uploads or premultiplies stored pixels must know ("Engine docs/
	// PARTICLE_ATLAS_COMPRESSED_IMPL_NOTES.md"; the compressed particle atlas is the first). HasPremultipliedAlpha: the stored
	// colour is already multiplied by alpha (a DX10 DDS whose alpha mode says so), so premultiplying it again would darken it.
	// GetStoredMipLevels: how many mip levels the file stores, the top level included (0 or 1: the top level only). The
	// defaults say "nothing stored": every image but such a DDS answers exactly as before.
	virtual bool HasPremultipliedAlpha() { return false; }
	virtual int GetStoredMipLevels() { return 0; }
	// False when the sprite code must not add its 1-pixel filtering frame (FGameTexture::ShouldExpandSprite):
	// the image is placed by its own header and goes up as it is stored.
	virtual bool CanExpandSprite() { return true; }

	void CopySize(FImageSource &other) noexcept
	{
		Width = other.Width;
		Height = other.Height;
		LeftOffset = other.LeftOffset;
		TopOffset = other.TopOffset;
		SourceLump = other.SourceLump;
	}

	// Images are statically allocated and freed in bulk. None of the subclasses may hold any destructible data.
	void *operator new(size_t block) { return ImageArena.Alloc(block); }
	void* operator new(size_t block, void* mem) { return mem; }
	void operator delete(void *block) {}

	bool bMasked = true;						// Image (might) have holes (Assume true unless proven otherwise!)
	int8_t bTranslucent = -1;					// Image has pixels with a non-0/1 value. (-1 means the user needs to do a real check)

	int GetId() const { return ImageID; }

	// 'noremap0' will only be looked at by FPatchTexture and forwarded by FMultipatchTexture.

	// Either returns a reference to the cache, or a newly created item. The return of this has to be considered transient. If you need to store the result, use GetPalettedPixels
	PalettedPixels GetCachedPalettedPixels(int conversion, int frame = 0);

	// tries to get a buffer from the cache. If not available, create a new one. If further references are pending, create a copy.
	TArray<uint8_t> GetPalettedPixels(int conversion, int frame = 0);

	virtual int CopyPixels(FBitmap* bmp, int conversion, int frame = 0);

	// [DDS] Thread safe. Every stored level, top first, exactly as the GPU takes it, in a malloc'd
	// buffer the caller frees: size = all levels, unitSize = the top level, mipLevels = the header's
	// count. Returns bTranslucent. Only IsGPUOnly images have any; the rest give a null buffer.
	virtual int ReadCompressedPixels(FileReader* reader, unsigned char** data, size_t& size, size_t& unitSize, int& mipLevels);

	FBitmap GetCachedBitmap(const PalEntry *remap, int conversion, int *trans = nullptr, int frame = 0);

	static void ClearImages() { ImageArena.FreeAll(); ImageForLump.Clear(); NextID = 0; }
	static FImageSource * GetImage(int lumpnum, bool checkflat);

	// Frame functions

	// Gets number of frames.
	int GetNumOfFrames() { return NumOfFrames; }

	// Gets duration of frame in miliseconds.
	virtual int GetDurationOfFrame(int frame) { return 1000; }

	// Conversion option
	enum EType
	{
		normal = 0,
		luminance = 1,
		noremap0 = 2
	};

	FImageSource(int sourcelump = -1) noexcept : SourceLump(sourcelump) { ImageID = ++NextID; }
	virtual ~FImageSource() = default;

	int GetWidth() const
	{
		return Width;
	}

	int GetHeight() const
	{
		return Height;
	}

	std::pair<int, int> GetSize() const
	{
		return std::make_pair(Width, Height);
	}

	std::pair<int, int> GetOffsets() const
	{
		return std::make_pair(LeftOffset, TopOffset);
	}

	void SetOffsets(int x, int y)
	{
		LeftOffset = x;
		TopOffset = y;
	}

	int LumpNum() const
	{
		return SourceLump;
	}

	bool UseGamePalette() const
	{
		return bUseGamePalette;
	}

	virtual void CollectForPrecache(PrecacheInfo &info, bool requiretruecolor);
	static void BeginPrecaching();
	static void EndPrecaching();
	static void RegisterForPrecache(FImageSource *img, bool requiretruecolor);
};


//==========================================================================
//
// A texture defined in a Build TILESxxx.ART file
//
//==========================================================================
struct FRemapTable;

class FBuildTexture : public FImageSource
{
public:
	FBuildTexture(const FString& pathprefix, int tilenum, const uint8_t* pixels, FRemapTable* translation, int width, int height, int left, int top);
	PalettedPixels CreatePalettedPixels(int conversion, int frame = 0) override;
	int CopyPixels(FBitmap* bmp, int conversion, int frame = 0) override;

protected:
	const uint8_t* RawPixels;
	FRemapTable* Translation;
};


//==========================================================================
//
// An 8-bit palette-indexed image whose pixels are ALREADY IN MEMORY and whose
// colours come from a palette of its own rather than from the game palette.
//
// This exists for loaders that build artwork at run time out of a foreign
// format on the player's disk instead of reading it from a lump: there is a
// decoded pixel buffer and a palette, and no file for FImageSource::GetImage to
// hang an image off. FBuildTexture next door is the same idea welded to Build's
// ART layout and its "index 255 is the hole" rule; this one takes the pixel
// order and the palette from its caller, so any format can use it.
//
// LIFETIME: images live in ImageArena and are freed in bulk WITHOUT their
// destructors running, so this must not own the pixels. `pixels` has to stay
// valid and unmoved for as long as the texture can be drawn -- the caller keeps
// the decoded buffer alive. The same contract FBuildTexture has with its lump.
//
// PIXEL ORDER: GZDoom's paletted pixels are COLUMN-major (index x*Height + y).
// `columnMajor` says the supplied buffer already is, so it is copied straight
// through; otherwise it is row-major (y*Width + x) and gets transposed on read.
// A format that stores its art rotated a quarter turn therefore needs no pixel
// shuffling at all -- hand the bytes over as column-major with width and height
// exchanged, and the rotation is already undone.
//
//==========================================================================

class FPalettedMemoryImage : public FImageSource
{
public:
	// `translation` supplies both the true-colour palette (its Palette[], where
	// an alpha of 0 marks the transparent index) and the paletted renderer's
	// remap (its Remap[]). It must outlive the image, so store it in the
	// translation manager rather than on the stack. `masked` false promises the
	// image has no holes, which lets the renderer treat it as solid.
	FPalettedMemoryImage(const uint8_t* pixels, FRemapTable* translation,
		int width, int height, bool columnMajor = true, bool masked = true);

	PalettedPixels CreatePalettedPixels(int conversion, int frame = 0) override;
	int CopyPixels(FBitmap* bmp, int conversion, int frame = 0) override;

	// The source bytes exactly as given, before any translation: for Realms art the original's own palette indices,
	// where index 0 is the hole its masked span rule skips (E/renderer.c:2635, 11727). The pick's texel test reads
	// these (roth_runtime.cpp, RayObject), not CreatePalettedPixels, whose Remap[] could send another colour to 0.
	// Column-major: texel (x, y) is RawPixels[x * GetHeight() + y]; row-major: RawPixels[y * GetWidth() + x].
	const uint8_t* GetRawPixels() const { return RawPixels; }
	bool IsColumnMajor() const { return ColumnMajor; }

	//----------------------------------------------------------------------
	// WHEN AND HOW OFTEN THESE CONVERT, so that a stall can be attributed
	// rather than guessed at.
	//
	// An image source converts LAZILY on the main thread, the first time
	// something asks for its pixels. That is invisible for a handful of images
	// and very visible for a few hundred, and a loader that builds its textures
	// in memory at level load is exactly the caller that makes a few hundred.
	// Counting it costs two clock reads per conversion and answers the question
	// outright; the `imagestats` console command prints the totals.
	//----------------------------------------------------------------------
	struct ConversionStats
	{
		uint64_t count = 0;       // conversions performed
		uint64_t pixels = 0;      // pixels converted
		double totalMs = 0.;      // wall time spent inside them
		double worstMs = 0.;      // the single worst one
	};
	static const ConversionStats& TrueColourStats();
	static const ConversionStats& PalettedStats();
	static void ResetStats();

protected:
	const uint8_t* RawPixels;
	FRemapTable* Translation;
	bool ColumnMajor;
};


class FTexture;

FTexture* CreateImageTexture(FImageSource* img, int frame = 0) noexcept;
