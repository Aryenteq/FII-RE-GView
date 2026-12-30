#include "png.hpp"

using namespace GView::Type::PNG;
using namespace AppCUI::Controls;
using namespace AppCUI::Input;

constexpr int32 PNG_CHUNKS_GOTO   = 1;
constexpr int32 PNG_CHUNKS_SELECT = 2;

Panels::Chunks::Chunks(Reference<GView::Type::PNG::PNGFile> _png, Reference<GView::View::WindowInterface> _win) : TabPage("&Chunks")
{
    png = _png;
    win = _win;

    list = Factory::ListView::Create(
          this,
          "dock:center", // fill the whole panel
          { "text:Index,align:right,width:7",
            "text:Type,width:6",
            "text:Offset,align:right,width:12",
            "text:Data size,align:right,width:14",
            "text:CRC,width:10",
            "text:CRC status,width:30" },
          ListViewFlags::None);

    this->Update();
}

void Panels::Chunks::Update()
{
    LocalString<128> tempStr;
    NumericFormatter n;

    list->DeleteAllItems();

    for (size_t i = 0; i < png->chunks.size(); i++) {
        auto& chunk = png->chunks[i];

        auto item = list->AddItem(tempStr.Format("%zu", i));
        item.SetText(1, chunk.type);
        item.SetText(2, tempStr.Format("0x%llX", chunk.offset));
        item.SetText(3, n.ToString(chunk.length, { NumericFormatFlags::None, 10, 3, ',' }));
        item.SetText(4, tempStr.Format("%08X", chunk.crc));
        if (chunk.crc == chunk.computedCrc) {
            item.SetText(5, "OK");
        } else {
            item.SetText(5, tempStr.Format("Invalid (expected %08X)", chunk.computedCrc));
            item.SetType(ListViewItem::Type::ErrorInformation);
        }
        item.SetData<Chunk>(&chunk);
    }
}

void Panels::Chunks::GoToSelectedChunk()
{
    auto chunk = list->GetCurrentItem().GetData<Chunk>();
    if (chunk.IsValid()) {
        win->GetCurrentView()->GoTo(chunk->offset);
    }
}

void Panels::Chunks::SelectCurrentChunk()
{
    auto chunk = list->GetCurrentItem().GetData<Chunk>();
    if (chunk.IsValid()) {
        win->GetCurrentView()->Select(chunk->offset, chunk->GetTotalSize());
    }
}

bool Panels::Chunks::OnUpdateCommandBar(AppCUI::Application::CommandBar& commandBar)
{
    commandBar.SetCommand(Key::Enter, "GoTo", PNG_CHUNKS_GOTO);
    commandBar.SetCommand(PANEL_KEYS.Select.Key, "Select", PNG_CHUNKS_SELECT);
    return true;
}

bool Panels::Chunks::OnEvent(Reference<Control> ctrl, Event evnt, int controlID)
{
    if (TabPage::OnEvent(ctrl, evnt, controlID)) {
        return true;
    }
    if (evnt == Event::ListViewItemPressed) {
        GoToSelectedChunk();
        return true;
    }
    if (evnt == Event::Command) {
        switch (controlID) {
        case PNG_CHUNKS_GOTO:
            GoToSelectedChunk();
            return true;
        case PNG_CHUNKS_SELECT:
            SelectCurrentChunk();
            return true;
        }
    }
    return false;
}
