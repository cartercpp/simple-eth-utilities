#pragma once

#include <string_view>
#include <stdexcept>
#include <array>
#include <utility>
#include <vector>
#include <concepts>
#include <cstdint>
#include <cstddef>

namespace eth
{
	//-----------------------------------------------------------------------------
	template <std::unsigned_integral numType>
	constexpr numType rotl(numType num, int count) noexcept
	{
		constexpr int numTypeBits = sizeof(numType) * 8;
		count %= numTypeBits;
		return (num << count) | (num >> (numTypeBits - count));
	}

	template <std::unsigned_integral numType>
	constexpr bool get_bit(numType num, int bitIndex)
	{
		constexpr int numTypeBits = sizeof(numType) * 8;

		if ((bitIndex < 0) || (bitIndex >= numTypeBits))
			throw std::out_of_range{ "Out of bounds" };

		numType intValue = 1;
		intValue <<= numTypeBits - bitIndex - 1;

		return (num & intValue) != 0;
	}

	template <std::unsigned_integral numType, std::size_t ArraySize>
	constexpr bool get_bit(const std::array<numType, ArraySize>& numbers, std::size_t bitIndex)
	{
		constexpr std::size_t numTypeBits = sizeof(numType) * 8;
		constexpr std::size_t BinarySize = ArraySize * numTypeBits;

		if (bitIndex >= BinarySize)
			throw std::out_of_range{ "Out of bounds" };

		numType intValue = 1;
		intValue <<= numTypeBits - (bitIndex % numTypeBits) - 1;

		return (numbers[bitIndex / numTypeBits] & intValue) != 0;
	}

	template <std::unsigned_integral numType>
	constexpr std::uint8_t get_byte(numType num, int byteIndex)
	{
		if ((byteIndex < 0) || (byteIndex >= sizeof(numType)))
			throw std::out_of_range{ "Out of bounds" };

		return static_cast<std::uint8_t>(num >> ((sizeof(numType) - byteIndex - 1) * 8));
	}

	template <std::unsigned_integral numType, std::size_t ArraySize>
	constexpr std::uint8_t get_byte(const std::array<numType, ArraySize>& numbers,
		std::size_t byteIndex)
	{
		constexpr int numTypeBits = sizeof(numType) * 8;
		constexpr std::size_t ByteSize = numTypeBits * ArraySize;

		if (byteIndex >= ByteSize)
			throw std::out_of_range{ "Out of bounds" };

		const numType num = numbers[byteIndex / sizeof(numType)];
		return get_byte(num, byteIndex % sizeof(numType));
	}

	template <std::unsigned_integral numType, std::size_t ArraySize>
	constexpr auto to_bytes(const std::array<numType, ArraySize>& numbers) noexcept
	{
		constexpr std::size_t ByteSize = sizeof(numType) * ArraySize;
		std::array<std::uint8_t, ByteSize> bytes{};

		for (std::size_t i = 0; i < ByteSize; ++i)
			bytes[i] = get_byte(numbers, i);

		return bytes;
	}

	constexpr std::uint64_t concat_as_little_endian(std::uint8_t byte1, std::uint8_t byte2,
		std::uint8_t byte3, std::uint8_t byte4, std::uint8_t byte5, std::uint8_t byte6,
		std::uint8_t byte7, std::uint8_t byte8) noexcept
	{
		return
			(static_cast<std::uint64_t>(byte8) << 56)
			| (static_cast<std::uint64_t>(byte7) << 48)
			| (static_cast<std::uint64_t>(byte6) << 40)
			| (static_cast<std::uint64_t>(byte5) << 32)
			| (static_cast<std::uint64_t>(byte4) << 24)
			| (static_cast<std::uint64_t>(byte3) << 16)
			| (static_cast<std::uint64_t>(byte2) << 8)
			| byte1;
	}

