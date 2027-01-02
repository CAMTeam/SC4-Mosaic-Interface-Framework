#include "dialogs/DialogPictures.h"
#include "dialogs/DialogReader.h"
#include "core/Theme.h"

#include "cIGZImGuiService.h"
#include "ImGuiTexture.h"

#include <algorithm>

namespace
{
	constexpr int32_t kLargestMoving = 45000;   // pixels
}

Dialogs::Pictures::Pictures(cIGZImGuiService& service) : service_(service) {}
Dialogs::Pictures::~Pictures() = default;

void Dialogs::Pictures::Read(cIGZWin& window, const Dialog& dialog, bool onlyMoving)
{
	std::map<uint64_t, Entry> old;
	if (!onlyMoving) old.swap(entries_);
	for (const Control& control : dialog.controls)
	{
		const bool isCanvas = control.kind == Kind::Canvas;
		const bool hasPicture = control.kind == Kind::Picture || isCanvas || (control.kind == Kind::Button && control.text.empty() && control.icon.empty());
		if (!hasPicture || control.isLive || (onlyMoving && (!isCanvas || control.area.Width() * control.area.Height() > kLargestMoving))) continue;
		Area part;
		const auto image = ImageOf(window, control, part);
		// A background never changes, and is large.
		if (const auto before = old.find(control.id); control.isBackground && image && before != old.end() && static_cast<cIGZBuffer*>(before->second.background) == static_cast<cIGZBuffer*>(image))
		{
			entries_.try_emplace(control.id, std::move(before->second));
			continue;
		}
		Pixels pixels;
		if (!image || !ReadPixels(*image, part.left, part.top, part.Width(), part.Height(), pixels)) continue;
		if (control.isTiled)
		{
			const auto width = static_cast<uint32_t>(std::min(control.area.Width(), kLargestPicture)), height = static_cast<uint32_t>(std::min(control.area.Height(), kLargestPicture));
			pixels = { Tiled(pixels.colours, pixels.width, pixels.height, width, height), width, height };
		}
		if (control.isOnlyIfPainted && HasOneColour(pixels.colours)) continue;
		// An empty panel of the original, such as the one behind the sliders of the audio options.
		if (control.kind == Kind::Picture && !dialog.look.hasOwnBackground && HasOneColour(pixels.colours) && IsPaper(pixels.colours)) continue;
		const bool isLight = isCanvas ? IsPaper(pixels.colours) || (!control.isOnlyIfPainted && !dialog.look.hasOwnBackground && FillPaper(pixels.colours)) : control.kind == Kind::Picture && IsArtOnPaper(pixels.colours, pixels.width);
		if (isLight && !dialog.look.hasOwnBackground) Recolour(pixels.colours, Theme::palette.panel, Theme::palette.strong);
		Entry entry;
		if (const auto before = old.find(control.id); before != old.end()) entry = std::move(before->second);
		Entry& target = entries_.try_emplace(control.id, std::move(entry)).first->second;
		if (target.pixels.width == pixels.width && target.pixels.colours == pixels.colours) continue;
		target.pixels = std::move(pixels);
		if (control.isBackground) target.background = image;
		target.hasChanged = true;
	}
}

Dialogs::Picture Dialogs::Pictures::Get(uint64_t control)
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
	return { (ImTextureID)(intptr_t)entry.texture->GetID(), static_cast<float>(entry.pixels.width), static_cast<float>(entry.pixels.height) };
}

void Dialogs::Pictures::Clear() { entries_.clear(); }
