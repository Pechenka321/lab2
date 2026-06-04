#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <iomanip>


struct PassengerRecord {
    std::string flightNum;      // ключ поиска (первое нечисловое поле)
    std::string flightDate;
    std::string passengerFio;
    std::string seatNum;
};

// limit=-1 - читать всё
std::vector<PassengerRecord> loadCSV(const std::string& path, int limit = -1) {
    std::vector<PassengerRecord> data;
    std::ifstream f(path);
    if (!f) { std::cerr << "Ошибка: не удалось открыть " << path << "\n"; return data; }
    std::string line;
    std::getline(f, line); // заголовок
    int cnt = 0;
    while (std::getline(f, line)) {
        if (limit >= 0 && cnt >= limit) break;
        if (line.empty()) continue;
        std::istringstream ss(line);
        PassengerRecord r;
        std::getline(ss, r.flightNum, ',');
        std::getline(ss, r.flightDate, ',');
        std::getline(ss, r.passengerFio, ',');
        std::getline(ss, r.seatNum, ',');
        data.push_back(std::move(r));
        ++cnt;
    }
    return data;
}

// Линейный поиск

// Возвращает индексы всех записей с заданным ключом. O(n).
std::vector<size_t> linearSearch(const std::vector<PassengerRecord>& data,
    const std::string& key) {
    std::vector<size_t> result;
    for (size_t i = 0; i < data.size(); ++i)
        if (data[i].flightNum == key)
            result.push_back(i);
    return result;
}

// BST

struct BSTNode {
    std::string         key;
    std::vector<size_t> pos;    // индексы всех записей с этим ключом
    BSTNode* left = nullptr;
    BSTNode* right = nullptr;
    explicit BSTNode(const std::string& k) : key(k) {}
};

class BST {
    BSTNode* root_ = nullptr;

