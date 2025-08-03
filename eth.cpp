#include "eth.hpp"
#include <string_view>
#include <array>
#include <vector>
#include <concepts>
#include <cstdint>
#include <cstddef>

std::vector<std::uint8_t> eth::rlp_encode_bytes(const std::vector<std::uint8_t>& bytes) noexcept
{
	const std::size_t ArraySize = bytes.size();

	if (ArraySize == 0)
		return std::vector<std::uint8_t>{0x80};
	else if (ArraySize == 1)
	{
		std::vector<std::uint8_t> output{ bytes[0] };

		if (bytes[0] > 0x7f)
			output.insert(output.begin(), 0x81);

		return output;
	}
	else if (ArraySize <= 55)
	{
		std::vector<std::uint8_t> output(ArraySize + 1, 0);
		output[0] = static_cast<std::uint8_t>(0x80 + ArraySize);

		for (std::size_t i = 0; i < ArraySize; ++i)
			output[i + 1] = bytes[i];

		return output;
	}
	else
	{
		const std::size_t LL = [ArraySize]() {
			if (ArraySize <= 0xffULL)
				return 1;
			else if (ArraySize <= 0xffffULL)
				return 2;
			else if (ArraySize <= 0xffffffULL)
				return 3;
			else if (ArraySize <= 0xffffffffULL)
				return 4;
			else if (ArraySize <= 0xffffffffffULL)
				return 5;
			else if (ArraySize <= 0xffffffffffffULL)
				return 6;
			else if (ArraySize <= 0xffffffffffffffULL)
				return 7;
			else
				return 8;
		}();

		const std::size_t OutputSize = 1 + LL + ArraySize;
		std::vector<std::uint8_t> output(OutputSize, 0);

		output[0] = static_cast<std::uint8_t>(0xb7 + LL);

		for (std::size_t i = 0; i < LL; ++i)
			output[i + 1] = get_byte(ArraySize, static_cast<int>(sizeof(ArraySize) - (LL - i)));

		for (std::size_t i = 0; i < ArraySize; ++i)
			output[LL + i + 1] = bytes[i];

		return output;
	}
}

std::vector<std::uint8_t> eth::rlp_encode_list(const std::vector<std::vector<std::uint8_t>>& list) noexcept
{
	std::vector<std::uint8_t> encodedItems;

	for (const auto& bytes : list)
	{
		const std::vector<std::uint8_t> encoding = rlp_encode_bytes(bytes);
		encodedItems.insert(encodedItems.end(), encoding.begin(), encoding.end());
	}

	const std::size_t encodedSize = encodedItems.size();

	if (encodedSize < 55)
		encodedItems.emplace(encodedItems.begin(),
			static_cast<std::uint8_t>(0xc0 + encodedSize));
	else
	{
		const int LL = [encodedSize]() {
			if (encodedSize < 0xffULL)
				return 1;
			else if (encodedSize < 0xffffULL)
				return 2;
			else if (encodedSize < 0xffffffULL)
				return 3;
			else if (encodedSize < 0xffffffffULL)
				return 4;
			else if (encodedSize < 0xffffffffffULL)
				return 5;
			else if (encodedSize < 0xffffffffffffULL)
				return 6;
			else if (encodedSize < 0xffffffffffffffULL)
				return 7;
			else
				return 8;
		}();

		encodedItems.emplace(encodedItems.begin(),
			static_cast<std::uint8_t>(0xf7 + LL));

		std::vector<std::uint8_t> temp(LL, 0);

		for (int i = 0; i < LL; ++i)
			temp[i] = get_byte(encodedItems.size(), sizeof(encodedSize) - (LL - i));

		encodedItems.insert(encodedItems.begin() + 1, temp.begin(), temp.end());
	}

	return encodedItems;
}

