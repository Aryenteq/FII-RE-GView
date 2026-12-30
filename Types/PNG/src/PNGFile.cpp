#include "png.hpp"

namespace GView::Type::PNG
{
const char* ColorTypeToString(uint8 colorType)
{
    switch (colorType) {
    case 0:
        return "Grayscale";
    case 2:
        return "RGB";
    case 3:
        return "Palette";
    case 4:
        return "Grayscale + Alpha";
    case 6:
        return "RGB + Alpha";
    default:
        return "Unknown";
    }
}

const char* InterlaceMethodToString(uint8 interlaceMethod)
{
    switch (interlaceMethod) {
    case 0:
        return "None";
    case 1:
        return "Adam7";
    default:
        return "Unknown";
    }
}

bool PNGFile::Update()
{
    ParseChunks();
    ParseHeader();
    return hasHeader;
}

// Stops at IEND or at the first chunk that does not fit in the file. Everything from chunksEnd on is not part of a chunk.
void PNGFile::ParseChunks()
{
    auto& data        = this->obj->GetData();
    const uint64 size = data.GetSize();
    chunksEnd         = sizeof(PNG_SIGNATURE);
    chunks.clear();

    while (chunksEnd + CHUNK_OVERHEAD <= size) {
        ChunkHeader raw;
        CHECKRET(data.Copy<ChunkHeader>(chunksEnd, raw), "Fail to read the chunk header at offset %llu", chunksEnd);

        Chunk chunk{};
        chunk.offset = chunksEnd;
        chunk.length = Endian::BigToNative(raw.length);
        chunk.type   = std::string(raw.type, sizeof(raw.type));
        for (char& c : chunk.type) { // a malformed file can contain any bytes here
            const bool isLetter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            if (!isLetter) {
                c = '?';
            }
        }

        if (chunk.GetTotalSize() > size - chunksEnd) {
            return;
        }

        uint32 crc;
        CHECKRET(data.Copy<uint32>(chunk.GetDataOffset() + chunk.length, crc), "Fail to read the CRC of the chunk at offset %llu", chunksEnd);
        chunk.crc = Endian::BigToNative(crc);
        CHECKRET(ComputeCrc(chunk, chunk.computedCrc), "Fail to compute the CRC of the chunk at offset %llu", chunksEnd);

        chunks.push_back(chunk);
        chunksEnd += chunk.GetTotalSize();

        if (chunk.type == "IEND") {
            return;
        }
    }
}

// The CRC covers the type and the data, but not the length. The data is read in blocks because a chunk can be larger than the cache.
bool PNGFile::ComputeCrc(const Chunk& chunk, uint32& result)
{
    auto& data    = this->obj->GetData();
    uint64 offset = chunk.offset + sizeof(chunk.length);
    uint64 left   = chunk.GetTotalSize() - sizeof(chunk.length) - sizeof(chunk.crc);

    GView::Hashes::CRC32 crc32;
    CHECK(crc32.Init(GView::Hashes::CRC32Type::JAMCRC), false, "Fail to initialize the CRC");

    while (left > 0) {
        const auto toRead = static_cast<uint32>(std::min<uint64>(left, data.GetCacheSize()));
        const auto block  = data.Get(offset, toRead, true);
        CHECK(block.IsValid(), false, "Fail to read %u bytes from offset %llu", toRead, offset);
        CHECK(crc32.Update(block), false, "Fail to update the CRC");
        offset += toRead;
        left -= toRead;
    }

    return crc32.Final(result);
}

void PNGFile::ParseHeader()
{
    header    = {};
    hasHeader = false;

    if (chunks.empty() || chunks[0].type != "IHDR" || chunks[0].length != sizeof(ImageHeader)) {
        return;
    }
    CHECKRET(this->obj->GetData().Copy<ImageHeader>(chunks[0].GetDataOffset(), header), "Fail to read the IHDR data");

    header.width  = Endian::BigToNative(header.width);
    header.height = Endian::BigToNative(header.height);
    hasHeader     = true;
}

GView::Utils::JsonBuilderInterface* PNGFile::GetSmartAssistantContext(const std::string_view& prompt, std::string_view displayPrompt)
{
    auto builder = GView::Utils::JsonBuilderInterface::Create();
    builder->AddU16String("Name", obj->GetName());
    builder->AddUInt("ContentSize", obj->GetData().GetSize());
    builder->AddUInt("ChunksCount", chunks.size());
    if (hasHeader) {
        builder->AddUInt("Width", header.width);
        builder->AddUInt("Height", header.height);
        builder->AddUInt("BitDepth", header.bitDepth);
        builder->AddUInt("ColorType", header.colorType);
        builder->AddUInt("InterlaceMethod", header.interlaceMethod);
    }
    return builder;
}
} // namespace GView::Type::PNG
