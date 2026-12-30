#include "png.hpp"

using namespace GView::Type::PNG;
using namespace AppCUI::Controls;

Panels::Information::Information(Reference<GView::Type::PNG::PNGFile> _png) : TabPage("&Information")
{
    png     = _png;
    general = Factory::ListView::Create(this, "dock:center", { "text:Field,width:14", "text:Value,width:100" }, ListViewFlags::None);

    this->Update();
}

void Panels::Information::Update()
{
    LocalString<256> tempStr;
    NumericFormatter n;

    general->DeleteAllItems();

    general->AddItem("File").SetType(ListViewItem::Type::Category);
    general->AddItem({ "Size", tempStr.Format("%s bytes", n.ToString(png->obj->GetData().GetSize(), { NumericFormatFlags::None, 10, 3, ',' }).data()) });
    general->AddItem({ "Chunks", tempStr.Format("%zu", png->chunks.size()) });

    general->AddItem("Image").SetType(ListViewItem::Type::Category);
    if (!png->hasHeader) {
        general->AddItem({ "Header", "Missing or invalid IHDR chunk" }).SetType(ListViewItem::Type::ErrorInformation);
        return;
    }

    const auto& header = png->header;
    general->AddItem({ "Dimensions", tempStr.Format("%u x %u", header.width, header.height) });
    general->AddItem({ "Bit depth", tempStr.Format("%u", header.bitDepth) });
    general->AddItem({ "Color type", tempStr.Format("%s (%u)", ColorTypeToString(header.colorType), header.colorType) });
    general->AddItem({ "Compression", tempStr.Format("%s (%u)", header.compressionMethod == 0 ? "Deflate" : "Unknown", header.compressionMethod) });
    general->AddItem({ "Filter", tempStr.Format("%s (%u)", header.filterMethod == 0 ? "Adaptive" : "Unknown", header.filterMethod) });
    general->AddItem({ "Interlace", tempStr.Format("%s (%u)", InterlaceMethodToString(header.interlaceMethod), header.interlaceMethod) });
}
