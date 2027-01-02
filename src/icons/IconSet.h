// Draws the SVG icons as shapes, so they are sharp at every size and need no textures.
//
// What an icon may use: filled and stroked shapes in plain colours. Gradients, text and shapes with holes are not drawn
// as in a browser: put a shape of another colour on top instead of a hole. A theme can change
// #E8EAF0, the light colour; #3A3E48 and #303338 are for details on it.
#pragma once
#include "imgui.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

struct NSVGimage;

class IconSet
{
public:
	IconSet();
	~IconSet();

	// The icon in a square of `size` with its middle at `centre`. Nothing is drawn for a name that is not in the set.
	void Draw(ImDrawList* draw, std::string_view name, ImVec2 centre, float size, float opacity = 1.0f) const;
	bool Has(std::string_view name) const;
	std::vector<std::string> Names() const;

	// The icons of MOSAIC again.
	void Reset();
	// Takes another drawing for an icon of the set. Returns why not, or nothing when it is done.
	std::string Replace(std::string_view name, std::string svg);
	// The number of an icon in the .dat of a theme: the FNV-1a hash of its name, so every new icon has one.
	static constexpr uint32_t InstanceOf(std::string_view name)
	{
		uint32_t number = 0x811C9DC5;
		for (const char letter : name) number = (number ^ static_cast<uint8_t>(letter)) * 0x01000193;
		return number;
	}

private:
	struct Delete { void operator()(NSVGimage* image) const; };
	std::map<std::string_view, std::unique_ptr<NSVGimage, Delete>> images_;
};
