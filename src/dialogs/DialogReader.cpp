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
//  * A button: no image unless it gets one (+0x158, SetStyle 0x009B11D7); alignment 0 centre, 1 left, 2 right (0x009B0B87);
//    colour 0 of its caption is the normal one (0x0095E7B9). Without an image it is a filled box, and without the fill flag
//    (0x10) only its caption is painted (0x009B067B).
//  * GetPrivateBuffer (0x009D419D), GetBuffer of a button (0x009B10BF) and EnumChildren: without a new reference.
//  * A control without a private buffer is painted into the one around it (0x0099C6F8).
//  * The picture of a window (cGZWinGen) is drawn in one of three ways (0x0099969D): 0 side by side, 1 once, 2 in three by three
//    parts of which only the corners keep their size (0x008D8800). Without a picture it is filled with a colour. With the
//    flag 0x2000 it has neither (0x00999666, 0x0099977D), and with 0x8000 nothing is painted (0x009995F0). So WinGenFlag_Fill and WinGenFlag_Paint
//    of gzcom-dll mean the opposite of their names: "fill=no" in a UI script sets the first.
//  * The heads of the advisors are models in three dimensions. Their window procedure (0x00420870, 0x004209D0) draws them on the
//    screen in the area of the control, after the other windows: the game sets the flag 0x8000000 for that (0x0041DE20). There
//    is no image of them, so the window of MOSAIC leaves their places open and is exactly over the original.
//  * Lists, drop-down lists, pages of text (cGZWinHTML) and everything else without a model here are shown as the game
//    paints them. A mouse message has the place in the control, a wheel message also the turn in its last word.
// Confidence: probable. Not yet tested in game.

#include "dialogs/DialogReader.h"
#include "core/BufferPixels.h"
#include "core/Log.h"
#include "dialogs/PictureControl.h"
#include "catalogue/CatalogueModel.h"

#include "cIGZBuffer.h"
#include "cIGZString.h"
#include "cIGZWin.h"
#include "cIGZWinBtn.h"
#include "cIGZWinCombo.h"
#include "cIGZWinGen.h"
#include "cIGZWinMgr.h"
#include "cIGZWinSlider.h"
#include "cIGZWinText.h"
#include "cIGZWinTextEdit.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "cRZRect.h"

#include <Windows.h>
#include <algorithm>
#include <list>
#include <set>

namespace
{
	using namespace Dialogs;
	using Message = cIGZWin::tWinProcMessageTypes;

	constexpr uint32_t kFlatRect = 0xC2AFA76F;   // the interface of GZWinFlatRect, in the table at 0x00B16FB0
	constexpr uint32_t kSliderReleased = 0x887113A4;
	constexpr long kWrappedText = 2;
	constexpr int32_t kNormalColour = 0;   // of the caption of a button
	constexpr uint32_t kTiledWay = 0, kFrameWay = 2;   // of a picture of a window
	constexpr uint32_t kEstablishCity = 0x6A414973;   // UI script 0x2A41436B
	constexpr int32_t kTitleBottom = 34;
	constexpr uint32_t kNewsStrip = 0xCA2AEDC0;       // MOSAIC puts it beside its bars
	constexpr float kLoose = 1.25f;
	constexpr int kMostLevels = 3;       // a dialog is a child of the main window, of the one of the city or of the view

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

	// From front to back. A dialog can wait for another one, and a drop-down list is a dialog of its own (0x009CF3C8).
	void FindDialogs(cIGZWin& parent, int levels, std::vector<cRZAutoRefCount<cIGZWin>>& dialogs)
	{
		const auto children = ChildrenOf(parent);
		for (const auto& child : children)
			if (child->GetFlag(cIGZWin::WinFlag_Modal) && child->IsVisible()) dialogs.push_back(child);
		if (levels <= 1) return;
		for (const auto& child : children)
			if (child->IsVisible() && !child->GetFlag(cIGZWin::WinFlag_Modal)) FindDialogs(*child, levels - 1, dialogs);
	}

