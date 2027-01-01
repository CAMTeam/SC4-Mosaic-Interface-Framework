// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * Window manager, vtable 0x00AE46E8. DoModalWin (0x009DBDA3) adds the dialog to the main window, pulls it to the front and sets
//    the flag 0x1000 on it until it closes. The query windows use it (0x004D3C30).
//  * Children of a window are in a list from front to back (0x0099DF28); EnumChildren (0x0099D708) goes the same way.
//  * A click is sent as the two mouse messages of a real one. The manager keeps posted messages and gives them to the window
//    only while it exists (0x009DC2D1). So a dialog that the click opens does not run inside a function of MOSAIC. The
//    button needs both: the first takes the mouse, the second acts when it is inside (0x009B176C, 0x009B187C).
//  * A slider tells its dialog about a change in SetValue (0x009C3153) and, when the mouse lets go, with 0x887113A4
//    (0x009C2EC9).
//  * Alignment of a text: 0 to 8, three for left, centre and right each (0x009C1E82 and the script names at 0x0095C5D0).
//  * GetPrivateBuffer (0x009D419D), GetBuffer of a button (0x009B10BF) and EnumChildren: without a new reference.
//  * A control without a private buffer is painted into the one around it (0x0099C6F8).
// Confidence: probable. Not yet tested in game.

#include "dialogs/DialogReader.h"
#include "dialogs/PictureControl.h"
#include "catalogue/CatalogueModel.h"

#include "cIGZBuffer.h"
#include "cIGZString.h"
#include "cIGZWin.h"
#include "cIGZWinBtn.h"
#include "cIGZWinGen.h"
#include "cIGZWinMgr.h"
#include "cIGZWinSlider.h"
#include "cIGZWinText.h"
#include "cIGZWinTextEdit.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "cRZRect.h"

#include <algorithm>

namespace
{
	using namespace Dialogs;
	using Message = cIGZWin::tWinProcMessageTypes;

	constexpr uint32_t kFlatRect = 0xC2AFA76F;   // the interface of GZWinFlatRect, in the table at 0x00B16FB0
	constexpr uint32_t kSliderReleased = 0x887113A4;
	constexpr long kWrappedText = 2;
	constexpr int kMostLevels = 3;       // a dialog is a child of the main window, of the one of the city or of the view

	uint64_t IdOf(const cIGZWin* window) { return reinterpret_cast<uintptr_t>(window); }

	std::string TextOf(const cIGZString* text) { return text ? Catalogue::ToUtf8({ text->ToChar(), text->Strlen() }) : std::string(); }

	// From front to back. Counted references, because a list of the game can change.
	std::vector<cRZAutoRefCount<cIGZWin>> ChildrenOf(cIGZWin& window)
	{
		std::vector<cRZAutoRefCount<cIGZWin>> children;
		window.EnumChildren(GZIID_cIGZWin, [](cIGZWin*, uint32_t, void* child, void* context) {
			static_cast<std::vector<cRZAutoRefCount<cIGZWin>>*>(context)->emplace_back(static_cast<cIGZWin*>(child),
				cRZAutoRefCount<cIGZWin>::kAddRef);   // the game gives none of its own here (0x0099D751)
			return true; }, &children);
		return children;
	}

	cRZAutoRefCount<cIGZWin> FindDialog(cIGZWin& parent, int levels)
	{
		const auto children = ChildrenOf(parent);
		for (const auto& child : children)
			if (child->GetFlag(cIGZWin::WinFlag_Modal) && child->IsVisible()) return child;
		if (levels > 1)
			for (const auto& child : children)
				if (child->IsVisible()) if (auto dialog = FindDialog(*child, levels - 1)) return dialog;
		return {};
	}

	cRZAutoRefCount<cIGZWin> OpenDialog(cIGZWinMgr& manager)
	{
		cIGZWin* const main = manager.IsModal() ? manager.GetMainWindow() : nullptr;
		return main ? FindDialog(*main, kMostLevels) : cRZAutoRefCount<cIGZWin>();
	}

	cRZAutoRefCount<cIGZWin> FindControl(cIGZWin& window, uint64_t id)
	{
		for (const auto& child : ChildrenOf(window))
		{
			if (IdOf(child) == id) return child;
			if (auto inside = FindControl(*child, id)) return inside;
		}
		return {};
	}

	// A rectangle of the game is its four sides, whatever the names of cRZRect say.
	Area AreaOf(const cIGZWin& window)
	{
		cRZRect rect{};
		window.GetAreaAbsolute(rect);
		return { rect.nX, rect.nY, rect.nWidth, rect.nHeight };
	}

