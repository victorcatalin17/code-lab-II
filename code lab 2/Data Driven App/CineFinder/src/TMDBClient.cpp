
#include "TMDBClient.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <iomanip>
#include <sstream>

namespace {

    // Safely extract a JSON string, including nullable values
    std::string readString(
        const ofJson& data,
        const std::string& key,
        const std::string& fallback = ""
    ) {
        auto it = data.find(key);

        if (it != data.end() && it->is_string()) {
            return it->get<std::string>();
        }

        return fallback;
    }

    // Safely extract numerical JSON values
    template <typename T>
    T readNumber(
        const ofJson& data,
        const std::string& key,
        T fallback
    ) {
        auto it = data.find(key);

        if (it != data.end() && it->is_number()) {
            return it->get<T>();
        }

        return fallback;
    }
}

// Load private API configuration
bool TMDBClient::setup() {

    initialiseGenres();

    configured = false;
    errorMessage.clear();

    try {

        if (!ofFile::doesFileExist("config.json")) {
            errorMessage = "Configuration file is missing.";
            return false;
        }

        ofJson config = ofLoadJson("config.json");

        apiKey = readString(config, "apiKey");

        if (apiKey.empty() ||
            apiKey == "YOUR_TMDB_API_KEY") {

            errorMessage = "Please configure your TMDB API key.";
            return false;
        }

        configured = true;
        return true;

    }
    catch (const std::exception&) {

        errorMessage = "Unable to read API configuration.";
        return false;
    }
}

// Encode search text for safe transmission in a URL
std::string TMDBClient::urlEncode(
    const std::string& value
) const {

    std::ostringstream encoded;

    encoded << std::uppercase << std::hex;

    for (unsigned char character : value) {

        if ((character >= 'A' && character <= 'Z') ||
            (character >= 'a' && character <= 'z') ||
            (character >= '0' && character <= '9') ||
            character == '-' ||
            character == '_' ||
            character == '.' ||
            character == '~') {

            encoded << character;

        }
        else {

            encoded << '%'
                << std::setw(2)
                << std::setfill('0')
                << static_cast<int>(character);
        }
    }

    return encoded.str();
}

// Submit an asynchronous search request
bool TMDBClient::searchMovies(
    const std::string& query,
    int page
) {

    if (!configured) {
        errorMessage = "TMDB API is not configured.";
        return false;
    }

    if (loading) {
        return false;
    }

    const std::string whitespace = " \t\r\n";

    auto first = query.find_first_not_of(whitespace);

    if (first == std::string::npos) {
        errorMessage = "Please enter a film title.";
        return false;
    }

    auto last = query.find_last_not_of(whitespace);

    std::string cleanQuery =
        query.substr(first, last - first + 1);

    if (cleanQuery.length() > 150) {
        errorMessage = "Search text is too long.";
        return false;
    }

    if (page < 1 || page > 500) {
        errorMessage = "Invalid search page.";
        return false;
    }

    errorMessage.clear();

    std::string url =
        baseUrl + "/search/movie"
        + "?api_key=" + urlEncode(apiKey)
        + "&language=en-US"
        + "&include_adult=false"
        + "&query=" + urlEncode(cleanQuery)
        + "&page=" + std::to_string(page);

    return startRequest(url);
}

// Fetch one live discovery category at a time.
bool TMDBClient::discoverMovies(int category, int page) {
    if (!configured) { errorMessage = "TMDB API is not configured."; return false; }
    if (loading || category < 0 || category > 3 || page < 1 || page > 500) return false;
    const char* endpoints[] = { "/trending/movie/day", "/movie/popular", "/movie/top_rated", "/movie/upcoming" };
    return startRequest(baseUrl + endpoints[category] + "?api_key=" + urlEncode(apiKey) + "&language=en-US&page=" + std::to_string(page));
}

bool TMDBClient::startRequest(const std::string& url) {
    errorMessage.clear();
    activeRequestName =
        "movieSearch_" +
        std::to_string(++requestCounter);

    loading = true;

    try {

        int requestId =
            ofLoadURLAsync(url, activeRequestName);

        if (requestId < 0) {
            loading = false;
            errorMessage = "Unable to start the search.";
            return false;
        }

        return true;

    }
    catch (const std::exception&) {

        loading = false;
        errorMessage = "Unable to start the search.";
        return false;
    }
}

