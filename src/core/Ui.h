// What MOSAIC's windows share: the ImGui service, the font and the scale.
#pragma once
#include <cstdint>
#include <map>
#include <string>

class cIGZImGuiService;
struct ImFont;

class Ui
{
public:
	// A scale of 0 follows the height of the game window.
	Ui(cIGZImGuiService& service, float scale) : service_(service), scale_(scale) {}
	Ui(const Ui&) = delete;
	Ui& operator=(const Ui&) = delete;

	// A file of Windows from the theme, or empty for that of MOSAIC. Also while the game runs, but not between the windows of a frame.
	void UseFont(const std::string& file);
	// Call from a panel's on_init: while the game starts, ImGui is not there yet.
	void RegisterFont();
	// Not in a destructor: when the game quits after an error, the service may be gone before this DLL's objects.
	void ReleaseFonts();

	float Scale() const;
	// That of MOSAIC until the service has loaded the one of the theme, or when it cannot. Null when there is none yet.
	ImFont* Font() const;

private:
	cIGZImGuiService& service_;
	float scale_;
	// Returns the number of the font in the service, 0 when Windows does not have the file.
	uint32_t Register(const std::string& file);

	std::string wanted_;
	std::map<std::string, uint32_t> fonts_;   // by file. They stay: ImGui keeps every font that it has loaded
	uint32_t font_ = 0, standard_ = 0;
	bool isReady_ = false;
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
