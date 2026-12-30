#pragma once

#include "GView.hpp"

namespace GView
{
namespace Type
{
    namespace PNG
    {
        inline GView::StandardPanelKeys PANEL_KEYS;

        // PNG specification: https://www.w3.org/TR/png-3/
        // All the integers in a PNG file are big endian

        constexpr uint8 PNG_SIGNATURE[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };

#pragma pack(push, 1)
        struct ChunkHeader {
            uint32 length; // size of the data only (without length, type and crc)
            char type[4];  // for example "IHDR" (not null terminated)
        };

        struct ImageHeader {
            uint32 width;
            uint32 height;
            uint8 bitDepth;
            uint8 colorType;
            uint8 compressionMethod;
            uint8 filterMethod;
            uint8 interlaceMethod;
        };
#pragma pack(pop)

        static_assert(sizeof(ChunkHeader) == 8);
        static_assert(sizeof(ImageHeader) == 13);

        constexpr uint64 CHUNK_OVERHEAD = sizeof(ChunkHeader) + sizeof(uint32); // length + type + crc

        struct Chunk {
            uint64 offset;
            uint32 length;
            std::string type;   // bytes that are not letters are replaced with '?'
            uint32 crc;         // as stored in the file
            uint32 computedCrc; // calculated from the type and the data

            uint64 GetDataOffset() const
            {
                return offset + sizeof(ChunkHeader);
            }
            uint64 GetTotalSize() const
            {
                return length + CHUNK_OVERHEAD;
            }
        };

        const char* ColorTypeToString(uint8 colorType);
        const char* InterlaceMethodToString(uint8 interlaceMethod);

        class PNGFile : public TypeInterface
        {
          public:
            ImageHeader header{}; // converted to native endianness
            bool hasHeader{ false };
            std::vector<Chunk> chunks;
            uint64 chunksEnd{ 0 }; // first byte after the last complete chunk

            Reference<GView::Utils::SelectionZoneInterface> selectionZoneInterface;

          private:
            void ParseChunks();
            bool ComputeCrc(const Chunk& chunk, uint32& result);
            void ParseHeader();

          public:
            PNGFile() = default;
            ~PNGFile() override = default;

            bool Update();

            std::string_view GetTypeName() override
            {
                return "PNG";
            }
            void RunCommand(std::string_view) override
            {
            }
            bool UpdateKeys(KeyboardControlsInterface* interface) override
            {
                PANEL_KEYS.Register(interface, true, false);
                return true;
            }

            uint32 GetSelectionZonesCount() override
            {
                CHECK(selectionZoneInterface.IsValid(), 0, "The Buffer View was not created");
                return selectionZoneInterface->GetSelectionZonesCount();
            }

            TypeInterface::SelectionZone GetSelectionZone(uint32 index) override
            {
                static auto d = TypeInterface::SelectionZone{ 0, 0 };
                CHECK(selectionZoneInterface.IsValid(), d, "The Buffer View was not created");
                CHECK(index < selectionZoneInterface->GetSelectionZonesCount(), d, "Invalid selection index: %u", index);

                return selectionZoneInterface->GetSelectionZone(index);
            }

            GView::Utils::JsonBuilderInterface* GetSmartAssistantContext(const std::string_view& prompt, std::string_view displayPrompt) override;
        };

        namespace Panels
        {
            class Information : public AppCUI::Controls::TabPage
            {
                Reference<GView::Type::PNG::PNGFile> png;
                Reference<AppCUI::Controls::ListView> general;

              public:
                Information(Reference<GView::Type::PNG::PNGFile> png);

                void Update();
            };

            class Chunks : public AppCUI::Controls::TabPage
            {
                Reference<GView::Type::PNG::PNGFile> png;
                Reference<GView::View::WindowInterface> win;
                Reference<AppCUI::Controls::ListView> list;

                void GoToSelectedChunk();
                void SelectCurrentChunk();

              public:
                Chunks(Reference<GView::Type::PNG::PNGFile> png, Reference<GView::View::WindowInterface> win);

                void Update();
                bool OnUpdateCommandBar(AppCUI::Application::CommandBar& commandBar) override;
                bool OnEvent(Reference<Control> ctrl, Event evnt, int controlID) override;
            };
        } // namespace Panels
    }     // namespace PNG
} // namespace Type
} // namespace GView
