#pragma once
#include "rendering/opengl/dialogue_overlay.hpp"
#include "engine/scenario/inventory.hpp"
#include <string>
namespace aetherion::gl {
struct InventoryOverlay {PixelRect panel{},mass_track{},mass_fill{};std::vector<PixelRect> ink,slots,filled;PixelRect selected{};};
inline InventoryOverlay inventory_overlay(const std::vector<interactive::StoredItem>& items,EntityId actor,uint64_t selected,bool held,int width,int height){
    InventoryOverlay out;if(width<320||height<240||width>16384||height>16384||selected>=8||!interactive::valid_inventory(items))return out;
    int x=12,y=height-115;out.panel={x,y,296,103};
    auto text=[&](std::string_view label,int left,int top){int col=0;for(char ch:label){auto bits=glyph(ch);for(int row=0;row<7;++row)for(int c=0;c<5;++c)if(bits[static_cast<size_t>(row)]&(1u<<(4-c)))out.ink.push_back({left+col*6+c,top-row,1,1});++col;}};
    text(held?"INVENTORY - HAND EQUIPPED":"INVENTORY - HAND EMPTY",x+8,y+91);
    double mass=0;for(uint64_t slot=0;slot<8;++slot){int left=x+8+static_cast<int>(slot)*35;PixelRect rect{left,y+37,31,37};out.slots.push_back(rect);if(slot==selected)out.selected=rect;text(std::to_string(slot+1),left+3,y+69);
        auto item=std::find_if(items.begin(),items.end(),[&](const auto& s){return s.owner==actor&&s.slot==slot;});if(item!=items.end()){mass+=item->item.mass;out.filled.push_back({left+7,y+44,17,17});text(std::to_string(item->item.id.value),left+6,y+40);}}
    out.mass_track={x+8,y+22,280,5};out.mass_fill={x+8,y+22,static_cast<int>(280*std::clamp(mass/20.,0.,1.)),5};
    text("MASS "+std::to_string(mass).substr(0,4)+" OF 20 KG",x+8,y+18);text("1-8 SELECT  I STORE/EQUIP  J PANEL",x+8,y+8);return out;
}
}
