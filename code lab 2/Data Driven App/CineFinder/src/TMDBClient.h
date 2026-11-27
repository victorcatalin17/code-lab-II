
#pragma once

#include "ofMain.h"
#include "Movie.h"

#include <string>
#include <vector>
#include <map>

class TMDBClient {
public:
    // Load the API key from the local configuration file
    bool setup();

    // Submit an asynchronous movie search request
    bool searchMovies(const std::string& query, int page = 1);

    bool discoverMovies(int category, int page = 1);

    // Process completed HTTP requests
    void handleResponse(ofHttpResponse& response);

    // Retrieve application data and request status
    const std::vector<Movie>& getMovies() const;
    const std::map<int, std::string>& getGenres() const;

    bool isLoading() const;
    bool isConfigured() const;

    std::string getError() const;

    int getCurrentPage() const;
    int getTotalPages() const;
    int getTotalResults() const;

    // Generate poster image URLs
    std::string getPosterUrl(
        const std::string& posterPath
    ) const;

private:
    std::string apiKey;

    const std::string baseUrl =
        "https://api.themoviedb.org/3";

    const std::string imageBaseUrl =
        "https://image.tmdb.org/t/p/w342";

    std::vector<Movie> movies;
    std::map<int, std::string> genres;

    bool loading = false;
    bool configured = false;

    std::string errorMessage;
    std::string activeRequestName;

    int currentPage = 1;
    int totalPages = 1;
    int totalResults = 0;

    unsigned int requestCounter = 0;

    // Internal helper functions
    std::string urlEncode(
        const std::string& value
    ) const;

    Movie parseMovie(const ofJson& data) const;

    bool startRequest(const std::string& url);
    void initialiseGenres();
};
