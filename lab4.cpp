#include <iostream>
#include <iomanip>
#include <vector>
#include <set>
#include <cmath>
#include <cstdlib>
#include <ctime>
using namespace std;

const int N = 50;               // кількість записів

struct Record {
    int id, key, x, y;          // номер, ключ, точка (x, y)
};

vector<Record> recs;

// ===================== B+ дерево, m = 3 =====================
// m = 3: у вузлі не більше 3 дітей, тобто не більше 2 ключів.

const int m = 3;

struct BNode {
    bool leaf;
    vector<int> keys;
    vector<BNode*> child;       // діти (тільки у внутрішніх вузлах)
    vector<vector<int>> ids;    // номери записів для кожного ключа (тільки в листах)
    BNode* next = nullptr;      // наступний лист праворуч
    BNode(bool l) : leaf(l) {}
};

BNode* bRoot = new BNode(true);

// Вставляє ключ у піддерево n. Якщо n розділився, повертає новий правий вузол,
// а в upKey записує ключ, який треба вставити в батька.
BNode* bInsert(BNode* n, int key, int id, int& upKey) {
    if (n->leaf) {
        int i = 0;
        while (i < (int)n->keys.size() && n->keys[i] < key) i++;
        if (i < (int)n->keys.size() && n->keys[i] == key) {   // такий ключ уже є
            n->ids[i].push_back(id);
            return nullptr;
        }
        n->keys.insert(n->keys.begin() + i, key);
        n->ids.insert(n->ids.begin() + i, vector<int>{id});
        if ((int)n->keys.size() < m) return nullptr;

        // лист переповнився (3 ключі): 1 ключ лишається, 2 йдуть у новий лист
        BNode* r = new BNode(true);
        int mid = n->keys.size() / 2;
        r->keys.assign(n->keys.begin() + mid, n->keys.end());
        r->ids.assign(n->ids.begin() + mid, n->ids.end());
        n->keys.resize(mid);
        n->ids.resize(mid);
        r->next = n->next;
        n->next = r;
        upKey = r->keys[0];     // копія першого ключа нового листа йде в батька
        return r;
    }

    int i = 0;
    while (i < (int)n->keys.size() && key >= n->keys[i]) i++;
    int k;
    BNode* r = bInsert(n->child[i], key, id, k);
    if (!r) return nullptr;

    n->keys.insert(n->keys.begin() + i, k);
    n->child.insert(n->child.begin() + i + 1, r);
    if ((int)n->keys.size() < m) return nullptr;

    // внутрішній вузол переповнився: середній ключ іде в батька
    BNode* nr = new BNode(false);
    int mid = n->keys.size() / 2;
    upKey = n->keys[mid];
    nr->keys.assign(n->keys.begin() + mid + 1, n->keys.end());
    nr->child.assign(n->child.begin() + mid + 1, n->child.end());
    n->keys.resize(mid);
    n->child.resize(mid + 1);
    return nr;
}

void bInsert(int key, int id) {
    int k;
    BNode* r = bInsert(bRoot, key, id, k);
    if (r) {                    // розділився корінь — створюємо новий корінь
        BNode* root = new BNode(false);
        root->keys = { k };
        root->child = { bRoot, r };
        bRoot = root;
    }
}

void bPrint() {
    vector<BNode*> level = { bRoot };
    int lv = 0;
    while (!level.empty()) {
        cout << "Level " << lv++ << ": ";
        vector<BNode*> next;
        for (BNode* n : level) {
            cout << "[";
            for (int i = 0; i < (int)n->keys.size(); i++) {
                if (i) cout << " ";
                cout << n->keys[i];
                if (n->leaf) {
                    cout << "(";
                    for (int j = 0; j < (int)n->ids[i].size(); j++)
                        cout << (j ? "," : "") << "#" << n->ids[i][j];
                    cout << ")";
                }
            }
            cout << "]  ";
            for (BNode* c : n->child) next.push_back(c);
        }
        cout << "\n";
        level = next;
    }
}

