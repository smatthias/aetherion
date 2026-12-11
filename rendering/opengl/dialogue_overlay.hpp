#pragma once
#include <array>
#include <cstddef>
#include <string_view>
#include <vector>
#include <algorithm>
namespace aetherion::gl {
struct PixelRect {int x,y,w,h;};
// Compact original 5x7 uppercase bitmap alphabet. Lowercase folds to uppercase;
// unsupported input renders a question mark rather than indexing outside the table.
inline std::array<unsigned char,7> glyph(char ch){
    if(ch>='a'&&ch<='z')ch=static_cast<char>(ch-'a'+'A');
    switch(ch){
    case 'A':return {14,17,17,31,17,17,17};case 'B':return {30,17,17,30,17,17,30};case 'C':return {14,17,16,16,16,17,14};case 'D':return {30,17,17,17,17,17,30};case 'E':return {31,16,16,30,16,16,31};case 'F':return {31,16,16,30,16,16,16};case 'G':return {14,17,16,23,17,17,15};case 'H':return {17,17,17,31,17,17,17};case 'I':return {14,4,4,4,4,4,14};case 'J':return {7,2,2,2,18,18,12};case 'K':return {17,18,20,24,20,18,17};case 'L':return {16,16,16,16,16,16,31};case 'M':return {17,27,21,21,17,17,17};case 'N':return {17,25,21,19,17,17,17};case 'O':return {14,17,17,17,17,17,14};case 'P':return {30,17,17,30,16,16,16};case 'Q':return {14,17,17,17,21,18,13};case 'R':return {30,17,17,30,20,18,17};case 'S':return {15,16,16,14,1,1,30};case 'T':return {31,4,4,4,4,4,4};case 'U':return {17,17,17,17,17,17,14};case 'V':return {17,17,17,17,17,10,4};case 'W':return {17,17,17,21,21,27,17};case 'X':return {17,17,10,4,10,17,17};case 'Y':return {17,17,10,4,4,4,4};case 'Z':return {31,1,2,4,8,16,31};
    case '0':return {14,17,19,21,25,17,14};case '1':return {4,12,4,4,4,4,14};case '2':return {14,17,1,2,4,8,31};case '3':return {30,1,1,14,1,1,30};case '4':return {2,6,10,18,31,2,2};case '5':return {31,16,16,30,1,1,30};case '6':return {14,16,16,30,17,17,14};case '7':return {31,1,2,4,8,8,8};case '8':return {14,17,17,14,17,17,14};case '9':return {14,17,17,15,1,1,14};
    case ' ':return {};case '.':return {0,0,0,0,0,12,12};case ',':return {0,0,0,0,0,12,8};case ':':return {0,12,12,0,12,12,0};case '!':return {4,4,4,4,4,0,4};case '-':return {0,0,0,31,0,0,0};case '\'':return {4,4,8,0,0,0,0};default:return {14,17,1,2,4,0,4};}
}
struct Overlay {PixelRect panel{};std::vector<PixelRect> ink;};
inline Overlay dialogue_overlay(std::string_view text,int width,int height){
    Overlay out;if(text.empty()||width<80||height<100||width>16384||height>16384)return out;
    constexpr int scale=2,margin=8,line_height=18;int columns=std::min(80,(width-4*margin)/(6*scale));if(columns<1)return out;
    int lines=std::min(3,static_cast<int>(std::min<size_t>(text.size(),240)/static_cast<size_t>(columns))+1);
    out.panel={margin,margin,width-2*margin,lines*line_height+2*margin};
    int line=0,col=0;for(size_t i=0;i<text.size()&&i<240&&line<lines;++i){char ch=text[i];if(ch=='\n'){++line;col=0;continue;}if((static_cast<unsigned char>(ch)&0xc0)==0x80)continue;if(col==columns){++line;col=0;}if(line>=lines)break;auto bits=glyph(ch);
        for(int row=0;row<7;++row)for(int x=0;x<5;++x)if(bits[static_cast<size_t>(row)]&(1u<<(4-x)))out.ink.push_back({2*margin+col*6*scale+x*scale,out.panel.y+out.panel.h-margin-(line*line_height+(row+1)*scale),scale,scale});
        ++col;
    }return out;
}
}
