
#include "ofApp.h"

#include <algorithm>
#include <cmath>
#include <sstream>

// =====================================================
// 1. APPLICATION INITIALISATION
// =====================================================

void ofApp::setup() {

    ofSetWindowTitle("CineFinder | Movie Discovery");
    ofSetFrameRate(60);
    ofSetVerticalSync(true);
    ofSetEscapeQuitsApp(false);
    ofSetBackgroundColor(backgroundColor);

    // Load standard Windows fonts
    titleFont.load(
        "C:/Windows/Fonts/segoeuib.ttf", 30
    );

    headingFont.load(
        "C:/Windows/Fonts/segoeuib.ttf", 21
    );

    bodyFont.load(
        "C:/Windows/Fonts/segoeui.ttf", 15
    );

    smallFont.load(
        "C:/Windows/Fonts/segoeui.ttf", 12
    );

    // Register asynchronous HTTP notifications
    ofRegisterURLNotification(this);

    // Load local API configuration
    if (!api.setup()) {
        notification = api.getError();
    }
    else {
        notification = "Ready to discover films.";
    }

    // Restore previously saved films
    if (!watchlist.load()) {
        notification += " Watchlist could not be loaded.";
    }

    // Build available genre filters
    genreOptions.push_back(0);

    for (const auto& genre : api.getGenres()) {
        genreOptions.push_back(genre.first);
    }

    if (ofFile::doesFileExist("tmdb-logo.png")) {
        tmdbLogo.load("tmdb-logo.png");
    }
    refreshVisibleMovies();
    if (api.isConfigured()) loadFeed();
}

// =====================================================
// 2. APPLICATION UPDATE AND DRAWING
// =====================================================

void ofApp::update() {

    scaleFactor = std::min(
        ofGetWidth() / canvasWidth,
        ofGetHeight() / canvasHeight
    );

    scaleFactor = std::max(0.01f, scaleFactor);

    offsetX = (
        ofGetWidth() - canvasWidth * scaleFactor
        ) / 2.0f;

    offsetY = (
        ofGetHeight() - canvasHeight * scaleFactor
        ) / 2.0f;
}

void ofApp::draw() {

    ofBackground(5, 5, 5);

    ofPushMatrix();
    ofTranslate(offsetX, offsetY);
    ofScale(scaleFactor, scaleFactor);

    ofSetColor(backgroundColor);
    ofDrawRectangle(
        0, 0, canvasWidth, canvasHeight
    );

    drawHeader();
    drawSearchSection();
    drawResults();
    drawFooter();

    if (detailsOpen) { drawDetails(); }
    if (creditsOpen) {
        ofSetColor(0, 0, 0, 215); ofDrawRectangle(0, 0, canvasWidth, canvasHeight);
        ofSetColor(panelColor); ofDrawRectRounded(160, 220, 960, 320, 12);
        drawText(titleFont, "About CineFinder", 200, 280, textColor);
        drawText(bodyFont, "Film discovery and watchlist application. Movie data and images: TMDB.", 200, 325, textColor);
        drawText(bodyFont, "This product uses the TMDB API but is not endorsed or certified by TMDB.", 200, 360, textColor);
        drawText(bodyFont, "www.themoviedb.org", 200, 392, mutedColor);
        if (tmdbLogo.isAllocated()) {
            float h = 36, w = h * tmdbLogo.getWidth() / tmdbLogo.getHeight();
            if (w > 180) { h *= 180 / w; w = 180; }
            ofSetColor(255); tmdbLogo.draw(200, 420, w, h);
        }
        drawButton(ofRectangle(970, 240, 110, 40), "Close", accentColor);
    }

    ofPopMatrix();
}

void ofApp::exit() {

    ofUnregisterURLNotification(this);
    ofRemoveAllURLRequests();
}

// =====================================================
// 3. TYPOGRAPHY AND REUSABLE COMPONENTS
// =====================================================

void ofApp::drawText(
    ofTrueTypeFont& font,
    const std::string& text,
    float x,
    float y,
    const ofColor& color
) {

    ofSetColor(color);

    if (font.isLoaded()) {
        font.drawString(text, x, y);
    }
    else {
        ofDrawBitmapString(text, x, y);
    }
}

