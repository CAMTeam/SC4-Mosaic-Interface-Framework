// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * The original map, 0x007A7FF0 and 0x007A8640: ground and water from the terrain, zones from the zone manager, and a mark
//    for every cell with a network occupant that has one of the networks 0x1F4F (filter 0x007A7970).
//  * Its click, 0x007A72B0: the view looks at the point with SetViewTargetPosition of the camera control (0x007CD810, also
//    used by the camera sample of sc4-render-services). The quarter turns are at +0x10C of the camera control (0x007A72D6).
//  * The data view, 0x007A2F60: the window of the data views makes a new picture of the whole city about every second while it
//    counts as visible, and gives it to its own map (0x007A4829). It is north up, as the picture here.
//  * The frame of what the screen shows, 0x007A79B0: the terrain under the four corners of the view.
// Confidence: probable. Not yet tested in game.

#include "map/MapFeature.h"

#include "cIGZWin.h"
#include "cISC43DRender.h"
#include "cISC4City.h"
#include "cISC4NetworkOccupant.h"
#include "cISC4Occupant.h"
#include "cISC4OccupantFilter.h"
#include "cISC4OccupantManager.h"
#include "cISC4View3DWin.h"
#include "cISC4ZoneManager.h"
#include "cISTETerrain.h"
#include "cRZAutoRefCount.h"
#include "cRZUnknown.h"
#include "cS3DVector3.h"
#include "cIGZImGuiService.h"
#include "ImGuiTexture.h"

#include <chrono>

namespace
{
	constexpr std::chrono::milliseconds kFirstPictureTime(4);   // in every frame
	constexpr uint32_t kCellsAtOnce = 1024;             // of up to 65536: a later picture takes about a second
	constexpr uint32_t kNetworkOccupantInterface = 0xA821EF94;
	constexpr uint32_t kShownNetworks = 0x1F4F;         // without pipes, power lines and subways
	constexpr std::size_t kTurnOffset = 0x10C;
	constexpr uintptr_t kSetViewTargetPosition = 0x007CD810;

	class NetworkFilter final : public cRZUnknown, public cISC4OccupantFilter
	{
	public:
		bool QueryInterface(uint32_t riid, void** ppvObj) override { return cRZUnknown::QueryInterface(riid, ppvObj); }
		uint32_t AddRef() override { return cRZUnknown::AddRef(); }
		uint32_t Release() override { return cRZUnknown::Release(); }

		bool IsOccupantIncluded(cISC4Occupant* occupant) override
		{
			cRZAutoRefCount<cISC4NetworkOccupant> network;
			return occupant && occupant->QueryInterface(kNetworkOccupantInterface, network.AsPPVoid()) && network &&
				(network->GetNetworkFlag() & kShownNetworks) != 0;
		}
		bool IsOccupantTypeIncluded(uint32_t) override { return false; }
		bool IsPropertyHolderIncluded(cISCPropertyHolder*) override { return false; }
	};

	uint32_t CameraTurn(cISC43DRender& renderer)
	{
		const auto* const control = reinterpret_cast<const uint8_t*>(renderer.GetCameraControl());
		return control ? *reinterpret_cast<const uint32_t*>(control + kTurnOffset) & 3 : 0;
	}

	void LookAt(cISC43DRender& renderer, const cS3DVector3& position)
	{
		using SetViewTargetPosition = bool(__thiscall*)(cSC4CameraControl*, const cS3DVector3*);
		if (cSC4CameraControl* const control = renderer.GetCameraControl())
			reinterpret_cast<SetViewTargetPosition>(kSetViewTargetPosition)(control, &position);
	}
}

Map::Feature::Feature(cIGZImGuiService& service) : service_(service), texture_(std::make_unique<ImGuiTexture>()) {}
Map::Feature::~Feature() = default;

void Map::Feature::SetCity(cISC4City* city)
{
	picture_.Reset(city ? city->CellCountX() : 0, city ? city->CellCountZ() : 0);
	view_ = {};
	dataView_.Reset();
	data_ = {};
	target_.reset();
	pictureChanged_ = false;
	pictureComplete_ = false;
}

void Map::Feature::Clear() { texture_->Release(); }

