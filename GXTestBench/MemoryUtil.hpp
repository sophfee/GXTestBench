#pragma once

namespace GX
{
	template<typename T>
	constexpr T AlignedSize(T value, T alignment)
	{
		return (((value + (alignment - 1)) / alignment) * alignment);
	}
}