float ofApp::textWidth(
    ofTrueTypeFont& font,
    const std::string& text
) {

    if (font.isLoaded()) {
        return font.stringWidth(text);
    }

    return static_cast<float>(text.size()) * 8;
}

std::string ofApp::fitText(
    ofTrueTypeFont& font,
    const std::string& text,
    float maxWidth
) {

    if (textWidth(font, text) <= maxWidth) {
        return text;
    }

    std::string shortened = text;

    while (!shortened.empty() &&
        textWidth(
            font, shortened + "..."
        ) > maxWidth) {

        // Remove one UTF-8 character safely
        std::size_t position = shortened.size() - 1;

        while (position > 0 &&
            (static_cast<unsigned char>(
                shortened[position]
                ) & 0xC0) == 0x80) {

            --position;
        }

        shortened.erase(position);
    }

    return shortened + "...";
}

std::vector<std::string> ofApp::wrapText(
    const std::string& text,
    float maxWidth
) {

    std::vector<std::string> lines;
    std::istringstream input(text);

    std::string word;
    std::string line;

    while (input >> word) {

        std::string candidate =
            line.empty() ? word : line + " " + word;

        if (textWidth(bodyFont, candidate) <= maxWidth) {
            line = candidate;
        }
        else {

            if (!line.empty()) {
                lines.push_back(line);
            }

            line = word;
        }
    }

    if (!line.empty()) {
        lines.push_back(line);
    }

    return lines;
}

void ofApp::drawButton(
    const ofRectangle& bounds,
    const std::string& label,
    const ofColor& color
) {

    glm::vec2 mouse = toCanvas(
        ofGetMouseX(), ofGetMouseY()
    );

    ofColor buttonColor = color;

    if (bounds.inside(mouse.x, mouse.y)) {

        buttonColor = color.getLerped(
            ofColor::white, 0.12f
        );
    }

    ofSetColor(buttonColor);

    ofDrawRectRounded(
        bounds.x,
        bounds.y,
        bounds.width,
        bounds.height,
        7
    );

    float width = textWidth(bodyFont, label);

    drawText(
        bodyFont,
        label,
        bounds.x + (bounds.width - width) / 2,
        bounds.y + bounds.height / 2 + 5,
        textColor
    );
}

// =====================================================
// 4. HEADER AND SEARCH INTERFACE
// =====================================================

void ofApp::drawHeader() {

    ofSetColor(panelColor);
    ofDrawRectangle(0, 0, canvasWidth, 70);

    ofSetColor(accentColor);
    ofDrawCircle(65, 35, 22);

    ofSetColor(ofColor::white);

    ofDrawTriangle(
        59, 24,
        59, 46,
        78, 35
    );

    drawText(
        titleFont, "CINEFINDER",
        100, 47, accentColor
    );

    drawText(
        smallFont,
        "MOVIE DISCOVERY",
        360, 42, mutedColor
    );

    drawButton(creditsTab, "Credits", panelColor);
    drawButton(homeTab, "Home", discoveryFeed && currentScreen == Screen::Discover ? accentColor : panelColor);
    drawButton(
        discoverTab,
        "Discover",
        currentScreen == Screen::Discover && !discoveryFeed
        ? accentColor : panelColor
    );

    drawButton(
        watchlistTab,
        "Watchlist (" +
        std::to_string(watchlist.getCount()) + ")",
        currentScreen == Screen::Watchlist
        ? accentColor : panelColor
    );
}

