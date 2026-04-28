#include "InventoryManager.h"
#include "Warehouse.h"
#include "WarehouseNetwork.h"
#include "Electronics.h"
#include "Food.h"

#include "imgui.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"

// On Windows, windows.h must precede OpenGL headers.
#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#endif

#include <SDL.h>
#include <SDL_opengl.h>

#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <functional>
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cctype>
#include <thread>
#include <mutex>
#include <atomic>
#include <random>
#include <ctime>

namespace {

// -- Timing --------------------------------------------------------------------
static Uint32 g_t0 = 0;
float T() { return (float)(SDL_GetTicks() - g_t0) * 0.001f; }

// -- Thread colours ------------------------------------------------------------
static const ImU32 kTC[8] = {
    IM_COL32(166,227,161,240), IM_COL32(137,180,250,240),
    IM_COL32(250,179,135,240), IM_COL32(203,166,247,240),
    IM_COL32(148,226,213,240), IM_COL32(243,139,168,240),
    IM_COL32(249,226,175,240), IM_COL32(180,190,254,240),
};

static const int LOW_STOCK      = 8;
static const int MAX_LOG        = 800;
static const int LOW_EXPIRY_DAYS = 7;   // warn when expiry is within this many days

// -- Date helpers --------------------------------------------------------------
static std::string todayDateStr() {
    time_t nowT = time(nullptr);
    struct tm* t = localtime(&nowT);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", t);
    return buf;
}
// Returns days until expiry (negative = already expired).
static int daysUntilExpiry(const std::string& expiryDate) {
    if (expiryDate.size() < 10) return 9999;
    struct tm exp = {};
    exp.tm_year = std::stoi(expiryDate.substr(0, 4)) - 1900;
    exp.tm_mon  = std::stoi(expiryDate.substr(5, 2)) - 1;
    exp.tm_mday = std::stoi(expiryDate.substr(8, 2));
    time_t expT = mktime(&exp);
    time_t nowT = time(nullptr);
    return (int)(difftime(expT, nowT) / 86400.0);
}

// -- Log colours ---------------------------------------------------------------
static const ImVec4 kIMCol  = {0.54f,0.71f,0.98f,1.f};
static const ImVec4 kWHCol  = {0.65f,0.89f,0.63f,1.f};
static const ImVec4 kNTCol  = {0.80f,0.65f,0.97f,1.f};
static const ImVec4 kOKCol  = {0.65f,0.89f,0.63f,1.f};
static const ImVec4 kErrCol = {0.95f,0.55f,0.66f,1.f};
static const ImVec4 kSysCol = {0.73f,0.76f,0.87f,1.f};

// -- Worker target (mixed-target simulation) -----------------------------------
enum class WTarget { IM, NETWORK, WAREHOUSE };

// -- Thread-safe event queue ---------------------------------------------------
struct WEvent { float t; int tid, pid; bool ok; int stockNow; };

class EQ {
    std::mutex mtx; std::vector<WEvent> buf;
public:
    void push(WEvent e) { std::lock_guard<std::mutex> g(mtx); buf.push_back(e); }
    std::vector<WEvent> drain() {
        std::lock_guard<std::mutex> g(mtx);
        std::vector<WEvent> o; o.swap(buf); return o;
    }
};

// -- Per-thread record ---------------------------------------------------------
struct WRec {
    bool  done = false;
    float tS = 0, tE = 0;
    int   ops = 0;
    std::vector<float> ot;
    std::string label;   // "IM", "NET", or warehouse ID (e.g. "WH-E1")
    WTarget target = WTarget::IM;
};

// -- Concurrency state ---------------------------------------------------------
struct CState {
    bool  running = false;
    float tS      = 0;
    std::vector<WRec> workers;
    int   cfgT   = 5;   // rubric: >= 5 threads
    int   cfgOps = 20;
};

// -- Log line ------------------------------------------------------------------
struct LLine { float t; ImVec4 col; std::string s; };

// -- Order line (one item in a multi-item order) --------------------------------
struct OrderLine { int pidIdx = 0; int qty = 1; };

// -- Operations input state ----------------------------------------------------
struct OState {
    // Place Order - multi-item, combo-driven
    std::vector<OrderLine> orderLines{ OrderLine{} };

    // IM - Add Product
    int  iaType = 0;
    char iaId[32]="10", iaName[128]="Product", iaPrice[32]="99.99", iaQty[32]="10";
    bool iaSpec = false;
    char iaWar[32]="12", iaManuf[128]="Generic", iaExp[64]="2027-01-01", iaDisc[32]="0.0";

    // IM - Remove / Find / Restock / Category
    char irId[32]="1", ifId[32]="1";
    char irsId[32]="1", irsQty[32]="10";
    char isCat[64]="Electronics";

    // IM - Update
    int  iuType = 0;
    char iuTgt[32]="1", iuName[128]="Updated", iuPrice[32]="99.99", iuQty[32]="10";
    bool iuSpec = false;
    char iuWar[32]="12", iuManuf[128]="Generic", iuExp[64]="2027-01-01", iuDisc[32]="0.0";

    // WH
    int  whIdx         = 0;
    int  whOrderPidIdx = 0;
    int  whOrderQty    = 1;
    int  waType = 0;
    char waId[32]="301", waName[128]="New", waPrice[32]="50.00", waQty[32]="10";
    bool waSpec = false;
    char waWar[32]="12", waManuf[128]="Generic", waExp[64]="2027-01-01", waDisc[32]="0.0";
    char wpId[32]="101";

    // NET
    int  netOrderPidIdx = 0;
    int  netOrderQty    = 1;
    char nqWhId[64]="WH-E1", nqPid[32]="101";
    char naId[64]="WH-G1", naName[128]="General Store";
    char naLoc[128]="Cape Town";
    int  naType = 2;
    char naCap[32]="100";
};

// -- Forward declaration -------------------------------------------------------
void runWorker(int, WTarget, InventoryManager*, WarehouseNetwork*, std::string,
               EQ*, std::atomic<bool>*, std::atomic<int>*, int, std::vector<int>);

// -- Application state ---------------------------------------------------------
struct App {
    OState ops;
    CState cs;
    std::vector<LLine> log;
    bool   logBot           = false;
    float  leftPanelW       = 295.f;   // user-resizable
    float  rightPanelW      = 270.f;   // user-resizable
    Uint32 nextExpiryCheck  = 0;       // SDL_GetTicks() target for next auto-check

    EQ                       eq;
    std::vector<std::thread> threads;
    std::atomic<bool>        stop{false};
    std::atomic<int>         active{0};

    void addLog(const std::string& s, ImVec4 col = {0.80f,0.88f,1.f,1.f}) {
        log.push_back({T(), col, s});
        if ((int)log.size() > MAX_LOG)
            log.erase(log.begin(), log.begin() + (int)log.size() - MAX_LOG);
        logBot = true;
    }
    void logBlock(const std::string& hdr, const std::string& block, ImVec4 col) {
        addLog(hdr, col);
        std::istringstream ss(block);
        std::string line;
        while (std::getline(ss, line))
            if (!line.empty()) addLog("  " + line, {col.x, col.y, col.z, 0.70f});
    }

    void drain(InventoryManager& mgr) {
        auto ev = eq.drain();
        float now = T();
        for (auto& e : ev) {
            if (e.pid == -1) {
                if (e.tid < (int)cs.workers.size()) {
                    cs.workers[e.tid].done = true;
                    cs.workers[e.tid].tE   = e.t;
                }
            } else {
                if (e.tid < (int)cs.workers.size()) {
                    auto& w = cs.workers[e.tid];
                    ++w.ops;
                    if ((int)w.ot.size() < 400) w.ot.push_back(e.t);
                }
                // Format: Thread ID, target, product, success/failure, stock
                std::string pname = std::to_string(e.pid);
                if (auto p = mgr.findProductByID(e.pid)) pname = p->getProductName();
                const char* lbl = (e.tid < (int)cs.workers.size())
                                  ? cs.workers[e.tid].label.c_str() : "?";
                char buf[180];
                snprintf(buf, 180, "[T%d/%s] 1 Unit of %d %s has %s  (stock: %d)",
                         e.tid, lbl, e.pid, pname.c_str(),
                         e.ok ? "Succeeded" : "Failed", e.stockNow);
                addLog(buf, e.ok ? kOKCol : kErrCol);
            }
        }
        (void)now; // suppress unused warning
        if (cs.running && active.load() == 0) {
            cs.running = false;
            for (auto& t : threads) if (t.joinable()) t.join();
            addLog("Simulation complete.", kSysCol);
        }
    }

    void startSim(InventoryManager& mgr, WarehouseNetwork& net) {
        stop.store(true);
        for (auto& t : threads) if (t.joinable()) t.join();
        threads.clear(); active.store(0); stop.store(false);

        if (cs.cfgT   < 5) cs.cfgT   = 5;
        if (cs.cfgOps < 1) cs.cfgOps = 1;

        // Build per-target product-ID lists
        std::vector<int> pidsIM;
        for (auto& p : mgr.getInventory()) pidsIM.push_back(p->getProductID());
        if (pidsIM.empty()) {
            addLog("Error: IM Inventory is empty - add products before simulating.", kErrCol);
            cs.running = false; return;
        }

        std::vector<int> pidsNet;
        for (auto& p : net.getAllProducts()) pidsNet.push_back(p->getProductID());
        if (pidsNet.empty()) pidsNet = pidsIM;

        auto allWH = net.getAllWarehouses();

        cs.running = true; cs.tS = T();
        cs.workers.assign(cs.cfgT, WRec{});

        int whRR = 0; // warehouse round-robin index
        for (int i = 0; i < cs.cfgT; ++i) {
            auto& w   = cs.workers[i];
            w.tS      = cs.tS;

            WTarget     tgt   = WTarget::IM;
            std::string whID;
            std::vector<int> pids = pidsIM;

            int slot = i % 3;
            if (slot == 0) {
                tgt  = WTarget::IM;
                w.label = "IM";
            } else if (slot == 1) {
                tgt  = WTarget::NETWORK;
                pids = pidsNet;
                w.label = "NET";
            } else {
                tgt = WTarget::WAREHOUSE;
                if (!allWH.empty()) {
                    auto wh = allWH[whRR % allWH.size()];
                    whID = wh->getID();
                    auto wp = wh->listAllProducts();
                    pids.clear();
                    for (auto& p : wp) pids.push_back(p->getProductID());
                    if (pids.empty()) pids = pidsIM;
                    ++whRR;
                }
                w.label = whID.empty() ? "WH" : whID;
            }
            w.target = tgt;

            threads.emplace_back(runWorker, i, tgt, &mgr, &net, whID,
                                 &eq, &stop, &active, cs.cfgOps, pids);
        }
    }

