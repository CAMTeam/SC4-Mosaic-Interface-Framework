#include "dialogs/DialogPanel.h"
#include "core/Theme.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

// What the functions below share during one Draw.
struct Dialogs::Panel::Frame
{
	const Dialog& dialog;
	const PictureOf& pictureOf;
	const IconSet& icons;
	float scale;
	ImDrawList* draw;
	Action action;
};

namespace
{
	using namespace Dialogs;

	// In pixels of the original window.
	namespace Size
	{
		constexpr int32_t kTitle = 22;         // a text as high as this is a title
		constexpr float kTitleText = 16.0f;
		constexpr float kText = 13.5f;
		constexpr float kSmallestText = 9.0f;
		constexpr int32_t kLargestRow = 26;    // a control as high as this, or lower, is in a row with others
		constexpr float kLargestIcon = 48.0f;
		constexpr float kGutter = 2.0f;        // most texts of the original have it
	}

	constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

	bool IsTitle(const Control& control)
	{
		return (control.kind == Kind::Text || control.kind == Kind::Edit) && control.area.top < 20 &&
			control.area.Height() >= Size::kTitle && control.area.Height() <= 40;
	}

	ImU32 Solid(uint32_t rgb) { return IM_COL32(rgb >> 16 & 0xFF, rgb >> 8 & 0xFF, rgb & 0xFF, 255); }

	ImU32 ColourOf(const Control& control, const Look& look)
	{
		if (look.header && IsTitle(control)) return Theme::TextOn(Solid(*look.header));
		if (look.hasOwnBackground) return control.isEnabled ? Solid(control.colour) : Theme::WithAlpha(Solid(control.colour), 128);
		if (!control.isEnabled) return Theme::palette.quiet;
		switch (ToneOf(control.colour))
		{
		case Tone::Good: return Theme::palette.good;
		case Tone::Bad: return Theme::palette.bad;
		case Tone::Other: return Theme::palette.accent;
		default: return IsTitle(control) || control.align == Align::Right ? Theme::palette.strong : Theme::palette.text;
		}
	}

	float WidthOf(const std::string& text, float size, float wrap = 0.0f)
	{
		return ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, wrap, text.c_str()).x;
	}

	// One line, made smaller when it does not fit.
	void Line(ImDrawList* draw, const std::string& text, ImVec2 from, ImVec2 to, Align align, float size, float smallest, ImU32 colour)
	{
		const float room = to.x - from.x;
		const float width = WidthOf(text, size);
		if (width > room && width > 0.0f) size = std::max(size * room / width, smallest);
		const float free = room - WidthOf(text, size);
		const float x = from.x + (align == Align::Right ? free : align == Align::Centre ? free * 0.5f : 0.0f);
		draw->AddText(nullptr, size, ImVec2(std::max(x, from.x), (from.y + to.y - size) * 0.5f), colour, text.c_str());
	}

	void Hint(const std::string& text, float scale)
	{
		if (text.empty() || !ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) return;
		Theme::Tip(text, 10.0f * scale, 300.0f * scale);
	}

	// On a picture of the creator, a control of MOSAIC needs a ground that hides it.
	void DrawGround(ImDrawList* draw, const Look& look, ImVec2 from, ImVec2 to)
	{
		if (look.hasOwnBackground) draw->AddRectFilled(from, to, Theme::Opaque(Theme::palette.header));
	}

	// The game does not stretch its pictures either.
	ImVec2 EndOf(const Picture& picture, ImVec2 from, float scale) { return ImVec2(from.x + picture.width * scale, from.y + picture.height * scale); }

	// As the game draws the frame of a window (0x008D8800): the corners keep their size, the rest fills the space between them.
	void DrawFrame(ImDrawList* draw, const Picture& picture, ImVec2 from, ImVec2 to, float scale)
	{
		const float width = std::min(picture.width * scale / 3.0f, (to.x - from.x) * 0.5f), height = std::min(picture.height * scale / 3.0f, (to.y - from.y) * 0.5f);
		const float x[] = { from.x, from.x + width, to.x - width, to.x }, y[] = { from.y, from.y + height, to.y - height, to.y };
		for (int row = 0; row < 3; ++row)
			for (int column = 0; column < 3; ++column)
				draw->AddImage(picture.texture, ImVec2(x[column], y[row]), ImVec2(x[column + 1], y[row + 1]),
					ImVec2(static_cast<float>(column) / 3.0f, static_cast<float>(row) / 3.0f), ImVec2(static_cast<float>(column + 1) / 3.0f, static_cast<float>(row + 1) / 3.0f));
	}

	void Act(Action& action, const Control& control, Action::Kind kind, int32_t value = 0)
	{
		action.kind = kind;
		action.control = control.id;
		action.value = value;
	}
}