void ofApp::drawSearchSection() {

    if (currentScreen == Screen::Discover) {

        drawText(
            headingFont,
            "Discover your next favourite film",
            40, 112, textColor
        );

        ofSetColor(
            inputFocused ? accentColor : panelColor
        );

        ofDrawRectRounded(
            searchBox.x - 2,
            searchBox.y - 2,
            searchBox.width + 4,
            searchBox.height + 4,
            8
        );

        ofSetColor(panelColor);

        ofDrawRectRounded(
            searchBox.x,
            searchBox.y,
            searchBox.width,
            searchBox.height,
            7
        );

        searchInput.draw(bodyFont, searchBox, inputFocused);
        drawButton(clearSearch, "Clear", panelColor);
        drawButton(
            searchButton,
            api.isLoading() ? "Searching..." : "Search",
            api.isLoading() ? panelColor : accentColor
        );

    }
    else {

        drawText(
            headingFont,
            "Your personal watchlist",
            40, 115, textColor
        );

        drawText(
            bodyFont,
            "Save your favourite films and revisit them anytime.",
            40, 155, mutedColor
        );
    }

    drawButton(
        genreButton,
        fitText(
            bodyFont,
            "Genre: " + getGenreLabel(),
            260
        ),
        panelColor
    );

    drawButton(
        sortButton,
        "Sort: " + getSortLabel(),
        panelColor
    );

    drawButton(
        clearButton,
        "Reset filters",
        panelColor
    );

    if (currentScreen == Screen::Discover) drawButton(feedButton, (discoveryFeed ? feedLabel() : "Browse films") + " >", panelColor);
    drawText(
        smallFont,
        currentScreen == Screen::Watchlist ? "Saved films" : "Current API page",
        995, 224, mutedColor
    );
}

// =====================================================
// 5. SEARCH RESULTS
// =====================================================

void ofApp::drawResults() {

    if (currentScreen == Screen::Discover &&
        api.isLoading()) {

        float centerX = canvasWidth / 2;
        float centerY = 450;

        for (int i = 0; i < 12; ++i) {

            float angle =
                i * TWO_PI / 12.0f
                + ofGetElapsedTimef() * 3;

            ofSetColor(
                accentColor,
                50 + i * 17
            );

            ofDrawCircle(
                centerX + std::cos(angle) * 25,
                centerY + std::sin(angle) * 25,
                4
            );
        }

        drawText(
            headingFont,
            "Retrieving films...",
            505, 520, textColor
        );

        return;
    }

    std::string heading =
        currentScreen == Screen::Discover
        ? (discoveryFeed ? feedLabel() : "Search results")
        : "Saved films";

    drawText(
        headingFont, heading,
        40, 274, textColor
    );

    drawText(
        smallFont,
        std::to_string(visibleMovies.size()) +
        (visibleMovies.size() == 1 ? " matching film on this page" : " matching films on this page"),
        850, 270, mutedColor
    );

    if (visibleMovies.empty()) {

        ofSetColor(panelColor);

        ofDrawRectRounded(
            40, 290, 1200, 380, 12
        );

        std::string message;

        if (currentScreen == Screen::Watchlist) {

            message = watchlist.getCount() == 0
                ? "Your watchlist is empty."
                : "No saved films match the filter.";

        }
        else if (!api.isConfigured()) {

            message = "TMDB API configuration required.";

        }
        else if (!searchPerformed && api.getError().empty()) {

            message = "Search a film or select a discovery category.";

        }
        else if (!api.getError().empty()) {

            message = api.getError();

        }
        else {

            message = "No films match the current filter.";
        }

        float width = textWidth(headingFont, message);

        drawText(
            headingFont,
            message,
            (canvasWidth - width) / 2,
            460,
            textColor
        );

        drawText(
            bodyFont,
            "Explore film titles, release dates and plot summaries.",
            390, 500, mutedColor
        );

    }

    int startIndex = displayPage * cardsPerPage;

    for (int i = 0; i < cardsPerPage; ++i) {

        int movieIndex = startIndex + i;

        if (movieIndex >=
            static_cast<int>(visibleMovies.size())) {
            break;
        }

        drawMovieCard(
            visibleMovies[movieIndex],
            getCardBounds(i)
        );
    }

    // Local display pagination
    drawButton(
        previousButton,
        "Previous",
        displayPage > 0 ? accentColor : panelColor
    );

    drawButton(
        nextButton,
        "Next",
        displayPage + 1 < getDisplayPageCount()
        ? accentColor : panelColor
    );

    drawText(
        smallFont,
        "View " + std::to_string(displayPage + 1) +
        " / " + std::to_string(getDisplayPageCount()),
        290, 740, mutedColor
    );

    // Remote API pagination
    if (currentScreen == Screen::Discover) {

        drawText(
            smallFont,
            "API page " +
            std::to_string(api.getCurrentPage()) +
            " / " +
            std::to_string(api.getTotalPages()) +
            " | " +
            std::to_string(api.getTotalResults()) +
            " total results",
            440, 740, mutedColor
        );

        drawButton(
            apiPrevious,
            "API back",
            api.getCurrentPage() > 1
            ? accentColor : panelColor
        );

        drawButton(
            apiNext,
            "API next",
            api.getCurrentPage() < api.getTotalPages()
            ? accentColor : panelColor
        );
    }
}

