// Sources, SimCity 4.exe 1.1.641 (disasm):
//  * Graphs: exemplars of the group 0xCA4AD545 with an instance up to 0xFF, loaded at 0x0076D3D0. The values of each line
//    come from the history of the city (0x0076BE70): the two sources, how they are combined, and a factor.
//  * Time: the table of the slider at 0x00B0DA50, with the number of steps, the days of one and the name.
//  * Polls: one exemplar for each bar, 0x690F693F with the ID of the bar (table 0x00B0E304, loaded at 0x007ED510): a series
//    of the history and a curve that makes a part of the bar from its value (0x007BED10, 0x005F4250).
//  * Graph Button Cell and Graph Button Hidden: docs/graph-window.md of SC4SIM
//    (https://github.com/CAMTeam/SC4-System-Integration-Module), read at a0e216c. No code copied.
// Confidence: probable (disassembly). Not yet tested in game.

#include "statistics/StatisticsReader.h"
#include "catalogue/CatalogueModel.h"
#include "catalogue/Exemplar.h"
#include "core/Locale.h"
#include "population/GameHistory.h"

#include "cGZPersistResourceKey.h"
#include "cIGZPersistResourceManager.h"
#include "cISC4City.h"
#include "cISC4Simulator.h"
#include "GZServPtrs.h"

#include <algorithm>
#include <chrono>
#include <utility>

namespace
{
	using namespace Statistics;
	using Catalogue::Exemplar;

	constexpr uint32_t kExemplarType = 0x6534284A, kGraphGroup = 0xCA4AD545, kPollGroup = 0x690F693F;
	constexpr uint32_t kLastGraph = 0xFF;            // the button of a graph has only room for that (0x0076E5E1)
	constexpr uint32_t kUserVisibleName = 0x8A416A99, kExemplarName = 0x20;
	// Properties of a graph, as named in new_properties.xml.
	constexpr uint32_t kGraphType = 0xAA4C0D1B, kLineGraph = 1, kBarGraph = 2;
	constexpr uint32_t kSource1 = 0x6A4AEE40, kSource2 = 0x6A4AEE5F, kCombine = 0x6A4AEE68, kScale = 0x6A4AEEE2;
	constexpr uint32_t kLabel = 0x6A4AEEDC, kColour = 0x6A4AEEDF, kSeries = 0x6A4AEEE3, kSeriesColour = 0x6A4AEEE4;
	constexpr uint32_t kHighest = 0x6A4AEDED, kLowest = 0xEA4AEDC6, kStep = 0x6A4AEDEF;
	constexpr uint32_t kButtonCell = 0x5C4DE350, kButtonHidden = 0x5C4DE351;   // SC4SIM
	constexpr uint32_t kDefaultBarColour = 0xAABBC3;                          // 0x0076DBC3

	constexpr uint32_t kPollsTitle = 0x6A87E787, kPollSeries = 0x6A6564F4, kPollCurve = 0x6A6564F6;
	constexpr uint32_t kDefaultPollSeries = 0x0A5CBF37;                       // 0x007ED55C
	struct PollTexts { uint32_t bar, name, advice; };
	// Bars and texts of the UI script 0x4BC906B5: environment, health, safety, traffic, education, land value.
	constexpr PollTexts kPollTexts[kPolls] = {
		{ 0x6A5E6EDC, 0x2A6CD3A0, 0xEC2337C2 }, { 0x6A5E6EDE, 0x4A6CD3A7, 0xCC22F6DF }, { 0x6A5E6EE0, 0x8A6CD3B7, 0xCC22F6E0 },
		{ 0x6A5E6EDD, 0x2A6CD3A4, 0xCC22F6E1 }, { 0x6A5E6EDF, 0xAA6CD3B3, 0xCC22F6E2 }, { 0x6A5E6EE1, 0x0A6CD3BB, 0xCC22F6E3 } };
	constexpr int32_t kMonth = 30;

