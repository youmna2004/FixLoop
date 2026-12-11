#pragma once
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

inline std::string findFrontendPath()
{
    if (fs::exists("frontend/index.html"))
        return "frontend";

    if (fs::exists("../frontend/index.html"))
        return "../frontend";

    throw std::runtime_error("Frontend folder was not found.");
}

inline std::string categorize(std::string text)
{
    static const std::map<std::string, std::vector<std::string>> kw =
    {
        {"electronics", {"phone", "laptop", "tv", "screen", "charger",
                         "tablet", "camera", "headphone", "console"}},

        {"appliances", {"fridge", "washer", "microwave", "oven",
                        "kettle", "fan", "blender", "heater", "vacuum"}},

        {"furniture", {"chair", "table", "sofa", "desk", "shelf",
                       "bed", "cabinet", "wardrobe"}},

        {"clothing", {"shirt", "jacket", "dress", "shoes", "jeans",
                      "bag", "coat", "zipper"}}
    };

    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char ch)
        {
            return static_cast<char>(std::tolower(ch));
        });

    std::string best = "other";
    int bestScore = 0;

    for (const auto& [cat, words] : kw)
    {
        int s = 0;
        for (const auto& w : words)
        {
            if (text.find(w) != std::string::npos)
                s++;
        }

        if (s > bestScore)
        {
            bestScore = s;
            best = cat;
        }
    }

    return best;
}

struct Item
{
    long long id;
    std::string category, condition;

    double baseValue() const
    {
        static const std::map<std::string, double> v =
        {
            {"electronics", 200},
            {"appliances", 150},
            {"furniture", 120},
            {"clothing", 40},
            {"other", 50}
        };

        auto it = v.find(category);
        return it == v.end() ? 50 : it->second;
    }
};

struct Offer
{
    int providerId;
    std::string kind, note;
    double price;
    int etaDays;
};