	constexpr std::uint64_t reverse_endian(std::uint64_t num) noexcept
	{
		return
			(static_cast<std::uint64_t>(get_byte(num, 7)) << 56)
			| (static_cast<std::uint64_t>(get_byte(num, 6)) << 48)
			| (static_cast<std::uint64_t>(get_byte(num, 5)) << 40)
			| (static_cast<std::uint64_t>(get_byte(num, 4)) << 32)
			| (static_cast<std::uint64_t>(get_byte(num, 3)) << 24)
			| (static_cast<std::uint64_t>(get_byte(num, 2)) << 16)
			| (static_cast<std::uint64_t>(get_byte(num, 1)) << 8)
			| get_byte(num, 0);
	}

	constexpr int hex_char_to_value(char hexChar)
	{
		if ((hexChar >= '0') && (hexChar <= '9'))
			return hexChar - '0';
		else if ((hexChar >= 'a') && (hexChar <= 'f'))
			return 10 + (hexChar - 'a');
		else if ((hexChar >= 'A') && (hexChar <= 'F'))
			return 10 + (hexChar - 'A');
		else
			throw std::invalid_argument{ "Valid hexadecimal characters: 0-9/a-f" };
	}
	//-----------------------------------------------------------------------------
	template <std::size_t ArraySize>
	constexpr auto base64_encode(const std::array<std::uint8_t, ArraySize>& bytes) noexcept
	{
		constexpr const char alphabet[]
			= "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

		constexpr std::size_t BinarySize = ArraySize * 8;
		constexpr std::size_t OutputSize = ((ArraySize + 2) / 3) * 4;

		std::array<char, OutputSize + 1> output{};

		for (std::size_t writeIndex = 0; writeIndex < OutputSize; ++writeIndex)
		{
			const std::size_t bitIndex = writeIndex * 6;

			if (bitIndex < BinarySize)
			{
				const bool
					bit1 = get_bit(bytes, bitIndex),
					bit2 = (bitIndex + 1 < BinarySize) ? get_bit(bytes, bitIndex + 1) : false,
					bit3 = (bitIndex + 2 < BinarySize) ? get_bit(bytes, bitIndex + 2) : false,
					bit4 = (bitIndex + 3 < BinarySize) ? get_bit(bytes, bitIndex + 3) : false,
					bit5 = (bitIndex + 4 < BinarySize) ? get_bit(bytes, bitIndex + 4) : false,
					bit6 = (bitIndex + 5 < BinarySize) ? get_bit(bytes, bitIndex + 5) : false;

				const int alphabetIndex
					= bit1 * 32 + bit2 * 16 + bit3 * 8 + bit4 * 4 + bit5 * 2 + bit6;

				output[writeIndex] = alphabet[alphabetIndex];
			}
			else
				output[writeIndex] = '=';
		}

		output[OutputSize] = '\0';
		return output;
	}
	
	template <std::size_t ArraySize>
	constexpr auto rlp_encode_bytes(const std::array<std::uint8_t, ArraySize>& bytes) noexcept
	{
		if constexpr (ArraySize == 0)
			return std::array<std::uint8_t, 1>{0x80};
		else if constexpr (ArraySize == 1)
		{
			std::vector<std::uint8_t> output{ bytes[0] };

			if (bytes[0] > 0x7f)
				output.emplace(output.begin(), 0x81);

			return output;
		}
		else if constexpr (ArraySize <= 55)
		{
			std::array<std::uint8_t, ArraySize + 1> output{};
			output[0] = static_cast<std::uint8_t>(0x80 + ArraySize);

			for (std::size_t i = 0; i < ArraySize; ++i)
				output[i + 1] = bytes[i];

			return output;
		}
		else
		{
			constexpr int LL = []() constexpr {
				if constexpr (ArraySize <= 0xffULL)
					return 1;
				else if constexpr (ArraySize <= 0xffffULL)
					return 2;
				else if constexpr (ArraySize <= 0xffffffULL)
					return 3;
				else if constexpr (ArraySize <= 0xffffffffULL)
					return 4;
				else if constexpr (ArraySize <= 0xffffffffffULL)
					return 5;
				else if constexpr (ArraySize <= 0xffffffffffffULL)
					return 6;
				else if constexpr (ArraySize <= 0xffffffffffffffULL)
					return 7;
				else
					return 8;
			}();

			constexpr std::size_t OutputSize = 1 + LL + ArraySize;
			std::array<std::uint8_t, OutputSize> output{};

			output[0] = 0xb7 + LL;
			
			for (int i = 0; i < LL; ++i)
				output[i + 1] = get_byte(ArraySize, sizeof(ArraySize) - (LL - i));

			for (std::size_t i = 0; i < ArraySize; ++i)
				output[LL + i + 1] = bytes[i];

			return output;
		}
	}