// =====================================================
// 6. MOVIE CARD AND POSTER RENDERING
// =====================================================

ofRectangle ofApp::getCardBounds(int index) const {

    return ofRectangle(40 + index * 202, 290, 190, 410);
}

// Poster-first streaming-inspired cards; full details remain accessible.
void ofApp::drawMovieCard(const Movie& movie, const ofRectangle& bounds) {
    auto mouse = toCanvas(ofGetMouseX(), ofGetMouseY());
    ofSetColor(bounds.inside(mouse.x, mouse.y) ? accentColor : panelColor);
    ofDrawRectRounded(bounds.x - 2, bounds.y - 2, bounds.width + 4, bounds.height + 4, 6);
    ofSetColor(panelColor);
    ofDrawRectRounded(bounds.x, bounds.y, bounds.width, bounds.height, 5);
    drawPoster(movie, ofRectangle(bounds.x + 5, bounds.y + 5, 180, 270));
    auto lines = wrapText(movie.title, 174);
    if (!lines.empty()) drawText(bodyFont, fitText(bodyFont, lines[0], 174), bounds.x + 8, bounds.y + 298, textColor);
    if (lines.size() > 1) drawText(bodyFont, fitText(bodyFont, lines[1] + (lines.size() > 2 ? "..." : ""), 174), bounds.x + 8, bounds.y + 319, textColor);
    drawText(smallFont, movie.getReleaseYear() + " | " + getRating(movie), bounds.x + 8, bounds.y + 343, goldColor);
    drawText(smallFont, fitText(smallFont, getMovieGenres(movie), 174), bounds.x + 8, bounds.y + 363, mutedColor);
    drawText(smallFont, watchlist.contains(movie.id) ? "Saved | View details >" : "View details >", bounds.x + 8, bounds.y + 389, textColor);
}

void ofApp::drawPoster(
    const Movie& movie,
    const ofRectangle& bounds
) {

    ofSetColor(45, 45, 45);

    ofDrawRectRounded(
        bounds.x,
        bounds.y,
        bounds.width,
        bounds.height,
        5
    );

    auto found = posterCache.find(movie.posterPath);

    if (found != posterCache.end() &&
        found->second.isAllocated()) {

        ofSetColor(ofColor::white);

        found->second.draw(
            bounds.x,
            bounds.y,
            bounds.width,
            bounds.height
        );

        return;
    }

    float centerX =
        bounds.x + bounds.width / 2;

    float centerY =
        bounds.y + bounds.height / 2;

    ofSetColor(mutedColor);

    ofNoFill();

    ofDrawRectangle(
        centerX - 17,
        centerY - 24,
        34, 25
    );

    ofFill();

    ofDrawTriangle(
        centerX - 5, centerY - 20,
        centerX - 5, centerY - 3,
        centerX + 9, centerY - 12
    );

    std::string message =
        movie.posterPath.empty() ||
        failedPosters.count(movie.posterPath)
        ? "No poster" : "Loading...";

    drawText(
        smallFont,
        message,
        centerX -
        textWidth(smallFont, message) / 2,
        centerY + 24,
        mutedColor
    );
}

// =====================================================
// 7. FILM DETAILS INTERFACE
// =====================================================

