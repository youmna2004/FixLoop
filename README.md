<div align="center">

# FixLoop

**Repair, resell or recycle: find the best next step for any item, and track it to completion.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![MySQL](https://img.shields.io/badge/MySQL-8.x-4479A1?logo=mysql&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Windows-0078D6)
![License](https://img.shields.io/badge/license-MIT-green)

</div>

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Getting Started](#getting-started)
- [Usage](#usage)
- [Business Logic](#business-logic)
- [Design Patterns](#design-patterns)
- [API Reference](#api-reference)
- [Database Schema](#database-schema)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Known Limitations](#known-limitations)
- [Roadmap](#roadmap)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgements](#acknowledgements)

---

## Overview

FixLoop helps people keep broken or unwanted items out of the bin. A user lists an item, and the platform categorises it, requests offers from local repair shops, recyclers and buyers, and lets the user choose the best option. Each item is then tracked through a defined lifecycle with a full status history and in-app notifications.

The system consists of a lightweight C++ HTTP backend backed by MySQL and a dependency-free single-page frontend. The codebase also serves as a compact reference implementation of the **Strategy**, **Factory**, **Observer** and **State** design patterns.

## Features

| Area             | Capability                                                                                       |
| ---------------- | ------------------------------------------------------------------------------------------------ |
| Categorisation   | Keyword-based classification into electronics, appliances, furniture, clothing or other.         |
| Offers           | Automatic repair quotes, resale offers and free recycling options from matching providers.       |
| Tracking         | Five-stage lifecycle with an auditable status history for every item.                            |
| Notifications    | In-app updates generated on every status change.                                                 |
| Impact dashboard | Items rescued, money earned and spent, estimated CO₂ saving, and user levels.                    |
| Frontend         | Photo upload with client-side resizing, search, filters, quick-fill examples, provider directory. |

## Architecture

```
┌──────────────────────┐    HTTP / JSON    ┌───────────────────────────────┐    MySQL C API    ┌───────────┐
│  Frontend            │ ◄───────────────► │  C++ Backend                  │ ◄───────────────► │  MySQL    │
│  frontend/index.html │                   │  cpp-httplib + nlohmann/json  │                   │  fixloop  │
└──────────────────────┘                   │                               │                   └───────────┘
                                           │  Strategy · Factory ·         │
                                           │  Observer · State             │
                                           └───────────────────────────────┘
```

The backend serves the static frontend and the JSON API from the same origin on port 8080.

---

## Getting Started

### Prerequisites

| Requirement   | Version / Notes                                                              |
| ------------- | ---------------------------------------------------------------------------- |
| C++ compiler  | C++17 or later (developed with Visual Studio 2022)                           |
| MySQL Server  | 8.x or a compatible server                                                   |
| MySQL C API   | Headers (`mysql.h`) and client library, for example MySQL Connector/C        |

`httplib.h` and `json.hpp` are bundled with the repository.

### 1. Initialise the database

```bash
mysql -u root -p < pattern_project.sql
```

This creates the `fixloop` database and user, all tables, a demo user, and eight seed providers across Cairo, Giza and Alexandria.

### 2. Build

1. Open `FixLoop.sln` in Visual Studio and select the **x64** platform.
2. Add the directory containing `mysql.h` to the project's include paths.
3. Link the MySQL client library (for example `libmysql.lib`).
4. Place `libmysql.dll` beside the executable or on your `PATH`.
5. Build the solution.

> **Note:** `FixLoop.sln` references `FixLoop\FixLoop.vcxproj`, which is not part of this repository. If the project fails to load, create a new *Console App (C++)* project, add all `.cpp` and `.h` files, and apply the settings above.

### 3. Run

Launch the executable from the repository root, or from a directory adjacent to `frontend/`. The server resolves the frontend at `frontend/` or `../frontend/`.

```text
FixLoop running on http://localhost:8080
MySQL connected successfully.
```

---

## Usage

1. Open <http://localhost:8080>.
2. Under **List a new item**, describe the item, select its condition and optionally attach a photo.
3. Select **Find offers**. The item is categorised and offers are generated immediately.
4. Expand the item, review the offers and choose one.
5. Use the item controls to advance its status or cancel it. Progress appears in the history and under **Updates**.

### Quick API example

```bash
curl -X POST http://localhost:8080/api/items \
  -H "Content-Type: application/json" \
  -d '{"title":"Cracked phone screen","description":"Shattered after a fall","condition":"broken"}'
# {"category":"electronics","id":1}

curl http://localhost:8080/api/items/1/offers
```

---

## Business Logic

### Item lifecycle

```text
submitted ──► offers_ready ──► selected ──► in_progress ──► completed
    └──────────────┴──────────────┴──────────────┴────────► cancelled
```

| Transition                        | Trigger                                              |
| --------------------------------- | ---------------------------------------------------- |
| `submitted` → `offers_ready`      | Automatic after offers are generated.                |
| `offers_ready` → `selected`       | User selects an offer.                               |
| `selected` → `in_progress` → `completed` | `POST /api/items/:id/advance`                 |
| any active status → `cancelled`   | `POST /api/items/:id/cancel` (not after completion). |

### Offer eligibility

A provider is considered when its `categories` include the item's category. It is then excluded if:

- it is a **repair** provider and the item is `unused`, or
- it is a **buyer** and the item is `broken` and not in `electronics`.

### Pricing

```text
price = base value × condition factor × provider rate multiplier
```

Prices are rounded to two decimal places.

| Category    | Base value |
| ----------- | ---------: |
| electronics |        200 |
| appliances  |        150 |
| furniture   |        120 |
| clothing    |         40 |
| other       |         50 |

| Offer type           | `broken` | `used_good` | `unused`      |
| -------------------- | -------: | ----------: | ------------- |
| Repair (user pays)   |     0.35 |        0.10 | not offered   |
| Resale (user earns)  |     0.10 |        0.45 | 0.70          |
| Recycle              |     free |        free | free          |

### User levels

| Items rescued | Level       |
| ------------: | ----------- |
|             0 | Starter     |
|            1+ | Fixer       |
|            3+ | Repairer    |
|            6+ | Loop Master |

---

## Design Patterns

| Pattern  | Location            | Responsibility                                                                                     |
| -------- | ------------------- | -------------------------------------------------------------------------------------------------- |
| Strategy | `Prices_strategy.h` | `RepairPrice`, `ResalePrice` and `RecyclePrice` implement the common `PriceStrategy` interface.    |
| Factory  | `Fctory_offer.h`    | `OfferFactory::create()` selects the strategy and builds an `Offer` from the provider type.        |
| Observer | `Observer.h`        | `StatusSubject` notifies `HistoryObserver` (audit log) and `NotifyObserver` (user notifications).  |
| State    | `ItemState.h`       | `stateFor()` returns a state object that exposes its name and the next valid status.               |

---

## API Reference

Base URL: `http://localhost:8080`. All responses are JSON. The optional `user_id` parameter defaults to `1`.

| Method | Endpoint                       | Description                                              |
| ------ | ------------------------------ | -------------------------------------------------------- |
| `POST` | `/api/items`                   | Create an item and generate offers.                      |
| `GET`  | `/api/items`                   | List a user's items, newest first.                       |
| `GET`  | `/api/items/:id/offers`        | List offers for an item with provider details.           |
| `GET`  | `/api/items/:id/history`       | Retrieve the item's status history.                      |
| `POST` | `/api/offers/:id/select`       | Select an offer (only while status is `offers_ready`).   |
| `POST` | `/api/items/:id/advance`       | Advance the item to its next status.                     |
| `POST` | `/api/items/:id/cancel`        | Cancel the item.                                         |
| `GET`  | `/api/notifications`           | Retrieve the 20 most recent notifications.               |
| `GET`  | `/api/stats`                   | Retrieve aggregate statistics for a user.                |
| `GET`  | `/api/providers`               | List providers, highest rated first.                     |

### `POST /api/items`

**Request body**

| Field         | Type   | Required | Notes                                              |
| ------------- | ------ | :------: | -------------------------------------------------- |
| `title`       | string |   Yes    | Used with `description` for categorisation.        |
| `description` | string |    No    |                                                    |
| `condition`   | string |    No    | `broken` (default), `used_good` or `unused`.       |
| `image`       | string |    No    | Data URL. Maximum request size is 8 MB.            |
| `user_id`     | number |    No    | Defaults to `1`.                                   |

**Response** `201 Created`

```json
{ "id": 1, "category": "electronics" }
```

### Error format

```json
{ "error": "Offers can no longer be changed" }
```

| Status | Meaning                                              |
| -----: | ---------------------------------------------------- |
|    400 | Invalid input, for example a missing title.          |
|    404 | Item or offer not found.                             |
|    409 | Action not allowed in the item's current status.     |
|    500 | Unexpected server error.                             |

---

## Database Schema

| Table            | Purpose                                              |
| ---------------- | ---------------------------------------------------- |
| `users`          | Accounts with role `user`, `provider` or `admin`.    |
| `providers`      | Repair, recycle and buyer partners, rates and ETAs.  |
| `items`          | Submitted items, condition, status and photo data.   |
| `offers`         | Generated offers and the user's selection.           |
| `status_history` | Timestamped record of every status change.           |
| `notifications`  | Per-user update messages.                            |

The full definitions are in `pattern_project.sql`. `Pattern_project_2.sql` contains quick inspection queries.

## Configuration

Settings are currently defined in source:

| Setting              | File                  | Default                              |
| -------------------- | --------------------- | ------------------------------------ |
| Database host / port | `Database.h`          | `127.0.0.1:3306`                     |
| Database credentials | `Database.h`          | `fixloop` / `fixloop_pw` / `fixloop` |
| HTTP listen address  | `backend_project.cpp` | `127.0.0.1:8080`                     |
| Max request payload  | `backend_project.cpp` | 8 MB                                 |
| Active user          | `frontend/index.html` | `UID = 1`                            |

## Project Structure

```text
FixLoop/
├── backend_project.cpp      Entry point, routes and server startup
├── Database.h               Thread-safe MySQL wrapper
├── Models.h                 Item, Offer, categorisation, base values
├── Prices_strategy.h        Strategy: pricing algorithms
├── Fctory_offer.h           Factory: offer construction
├── Observer.h               Observer: history and notifications
├── ItemState.h              State: status transitions
├── pattern_project.sql      Schema, database user and seed data
├── Pattern_project_2.sql    Inspection queries
├── frontend/index.html      Single-page UI
├── httplib.h                Third-party: cpp-httplib
├── json.hpp                 Third-party: nlohmann/json
├── LICENSE
└── FixLoop.sln
```

---

## Known Limitations

FixLoop is a demonstration project and is not production-ready as shipped.

- **No authentication or authorisation.** The frontend acts as user `1`, and the API accepts any `user_id`.
- **Hard-coded credentials.** Database settings should move to environment variables or a configuration file.
- **Platform coupling.** `#pragma comment(lib, ...)` and `system("start chrome ...")` are Windows-specific.
- **Dynamic SQL.** Inputs are escaped, but prepared statements would be more robust.
- **Open CORS policy** (`Access-Control-Allow-Origin: *`) is enabled for development convenience.
- **Illustrative data.** Seed providers, base values and CO₂ figures are examples, not market data.

## Roadmap

- [ ] User accounts, sessions and role-based access
- [ ] Prepared statements and connection pooling
- [ ] Provider portal to accept, decline and update jobs
- [ ] Cross-platform build with CMake
- [ ] Automated tests for categorisation and pricing
- [ ] Externalised configuration

## Contributing

Contributions are welcome. To propose a change:

1. Fork the repository and create a feature branch.
2. Keep changes focused and consistent with the existing code style.
3. Verify the build and exercise the affected endpoints.
4. Open a pull request describing the change and its motivation.

## License

Released under the [MIT License](LICENSE).

## Acknowledgements

- [cpp-httplib](https://github.com/yhirose/cpp-httplib) by Yuji Hirose (MIT)
- [JSON for Modern C++](https://github.com/nlohmann/json) by Niels Lohmann (MIT)
