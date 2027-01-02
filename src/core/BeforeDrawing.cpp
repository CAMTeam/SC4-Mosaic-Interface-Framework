// Sources, SimCity 4.exe 1.1.641 (disasm): in every frame the services of the framework get their turn (OnTick, 0x0087A74B), the one
// with the highest tick priority first (AddToTick, 0x00879BB9):
//  * 5000001, the window manager (0x009DC5F1): it gives posted mouse messages to the windows.
//  * 5000000, the message server (0x0092EB40).
//  * 1500000, the graphics driver (0x0098FDD1, AddToTick at 0x00990BF0). Its turn (0x0098DF90) is Present (0x0098E5C0): a message of
//    the canvas (0x0098C690, type 4) paints the city and the windows (Plot, 0x009DAC47 and 0x009DB9E3), then SC4RenderServices
//    draws the windows of MOSAIC (0x0098E769).
//  * -2000000, the simulation (0x00704142).
// So with a priority just over the one of the driver, whatever the game has opened since the last frame can still be hidden or covered.
// Confidence: probable. Not yet tested in game.

#include "core/BeforeDrawing.h"

#include "cIGZFrameWork.h"

namespace
{
	constexpr uint32_t kServiceID = 0x7B511204;
	constexpr int32_t kGraphicsDriverPriority = 1500000;
}

bool BeforeDrawing::Start(cIGZFrameWork& framework, Callback callback, void* context)
{
	callback_ = callback;
	context_ = context;
	if (framework.AddToTick(this)) return true;
	callback_ = nullptr;
	return false;
}

void BeforeDrawing::Stop(cIGZFrameWork& framework)
{
	if (!callback_) return;
	callback_ = nullptr;
	framework.RemoveFromTick(this);
}

bool BeforeDrawing::QueryInterface(uint32_t riid, void** object)
{
	if (riid != GZIID_cIGZSystemService && riid != GZIID_cIGZUnknown) return false;
	*object = static_cast<cIGZSystemService*>(this);
	AddRef();
	return true;
}

uint32_t BeforeDrawing::GetServiceID() { return kServiceID; }
int32_t BeforeDrawing::GetServicePriority() { return kGraphicsDriverPriority + 1; }

bool BeforeDrawing::OnTick(uint32_t)
{
	if (callback_) callback_(context_);
	return true;
}