void ofApp::drawDetails() {

    ofSetColor(0, 0, 0, 210);

    ofDrawRectangle(
        0, 0, canvasWidth, canvasHeight
    );

    ofSetColor(panelColor);

    ofDrawRectRounded(
        60, 65, 1160, 670, 14
    );

    drawButton(
        closeDetails,
        "Close",
        accentColor
    );

    drawPoster(
        selectedMovie,
        ofRectangle(90, 125, 270, 405)
    );

    drawText(
        titleFont,
        fitText(
            titleFont,
            selectedMovie.title,
            780
        ),
        390, 155, textColor
    );

    drawText(
        bodyFont,
        "Release date: " +
        (selectedMovie.releaseDate.empty()
            ? std::string("Unknown")
            : selectedMovie.releaseDate),
        390, 200, mutedColor
    );

    drawText(
        headingFont,
        "Rating: " + getRating(selectedMovie),
        390, 237, goldColor
    );

    drawText(
        smallFont,
        "TMDB audience votes: " +
        std::to_string(selectedMovie.voteCount),
        390, 267, mutedColor
    );

    drawText(
        bodyFont,
        fitText(
            bodyFont,
            "Genres: " +
            getMovieGenres(selectedMovie),
            780
        ),
        390, 301, mutedColor
    );

    drawText(
        headingFont,
        "Plot summary",
        390, 346, textColor
    );

    auto lines = wrapText(
        selectedMovie.getOverview(),
        760
    );

    const int maximumLines = 7;

    int maxScroll = std::max(
        0,
        static_cast<int>(lines.size()) -
        maximumLines
    );

    detailScroll = ofClamp(
        detailScroll, 0, maxScroll
    );

    for (int i = 0; i < maximumLines; ++i) {

        int index = detailScroll + i;

        if (index >=
            static_cast<int>(lines.size())) {
            break;
        }

        drawText(
            bodyFont,
            fitText(bodyFont, lines[index], 760),
            390,
            385 + i * 27,
            textColor
        );
    }

    if (maxScroll > 0) {

        drawButton(
            plotPrevious,
            "Plot up",
            panelColor.getLerped(
                accentColor, 0.55f
            )
        );

        drawButton(
            plotNext,
            "Plot down",
            panelColor.getLerped(
                accentColor, 0.55f
            )
        );

        drawText(
            smallFont,
            "Scroll to read full plot",
            680, 606, mutedColor
        );
    }

    drawButton(
        saveMovieButton,
        watchlist.contains(selectedMovie.id)
        ? "Remove from watchlist"
        : "Add to watchlist",
        accentColor
    );

    drawText(
        smallFont,
        fitText(
            smallFont,
            notification,
            460
        ),
        710, 667, mutedColor
    );

    drawText(
        smallFont,
        "Press ESC to close",
        90, 705, mutedColor
    );
}

// =====================================================
// 8. FOOTER AND ATTRIBUTION
// =====================================================

void ofApp::drawFooter() {

    ofSetColor(panelColor);
    ofDrawRectangle(0, 765, 1280, 35);

    drawText(
        smallFont,
        fitText(
            smallFont,
            notification,
            530
        ),
        25, 787, mutedColor
    );

    if (tmdbLogo.isAllocated()) {
        ofSetColor(255);
        float h = 17, w = h * tmdbLogo.getWidth() / tmdbLogo.getHeight();
        if (w > 100) { h *= 100 / w; w = 100; }
        tmdbLogo.draw(1170, 774, w, h);
    }
    drawText(smallFont, "This product uses the TMDB API but is not endorsed or certified by TMDB.", 575, 787, mutedColor);
}

// =====================================================
// 9. API SEARCH AND RESULT PROCESSING
// =====================================================

std::string ofApp::feedLabel() const {
    const char* labels[] = { "Trending Now", "Popular Movies", "Top Rated", "Upcoming" };
    return labels[feedCategory];
}

void ofApp::loadFeed(int page) {
    if (api.isLoading()) { notification = "Please wait for the current request."; return; }
    if (api.discoverMovies(feedCategory, page)) {
        discoveryFeed = true; currentScreen = Screen::Discover; detailsOpen = false;
        searchPerformed = true; displayPage = 0; inputFocused = false;
        failedPosters.clear(); notification = "Loading " + feedLabel() + "...";
    }
    else notification = api.getError();
}

void ofApp::submitSearch(int page, bool pagination) {
    if (api.isLoading()) return;
    std::string query = pagination ? activeQuery : searchInput.text;
    if (api.searchMovies(query, page)) {
        currentScreen = Screen::Discover; detailsOpen = false; discoveryFeed = false;
        activeQuery = query; searchPerformed = true; displayPage = 0;
        if (!pagination) { genreIndex = 0; sortMode = 0; }
        searchInput.set(query); inputFocused = false; failedPosters.clear();
        notification = "Searching TMDB...";
    }
    else notification = api.getError();
}

