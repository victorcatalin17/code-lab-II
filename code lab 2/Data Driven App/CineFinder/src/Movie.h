
#pragma once

#include <string>
#include <vector>

// Represents an individual film retrieved from TMDB
class Movie {
public:
    int id = 0;

    std::string title;
    std::string originalTitle;
    std::string releaseDate;
    std::string overview;
    std::string posterPath;
    std::string backdropPath;
    std::string originalLanguage;

    double voteAverage = 0.0;
    int voteCount = 0;
    double popularity = 0.0;

    std::vector<int> genreIds;

    // Returns the release year for display
    std::string getReleaseYear() const {
        if (releaseDate.length() >= 4) {
            return releaseDate.substr(0, 4);
        }

        return "Unknown";
    }

    // Checks whether a movie poster is available
    bool hasPoster() const {
        return !posterPath.empty();
    }

    // Returns an appropriate description
    std::string getOverview() const {
        if (overview.empty()) {
            return "No plot summary available.";
        }

        return overview;
    }
};
