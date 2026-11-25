#pragma once

#include <cstdint>
#include <cstddef>
#include <cmath>

#include <vector>
#include <string_view>
#include <string>

namespace GX
{
	using u8 = ::std::uint8_t;
	using u16 = ::std::uint16_t;
	using u32 = ::std::uint32_t;
	using u64 = ::std::uint64_t;

	using s8 = ::std::int8_t;
	using s16 = ::std::int16_t;
	using s32 = ::std::int32_t;
	using s64 = ::std::int64_t;

	using f32 = ::std::float_t;
	using f64 = ::std::double_t;

	template <typename T>
	using Vector = ::std::vector<T>;

	using String = ::std::string;
	using StringView = ::std::string_view;
}