
#include "Watchlist.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <utility>

// Load previously saved movies
bool Watchlist::load() {

    savedMovies.clear();

    try {

        if (!ofFile::doesFileExist(fileName)) {
            return true;
        }

        ofJson data = ofLoadJson(fileName);

        if (!data.is_array()) {
            return false;
        }

        std::vector<Movie> loadedMovies;

        for (const auto& item : data) {

            if (!item.is_object()) {
                continue;
            }

            Movie movie = jsonToMovie(item);

            if (movie.id <= 0) {
                continue;
            }

            auto duplicate = std::find_if(
                loadedMovies.begin(),
                loadedMovies.end(),
                [&movie](const Movie& existing) {
                    return existing.id == movie.id;
                }
            );

            if (duplicate == loadedMovies.end()) {
                loadedMovies.push_back(movie);
            }
        }

        savedMovies = std::move(loadedMovies);

        return true;

    }
    catch (const std::exception&) {

        savedMovies.clear();

        return false;
    }
}

// Save watchlist data to a local JSON file
bool Watchlist::save() const {

    try {

        ofJson data = ofJson::array();

        for (const auto& movie : savedMovies) {
            data.push_back(movieToJson(movie));
        }

        std::ofstream output(
            ofToDataPath(fileName, true)
        );

        if (!output.is_open()) {
            return false;
        }

        output << data.dump(4);

        output.close();

        return !output.fail();

    }
    catch (const std::exception&) {

        return false;
    }
}

// Add a movie while preventing duplicate records
bool Watchlist::addMovie(const Movie& movie) {

    if (movie.id <= 0 || contains(movie.id)) {
        return false;
    }

    savedMovies.push_back(movie);

    if (!save()) {

        savedMovies.pop_back();

        return false;
    }

    return true;
}

// Remove an existing saved movie
bool Watchlist::removeMovie(int movieId) {

    auto position = std::find_if(
        savedMovies.begin(),
        savedMovies.end(),
        [movieId](const Movie& movie) {
            return movie.id == movieId;
        }
    );

    if (position == savedMovies.end()) {
        return false;
    }

    auto previousMovies = savedMovies;

    savedMovies.erase(position);

    if (!save()) {

        savedMovies = previousMovies;

        return false;
    }

    return true;
}

// Check whether a movie is already in the watchlist
bool Watchlist::contains(int movieId) const {

    return std::any_of(
        savedMovies.begin(),
        savedMovies.end(),
        [movieId](const Movie& movie) {
            return movie.id == movieId;
        }
    );
}

// Return saved movie records
const std::vector<Movie>&
Watchlist::getMovies() const {

    return savedMovies;
}

// Return the number of saved movies
std::size_t Watchlist::getCount() const {

    return savedMovies.size();
}

// Serialise a Movie object into JSON
ofJson Watchlist::movieToJson(
    const Movie& movie
) const {

    return ofJson{

        {"id", movie.id},
        {"title", movie.title},
        {"original_title", movie.originalTitle},
        {"release_date", movie.releaseDate},
        {"overview", movie.overview},
        {"poster_path", movie.posterPath},
        {"backdrop_path", movie.backdropPath},
        {"original_language", movie.originalLanguage},
        {"vote_average", movie.voteAverage},
        {"vote_count", movie.voteCount},
        {"popularity", movie.popularity},
        {"genre_ids", movie.genreIds}
    };
}

// Deserialise JSON data into a Movie object
Movie Watchlist::jsonToMovie(
    const ofJson& data
) const {

    Movie movie;

    movie.id =
        data.value("id", 0);

    movie.title =
        data.value("title", std::string("Unknown title"));

    movie.originalTitle =
        data.value("original_title", std::string());

    movie.releaseDate =
        data.value("release_date", std::string());

    movie.overview =
        data.value("overview", std::string());

    movie.posterPath =
        data.value("poster_path", std::string());

    movie.backdropPath =
        data.value("backdrop_path", std::string());

    movie.originalLanguage =
        data.value("original_language", std::string());

    movie.voteAverage =
        data.value("vote_average", 0.0);

    movie.voteCount =
        data.value("vote_count", 0);

    movie.popularity =
        data.value("popularity", 0.0);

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
