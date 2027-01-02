#include "icons/IconSet.h"
#include "core/Theme.h"
#include "icons/IconFiles.h"

#include "nanosvg.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace
{
	ImU32 WithOpacity(unsigned int colour, float opacity)
	{
		colour = Theme::IconColour(Theme::palette, colour);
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

namespace
{
	constexpr std::size_t kLongestFile = 60000;   // characters, as in tools/build_theme.py
	constexpr int kMostPoints = 1500;             // an icon is drawn again in every frame; those of MOSAIC have up to 87
	constexpr float kLargest = 100000.0f;

	// Why an icon of a theme cannot be drawn. Empty: it can.
	std::string ProblemOf(const NSVGimage& image)
	{
		const auto isSize = [](float size) { return size > 0.0f && size < kLargest; };
		if (!isSize(image.width) || !isSize(image.height)) return "it has no size: give it a viewBox";
		if (!image.shapes) return "it has no shapes";
		int points = 0;
		for (const NSVGshape* shape = image.shapes; shape; shape = shape->next)
		{
			const auto isPlain = [](const NSVGpaint& paint) { return paint.type == NSVG_PAINT_NONE || paint.type == NSVG_PAINT_COLOR; };
			if (!isPlain(shape->fill) || !isPlain(shape->stroke)) return "it has gradients, and only plain colours are drawn";
			for (const NSVGpath* path = shape->paths; path; path = path->next)
			{
				points += path->npts;
				if (points > kMostPoints) return "it has too many points";
				for (int n = 0; n < path->npts * 2; ++n) if (!(std::fabs(path->pts[n]) < kLargest)) return "it has a point without a place";
			}
		}
		return {};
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

std::vector<std::string> IconSet::Names() const
{
	std::vector<std::string> names;
	for (const auto& [name, image] : images_) names.emplace_back(name);
	return names;
}

std::string IconSet::Replace(std::string_view name, std::string svg)
{
	const auto found = images_.find(name);
	if (found == images_.end()) return "MOSAIC has no icon with this name";
	if (svg.size() > kLongestFile) return "its file is too long";
	std::unique_ptr<NSVGimage, Delete> image(nsvgParse(svg.data(), "px", 96.0f));   // changes its input
	if (!image) return "it cannot be read";
	std::string problem = ProblemOf(*image);
	if (problem.empty()) found->second = std::move(image);
	return problem;
}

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