    void destroy(BSTNode* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

public:
    BST() = default;
    ~BST() { destroy(root_); }
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    void insert(const std::string& key, size_t idx) {
        if (!root_) { root_ = new BSTNode(key); root_->pos.push_back(idx); return; }
        BSTNode* cur = root_;
        for (;;) {
            if (key == cur->key) { cur->pos.push_back(idx); return; }
            if (key < cur->key) {
                if (!cur->left) { cur->left = new BSTNode(key); cur->left->pos.push_back(idx);  return; }
                cur = cur->left;
            }
            else {
                if (!cur->right) { cur->right = new BSTNode(key); cur->right->pos.push_back(idx); return; }
                cur = cur->right;
            }
        }
    }

    void build(const std::vector<PassengerRecord>& data) {
        destroy(root_); root_ = nullptr;
        for (size_t i = 0; i < data.size(); ++i)
            insert(data[i].flightNum, i);
    }

    std::vector<size_t> search(const std::string& key) const {
        BSTNode* cur = root_;
        while (cur) {
            if (key == cur->key) return cur->pos;
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return {};
    }
};

// Красно-черное дерево

enum RBColor { RB_RED, RB_BLACK };

struct RBNode {
    std::string         key;
    std::vector<size_t> pos;
    RBColor             color;
    RBNode* left;
    RBNode* right;
    RBNode* parent;
    RBNode(const std::string& k, RBColor c, RBNode* nil)
        : key(k), color(c), left(nil), right(nil), parent(nil) {
    }
};


class RBTree {
    RBNode* nil_;
    RBNode* root_;

    void rotateLeft(RBNode* x) {
        RBNode* y = x->right;
        x->right = y->left;
        if (y->left != nil_) y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == nil_)          root_ = y;
        else if (x == x->parent->left)  x->parent->left = y;
        else                             x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    void rotateRight(RBNode* x) {
        RBNode* y = x->left;
        x->left = y->right;
        if (y->right != nil_) y->right->parent = x;
        y->parent = x->parent;
        if (x->parent == nil_)           root_ = y;
        else if (x == x->parent->right) x->parent->right = y;
        else                             x->parent->left = y;
        y->right = x;
        x->parent = y;
    }

    void insertFixup(RBNode* z) {
        while (z->parent->color == RB_RED) {
            if (z->parent == z->parent->parent->left) {
                RBNode* u = z->parent->parent->right;
                if (u->color == RB_RED) {
                    z->parent->color = RB_BLACK;
                    u->color = RB_BLACK;
                    z->parent->parent->color = RB_RED;
                    z = z->parent->parent;
                }
                else {
                    if (z == z->parent->right) { z = z->parent; rotateLeft(z); }
                    z->parent->color = RB_BLACK;
                    z->parent->parent->color = RB_RED;
                    rotateRight(z->parent->parent);
                }
            }
            else {
                RBNode* u = z->parent->parent->left;
                if (u->color == RB_RED) {
                    z->parent->color = RB_BLACK;
                    u->color = RB_BLACK;
                    z->parent->parent->color = RB_RED;
                    z = z->parent->parent;
                }
                else {
                    if (z == z->parent->left) { z = z->parent; rotateRight(z); }
                    z->parent->color = RB_BLACK;
                    z->parent->parent->color = RB_RED;
                    rotateLeft(z->parent->parent);
                }
            }
        }
        root_->color = RB_BLACK;
    }

    void destroy(RBNode* n) {
        if (n == nil_) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

public:
    RBTree() {
        nil_ = new RBNode("", RB_BLACK, nullptr);
        nil_->left = nil_->right = nil_->parent = nil_;
        root_ = nil_;
    }
    ~RBTree() { destroy(root_); delete nil_; }
    RBTree(const RBTree&) = delete;
    RBTree& operator=(const RBTree&) = delete;

    void insert(const std::string& key, size_t idx) {
        // Если ключ уже есть — просто добавляем индекс
        RBNode* cur = root_;
        while (cur != nil_) {
            if (key == cur->key) { cur->pos.push_back(idx); return; }
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        // Новый ключ — вставка с фиксом проблем цвета
        RBNode* z = new RBNode(key, RB_RED, nil_);
        z->pos.push_back(idx);
        RBNode* par = nil_;
        cur = root_;
        while (cur != nil_) {
            par = cur;
            cur = (z->key < cur->key) ? cur->left : cur->right;
        }
        z->parent = par;
        if (par == nil_)          root_ = z;
        else if (z->key < par->key) par->left = z;
        else                        par->right = z;
        insertFixup(z);
    }

    void build(const std::vector<PassengerRecord>& data) {
        destroy(root_); root_ = nil_;
        for (size_t i = 0; i < data.size(); ++i)
            insert(data[i].flightNum, i);
    }

    std::vector<size_t> search(const std::string& key) const {
        RBNode* cur = root_;
        while (cur != nil_) {
            if (key == cur->key) return cur->pos;
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return {};
    }
};

// Хэш-таблица

struct HNode {
    std::string         key;
    std::vector<size_t> pos;
    HNode* next;
    explicit HNode(const std::string& k) : key(k), next(nullptr) {}
};

// Хэш-таблица | коллизии решаются методом цепочек
// CAP=25013 (простое число), BASE=37
class HashTable {
    static constexpr size_t CAP = 25013ULL;
    static constexpr size_t BASE = 37ULL;

    HNode** table_;
    long long colCount_;

    size_t hashFn(const std::string& s) const {
        size_t h = 0, pw = 1;
        for (unsigned char c : s) {
            h = (h + static_cast<size_t>(c) * pw) % CAP;
            pw = (pw * BASE) % CAP;
        }
        return h;
    }

    void clearChains() {
        for (size_t i = 0; i < CAP; ++i) {
            HNode* cur = table_[i];
            while (cur) { HNode* t = cur->next; delete cur; cur = t; }
            table_[i] = nullptr;
        }
    }

public:
    HashTable() : table_(new HNode* [CAP]()), colCount_(0) {}
    ~HashTable() { clearChains(); delete[] table_; }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void insert(const std::string& key, size_t idx) {
        size_t h = hashFn(key);
        for (HNode* cur = table_[h]; cur; cur = cur->next) {
            if (cur->key == key) { cur->pos.push_back(idx); return; }
        }
        if (table_[h]) ++colCount_; // слот занят — коллизия
        HNode* node = new HNode(key);
        node->pos.push_back(idx);
        node->next = table_[h];
        table_[h] = node;
    }

    void build(const std::vector<PassengerRecord>& data) {
        clearChains();
        colCount_ = 0;
        for (size_t i = 0; i < data.size(); ++i)
            insert(data[i].flightNum, i);
    }

    std::vector<size_t> search(const std::string& key) const {
        for (HNode* cur = table_[hashFn(key)]; cur; cur = cur->next)
            if (cur->key == key) return cur->pos;
        return {};
    }

    long long collisions() const { return colCount_; }
};

// Замер времени
template<typename Fn>
double timeMs(Fn&& fn) {
    auto t0 = std::chrono::steady_clock::now();
    fn();
    return std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - t0).count();
}

static const size_t TEST_SIZES[] = {
    100, 500, 1000, 5000, 10000, 50000,
    100000, 200000, 500000, 1000000
};
static const int N_SIZES = 10;


int main() {
    const std::string INPUT = "flights_data.csv";
    const std::string OUT_T = "search_times.csv";
    const std::string OUT_C = "hash_collisions.csv";

    auto fullData = loadCSV(INPUT);
    if (fullData.empty()) {
        std::cerr << "Данные не загружены. Запустите generate.\n";
        return 1;
    }
    std::cout << "Загружено: " << fullData.size() << " записей\n\n";

    std::ofstream timesOut(OUT_T), collOut(OUT_C);
    if (!timesOut || !collOut) {
        std::cerr << "Не удалось создать выходные файлы\n";
        return 1;
    }
    timesOut << std::fixed << std::setprecision(4);
    timesOut << "N,linear_ms,bst_ms,rbtree_ms,hash_ms,multimap_ms\n";
    collOut << "N,collisions\n";

    std::cout << std::fixed << std::setprecision(4) << std::left
        << std::setw(10) << "N"
        << std::setw(13) << "linear_ms"
        << std::setw(10) << "bst_ms"
        << std::setw(12) << "rbtree_ms"
        << std::setw(10) << "hash_ms"
        << std::setw(14) << "multimap_ms"
        << std::setw(12) << "collisions"
        << "\n" << std::string(81, '-') << "\n";

    BST       bst;
    RBTree    rbt;
    HashTable ht;

    for (int k = 0; k < N_SIZES; ++k) {
        size_t n = TEST_SIZES[k];

        std::vector<PassengerRecord> slice(fullData.begin(), fullData.begin() + n);
        const std::string key = slice[n / 2].flightNum; // ключ из середины среза

        bst.build(slice);
        rbt.build(slice);
        ht.build(slice);
        std::multimap<std::string, size_t> mm;
        for (size_t i = 0; i < slice.size(); ++i)
            mm.emplace(slice[i].flightNum, i);

        std::vector<size_t> res;
        double tLin = timeMs([&] { res = linearSearch(slice, key); });
        double tBst = timeMs([&] { res = bst.search(key); });
        double tRbt = timeMs([&] { res = rbt.search(key); });
        double tHash = timeMs([&] { res = ht.search(key); });
        double tMm = timeMs([&] {
            auto range = mm.equal_range(key);
            res.clear();
            for (auto it = range.first; it != range.second; ++it)
                res.push_back(it->second);
            });
        (void)res;

        long long cols = ht.collisions();

        std::cout << std::setw(10) << n
            << std::setw(13) << tLin
            << std::setw(10) << tBst
            << std::setw(12) << tRbt
            << std::setw(10) << tHash
            << std::setw(14) << tMm
            << std::setw(12) << cols
            << "\n";

        timesOut << n << ','
            << tLin << ',' << tBst << ','
            << tRbt << ',' << tHash << ',' << tMm << '\n';
        collOut << n << ',' << cols << '\n';
    }

    timesOut.close();
    collOut.close();
    std::cout << std::string(81, '-')
        << "\nГотово. Результаты в " << OUT_T << " и " << OUT_C << "\n";
    return 0;
}