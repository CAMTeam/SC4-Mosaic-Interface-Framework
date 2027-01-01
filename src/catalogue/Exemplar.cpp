#include "catalogue/Exemplar.h"
#include "catalogue/CatalogueModel.h"

#include "cGZPersistResourceKey.h"
#include "cIGZPersistResourceManager.h"
#include "cIGZVariant.h"
#include "cISCProperty.h"
#include "cISCPropertyHolder.h"
#include "cRZBaseString.h"
#include "GZServPtrs.h"
#include "SCPropertyUtil.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

namespace
{
	constexpr uint32_t kExemplarName = 0x00000020;

	const cIGZVariant* ValueOf(const cISCPropertyHolder& properties, uint32_t id)
	{
		const cISCProperty* const property = properties.GetProperty(id);
		return property ? property->GetPropertyValue() : nullptr;
	}
}

Catalogue::Exemplar::Exemplar(const cGZPersistResourceKey& key)
{
	const cIGZPersistResourceManagerPtr resources;
	if (resources && resources->GetResource(key, GZIID_cISCResExemplar, exemplar_.AsPPVoid(), 0, nullptr) && exemplar_)
		properties_ = exemplar_->AsISCPropertyHolder();
}

bool Catalogue::Exemplar::Has(uint32_t property) const { return properties_->HasProperty(property); }

uint32_t Catalogue::Exemplar::Number(uint32_t property, uint32_t fallback) const
{
	uint32_t value = fallback;
	return SCPropertyUtil::GetPropertyValue(properties_, property, value) ? value : fallback;
}

std::vector<uint32_t> Catalogue::Exemplar::Numbers(uint32_t property) const
{
	const cIGZVariant* const value = ValueOf(*properties_, property);
	if (!value) return {};
	if (value->GetType() != cIGZVariant::Uint32Array)
	{
		uint32_t number = 0;
		return value->GetValUint32(number) ? std::vector<uint32_t>{ number } : std::vector<uint32_t>();
	}
	const uint32_t* const numbers = value->RefUint32();
	return numbers ? std::vector<uint32_t>(numbers, numbers + value->GetCount()) : std::vector<uint32_t>();
}

std::vector<uint8_t> Catalogue::Exemplar::Bytes(uint32_t property) const
{
	const cIGZVariant* const value = ValueOf(*properties_, property);
	if (!value || value->GetType() != cIGZVariant::Uint8Array) return {};
	const uint8_t* const bytes = value->RefUint8();
	return bytes ? std::vector<uint8_t>(bytes, bytes + value->GetCount()) : std::vector<uint8_t>();
}

std::vector<float> Catalogue::Exemplar::Decimals(uint32_t property) const
{
	const cIGZVariant* const value = ValueOf(*properties_, property);
	if (!value || value->GetType() != cIGZVariant::Float32Array) return {};
	const float* const numbers = value->RefFloat32();
	return numbers ? std::vector<float>(numbers, numbers + value->GetCount()) : std::vector<float>();
}

float Catalogue::Exemplar::Decimal(uint32_t property) const
{
	const std::vector<float> list = Decimals(property);
	if (!list.empty()) return list.front();
	float number = 0.0f;
	const cIGZVariant* const value = ValueOf(*properties_, property);
	return value && value->GetValFloat32(number) ? number : 0.0f;
}

bool Catalogue::Exemplar::Flag(uint32_t property) const
{
	bool value = false;
	return SCPropertyUtil::GetPropertyValue(properties_, property, value) && value;
}

std::string Catalogue::Exemplar::Text(uint32_t keyProperty, uint32_t textProperty) const
{
	StringResourceKey key;
	cRZAutoRefCount<cIGZString> localized;
	if (SCPropertyUtil::GetPropertyValue(properties_, keyProperty, key) &&
		StringResourceManager::GetLocalizedString(key, localized) && localized && localized->Strlen() > 0)
		return ToUtf8({ localized->ToChar(), localized->Strlen() });
	for (const uint32_t property : { textProperty, kExemplarName })
	{
		cRZBaseString text;
		if (SCPropertyUtil::GetPropertyValue(properties_, property, static_cast<cIGZString&>(text)) && text.Strlen() > 0)
			return ToUtf8({ text.ToChar(), text.Strlen() });
	}
	return {};
}
