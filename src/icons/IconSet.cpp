#include "icons/IconSet.h"
#include "core/Theme.h"
#include "icons/IconFiles.h"

#include "nanosvg.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace
{
	ImU32 WithOpacity(unsigned int colour, float opacity)
	{
		// The light parts have to be seen on the ground of the theme.
		if ((colour & ~IM_COL32_A_MASK) == Theme::kLightPartOfIcons) colour = (colour & IM_COL32_A_MASK) | (Theme::palette.icon & ~IM_COL32_A_MASK);
		// NanoSVG and ImGui both keep red in the lowest byte and alpha in the highest.
		const unsigned int alpha = static_cast<unsigned int>(static_cast<float>(colour >> 24) * opacity + 0.5f);
		return (colour & 0x00FFFFFFu) | (alpha << 24);
	}

	void AddPath(ImDrawList* draw, const NSVGpath& path, ImVec2 origin, float scale)
	{
		const auto point = [&](int n) { return ImVec2(origin.x + path.pts[n * 2] * scale, origin.y + path.pts[n * 2 + 1] * scale); };
		draw->PathLineTo(point(0));
		// NanoSVG gives every line as cubic curves: three points after the first for each.
		for (int n = 1; n + 2 < path.npts; n += 3) draw->PathBezierCubicCurveTo(point(n), point(n + 1), point(n + 2));
	}

	// A closed path ends where it began. ImGui closes paths itself, and the same point twice breaks its edges.
	void DropRepeatedEnd(ImDrawList* draw)
	{
		ImVector<ImVec2>& points = draw->_Path;
		constexpr float same = 0.01f;
		while (points.Size > 2 && std::fabs(points.front().x - points.back().x) < same && std::fabs(points.front().y - points.back().y) < same)
			points.pop_back();
	}
}

void IconSet::Delete::operator()(NSVGimage* image) const { nsvgDelete(image); }

IconSet::IconSet()
{
	for (std::size_t n = 0; n < kIconFileCount; ++n)
	{
		std::string svg = kIconFiles[n].svg;   // nsvgParse changes its input
		if (NSVGimage* const image = nsvgParse(svg.data(), "px", 96.0f)) images_[kIconFiles[n].name].reset(image);
	}
}

IconSet::~IconSet() = default;

bool IconSet::Has(std::string_view name) const { return images_.contains(name); }

void IconSet::Draw(ImDrawList* draw, std::string_view name, ImVec2 centre, float size, float opacity) const
{
	const auto found = images_.find(name);
	if (found == images_.end()) return;
	const NSVGimage& image = *found->second;
	const float scale = size / std::max(image.width, image.height);
	const ImVec2 origin(centre.x - image.width * scale * 0.5f, centre.y - image.height * scale * 0.5f);
	for (const NSVGshape* shape = image.shapes; shape; shape = shape->next)
	{
		for (const NSVGpath* path = shape->paths; path; path = path->next)
		{
			if (shape->fill.type == NSVG_PAINT_COLOR)
			{
				AddPath(draw, *path, origin, scale);
				DropRepeatedEnd(draw);
				draw->PathFillConcave(WithOpacity(shape->fill.color, opacity * shape->opacity));
			}
			if (shape->stroke.type == NSVG_PAINT_COLOR)
			{
				AddPath(draw, *path, origin, scale);
				if (path->closed) DropRepeatedEnd(draw);
				draw->PathStroke(WithOpacity(shape->stroke.color, opacity * shape->opacity), shape->strokeWidth * scale,
					path->closed ? ImDrawFlags_Closed : ImDrawFlags_None);
			}
		}
	}
}