Dialogs::Action Dialogs::Panel::Draw(const Dialog& dialog, const PictureOf& pictureOf, const IconSet& icons, float wantedScale, float top, float bottom, bool isBehind)
{
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const bool hasLive = HasLive(dialog);
	const float scale = hasLive ? 1.0f : ScaleOf(dialog.place, wantedScale, screen.x, screen.y);
	const float width = static_cast<float>(dialog.place.Width()), height = static_cast<float>(dialog.place.Height());
	const ImVec2 size(width * scale, height * scale);
	// What the game leaves over `top` must be covered too.
	const float highest = static_cast<float>(dialog.place.top) >= top ? top : 0.0f;
	const ImVec2 corner(static_cast<float>(dialog.place.left), static_cast<float>(dialog.place.top));
	const ImVec2 at = hasLive ? corner : ImVec2(std::floor(Position(static_cast<float>(dialog.place.left), width, size.x, screen.x)),
		std::floor(highest + Position(static_cast<float>(dialog.place.top) - highest, height, size.y, bottom - highest)));

	ImGui::SetNextWindowPos(at);
	ImGui::SetNextWindowSize(ImVec2(size.x + 1.0f, size.y + 1.0f));   // nothing of the original may be seen at the edge
	const bool isNew = dialog_ != dialog.id;
	if (isNew) isHeld_ = false;
	if (isNew) writing_ = 0;
	if (isNew && dialog.isModal) ImGui::SetNextWindowFocus();          // above the other windows of MOSAIC
	dialog_ = dialog.id;
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
	char name[40]{};
	std::snprintf(name, sizeof(name), "##MosaicDialog%llX_%X", static_cast<unsigned long long>(dialog.id), static_cast<unsigned>(dialog.stack));
	const bool isVisible = ImGui::Begin(name, nullptr, kWindowFlags | (dialog.isModal ? 0 : ImGuiWindowFlags_NoBringToFrontOnFocus) |
		(isBehind || !TakesMouse(dialog) ? ImGuiWindowFlags_NoInputs : 0));
	ImGui::PopStyleVar(3);
	Frame frame{ dialog, pictureOf, icons, scale, ImGui::GetWindowDrawList(), {} };
	frame.action.dialog = dialog.id;
	if (isVisible)
	{
		const ImVec2 end(at.x + size.x + 1.0f, at.y + size.y + 1.0f);
		const std::vector<Area> ground = GroundOf(dialog);
		FillGround(frame, ground, at, end, dialog.place.Height(), Theme::Opaque(Theme::palette.panel));
		for (const Control& control : dialog.controls)
			if (IsTitle(control) && (dialog.look.header || !dialog.look.hasOwnBackground))
				FillGround(frame, ground, at, end, control.area.bottom + 4, dialog.look.header ? Solid(*dialog.look.header) : Theme::Opaque(Theme::palette.header));
		frame.draw->AddRect(at, end, Theme::palette.edge);
		for (const Control& control : dialog.controls)
		{
			const ImVec2 from(at.x + static_cast<float>(control.area.left) * scale, at.y + static_cast<float>(control.area.top) * scale);
			const ImVec2 to(at.x + static_cast<float>(control.area.right) * scale, at.y + static_cast<float>(control.area.bottom) * scale);
			if (to.x <= from.x || to.y <= from.y) continue;
			ImGui::PushID(reinterpret_cast<const void*>(static_cast<uintptr_t>(control.id)));
			switch (control.kind)
			{
			case Kind::Text: DrawText(frame, control, from, to); break;
			case Kind::Edit: DrawEdit(frame, control, from, to); break;
			case Kind::Button: DrawButton(frame, control, from, to); break;
			case Kind::Check: DrawCheck(frame, control, from, to); break;
			case Kind::Slider: DrawSlider(frame, control, from, to); break;
			case Kind::Picture: DrawPicture(frame, control, from, to); break;
			case Kind::Canvas: DrawCanvas(frame, control, from, to); break;
			case Kind::Fill: frame.draw->AddRectFilled(from, to, Solid(control.colour)); break;
			}
			ImGui::PopID();
		}
		Move(frame, at, size, top, bottom);
	}
	ImGui::End();
	return frame.action;
}

