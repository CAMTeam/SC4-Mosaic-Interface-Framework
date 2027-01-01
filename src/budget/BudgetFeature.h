// The window of the budget in the game.
#pragma once
#include "budget/BudgetPanel.h"

class cISC4City;

namespace Budget
{
	class Feature
	{
	public:
		// nullptr when no city is open.
		void SetCity(cISC4City* city);
		void Toggle() { panel_.Toggle(); }
		void Show(const Target& target) { panel_.Show(target); }
		void Close() { panel_.Close(); }
		bool IsOpen() const { return panel_.IsOpen(); }
		void Render(const City::Texts& texts, Population::NumberStyle style, float reserved, float bottom, float scale);
		// Drops what the player changed but was not applied yet.
		void Forget() { change_ = {}; }
		// Applies what the player changed and reads the budget. Call outside of drawing.
		void Work(cISC4City& city);

	private:
		Panel panel_;
		Data data_;
		Change change_;
		uint64_t nextRead_ = 0;
		uint32_t buildings_ = 0;   // the department whose buildings were read
		uint64_t nextProposals_ = 0;
		bool isRead_ = false;
	};
}
