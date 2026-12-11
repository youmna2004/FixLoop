#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include "httplib.h"
#include "json.hpp"
#include "Database.h"
#include "Models.h"
#include "Prices_strategy.h"
#include "Fctory_offer.h"
#include "Observer.h"
#include "ItemState.h"

using namespace std;
using json = nlohmann::json;

#pragma comment(lib, "Ws2_32.lib")

void reply(httplib::Response& res, const json& j, int code = 200)
{
    res.status = code;
    res.set_content(j.dump(), "application/json");
}

int main()
{
    try
    {
        db = new Db();

        subject.obs.push_back(make_unique<HistoryObserver>());
        subject.obs.push_back(make_unique<NotifyObserver>());

        httplib::Server svr;

        svr.set_default_headers({
            {"Access-Control-Allow-Origin", "*"},
            {"Access-Control-Allow-Headers", "Content-Type"},
            {"Access-Control-Allow-Methods", "GET,POST,OPTIONS"}
            });

        svr.Options(".*", [](const httplib::Request&, httplib::Response& r)
            {
                r.status = 204;
            });

        svr.set_payload_max_length(8 * 1024 * 1024);

        svr.set_exception_handler([](const httplib::Request&, httplib::Response& r, exception_ptr ep)
            {
                string m = "server error";
                try { rethrow_exception(ep); }
                catch (exception& e) { m = e.what(); }
                catch (...) {}

                reply(r, { {"error", m} }, 500);
            });


        svr.Post("/api/items", [](const httplib::Request& req, httplib::Response& res)
            {
                json b = json::parse(req.body);

                int uid = b.value("user_id", 1);
                string title = b.value("title", "");
                string desc = b.value("description", "");
                string cond = b.value("condition", "broken");

                if (title.empty())
                    return reply(res, { {"error", "Title is required"} }, 400);

                if (cond != "broken" && cond != "used_good" && cond != "unused")
                    cond = "broken";

                string cat = categorize(title + " " + desc);

                long long id = db->exec(
                    "INSERT INTO items(user_id,title,description,category,item_condition,image_data) VALUES(" +
                    to_string(uid) + ",'" +
                    db->esc(title) + "','" +
                    db->esc(desc) + "','" +
                    cat + "','" +
                    cond + "','" +
                    db->esc(b.value("image", "")) + "')"
                );

                subject.notify(id, uid, "submitted");

                Item item{ id, cat, cond };

                json providers = db->query(
                    "SELECT * FROM providers WHERE FIND_IN_SET('" + cat + "',categories)"
                );

                for (auto& p : providers)
                {
                    string t = p["type"];

                    if (t == "repair" && cond == "unused")
                        continue;

                    if (t == "buyer" && cond == "broken" && cat != "electronics")
                        continue;

                    Offer o = OfferFactory::create(t, p, item);

                    db->exec(
                        "INSERT INTO offers(item_id,provider_id,kind,price,eta_days,note) VALUES(" +
                        to_string(id) + "," +
                        to_string(o.providerId) + ",'" +
                        o.kind + "'," +
                        to_string(o.price) + "," +
                        to_string(o.etaDays) + ",'" +
                        db->esc(o.note) + "')"
                    );
                }

                changeStatus(id, uid, "offers_ready");
                reply(res, { {"id", id}, {"category", cat} }, 201);
            });


        svr.Get("/api/items", [](const httplib::Request& req, httplib::Response& res)
            {
                string uid = to_string(stoi(req.has_param("user_id") ? req.get_param_value("user_id") : "1"));

                reply(res, db->query(
                    "SELECT id,title,description,category,item_condition,status,image_data,created_at "
                    "FROM items WHERE user_id=" + uid + " ORDER BY id DESC"
                ));
            });


        svr.Get(R"(/api/items/(\d+)/offers)", [](const httplib::Request& req, httplib::Response& res)
            {
                reply(res, db->query(
                    "SELECT o.id,o.kind,o.price,o.eta_days,o.note,o.selected,"
                    "p.name provider,p.city,p.rating "
                    "FROM offers o JOIN providers p ON p.id=o.provider_id "
                    "WHERE o.item_id=" + req.matches[1].str() + " ORDER BY o.kind,o.price"
                ));
            });


        svr.Get(R"(/api/items/(\d+)/history)", [](const httplib::Request& req, httplib::Response& res)
            {
                reply(res, db->query(
                    "SELECT status,changed_at FROM status_history "
                    "WHERE item_id=" + req.matches[1].str() + " ORDER BY id"
                ));
            });


        svr.Post(R"(/api/offers/(\d+)/select)", [](const httplib::Request& req, httplib::Response& res)
            {
                string oid = req.matches[1].str();

                json o = db->query(
                    "SELECT o.item_id,i.user_id,i.status "
                    "FROM offers o JOIN items i ON i.id=o.item_id WHERE o.id=" + oid
                );

                if (o.empty())
                    return reply(res, { {"error", "Offer not found"} }, 404);

                if (o[0]["status"] != "offers_ready")
                    return reply(res, { {"error", "Offers can no longer be changed"} }, 409);

                string iid = o[0]["item_id"];

                db->exec("UPDATE offers SET selected=(id=" + oid + ") WHERE item_id=" + iid);
                changeStatus(stoll(iid), stoi(o[0]["user_id"].get<string>()), "selected");

                reply(res, { {"ok", true} });
            });


        svr.Post(R"(/api/items/(\d+)/advance)", [](const httplib::Request& req, httplib::Response& res)
            {
                string iid = req.matches[1].str();
                json r = db->query("SELECT user_id,status FROM items WHERE id=" + iid);

                if (r.empty())
                    return reply(res, { {"error", "Item not found"} }, 404);

                string nxt = stateFor(r[0]["status"])->next();

                if (nxt.empty())
                    return reply(res, { {"error", "No further step from this status"} }, 409);

                changeStatus(stoll(iid), stoi(r[0]["user_id"].get<string>()), nxt);
                reply(res, { {"status", nxt} });
            });


        svr.Post(R"(/api/items/(\d+)/cancel)", [](const httplib::Request& req, httplib::Response& res)
            {
                string iid = req.matches[1].str();
                json r = db->query("SELECT user_id,status FROM items WHERE id=" + iid);

                if (r.empty())
                    return reply(res, { {"error", "Item not found"} }, 404);

                if (r[0]["status"] == "completed")
                    return reply(res, { {"error", "Already completed"} }, 409);

                if (r[0]["status"] == "cancelled")
                    return reply(res, { {"error", "Already cancelled"} }, 409);

                changeStatus(stoll(iid), stoi(r[0]["user_id"].get<string>()), "cancelled");
                reply(res, { {"status", "cancelled"} });
            });

        // ================= GET NOTIFICATIONS =================
        svr.Get("/api/notifications", [](const httplib::Request& req, httplib::Response& res)
            {
                string uid = to_string(stoi(req.has_param("user_id") ? req.get_param_value("user_id") : "1"));

                reply(res, db->query(
                    "SELECT id,message,created_at FROM notifications "
                    "WHERE user_id=" + uid + " ORDER BY id DESC LIMIT 20"
                ));
            });


        svr.Get("/api/stats", [](const httplib::Request& req, httplib::Response& res)
            {
                string uid = to_string(stoi(req.has_param("user_id") ? req.get_param_value("user_id") : "1"));

                json r = db->query(
                    "SELECT COUNT(DISTINCT i.id) total,"
                    "COUNT(DISTINCT CASE WHEN i.status='completed' THEN i.id END) done,"
                    "COUNT(DISTINCT CASE WHEN o.id IS NOT NULL AND i.status<>'cancelled' THEN i.id END) rescued,"
                    "COALESCE(SUM(CASE WHEN o.kind='resale' AND i.status<>'cancelled' THEN o.price END),0) earned,"
                    "COALESCE(SUM(CASE WHEN o.kind='repair' AND i.status<>'cancelled' THEN o.price END),0) spent,"
                    "COALESCE(SUM(CASE WHEN o.id IS NULL OR i.status='cancelled' THEN 0 ELSE "
                    "CASE i.category WHEN 'electronics' THEN 20 WHEN 'appliances' THEN 15 "
                    "WHEN 'furniture' THEN 12 WHEN 'clothing' THEN 6 ELSE 3 END END),0) co2 "
                    "FROM items i "
                    "LEFT JOIN offers o ON o.item_id=i.id AND o.selected=1 "
                    "WHERE i.user_id=" + uid
                );

                if (r.empty())
                    return reply(res, json::object());

                reply(res, r[0]);
            });


        svr.Get("/api/providers", [](const httplib::Request&, httplib::Response& res)
            {
                reply(res, db->query(
                    "SELECT id,name,type,categories,city,rating,avg_days "
                    "FROM providers ORDER BY rating DESC"
                ));
            });
        svr.set_mount_point("/", findFrontendPath());

        cout << "FixLoop running on http://localhost:8080" << endl;
        cout << "MySQL connected successfully." << endl;

        system("start chrome http://localhost:8080");

        if (!svr.listen("127.0.0.1", 8080))
            throw runtime_error("Failed to start server on port 8080.");
    }
    catch (const exception& e)
    {
        cerr << "Error: " << e.what() << endl;
        delete db;
        db = nullptr;
        return 1;
    }

    delete db;
    db = nullptr;
    return 0;
}