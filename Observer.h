#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "Database.h"

struct StatusObserver
{
    virtual ~StatusObserver() = default;

    virtual void onChange(
        long long itemId,
        int userId,
        const std::string& status
    ) = 0;
};

struct HistoryObserver : StatusObserver
{
    void onChange(long long id, int, const std::string& st) override
    {
        db->exec(
            "INSERT INTO status_history(item_id,status) VALUES(" +
            std::to_string(id) + ",'" + db->esc(st) + "')"
        );
    }
};

struct NotifyObserver : StatusObserver
{
    void onChange(long long id, int uid, const std::string& st) override
    {
        static const std::map<std::string, std::string> msg =
        {
            {"offers_ready", "New offers are ready for your item."},
            {"selected", "You picked an offer. The provider has been told."},
            {"in_progress", "Your item is being handled."},
            {"completed", "All done. Thanks for giving it a second life."},
            {"cancelled", "Your request was cancelled."}
        };

        auto it = msg.find(st);
        if (it == msg.end())
            return;

        db->exec(
            "INSERT INTO notifications(user_id,message) VALUES(" +
            std::to_string(uid) + ",'" +
            db->esc("Item #" + std::to_string(id) + ": " + it->second) + "')"
        );
    }
};

struct StatusSubject
{
    std::vector<std::unique_ptr<StatusObserver>> obs;

    void notify(long long id, int uid, const std::string& st)
    {
        for (auto& o : obs)
            o->onChange(id, uid, st);
    }
};

inline StatusSubject subject;