	template <class T> T At(const std::vector<T>& list, std::size_t n, T fallback) { return n < list.size() ? list[n] : fallback; }

	std::optional<uint32_t> ColourAt(const std::vector<uint8_t>& bytes, std::size_t n)
	{
		if (n * 3 + 2 >= bytes.size()) return std::nullopt;
		return uint32_t(bytes[n * 3]) << 16 | uint32_t(bytes[n * 3 + 1]) << 8 | bytes[n * 3 + 2];
	}

	std::optional<float> DecimalOf(const Exemplar& exemplar, uint32_t property)
	{
		if (!exemplar.Has(property)) return std::nullopt;
		return exemplar.Decimal(property);
	}

	std::optional<Graph> ReadPlots(const Exemplar& exemplar, uint32_t id)
	{
		const uint32_t type = exemplar.Number(kGraphType);
		if (type != kLineGraph && type != kBarGraph) return std::nullopt;
		Graph graph;
		graph.id = id;
		graph.hasBars = type == kBarGraph;
		graph.title = Catalogue::OneLine(exemplar.Text(kUserVisibleName, kExemplarName));
		graph.lowest = DecimalOf(exemplar, kLowest);
		graph.highest = DecimalOf(exemplar, kHighest);
		graph.step = DecimalOf(exemplar, kStep);
		const std::vector<uint32_t> first = exemplar.Numbers(kSource1), second = exemplar.Numbers(kSource2), combine = exemplar.Numbers(kCombine);
		const std::vector<uint32_t> labels = exemplar.Numbers(kLabel), series = exemplar.Numbers(kSeries);
		const std::vector<float> scales = exemplar.Decimals(kScale);
		const std::vector<uint8_t> colours = exemplar.Bytes(graph.hasBars ? kSeriesColour : kColour);
		for (std::size_t n = 0; n < first.size(); ++n)
		{
			Plot plot;
			plot.source = first[n];
			plot.secondSource = At(second, n, 0u);
			const uint32_t way = At(combine, n, 0u);
			// Each way is only for one type of graph in the game.
			if (graph.hasBars ? way == static_cast<uint32_t>(Combine::Squeeze) && graph.lowest && graph.highest : way <= static_cast<uint32_t>(Combine::Divide))
				plot.combine = static_cast<Combine>(way);
			plot.scale = At(scales, n, 1.0f);
			plot.name = Locale::GameText(At(labels, n, 0u));
			plot.colour = ColourAt(colours, graph.hasBars ? At(series, n, 0u) : n).value_or(kDefaultBarColour);
			graph.plots.push_back(std::move(plot));
		}
		return graph;
	}

	// From the oldest moment to today.
	std::vector<std::optional<float>> ReadPlot(Population::GameHistory& history, const Plot& plot, int32_t steps, int32_t days)
	{
		const auto read = [&](uint32_t series, int32_t n) { return n == 0 ? history.At(series, 0) : Population::ValueOf(history, series, n * days); };
		const bool hasSecond = plot.combine != Combine::First && plot.combine != Combine::Squeeze;
		const int32_t reach = Population::StepsBack(history, plot.source, steps, days);
		std::vector<std::optional<float>> values(static_cast<std::size_t>(steps - reach));
		for (int32_t n = reach; n >= 0; --n) values.push_back(Combined(plot, read(plot.source, n), hasSecond ? read(plot.secondSource, n) : std::nullopt));
		return values;
	}

	std::optional<Population::GameHistory> HistoryOf(cISC4City& city)
	{
		cISC4Simulator* const simulator = city.GetSimulator();
		cIGZDate* const today = simulator ? simulator->GetSimDate() : nullptr;
		cISC4HistoryWarehouse* const warehouse = city.GetHistoryWarehouse();
		if (!today || !warehouse) return std::nullopt;
		std::optional<Population::GameHistory> history(std::in_place, *warehouse, *today);
		if (!history->IsReady()) history.reset();
		return history;
	}
}