// The player can hold a window wherever there is nothing to use. The original goes too: this one lies over it.
void Dialogs::Panel::Move(Frame& frame, ImVec2 at, ImVec2 size, float top, float bottom)
{
	if (!frame.dialog.isMovable) return;
	if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) isHeld_ = false;
	else if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && !ImGui::IsAnyItemActive())
	{
		isHeld_ = true;
		// Near an edge the original can be beside the middle of this window. It goes there first, or it would move alone for a while.
		const Area& place = frame.dialog.place;
		frame.action.x = static_cast<int32_t>(std::lround(at.x + (size.x - static_cast<float>(place.Width())) * 0.5f)) - place.left;
		frame.action.y = static_cast<int32_t>(std::lround(at.y + (size.y - static_cast<float>(place.Height())) * 0.5f)) - place.top;
		if (frame.action.x != 0 || frame.action.y != 0) frame.action.kind = Action::Kind::Move;
		return;
	}
	if (!isHeld_ || frame.action.kind != Action::Kind::None) return;
	const ImVec2 mouse = ImGui::GetIO().MouseDelta;
	frame.action.x = WayTo(at.x, size.x, mouse.x, 0.0f, ImGui::GetIO().DisplaySize.x);
	frame.action.y = WayTo(at.y, size.y, mouse.y, top, bottom);
	if (frame.action.x != 0 || frame.action.y != 0) frame.action.kind = Action::Kind::Move;
}

// The part of the window above `bottom`, but not the places that are left open.
void Dialogs::Panel::FillGround(Frame& frame, const std::vector<Area>& ground, ImVec2 at, ImVec2 end, int32_t bottom, ImU32 colour)
{
	const Area& place = frame.dialog.place;
	for (const Area& whole : ground)
	{
		const Area part = Common(whole, { 0, 0, place.Width(), bottom });
		if (part.Width() <= 0 || part.Height() <= 0) continue;
		// The last ones reach to the edge, which is one pixel further.
		const ImVec2 to(part.right == place.Width() ? end.x : at.x + static_cast<float>(part.right) * frame.scale,
			part.bottom == place.Height() ? end.y : at.y + static_cast<float>(part.bottom) * frame.scale);
		frame.draw->AddRectFilled(ImVec2(at.x + static_cast<float>(part.left) * frame.scale, at.y + static_cast<float>(part.top) * frame.scale), to, colour);
	}
}

