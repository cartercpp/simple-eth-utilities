#include <iostream>
#include <concepts>
#include <cstddef>
#include "eth.hpp"

template <std::size_t Size>
constexpr auto to_bytes(const char(&str)[Size]) noexcept
{
	constexpr std::size_t RealSize = Size - 1;
	std::array<std::uint8_t, RealSize> bytes{};

	for (std::size_t i = 0; i < RealSize; ++i)
		bytes[i] = static_cast<std::uint8_t>(str[i]);

	return bytes;
}

template <std::unsigned_integral numType, std::size_t ArraySize>
void display_as_hex(const std::array<numType, ArraySize>& arr) noexcept
{
	constexpr int numTypeBits = sizeof(numType) * 8;

	std::cout << "0x";
	for (const numType num : arr)
	{
		numType intValue = 1;
		intValue <<= numTypeBits - 1;

		for (int i = 0; i < numTypeBits; i += 4)
		{
			int nibbleValue = 0;

			nibbleValue += ((num & intValue) != 0) * 8;
			intValue >>= 1;

			nibbleValue += ((num & intValue) != 0) * 4;
			intValue >>= 1;

			nibbleValue += ((num & intValue) != 0) * 2;
			intValue >>= 1;

			nibbleValue += ((num & intValue) != 0) * 1;
			intValue >>= 1;

			if (nibbleValue < 10)
				std::cout << char('0' + nibbleValue);
			else
				std::cout << char('a' + (nibbleValue - 10));
		}
	}
}

int main()
{
	const auto pubKey
		= eth::to_public_key(
			"04a34bfa3a66f02a65c8752d7780e3e3178b43cbd6f882a8274cbf4890c5b7b2"
			"cc75010db1bb8827fcd174a7e7c9cc4c2d1a9c0e7d1f0ff64db116bfb4f88fae"
		);

	const auto address
		= eth::to_eth_address(pubKey);

	display_as_hex(address);
	std::cin.get();

	return 0;
}