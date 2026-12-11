#pragma once
#include <memory>
#include <stdexcept>
#include <string>
#include "Database.h"
#include "Observer.h"

struct ItemState
{
    virtual ~ItemState() = default;

    virtual std::string name() const = 0;
    virtual std::string next() const = 0;
};

template <const char* N, const char* NEXT>
struct S : ItemState
{
    std::string name() const override { return N; }
    std::string next() const override { return NEXT; }
};

inline constexpr char cSub[] = "submitted";
inline constexpr char cOff[] = "offers_ready";
inline constexpr char cSel[] = "selected";
inline constexpr char cPro[] = "in_progress";
inline constexpr char cCom[] = "completed";
inline constexpr char cCan[] = "cancelled";
inline constexpr char cNone[] = "";

inline std::unique_ptr<ItemState> stateFor(const std::string& s)
{
    if (s == "submitted")    return std::make_unique<S<cSub, cOff>>();
    if (s == "offers_ready") return std::make_unique<S<cOff, cNone>>();
    if (s == "selected")     return std::make_unique<S<cSel, cPro>>();
    if (s == "in_progress")  return std::make_unique<S<cPro, cCom>>();
    if (s == "completed")    return std::make_unique<S<cCom, cNone>>();
    if (s == "cancelled")    return std::make_unique<S<cCan, cNone>>();

    throw std::runtime_error("Unknown item status: " + s);
}

inline void changeStatus(long long itemId, int userId, const std::string& st)
{
    db->exec(
        "UPDATE items SET status='" +
        db->esc(st) +
        "' WHERE id=" + std::to_string(itemId)
    );

    subject.notify(itemId, userId, st);
}