std::array<std::uint64_t, 4> eth::keccak256_hash_bytes(
	const std::vector<std::uint8_t>& bytes) noexcept
{
	const std::size_t ArraySize = bytes.size();
	const std::size_t BinarySize = ArraySize * 8;

	const std::size_t pBinarySize = [BinarySize]() {
		const std::size_t rate = 1088;
		const std::size_t totalBits = BinarySize + 2;
		const std::size_t remainder = totalBits % rate;
		const std::size_t padding = (remainder == 0) ? 0 : (rate - remainder);
		return totalBits + padding;
	}();

	std::vector<std::uint8_t> preprocessedBytes(pBinarySize / 8, 0);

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

std::array<std::uint64_t, 4> eth::namehash(std::string_view name) noexcept
{
	if (name.empty())
		return std::array<std::uint64_t, 4>{};

	const std::size_t dotIndex = name.find('.');
	const std::string_view
		label = (dotIndex == std::string_view::npos) ? name : name.substr(0, dotIndex),
		remainder = (dotIndex == std::string_view::npos) ? "" : name.substr(dotIndex + 1);

	const auto remainderHash = namehash(remainder);

	std::vector<std::uint8_t> labelBytes(label.size(), 0);
	for (std::size_t i = 0; i < label.size(); ++i)
		labelBytes[i] = static_cast<std::uint8_t>(label[i]);

	const auto labelHash = keccak256_hash_bytes(labelBytes);

	std::array<std::uint64_t, 8> combinedHashes{};

	for (std::size_t i = 0; i < 4; ++i)
		combinedHashes[i] = remainderHash[i];

	for (std::size_t i = 0; i < 4; ++i)
		combinedHashes[4 + i] = labelHash[i];

	return keccak256_hash_bytes(to_bytes(combinedHashes));
}

template <std::unsigned_integral numType, std::size_t ArraySize>
std::vector<numType> arr_to_vector(const std::array<numType, ArraySize>& arr) noexcept
{
	std::vector<numType> vec(ArraySize, 0);

	for (std::size_t i = 0; i < ArraySize; ++i)
		vec[i] = arr[i];

	return vec;
}

static std::vector<std::uint8_t> num_to_vector(std::uint64_t num) noexcept
{
	if (num < 0xffULL)
		return std::vector<std::uint8_t>{
			eth::get_byte(num, 7)
		};
	else if (num < 0xffffULL)
		return std::vector<std::uint8_t>{
			eth::get_byte(num, 6),
			eth::get_byte(num, 7)
		};
	else if (num < 0xffffffULL)
		return std::vector<std::uint8_t>{
			eth::get_byte(num, 5),
			eth::get_byte(num, 6),
			eth::get_byte(num, 7)
		};
	else if (num < 0xffffffffULL)
		return std::vector<std::uint8_t>{
			eth::get_byte(num, 4),
			eth::get_byte(num, 5),
			eth::get_byte(num, 6),
			eth::get_byte(num, 7)
		};
	else if (num < 0xffffffffffULL)
		return std::vector<std::uint8_t>{
			eth::get_byte(num, 3),
			eth::get_byte(num, 4),
			eth::get_byte(num, 5),
			eth::get_byte(num, 6),
			eth::get_byte(num, 7)
		};
	else if (num < 0xffffffffffffULL)
		return std::vector<std::uint8_t>{
			eth::get_byte(num, 2),
			eth::get_byte(num, 3),
			eth::get_byte(num, 4),
			eth::get_byte(num, 5),
			eth::get_byte(num, 6),
			eth::get_byte(num, 7)
		};
	else if (num < 0xffffffffffffffULL)
		return std::vector<std::uint8_t>{
			eth::get_byte(num, 1),
			eth::get_byte(num, 2),
			eth::get_byte(num, 3),
			eth::get_byte(num, 4),
			eth::get_byte(num, 5),
			eth::get_byte(num, 6),
			eth::get_byte(num, 7)
		};

	return std::vector<std::uint8_t>{
			eth::get_byte(num, 0),
			eth::get_byte(num, 1),
			eth::get_byte(num, 2),
			eth::get_byte(num, 3),
			eth::get_byte(num, 4),
			eth::get_byte(num, 5),
			eth::get_byte(num, 6),
			eth::get_byte(num, 7)
		};
}

std::array<std::uint8_t, 20> eth::legacy_create_contract(
	const std::array<std::uint8_t, 20>& senderAddress,
	std::uint64_t senderNonce) noexcept
{
	const std::vector<std::vector<std::uint8_t>> list{
		arr_to_vector(senderAddress),
		num_to_vector(senderNonce)
	};

	const auto hash = keccak256_hash_bytes(
		rlp_encode_list(list)
	);

	std::array<std::uint8_t, 20> output{};

	for (std::size_t i = 0; i < 20; ++i)
		output[i] = get_byte(hash, 12 + i);

	return output;
}