// Handle completed asynchronous API requests
void TMDBClient::handleResponse(
    ofHttpResponse& response
) {

    // Ignore requests belonging to other components
    if (response.request.name != activeRequestName) {
        return;
    }

    if (!loading) {
        return;
    }

    loading = false;
    activeRequestName.clear();
    movies.clear();
    currentPage = totalPages = 1;
    totalResults = 0;

    if (response.status != 200) {

        totalResults = 0;
        currentPage = 1;
        totalPages = 1;

        switch (response.status) {

        case 401:
        case 403:
            errorMessage =
                "Authentication failed. Check your API key.";
            break;

        case 429:
            errorMessage =
                "Too many requests. Please try again later.";
            break;

        case 404:
            errorMessage =
                "The requested resource was not found.";
            break;

        default:

            if (response.status <= 0) {
                errorMessage =
                    "Network connection failed. Check your internet.";
            }
            else if (response.status >= 500) {
                errorMessage =
                    "TMDB server error. Please try again.";
            }
            else {
                errorMessage =
                    "API request failed. Status: "
                    + std::to_string(response.status);
            }

            break;
        }

        return;
    }

    try {

        ofJson data = ofJson::parse(
            response.data.getText()
        );

        if (!data.is_object() ||
            !data.contains("results") ||
            !data["results"].is_array()) {

            errorMessage = "Unexpected API response format.";
            return;
        }

        currentPage =
            readNumber<int>(data, "page", 1);

        totalPages = std::max(
            1,
            std::min(
                500,
                readNumber<int>(data, "total_pages", 1)
            )
        );

        totalResults =
            readNumber<int>(data, "total_results", 0);

        for (const auto& item : data["results"]) {

            if (item.is_object() && !item.value("adult", false)) {

                Movie movie = parseMovie(item);

                if (movie.id > 0) {
                    movies.push_back(movie);
                }
            }
        }

        if (movies.empty()) {
            errorMessage =
                "No matching films found. Try another title.";
        }
        else {
            errorMessage.clear();
        }

    }
    catch (const std::exception&) {

        movies.clear();

        currentPage = 1;
        totalPages = 1;
        totalResults = 0;

        errorMessage =
            "Unable to process the movie information.";
    }
}

// Convert JSON movie information into a Movie object
Movie TMDBClient::parseMovie(
    const ofJson& data
) const {

    Movie movie;

    movie.id =
        readNumber<int>(data, "id", 0);

    movie.title =
        readString(data, "title", "Unknown title");

    movie.originalTitle =
        readString(data, "original_title");

    movie.releaseDate =
        readString(data, "release_date");

    movie.overview =
        readString(data, "overview");

    movie.posterPath =
        readString(data, "poster_path");

    movie.backdropPath =
        readString(data, "backdrop_path");

    movie.originalLanguage =
        readString(data, "original_language");

    movie.voteAverage =
        readNumber<double>(data, "vote_average", 0.0);

    movie.voteCount =
        readNumber<int>(data, "vote_count", 0);

    movie.popularity =
        readNumber<double>(data, "popularity", 0.0);

    if (data.contains("genre_ids") &&
        data["genre_ids"].is_array()) {

        for (const auto& genre : data["genre_ids"]) {

            if (genre.is_number_integer()) {
                movie.genreIds.push_back(
                    genre.get<int>()
                );
            }
        }
    }

    return movie;
}

// Initialise commonly used TMDB movie genre identifiers
void TMDBClient::initialiseGenres() {

    genres = {

        {28, "Action"},
        {12, "Adventure"},
        {16, "Animation"},
        {35, "Comedy"},
        {80, "Crime"},
        {99, "Documentary"},
        {18, "Drama"},
        {10751, "Family"},
        {14, "Fantasy"},
        {36, "History"},
        {27, "Horror"},
        {10402, "Music"},
        {9648, "Mystery"},
        {10749, "Romance"},
        {878, "Science Fiction"},
        {10770, "TV Movie"},
        {53, "Thriller"},
        {10752, "War"},
        {37, "Western"}
    };
}

// Construct a poster image URL
std::string TMDBClient::getPosterUrl(
    const std::string& posterPath
) const {

    if (posterPath.empty()) {
        return "";
    }

    return imageBaseUrl + posterPath;
}

// Return retrieved movie records
const std::vector<Movie>&
TMDBClient::getMovies() const {

    return movies;
}

// Return available genre identifiers
const std::map<int, std::string>&
TMDBClient::getGenres() const {

    return genres;
}

bool TMDBClient::isLoading() const {
    return loading;
}

bool TMDBClient::isConfigured() const {
    return configured;
}

std::string TMDBClient::getError() const {
    return errorMessage;
}

int TMDBClient::getCurrentPage() const {
    return currentPage;
}

int TMDBClient::getTotalPages() const {
    return totalPages;
}

int TMDBClient::getTotalResults() const {
    return totalResults;
}
