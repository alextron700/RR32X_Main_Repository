#include "ObjectFile.h"
#include <iostream>
#include <istream>
#include <ostream>
#include <fstream>
#include <iosfwd>
bool ObjectFile::serialize(const ObjectFile::Object& obj, const std::string& filename)
{
    std::ofstream out(filename, std::ios::binary);
    if (!out)
        return false;
    out.write(magic, sizeof(magic));

    if (!writeU32(out, obj.formatVersion) || !writeU32(out,obj.architectureId) || !writeU32(out,obj.architectureRevision) || !writeU64(out, obj.entryPoint)
        )
    {
        return false;
    }
    if (!writeU64(out, obj.image.size()))
    {
        return false;
    }
    if (!obj.image.empty())
    {
        out.write(reinterpret_cast<const char*>(obj.image.data()),
            static_cast<std::streamsize>(obj.image.size()));
        if (!out)
            return false;
    }
    if (!writeU32(out, static_cast<uint32_t>(obj.defines.size())))
        return false;

    for (const auto& [name, value] : obj.defines)
    {
        if (!writeString(out, name) ||
            !writeU32(out, value))
            return false;
    }

    out.flush();

    return static_cast<bool>(out);
   
}
bool ObjectFile::deserialize(const std::string& filename, ObjectFile::Object& obj)
{
    std::ifstream in(filename, std::ios::binary);
    if (!in)
    {
        return false;
    }
    char fileMagic[sizeof(magic)];
    in.read(fileMagic, sizeof(fileMagic));
    if (!in || std::memcmp(fileMagic, magic, sizeof(magic)) != 0)
    {
        return false;
    }
    Object temp;
    if (!readU32(in, temp.formatVersion) ||
        !readU32(in, temp.architectureId) ||
        !readU32(in, temp.architectureRevision) ||
        !readU64(in, temp.entryPoint))
        return false;

    // Image
    uint64_t imageSize;

    if (!readU64(in, imageSize))
        return false;

    if (imageSize > MAX_IMAGE_SIZE ||
        imageSize > std::numeric_limits<size_t>::max() ||
        imageSize > static_cast<uint64_t>(
            std::numeric_limits<std::streamsize>::max()))
        return false;

    temp.image.resize(static_cast<size_t>(imageSize));

    if (imageSize != 0)
    {
        in.read(
            reinterpret_cast<char*>(temp.image.data()),
            static_cast<std::streamsize>(imageSize)
        );

        if (!in)
            return false;
    }

    // Symbols
    uint32_t symbolCount;

    if (!readU32(in, symbolCount) ||
        symbolCount > MAX_ENTRIES)
        return false;

    for (uint32_t i = 0; i < symbolCount; ++i)
    {
        std::string name;
        uint64_t address;

        if (!readString(in, name) ||
            !readU64(in, address))
            return false;

        if (!temp.symbols.emplace(name, address).second)
            return false;
    }

    // Defines
    uint32_t defineCount;

    if (!readU32(in, defineCount) ||
        defineCount > MAX_ENTRIES)
        return false;

    for (uint32_t i = 0; i < defineCount; ++i)
    {
        std::string name;
        uint32_t value;

        if (!readString(in, name) ||
            !readU32(in, value))
            return false;

        if (!temp.defines.emplace(name, value).second)
            return false;
    }

    // Reject unexpected trailing data
    if (in.peek() != std::char_traits<char>::eof())
        return false;

    if (!in.eof())
        return false;

    // Validate before committing
    if (!validate(temp))
        return false;

    obj = std::move(temp);


// Currently supported format version
if (obj.formatVersion != 1)
return false;

// Image size
if (obj.image.size() > MAX_IMAGE_SIZE)
return false;

if (obj.image.size() >
    static_cast<size_t>(
        std::numeric_limits<std::streamsize>::max()))
    return false;

// Symbol count
if (obj.symbols.size() > MAX_ENTRIES)
return false;

// Define count
if (obj.defines.size() > MAX_ENTRIES)
return false;

// Symbol names
for (const auto& [name, address] : obj.symbols)
{
    if (name.size() > MAX_STRING_SIZE)
        return false;
}

// Define names
for (const auto& [name, value] : obj.defines)
{
    if (name.size() > MAX_STRING_SIZE)
        return false;
}

return true;
}
bool ObjectFile::writeU32(std::ostream& out, uint32_t value)
{
    for (int i = 3; i >= 0; --i)
        out.put(static_cast<char>(value >> (i * 8)));

    return true;
}

bool ObjectFile::readU32(std::istream& in, uint32_t& value)
{
    value = 0;

    for (int i = 3; i >= 0; --i)
    {
        int byte = in.get();

        if (byte == EOF)
            return false;

        value |= static_cast<uint32_t>(
            static_cast<unsigned char>(byte)
            ) << (i * 8);
    }

    return true;
}
bool ObjectFile::writeU64(std::ostream& out, uint64_t value)
{
    return ObjectFile::writeU32(out, static_cast<uint32_t>(value >> 32)) &&
        ObjectFile::writeU32(out, static_cast<uint32_t>(value));
}
bool ObjectFile::readU64(std::istream& in, uint64_t& value)
{
    uint32_t upper, lower;

    if (!ObjectFile::readU32(in, upper) || !ObjectFile::readU32(in, lower))
        return false;

    value = (static_cast<uint64_t>(upper) << 32) | lower;
    return true;
}
bool ObjectFile::writeString(std::ostream& out, const std::string& value)
{
    if (value.size() > MAX_STRING_SIZE)
        return false;

    if (!ObjectFile::writeU32(
        out, static_cast<uint32_t>(value.size())))
        return false;

    if (!value.empty())
        out.write(value.data(),
            static_cast<std::streamsize>(value.size()));

    return static_cast<bool>(out);
}

bool ObjectFile::readString(std::istream& in, std::string& value)
{
    uint32_t length;

    if (!ObjectFile::readU32(in, length))
        return false;

    if (length > MAX_STRING_SIZE)
        return false;

    value.resize(length);

    if (length != 0)
        in.read(value.data(), length);

    return static_cast<bool>(in);
}
bool ObjectFile::validate(const ObjectFile::Object& obj)
{
    if (obj.formatVersion != 1)
        return false;

    if (obj.image.size() > MAX_IMAGE_SIZE)
        return false;

    if (obj.symbols.size() > MAX_ENTRIES)
        return false;

    if (obj.defines.size() > MAX_ENTRIES)
        return false;

    for (const auto& [name, address] : obj.symbols)
    {
        if (name.size() > MAX_STRING_SIZE)
            return false;
    }

    for (const auto& [name, value] : obj.defines)
    {
        if (name.size() > MAX_STRING_SIZE)
            return false;
    }

    return true;
}