	Area Inside(const Area& area, const Area& dialog)
	{
		return { area.left - dialog.left, area.top - dialog.top, area.right - dialog.left, area.bottom - dialog.top };
	}

	template<class Interface> cRZAutoRefCount<Interface> As(cIGZWin& window, uint32_t iid)
	{
		cRZAutoRefCount<Interface> result;
		if (!window.QueryInterface(iid, result.AsPPVoid())) return {};
		return result;
	}

	bool HasVisibleChildren(cIGZWin& window)
	{
		const auto children = ChildrenOf(window);
		return std::any_of(children.begin(), children.end(), [](const auto& child) { return child->IsVisible(); });
	}

	void ReadText(const cIGZWin& window, cIGZWinText& text, Control& control)
	{
		control.kind = Kind::Text;
		control.text = TextOf(window.GetCaption());
		uint32_t alignment = 0;
		if (text.GetAlignment(alignment))
		{
			control.align = alignment >= 6 ? Align::Right : alignment >= 3 ? Align::Centre : Align::Left;
			control.isInMiddle = alignment % 3 == 1;
		}
		text.GetTextColor(control.colour);
		control.isWrapped = text.GetWinTextFlag(kWrappedText);
	}

	// False for a field with more text than fits: it needs its scroll bar.
	bool ReadEdit(cIGZWinTextEdit& edit, Control& control)
	{
		const bool isSingle = edit.IsFlagSet(cIGZWinTextEdit::TextEditFlag_SingleLine);
		if (!isSingle && edit.IsFlagSet(cIGZWinTextEdit::TextEditFlag_Editable)) return false;
		if (edit.IsFlagSet(cIGZWinTextEdit::TextEditFlag_VScrollbar) || edit.IsFlagSet(cIGZWinTextEdit::TextEditFlag_PasswordMode)) return false;
		cRZBaseString text;
		edit.GetText(text);
		control.text = TextOf(&text);
		control.kind = edit.IsFlagSet(cIGZWinTextEdit::TextEditFlag_Editable) ? Kind::Edit : Kind::Text;
		control.isWrapped = !isSingle;
		control.longest = edit.GetMaximumTextToAllow();
		edit.GetFontColor(cIGZWinTextEdit::ColorIndex::ColorFontNormal, control.colour);
		return true;
	}

	void ReadButton(const cIGZWin& window, cIGZWinBtn& button, Control& control)
	{
		control.kind = button.GetStyle() == cIGZWinBtn::Style::RadioCheck ? Kind::Check : Kind::Button;
		if (button.GetBtnFlag(cIGZWinBtn::BtnFlagShowCaption)) control.text = TextOf(window.GetCaption());
		if (button.GetBtnFlag(cIGZWinBtn::BtnFlagTips))
		{
			cRZBaseString tip;
			button.GetTipText(tip);
			control.hint = HintOf(TextOf(&tip));
		}
		control.isOn = button.IsOn();
	}

	// Adds the controls of `window` from back to front. False when one of them cannot be drawn.
	bool ReadControls(cIGZWin& window, const Area& dialog, std::vector<Control>& controls)
	{
		const auto children = ChildrenOf(window);
		for (auto child = children.rbegin(); child != children.rend(); ++child)
		{
			cIGZWin& source = **child;
			if (!source.IsVisible()) continue;
			Control control;
			control.id = IdOf(&source);
			control.area = Inside(AreaOf(source), dialog);
			control.isEnabled = source.IsEnabled();
			bool isShown = true;
			if (const auto text = As<cIGZWinText>(source, GZIID_cIGZWinText)) ReadText(source, *text, control);
			else if (const auto edit = As<cIGZWinTextEdit>(source, GZIID_cIGZWinTextEdit)) { if (!ReadEdit(*edit, control)) return false; }
			else if (const auto button = As<cIGZWinBtn>(source, GZIID_cIGZWinBtn)) ReadButton(source, *button, control);
			else if (const auto slider = As<cIGZWinSlider>(source, GZIID_cIGZWinSlider))
			{
				control.kind = Kind::Slider;
				control.value = slider->GetValue();
				control.lowest = slider->GetMinimumValue();
				control.highest = slider->GetMaximumValue();
				if (control.area.Height() > control.area.Width()) return false;
			}
			else if (const auto frame = As<cIGZWinGen>(source, GZIID_cIGZWinGen))
			{
				if (frame->GetCLSID() != GZCLSID_cGZWinGen) return false;   // it draws something of its own
				isShown = false;
			}
			else if (As<cIGZUnknown>(source, kFlatRect)) isShown = false;
			else if (As<cIGZWinBMP>(source, GZIID_cIGZWinBMP))
			{
				control.kind = Kind::Picture;
				// With something in it, it is the panel behind that. Its own pixels have the texts of the original too.
				isShown = !HasVisibleChildren(source) && !IsBackground(control.area, { 0, 0, dialog.Width(), dialog.Height() });
			}
			else return false;
			if (isShown) controls.push_back(std::move(control));
			if (!ReadControls(source, dialog, controls)) return false;
		}
		return true;
	}