// Завдання А: кількість записів з ключами з [lo, hi]
int bCount(int lo, int hi) {
    BNode* n = bRoot;
    while (!n->leaf) {          // спускаємося до листа, де мав би бути lo
        int i = 0;
        while (i < (int)n->keys.size() && lo >= n->keys[i]) i++;
        n = n->child[i];
    }
    int cnt = 0;
    while (n) {                 // ідемо по листах праворуч
        for (int i = 0; i < (int)n->keys.size(); i++) {
            if (n->keys[i] > hi) return cnt;
            if (n->keys[i] >= lo) cnt += n->ids[i].size();
        }
        n = n->next;
    }
    return cnt;
}

// ===================== M-дерево, M = 3 =====================
// У вузлі не більше 3 елементів.
// Елемент листа: точка + номер запису.
// Елемент внутрішнього вузла: центр (x, y) + радіус r + дитина;
// коло (центр, r) накриває всі точки піддерева дитини.

const int M = 3;

struct MNode;

struct MEntry {
    int x, y;
    double r;                   // радіус (у листі не використовується)
    int id;                     // номер запису (тільки в листі)
    MNode* child;               // дитина (тільки у внутрішньому вузлі)
};

struct MNode {
    bool leaf;
    vector<MEntry> e;
    MNode* parent = nullptr;
};

MNode* mRoot = new MNode{ true };

double dist(int x1, int y1, int x2, int y2) {
    return sqrt(double((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2)));
}

// радіус кола з центром у p, яке накриває всі елементи групи g
double radius(const vector<MEntry>& g, const MEntry& p, bool leaf) {
    double r = 0;
    for (const MEntry& e : g) {
        double d = dist(p.x, p.y, e.x, e.y) + (leaf ? 0 : e.r);
        if (d > r) r = d;
    }
    return r;
}

void mSplit(MNode* n) {
    vector<MEntry> E = n->e;    // 4 елементи
    double best = 1e18, r1 = 0, r2 = 0;
    int bi = 0, bj = 1;
    vector<MEntry> g1, g2;

    // перебираємо всі пари центрів (i, j); кожен елемент іде до ближчого центру;
    // беремо пару, де більший з двох радіусів найменший
    for (int i = 0; i < (int)E.size(); i++)
        for (int j = i + 1; j < (int)E.size(); j++) {
            vector<MEntry> a = { E[i] }, b = { E[j] };
            for (int k = 0; k < (int)E.size(); k++) {
                if (k == i || k == j) continue;
                if (dist(E[k].x, E[k].y, E[i].x, E[i].y) <= dist(E[k].x, E[k].y, E[j].x, E[j].y))
                    a.push_back(E[k]);
                else
                    b.push_back(E[k]);
            }
            double ra = radius(a, E[i], n->leaf), rb = radius(b, E[j], n->leaf);
            if (max(ra, rb) < best) {
                best = max(ra, rb);
                bi = i; bj = j; g1 = a; g2 = b; r1 = ra; r2 = rb;
            }
        }

    MNode* n2 = new MNode{ n->leaf };
    n->e = g1;
    n2->e = g2;
    if (!n->leaf)
        for (MEntry& e : n2->e) e.child->parent = n2;

    MEntry e1 = { E[bi].x, E[bi].y, r1, -1, n };
    MEntry e2 = { E[bj].x, E[bj].y, r2, -1, n2 };

    if (n == mRoot) {           // розділився корінь — новий корінь
        MNode* root = new MNode{ false };
        root->e = { e1, e2 };
        n->parent = n2->parent = root;
        mRoot = root;
        return;
    }
    MNode* p = n->parent;
    n2->parent = p;
    for (MEntry& e : p->e)
        if (e.child == n) { e = e1; break; }
    p->e.push_back(e2);
    if ((int)p->e.size() > M) mSplit(p);
}

