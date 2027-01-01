// Draws the SVG icons as shapes, so they are sharp at every size and need no textures.
//
// What an icon may use: filled and stroked shapes in plain colours. Gradients, text and shapes with holes are not drawn
// as in a browser: put a shape of another colour on top instead of a hole. #E8EAF0 is the light colour that a theme can change.
#pragma once
#include "imgui.h"

#include <map>
#include <memory>
#include <string_view>

struct NSVGimage;

class IconSet
{
public:
	IconSet();
	~IconSet();

	// The icon in a square of `size` with its middle at `centre`. Nothing is drawn for a name that is not in the set.
	void Draw(ImDrawList* draw, std::string_view name, ImVec2 centre, float size, float opacity = 1.0f) const;
	bool Has(std::string_view name) const;

private:
	struct Delete { void operator()(NSVGimage* image) const; };
	std::map<std::string_view, std::unique_ptr<NSVGimage, Delete>> images_;
};