void ofApp::urlResponse(
    ofHttpResponse& response
) {

    const std::string name = response.request.name;

    // Process poster image responses
    auto poster = posterRequests.find(name);

    if (poster != posterRequests.end()) {

        std::string path = poster->second;

        if (response.status == 200 &&
            posterCache[path].load(response.data)) {

            // Limit the number of cached images
            if (posterCache.size() > 80) {

                auto oldest = posterCache.begin();

                if (oldest->first == path) {
                    ++oldest;
                }

                if (oldest != posterCache.end()) {
                    posterCache.erase(oldest);
                }
            }

        }
        else {

            posterCache.erase(path);
            failedPosters.insert(path);
        }

        posterRequests.erase(poster);

        return;
    }

    // Process film search responses
    bool wasLoading = api.isLoading();

    api.handleResponse(response);

    if (wasLoading && !api.isLoading()) {

        displayPage = 0;

        if (api.getError().empty()) {

            notification =
                std::to_string(api.getTotalResults()) +
                " films found for \"" +
                (discoveryFeed ? feedLabel() : activeQuery) + "\".";

        }
        else {

            notification = api.getError();
        }

        refreshVisibleMovies();
    }
}

// =====================================================
// 10. FILTERING AND SORTING
// =====================================================

void ofApp::refreshVisibleMovies() {

    const auto& source =
        currentScreen == Screen::Discover
        ? api.getMovies()
        : watchlist.getMovies();

    visibleMovies.clear();

    int selectedGenre =
        genreOptions.empty()
        ? 0
        : genreOptions[genreIndex];

    for (const auto& movie : source) {

        bool matchesGenre =
            selectedGenre == 0 ||
            std::find(
                movie.genreIds.begin(),
                movie.genreIds.end(),
                selectedGenre
            ) != movie.genreIds.end();

        if (matchesGenre) {
            visibleMovies.push_back(movie);
        }
    }

    if (sortMode == 1) {

        std::stable_sort(
            visibleMovies.begin(),
            visibleMovies.end(),
            [](const Movie& a, const Movie& b) {

                return a.voteAverage >
                    b.voteAverage;
            }
        );

    }
    else if (sortMode == 2) {

        std::stable_sort(
            visibleMovies.begin(),
            visibleMovies.end(),
            [](const Movie& a, const Movie& b) {

                return a.popularity >
                    b.popularity;
            }
        );

    }
    else if (sortMode == 3) {

        std::stable_sort(
            visibleMovies.begin(),
            visibleMovies.end(),
            [](const Movie& a, const Movie& b) {

                return a.releaseDate >
                    b.releaseDate;
            }
        );
    }

    displayPage = ofClamp(
        displayPage,
        0,
        getDisplayPageCount() - 1
    );

    requestVisiblePosters();
}

int ofApp::getDisplayPageCount() const {

    return std::max(
        1,
        static_cast<int>(
            (visibleMovies.size() +
                cardsPerPage - 1) / cardsPerPage
            )
    );
}

std::string ofApp::getGenreLabel() const {

    if (genreOptions.empty() ||
        genreIndex == 0) {

        return "All genres";
    }

    auto found = api.getGenres().find(
        genreOptions[genreIndex]
    );

    return found == api.getGenres().end()
        ? "Unknown"
        : found->second;
}

std::string ofApp::getSortLabel() const {

    switch (sortMode) {

    case 1:
        return "Highest rating";

    case 2:
        return "Popularity";

    case 3:
        return "Newest release date";

    default:
        return "Default order";
    }
}

std::string ofApp::getMovieGenres(
    const Movie& movie
) const {

    std::string result;

    for (int id : movie.genreIds) {

        auto genre = api.getGenres().find(id);

        if (genre != api.getGenres().end()) {

            if (!result.empty()) {
                result += ", ";
            }

            result += genre->second;
        }
    }

    return result.empty()
        ? "Genre unavailable"
        : result;
}

std::string ofApp::getRating(
    const Movie& movie
) const {

    if (movie.voteCount == 0) {
        return "Not rated";
    }

    return ofToString(
        movie.voteAverage, 1
    ) + "/10";
}