void Dialogs::Panel::DrawText(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	if (control.text.empty()) return;
	const float scale = frame.scale;
	const float gutter = Size::kGutter * scale;
	const bool isTitle = IsTitle(control);
	const float size = (isTitle ? Size::kTitleText : Size::kText) * scale;
	const ImU32 colour = ColourOf(control, frame.dialog.look);
	const bool isRow = control.area.Height() <= Size::kLargestRow;
	// A thin line below a name at the left, as in a table.
	if (!frame.dialog.look.hasOwnBackground && isRow && !isTitle && control.align == Align::Left && control.area.left < frame.dialog.place.Width() / 5 && !control.isWrapped)
	{
		const ImVec2 window = ImGui::GetWindowPos();
		const float margin = static_cast<float>(control.area.left) * scale;
		frame.draw->AddLine(ImVec2(window.x + margin, to.y), ImVec2(window.x + ImGui::GetWindowWidth() - margin, to.y), Theme::palette.line);
	}
	if (isRow || !control.isWrapped)
	{
		const ImVec2 end(to.x - gutter, isRow || control.isLabel ? to.y : from.y + size * 1.3f);
		Line(frame.draw, control.text, ImVec2(from.x + gutter, from.y), end, control.align, size, Size::kSmallestText * scale, colour);
		return;
	}
	// Segoe UI needs other room than the font of the original: smaller until it fits.
	const float room = to.x - from.x - gutter * 2.0f;
	const auto heightAt = [&](float textSize) { return ImGui::GetFont()->CalcTextSizeA(textSize, FLT_MAX, room, control.text.c_str()).y; };
	float fitting = size;
	while (fitting > Size::kSmallestText * scale && heightAt(fitting) > to.y - from.y) fitting -= 0.5f * scale;
	const float top = control.isInMiddle ? from.y + std::max((to.y - from.y - heightAt(fitting)) * 0.5f, 0.0f) : from.y;
	frame.draw->AddText(nullptr, fitting, ImVec2(from.x + gutter, top), colour, control.text.c_str(), nullptr, room);
}

void Dialogs::Panel::DrawEdit(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	const float scale = frame.scale;
	// The field of ImGui keeps its own text while the player writes, and the one of the game at all other times.
	if (writing_ != control.id) std::snprintf(text_.data(), text_.size(), "%s", control.text.c_str());
	ImGui::SetCursorScreenPos(from);
	ImGui::SetNextItemWidth(to.x - from.x);
	ImGui::PushFont(nullptr, (IsTitle(control) ? Size::kTitleText : Size::kText) * scale);
	const float free = std::max(to.y - from.y - ImGui::GetTextLineHeight(), 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f * scale, free * 0.5f));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
	const Theme::ImGuiColours colours;
	ImGui::PushStyleColor(ImGuiCol_FrameBg, IsTitle(control) ? Theme::kNothing : Theme::palette.card);
	ImGui::PushStyleColor(ImGuiCol_Text, ColourOf(control, frame.dialog.look));
	ImGui::InputText("##field", text_.data(), std::min<std::size_t>(text_.size(), control.longest ? control.longest + std::size_t(1) : text_.size()));
	ImGui::PopStyleColor(2);
	ImGui::PopStyleVar(2);
	ImGui::PopFont();
	if (ImGui::IsItemHovered() || ImGui::IsItemActive()) frame.draw->AddLine(ImVec2(from.x, to.y), to, Theme::palette.accent);
	if (ImGui::IsItemActive()) writing_ = control.id;
	else if (writing_ == control.id) writing_ = 0;
	// At every letter: the dialog can close at any time, and the game reads the field then.
	if (ImGui::IsItemEdited())
	{
		Act(frame.action, control, Action::Kind::Write);
		frame.action.text = text_.data();
	}
}

