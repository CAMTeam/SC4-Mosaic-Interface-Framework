#include "icons/IconSet.h"
#include "core/Theme.h"
#include "icons/IconFiles.h"

#include "nanosvg.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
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

	// Such as a hidden layer of a drawing program.
	bool IsVisible(const NSVGshape& shape) { return (shape.flags & NSVG_FLAGS_VISIBLE) != 0; }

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
	constexpr int kMostPoints = 600;              // an icon is drawn again in every frame; those of MOSAIC have up to 87
	constexpr int kMostPointsToFill = 300;        // of one shape: one that crosses itself takes eight times as long with twice as many
	constexpr float kLargest = 100000.0f;
	constexpr std::string_view kLightPart = "#E8EAF0";

	void ReplaceAll(std::string& text, std::string_view from, std::string_view to)
	{
		for (std::size_t at = 0; (at = text.find(from, at)) != std::string::npos; at += to.size()) text.replace(at, from.size(), to);
	}

	// NanoSVG draws shapes in notes that have more than one of them.
	void RemoveNotes(std::string& text)
	{
		std::size_t begin = 0;
		while ((begin = text.find("<!--", begin)) != std::string::npos)
		{
			const std::size_t end = text.find("-->", begin + 4);
			text.erase(begin, end == std::string::npos ? end : end + 3 - begin);
		}
	}

	// NanoSVG follows a class that names itself for ever.
	bool HasStyleSheet(std::string_view text)
	{
		for (std::size_t at = 0; (at = text.find('<', at)) != std::string_view::npos;)
		{
			at = text.find_first_not_of(" \t\r\n\v\f", at + 1);
			if (at == std::string_view::npos) return false;
			if (text.substr(at).starts_with("style")) return true;
		}
		return false;
	}

	// Why an icon of a theme cannot be drawn. Empty: it can.
	std::string ProblemOf(const NSVGimage& image)
	{
		const float largest = std::max(image.width, image.height);
		const auto isSize = [](float size) { return size > 0.0f && size < kLargest; };
		if (!isSize(image.width) || !isSize(image.height)) return "it has no size: give it a viewBox";
		int points = 0;
		for (const NSVGshape* shape = image.shapes; shape; shape = shape->next)
		{
			if (!IsVisible(*shape)) continue;
			const auto isPlain = [](const NSVGpaint& paint) { return paint.type == NSVG_PAINT_NONE || paint.type == NSVG_PAINT_COLOR; };
			if (!isPlain(shape->fill) || !isPlain(shape->stroke)) return "it has gradients, and only plain colours are drawn";
			if (shape->stroke.type != NSVG_PAINT_NONE && !(shape->strokeWidth >= 0.0f && shape->strokeWidth <= largest)) return "it has a line that is too thick";
			for (const NSVGpath* path = shape->paths; path; path = path->next)
			{
				points += path->npts;
				if (points > kMostPoints || (shape->fill.type != NSVG_PAINT_NONE && path->npts > kMostPointsToFill)) return "it has too many points";
				for (int n = 0; n < path->npts * 2; ++n) if (!(path->pts[n] >= -largest && path->pts[n] <= largest * 2.0f)) return "it has a shape far outside of the picture";
			}
		}
		return points == 0 ? "it has no shapes" : std::string();
	}
}

void IconSet::Delete::operator()(NSVGimage* image) const { nsvgDelete(image); }

IconSet::IconSet() { Reset(); }

void IconSet::Reset()
{
	images_.clear();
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
	RemoveNotes(svg);
	if (HasStyleSheet(svg)) return "it has a style sheet: write the colours into the shapes";
	ReplaceAll(svg, "currentColor", kLightPart);   // many free icons leave their colour to the page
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
		if (!IsVisible(*shape)) continue;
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