// =====================================================
// 11. ASYNCHRONOUS POSTER MANAGEMENT
// =====================================================

void ofApp::requestVisiblePosters() {

    int start = displayPage * cardsPerPage;

    for (int i = 0; i < cardsPerPage; ++i) {

        int index = start + i;

        if (index >=
            static_cast<int>(visibleMovies.size())) {

            break;
        }

        requestPoster(visibleMovies[index]);
    }
}

void ofApp::requestPoster(const Movie& movie) {

    if (!movie.hasPoster() ||
        posterCache.count(movie.posterPath) ||
        failedPosters.count(movie.posterPath)) {

        return;
    }

    // Prevent duplicate requests
    for (const auto& request : posterRequests) {

        if (request.second == movie.posterPath) {
            return;
        }
    }

    std::string name =
        "poster_" +
        std::to_string(++posterCounter);

    std::string url =
        api.getPosterUrl(movie.posterPath);

    try {

        int requestId = ofLoadURLAsync(url, name);

        if (requestId >= 0) {

            posterRequests[name] = movie.posterPath;

        }
        else {

            failedPosters.insert(movie.posterPath);
        }

    }
    catch (...) {

        failedPosters.insert(movie.posterPath);
    }
}

// =====================================================
// 12. WATCHLIST AND SCREEN NAVIGATION
// =====================================================

void ofApp::switchScreen(Screen screen) {

    currentScreen = screen;

    detailsOpen = false;
    displayPage = 0;
    genreIndex = 0;
    sortMode = 0;

    inputFocused =
        screen == Screen::Discover;

    notification =
        screen == Screen::Watchlist
        ? "Your saved movie collection."
        : "Discover films using TMDB.";

    refreshVisibleMovies();
}

void ofApp::openMovie(const Movie& movie) {

    selectedMovie = movie;

    detailsOpen = true;
    detailScroll = 0;
    inputFocused = false;

    requestPoster(movie);
}

void ofApp::toggleWatchlist() {

    if (watchlist.contains(selectedMovie.id)) {

        if (watchlist.removeMovie(selectedMovie.id)) {

            notification = "Removed from watchlist.";

        }
        else {

            notification = "Unable to update watchlist.";
        }

    }
    else {

        if (watchlist.addMovie(selectedMovie)) {

            notification = "Film saved successfully.";

        }
        else {

            notification = "Unable to save this film.";
        }
    }

    refreshVisibleMovies();
}

// =====================================================
// 13. RESPONSIVE COORDINATE CONVERSION
// =====================================================

glm::vec2 ofApp::toCanvas(
    float x, float y
) const {

    return glm::vec2(
        (x - offsetX) / scaleFactor,
        (y - offsetY) / scaleFactor
    );
}

// =====================================================
// 14. KEYBOARD INTERACTION
// =====================================================

void ofApp::keyPressed(int key) {

    if (creditsOpen) { if (key == OF_KEY_ESC) creditsOpen = false; return; }
    if (key == OF_KEY_ESC) {

        detailsOpen = false;
        inputFocused = false;

        return;
    }

    if (detailsOpen) {

        if (key == OF_KEY_DOWN) {
            ++detailScroll;
        }

        if (key == OF_KEY_UP) {
            detailScroll =
                std::max(0, detailScroll - 1);
        }

        return;
    }

    if (currentScreen != Screen::Discover ||
        !inputFocused) {

        return;
    }

    if (key == OF_KEY_RETURN) {

        submitSearch();
        return;
    }

    searchInput.key(key);
}

// =====================================================
// 15. MOUSE INTERACTION
// =====================================================