    void stopSim() {
        stop.store(true);
        for (auto& t : threads) if (t.joinable()) t.join();
        threads.clear(); active.store(0); cs.running = false;
    }

    ~App() { stopSim(); }
};

// -- Worker (mixed-target) -----------------------------------------------------
// target == IM        → calls InventoryManager::processOrder
// target == NETWORK   → calls WarehouseNetwork::processOrder (routes to owning WH)
// target == WAREHOUSE → calls Warehouse::processOrder directly on the named warehouse
void runWorker(int tid, WTarget target,
               InventoryManager* mgr, WarehouseNetwork* net, std::string whID,
               EQ* q, std::atomic<bool>* stop, std::atomic<int>* act,
               int nops, std::vector<int> pids)
{
    ++(*act);
    std::mt19937 rng((unsigned)(SDL_GetTicks() + (unsigned)tid * 999983u));

    // Pre-resolve warehouse pointer for WAREHOUSE target (avoids per-op network scan)
    std::shared_ptr<Warehouse> wh;
    if (target == WTarget::WAREHOUSE && net)
        wh = net->getWarehouse(whID);

    for (int i = 0; i < nops && !stop->load(); ++i) {
        int  pid      = pids[rng() % pids.size()];
        bool ok       = false;
        int  stockNow = 0;

        if (target == WTarget::IM) {
            // IM: infer success from monotonic counter snapshot
            int scBefore = mgr->getSuccessfulOrderCount();
            mgr->processOrder(pid, 1);
            ok = mgr->getSuccessfulOrderCount() > scBefore;
            if (auto p = mgr->findProductByID(pid)) stockNow = p->getQuantity();

        } else if (target == WTarget::NETWORK) {
            // NETWORK: processOrder returns bool directly
            ok = net->processOrder(pid, 1);
            if (auto p = net->findProduct(pid)) stockNow = p->getQuantity();

        } else {
            // WAREHOUSE: direct call on a specific warehouse
            if (wh) {
                ok = wh->processOrder(pid, 1);
                if (auto p = wh->getProduct(pid)) stockNow = p->getQuantity();
            }
        }

        q->push({T(), tid, pid, ok, stockNow});
        std::this_thread::yield();
    }
    --(*act);
    q->push({T(), tid, -1, false, 0});
}

// -- Expiry check --------------------------------------------------------------
// Scans IM inventory for expired Food products and removes them from both
// InventoryManager and the warehouse that holds them in the network.
void checkExpiry(App& app, InventoryManager& mgr, WarehouseNetwork& net) {
    std::string today = todayDateStr();
    auto products = mgr.getInventory();
    int  removed  = 0;

    for (auto& p : products) {
        Food* food = dynamic_cast<Food*>(p.get());
        if (!food) continue;
        if (food->getExpirationDate() >= today) continue;  // not expired

        int         pid   = p->getProductID();
        std::string pname = p->getProductName();
        std::string exp   = food->getExpirationDate();

        // Remove from the warehouse first (while findWarehouseWithProduct still works)
        if (Warehouse* wh = net.findWarehouseWithProduct(pid))
            wh->removeProduct(pid);

        // Remove from InventoryManager
        try { mgr.removeProduct(pid); } catch (...) {}

        char buf[240];
        snprintf(buf, 240, "EXPIRED [%s]: Removed ID %d %s from inventory.",
                 exp.c_str(), pid, pname.c_str());
        app.addLog(buf, kErrCol);
        ++removed;
    }

    if (removed > 0) {
        char buf[80];
        snprintf(buf, 80, "Expiry check complete: %d product(s) removed.", removed);
        app.addLog(buf, kSysCol);
    }
}

// -- Helpers -------------------------------------------------------------------
std::string captureOut(std::function<void()> fn) {
    std::ostringstream oss;
    std::streambuf* old = std::cout.rdbuf(oss.rdbuf());
    fn(); std::cout.rdbuf(old);
    return oss.str();
}

bool isBlank(const char* s) {
    if (!s) return true;
    while (*s) {
        if (!std::isspace((unsigned char)*s)) return false;
        ++s;
    }
    return true;
}

bool parseIntStrict(const char* s, int& out) {
    if (isBlank(s)) return false;
    char* end = nullptr;
    errno = 0;
    long value = std::strtol(s, &end, 10);
    while (end && std::isspace((unsigned char)*end)) ++end;
    if (errno == ERANGE || !end || *end != '\0' || value < INT_MIN || value > INT_MAX)
        return false;
    out = (int)value;
    return true;
}

bool parseDoubleStrict(const char* s, double& out) {
    if (isBlank(s)) return false;
    char* end = nullptr;
    errno = 0;
    double value = std::strtod(s, &end);
    while (end && std::isspace((unsigned char)*end)) ++end;
    if (errno == ERANGE || !end || *end != '\0' || !std::isfinite(value))
        return false;
    out = value;
    return true;
}

void logFieldError(App& app, const char* ctx, const char* field,
                   const char* detail) {
    app.addLog("Error [" + std::string(ctx) + "]: " + field + " " + detail + ".", kErrCol);
}

bool readIntField(const char* raw, int& out, App& app, const char* ctx,
                  const char* field, int minValue, int maxValue = INT_MAX) {
    if (!parseIntStrict(raw, out)) {
        logFieldError(app, ctx, field, "must be a whole number");
        return false;
    }
    if (out < minValue || out > maxValue) {
        char msg[96];
        if (maxValue == INT_MAX) snprintf(msg, sizeof(msg), "must be >= %d", minValue);
        else snprintf(msg, sizeof(msg), "must be between %d and %d", minValue, maxValue);
        logFieldError(app, ctx, field, msg);
        return false;
    }
    return true;
}

bool readDoubleField(const char* raw, double& out, App& app, const char* ctx,
                     const char* field, double minValue, double maxValue) {
    if (!parseDoubleStrict(raw, out)) {
        logFieldError(app, ctx, field, "must be a valid number");
        return false;
    }
    if (out < minValue || out > maxValue) {
        char msg[96];
        snprintf(msg, sizeof(msg), "must be between %.2f and %.2f", minValue, maxValue);
        logFieldError(app, ctx, field, msg);
        return false;
    }
    return true;
}

bool validDateISO(const char* s) {
    if (!s || std::strlen(s) != 10) return false;
    return std::isdigit((unsigned char)s[0]) && std::isdigit((unsigned char)s[1]) &&
           std::isdigit((unsigned char)s[2]) && std::isdigit((unsigned char)s[3]) &&
           s[4] == '-' &&
           std::isdigit((unsigned char)s[5]) && std::isdigit((unsigned char)s[6]) &&
           s[7] == '-' &&
           std::isdigit((unsigned char)s[8]) && std::isdigit((unsigned char)s[9]);
}

struct PInput {
    int id = 0;
    int qty = 0;
    int warranty = 0;
    double price = 0.0;
    double discount = 0.0;
};

bool validateProductInput(App& app, const char* ctx, int type, bool needsId,
                          const char* id, const char* name, const char* price,
                          const char* qty, const char* war, const char* manuf,
                          const char* exp, const char* disc, PInput& out) {
    if (needsId && !readIntField(id, out.id, app, ctx, "ID", 1)) return false;
    if (isBlank(name)) {
        logFieldError(app, ctx, "Name", "cannot be empty");
        return false;
    }
    if (!readDoubleField(price, out.price, app, ctx, "Price", 0.0, 1000000000.0)) return false;
    if (!readIntField(qty, out.qty, app, ctx, "Quantity", 0)) return false;

    if (type == 0) {
        if (!readIntField(war, out.warranty, app, ctx, "Warranty", 0)) return false;
        if (isBlank(manuf)) {
            logFieldError(app, ctx, "Manufacturer", "cannot be empty");
            return false;
        }
    } else {
        if (!validDateISO(exp)) {
            logFieldError(app, ctx, "Expiry", "must use YYYY-MM-DD format");
            return false;
        }
        if (!readDoubleField(disc, out.discount, app, ctx, "Discount", 0.0, 1.0)) return false;
    }
    return true;
}

std::shared_ptr<Product> buildProd(int type,
    const char* id, const char* name, const char* price, const char* qty,
    bool special, const char* war, const char* manuf, const char* exp, const char* disc)
{
    int    i = std::atoi(id);
    double p = std::atof(price);
    int    q = std::atoi(qty);
    if (type == 0)
        return std::make_shared<Electronics>(i, name, p, q, "Electronics",
                                             special, std::atoi(war), manuf);
    return std::make_shared<Food>(i, name, p, q, "Food", special, exp, std::atof(disc));
}

// One-line product description used in the output log
std::string prodLine(const Product* p) {
    char buf[160];
    snprintf(buf, 160, "ID %-3d | %-20s | %-12s | R%-8.2f | Qty: %d",
             p->getProductID(), p->getProductName().c_str(),
             p->getCategory().c_str(), p->calculateFinalPrice(), p->getQuantity());
    return buf;
}

// Combo label: "[ID] Name  (stock: N)" — no padding so nothing gets clipped
std::string prodComboLabel(const Product* p) {
    char buf[100];
    snprintf(buf, 100, "[%d] %s  (stock: %d)",
             p->getProductID(), p->getProductName().c_str(), p->getQuantity());
    return buf;
}

const char* whTypeName(WarehouseType t) {
    switch (t) {
        case WarehouseType::ELECTRONICS: return "ELECTRONICS";
        case WarehouseType::FOOD:        return "FOOD";
        case WarehouseType::GENERAL:     return "GENERAL";
    }
    return "UNKNOWN";
}

void prodForm(int& type, char* id, char* name, char* price, char* qty,
              bool& special, char* war, char* manuf, char* exp, char* disc,
              bool showId = true)
{
    static const char* pt[] = {"Electronics", "Food"};
    ImGui::SetNextItemWidth(-1); ImGui::Combo("Type##pf",  &type, pt, 2);
    if (showId) { ImGui::SetNextItemWidth(-1); ImGui::InputText("ID##pf",    id,    32); }
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Name##pf",   name,  128);
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Price##pf",  price,  32);
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Qty##pf",    qty,    32);
    ImGui::Checkbox("Special Handling##pf", &special);
    if (type == 0) {
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Warranty (mo)##pf", war,   32);
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Manufacturer##pf",  manuf, 128);
    } else {
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Expiry##pf",         exp,  64);
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Discount 0-1##pf",   disc, 32);
    }
}

bool execBtn(const char* lbl) {
    ImGui::PushStyleColor(ImGuiCol_Button,        {0.31f,0.32f,0.39f,1.f});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.54f,0.71f,0.98f,0.75f});
    bool r = ImGui::Button(lbl, {-1, 26});
    ImGui::PopStyleColor(2);
    return r;
}

