
#pragma once

#include "ofMain.h"
#include "Movie.h"
#include "TMDBClient.h"
#include "Watchlist.h"
#include "SearchInput.h"

#include <string>
#include <vector>
#include <map>
#include <set>

class ofApp : public ofBaseApp {
public:

    // openFrameworks lifecycle events
    void setup() override;
    void update() override;
    void draw() override;
    void exit() override;

    // User interaction events
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;

    void mouseScrolled(
        int x, int y,
        float scrollX, float scrollY
    ) override;

    // Asynchronous HTTP response event
    void urlResponse(ofHttpResponse& response);

private:

    // Application components
    TMDBClient api;
    Watchlist watchlist;

    // Interface navigation
    enum class Screen {
        Discover,
        Watchlist
    };

    Screen currentScreen = Screen::Discover;

    // Application state
    SearchInput searchInput;
    bool draggingInput = false;
    bool discoveryFeed = true;
    int feedCategory = 0;
    ofImage tmdbLogo;
    bool creditsOpen = false;
    ofRectangle creditsTab{ 620, 15, 135, 40 };
    std::string activeQuery;
    std::string notification;

    bool inputFocused = true;
    bool searchPerformed = false;
    bool detailsOpen = false;

    Movie selectedMovie;

    int sortMode = 0;
    int genreIndex = 0;
    int displayPage = 0;
    int detailScroll = 0;

    const int cardsPerPage = 6;

    std::vector<int> genreOptions;
    std::vector<Movie> visibleMovies;

    // Poster cache
    std::map<std::string, ofImage> posterCache;
    std::map<std::string, std::string> posterRequests;
    std::set<std::string> failedPosters;

    unsigned int posterCounter = 0;

    // Typography
    ofTrueTypeFont titleFont;
    ofTrueTypeFont headingFont;
    ofTrueTypeFont bodyFont;
    ofTrueTypeFont smallFont;

    // Colour palette
    ofColor backgroundColor{ 12, 12, 12 };
    ofColor panelColor{ 30, 30, 30 };
    ofColor accentColor{ 229, 9, 20 };
    ofColor textColor{ 241, 245, 249 };
    ofColor mutedColor{ 185, 185, 185 };
    ofColor goldColor{ 251, 191, 36 };

    // Responsive canvas
    const float canvasWidth = 1280.0f;
    const float canvasHeight = 800.0f;

    float scaleFactor = 1.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;

    // Interactive interface regions
    ofRectangle searchBox{ 40, 135, 875, 48 };
    ofRectangle clearSearch{ 925, 135, 85, 48 };
    ofRectangle homeTab{ 770, 15, 125, 40 };
    ofRectangle feedButton{ 775, 200, 205, 38 };
    ofRectangle searchButton{ 1025, 135, 215, 48 };

    ofRectangle discoverTab{ 910, 15, 140, 40 };
    ofRectangle watchlistTab{ 1060, 15, 180, 40 };

    ofRectangle genreButton{ 40, 200, 280, 38 };
    ofRectangle sortButton{ 335, 200, 280, 38 };
    ofRectangle clearButton{ 630, 200, 130, 38 };

    ofRectangle previousButton{ 40, 716, 110, 36 };
    ofRectangle nextButton{ 160, 716, 110, 36 };

    ofRectangle apiPrevious{ 900, 716, 150, 36 };
    ofRectangle apiNext{ 1060, 716, 180, 36 };

    ofRectangle closeDetails{ 1100, 78, 100, 36 };
    ofRectangle saveMovieButton{ 390, 640, 300, 44 };
    ofRectangle plotPrevious{ 390, 585, 130, 32 };
    ofRectangle plotNext{ 530, 585, 130, 32 };

    // Rendering functions
    void drawHeader();
    void drawSearchSection();
    void drawResults();
    void drawDetails();
    void drawFooter();

    void drawMovieCard(
        const Movie& movie,
        const ofRectangle& bounds
    );

    void drawPoster(
        const Movie& movie,
        const ofRectangle& bounds
    );

    void drawButton(
        const ofRectangle& bounds,
        const std::string& label,
        const ofColor& color
    );

    void drawText(
        ofTrueTypeFont& font,
        const std::string& text,
        float x,
        float y,
        const ofColor& color
    );

    float textWidth(
        ofTrueTypeFont& font,
        const std::string& text
    );

    std::string fitText(
        ofTrueTypeFont& font,
        const std::string& text,
        float maxWidth
    );

    std::vector<std::string> wrapText(
        const std::string& text,
        float maxWidth
    );

    // Application logic
    void submitSearch(int page = 1, bool pagination = false);
    void loadFeed(int page = 1);
    std::string feedLabel() const;
    void refreshVisibleMovies();

    void requestVisiblePosters();
    void requestPoster(const Movie& movie);

    void switchScreen(Screen screen);
    void openMovie(const Movie& movie);
    void toggleWatchlist();

    int getDisplayPageCount() const;

    ofRectangle getCardBounds(int index) const;

    std::string getGenreLabel() const;
    std::string getSortLabel() const;

    std::string getMovieGenres(
        const Movie& movie
    ) const;

    std::string getRating(
        const Movie& movie
    ) const;

    glm::vec2 toCanvas(float x, float y) const;
};