void Statistics::Reader::Load(Data& data)
{
	data = {};
	for (const Period& period : Periods()) data.periods.push_back(Locale::GameText(period.name));
	data.pollsTitle = Locale::GameText(kPollsTitle);
	for (std::size_t n = 0; n < kPolls; ++n)
	{
		data.polls[n].name = Locale::GameText(kPollTexts[n].name);
		data.polls[n].advice = AdviceOf(Locale::GameText(kPollTexts[n].advice));
		polls_[n] = {};
		const Exemplar exemplar(cGZPersistResourceKey(kExemplarType, kPollGroup, kPollTexts[n].bar));
		if (!exemplar.IsValid()) continue;
		polls_[n].series = exemplar.Number(kPollSeries, kDefaultPollSeries);
		polls_[n].curve = exemplar.Decimals(kPollCurve);
	}

	const cIGZPersistResourceManagerPtr resources;
	if (!resources) return;
	std::vector<Graph> graphs;
	std::vector<Place> places;
	for (uint32_t id = 1; id <= kLastGraph; ++id)
	{
		const cGZPersistResourceKey key(kExemplarType, kGraphGroup, id);
		if (!resources->TestForKey(key)) continue;
		const Exemplar exemplar(key);
		if (!exemplar.IsValid()) continue;
		std::optional<Graph> graph = ReadPlots(exemplar, id);
		if (!graph) continue;
		Place place{ id, exemplar.Flag(kButtonHidden) };
		const std::vector<uint32_t> cell = exemplar.Numbers(kButtonCell);
		if (cell.size() == 2) place.cell = { cell[0], cell[1] };
		places.push_back(place);
		graphs.push_back(std::move(*graph));
	}
	for (const uint32_t id : OrderOf(places))
		data.graphs.push_back(std::move(*std::find_if(graphs.begin(), graphs.end(), [id](const Graph& graph) { return graph.id == id; })));
}

bool Statistics::Reader::ReadPolls(cISC4City& city, Data& data) const
{
	std::optional<Population::GameHistory> history = HistoryOf(city);
	if (!history) return false;
	for (std::size_t n = 0; n < kPolls; ++n)
	{
		const PollSource& source = polls_[n];
		data.polls[n].score = ScoreOf(source.curve, history->At(source.series, 0));
		data.polls[n].monthAgo = ScoreOf(source.curve, Population::PastValue(*history, source.series, kMonth));
	}
	return true;
}

void Statistics::Reader::StartGraph(const Graph& graph, std::size_t period)
{
	graph_ = &graph;
	period_ = period;
	values_ = {};
}

bool Statistics::Reader::ContinueGraph(cISC4City& city, uint32_t milliseconds)
{
	using Clock = std::chrono::steady_clock;
	const Clock::time_point end = Clock::now() + std::chrono::milliseconds(milliseconds);
	std::optional<Population::GameHistory> history = HistoryOf(city);
	if (!graph_ || !history) return false;
	const int32_t steps = graph_->hasBars ? 0 : Periods()[period_].steps, days = Periods()[period_].days;
	if (values_.moments.empty())
		for (int32_t n = steps; n >= 0; --n)
		{
			cIGZDate& day = history->DayOf(n * days);
			values_.moments.push_back({ day.Year(), day.Month() });
		}
	while (values_.plots.size() < graph_->plots.size() && Clock::now() < end)
		values_.plots.push_back(ReadPlot(*history, graph_->plots[values_.plots.size()], steps, days));
	return values_.plots.size() == graph_->plots.size();
}

Statistics::Values Statistics::Reader::TakeGraph()
{
	graph_ = nullptr;
	return std::exchange(values_, {});
}

uint32_t Statistics::Today(cISC4City& city)
{
	cISC4Simulator* const simulator = city.GetSimulator();
	cIGZDate* const today = simulator ? simulator->GetSimDate() : nullptr;
	return today ? today->DayNumber() : 0;
}