	std::vector<std::uint8_t> rlp_encode_bytes(const std::vector<std::uint8_t>&) noexcept;

	std::vector<std::uint8_t> rlp_encode_list(const std::vector<std::vector<std::uint8_t>>&) noexcept;

	template <std::size_t ArraySize>
	constexpr auto keccak256_hash_bytes(const std::array<std::uint8_t, ArraySize>& bytes) noexcept
	{
		constexpr std::size_t BinarySize = ArraySize * 8;

		constexpr std::size_t pBinarySize = []() constexpr {
			constexpr std::size_t rate = 1088;
			constexpr std::size_t totalBits = BinarySize + 2;
			constexpr std::size_t remainder = totalBits % rate;
			constexpr std::size_t padding = (remainder == 0) ? 0 : (rate - remainder);
			return totalBits + padding;
		}();

		std::array<std::uint8_t, pBinarySize / 8> preprocessedBytes{};

		for (std::size_t i = 0; i < ArraySize; ++i)
			preprocessedBytes[i] = bytes[i];

		preprocessedBytes[ArraySize] = 0x01;
		preprocessedBytes[preprocessedBytes.size() - 1] |= 0x80;

		std::uint64_t S[5][5]{};

		auto theta = [&]() -> void {
			std::array<std::uint64_t, 5> C{}, D{};

			for (int x = 0; x < 5; ++x)
				C[x] = S[x][0] ^ S[x][1] ^ S[x][2] ^ S[x][3] ^ S[x][4];

			D[0] = C[4] ^ rotl(C[1], 1);
			for (std::size_t x = 1; x < 5; ++x)
				D[x] = C[x - 1] ^ rotl(C[(x + 1) % 5], 1);

			for (int x = 0; x < 5; ++x)
				for (int y = 0; y < 5; ++y)
					S[x][y] ^= D[x];
		};

		auto rho = [&]() -> void {
			constexpr auto rhoOffsets = []() constexpr {
				std::array<std::array<int, 5>, 5> r{};

				int x = 1,
					y = 0;

				r[0][0] = 0;

				for (int t = 0; t < 24; ++t)
				{
					r[x][y] = ((t + 1) * (t + 2) / 2) % 64;
					const int newX = y;
					const int newY = (2 * x + 3 * y) % 5;
					x = newX;
					y = newY;
				}

				return r;
			}();

			for (int x = 0; x < 5; ++x)
				for (int y = 0; y < 5; ++y)
					S[x][y] = rotl(S[x][y], rhoOffsets[x][y]);
		};

		auto pi = [&]() -> void {
			std::uint64_t sPrime[5][5]{};

			for (int x = 0; x < 5; ++x)
				for (int y = 0; y < 5; ++y)
					sPrime[y][(2 * x + 3 * y) % 5] = S[x][y];

			for (int x = 0; x < 5; ++x)
				for (int y = 0; y < 5; ++y)
					S[x][y] = sPrime[x][y];
		};

		auto chi = [&]() -> void {
			std::uint64_t sPrime[5][5]{};

			for (int x = 0; x < 5; ++x)
				for (int y = 0; y < 5; ++y)
					sPrime[x][y] = S[x][y] ^ (~S[(x + 1) % 5][y]) & S[(x + 2) % 5][y];

			for (int x = 0; x < 5; ++x)
				for (int y = 0; y < 5; ++y)
					S[x][y] = sPrime[x][y];
			};

		auto iota = [&](int round) -> void {
			constexpr std::array<std::uint64_t, 24> RC{
				0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL,
				0x8000000080008000ULL, 0x000000000000808bULL, 0x0000000080000001ULL,
				0x8000000080008081ULL, 0x8000000000008009ULL, 0x000000000000008aULL,
				0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
				0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL,
				0x8000000000008003ULL, 0x8000000000008002ULL, 0x8000000000000080ULL,
				0x000000000000800aULL, 0x800000008000000aULL, 0x8000000080008081ULL,
				0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL
			};

			S[0][0] ^= RC[round];
		};

		for (std::size_t pIndex = 0; pIndex < pBinarySize; pIndex += 1088)
		{
			const std::size_t offset = pIndex / 8;
			std::array<std::uint64_t, 17> W{};

			for (std::size_t i = 0; i < 17; ++i)
				W[i] = concat_as_little_endian(
					preprocessedBytes[offset + i * 8],
					preprocessedBytes[offset + i * 8 + 1],
					preprocessedBytes[offset + i * 8 + 2],
					preprocessedBytes[offset + i * 8 + 3],
					preprocessedBytes[offset + i * 8 + 4],
					preprocessedBytes[offset + i * 8 + 5],
					preprocessedBytes[offset + i * 8 + 6],
					preprocessedBytes[offset + i * 8 + 7]
				);

			for (std::size_t i = 0; i < 17; ++i)
				S[i % 5][i / 5] ^= W[i];

			for (int round = 0; round < 24; ++round)
			{
				theta();
				rho();
				pi();
				chi();
				iota(round);
			}
		}

		std::array<std::uint64_t, 4> output{};

		output[0] = reverse_endian(S[0][0]);
		output[1] = reverse_endian(S[1][0]);
		output[2] = reverse_endian(S[2][0]);
		output[3] = reverse_endian(S[3][0]);

		return output;
	}

