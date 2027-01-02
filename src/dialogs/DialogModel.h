// A dialog of the game, such as a query window, as MOSAIC draws it. No game and no ImGui here, so the tests can run it.
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Dialogs
{
	struct Area
	{
		int32_t left = 0, top = 0, right = 0, bottom = 0;
		int32_t Width() const { return right - left; }
		int32_t Height() const { return bottom - top; }
	};

	// Canvas: a control that the game draws itself, such as a list or a page of text. MOSAIC shows its pixels and passes the
	// mouse on.
	// Fill: an area in one colour or a line, only for windows with a background of their own.
	enum class Kind { Text, Edit, Button, Check, Slider, Picture, Canvas, Fill };
	enum class Align { Left, Centre, Right };

	struct Control
	{
		Kind kind = Kind::Text;
		uint64_t id = 0;            // of the control in the game, for as long as the dialog is open
		Area area;                  // in the dialog, in pixels of the original
		std::string text;
		std::string hint;
		Align align = Align::Left;
		uint32_t colour = 0;        // of the text in the original: 0xRRGGBB
		bool isWrapped = false;
		bool isInMiddle = false;    // a wrapped text: of the height
		uint32_t longest = 0;       // of a field: how many bytes it keeps, 0 without a limit
		bool isEnabled = true;
		bool isDropDown = false;    // a button that opens a list
		std::string_view icon;      // of MOSAIC, for a button that has one in place of its picture
		bool isLabel = false;       // a button that the original shows as a text only: plugins use them for texts with a tip
		bool isOn = false;          // a check box that is ticked, a button that is down
		int32_t value = 0, lowest = 0, highest = 0;   // of a slider
		// Of a canvas that reaches out of the window around it: where the visible part begins.
		int32_t shiftX = 0, shiftY = 0;
		bool takesMouse = true;     // false when the original lets the mouse through: then it cannot be used
		bool isOnlyIfPainted = false;   // a canvas that is empty until the game paints something into it
		bool isLive = false;        // a canvas that the game draws on the screen only: nothing may be over it
		bool isBackground = false;  // a picture behind the others, which never changes
		bool isTiled = false;       // a background that is repeated until its area is full
		bool isFrame = false;       // a background in three by three parts: only the corners keep their size
	};

	// What the creator of a window wants, from the caption of a hidden text in its UI script: "mosaic: header=2A6FB0".
	struct Look
	{
		std::optional<uint32_t> header;   // 0xRRGGBB, behind the title
		bool hasOwnBackground = false;    // its pictures and the colours of its texts stay
		bool isOriginal = false;          // MOSAIC leaves the window to the game
		std::string problem;              // for the log
	};
	// Nothing when the caption is an ordinary one.
	std::optional<Look> ParseLook(std::string_view caption);

	struct Dialog
	{
		uint64_t id = 0;
		Area place;                 // on the screen
		std::vector<Control> controls;   // from back to front
		uint32_t stack = 0;         // another number makes a new window of ImGui
		Look look;
		bool isMovable = true;
		bool isModal = true;        // it waits for the player, and nothing else can be used
	};

	// What the player did in the window.
	struct Action
	{
		enum class Kind { None, Click, Slide, Release, Write, Press, Drag, Drop, Wheel, Move };   // Press to Wheel: on a canvas
		Kind kind = Kind::None;
		uint64_t dialog = 0;
		uint64_t control = 0;
		int32_t value = 0;          // of a slider, or how far the wheel turned
		int32_t x = 0, y = 0;       // on a canvas, in pixels of the original control, or how far the window goes
		std::string text;           // of a field
	};

	// What a colour of the original says. Its texts are dark blue on light grey; only strong colours have a meaning.
	enum class Tone { Plain, Good, Bad, Other };
	Tone ToneOf(uint32_t colour);

	// Some buttons of the original have a caption of spaces, which means a picture without a text.
	bool IsBlank(const std::string& text);

	// The icon of MOSAIC for a button that is a picture in the original, by its ID in the UI script and that of the window
	// around it. Empty for the others.
	std::string_view IconOf(uint32_t button, uint32_t window);
	// In place of an icon: the button is only the edge around a picture.
	constexpr std::string_view kFrameIcon = "frame";

	// The tips of the game have a title and a text, with a bar between them.
	std::string HintOf(const std::string& tip);

	// The part of `area` that is inside `frame`.
	Area Common(const Area& area, const Area& frame);

	// Dark text on light paper, as in the lists and the texts of the original. The colours are 0xAABBGGRR.
	bool IsPaper(const std::vector<uint32_t>& pixels);
	// Dark text with nothing behind it, which the game shows on its light window: puts the paper behind it. False for the rest.
	bool FillPaper(std::vector<uint32_t>& pixels);
	// Makes it text in the colour `ink` on `ground`, those of the window around it. Red stays red and blue stays blue.
	void Recolour(std::vector<uint32_t>& pixels, uint32_t ground, uint32_t ink);

	// A drawing on the light colour of the original windows, which should look like a part of them: plugins put them behind
	// their texts. A photo is none, and neither are the small symbols of the game.
	bool IsArtOnPaper(const std::vector<uint32_t>& pixels, uint32_t width);

	bool HasOneColour(const std::vector<uint32_t>& pixels);

	// A button that lets the mouse through is how creators switch one off, such as Save and Exit in "Save Warning (Disable)".
	void DisableWithoutMouse(Control& control);

	// True when there is something to click. Other windows, such as a text beside the mouse, must not take the mouse away
	// from the city.
	bool TakesMouse(const Dialog& dialog);
	struct Placed
	{
		uint64_t id = 0;
		Area place;
	};
	// `stack`: the order that ImGui has, from back to front. It puts every new window behind all others, and the front ones are
	// drawn first. Makes the stack fit to `windows`. False when two windows that are near each other would be in the wrong
	// order: then all of them must be made new.
	bool UpdateStack(std::vector<uint64_t>& stack, const std::vector<Placed>& windows);
	// Makes the window as small as what is in it. `background`: a part that always stays, in pixels of the window. What is only
	// shown when the game paints into it does not count.
	void Trim(Dialog& dialog, const Area& background);

	// Puts every name in one row into the middle of the field or the box at its right, which the original does only nearly.
	void AlignNames(Dialog& dialog);
	// More room between the rows below `top`, for a window of the original that is too tight for the larger font.
	void Loosen(Dialog& dialog, int32_t top, float factor);

	// The background of the original window, or a picture so large that it can only be one.
	bool IsBackground(const Area& picture, const Area& dialog);

	// True when what is behind the texts covers most of the window, so that they can keep the colours which fit to it.
	bool HasGround(const Dialog& dialog);
	// The picture repeated side by side.
	std::vector<uint32_t> Tiled(const std::vector<uint32_t>& pixels, uint32_t width, uint32_t height, uint32_t toWidth, uint32_t toHeight);

	// How many times larger than the original. It must cover the original window, which stays below it: at least 1, even when
	// that is too large for the screen.
	float ScaleOf(const Area& dialog, float wanted, float screenWidth, float screenHeight);

	// How far a window can go along one side of the screen, at most `wanted`. The original goes the same way.
	int32_t WayTo(float from, float size, float wanted, float lowest, float highest);

	// The window in rectangles, without the places of its live canvases. They are in pixels of the window.
	std::vector<Area> GroundOf(const Dialog& dialog);
	bool HasLive(const Dialog& dialog);

	// Where a window of this size begins so that it is in the middle of the original and inside the screen, and covers it.
	float Position(float originalFrom, float originalSize, float size, float screen);
}
