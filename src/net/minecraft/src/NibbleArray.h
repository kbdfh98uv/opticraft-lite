#pragma once

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

#include "java/Type.h"
#include "platform/PlatformConfig.h"

// Packed nibble layouts remain byte-for-byte compatible with Beta and Anvil.
// On legacy PC, uniform zero/full 2048-byte section planes need no private
// allocation. A differing write materializes a private copy; const access never
// mutates the object (including during save or asynchronous chunk reads).
class NibbleArray
{
public:
    explicit NibbleArray(int_t size) : NibbleArray(size, 4) {}
    explicit NibbleArray(std::vector<byte_t> bytes) : NibbleArray(std::move(bytes), 4) {}

    NibbleArray(int_t size, int_t depthBitsIn)
        : depthBits(depthBitsIn), depthBitsPlusFour(depthBitsIn + 4)
    {
        const auto n = static_cast<std::size_t>(size >> 1);
#if PLATFORM_PC_LEGACY
        if (n == sectionBytes) { uniform = 0; return; }
#endif
        data.assign(n, 0);
    }

    NibbleArray(std::vector<byte_t> bytes, int_t depthBitsIn)
        : data(std::move(bytes)), depthBits(depthBitsIn), depthBitsPlusFour(depthBitsIn + 4)
    {
        compact();
    }

    int_t getNibble(int_t i, int_t j, int_t k) const { return read(i << 11 | k << 7 | j); }
    void setNibble(int_t i, int_t j, int_t k, int_t value) { write(i << 11 | k << 7 | j, value); }
    int_t get(int_t x, int_t y, int_t z) const { return read(y << depthBitsPlusFour | z << depthBits | x); }
    void set(int_t x, int_t y, int_t z, int_t value) { write(y << depthBitsPlusFour | z << depthBits | x, value); }
    bool isValid() const { return true; }

    std::size_t packedSize() const { return uniform >= 0 ? sectionBytes : data.size(); }
    std::size_t allocatedBytes() const { return data.capacity() * sizeof(byte_t); }
    const std::vector<byte_t>& packedBytes() const
    {
        if (uniform == 0) { static const std::vector<byte_t> zero(sectionBytes, 0); return zero; }
        if (uniform == 15) { static const std::vector<byte_t> full(sectionBytes, static_cast<byte_t>(-1)); return full; }
        return data;
    }
    std::vector<byte_t>& mutableBytes() { materialize(); return data; }

    // No wire-format change. Avoid even a temporary allocation for uniform planes.
    void assignPacked(const byte_t* bytes, std::size_t n)
    {
#if PLATFORM_PC_LEGACY
        if (n == sectionBytes && (bytes[0] == 0 || bytes[0] == static_cast<byte_t>(-1)) &&
            std::all_of(bytes, bytes + n, [first=bytes[0]](byte_t b){ return b == first; }))
        {
            setUniform(bytes[0] == 0 ? 0 : 15); return;
        }
#endif
        // Reuse existing storage on repeated packet updates. memmove also
        // permits callers to assign from their own packed bytes.
        if (n == 0) data.clear();
        else if (n == data.size()) std::memmove(data.data(), bytes, n);
        else { std::vector<byte_t> replacement(bytes, bytes + n); data.swap(replacement); }
        uniform = -1;
    }

    void clearPacked()
    {
#if PLATFORM_PC_LEGACY
        if (packedSize() == sectionBytes) { setUniform(0); return; }
#endif
        std::fill(data.begin(), data.end(), static_cast<byte_t>(0));
    }

    // Only call once bulk writers have stopped using mutableBytes references.
    void compact()
    {
#if PLATFORM_PC_LEGACY
        if (uniform < 0 && data.size() == sectionBytes &&
            (data.front() == 0 || data.front() == static_cast<byte_t>(-1)) &&
            std::all_of(data.begin(), data.end(), [first=data.front()](byte_t b){ return b == first; }))
            setUniform(data.front() == 0 ? 0 : 15);
#endif
    }

private:
    static constexpr std::size_t sectionBytes = 2048;
    std::vector<byte_t> data;
    int_t depthBits;
    int_t depthBitsPlusFour;
    int uniform = -1; // -1: allocated; 0 or 15: implicit nibble value

    void setUniform(int value) { std::vector<byte_t>().swap(data); uniform = value; }
    void materialize()
    {
        if (uniform < 0) return;
        data.assign(sectionBytes, static_cast<byte_t>(uniform == 0 ? 0 : -1));
        uniform = -1;
    }
    int_t read(int_t index) const
    {
        if (uniform >= 0) return uniform;
        const auto b = static_cast<ubyte_t>(data[static_cast<std::size_t>(index >> 1)]);
        return (b >> ((index & 1) * 4)) & 15;
    }
    void write(int_t index, int_t value)
    {
        value &= 15;
        if (uniform >= 0 && value == uniform) return;
        materialize();
        auto& b = data[static_cast<std::size_t>(index >> 1)];
        const int shift = (index & 1) * 4;
        b = static_cast<byte_t>((static_cast<ubyte_t>(b) & ~(15 << shift)) | (value << shift));
    }
};