void ofApp::mousePressed(
    int x, int y, int button
) {
    if (button != 0) return;

    glm::vec2 point = toCanvas(x, y);
    if (creditsOpen) { if (ofRectangle(970, 240, 110, 40).inside(point.x, point.y)) creditsOpen = false; return; }

    float mx = point.x;
    float my = point.y;

    if (detailsOpen) {

        if (closeDetails.inside(mx, my)) {

            detailsOpen = false;

        }
        else if (saveMovieButton.inside(mx, my)) {

            toggleWatchlist();

        }
        else if (plotPrevious.inside(mx, my)) {

            detailScroll =
                std::max(0, detailScroll - 1);

        }
        else if (plotNext.inside(mx, my)) {

            ++detailScroll;
        }

        return;
    }

    if (creditsTab.inside(mx, my)) { creditsOpen = true; inputFocused = false; return; }
    if (homeTab.inside(mx, my)) {
        if (!api.isLoading()) { feedCategory = 0; genreIndex = sortMode = 0; searchInput.clear(); loadFeed(); }
        return;
    }
    if (discoverTab.inside(mx, my)) {

        switchScreen(Screen::Discover);
        return;
    }

    if (watchlistTab.inside(mx, my)) {

        switchScreen(Screen::Watchlist);
        return;
    }

    if (currentScreen == Screen::Discover) {

        if (searchBox.inside(mx, my)) {

            inputFocused = true; draggingInput = true;
            searchInput.click(mx - searchBox.x - 16, bodyFont, ofGetKeyPressed(OF_KEY_SHIFT));
            return;
        }

        if (clearSearch.inside(mx, my)) { searchInput.clear(); inputFocused = true; return; }
        if (feedButton.inside(mx, my)) {
            if (!api.isLoading()) { if (discoveryFeed) feedCategory = (feedCategory + 1) % 4; genreIndex = sortMode = 0; searchInput.clear(); loadFeed(); }
            return;
        }
        inputFocused = false;

        if (searchButton.inside(mx, my)) {

            submitSearch();
            return;
        }
    }

    if (genreButton.inside(mx, my) &&
        !genreOptions.empty()) {

        genreIndex =
            (genreIndex + 1) %
            static_cast<int>(genreOptions.size());

        displayPage = 0;

        refreshVisibleMovies();
        return;
    }

    if (sortButton.inside(mx, my)) {

        sortMode = (sortMode + 1) % 4;

        displayPage = 0;

        refreshVisibleMovies();
        return;
    }

    if (clearButton.inside(mx, my)) {

        genreIndex = 0;
        sortMode = 0;
        displayPage = 0;

        refreshVisibleMovies();
        return;
    }

    if (currentScreen == Screen::Discover &&
        api.isLoading()) {

        return;
    }

    if (previousButton.inside(mx, my) &&
        displayPage > 0) {

        --displayPage;
        requestVisiblePosters();
        return;
    }

    if (nextButton.inside(mx, my) &&
        displayPage + 1 < getDisplayPageCount()) {

        ++displayPage;
        requestVisiblePosters();
        return;
    }

    if (currentScreen == Screen::Discover) {

        if (apiNext.inside(mx, my) &&
            api.getCurrentPage() < api.getTotalPages()) {

            if (discoveryFeed) loadFeed(api.getCurrentPage() + 1);
            else submitSearch(api.getCurrentPage() + 1, true);
            return;
        }

        if (apiPrevious.inside(mx, my) &&
            api.getCurrentPage() > 1) {

            // Keep pagination tied to the original query
            if (discoveryFeed) loadFeed(api.getCurrentPage() - 1);
            else submitSearch(api.getCurrentPage() - 1, true);
            return;
        }
    }

    int start = displayPage * cardsPerPage;

    for (int i = 0; i < cardsPerPage; ++i) {

        int index = start + i;

        if (index >=
            static_cast<int>(visibleMovies.size())) {

            break;
        }

        if (getCardBounds(i).inside(mx, my)) {

            openMovie(visibleMovies[index]);
            return;
        }
    }
}

void ofApp::mouseScrolled(
    int x, int y,
    float scrollX, float scrollY
) {

    if (detailsOpen) {

        if (scrollY < 0) {

            ++detailScroll;

        }
        else if (scrollY > 0) {

            detailScroll =
                std::max(0, detailScroll - 1);
        }
    }
}

void ofApp::mouseDragged(int x, int y, int button) {
    if (draggingInput && inputFocused && !detailsOpen) {
        auto p = toCanvas(x, y); searchInput.click(p.x - searchBox.x - 16, bodyFont, true);
    }
}
void ofApp::mouseReleased(int x, int y, int button) { draggingInput = false; }