void Map::Feature::Render(ImVec2 at, float scale)
{
	if (!panel_.IsOpen()) return;
	if (pictureComplete_)
	{
		void* id = pictureChanged_ ? nullptr : texture_->GetID();
		if (!id && data_.colours.empty())
		{
			if (texture_->Create(&service_, picture_.Width(), picture_.Height(), picture_.Pixels().data())) id = texture_->GetID();
		}
		else if (!id)
		{
			const std::vector<uint32_t> mixed = Mix(picture_.Pixels(), picture_.Width(), picture_.Height(), data_.colours, data_.width, data_.height);
			if (texture_->Create(&service_, data_.width, data_.height, mixed.data())) id = texture_->GetID();
		}
		pictureChanged_ = false;
		view_.picture = (ImTextureID)(intptr_t)id;
	}
	if (const std::optional<Point> target = panel_.Draw(view_, at, scale)) target_ = target;
}

void Map::Feature::Follow(cIGZBuffer* dataView)
{
	if (static_cast<cIGZBuffer*>(dataView_) == dataView) return;
	dataView_ = dataView;   // not from another cRZAutoRefCount: taking it over would keep the old picture for good (gzcom-dll)
	if (!dataView || !ReadRawPixels(*dataView, data_)) data_ = {};
	pictureChanged_ = true;
}

void Map::Feature::Work(cISC4City& city, cISC4View3DWin& view, cIGZBuffer* dataView)
{
	if (!panel_.IsOpen()) return;
	Follow(dataView);
	cISTETerrain* const terrain = city.GetTerrain();
	cISC4ZoneManager* const zones = city.GetZoneManager();
	cISC4OccupantManager* const occupants = city.GetOccupantManager();
	if (!terrain || !zones || !occupants) return;

	NetworkFilter* const filter = new NetworkFilter();
	filter->AddRef();
	const float sea = terrain->GetSeaLevel();
	const auto read = [&](uint32_t x, uint32_t z)
	{
		const int32_t column = static_cast<int32_t>(x), row = static_cast<int32_t>(z);
		Cell cell;
		const float height = terrain->GetAltitudeAtVertex(column, row);
		cell.height = height - sea;
		cell.waterDepth = terrain->GetWaterDepthAtVertex(column, row);
		cell.slope = x > 0 && z > 0 ? height - terrain->GetAltitudeAtVertex(column - 1, row - 1) : 0.0f;
		cell.zone = static_cast<int32_t>(zones->GetZoneType(column, row));
		cRZAutoRefCount<cISC4Occupant> occupant;
		cell.network = occupants->GetFirstOccupantByStandardCityCell(*occupant.AsPPObj(), column, row, filter);
		return cell;
	};
	// The first one faster: until then there is no map.
	const auto end = std::chrono::steady_clock::now() + (pictureComplete_ ? std::chrono::milliseconds(0) : kFirstPictureTime);
	bool complete = false;
	do complete = picture_.Advance(kCellsAtOnce, read);
	while (!complete && std::chrono::steady_clock::now() < end);
	filter->Release();
	if (complete) pictureChanged_ = pictureComplete_ = true;
	UpdateView(city, view);
}

void Map::Feature::UpdateView(cISC4City& city, cISC4View3DWin& view)
{
	cISC43DRender* const renderer = view.GetRenderer();
	cIGZWin* const window = view.AsIGZWin();
	const float sizeX = city.SizeX(), sizeZ = city.SizeZ();
	if (!renderer || !window || sizeX <= 0.0f || sizeZ <= 0.0f) return;
	view_.turn = CameraTurn(*renderer);
	if (target_)
	{
		cS3DVector3 position;
		position.fX = target_->x * sizeX;
		position.fZ = target_->y * sizeZ;
		position.fY = city.GetTerrain()->GetAltitude(position.fX, position.fZ);
		LookAt(*renderer, position);
		target_.reset();
	}
	const int32_t right = window->GetW() - 1, lowest = window->GetH() - 1;
	const int32_t corners[4][2] = { { 0, 0 }, { right, 0 }, { right, lowest }, { 0, lowest } };
	view_.hasCorners = true;
	for (std::size_t n = 0; n < 4; ++n)
	{
		float world[3]{};
		// This one also finds points outside of the city, where the corners often are. `true` as at 0x007A7C65.
		if (renderer->PickTerrainAlways(corners[n][0], corners[n][1], world, true)) view_.corners[n] = { world[0] / sizeX, world[2] / sizeZ };
		else view_.hasCorners = false;
	}
}
