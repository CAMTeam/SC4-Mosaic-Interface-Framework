// What MOSAIC's windows share: the ImGui service, the font and the scale.
#pragma once
#include <cstdint>

class cIGZImGuiService;
struct ImFont;

class Ui
{
public:
	// A scale of 0 follows the height of the game window.
	Ui(cIGZImGuiService& service, float scale) : service_(service), scale_(scale) {}
	Ui(const Ui&) = delete;
	Ui& operator=(const Ui&) = delete;

	// Call these from a panel's on_init or later: while the game starts, ImGui is not there yet.
	void RegisterFont();
	// Not in a destructor: when the game quits after an error, the service may be gone before this DLL's objects.
	void ReleaseFont();

	float Scale() const;
	// Null until the service has loaded the font, or without Segoe UI.
	ImFont* Font() const;

private:
	cIGZImGuiService& service_;
	float scale_;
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
