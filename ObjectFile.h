#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <array>
#include <iosfwd>
namespace ObjectFile
{
	constexpr char magic[] = { 'R','R','3','2' };
	constexpr uint32_t MAX_STRING_SIZE = 1024 * 1024;
	constexpr uint64_t MAX_IMAGE_SIZE = 256ull * 1024 * 1024;
	constexpr uint64_t MAX_ENTRIES = -1;


	struct Object
	{
		uint32_t formatVersion = 1;
		uint32_t architectureId = 1;
		uint32_t architectureRevision = 9;
		uint64_t entryPoint = 0;
		std::vector<unsigned char> image;
		std::map<std::string, uint64_t> symbols;
		std::map<std::string, uint32_t> defines;
	};
	bool serialize(const Object& obj, const std::string& filename);
	bool deserialize(const std::string& filename, Object& obj);
	bool validate(const Object& object);
	bool writeU32(std::ostream& out, uint32_t value);
	bool readU32(std::istream& in, uint32_t& value);
	bool readU64(std::istream& in, uint64_t& value);
	bool writeU64(std::ostream& out, uint64_t value);
	bool writeString(std::ostream& out, const std::string& value);
	bool readString(std::istream& in, std::string& value);

}