	std::array<std::uint64_t, 4> keccak256_hash_bytes(const std::vector<std::uint8_t>&) noexcept;

	std::array<std::uint64_t, 4> namehash(std::string_view) noexcept;

	constexpr auto to_public_key(const char(&hexStr)[129])
	{
		std::array<std::uint8_t, 64> output{};

		for (int i = 0; i < 128; i += 2)
		{
			const char
				hexChar1 = hexStr[i],
				hexChar2 = hexStr[i + 1];

			const int
				nibbleValue1 = hex_char_to_value(hexChar1),
				nibbleValue2 = hex_char_to_value(hexChar2);

			output[i / 2] = static_cast<std::uint8_t>((nibbleValue1 << 4) | nibbleValue2);
		}

		return output;
	}

	constexpr std::array<std::uint8_t, 20> to_eth_address(
		const std::array<std::uint8_t, 64>& publicKey) noexcept
	{
		const auto hash = keccak256_hash_bytes(publicKey);
		std::array<std::uint8_t, 20> address{};

		for (std::size_t i = 0; i < 20; ++i)
			address[i] = get_byte(hash, 12 + i);

		return address;
	}

	constexpr auto to_sender_address(const char(&hexStr)[41]) noexcept
	{
		std::array<std::uint8_t, 20> senderAddress{};

		for (int index = 0; index < 40; index += 2)
		{
			const char
				hexChar1 = hexStr[index],
				hexChar2 = hexStr[index + 1];

			const int
				nibbleValue1 = hex_char_to_value(hexChar1),
				nibbleValue2 = hex_char_to_value(hexChar2);

			senderAddress[index / 2] = static_cast<std::uint8_t>(
				(nibbleValue1 << 4) | nibbleValue2
			);
		}

		return senderAddress;
	}

	std::array<std::uint8_t, 20> legacy_create_contract(
		const std::array<std::uint8_t, 20>&, std::uint64_t) noexcept;

	//-----------------------------------------------------------------------------
	enum class UNIT {
		WEI, KWEI, MWEI, GWEI, MICRO_ETHER, MILLI_ETHER, ETHER
	};

	constexpr double convert_to(std::pair<double, UNIT> from, UNIT toUnit) noexcept
	{
		constexpr std::array<double, 7> amountsInWei{
			1.0,
			1'000.0,
			1'000'000.0,
			1'000'000'000.0,
			1'000'000'000'000.0,
			1'000'000'000'000'000.0,
			1'000'000'000'000'000'000.0
		};

		const auto [fromAmount, fromUnit] = from;

		return (fromAmount * amountsInWei[static_cast<int>(fromUnit)])
			/ amountsInWei[static_cast<int>(toUnit)];
	}
}