void Dialogs::Panel::DrawButton(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	if (control.isLabel)
	{
		// No light under the mouse: it would look like a button. A click is passed on, as in the original.
		ImGui::SetCursorScreenPos(from);
		ImGui::SetNextItemAllowOverlap();
		const bool isClicked = ImGui::InvisibleButton("label", ImVec2(to.x - from.x, to.y - from.y));
		if (control.isEnabled && control.takesMouse && isClicked) Act(frame.action, control, Action::Kind::Click);
		if (control.isEnabled) Hint(control.hint, frame.scale);
		DrawText(frame, control, from, to);
		return;
	}
	const Picture picture = control.text.empty() && control.icon.empty() ? frame.pictureOf(control.id) : Picture();
	if (!control.icon.empty()) DrawIcon(frame, control, from, to);
	else if (picture.texture) frame.draw->AddImage(picture.texture, from, EndOf(picture, from, frame.scale));
	else if (!control.text.empty() || control.isDropDown)   // some buttons of the original cannot be seen: they only have a tip or lie over a picture
	{
		DrawGround(frame.draw, frame.dialog.look, from, to);
		frame.draw->AddRectFilled(from, to, control.isOn ? Theme::palette.open : Theme::palette.card);
		frame.draw->AddRect(from, to, Theme::palette.edge);
	}
	if (control.isEnabled && Theme::HotArea(frame.draw, "button", from, to)) Act(frame.action, control, Action::Kind::Click);
	if (control.isEnabled) Hint(control.hint, frame.scale);
	const float margin = 4.0f * frame.scale, arrow = control.isDropDown ? 14.0f * frame.scale : 0.0f;
	if (control.isDropDown)
	{
		const float x = to.x - 10.0f * frame.scale, y = (from.y + to.y) * 0.5f, half = 4.0f * frame.scale;
		frame.draw->AddTriangleFilled(ImVec2(x - half, y - half * 0.5f), ImVec2(x + half, y - half * 0.5f), ImVec2(x, y + half * 0.7f), Theme::palette.accent);
	}
	Line(frame.draw, control.text, ImVec2(from.x + margin, from.y), ImVec2(to.x - margin - arrow, to.y), Align::Centre, Size::kText * frame.scale,
		Size::kSmallestText * frame.scale, control.isEnabled ? Theme::palette.strong : Theme::palette.quiet);
}

void Dialogs::Panel::DrawIcon(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	const float width = to.x - from.x, height = to.y - from.y;
	const bool isFrame = control.icon == kFrameIcon;
	const bool isLarge = std::min(control.area.Width(), control.area.Height()) > Size::kLargestRow;   // the small ones are beside a title
	// Above the icon of a button as high as those of the advisors is a face, which the game paints.
	const float top = height > width * 1.5f ? from.y + width : from.y;
	if (isLarge && !isFrame) frame.draw->AddRectFilled(ImVec2(from.x, top), to, control.isOn ? Theme::palette.open : Theme::palette.card);
	if (isLarge || isFrame) frame.draw->AddRect(from, to, Theme::palette.edge);
	if (isFrame) return;
	const float size = std::min({ width, to.y - top, Size::kLargestIcon * frame.scale }) * (isLarge ? 0.8f : 1.0f);
	frame.icons.Draw(frame.draw, control.icon, ImVec2((from.x + to.x) * 0.5f, (top + to.y) * 0.5f), size, control.isEnabled ? 1.0f : 0.4f);
}

void Dialogs::Panel::DrawCheck(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	const float scale = frame.scale;
	const float box = std::min(14.0f * scale, to.y - from.y);
	const ImVec2 corner(from.x + scale, (from.y + to.y - box) * 0.5f), end(corner.x + box, corner.y + box);
	const bool isOwn = frame.dialog.look.hasOwnBackground;
	const ImU32 colour = isOwn ? ColourOf(control, frame.dialog.look) : control.isEnabled ? Theme::palette.text : Theme::palette.quiet;
	if (control.isEnabled && Theme::HotArea(frame.draw, "check", from, to)) Act(frame.action, control, Action::Kind::Click);
	if (control.isEnabled) Hint(control.hint, scale);
	if (control.isOn) frame.draw->AddRectFilled(ImVec2(corner.x + 3.0f * scale, corner.y + 3.0f * scale), ImVec2(end.x - 3.0f * scale, end.y - 3.0f * scale),
		isOwn || !control.isEnabled ? colour : Theme::palette.accent);
	frame.draw->AddRect(corner, end, colour);
	Line(frame.draw, control.text, ImVec2(end.x + 6.0f * scale, from.y), to, Align::Left, Size::kText * scale, Size::kSmallestText * scale, isOwn ? colour : ColourOf(control, frame.dialog.look));
}

