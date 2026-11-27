#include "SearchInput.h"
#include <algorithm>

std::size_t SearchInput::previous(std::size_t p) const {
    if (!p) return 0;
    --p;
    while (p && (static_cast<unsigned char>(text[p]) & 0xC0) == 0x80) --p;
    return p;
}
std::size_t SearchInput::next(std::size_t p) const {
    if (p >= text.size()) return text.size();
    ++p;
    while (p < text.size() && (static_cast<unsigned char>(text[p]) & 0xC0) == 0x80) ++p;
    return p;
}
void SearchInput::clear() { text.clear(); cursor = anchor = first = 0; }
void SearchInput::set(const std::string& value) { clear(); insert(value); }
void SearchInput::eraseSelection() {
    auto a = std::min(cursor, anchor), b = std::max(cursor, anchor);
    text.erase(a, b-a); cursor = anchor = a; first = std::min(first, cursor);
}
void SearchInput::insert(const std::string& value) {
    eraseSelection();
    std::string clean;
    for (std::size_t i=0; i<value.size();) {
        unsigned char c = value[i];
        std::size_t n = c < 128 ? 1 : (c >= 0xC2 && c <= 0xDF ? 2 : (c >= 0xE0 && c <= 0xEF ? 3 : (c >= 0xF0 && c <= 0xF4 ? 4 : 0)));
        if (!n || i+n>value.size()) { ++i; continue; }
        bool valid=true;
        for (std::size_t j=1;j<n;++j) if ((static_cast<unsigned char>(value[i+j]) & 0xC0)!=0x80) valid=false;
        if (!valid) { ++i; continue; }
        if (text.size()+clean.size()+n>150) break;
        if (c=='\n' || c=='\r' || c=='\t') clean+=' ';
        else if (c>=32 && c!=127) clean.append(value,i,n);
        i+=n;
    }
    text.insert(cursor,clean); cursor+=clean.size(); anchor=cursor;
}
void SearchInput::key(int key) {
    bool ctrl=ofGetKeyPressed(OF_KEY_CONTROL), shift=ofGetKeyPressed(OF_KEY_SHIFT);
    if (ctrl) {
        if (key=='a'||key=='A'||key==1) { anchor=0; cursor=text.size(); }
        else if (key=='c'||key=='C'||key==3||key=='x'||key=='X'||key==24) {
            if (cursor!=anchor) {
                auto a=std::min(cursor,anchor), b=std::max(cursor,anchor);
                ofSetClipboardString(text.substr(a,b-a));
                if (key=='x'||key=='X'||key==24) eraseSelection();
            }
        } else if (key=='v'||key=='V'||key==22) insert(ofGetClipboardString());
        return;
    }
    if (key==OF_KEY_LEFT || key==OF_KEY_RIGHT || key==OF_KEY_HOME || key==OF_KEY_END) {
        if (key==OF_KEY_HOME) cursor=0;
        else if (key==OF_KEY_END) cursor=text.size();
        else if (!shift && cursor!=anchor) cursor=key==OF_KEY_LEFT?std::min(cursor,anchor):std::max(cursor,anchor);
        else cursor=key==OF_KEY_LEFT?previous(cursor):next(cursor);
        if (!shift) anchor=cursor;
    } else if (key==OF_KEY_BACKSPACE || key==OF_KEY_DEL) {
        if (cursor==anchor) anchor=key==OF_KEY_BACKSPACE?previous(cursor):next(cursor);
        eraseSelection();
    } else if (key>=32 && key<=126) insert(std::string(1,static_cast<char>(key)));
}
float SearchInput::width(ofTrueTypeFont& font,std::size_t a,std::size_t b) const {
    auto s=text.substr(a,b-a); return font.isLoaded()?font.stringWidth(s):float(s.size()*8);
}
void SearchInput::click(float x,ofTrueTypeFont& font,bool extend) {
    std::size_t p=first;
    while(p<text.size()) { auto q=next(p); if(x<(width(font,first,p)+width(font,first,q))/2) break; p=q; }
    cursor=p; if(!extend) anchor=p;
}
void SearchInput::draw(ofTrueTypeFont& font,const ofRectangle& box,bool focused) {
    float available=box.width-32, x=box.x+16, y=box.y+30;
    if (first>cursor) first=cursor;
    while(first<cursor && width(font,first,cursor)>available-3) first=next(first);
    std::size_t end=first;
    while(end<text.size() && width(font,first,next(end))<=available) end=next(end);
    auto a=std::max(first,std::min(cursor,anchor)), b=std::min(end,std::max(cursor,anchor));
    if(focused && a<b) { ofSetColor(120,30,35); ofDrawRectangle(x+width(font,first,a),box.y+9,width(font,a,b),30); }
    ofSetColor(text.empty()?ofColor(170):ofColor(245));
    auto shown=text.empty()?std::string("Search film titles..."):text.substr(first,end-first);
    if(font.isLoaded()) font.drawString(shown,x,y); else ofDrawBitmapString(shown,x,y);
    if(focused && int(ofGetElapsedTimef()*2)%2==0) { ofSetColor(255); ofDrawRectangle(x+width(font,first,cursor),box.y+10,2,28); }
}
