// What MOSAIC's windows share: the ImGui service, the font and the scale.
#pragma once
#include <cstdint>
#include <string>
#include <utility>

class cIGZImGuiService;
struct ImFont;

class Ui
{
public:
	// A scale of 0 follows the height of the game window. `font`: a file of Windows from the theme, or empty.
	Ui(cIGZImGuiService& service, float scale, std::string font) : service_(service), scale_(scale), font_(std::move(font)) {}
	Ui(const Ui&) = delete;
	Ui& operator=(const Ui&) = delete;

	// Call these from a panel's on_init or later: while the game starts, ImGui is not there yet.
	void RegisterFont();
	// Not in a destructor: when the game quits after an error, the service may be gone before this DLL's objects.
	void ReleaseFont();

	float Scale() const;
	// Null until the service has loaded the font, or when Windows has none of the two.
	ImFont* Font() const;

private:
	cIGZImGuiService& service_;
	float scale_;
	std::string font_;
	bool asked_ = false;
	bool hasFont_ = false;
};

// MOSAIC's font, for as long as the object lives.
class FontScope
{
public:
	explicit FontScope(const Ui& ui);
	~FontScope();
	FontScope(const FontScope&) = delete;
	FontScope& operator=(const FontScope&) = delete;

private:
	bool pushed_;
};