void Dialogs::Panel::DrawSlider(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	const int32_t range = control.highest - control.lowest;
	if (range <= 0) return;
	ImGui::SetCursorScreenPos(from);
	ImGui::InvisibleButton("slider", ImVec2(to.x - from.x, to.y - from.y));
	float part = static_cast<float>(control.value - control.lowest) / static_cast<float>(range);
	if (control.isEnabled && ImGui::IsItemActive())
	{
		part = std::clamp((ImGui::GetIO().MousePos.x - from.x) / (to.x - from.x), 0.0f, 1.0f);
		const int32_t value = control.lowest + static_cast<int32_t>(std::lround(part * static_cast<float>(range)));
		if (value != control.value) Act(frame.action, control, Action::Kind::Slide, value);
	}
	if (control.isEnabled && ImGui::IsItemDeactivated()) Act(frame.action, control, Action::Kind::Release);
	const float middle = (from.y + to.y) * 0.5f, half = 2.5f * frame.scale;
	DrawGround(frame.draw, frame.dialog.look, ImVec2(from.x - 2.0f * half, middle - 9.0f * frame.scale), ImVec2(to.x + 2.0f * half, middle + 9.0f * frame.scale));
	const float knob = from.x + (to.x - from.x) * std::clamp(part, 0.0f, 1.0f);
	frame.draw->AddRectFilled(ImVec2(from.x, middle - half), ImVec2(to.x, middle + half), Theme::palette.line);
	frame.draw->AddRectFilled(ImVec2(from.x, middle - half), ImVec2(knob, middle + half), Theme::palette.accent);
	const bool isLit = ImGui::IsItemHovered() || ImGui::IsItemActive();
	frame.draw->AddRectFilled(ImVec2(knob - half, middle - 7.0f * frame.scale), ImVec2(knob + half, middle + 7.0f * frame.scale), isLit ? Theme::palette.strong : Theme::palette.text);
}

void Dialogs::Panel::DrawPicture(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	const Picture picture = frame.pictureOf(control.id);
	if (!picture.texture) return;
	frame.draw->PushClipRect(from, to, true);
	if (control.isFrame) DrawFrame(frame.draw, picture, from, to, frame.scale);
	else frame.draw->AddImage(picture.texture, from, EndOf(picture, from, frame.scale));
	frame.draw->PopClipRect();
}

void Dialogs::Panel::DrawCanvas(Frame& frame, const Control& control, ImVec2 from, ImVec2 to)
{
	DrawPicture(frame, control, from, to);
	if (!control.takesMouse || !control.isEnabled) return;
	ImGui::SetCursorScreenPos(from);
	ImGui::SetNextItemAllowOverlap();   // a control of the original can be inside another one
	ImGui::InvisibleButton("canvas", ImVec2(to.x - from.x, to.y - from.y));
	const ImVec2 mouse = ImGui::GetIO().MousePos;
	const float wheel = ImGui::IsItemHovered() ? ImGui::GetIO().MouseWheel : 0.0f;
	if (ImGui::IsItemActivated()) Act(frame.action, control, Action::Kind::Press);
	else if (ImGui::IsItemDeactivated()) Act(frame.action, control, Action::Kind::Drop);
	else if (ImGui::IsItemActive() && (mouse.x != mouse_.x || mouse.y != mouse_.y)) Act(frame.action, control, Action::Kind::Drag);
	else if (wheel != 0.0f) Act(frame.action, control, Action::Kind::Wheel, static_cast<int32_t>(std::lround(wheel * 120.0f)));
	else return;
	mouse_ = mouse;
	frame.action.x = static_cast<int32_t>(std::floor((mouse.x - from.x) / frame.scale)) + control.shiftX;
	frame.action.y = static_cast<int32_t>(std::floor((mouse.y - from.y) / frame.scale)) + control.shiftY;
}