	// Also the window itself: a drop-down list has no other control.
	cRZAutoRefCount<cIGZWin> FindControl(cIGZWin& window, uint64_t id)
	{
		if (IdOf(window) == id) return { &window, cRZAutoRefCount<cIGZWin>::kAddRef };
		for (const auto& child : ChildrenOf(window))
		{
			if (IdOf(*child) == id) return child;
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

	// False for a field with more text than fits: the game draws it, with its scroll bar.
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

	void ReadButton(cIGZWin& window, cIGZWinBtn& button, Control& control)
	{
		control.kind = button.GetStyle() == cIGZWinBtn::Style::RadioCheck ? Kind::Check : Kind::Button;
		if (button.GetBtnFlag(cIGZWinBtn::BtnFlagShowCaption)) control.text = TextOf(window.GetCaption());
		if (IsBlank(control.text)) control.text.clear();
		if (button.GetBtnFlag(cIGZWinBtn::BtnFlagTips))
		{
			cRZBaseString tip;
			button.GetTipText(tip);
			control.hint = HintOf(TextOf(&tip));
		}
		control.isOn = button.IsOn();
		button.GetFontColor(kNormalColour, control.colour);
		cIGZBuffer* image = nullptr;
		const cIGZWinBtn::Style style = button.GetStyle();
		control.isLabel = (style == cIGZWinBtn::Style::Standard || style == cIGZWinBtn::Style::Label) && !control.text.empty() && !button.GetBtnFlag(cIGZWinBtn::BtnFlagFill) &&
			!(button.GetBuffer(image) && image);
		if (!control.isLabel)
		{
			if (control.text.empty())
			{
				cIGZWin* const around = window.GetParentWin();
				control.icon = IconOf(window.GetID(), around ? around->GetID() : 0);
			}
			return;
		}
		cIGZWinBtn::CaptionStyle alignment = cIGZWinBtn::CaptionStyle::AlignCenter;
		button.GetCaptionStyle(alignment);
		control.align = alignment == cIGZWinBtn::CaptionStyle::AlignLeft ? Align::Left : alignment == cIGZWinBtn::CaptionStyle::AlignRight ? Align::Right : Align::Centre;
		control.isWrapped = button.GetBtnFlag(cIGZWinBtn::BtnFlagWrapCaption);
		control.isInMiddle = true;
	}

	// The caption of any control in the window, also of one that is not visible, can say how MOSAIC shows it.
	std::optional<Look> FindLook(cIGZWin& window)
	{
		for (const auto& child : ChildrenOf(window))
		{
			if (auto look = ParseLook(TextOf(child->GetCaption()))) return look;
			if (auto inside = FindLook(*child)) return inside;
		}
		return {};
	}

	// True when it paints its ground: its picture, or else a colour.
	bool IsFilled(cIGZWin& window)
	{
		const auto frame = As<cIGZWinGen>(window, GZIID_cIGZWinGen);
		return frame && !frame->GetWinGenFlag(cIGZWinGen::WinGenFlag_Fill) && !frame->GetWinGenFlag(cIGZWinGen::WinGenFlag_Paint);
	}

	// The picture of a window, which its controls are in front of. Null when it has none or does not show it.
	cIGZBuffer* FrameOf(cIGZWin& window, uint32_t& way)
	{
		if (!IsFilled(window)) return nullptr;
		cIGZBuffer* picture = nullptr;
		const auto frame = As<cIGZWinGen>(window, GZIID_cIGZWinGen);
		// Only the one with two arguments (0x0099911A): the other (0x00999131) crashes when there is no picture.
		return frame && frame->GetBackgroundBitmap(way, &picture) ? picture : nullptr;
	}

	void ReadFill(cIGZWin& window, Control& control)
	{
		uint8_t red = 0, green = 0, blue = 0;
		window.GetFillColor(red, green, blue);
		control.kind = Kind::Fill;
		control.colour = static_cast<uint32_t>(red) << 16 | static_cast<uint32_t>(green) << 8 | blue;
	}

	void AddFrame(cIGZWin& window, const Area& area, std::vector<Control>& controls)
	{
		uint32_t way = 0;
		Control frame;
		if (FrameOf(window, way)) frame.kind = Kind::Picture;
		else if (IsFilled(window)) ReadFill(window, frame);
		else return;
		frame.id = IdOf(window);
		frame.area = area;
		frame.isBackground = true;
		frame.isFrame = way == kFrameWay;
		frame.isTiled = way == kTiledWay;
		controls.push_back(frame);
	}

	// A picture behind the others or a rectangle, which only a window with a background of its own shows. False for the rest.
	bool ReadBackground(cIGZWin& source, Control& control)
	{
		if (control.kind == Kind::Picture) return control.isBackground = true;
		if (!As<cIGZUnknown>(source, kFlatRect)) return false;
		ReadFill(source, control);
		return true;
	}

	// What MOSAIC draws itself. Empty: the game draws this one. `isShown` is false for what only is a background.
	std::optional<Control> ReadKnown(cIGZWin& source, const Area& area, const Area& dialog, bool& isShown)
	{
		Control control;
		control.area = area;
		if (const auto text = As<cIGZWinText>(source, GZIID_cIGZWinText)) ReadText(source, *text, control);
		else if (const auto edit = As<cIGZWinTextEdit>(source, GZIID_cIGZWinTextEdit)) { if (!ReadEdit(*edit, control)) return {}; }
		else if (const auto button = As<cIGZWinBtn>(source, GZIID_cIGZWinBtn)) ReadButton(source, *button, control);
		else if (const auto combo = As<cIGZWinCombo>(source, GZIID_cIGZWinCombo))
		{
			if (combo->GetEditable()) return {};
			int32_t chosen = 0;
			cRZBaseString choice;
			control.kind = Kind::Button;
			control.isDropDown = true;
			if (combo->GetSelection(chosen, choice)) control.text = TextOf(&choice);
		}
		else if (const auto slider = As<cIGZWinSlider>(source, GZIID_cIGZWinSlider))
		{
			if (area.Height() > area.Width()) return {};
			control.kind = Kind::Slider;
			control.value = slider->GetValue();
			control.lowest = slider->GetMinimumValue();
			control.highest = slider->GetMaximumValue();
		}
		else if (const auto frame = As<cIGZWinGen>(source, GZIID_cIGZWinGen))
		{
			if (frame->GetCLSID() != GZCLSID_cGZWinGen) return {};   // it draws something of its own
			if (HasVisibleChildren(source)) { isShown = false; return control; }
			// The game paints into some of them, for example the faces of the advisors.
			control.kind = Kind::Canvas;
			control.takesMouse = false;
			control.isOnlyIfPainted = true;
			control.isLive = source.GetFlag(cIGZWin::WinFlag_DelayedPlot);
		}
		else if (As<cIGZUnknown>(source, kFlatRect)) isShown = false;
		else if (As<cIGZWinBMP>(source, GZIID_cIGZWinBMP))
		{
			control.kind = Kind::Picture;
			// With something in it, it is the panel behind that. Its own pixels have the texts of the original too.
			isShown = !HasVisibleChildren(source) && !IsBackground(area, { 0, 0, dialog.Width(), dialog.Height() });
		}
		else return {};
		return control;
	}

	// Adds the controls of `window` from back to front. `frame`: what can be seen of it on the screen. The parts of a canvas
	// are canvases too: the game has drawn them in its style.
	void ReadControls(cIGZWin& window, const Area& dialog, const Area& frame, bool isInCanvas, bool hasOwnBackground, std::vector<Control>& controls)
	{
		const auto children = ChildrenOf(window);
		for (auto child = children.rbegin(); child != children.rend(); ++child)
		{
			cIGZWin& source = **child;
			if (!source.IsVisible()) continue;
			const Area whole = AreaOf(source), seen = Common(whole, frame);
			if (seen.Width() <= 0 || seen.Height() <= 0) continue;
			bool isShown = true;
			std::optional<Control> control;
			if (!isInCanvas) control = ReadKnown(source, Inside(whole, dialog), dialog, isShown);
			const bool isCanvas = !control;
			if (isCanvas)
			{
				control.emplace();
				control->kind = Kind::Canvas;
				control->takesMouse = !source.GetFlag(cIGZWin::WinFlag_IgnoreMouse) && !source.GetFlag(cIGZWin::WinFlag_MouseTrans);
			}
			if (control->kind == Kind::Canvas)
			{
				control->area = Inside(seen, dialog);
				control->shiftX = seen.left - whole.left;
				control->shiftY = seen.top - whole.top;
			}
			control->id = IdOf(source);
			control->isEnabled = source.IsEnabled();
			if (control->kind != Kind::Canvas)
			{
				control->takesMouse = !source.GetFlag(cIGZWin::WinFlag_IgnoreMouse);
				DisableWithoutMouse(*control);
			}
			if (!isShown && hasOwnBackground)
			{
				isShown = ReadBackground(source, *control);
				if (!isShown) AddFrame(source, Inside(whole, dialog), controls);
			}
			const bool isWhole = control->isDropDown;   // its field and its arrow are in it
			if (isShown) controls.push_back(std::move(*control));
			if (!isWhole) ReadControls(source, dialog, seen, isCanvas, hasOwnBackground, controls);
		}
	}

	Area Union(const Area& a, const Area& b)
	{
		if (a.Width() <= 0) return b;
		return { std::min(a.left, b.left), std::min(a.top, b.top), std::max(a.right, b.right), std::max(a.bottom, b.bottom) };
	}

	// What was seen of a picture. It is kept, so that no other one gets its address.
	struct SeenPicture
	{
		cRZAutoRefCount<cIGZBuffer> image;
		PixelArea part;
		std::optional<PixelArea> seen;
		uint64_t readAt;
	};
	constexpr uint64_t kKeepMilliseconds = 1000;   // the game could paint into one

	// Never destroyed: when the DLL goes, the game has no images any more.
	// A list: a vector would move the others when one goes, and the reference of gzcom-dll does not let go of what it had then.
	std::list<SeenPicture>& SeenPictures()
	{
		static std::list<SeenPicture>& pictures = *new std::list<SeenPicture>();
		return pictures;
	}

	// As SeenOf, which looks at every pixel of a picture that is transparent for the most part.
	std::optional<PixelArea> KeptSeenOf(cIGZBuffer& image, const PixelArea& part)
	{
		const uint64_t now = GetTickCount64();
		std::list<SeenPicture>& pictures = SeenPictures();
		std::erase_if(pictures, [&](const SeenPicture& picture) { return now - picture.readAt >= kKeepMilliseconds; });
		for (const SeenPicture& picture : pictures)
			if (static_cast<cIGZBuffer*>(picture.image) == &image && picture.part == part) return picture.seen;
		const auto seen = SeenOf(image, part);
		if (seen == part) return seen;   // found at once, or the picture could not be read this time
		pictures.push_back({ cRZAutoRefCount<cIGZBuffer>(&image, cRZAutoRefCount<cIGZBuffer>::kAddRef), part, seen, now });
		return seen;
	}

	// What can be seen of a picture with these corners in its window. Some are transparent for the most part.
	Area SeenAt(cIGZBuffer& image, const Area& part, int32_t left, int32_t top)
	{
		const auto seen = KeptSeenOf(image, { part.left, part.top, part.right, part.bottom });
		if (!seen) return {};
		return { left + seen->left - part.left, top + seen->top - part.top, left + seen->right - part.left, top + seen->bottom - part.top };
	}

	// The image of a picture itself, without what the game has painted over it, and the part that it shows.
	cRZAutoRefCount<cIGZBuffer> OwnImageOf(cIGZWinBMP& picture, const Area& size, Area& part)
	{
		cRZAutoRefCount<cIGZBuffer> image;
		if (!picture.GetImageAs(GZIID_cIGZBuffer, image.AsPPVoid())) return {};
		cRZRect area{};
		picture.GetImageArea(area);
		part = { area.nX, area.nY, std::min(area.nWidth, area.nX + size.Width()), std::min(area.nHeight, area.nY + size.Height()) };
		if (part.Width() <= 0 || part.Height() <= 0) part = { 0, 0, std::min(image->Width(), size.Width()), std::min(image->Height(), size.Height()) };
		return image;
	}

	// The part of a window that a picture covers. Most windows beside the city are invisible groups (class 0x89E1567C) that are
	// larger than what is seen of them. They say that they are ordinary frames, so only their pictures count.
	Area BackgroundOf(cIGZWin& window)
	{
		const Area screen = AreaOf(window), whole{ 0, 0, screen.Width(), screen.Height() };
		uint32_t way = 0;
		Area background;
		if (cIGZBuffer* const frame = FrameOf(window, way))
		{
			background = SeenAt(*frame, { 0, 0, frame->Width(), frame->Height() }, 0, 0);
			const bool isRepeated = way == kFrameWay || way == kTiledWay;
			if (background.Width() > 0) background = isRepeated ? whole : Common(background, whole);
		}
		else if (IsFilled(window)) return whole;
		for (const auto& child : ChildrenOf(window))
		{
			if (!child->IsVisible()) continue;
			Area part = Inside(AreaOf(*child), screen);
			if (As<cIGZWinGen>(*child, GZIID_cIGZWinGen))
			{
				const Area inner = BackgroundOf(*child);   // of a group in the group
				part = { part.left + inner.left, part.top + inner.top, part.left + inner.right, part.top + inner.bottom };
			}
			else if (const auto picture = As<cIGZWinBMP>(*child, GZIID_cIGZWinBMP))
			{
				Area shown;
				if (const auto image = OwnImageOf(*picture, part, shown)) part = SeenAt(*image, shown, part.left, part.top);
			}
			else continue;
			const Area seen = Common(part, whole);
			if (seen.Width() > 0 && seen.Height() > 0) background = Union(background, seen);
		}
		return background;
	}

	// False for a group that only holds other windows.
	bool HasControls(cIGZWin& window)
	{
		const Area whole = AreaOf(window);
		const auto children = ChildrenOf(window);
		return std::any_of(children.begin(), children.end(), [&](const auto& child) {
			if (!child->IsVisible()) return false;
			const Area seen = Common(AreaOf(*child), whole);
			if (seen.Width() <= 0 || seen.Height() <= 0) return false;
			return !As<cIGZWinGen>(*child, GZIID_cIGZWinGen) || !HasVisibleChildren(*child); });
	}

	// Parts of one window of the original, such as the map, the legend and the buttons of the data views. Each would grow around
	// its own middle and cover the others.
	bool HasPartsThatMeet(cIGZWin& group)
	{
		const Area whole = AreaOf(group);
		std::vector<Area> parts;
		for (const auto& child : ChildrenOf(group))
		{
			if (!child->IsVisible()) continue;
			const Area part = Common(AreaOf(*child), whole);
			if (part.Width() <= 0 || part.Height() <= 0) continue;
			if (std::any_of(parts.begin(), parts.end(), [&](const Area& other) { const Area common = Common(part, other); return common.Width() >= 0 && common.Height() >= 0; })) return true;
			parts.push_back(part);
		}
		return false;
	}

	bool IsWholeScreen(const Area& area, const Area& screen) { return int64_t(area.Width()) * area.Height() * 10 > int64_t(screen.Width()) * screen.Height() * 8; }

	void FindWindows(cIGZWin& parent, const Area& screen, std::vector<cRZAutoRefCount<cIGZWin>>& windows)
	{
		const auto children = ChildrenOf(parent);
		for (auto child = children.rbegin(); child != children.rend(); ++child)
		{
			cIGZWin& window = **child;
			if (!window.IsVisible() || window.GetFlag(cIGZWin::WinFlag_Modal)) continue;
			const Area area = Common(AreaOf(window), screen);
			if (area.Width() <= 0 || area.Height() <= 0) continue;
			if (!IsWholeScreen(area, screen) && (HasControls(window) || HasPartsThatMeet(window))) windows.push_back(*child);
			else FindWindows(window, screen, windows);
		}
	}

	void SendMouse(cIGZWinMgr& manager, cIGZWin& window, uint32_t message, const Action& action, uint32_t rest)
	{
		manager.PostMessageToTarget(&window, message, static_cast<uint32_t>(action.x), static_cast<uint32_t>(action.y), rest);
	}

	void Click(cIGZWinMgr& manager, cIGZWin& window)
	{
		const bool isCombo = static_cast<bool>(As<cIGZWinCombo>(window, GZIID_cIGZWinCombo));
		const int32_t arrow = window.GetW() - window.GetH() / 2;
		const uint32_t x = static_cast<uint32_t>(isCombo ? arrow : window.GetW() / 2), y = static_cast<uint32_t>(window.GetH() / 2);
		manager.PostMessageToTarget(&window, Message::MouseDownL, x, y, 0);
		manager.PostMessageToTarget(&window, Message::MouseUpL, x, y, 0);
	}
}

std::vector<cRZAutoRefCount<cIGZWin>> Dialogs::OpenDialogs(cIGZWinMgr& manager)
{
	std::vector<cRZAutoRefCount<cIGZWin>> dialogs;
	cIGZWin* const main = manager.IsModal() ? manager.GetMainWindow() : nullptr;
	if (main) FindDialogs(*main, kMostLevels, dialogs);
	std::reverse(dialogs.begin(), dialogs.end());
	return dialogs;
}

void Dialogs::Corner(const cIGZWin& window, int32_t& left, int32_t& top)
{
	const Area area = AreaOf(window);
	left = area.left;
	top = area.top;
}

void Dialogs::ForgetPictures() { SeenPictures().clear(); }

Area Dialogs::SeenPart(cIGZWin& window)
{
	const Area whole = AreaOf(window), part = BackgroundOf(window);
	if (part.Width() <= 0 || part.Height() <= 0) return whole;
	return { whole.left + part.left, whole.top + part.top, whole.left + part.right, whole.top + part.bottom };
}

uint64_t Dialogs::IdOf(const cIGZWin& window) { return reinterpret_cast<uintptr_t>(&window); }

namespace
{
	bool CanShowBackground(cIGZWin& window, const Dialog& dialog)
	{
		return std::all_of(dialog.controls.begin(), dialog.controls.end(), [&](const Control& control) {
			if (!control.isBackground || control.kind != Kind::Picture) return true;
			Area part;
			return ImageOf(window, control, part) && part.Width() <= kLargestPicture && part.Height() <= kLargestPicture; });
	}

	// Once for each window: one without a ground that is still as large as before has something in it that should not count.
	void LogNotTrimmed(cIGZWin& window, const Dialog& dialog, const Area& background)
	{
		const Area whole = AreaOf(window);
		if (dialog.place.Width() < whole.Width() || dialog.place.Height() < whole.Height() || IsFilled(window)) return;
		static std::set<uint32_t> logged;
		if (!logged.insert(window.GetID()).second) return;
		const auto frame = As<cIGZWinGen>(window, GZIID_cIGZWinGen);
		Log::Write(Log::Level::Info, "Window 0x%08X stays %d x %d: class 0x%08X, pictures %d,%d,%d,%d.", window.GetID(), whole.Width(), whole.Height(),
			frame ? frame->GetCLSID() : 0u, background.left, background.top, background.right, background.bottom);
		for (const auto& child : ChildrenOf(window))
		{
			if (!child->IsVisible()) continue;
			const Area area = Inside(AreaOf(*child), whole);
			Log::Write(Log::Level::Info, "  0x%08X at %d,%d,%d,%d%s%s", child->GetID(), area.left, area.top, area.right, area.bottom,
				As<cIGZWinGen>(*child, GZIID_cIGZWinGen) ? ", frame" : "", As<cIGZWinBMP>(*child, GZIID_cIGZWinBMP) ? ", picture" : "");
		}
	}

	// Shows the window in the style of MOSAIC instead.
	void LoseBackground(Dialog& dialog, const char* reason, bool isCanvas)
	{
		dialog.look.hasOwnBackground = false;
		dialog.look.problem = reason;
		dialog.controls.resize(isCanvas ? 1 : 0);   // a canvas is the window itself
	}
}

std::optional<Dialog> Dialogs::Read(cIGZWin& window)
{
	Dialog dialog;
	dialog.id = IdOf(window);
	dialog.place = AreaOf(window);
	if (dialog.place.Width() <= 0 || dialog.place.Height() <= 0) return {};
	dialog.isMovable = window.GetID() != kNewsStrip;
	dialog.isModal = window.GetFlag(cIGZWin::WinFlag_Modal);
	if (const auto look = FindLook(window)) dialog.look = *look;
	if (dialog.look.isOriginal) return {};
	if (!As<cIGZWinGen>(window, GZIID_cIGZWinGen))
	{
		Control whole;
		whole.kind = Kind::Canvas;
		whole.id = dialog.id;
		whole.area = { 0, 0, dialog.place.Width(), dialog.place.Height() };
		dialog.controls.push_back(whole);
	}
	const bool isCanvas = !dialog.controls.empty();
	if (dialog.look.hasOwnBackground)
	{
		if (!isCanvas) AddFrame(window, { 0, 0, dialog.place.Width(), dialog.place.Height() }, dialog.controls);
		ReadControls(window, dialog.place, dialog.place, isCanvas, true, dialog.controls);
		// The colours of its texts only fit to the whole background.
		if (!HasGround(dialog)) LoseBackground(dialog, "background=own, but nothing behind the texts covers most of the window", isCanvas);
		else if (!CanShowBackground(window, dialog)) LoseBackground(dialog, "background=own, but a picture cannot be read or is larger than 1024 by 1024 pixels", isCanvas);
	}
	if (!dialog.look.hasOwnBackground) ReadControls(window, dialog.place, dialog.place, isCanvas, false, dialog.controls);
	// Something that the game paints only on the screen cannot be read: the original must be seen then.
	for (const Control& control : dialog.controls)
	{
		Area part;
		if (control.kind == Kind::Canvas && control.takesMouse && !ImageOf(window, control, part)) return {};
	}
	// The creator of the window has drawn its buttons for its background.
	if (dialog.look.hasOwnBackground) for (Control& control : dialog.controls) control.icon = {};
	// The windows of the options fill the whole screen, and only a group in them can be seen (UI scripts 0x0A7DF315 and 0x8A7E052F).
	// Those of SC4 Options API are made the same way.
	if (!dialog.isModal || (!isCanvas && !IsFilled(window)))
	{
		const Area background = BackgroundOf(window);
		Trim(dialog, background);
		LogNotTrimmed(window, dialog, background);
	}
	if (!dialog.look.hasOwnBackground && !isCanvas)
	{
		if (window.GetID() == kEstablishCity) Loosen(dialog, kTitleBottom, kLoose);
		AlignNames(dialog);
	}
	return dialog;
}

std::vector<cRZAutoRefCount<cIGZWin>> Dialogs::OpenWindows(cIGZWin& parent)
{
	std::vector<cRZAutoRefCount<cIGZWin>> windows;
	FindWindows(parent, AreaOf(parent), windows);
	return windows;
}

void Dialogs::MoveWithGroup(cIGZWin& window, const cIGZWin& parent, int32_t x, int32_t y)
{
	// Parts of one group that come together would become one window (HasPartsThatMeet), so all of them move.
	cIGZWin* moved = &window;
	if (!window.GetFlag(cIGZWin::WinFlag_Modal))
		for (cIGZWin* around = window.GetParentWin(); around && around != &parent && !IsWholeScreen(AreaOf(*around), AreaOf(parent)); around = around->GetParentWin()) moved = around;
	moved->GZWinOffset(x, y);
}

void Dialogs::Do(cIGZWinMgr& manager, cIGZWin& window, const Action& action)
{
	const auto control = FindControl(window, action.control);
	if (!control || !control->IsVisible() || !control->IsEnabled()) return;
	// The messages would get through to a button that the mouse does not reach.
	if (action.kind != Action::Kind::Release && control->GetFlag(cIGZWin::WinFlag_IgnoreMouse)) return;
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
	case Action::Kind::Press:
		if (control->GetFlag(cIGZWin::WinFlag_AcceptFocus)) manager.GZSetFocus(control);   // the keys go to a field then
		// The texts look for the link when the mouse moves (0x008FAB8B).
		SendMouse(manager, *control, Message::MouseMove, action, 0);
		SendMouse(manager, *control, Message::MouseDownL, action, 0);
		break;
	case Action::Kind::Drag:
		SendMouse(manager, *control, Message::MouseMove, action, 0);
		break;
	case Action::Kind::Drop:
		SendMouse(manager, *control, Message::MouseUpL, action, 0);
		break;
	case Action::Kind::Wheel:
		SendMouse(manager, *control, Message::MouseWheel, action, static_cast<uint16_t>(action.value));   // 0x0099CE5A
		break;
	case Action::Kind::Move:   // MoveWithGroup
	case Action::Kind::None:
		break;
	}
}

cRZAutoRefCount<cIGZBuffer> Dialogs::ImageOf(cIGZWin& window, const Control& control, Area& part)
{
	using Image = cRZAutoRefCount<cIGZBuffer>;
	const auto source = FindControl(window, control.id);
	if (!source) return {};
	if (control.kind == Kind::Canvas)
	{
		// Its own pixels, or its part of the nearest window around it that has some.
		for (cIGZWin* painted = source; painted; painted = painted->GetParentWin())
		{
			cIGZBuffer* const pixels = reinterpret_cast<cIGZBuffer*>(painted->GetPrivateBuffer());
			if (!pixels)
			{
				if (painted == &window) break;
				continue;
			}
			const Area whole = AreaOf(*painted), own = AreaOf(*source);
			const int32_t left = own.left - whole.left + control.shiftX, top = own.top - whole.top + control.shiftY;
			part = { left, top, std::min(pixels->Width(), left + control.area.Width()), std::min(pixels->Height(), top + control.area.Height()) };
			return Image(pixels, Image::kAddRef);
		}
		return {};
	}
	cRZRect area{};
	if (const auto picture = As<cIGZWinBMP>(*source, GZIID_cIGZWinBMP))
	{
		// What the game has painted, such as the stars of a query window (0x004C5040), or else the image itself.
		// Of a background it has the texts in front of it too.
		cIGZBuffer* const painted = control.isBackground ? nullptr : reinterpret_cast<cIGZBuffer*>(source->GetPrivateBuffer());
		if (painted)
		{
			part = { 0, 0, std::min(painted->Width(), control.area.Width()), std::min(painted->Height(), control.area.Height()) };
			return Image(painted, Image::kAddRef);
		}
		return OwnImageOf(*picture, control.area, part);
	}
	if (control.isBackground)
	{
		uint32_t way = 0;
		cIGZBuffer* const frame = FrameOf(*source, way);
		if (!frame) return {};
		part = { 0, 0, frame->Width(), frame->Height() };
		if (!control.isFrame && !control.isTiled) part = Common(part, { 0, 0, control.area.Width(), control.area.Height() });
		return Image(frame, Image::kAddRef);
	}
	const auto button = As<cIGZWinBtn>(*source, GZIID_cIGZWinBtn);
	cIGZBuffer* image = nullptr;
	if (!button || !button->GetBuffer(image) || !image || !button->GetImageArea(area)) return {};
	// The area is the first of the frames: disabled, normal, pressed, highlighted (0x009B1207).
	// The lamps of the driving windows let the mouse through, but are not disabled.
	const int32_t frame = !source->IsEnabled() ? 0 : control.isOn ? 2 : 1;
	const int32_t width = area.nWidth - area.nX;
	part = { area.nX + width * frame, area.nY, area.nX + width * (frame + 1), area.nHeight };
	return Image(image, Image::kAddRef);
}