void mInsert(const Record& rc) {
    MNode* n = mRoot;
    while (!n->leaf) {
        int best = -1;
        double bd = 1e18;
        // 1) коло, яке вже накриває точку, з найближчим центром
        for (int i = 0; i < (int)n->e.size(); i++) {
            double d = dist(rc.x, rc.y, n->e[i].x, n->e[i].y);
            if (d <= n->e[i].r && d < bd) { bd = d; best = i; }
        }
        // 2) якщо такого нема — коло, яке треба збільшити найменше
        if (best == -1) {
            for (int i = 0; i < (int)n->e.size(); i++) {
                double d = dist(rc.x, rc.y, n->e[i].x, n->e[i].y) - n->e[i].r;
                if (d < bd) { bd = d; best = i; }
            }
            n->e[best].r = dist(rc.x, rc.y, n->e[best].x, n->e[best].y);
        }
        n = n->e[best].child;
    }
    n->e.push_back({ rc.x, rc.y, 0, rc.id, nullptr });
    if ((int)n->e.size() > M) mSplit(n);
}

void mPrint() {
    vector<MNode*> level = { mRoot };
    int lv = 0;
    while (!level.empty()) {
        cout << "Level " << lv++ << ": ";
        vector<MNode*> next;
        for (MNode* n : level) {
            cout << "[";
            for (int i = 0; i < (int)n->e.size(); i++) {
                const MEntry& e = n->e[i];
                if (i) cout << " | ";
                cout << "(" << e.x << "," << e.y << ")";
                if (n->leaf) cout << "#" << e.id;
                else {
                    cout << " r=" << e.r;
                    next.push_back(e.child);
                }
            }
            cout << "]  ";
        }
        cout << "\n";
        level = next;
    }
}

// пошук усіх точок на відстані не більше rad від q
void mRange(MNode* n, int qx, int qy, double rad, vector<MEntry>& out) {
    for (const MEntry& e : n->e) {
        double d = dist(qx, qy, e.x, e.y);
        if (n->leaf) {
            if (d <= rad) out.push_back(e);
        }
        else if (d <= rad + e.r) {
            mRange(e.child, qx, qy, rad, out);
        }
    }
}

int main() {
    srand(time(0));
    cout << fixed << setprecision(1);

    // 1. Генеруємо 50 записів, точки не повторюються
    set<pair<int, int>> used;
    for (int i = 1; i <= N; i++) {
        Record r;
        r.id = i;
        r.key = rand() % 100 + 1;
        do {
            r.x = rand() % 101;
            r.y = rand() % 101;
        } while (used.count({ r.x, r.y }));
        used.insert({ r.x, r.y });
        recs.push_back(r);
    }

    cout << "Records (id, key, point):\n";
    for (const Record& r : recs)
        cout << setw(3) << r.id << setw(6) << r.key << "   (" << r.x << ", " << r.y << ")\n";

    // 2. Вставляємо в обидва індекси і виводимо їх за рівнями
    for (const Record& r : recs) {
        bInsert(r.key, r.id);
        mInsert(r);
    }

    cout << "\nB+ tree (m = 3): key(#record ids)\n";
    bPrint();
    cout << "\nM-tree (M = 3): internal nodes - (center) r=radius, leaves - (point)#id\n";
    mPrint();

    // 3. Завдання А, Б, В
    int K;
    cout << "\nEnter K: ";
    cin >> K;
    cout << "A) Records with keys in [" << K << ", " << K + 30 << "]: " << bCount(K, K + 30) << "\n";

    int qx, qy;
    cout << "\nEnter point q (x y): ";
    cin >> qx >> qy;

    vector<MEntry> found;
    mRange(mRoot, qx, qy, 25, found);
    cout << "B) Points within distance 25 of q: ";
    if (found.empty()) cout << "none";
    for (const MEntry& e : found) cout << "(" << e.x << ", " << e.y << ") ";
    cout << "\n";

    found.clear();
    mRange(mRoot, qx, qy, 0, found);
    if (found.empty())
        cout << "C) No record with point q\n";
    else
        cout << "C) Record with point q: id " << found[0].id << ", key " << recs[found[0].id - 1].key << "\n";

    return 0;
}