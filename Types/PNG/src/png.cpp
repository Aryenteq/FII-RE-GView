#include "png.hpp"

using namespace AppCUI;
using namespace AppCUI::Utils;
using namespace AppCUI::Application;
using namespace AppCUI::Controls;
using namespace GView::Utils;
using namespace GView::Type;
using namespace GView;
using namespace GView::View;

GVIEW_PLUGIN_ENTRY_POINTS
{
    PLUGIN_EXPORT bool Validate(const AppCUI::Utils::BufferView& buf, const std::string_view& extension)
    {
        // only the signature is checked, so that malformed files are opened as PNG too
        if (buf.GetLength() < sizeof(PNG::PNG_SIGNATURE)) {
            return false;
        }
        return memcmp(buf.GetData(), PNG::PNG_SIGNATURE, sizeof(PNG::PNG_SIGNATURE)) == 0;
    }

    PLUGIN_EXPORT TypeInterface* CreateInstance()
    {
        return new PNG::PNGFile();
    }

    static ColorPair GetChunkColor(const PNG::Chunk& chunk)
    {
        if (chunk.type == "IHDR")
            return ColorPair{ Color::Olive, Color::DarkBlue };
        if (chunk.type == "PLTE")
            return ColorPair{ Color::Pink, Color::DarkBlue };
        if (chunk.type == "IDAT")
            return ColorPair{ Color::Silver, Color::DarkBlue };
        if (chunk.type == "IEND")
            return ColorPair{ Color::Magenta, Color::DarkBlue };
        return ColorPair{ Color::Teal, Color::DarkBlue };
    }

    void CreateBufferView(Reference<GView::View::WindowInterface> win, Reference<PNG::PNGFile> png)
    {
        BufferViewer::Settings settings;

        settings.AddZone(0, sizeof(PNG::PNG_SIGNATURE), ColorPair{ Color::Magenta, Color::DarkBlue }, "Signature");
        for (const auto& chunk : png->chunks) {
            settings.AddZone(chunk.offset, chunk.GetTotalSize(), GetChunkColor(chunk), chunk.type);
        }

        // either data appended after IEND, or a chunk that does not fit in the file (truncated file or invalid length)
        const auto size = png->obj->GetData().GetSize();
        if (png->chunksEnd < size) {
            const bool hasEnd = !png->chunks.empty() && png->chunks.back().type == "IEND";
            settings.AddZone(
                  png->chunksEnd, size - png->chunksEnd, ColorPair{ Color::Red, Color::DarkBlue }, hasEnd ? "Extra data" : "Bad chunk");
        }

        png->selectionZoneInterface = win->GetSelectionZoneInterfaceFromViewerCreation(settings);
    }

    PLUGIN_EXPORT bool PopulateWindow(Reference<GView::View::WindowInterface> win)
    {
        auto png = win->GetObject()->GetContentType<PNG::PNGFile>();
        png->Update();

        CreateBufferView(win, png);

        win->AddPanel(Pointer<TabPage>(new PNG::Panels::Information(png)), true);
        win->AddPanel(Pointer<TabPage>(new PNG::Panels::Chunks(png, win)), false);

        return true;
    }

    PLUGIN_EXPORT void RegisterPlugin([[maybe_unused]] Reference<GView::PluginRegistry> registry)
    {
        // static metadata of the plugin: no HDF vocabulary yet (see docs/source/hdf.rst)
    }

    PLUGIN_EXPORT void UpdateSettings(IniSection sect)
    {
        sect["Pattern"]     = "magic:89 50 4E 47 0D 0A 1A 0A";
        sect["Priority"]    = 1;
        sect["Description"] = "Portable Network Graphics image file (*.png)";
    }
}
