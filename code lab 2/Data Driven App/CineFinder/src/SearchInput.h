#pragma once
#include "ofMain.h"
#include <string>
#include <cstddef>

// Single-line UTF-8 editor. Cursor and anchor are byte boundaries.
class SearchInput {
public:
    std::string text;
    std::size_t cursor = 0, anchor = 0, first = 0;
    void clear();
    void set(const std::string& value);
    void key(int key);
    void click(float x, ofTrueTypeFont& font, bool extend);
    void draw(ofTrueTypeFont& font, const ofRectangle& box, bool focused);
private:
    std::size_t previous(std::size_t p) const;
    std::size_t next(std::size_t p) const;
    void eraseSelection();
    void insert(const std::string& value);
    float width(ofTrueTypeFont& font, std::size_t a, std::size_t b) const;
};
