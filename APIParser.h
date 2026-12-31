#pragma once

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include "Secrets.h"
#include <fstream>

struct AircraftSample {
    std::string icao24; //0
    std::string callsign; //1
    float lon = 0.0; //5
    float lat = 0.0; //6
    float baroAlt = 0.0; //7
    bool onGround = false; //8
    float velocity = 0.0; //9 Velocity over ground in m/s. Can be null.
	float track = 0.0; //10 True track in decimal degrees clockwise from north (north=0°). Can be null.
	float verticalRate = 0.0; //11 Vertical rate in m/s, a positive value indicates that the airplane is climbing, a negative value indicates that it descends. Can be null.
	float geoAlt = 0.0; //13 Geometric altitude in meters. Can be null.
};

struct AircraftData {
	float lat;
	float lon;
	float baroAlt;
	float velocity;
	float track;
};

inline std::vector<AircraftSample> aircraftStates;
inline std::vector<AircraftData> aircraftData;

inline size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    const size_t totalSize = size * nmemb;
    auto* buffer = static_cast<std::string*>(userp);
    buffer->append(static_cast<const char*>(contents), totalSize);
    return totalSize;
}

inline std::optional<std::string> HttpGet(const std::string& url) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return std::nullopt;
    }

    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    const CURLcode res = curl_easy_perform(curl);
    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        std::cerr << "Curl error: " << curl_easy_strerror(res) << '\n';
        return std::nullopt;
    }
    if (httpCode < 200 || httpCode >= 300) {
        std::cerr << "HTTP status error: " << httpCode << '\n';
        return std::nullopt;
    }
    return response;
}

inline std::vector<AircraftSample> ParseStatesJson(const std::string& payload) {
    std::vector<AircraftSample> aircraft;

    const auto json = nlohmann::json::parse(payload, nullptr, false);
    if (json.is_discarded() || !json.contains("states") || !json["states"].is_array()) {
        std::cerr << "Invalid JSON schema: missing 'states' array\n";
        return aircraft;
    }

	int timeStamp = json.value("time", 0);
    const auto& states = json["states"];
    aircraft.reserve(states.size());
	float min = std::numeric_limits<float>::max();
	float max = std::numeric_limits<float>::lowest();
    for (const auto& row : states) {
        if (!row.is_array()) {
            continue;
        }
        //if (row[5].is_null() || row[6].is_null()) {
        //    continue;
        //}
        AircraftSample item;
        item.icao24 = row[0].is_string() ? row[0].get<std::string>() : "";
        item.callsign = row[1].is_string() ? row[1].get<std::string>() : "";
        item.lon = row[5].is_number() ? row[5].get<float>() : 0.0f;
        item.lat = row[6].is_number() ? row[6].get<float>() : 0.0f;
        item.baroAlt = row[7].is_number() ? row[7].get<float>() : 0.0f;
        item.onGround = row[8].is_boolean() ? row[8].get<bool>() : false;
        item.velocity = row[9].is_number() ? row[9].get<float>() : 0.0f;
        item.track = row[10].is_number() ? row[10].get<float>() : 0.0f;
        item.verticalRate = row[11].is_number() ? row[11].get<float>() : 0.0f;
        item.geoAlt = row[13].is_number() ? row[13].get<float>() : 0.0f;
		if (item.velocity < min) min = item.velocity;
		if (item.velocity > max) max = item.velocity;
        aircraft.push_back(std::move(item));
    }
    aircraftData.resize(int(aircraft.size()));
	std::cout << "Velocity range: [" << min << ", " << max << "]\n";
    return aircraft;
}

inline void PrintAircraftSample(const AircraftSample& item) {
	std::cout << "ICAO24: " << item.icao24
		<< ", Callsign: " << item.callsign
		<< ", Lon: " << item.lon
		<< ", Lat: " << item.lat
		<< ", BaroAlt: " << item.baroAlt
		<< ", OnGround: " << std::boolalpha << item.onGround
		<< ", Velocity: " << item.velocity
		<< ", Track: " << item.track
		<< ", VerticalRate: " << item.verticalRate
		<< ", GeoAlt: " << item.geoAlt
		<< '\n';
}

inline bool InitAPIParser() {
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
        return false;
    }
    return true;
}



inline bool ParseAPIResponse(const std::string& url = OpenSkyUrlGlobe) {
    const auto body = HttpGet(url);
    if (!body) {
        curl_global_cleanup();
        return false;
    }
    std::ofstream DataFile("data.json");
    DataFile << *body;
    DataFile.close();
	std::cout << "Received response body size: " << body->size() << '\n';
    aircraftStates = ParseStatesJson(*body);
    std::cout << "Parsed aircraft count: " << aircraftStates.size() << '\n';
    //PrintAircraftSample(aircraftStates[0]);

    curl_global_cleanup();
    return true;
}