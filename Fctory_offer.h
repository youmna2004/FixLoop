#pragma once
#include <memory>
#include <string>
#include "json.hpp"
#include "Models.h"
#include "Prices_strategy.h"

using json = nlohmann::json;

struct OfferFactory
{
    static Offer create(
        const std::string& providerType,
        const json& p,
        const Item& item
    )
    {
        std::unique_ptr<PriceStrategy> s;

        Offer o
        {
            std::stoi(p["id"].get<std::string>()),
            "",
            "",
            0,
            std::stoi(p["avg_days"].get<std::string>())
        };

        double rate = std::stod(p["rate_multiplier"].get<std::string>());

        if (providerType == "repair")
        {
            s = std::make_unique<RepairPrice>();
            o.kind = "repair";
            o.note = "Repair quote, you pay";
        }
        else if (providerType == "buyer")
        {
            s = std::make_unique<ResalePrice>();
            o.kind = "resale";
            o.note = "Buyer offer, you receive";
        }
        else
        {
            s = std::make_unique<RecyclePrice>();
            o.kind = "recycle";
            o.note = "Free drop-off or pickup";
        }

        o.price = ((long long)(s->estimate(item, rate) * 100 + 0.5)) / 100.0;
        return o;
    }
};