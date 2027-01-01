#include "dialogs/DialogPictures.h"
#include "dialogs/DialogReader.h"

#include "cIGZImGuiService.h"
#include "ImGuiTexture.h"

Dialogs::Pictures::Pictures(cIGZImGuiService& service) : service_(service) {}
Dialogs::Pictures::~Pictures() = default;

void Dialogs::Pictures::Read(cIGZWinMgr& manager, const Dialog& dialog)
{
	std::map<uint64_t, Entry> old;
	old.swap(entries_);
	for (const Control& control : dialog.controls)
	{
		const bool hasPicture = control.kind == Kind::Picture || (control.kind == Kind::Button && control.text.empty());
		if (!hasPicture) continue;
		Area part;
		cIGZBuffer* const image = ImageOf(manager, dialog.id, control, part);
		Pixels pixels;
		if (!image || !ReadPixels(*image, part.left, part.top, part.Width(), part.Height(), pixels)) continue;
		Entry entry;
		if (const auto before = old.find(control.id); before != old.end()) entry = std::move(before->second);
		if (entry.pixels.width != pixels.width || entry.pixels.colours != pixels.colours)
		{
			entry.pixels = std::move(pixels);
			entry.hasChanged = true;
		}
		entries_.emplace(control.id, std::move(entry));
	}
}

ImTextureID Dialogs::Pictures::Get(uint64_t control)
{
	const auto found = entries_.find(control);
	if (found == entries_.end()) return {};
	Entry& entry = found->second;
	if (entry.hasChanged || !entry.texture || entry.generation != service_.GetDeviceGeneration())
	{
		auto texture = std::make_unique<ImGuiTexture>();
		if (!texture->Create(&service_, entry.pixels.width, entry.pixels.height, entry.pixels.colours.data())) return {};
		entry.texture = std::move(texture);
		entry.generation = service_.GetDeviceGeneration();
		entry.hasChanged = false;
	}
	return (ImTextureID)(intptr_t)entry.texture->GetID();
}

void Dialogs::Pictures::Clear() { entries_.clear(); }
