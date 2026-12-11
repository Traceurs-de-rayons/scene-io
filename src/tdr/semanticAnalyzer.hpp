#pragma once

#include "tdr/parser.hpp"
#include "tdr/error.hpp"
#include "tdr/SceneSchema.hpp"

#include <charconv>
#include <type_traits>
#include "fast_float/fast_float.h"

namespace sceneIO::tdr {

template <typename T>
bool isValidValue(const std::string& s, T& value)
{
	static_assert(std::is_arithmetic_v<T>, "T must be arithmetic");
	
	if (s.empty()) return false;

	const char* first = s.data();
	const char* last  = s.data() + s.size();

	// libc++ (macOS) has no std::from_chars for floating point types
	if constexpr (std::is_floating_point_v<T>)
	{
		auto [ptr, ec] = fast_float::from_chars(first, last, value);
		return ec == std::errc() && ptr == last;
	}
	else
	{
		auto [ptr, ec] = std::from_chars(first, last, value);
		return ec == std::errc() && ptr == last;
	}
}

TagSchema buildEffectiveSchema(const TagSchema& base, const Node& node);

void semanticAnalyzer(Node& ast, SceneSchema& sceneSchema, ErrorCollector& errors, const std::string& filePath = "");

}