#pragma once
#include "Models.h"
struct PriceStrategy
{
    virtual ~PriceStrategy() = default;

    virtual double estimate(
        const Item& item,
        double providerRate
    ) const = 0;
};

struct RepairPrice : PriceStrategy
{
    double estimate(const Item& i, double r) const override
    {
        double f = i.condition == "broken" ? 0.35 : 0.10;
        return i.baseValue() * f * r;
    }
};

struct ResalePrice : PriceStrategy
{
    double estimate(const Item& i, double r) const override
    {
        double f = i.condition == "broken"
            ? 0.10
            : (i.condition == "used_good" ? 0.45 : 0.70);

        return i.baseValue() * f * r;
    }
};

struct RecyclePrice : PriceStrategy
{
    double estimate(const Item&, double) const override
    {
        return 0.0;
    }
};