// The small map in the game: reads the city a part at a time and moves the view.
#pragma once
#include "map/MapPanel.h"
#include "core/BufferPixels.h"

#include "cIGZBuffer.h"
#include "cRZAutoRefCount.h"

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
		bool IsOpen() const { return panel_.IsOpen(); }
		void Render(ImVec2 at, float scale);
		// Reads the city and moves the view. `dataView`: the picture that the game has made of the data view, or null. Call outside
		// of drawing.
		void Work(cISC4City& city, cISC4View3DWin& view, cIGZBuffer* dataView);
		// Call while ImGui still exists.
		void Clear();

	private:
		void Follow(cIGZBuffer* dataView);
		void UpdateView(cISC4City& city, cISC4View3DWin& view);

		cIGZImGuiService& service_;
		Panel panel_;
		View view_;
		Picture picture_;
		std::unique_ptr<ImGuiTexture> texture_;
		cRZAutoRefCount<cIGZBuffer> dataView_;   // kept, so that another picture has another address
		Pixels data_;                            // of it
		std::optional<Point> target_;
		bool pictureChanged_ = false;
		bool pictureComplete_ = false;
	};
}
