#include <fstream>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: api_mapper <PS3_API>\n";
        return 1;
    }

    std::ifstream file("database/api_mapping.json");

    if (!file.is_open()) {
        std::cerr << "Error: Could not open API database.\n";
        return 1;
    }

    json database;

    try {
        file >> database;
    } catch (const json::exception& e) {
        std::cerr << "JSON error: " << e.what() << '\n';
        return 1;
    }

    const std::string api_name = argv[1];

    for (const auto& [category, functions] : database["apis"].items()) {
        if (functions.contains(api_name)) {
            const auto& entry = functions[api_name];

            std::cout << "PS3 API: " << api_name << '\n';
            std::cout << "Category: " << category << '\n';
            std::cout << "Xbox 360 target: "
                      << entry.value("target", "unknown") << '\n';
            std::cout << "Status: "
                      << entry.value("status", "unknown") << '\n';
            std::cout << "Description: "
                      << entry.value("description", "") << '\n';

            return 0;
        }
    }

    std::cout << "Unknown PS3 API: " << api_name << '\n';
    return 2;
}
