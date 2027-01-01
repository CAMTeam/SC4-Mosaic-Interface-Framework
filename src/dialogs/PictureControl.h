// GZWinBMP, the picture control of the game. gzcom-dll has no header for it.
// Source: SimCity 4.exe 1.1.641, vtable 0x00ADF66C.
#pragma once
#include "cIGZUnknown.h"

class cIGZBuffer;
class cIGZWin;
class cRZRect;

static const uint32_t GZIID_cIGZWinBMP = 0xC12CEA13;   // table at 0x00B16FB0

class cIGZWinBMP : public cIGZUnknown
{
public:
	virtual cIGZWin* AsIGZWin() = 0;
	virtual void SetImage(cIGZBuffer* image) = 0;
	virtual bool GetImageAs(uint32_t riid, void** ppvObj) = 0;   // with a new reference; false without an image
	virtual void SetTransparency(bool isTransparent, float value) = 0;
	virtual void GetTransparency(bool& isTransparent, float& value) = 0;
	virtual void SetImageArea(const cRZRect& area) = 0;
	virtual void GetImageArea(cRZRect& area) = 0;
};
