
#pragma once

#include "ofMain.h"
#include "Movie.h"

#include <vector>
#include <string>

class Watchlist {
public:

    // Load and save persistent movie records
    bool load();
    bool save() const;

    // Manage saved movies
    bool addMovie(const Movie& movie);
    bool removeMovie(int movieId);

    // Check whether a movie is already saved
    bool contains(int movieId) const;

    // Provide read-only access to saved movies
    const std::vector<Movie>& getMovies() const;

    std::size_t getCount() const;

private:

    std::vector<Movie> savedMovies;

    const std::string fileName = "watchlist.json";

    // JSON conversion functions
    ofJson movieToJson(const Movie& movie) const;

    Movie jsonToMovie(const ofJson& data) const;
};
