// The small map in the game: reads the city a part at a time and moves the view.
#pragma once
#include "map/MapPanel.h"

#include <memory>

class cIGZImGuiService;
class cISC4City;
class cISC4View3DWin;
class ImGuiTexture;

namespace Map
{
	class Feature
	{
	public:
		explicit Feature(cIGZImGuiService& service);
		~Feature();

		// nullptr when no city is open.
		void SetCity(cISC4City* city);
		void Toggle() { panel_.Toggle(); }
		float Reserved(float scale) const { return panel_.Reserved(scale); }
		void Render(float bottom, float scale);
		// Reads the city and moves the view. Call outside of drawing.
		void Work(cISC4City& city, cISC4View3DWin& view);
		// Call while ImGui still exists.
		void Clear();

	private:
		void UpdateView(cISC4City& city, cISC4View3DWin& view);

		cIGZImGuiService& service_;
		Panel panel_;
		View view_;
		Picture picture_;
		std::unique_ptr<ImGuiTexture> texture_;
		std::optional<Point> target_;
		bool pictureChanged_ = false;
		bool pictureComplete_ = false;
	};
}