bool validateQty(int qty, App& app, const char* ctx) {
    if (qty >= 1) return true;
    char buf[80]; snprintf(buf, 80, "Error [%s]: Quantity must be >= 1", ctx);
    app.addLog(buf, kErrCol); return false;
}

// -- Sample data ---------------------------------------------------------------
// All products live in warehouses; InventoryManager is wired from the network.
// Warehouse → WarehouseNetwork → InventoryManager (shared_ptr to same objects).
void populateSampleNetwork(WarehouseNetwork& net) {
    // WH-E1: Electronics only (14 products — IDs 1-9 + 101-105)
    auto whe = std::make_shared<Warehouse>("WH-E1","Electronics Hub","Johannesburg",
                                           WarehouseType::ELECTRONICS, 300);
    whe->addProduct(std::make_shared<Electronics>(  1,"Laptop",        1200.00,40,"Electronics",false,24,"Dell"));
    whe->addProduct(std::make_shared<Electronics>(  2,"Smartphone",     800.00,18,"Electronics",false,12,"Samsung"));
    whe->addProduct(std::make_shared<Electronics>(  3,"Headphones",     120.00, 5,"Electronics",false, 6,"Sony"));
    whe->addProduct(std::make_shared<Electronics>(  4,"Tablet",         450.00, 3,"Electronics",false,18,"Apple"));
    whe->addProduct(std::make_shared<Electronics>(  5,"Smart Watch",    350.00, 8,"Electronics",false,12,"Garmin"));
    whe->addProduct(std::make_shared<Electronics>(  6,"USB Hub",         45.00,30,"Electronics",false, 6,"Anker"));
    whe->addProduct(std::make_shared<Electronics>(  7,"Webcam",         180.00,12,"Electronics",false,12,"Logitech"));
    whe->addProduct(std::make_shared<Electronics>(  8,"SSD Drive",      220.00,15,"Electronics",false,36,"Kingston"));
    whe->addProduct(std::make_shared<Electronics>(  9,"Wireless Mouse",  65.00,22,"Electronics",false,12,"Logitech"));
    whe->addProduct(std::make_shared<Electronics>(101,"Monitor",        400.00, 8,"Electronics",false,24,"LG"));
    whe->addProduct(std::make_shared<Electronics>(102,"Keyboard",        90.00,25,"Electronics",false,12,"Logitech"));
    whe->addProduct(std::make_shared<Electronics>(103,"Gaming Headset", 280.00,10,"Electronics",false,12,"Razer"));
    whe->addProduct(std::make_shared<Electronics>(104,"Laptop Stand",    85.00,20,"Electronics",false, 6,"Nexstand"));
    whe->addProduct(std::make_shared<Electronics>(105,"External HDD",   550.00, 7,"Electronics",false,24,"Seagate"));

    // WH-F1: Food only (14 products — IDs 10-18 + 201-205)
    auto whf = std::make_shared<Warehouse>("WH-F1","Fresh Goods","Pretoria",
                                           WarehouseType::FOOD, 300);
    whf->addProduct(std::make_shared<Food>( 10,"Milk",           1.20,50,"Food",false,"2026-06-01",0.10));
    whf->addProduct(std::make_shared<Food>( 11,"Bread",          2.00,40,"Food",false,"2026-04-18",0.00));
    whf->addProduct(std::make_shared<Food>( 12,"Cheese",         5.00, 6,"Food",true, "2026-07-01",0.15));
    whf->addProduct(std::make_shared<Food>( 13,"Yoghurt",        3.50, 2,"Food",false,"2026-04-22",0.05));
    whf->addProduct(std::make_shared<Food>( 14,"Orange Juice",   8.00,25,"Food",false,"2026-05-20",0.00));
    whf->addProduct(std::make_shared<Food>( 15,"Pasta",          4.50,35,"Food",false,"2027-01-01",0.00));
    whf->addProduct(std::make_shared<Food>( 16,"Butter",        12.00,18,"Food",true, "2026-06-10",0.08));
    whf->addProduct(std::make_shared<Food>( 17,"Eggs (dozen)",  28.00,20,"Food",false,"2026-05-01",0.00));
    whf->addProduct(std::make_shared<Food>( 18,"Rice",          11.00,30,"Food",false,"2027-06-01",0.00));
    whf->addProduct(std::make_shared<Food>(201,"Apples",         0.50,100,"Food",false,"2026-05-10",0.00));
    whf->addProduct(std::make_shared<Food>(202,"Cheddar",        5.00, 20,"Food",true, "2026-07-01",0.15));
    whf->addProduct(std::make_shared<Food>(203,"Full Cream Milk",1.80, 60,"Food",false,"2026-06-05",0.05));
    whf->addProduct(std::make_shared<Food>(204,"Brown Rice",    12.00, 40,"Food",false,"2027-03-01",0.00));
    whf->addProduct(std::make_shared<Food>(205,"Olive Oil",     45.00, 15,"Food",false,"2027-06-01",0.10));

    // WH-G1: General — accepts both types (6 products — IDs 301-304 + transfer demo overlap)
    // Products 1 and 15 mirror WH-E1 / WH-F1 stock so the cross-warehouse
    // transfer demo (10-in / 10-out) always has a live product in both ends.
    auto whg = std::make_shared<Warehouse>("WH-G1","General Warehouse","Cape Town",
                                           WarehouseType::GENERAL, 400);
    whg->addProduct(std::make_shared<Electronics>(301,"HDMI Cable",   25.00,50,"Electronics",false, 6,"Ugreen"));
    whg->addProduct(std::make_shared<Electronics>(302,"Power Bank",  180.00,14,"Electronics",false,12,"Anker"));
    whg->addProduct(std::make_shared<Food>(303,"Instant Noodles",  3.50,80,"Food",false,"2027-01-01",0.00));
    whg->addProduct(std::make_shared<Food>(304,"Protein Bar",      8.00,45,"Food",false,"2026-12-01",0.12));
    whg->addProduct(std::make_shared<Electronics>(  1,"Laptop",    1200.00,40,"Electronics",false,24,"Dell"));
    whg->addProduct(std::make_shared<Food>(        15,"Pasta",        4.50,40,"Food",false,"2027-01-01",0.00));

    net.addWarehouse(whe);
    net.addWarehouse(whf);
    net.addWarehouse(whg);
}

// -- Style ---------------------------------------------------------------------
void setupStyle() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowPadding    = {13,11}; s.FramePadding     = { 9, 6};
    s.CellPadding      = { 8, 6}; s.ItemSpacing      = { 8, 7};
    s.ItemInnerSpacing = { 6, 5}; s.IndentSpacing    = 18;
    s.ScrollbarSize    = 12;      s.GrabMinSize      = 10;
    s.WindowRounding   =  6;      s.FrameRounding    =  4;
    s.PopupRounding    =  5;      s.ScrollbarRounding=  5;
    s.GrabRounding     =  3;      s.TabRounding      =  4;
    s.WindowBorderSize =  1;      s.FrameBorderSize  =  0;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]             = {0.80f,0.84f,0.96f,1.f};
    c[ImGuiCol_TextDisabled]     = {0.59f,0.62f,0.73f,1.f};
    c[ImGuiCol_WindowBg]         = {0.12f,0.12f,0.18f,1.f};
    c[ImGuiCol_ChildBg]          = {0.09f,0.09f,0.15f,1.f};
    c[ImGuiCol_PopupBg]          = {0.12f,0.12f,0.18f,0.98f};
    c[ImGuiCol_Border]           = {0.35f,0.36f,0.44f,0.70f};
    c[ImGuiCol_FrameBg]          = {0.19f,0.20f,0.27f,1.f};
    c[ImGuiCol_FrameBgHovered]   = {0.27f,0.28f,0.35f,1.f};
    c[ImGuiCol_FrameBgActive]    = {0.35f,0.36f,0.44f,1.f};
    c[ImGuiCol_Button]           = {0.31f,0.32f,0.39f,1.f};
    c[ImGuiCol_ButtonHovered]    = {0.42f,0.44f,0.53f,1.f};
    c[ImGuiCol_ButtonActive]     = {0.54f,0.71f,0.98f,1.f};
    c[ImGuiCol_Header]           = {0.31f,0.32f,0.39f,0.72f};
    c[ImGuiCol_HeaderHovered]    = {0.54f,0.71f,0.98f,0.50f};
    c[ImGuiCol_HeaderActive]     = {0.54f,0.71f,0.98f,0.72f};
    c[ImGuiCol_Tab]              = {0.19f,0.20f,0.27f,1.f};
    c[ImGuiCol_TabHovered]       = {0.54f,0.71f,0.98f,0.65f};
    c[ImGuiCol_TabSelected]      = {0.31f,0.32f,0.39f,1.f};
    c[ImGuiCol_TitleBg]          = {0.07f,0.07f,0.11f,1.f};
    c[ImGuiCol_TitleBgActive]    = {0.09f,0.09f,0.15f,1.f};
    c[ImGuiCol_TableHeaderBg]    = {0.19f,0.20f,0.27f,1.f};
    c[ImGuiCol_TableBorderLight] = {0.35f,0.36f,0.44f,1.f};
    c[ImGuiCol_TableRowBgAlt]    = {0.80f,0.84f,0.96f,0.04f};
    c[ImGuiCol_Separator]        = {0.35f,0.36f,0.44f,0.70f};
    c[ImGuiCol_CheckMark]        = {0.65f,0.89f,0.63f,1.f};
    c[ImGuiCol_SliderGrab]       = {0.54f,0.71f,0.98f,1.f};
    c[ImGuiCol_SliderGrabActive] = {0.71f,0.75f,1.00f,1.f};
    c[ImGuiCol_ScrollbarBg]      = {0.09f,0.09f,0.15f,1.f};
    c[ImGuiCol_ScrollbarGrab]    = {0.35f,0.36f,0.44f,1.f};
    c[ImGuiCol_ScrollbarGrabHovered] = {0.42f,0.44f,0.53f,1.f};
}

// -- Helper: build combo arrays from a product vector -------------------------
void buildCombo(const std::vector<std::shared_ptr<Product>>& prods,
                std::vector<std::string>& labels,
                std::vector<const char*>& ptrs)
{
    labels.clear(); ptrs.clear();
    for (auto& p : prods) labels.push_back(prodComboLabel(p.get()));
    for (auto& l : labels) ptrs.push_back(l.c_str());
}

