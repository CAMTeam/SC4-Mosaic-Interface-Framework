// Reads the properties of an exemplar of the game.
#pragma once
#include "cISCResExemplar.h"
#include "cRZAutoRefCount.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class cGZPersistResourceKey;
class cISCPropertyHolder;

namespace Catalogue
{
	class Exemplar
	{
	public:
		explicit Exemplar(const cGZPersistResourceKey& key);

		// The functions below need one that is valid.
		bool IsValid() const { return properties_ != nullptr; }
		bool Has(uint32_t property) const;
		uint32_t Number(uint32_t property, uint32_t fallback = 0) const;
		// One number or several.
		std::vector<uint32_t> Numbers(uint32_t property) const;
		std::vector<uint8_t> Bytes(uint32_t property) const;
		std::vector<float> Decimals(uint32_t property) const;
		// Only for a property that the exemplar has.
		float Decimal(uint32_t property) const;
		// A number of any kind, the first when there are several. Nothing for a text or a missing property.
		struct Amount { double value = 0.0; bool hasDecimals = false; };
		std::optional<Amount> AmountOf(uint32_t property) const;
		bool Flag(uint32_t property) const;
		// As the menus of the game: the localized text, then the plain one, then the name of the exemplar.
		std::string Text(uint32_t keyProperty, uint32_t textProperty) const;

	private:
		cRZAutoRefCount<cISCResExemplar> exemplar_;
		const cISCPropertyHolder* properties_ = nullptr;
	};
}