	void Click(cIGZWinMgr& manager, cIGZWin& window)
	{
		const uint32_t x = static_cast<uint32_t>(window.GetW() / 2), y = static_cast<uint32_t>(window.GetH() / 2);
		manager.PostMessageToTarget(&window, Message::MouseDownL, x, y, 0);
		manager.PostMessageToTarget(&window, Message::MouseUpL, x, y, 0);
	}
}

std::optional<Dialog> Dialogs::Read(cIGZWinMgr& manager)
{
	const auto window = OpenDialog(manager);
	if (!window) return {};
	Dialog dialog;
	dialog.id = IdOf(window);
	dialog.place = AreaOf(*window);
	if (dialog.place.Width() <= 0 || dialog.place.Height() <= 0 || !ReadControls(*window, dialog.place, dialog.controls)) return {};
	return dialog;
}

void Dialogs::Do(cIGZWinMgr& manager, const Action& action)
{
	const auto window = OpenDialog(manager);
	if (!window || IdOf(window) != action.dialog) return;
	const auto control = FindControl(*window, action.control);
	if (!control || !control->IsVisible() || !control->IsEnabled()) return;
	switch (action.kind)
	{
	case Action::Kind::Click:
		Click(manager, *control);
		break;
	case Action::Kind::Slide:
		if (const auto slider = As<cIGZWinSlider>(*control, GZIID_cIGZWinSlider)) slider->SetValue(action.value);
		break;
	case Action::Kind::Release:
		if (cIGZWin* const target = control->GetNotificationTarget())
			manager.PostMessageToTarget(target, Message::Command, kSliderReleased, control->GetID(), 0);
		break;
	case Action::Kind::Write:
		if (const auto edit = As<cIGZWinTextEdit>(*control, GZIID_cIGZWinTextEdit)) edit->SetText(cRZBaseString(action.text), true);
		break;
	case Action::Kind::None:
		break;
	}
}

cRZAutoRefCount<cIGZBuffer> Dialogs::ImageOf(cIGZWinMgr& manager, uint64_t dialog, const Control& control, Area& part)
{
	using Image = cRZAutoRefCount<cIGZBuffer>;
	const auto window = OpenDialog(manager);
	if (!window || IdOf(window) != dialog) return {};
	const auto source = FindControl(*window, control.id);
	if (!source) return {};
	cRZRect area{};
	if (const auto picture = As<cIGZWinBMP>(*source, GZIID_cIGZWinBMP))
	{
		// What the game has painted, such as the stars of a query window (0x004C5040), or else the image itself.
		if (cIGZBuffer* const painted = reinterpret_cast<cIGZBuffer*>(source->GetPrivateBuffer()))
		{
			part = { 0, 0, std::min(painted->Width(), control.area.Width()), std::min(painted->Height(), control.area.Height()) };
			return Image(painted, Image::kAddRef);
		}
		Image image;
		if (!picture->GetImageAs(GZIID_cIGZBuffer, image.AsPPVoid())) return {};
		picture->GetImageArea(area);
		part = { area.nX, area.nY, std::min(area.nWidth, area.nX + control.area.Width()), std::min(area.nHeight, area.nY + control.area.Height()) };
		if (part.Width() <= 0 || part.Height() <= 0) part = { 0, 0, std::min(image->Width(), control.area.Width()), std::min(image->Height(), control.area.Height()) };
		return image;
	}
	const auto button = As<cIGZWinBtn>(*source, GZIID_cIGZWinBtn);
	cIGZBuffer* image = nullptr;
	if (!button || !button->GetBuffer(image) || !image || !button->GetImageArea(area)) return {};
	// The area is the first of the frames: disabled, normal, pressed, highlighted (0x009B1207).
	const int32_t frame = !control.isEnabled ? 0 : control.isOn ? 2 : 1;
	const int32_t width = area.nWidth - area.nX;
	part = { area.nX + width * frame, area.nY, area.nX + width * (frame + 1), area.nHeight };
	return Image(image, Image::kAddRef);
}
