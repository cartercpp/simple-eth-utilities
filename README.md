# simple-eth-utilities

C++20 utilities for Ethereum protocol primitives. Most of the library is `constexpr` — Keccak-256, RLP encoding, address derivation, and unit conversion all evaluate at compile time when the inputs are known.

## What's in it

**Keccak-256**
A full from-scratch implementation of Ethereum's hash function as a single `constexpr` template function. The Keccak-f[1600] permutation is built out of five lambdas — `theta`, `rho`, `pi`, `chi`, `iota` — running 24 rounds over a 5×5 lane state of `std::uint64_t`. The padding byte is `0x01`, the Ethereum/Keccak variant, not the `0x06` of finalized NIST SHA-3 — a difference that breaks most off-the-shelf SHA-3 libraries when used against Ethereum data.

**RLP encoding**
- `rlp_encode_bytes` for fixed-size arrays — `constexpr` template that picks the right prefix-length encoding (`0x80` / `0xb7+L` / etc.) at compile time
- `rlp_encode_bytes` and `rlp_encode_list` runtime overloads for `std::vector`

**Addresses and keys**
- `to_public_key(const char(&)[129])` — parses a 128-char hex string into a 64-byte public key
- `to_eth_address(public_key)` — last 20 bytes of `keccak256(public_key)`
- `to_sender_address(const char(&)[41])` — parses a 40-char hex address
- `legacy_create_contract` — pre-EIP-1014 contract address derivation

**ENS**
- `namehash(std::string_view)` — recursive name-hash construction for ENS

**Units**
- `enum class UNIT` (WEI, KWEI, MWEI, GWEI, MICRO_ETHER, MILLI_ETHER, ETHER)
- `constexpr convert_to(std::pair<double, UNIT>, UNIT)` — unit conversion

**Bit/byte primitives**
A set of `constexpr` helpers used throughout the library: `rotl`, `get_bit`, `get_byte`, `to_bytes`, `concat_as_little_endian`, `reverse_endian`, `base64_encode`.

## Build

```bash
g++ -std=c++20 -O2 main.cpp eth.cpp -o eth
./eth
```
