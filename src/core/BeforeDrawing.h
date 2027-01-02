// Gets a turn in every frame right before the game draws it.
#pragma once
#include "cIGZSystemService.h"

class cIGZFrameWork;

// The game keeps a reference until the frame after Stop: this object must live as long as the DLL.
class BeforeDrawing final : public cIGZSystemService
{
public:
	using Callback = void (*)(void* context);

	// False when the game refuses it.
	bool Start(cIGZFrameWork& framework, Callback callback, void* context);
	void Stop(cIGZFrameWork& framework);

	bool QueryInterface(uint32_t riid, void** object) override;
	uint32_t AddRef() override { return ++references_; }
	uint32_t Release() override { return references_ > 0 ? --references_ : 0; }

	uint32_t GetServiceID() override;
	void SetServiceID(uint32_t) override {}
	int32_t GetServicePriority() override;
	bool IsServiceRunning() override { return callback_ != nullptr; }
	void SetServiceRunning(bool) override {}
	bool Init() override { return true; }
	bool Shutdown() override { return true; }
	bool OnTick(uint32_t) override;
	bool OnIdle(uint32_t) override { return true; }
	int32_t GetServiceTickPriority() override { return GetServicePriority(); }

private:
	Callback callback_ = nullptr;
	void* context_ = nullptr;
	uint32_t references_ = 0;
};