// -----------------------------------------------------------------------------
// LEFT PANEL - Inventory Manager operations
// -----------------------------------------------------------------------------
void drawIMOps(App& app, InventoryManager& mgr, WarehouseNetwork& net) {
    OState& o = app.ops;

    // -- Place Order (multi-item, combo-driven) --------------------------------
    // Only show products that have stock; qty=0 items are removed from the combo.
    auto invAll = mgr.getInventory();
    std::vector<std::shared_ptr<Product>> inv;
    inv.reserve(invAll.size());
    for (auto& p : invAll)
        if (p->getQuantity() > 0) inv.push_back(p);

    // Dynamic height: SeparatorText header + per-line (combo + qty row + separator)
    // + Add Item button + Place Order button + padding on all sides.
    int  nLines   = std::max(1, (int)o.orderLines.size());
    float placerH = 44.f + (float)nLines * 72.f + 86.f;
    placerH = std::min(placerH, 440.f);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, {0.09f,0.09f,0.15f,1.f});
    ImGui::BeginChild("##placer", {0, placerH}, true);
    ImGui::SeparatorText("Place Order");

    if (inv.empty()) {
        ImGui::TextColored(kErrCol, invAll.empty()
            ? "Inventory empty - add products first."
            : "All products are out of stock.");
    } else {
        // Rebuild combo data every frame so it reflects live stock
        std::vector<std::string> lbs; std::vector<const char*> ps;
        buildCombo(inv, lbs, ps);
        int invSz = (int)inv.size();

        float xBtnW  = 22.f;
        float xBtnH  = 22.f;
        float gap     = ImGui::GetStyle().ItemSpacing.x;
        int   toRemove = -1;

        for (int i = 0; i < (int)o.orderLines.size(); ++i) {
            OrderLine& line = o.orderLines[i];
            if (line.pidIdx >= invSz) line.pidIdx = 0;

            ImGui::PushID(i);

            // Product combo (shrunk to leave room for [x])
            float comboW = ImGui::GetContentRegionAvail().x - xBtnW - gap;
            ImGui::SetNextItemWidth(comboW);
            ImGui::Combo("##line_prod", &line.pidIdx, ps.data(), invSz);
            ImGui::SameLine(0, gap);

            // [x] remove-line button
            ImGui::PushStyleColor(ImGuiCol_Button,        {0.40f,0.18f,0.22f,1.f});
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.95f,0.55f,0.66f,0.75f});
            if (ImGui::Button("x", {xBtnW, xBtnH}) && o.orderLines.size() > 1)
                toRemove = i;
            ImGui::PopStyleColor(2);

            // Qty slider — clamped to available stock
            int maxQ = inv[line.pidIdx]->getQuantity();
            if (maxQ < 1) maxQ = 1;
            line.qty = std::max(1, std::min(line.qty, maxQ));
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("Qty:");
            ImGui::SameLine(0, 4);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("##line_qty", &line.qty, 1, maxQ);

            ImGui::PopID();

            if (i < (int)o.orderLines.size() - 1)
                ImGui::Separator();
        }

        if (toRemove >= 0)
            o.orderLines.erase(o.orderLines.begin() + toRemove);

        ImGui::Spacing();

        // [+ Add Item] button
        ImGui::PushStyleColor(ImGuiCol_Button,        {0.27f,0.28f,0.35f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.54f,0.71f,0.98f,0.60f});
        if (ImGui::Button("+ Add Item", {-1, 24}))
            o.orderLines.push_back(OrderLine{});
        ImGui::PopStyleColor(2);

        ImGui::Spacing();

        // [Place Order] button
        ImGui::PushStyleColor(ImGuiCol_Button,        {0.27f,0.28f,0.35f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.65f,0.89f,0.63f,0.75f});
        bool place = ImGui::Button("Place Order", {-1, 30});
        ImGui::PopStyleColor(2);

        if (place) {
            int batchSz = (int)o.orderLines.size();
            if (batchSz > 1)
                app.addLog("Order Batch (" + std::to_string(batchSz) + " items):", kSysCol);
            for (auto& line : o.orderLines) {
                if (line.pidIdx < 0 || line.pidIdx >= invSz) continue;
                int pid   = inv[line.pidIdx]->getProductID();
                std::string pname = inv[line.pidIdx]->getProductName();
                int qty   = line.qty;
                int onum  = mgr.getTotalOrders() + 1;
                int scBef = mgr.getSuccessfulOrderCount();
                try {
                    mgr.processOrder(pid, qty);
                    bool ok = mgr.getSuccessfulOrderCount() > scBef;
                    char buf[200];
                    snprintf(buf, 200, "%sOrder %d: %d %s of %d %s has %s",
                             batchSz > 1 ? "  " : "",
                             onum, qty, qty==1?"Unit":"Units",
                             pid, pname.c_str(), ok ? "Succeeded" : "Failed");
                    app.addLog(buf, ok ? kOKCol : kErrCol);
                } catch (const std::exception& e) {
                    app.addLog("Error [Place Order]: " + std::string(e.what()), kErrCol);
                }
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // -- Add Product -----------------------------------------------------------
    ImGui::PushID("im_add");
    if (ImGui::TreeNode("Add Product")) {
        prodForm(o.iaType, o.iaId, o.iaName, o.iaPrice, o.iaQty, o.iaSpec,
                 o.iaWar, o.iaManuf, o.iaExp, o.iaDisc);
        ImGui::Spacing();
        if (execBtn("addProduct()")) {
            PInput in;
            if (!validateProductInput(app, "addProduct", o.iaType, true, o.iaId,
                                      o.iaName, o.iaPrice, o.iaQty, o.iaWar,
                                      o.iaManuf, o.iaExp, o.iaDisc, in)) {}
            else if (mgr.findProductByID(in.id))
                app.addLog("Error [addProduct]: Product ID " + std::to_string(in.id) +
                           " already exists.", kErrCol);
            else {
                try {
                    auto p = buildProd(o.iaType, o.iaId, o.iaName, o.iaPrice, o.iaQty, o.iaSpec,
                                       o.iaWar, o.iaManuf, o.iaExp, o.iaDisc);
                    mgr.addProduct(p);
                    app.addLog("Added: " + prodLine(p.get()), kIMCol);
                } catch (const std::exception& ex) {
                    app.addLog("Error [addProduct]: " + std::string(ex.what()), kErrCol);
                }
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();

    // -- Remove Product --------------------------------------------------------
    ImGui::PushID("im_rm");
    ImGui::SeparatorText("Remove Product");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("ID##rm", o.irId, 32);
    if (execBtn("removeProduct()")) {
        int id = 0;
        if (!readIntField(o.irId, id, app, "removeProduct", "ID", 1)) {}
        else {
            auto p = mgr.findProductByID(id);
            if (!p) app.addLog("Error [removeProduct]: Product ID " + std::to_string(id) +
                               " not found in inventory.", kErrCol);
            else {
                std::string name = p->getProductName();
                try {
                    mgr.removeProduct(id);
                    app.addLog("Removed: ID " + std::to_string(id) + " " + name, kIMCol);
                } catch (const std::exception& ex) {
                    app.addLog("Error [removeProduct]: " + std::string(ex.what()), kErrCol);
                }
            }
        }
    }
    ImGui::PopID();

    // -- Update Product --------------------------------------------------------
    ImGui::PushID("im_upd");
    if (ImGui::TreeNode("Update Product")) {
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Target ID##upd", o.iuTgt, 32);
        ImGui::Spacing();
        prodForm(o.iuType, o.iuTgt, o.iuName, o.iuPrice, o.iuQty, o.iuSpec,
                 o.iuWar, o.iuManuf, o.iuExp, o.iuDisc, false);
        ImGui::Spacing();
        if (execBtn("updateProduct()")) {
            int id = 0;
            PInput in;
            if (!readIntField(o.iuTgt, id, app, "updateProduct", "Target ID", 1)) {}
            else if (!mgr.findProductByID(id))
                app.addLog("Error [updateProduct]: Product ID " + std::to_string(id) +
                           " not found.", kErrCol);
            else if (!validateProductInput(app, "updateProduct", o.iuType, false,
                                           o.iuTgt, o.iuName, o.iuPrice, o.iuQty,
                                           o.iuWar, o.iuManuf, o.iuExp, o.iuDisc, in)) {}
            else {
                try {
                    auto p = buildProd(o.iuType, o.iuTgt, o.iuName, o.iuPrice, o.iuQty, o.iuSpec,
                                       o.iuWar, o.iuManuf, o.iuExp, o.iuDisc);
                    mgr.updateProduct(id, p);
                    app.addLog("Updated: " + prodLine(p.get()), kIMCol);
                } catch (const std::exception& ex) {
                    app.addLog("Error [updateProduct]: " + std::string(ex.what()), kErrCol);
                }
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();

    // -- Restock ---------------------------------------------------------------
    ImGui::PushID("im_rs");
    ImGui::SeparatorText("Restock Product");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("ID##rs",      o.irsId,  32);
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Add Qty##rs", o.irsQty, 32);
    if (execBtn("restockProduct()")) {
        int id = 0, qty = 0;
        if (!readIntField(o.irsId, id, app, "restockProduct", "ID", 1)) {}
        else if (!readIntField(o.irsQty, qty, app, "restockProduct", "Quantity", 1)) {}
        else {
            auto p = mgr.findProductByID(id);
            if (!p) app.addLog("Error [restockProduct]: Product ID " + std::to_string(id) +
                               " not found.", kErrCol);
            else {
                int before = p->getQuantity();
                try {
                    mgr.restockProduct(id, qty);
                    auto fresh = mgr.findProductByID(id);
                    int after  = fresh ? fresh->getQuantity() : before + qty;
                    app.addLog("Restocked: ID " + std::to_string(id) + " " +
                               p->getProductName() + " +" + std::to_string(qty) +
                               " -> stock: " + std::to_string(after), kIMCol);
                } catch (const std::exception& ex) {
                    app.addLog("Error [restockProduct]: " + std::string(ex.what()), kErrCol);
                }
            }
        }
    }
    ImGui::PopID();

    // -- Find By ID ------------------------------------------------------------
    ImGui::PushID("im_fid");
    ImGui::SeparatorText("Find Product By ID");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("ID##fid", o.ifId, 32);
    if (execBtn("findProductByID()")) {
        int id = 0;
        if (!readIntField(o.ifId, id, app, "findProductByID", "ID", 1)) {}
        else {
            auto p = mgr.findProductByID(id);
            if (p) {
                app.addLog("Found: " + prodLine(p.get()), kIMCol);
                char info[320];
                snprintf(info, 320, "  %s | Base Price: R%.2f | Special Handling: %s",
                         p->getProductInfo().c_str(), p->getPrice(),
                         p->needsSpecialHandling() ? "Yes" : "No");
                app.addLog(info, {kIMCol.x, kIMCol.y, kIMCol.z, 0.70f});
            } else {
                app.addLog("Not Found: Product ID " + std::to_string(id) +
                           " does not exist in inventory.", kErrCol);
            }
        }
    }
    ImGui::PopID();

    // -- Search By Category ----------------------------------------------------
    ImGui::PushID("im_cat");
    ImGui::SeparatorText("Search By Category");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Category##cat", o.isCat, 64);
    if (execBtn("searchByCategory()")) {
        if (o.isCat[0] == '\0') {
            app.addLog("Error [searchByCategory]: Category name cannot be empty.", kErrCol);
        } else {
            auto res = mgr.searchByCategory(o.isCat);
            app.addLog("Category \"" + std::string(o.isCat) + "\": " +
                       std::to_string(res.size()) + " product(s) found", kIMCol);
            for (auto& p : res) app.addLog("  " + prodLine(p.get()), {kIMCol.x,kIMCol.y,kIMCol.z,0.70f});
        }
    }
    ImGui::PopID();

    // -- Sort ------------------------------------------------------------------
    ImGui::SeparatorText("Sort");
    ImGui::PushID("im_sort");
    if (execBtn("getSortedByPrice()")) {
        auto s = mgr.getSortedByPrice();
        app.addLog("Sorted by Price: " + std::to_string(s.size()) + " product(s)", kIMCol);
        for (auto& p : s) app.addLog("  " + prodLine(p.get()), {kIMCol.x,kIMCol.y,kIMCol.z,0.70f});
    }
    if (execBtn("getSortedByQuantity()")) {
        auto s = mgr.getSortedByQuantity();
        app.addLog("Sorted by Quantity: " + std::to_string(s.size()) + " product(s)", kIMCol);
        for (auto& p : s) app.addLog("  " + prodLine(p.get()), {kIMCol.x,kIMCol.y,kIMCol.z,0.70f});
    }
    if (execBtn("getSortedByName()")) {
        auto s = mgr.getSortedByName();
        app.addLog("Sorted by Name: " + std::to_string(s.size()) + " product(s)", kIMCol);
        for (auto& p : s) app.addLog("  " + prodLine(p.get()), {kIMCol.x,kIMCol.y,kIMCol.z,0.70f});
    }
    ImGui::PopID();

    // -- Display ---------------------------------------------------------------
    ImGui::SeparatorText("Display");
    ImGui::PushID("im_disp");
    if (execBtn("displayInventory()"))
        app.logBlock("--- Inventory ---",
                     captureOut([&]{ mgr.displayInventory(); }), kSysCol);
    if (execBtn("displayOrderHistory()"))
        app.logBlock("--- Order History ---",
                     captureOut([&]{ mgr.displayOrderHistory(); }), kSysCol);
    if (execBtn("displayStatistics()"))
        app.logBlock("--- Statistics ---",
                     captureOut([&]{ mgr.displayStatistics(); }), kSysCol);
    ImGui::PopID();

    // Check Expiry
    ImGui::SeparatorText("Expiry Management");
    ImGui::PushID("im_expiry");
    if (execBtn("checkAndRemoveExpired()")) {
        checkExpiry(app, mgr, net);
        app.addLog("Manual expiry check triggered.", kSysCol);
    }
    ImGui::PopID();
}

// -- Warehouse operations ------------------------------------------------------
void drawWHOps(App& app, WarehouseNetwork& net) {
    OState& o = app.ops;
    auto all = net.getAllWarehouses();
    if (all.empty()) { ImGui::TextColored(kErrCol, "No warehouses in network."); return; }
    if (o.whIdx >= (int)all.size()) o.whIdx = 0;

    std::vector<std::string> whLbs; std::vector<const char*> whPs;
    for (auto& w : all) whLbs.push_back(w->getName() + " [" + w->getID() + "]");
    for (auto& l : whLbs) whPs.push_back(l.c_str());
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("Warehouse", &o.whIdx, whPs.data(), (int)whPs.size());
    auto& wh = *all[o.whIdx];
    ImGui::Spacing();

    // Add Product
    ImGui::PushID("wh_add");
    if (ImGui::TreeNode("Add Product")) {
        prodForm(o.waType, o.waId, o.waName, o.waPrice, o.waQty, o.waSpec,
                 o.waWar, o.waManuf, o.waExp, o.waDisc);
        ImGui::Spacing();
        if (execBtn("addProduct()")) {
            PInput in;
            if (validateProductInput(app, "WH addProduct", o.waType, true, o.waId,
                                     o.waName, o.waPrice, o.waQty, o.waWar,
                                     o.waManuf, o.waExp, o.waDisc, in)) {
                WarehouseType wt = wh.getSpecialization();
                std::string pcat = (o.waType == 0) ? "Electronics" : "Food";
                bool typeOk = (wt == WarehouseType::GENERAL) ||
                              (wt == WarehouseType::ELECTRONICS && pcat == "Electronics") ||
                              (wt == WarehouseType::FOOD        && pcat == "Food");
                if (!typeOk) {
                    app.addLog("Error [WH addProduct]: Cannot add " + pcat +
                               " product to " + whTypeName(wt) + " warehouse.", kErrCol);
                } else if (wh.hasProduct(in.id)) {
                    app.addLog("Error [WH addProduct]: Product ID " + std::to_string(in.id) +
                               " already exists in " + wh.getName() + ".", kErrCol);
                } else if (wh.isFull()) {
                    app.addLog("Error [WH addProduct]: Warehouse " + wh.getName() +
                               " is at full capacity.", kErrCol);
                } else {
                    try {
                        auto p = buildProd(o.waType, o.waId, o.waName, o.waPrice, o.waQty,
                                           o.waSpec, o.waWar, o.waManuf, o.waExp, o.waDisc);
                        bool ok = wh.addProduct(p);
                        if (ok) app.addLog("WH " + wh.getName() + ": Added " + prodLine(p.get()), kWHCol);
                        else    app.addLog("Error [WH addProduct]: Operation failed (unknown reason).", kErrCol);
                    } catch (const std::exception& ex) {
                        app.addLog("Error [WH addProduct]: " + std::string(ex.what()), kErrCol);
                    }
                }
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();

    // Remove Product
    ImGui::PushID("wh_rm");
    ImGui::SeparatorText("Remove Product");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Product ID##whrm", o.wpId, 32);
    if (execBtn("removeProduct()")) {
        int id = 0;
        if (!readIntField(o.wpId, id, app, "WH removeProduct", "Product ID", 1)) {}
        else if (!wh.hasProduct(id))
            app.addLog("Error [WH removeProduct]: Product ID " + std::to_string(id) +
                       " not found in " + wh.getName() + ".", kErrCol);
        else {
            bool ok = wh.removeProduct(id);
            if (ok) app.addLog("WH " + wh.getName() + ": Removed ID " + std::to_string(id), kWHCol);
            else    app.addLog("Error [WH removeProduct]: Removal failed.", kErrCol);
        }
    }
    ImGui::PopID();

    // Get Product
    ImGui::PushID("wh_get");
    ImGui::SeparatorText("Get Product");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Product ID##whget", o.wpId, 32);
    if (execBtn("getProduct()")) {
        int id = 0;
        if (!readIntField(o.wpId, id, app, "WH getProduct", "Product ID", 1)) {}
        else {
            auto p = wh.getProduct(id);
            if (p) app.addLog("WH " + wh.getName() + ": " + prodLine(p.get()), kWHCol);
            else   app.addLog("Error [WH getProduct]: Product ID " + std::to_string(id) +
                              " not found in " + wh.getName() + ".", kErrCol);
        }
    }
    ImGui::PopID();

    // List All
    ImGui::PushID("wh_list");
    ImGui::SeparatorText("List All Products");
    if (execBtn("listAllProducts()")) {
        auto pl = wh.listAllProducts();
        app.addLog("WH " + wh.getName() + ": " + std::to_string(pl.size()) + " product(s)", kWHCol);
        for (auto& p : pl) app.addLog("  " + prodLine(p.get()), {kWHCol.x,kWHCol.y,kWHCol.z,0.70f});
    }
    ImGui::PopID();

    // Process Order (combo-driven) — only in-stock products shown
    ImGui::PushID("wh_ord");
    ImGui::SeparatorText("Process Order");
    auto whProdsAll = wh.listAllProducts();
    std::vector<std::shared_ptr<Product>> whProds;
    whProds.reserve(whProdsAll.size());
    for (auto& p : whProdsAll)
        if (p->getQuantity() > 0) whProds.push_back(p);
    if (whProds.empty()) {
        ImGui::TextColored(kErrCol, whProdsAll.empty()
            ? "No products in this warehouse."
            : "All products in this warehouse are out of stock.");
    } else {
        if (o.whOrderPidIdx >= (int)whProds.size()) o.whOrderPidIdx = 0;
        std::vector<std::string> wlbs; std::vector<const char*> wps;
        buildCombo(whProds, wlbs, wps);
        ImGui::SetNextItemWidth(-1);
        ImGui::Combo("Product##word", &o.whOrderPidIdx, wps.data(), (int)wps.size());
        int wMaxQ = whProds[o.whOrderPidIdx]->getQuantity();
        if (wMaxQ < 1) wMaxQ = 1;
        if (o.whOrderQty > wMaxQ) o.whOrderQty = wMaxQ;
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("Qty##word", &o.whOrderQty, 1, wMaxQ);
        if (execBtn("processOrder()")) {
            int pid   = whProds[o.whOrderPidIdx]->getProductID();
            std::string pname = whProds[o.whOrderPidIdx]->getProductName();
            int qty   = o.whOrderQty;
            if (!validateQty(qty, app, "WH processOrder")) {}
            else {
                bool ok = wh.processOrder(pid, qty);
                char buf[200];
                snprintf(buf, 200, "WH %s: %d %s of %d %s has %s",
                         wh.getName().c_str(), qty, qty==1?"Unit":"Units",
                         pid, pname.c_str(), ok ? "Succeeded" : "Failed");
                app.addLog(buf, ok ? kOKCol : kErrCol);
            }
        }
    }
    ImGui::PopID();

    // Display
    ImGui::SeparatorText("Display");
    ImGui::PushID("wh_disp");
    if (execBtn("displayInventory()"))
        app.logBlock("--- WH " + wh.getName() + " Inventory ---",
                     captureOut([&]{ wh.displayInventory(); }), kSysCol);
    if (execBtn("displayWarehouseInfo()"))
        app.logBlock("--- WH " + wh.getName() + " Info ---",
                     captureOut([&]{ wh.displayWarehouseInfo(); }), kSysCol);
    ImGui::PopID();

    // Has Product
    ImGui::PushID("wh_has");
    ImGui::SeparatorText("Has Product");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Product ID##whhas", o.wpId, 32);
    if (execBtn("hasProduct()")) {
        int id = 0;
        if (!readIntField(o.wpId, id, app, "WH hasProduct", "Product ID", 1)) {}
        else {
            bool has = wh.hasProduct(id);
            app.addLog("WH " + wh.getName() + ": hasProduct(" + std::to_string(id) + ") = " +
                       (has ? "true — product is stocked here" : "false — product not in this warehouse"),
                       has ? kOKCol : kErrCol);
        }
    }
    ImGui::PopID();

    // Is Full / Capacity
    ImGui::PushID("wh_full");
    ImGui::SeparatorText("Capacity Check");
    if (execBtn("isFull()")) {
        bool full = wh.isFull();
        char buf[180];
        snprintf(buf, 180, "WH %s: isFull() = %s  (%d unique product(s) stocked)",
                 wh.getName().c_str(),
                 full ? "true — at maximum capacity" : "false — space available",
                 wh.getTotalProducts());
        app.addLog(buf, full ? kErrCol : kOKCol);
    }
    ImGui::PopID();

    // Warehouse Statistics
    ImGui::SeparatorText("Warehouse Statistics");
    ImGui::PushID("wh_stats");
    if (execBtn("getWarehouseStatistics()")) {
        char buf[320];
        snprintf(buf, 320,
                 "WH %s — Units: %d | Orders: %d | OK: %d | Failed: %d | "
                 "Rate: %.1f%% | Revenue: R%.2f | Stock Value: R%.2f",
                 wh.getName().c_str(),
                 wh.getTotalProducts(),
                 wh.getTotalOrders(),
                 wh.getSuccessfulOrders(),
                 wh.getFailedOrders(),
                 wh.getSuccessRate(),
                 wh.getTotalRevenue(),
                 wh.getTotalValue());
        app.addLog(buf, kWHCol);
    }
    ImGui::PopID();
}

// -- Network operations --------------------------------------------------------
void drawNetOps(App& app, WarehouseNetwork& net) {
    OState& o = app.ops;
    static const char* wt[] = {"ELECTRONICS", "FOOD", "GENERAL"};

    // Add Warehouse
    ImGui::PushID("net_aw");
    if (ImGui::TreeNode("Add Warehouse")) {
        ImGui::SetNextItemWidth(-1); ImGui::InputText("ID##naw",       o.naId,   64);
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Name##naw",     o.naName,128);
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Location##naw", o.naLoc, 128);
        ImGui::SetNextItemWidth(-1); ImGui::Combo("Type##naw",        &o.naType, wt, 3);
        ImGui::SetNextItemWidth(-1); ImGui::InputText("Capacity##naw", o.naCap,  32);
        ImGui::Spacing();
        if (execBtn("addWarehouse()")) {
            int cap = 0;
            if (isBlank(o.naId))
                logFieldError(app, "addWarehouse", "ID", "cannot be empty");
            else if (isBlank(o.naName))
                logFieldError(app, "addWarehouse", "Name", "cannot be empty");
            else if (isBlank(o.naLoc))
                logFieldError(app, "addWarehouse", "Location", "cannot be empty");
            else if (!readIntField(o.naCap, cap, app, "addWarehouse", "Capacity", 1)) {}
            else if (net.getWarehouse(o.naId))
                app.addLog("Error [addWarehouse]: Warehouse ID " + std::string(o.naId) +
                           " already exists in the network.", kErrCol);
            else {
                WarehouseType wtype = o.naType==0 ? WarehouseType::ELECTRONICS
                                    : o.naType==1 ? WarehouseType::FOOD
                                                  : WarehouseType::GENERAL;
                try {
                    net.addWarehouse(std::make_shared<Warehouse>(o.naId, o.naName,
                                                                 o.naLoc, wtype, cap));
                    app.addLog("Network: Added " + std::string(o.naName) + " [" + o.naId + "] | " +
                               wt[o.naType] + " | cap: " + std::to_string(cap), kNTCol);
                } catch (const std::exception& ex) {
                    app.addLog("Error [addWarehouse]: " + std::string(ex.what()), kErrCol);
                }
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();

    // Get Warehouse
    ImGui::PushID("net_gw");
    ImGui::SeparatorText("Get Warehouse");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Warehouse ID##ngw", o.nqWhId, 64);
    if (execBtn("getWarehouse()")) {
        if (o.nqWhId[0] == '\0')
            app.addLog("Error [getWarehouse]: Warehouse ID cannot be empty.", kErrCol);
        else {
            auto w = net.getWarehouse(o.nqWhId);
            if (w) app.addLog("Network " + std::string(o.nqWhId) + ": " + w->getWarehouseInfo(), kNTCol);
            else   app.addLog("Not Found: Warehouse ID " + std::string(o.nqWhId) +
                              " does not exist in the network.", kErrCol);
        }
    }
    ImGui::PopID();

    // Find Product
    ImGui::PushID("net_fp");
    ImGui::SeparatorText("Find Product");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Product ID##nfp", o.nqPid, 32);
    if (execBtn("findProduct()")) {
        int id = 0;
        if (!readIntField(o.nqPid, id, app, "findProduct", "Product ID", 1)) {}
        else {
            auto p = net.findProduct(id);
            if (p) {
                Warehouse* wh = net.findWarehouseWithProduct(id);
                std::string loc = wh
                    ? (" | in " + wh->getName() + " [" + wh->getID() + "] " + wh->getLocation())
                    : std::string();
                app.addLog("Network Found: " + prodLine(p.get()) + loc, kNTCol);
            }
            else   app.addLog("Not Found: Product ID " + std::to_string(id) +
                              " does not exist in any warehouse.", kErrCol);
        }
    }
    ImGui::PopID();

    // Find Warehouse With Product
    ImGui::PushID("net_fwp");
    ImGui::SeparatorText("Find Warehouse With Product");
    ImGui::SetNextItemWidth(-1); ImGui::InputText("Product ID##nfwp", o.nqPid, 32);
    if (execBtn("findWarehouseWithProduct()")) {
        int id = 0;
        if (!readIntField(o.nqPid, id, app, "findWarehouseWithProduct", "Product ID", 1)) {}
        else {
            Warehouse* w = net.findWarehouseWithProduct(id);
            if (w) {
                auto p = w->getProduct(id);
                std::string pname = p ? p->getProductName() : std::to_string(id);
                int qty = p ? p->getQuantity() : 0;
                char buf[220];
                snprintf(buf, 220, "Found: ID %d %s | Warehouse: %s [%s] %s | qty: %d",
                         id, pname.c_str(),
                         w->getName().c_str(), w->getID().c_str(),
                         w->getLocation().c_str(), qty);
                app.addLog(buf, kNTCol);
            } else {
                app.addLog("Not Found: Product ID " + std::to_string(id) +
                           " is not in any warehouse.", kErrCol);
            }
        }
    }
    ImGui::PopID();

    // Get All Products
    ImGui::PushID("net_gap");
    ImGui::SeparatorText("Get All Products");
    if (execBtn("getAllProducts()")) {
        auto pl = net.getAllProducts();
        app.addLog("Network Products: " + std::to_string(pl.size()) + " total", kNTCol);
        for (auto& p : pl) app.addLog("  " + prodLine(p.get()), {kNTCol.x,kNTCol.y,kNTCol.z,0.70f});
    }
    ImGui::PopID();

    // List All Warehouses
    ImGui::PushID("net_law");
    ImGui::SeparatorText("List All Warehouses");
    if (execBtn("getAllWarehouses()")) {
        auto whs = net.getAllWarehouses();
        app.addLog("Network: " + std::to_string(whs.size()) + " warehouse(s)", kNTCol);
        for (auto& w : whs) {
            char buf[240];
            snprintf(buf, 240, "  %s | Units: %d | Stock Value: R%.2f",
                     w->getWarehouseInfo().c_str(),
                     w->getTotalProducts(),
                     w->getTotalValue());
            app.addLog(buf, {kNTCol.x, kNTCol.y, kNTCol.z, 0.70f});
        }
    }
    ImGui::PopID();

    // Process Network Order (combo-driven) — only in-stock products shown
    ImGui::PushID("net_ord");
    ImGui::SeparatorText("Process Network Order");
    auto netProdsAll = net.getAllProducts();
    std::vector<std::shared_ptr<Product>> netProds;
    netProds.reserve(netProdsAll.size());
    for (auto& p : netProdsAll)
        if (p->getQuantity() > 0) netProds.push_back(p);
    if (netProds.empty()) {
        ImGui::TextColored(kErrCol, netProdsAll.empty()
            ? "No products in network."
            : "All network products are out of stock.");
    } else {
        if (o.netOrderPidIdx >= (int)netProds.size()) o.netOrderPidIdx = 0;
        std::vector<std::string> nlbs; std::vector<const char*> nps;
        buildCombo(netProds, nlbs, nps);
        ImGui::SetNextItemWidth(-1);
        ImGui::Combo("Product##nord", &o.netOrderPidIdx, nps.data(), (int)nps.size());
        int nMaxQ = netProds[o.netOrderPidIdx]->getQuantity();
        if (nMaxQ < 1) nMaxQ = 1;
        if (o.netOrderQty > nMaxQ) o.netOrderQty = nMaxQ;
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("Qty##nord", &o.netOrderQty, 1, nMaxQ);
        if (execBtn("processOrder()")) {
            int pid   = netProds[o.netOrderPidIdx]->getProductID();
            std::string pname = netProds[o.netOrderPidIdx]->getProductName();
            int qty   = o.netOrderQty;
            if (!validateQty(qty, app, "NET processOrder")) {}
            else {
                bool ok = net.processOrder(pid, qty);
                char buf[200];
                snprintf(buf, 200, "Network: %d %s of %d %s has %s",
                         qty, qty==1?"Unit":"Units", pid, pname.c_str(),
                         ok ? "Succeeded" : "Failed");
                app.addLog(buf, ok ? kOKCol : kErrCol);
            }
        }
    }
    ImGui::PopID();

    // Display
    ImGui::SeparatorText("Display");
    ImGui::PushID("net_disp");
    if (execBtn("displayNetworkStatus()"))
        app.logBlock("--- Network Status ---",
                     captureOut([&]{ net.displayNetworkStatus(); }), kSysCol);
    if (execBtn("displayAllInventories()"))
        app.logBlock("--- All Inventories ---",
                     captureOut([&]{ net.displayAllInventories(); }), kSysCol);
    ImGui::PopID();

    // -- Cross-Warehouse Transfer Demo ----------------------------------------
    // Two threads simultaneously transfer 10 units in opposite directions
    // between WH-E1 (Electronics Hub) and WH-G1 (General Warehouse).
    // Both threads use Warehouse::transferStock which wraps std::scoped_lock over
    // both warehouse mutexes — proving deadlock is impossible even with reversed
    // acquisition order.
    ImGui::Spacing();
    ImGui::SeparatorText("Cross-Warehouse Transfer Demo");
    ImGui::PushID("net_xfer");
    ImGui::TextDisabled("10 units WH-E1->WH-G1  +  10 units WH-G1->WH-E1  (product: Laptop ID 1)");
    ImGui::TextDisabled("Two threads acquire both warehouse mutexes via std::scoped_lock — deadlock-safe.");
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button,        {0.22f,0.32f,0.48f,1.f});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.42f,0.60f,0.90f,0.80f});
    if (ImGui::Button("  Transfer 10x2 (20 units total)  ", {0,32})) {
        bool ok1 = false, ok2 = false;
        // Thread A: WH-E1 -> WH-G1 (10 units of Laptop, product ID 1)
        std::thread tA([&]{ ok1 = net.transferStock(1, "WH-E1", "WH-G1", 10); });
        // Thread B: WH-G1 -> WH-E1 (10 units of Laptop, product ID 1)
        std::thread tB([&]{ ok2 = net.transferStock(1, "WH-G1", "WH-E1", 10); });
        tA.join();
        tB.join();

        ImVec4 c1 = ok1 ? kOKCol : kErrCol;
        ImVec4 c2 = ok2 ? kOKCol : kErrCol;
        app.addLog("--- Cross-Warehouse Transfer (scoped_lock demo) ---", kNTCol);
        app.addLog(std::string("  [TA] WH-E1 -> WH-G1  10x Laptop  ") + (ok1 ? "Succeeded" : "Failed"), c1);
        app.addLog(std::string("  [TB] WH-G1 -> WH-E1  10x Laptop  ") + (ok2 ? "Succeeded" : "Failed"), c2);
        if (ok1 || ok2)
            app.addLog("  Both threads used std::scoped_lock — no deadlock regardless of order.", kNTCol);
    }
    ImGui::PopStyleColor(2);
    ImGui::PopID();
}

void drawOpsPanel(App& app, InventoryManager& mgr, WarehouseNetwork& net) {
    if (ImGui::BeginTabBar("##optabs")) {
        if (ImGui::BeginTabItem("Inventory Manager")) {
            ImGui::BeginChild("##imsc", {0,0}, false); drawIMOps(app, mgr, net); ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Warehouse")) {
            ImGui::BeginChild("##whsc", {0,0}, false); drawWHOps(app, net); ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Network")) {
            ImGui::BeginChild("##ntsc", {0,0}, false); drawNetOps(app, net); ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

// -----------------------------------------------------------------------------
// CENTER PANEL - Output (main) + Thread controls + Gantt at bottom
// -----------------------------------------------------------------------------
void drawCenterPanel(App& app, InventoryManager& mgr, WarehouseNetwork& net) {
    CState& cs = app.cs;
    float now  = T();

    // -- Simulation controls (compact top row) ---------------------------------
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {8,6});
    ImGui::Text("Threads:"); ImGui::SameLine(78);
    ImGui::SetNextItemWidth(110); ImGui::SliderInt("##thr", &cs.cfgT, 5, 8);
    ImGui::SameLine(0,4);
    ImGui::TextColored({0.98f,0.89f,0.69f,1.f},"(>=5)");
    ImGui::SameLine(0,14);
    ImGui::Text("Ops:"); ImGui::SameLine(0,4);
    ImGui::SetNextItemWidth(110); ImGui::SliderInt("##ops", &cs.cfgOps, 5, 100);
    ImGui::SameLine(0,16);

    if (cs.running) {
        ImGui::PushStyleColor(ImGuiCol_Button,        {0.54f,0.22f,0.30f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.95f,0.55f,0.66f,0.75f});
        if (ImGui::Button("  Stop  ", {0,32})) {
            app.stopSim(); app.addLog("Simulation stopped by user.", kSysCol);
        }
        ImGui::PopStyleColor(2);
        ImGui::SameLine(0,10);
        ImGui::TextColored({0.65f,0.89f,0.63f,1.f}, "* Running  %d/%d active",
                           app.active.load(), (int)cs.workers.size());
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button,        {0.27f,0.28f,0.35f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.65f,0.89f,0.63f,0.75f});
        if (ImGui::Button("  Start Simulation  ", {0,32})) {
            app.startSim(mgr, net);
            if (cs.running) {
                char b[80];
                snprintf(b, 80, "Simulation started: %d threads x %d ops/thread",
                         cs.cfgT, cs.cfgOps);
                app.addLog(b, kOKCol);
            }
        }
        ImGui::PopStyleColor(2);
    }
    ImGui::PopStyleVar();

    // -- Stats strip -----------------------------------------------------------
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, {0.07f,0.07f,0.11f,1.f});
    ImGui::BeginChild("##sstrip", {0,28}, false, ImGuiWindowFlags_NoScrollbar);
    ImGui::SetCursorPos({10,5});
    ImGui::Text("Orders: %d", mgr.getTotalOrders());
    ImGui::SameLine(0,16); ImGui::TextColored(kOKCol,  "OK: %d",     mgr.getSuccessfulOrderCount());
    ImGui::SameLine(0,16); ImGui::TextColored(kErrCol, "Failed: %d", mgr.getFailedOrderCount());
    ImGui::SameLine(0,16); ImGui::TextDisabled("Rate: %.1f%%",        mgr.getSuccessRate());
    ImGui::SameLine(0,16); ImGui::TextDisabled("Revenue: R%.2f",      mgr.getTotalRevenue());
    ImGui::SameLine(0,16); ImGui::TextDisabled("Products: %d",        mgr.getNumTotalProducts());
    ImGui::EndChild();
    ImGui::PopStyleColor();

    // -- Output log (main feature) ---------------------------------------------
    float totalH  = ImGui::GetContentRegionAvail().y;
    float ganttH  = 185.f;
    float sep2H   = 22.f; // SeparatorText for timeline
    float logH    = totalH - ganttH - sep2H - 10.f;
    if (logH < 80.f) logH = 80.f;

    ImGui::SeparatorText("Output Log");
    if (ImGui::SmallButton("Clear")) app.log.clear();
    ImGui::SameLine(); ImGui::TextDisabled("%d entries", (int)app.log.size());

    ImGui::BeginChild("##olog", {0, logH}, true, ImGuiWindowFlags_HorizontalScrollbar);
    ImGuiListClipper cl;
    cl.Begin((int)app.log.size());
    while (cl.Step())
        for (int i = cl.DisplayStart; i < cl.DisplayEnd; ++i)
            ImGui::TextColored(app.log[i].col, "%s", app.log[i].s.c_str());
    cl.End();
    if (app.logBot) { ImGui::SetScrollHereY(1.f); app.logBot = false; }
    ImGui::EndChild();

    // -- Thread timeline (Gantt) at bottom ------------------------------------
    ImGui::SeparatorText("Thread Timeline");

    float availW = ImGui::GetContentRegionAvail().x;

    if (cs.workers.empty()) {
        ImGui::BeginChild("##gph", {0, ganttH}, true);
        float cy = ganttH * 0.45f;
        ImGui::SetCursorPos({14, cy});
        ImGui::TextDisabled("Start a simulation to see the thread timeline.");
        ImGui::EndChild();
    } else {
        float tRange;
        if (cs.running) {
            tRange = std::max(now - cs.tS, 0.002f);
        } else {
            tRange = 0.002f;
            for (auto& w : cs.workers) tRange = std::max(tRange, w.tE - cs.tS + 0.001f);
        }

        // Choose display unit so axis labels are always readable numbers
        const char* tUnit;
        float       tScale;
        if      (tRange < 0.01f) { tUnit = "ms"; tScale = 1000.f; }
        else if (tRange < 1.f)   { tUnit = "ms"; tScale = 1000.f; }
        else                     { tUnit = "s";  tScale = 1.f;    }

        ImGui::BeginChild("##gantt", {0, ganttH}, true, ImGuiWindowFlags_NoScrollbar);
        ImVec2     p0  = ImGui::GetCursorScreenPos();
        float      lW  = 38.f;
        float      cW  = availW - lW - 30.f;
        int        nW  = (int)cs.workers.size();
        float      axH = 18.f;
        float      rH  = std::min(44.f, std::max(14.f, (ganttH - axH - 14.f) / (float)nW));
        ImDrawList* dl  = ImGui::GetWindowDrawList();

        dl->AddRectFilled(p0, {p0.x+lW+cW, p0.y+axH+nW*rH+4}, IM_COL32(8,10,16,255), 4.f);

        const int kGridN = 8;
        for (int g = 0; g <= kGridN; ++g) {
            float x = p0.x + lW + cW * g / (float)kGridN;
            dl->AddLine({x, p0.y+axH}, {x, p0.y+axH+nW*rH+2}, IM_COL32(26,28,40,255));
            char lb[16];
            snprintf(lb, 16, "%.1f%s", tRange * tScale * g / (float)kGridN, tUnit);
            dl->AddText({x+2, p0.y+2}, IM_COL32(60,65,85,255), lb);
        }

        for (int i = 0; i < nW; ++i) {
            const WRec& w   = cs.workers[i];
            ImU32       col = kTC[i % 8];
            ImVec4      cv  = ImGui::ColorConvertU32ToFloat4(col);
            float       y   = p0.y + axH + i * rH;

            char lb[24]; snprintf(lb, 24, "T%d", i);
            dl->AddText({p0.x+2, y+(rH-ImGui::GetTextLineHeight())*0.5f}, col, lb);
            // Show target label below thread number when row is tall enough
            if (rH >= 22.f && !w.label.empty()) {
                char tl[16]; snprintf(tl, 16, "%s", w.label.c_str());
                dl->AddText({p0.x+2, y+(rH-ImGui::GetTextLineHeight())*0.5f + 11.f},
                            IM_COL32(120,125,150,200), tl);
            }

            float x0 = p0.x + lW;
            float x1 = p0.x + lW + std::min((w.done ? w.tE-cs.tS : now-cs.tS) / tRange, 1.f)*cW;
            x1 = std::min(x1, p0.x+lW+cW);

            if (x1 > x0) {
                dl->AddRectFilled({x0,y+3},{x1,y+rH-3},
                    IM_COL32((int)(cv.x*160),(int)(cv.y*160),(int)(cv.z*160),110), 3.f);
                dl->AddRect({x0,y+3},{x1,y+rH-3}, col, 3.f, 0, 1.4f);
            }

            for (float ot : w.ot) {
                float tx = p0.x + lW + std::min((ot-cs.tS)/tRange,1.f)*cW;
                if (tx >= p0.x+lW && tx <= p0.x+lW+cW)
                    dl->AddLine({tx,y+rH-7},{tx,y+rH-2}, IM_COL32(255,255,255,110));
            }

            if (w.ops > 0) {
                char oc[20]; snprintf(oc, 20, "%d ops", w.ops);
                float tx = std::min(x1+4, p0.x+lW+cW-55.f);
                dl->AddText({tx, y+(rH-ImGui::GetTextLineHeight())*0.5f},
                            IM_COL32(190,195,215,200), oc);
            }
            if (w.done)
                dl->AddText({p0.x+lW+cW+4, y+(rH-ImGui::GetTextLineHeight())*0.5f},
                            IM_COL32(90,210,90,220), "done");
        }
        ImGui::Dummy({lW+cW, axH + nW*rH + 6.f});
        ImGui::EndChild();
    }
}

// -----------------------------------------------------------------------------
// RIGHT PANEL - Inventory snapshot + order stats (resizable)
// -----------------------------------------------------------------------------
void drawRightPanel(const App& /*app*/, const InventoryManager& mgr,
                    const WarehouseNetwork& net)
{
    ImGui::SeparatorText("Inventory");
    float snapH = ImGui::GetContentRegionAvail().y - 105.f;
    if (snapH < 60.f) snapH = 60.f;
    ImGui::BeginChild("##snap", {0, snapH}, true);

    auto all = mgr.getInventory();
    if (all.empty()) {
        ImGui::TextDisabled("Empty.");
    } else {
        constexpr ImGuiTableFlags tf =
            ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY       | ImGuiTableFlags_SizingFixedFit;
        if (ImGui::BeginTable("##snt", 5, tf)) {
            ImGui::TableSetupScrollFreeze(0,1);
            ImGui::TableSetupColumn("ID",  0, 26);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Qty", 0, 30);
            ImGui::TableSetupColumn("R",   0, 52);
            ImGui::TableSetupColumn("Exp", 0, 54);
            ImGui::TableHeadersRow();
            for (auto& p : all) {
                Food* food    = dynamic_cast<Food*>(p.get());
                int   daysExp = food ? daysUntilExpiry(food->getExpirationDate()) : 9999;
                bool  expired = food && daysExp < 0;
                bool  soon    = food && !expired && daysExp <= LOW_EXPIRY_DAYS;

                ImGui::TableNextRow(0, 17);
                ImGui::TableSetColumnIndex(0); ImGui::Text("%d", p->getProductID());

                ImGui::TableSetColumnIndex(1);
                if (expired)
                    ImGui::TextColored(kErrCol, "%s", p->getProductName().c_str());
                else if (soon || p->getQuantity() < LOW_STOCK)
                    ImGui::TextColored({0.98f,0.70f,0.53f,1.f}, "%s", p->getProductName().c_str());
                else
                    ImGui::TextUnformatted(p->getProductName().c_str());

                ImGui::TableSetColumnIndex(2); ImGui::Text("%d", p->getQuantity());
                ImGui::TableSetColumnIndex(3);
                char b[16]; snprintf(b,16,"%.2f",p->calculateFinalPrice()); ImGui::TextUnformatted(b);

                ImGui::TableSetColumnIndex(4);
                if (food) {
                    // Show MM-DD portion of the date
                    std::string disp = food->getExpirationDate().size() >= 10
                                       ? food->getExpirationDate().substr(5) : "?";
                    if (expired)
                        ImGui::TextColored(kErrCol, "%s", disp.c_str());
                    else if (soon)
                        ImGui::TextColored({0.98f,0.70f,0.53f,1.f}, "%s", disp.c_str());
                    else
                        ImGui::TextDisabled("%s", disp.c_str());
                } else {
                    ImGui::TextDisabled("-");
                }
            }
            ImGui::EndTable();
        }
    }
    ImGui::EndChild();

    // Quick stats
    ImGui::Separator(); ImGui::Spacing();
    ImGui::Text("Warehouses:  %d",    net.getTotalWarehouses());
    ImGui::Text("Net units:   %d",    net.getTotalProducts());
    ImGui::Text("Net value:   R%.2f", net.getTotalSystemValue());
    ImGui::Text("IM Revenue:  R%.2f", mgr.getTotalRevenue());
    ImGui::Text("WH Revenue:  R%.2f", net.getTotalSystemRevenue());
}

} // namespace

// -- main ----------------------------------------------------------------------
int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER|SDL_INIT_GAMECONTROLLER) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }
    g_t0 = SDL_GetTicks();

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,         0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,  SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,          1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,           24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,          8);

    SDL_Window* win = SDL_CreateWindow(
        "Ctrl+Alt+Elite's Inventory Manager",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1440, 820,
        SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    if (!win) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) {
        std::cerr << "SDL_GL_CreateContext failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(win, ctx);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    setupStyle();

    {
        const char* fp[] = {
            // Linux
            "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/TTF/DejaVuSans.ttf",
            // Windows — common system font locations
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/calibri.ttf",
            nullptr
        };
        bool ok = false;
        for (int i = 0; fp[i] && !ok; ++i)
            if (SDL_RWops* f = SDL_RWFromFile(fp[i],"r")) {
                SDL_RWclose(f);
                io.Fonts->AddFontFromFileTTF(fp[i], 17.f);
                ok = true;
            }
        if (!ok) io.Fonts->AddFontDefault();
    }

    if (!ImGui_ImplSDL2_InitForOpenGL(win, ctx)) {
        std::cerr << "ImGui SDL2 backend initialization failed." << std::endl;
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 130")) {
        std::cerr << "ImGui OpenGL3 backend initialization failed." << std::endl;
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    // Inventory wired: Warehouses → WarehouseNetwork → InventoryManager.
    // shared_ptr objects are shared, so quantity changes propagate both ways.
    WarehouseNetwork net; populateSampleNetwork(net);
    InventoryManager mgr(net.getAllProducts());
    App app;
    app.addLog("Ctrl+Alt+Elite's Inventory Manager", kSysCol);
    app.addLog("===================================", kSysCol);    
    // Remove any products already past their expiry date at load time
    checkExpiry(app, mgr, net);
    app.nextExpiryCheck = SDL_GetTicks() + 60000u;  // next auto-check in 60 s

    const float HDR_H   =  30.f;
    const float SPLIT_W =   5.f;

    bool running = true;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL2_ProcessEvent(&ev);
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_WINDOWEVENT &&
                ev.window.event == SDL_WINDOWEVENT_CLOSE &&
                ev.window.windowID == SDL_GetWindowID(win)) running = false;
        }

        app.drain(mgr);

        // Auto expiry check every 60 seconds
        {
            Uint32 now = SDL_GetTicks();
            if (now >= app.nextExpiryCheck) {
                checkExpiry(app, mgr, net);
                app.nextExpiryCheck = now + 60000u;
            }
        }

        ImGui_ImplSDL2_NewFrame();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos({0,0}, ImGuiCond_Always);
        ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0,0});
        ImGui::Begin("##host", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PopStyleVar();

        // Header
        ImGui::PushStyleColor(ImGuiCol_ChildBg, {0.07f,0.07f,0.11f,1.f});
        ImGui::BeginChild("##hdr", {0, HDR_H}, false, ImGuiWindowFlags_NoScrollbar);
        ImGui::SetCursorPos({14, 6});
        ImGui::TextColored({0.54f,0.71f,0.98f,1.f}, "Ctrl+Alt+Elite's Inventory Manager");
        ImGui::SameLine(0,10); ImGui::TextDisabled("Concurrent Operations Dashboard");
        ImGui::SameLine(io.DisplaySize.x - 250);
        ImGui::TextDisabled("Products: %d   Orders: %d",
                            mgr.getNumTotalProducts(), mgr.getTotalOrders());
        ImGui::EndChild();
        ImGui::PopStyleColor();

        float contentH = io.DisplaySize.y - HDR_H;
        // Clamp resizable side panels
        app.leftPanelW = std::max(220.f, std::min(520.f, app.leftPanelW));
        app.rightPanelW = std::max(160.f, std::min(520.f, app.rightPanelW));
        float centerW = io.DisplaySize.x - app.leftPanelW - SPLIT_W - app.rightPanelW - SPLIT_W;
        if (centerW < 300.f) {
            float deficit = 300.f - centerW;
            float reduceR = std::min(deficit, app.rightPanelW - 160.f);
            app.rightPanelW -= reduceR;
            deficit -= reduceR;
            float reduceL = std::min(deficit, app.leftPanelW - 220.f);
            app.leftPanelW -= reduceL;
            centerW = io.DisplaySize.x - app.leftPanelW - SPLIT_W - app.rightPanelW - SPLIT_W;
            if (centerW < 220.f) centerW = 220.f;
        }

        // Left - Operations
        ImGui::BeginChild("##left", {app.leftPanelW, contentH}, true);
        drawOpsPanel(app, mgr, net);
        ImGui::EndChild();
        ImGui::SameLine(0,0);

        // Left splitter (draggable)
        ImGui::PushStyleColor(ImGuiCol_Button,        {0.19f,0.20f,0.27f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.54f,0.71f,0.98f,0.70f});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  {0.71f,0.75f,1.00f,1.f});
        ImGui::Button("##lsplit", {SPLIT_W, contentH});
        if (ImGui::IsItemActive()) {
            app.leftPanelW += io.MouseDelta.x;
        }
        if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        ImGui::PopStyleColor(3);
        ImGui::SameLine(0,0);

        // Center - Output + Gantt
        ImGui::BeginChild("##center", {centerW, contentH}, false);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {12,10});
        drawCenterPanel(app, mgr, net);
        ImGui::PopStyleVar();
        ImGui::EndChild();
        ImGui::SameLine(0,0);

        // Right splitter (draggable)
        ImGui::PushStyleColor(ImGuiCol_Button,        {0.19f,0.20f,0.27f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.54f,0.71f,0.98f,0.70f});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  {0.71f,0.75f,1.00f,1.f});
        ImGui::Button("##vsplit", {SPLIT_W, contentH});
        if (ImGui::IsItemActive()) {
            app.rightPanelW -= io.MouseDelta.x;
        }
        if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        ImGui::PopStyleColor(3);
        ImGui::SameLine(0,0);

        // Right - Inventory + Stats (resizable)
        ImGui::BeginChild("##right", {app.rightPanelW, contentH}, true);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {8,6});
        drawRightPanel(app, mgr, net);
        ImGui::PopStyleVar();
        ImGui::EndChild();

        ImGui::End();

        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.07f, 0.08f, 0.11f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(win);
    }

    app.stopSim();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}