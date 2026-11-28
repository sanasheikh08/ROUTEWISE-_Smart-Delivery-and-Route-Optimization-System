/*
 * RouteWise - Smart Delivery and Route Optimization System
 * File 2 of 3: routewise.cpp  (implementation)
 *
 * Optional data file format (one record per line, fields separated by '|',
 * lines starting with '#' are comments):
 *
 *   LOCATION|Warehouse
 *   ROAD|Warehouse|City Center|5
 *   CUSTOMER|Ali Khan|0300-1234567|Gulberg, Lahore
 *   PARCEL|<customerId>|<source>|<destination>|<weightKg>|<priority 1-5>
 *
 * Customer IDs are generated automatically starting from 1001 in file order.
 */

#include "routewise.h"

#include <iostream>
#include <iomanip>
#include <fstream>

using namespace std;

/* =====================================================================
 *  HELPERS
 * ===================================================================== */

const char* statusName(ParcelStatus s) {
    switch (s) {
    case REGISTERED: return "Registered";
    case PENDING:    return "Pending";
    case IN_TRANSIT: return "In Transit";
    case DELIVERED:  return "Delivered";
    }
    return "Unknown";
}

void printParcelHeader() {
    cout << left << setw(8) << "Track"
        << setw(7) << "Cust"
        << setw(18) << "Source"
        << setw(18) << "Destination"
        << setw(8) << "Wt(kg)"
        << setw(5) << "Pri"
        << setw(9) << "Type"
        << "Status" << "\n";
    cout << string(80, '-') << "\n";
}

void printParcelRow(const Parcel* p) {
    cout << left << setw(8) << p->trackingId
        << setw(7) << p->customerId
        << setw(18) << p->source
        << setw(18) << p->destination
        << setw(8) << fixed << setprecision(1) << p->weight << defaultfloat
        << setw(5) << p->priority
        << setw(9) << (p->status == REGISTERED ? "-" : (p->urgent ? "Urgent" : "Normal"))
        << statusName(p->status) << "\n";
}

char lowerChar(char c) {
    if (c >= 'A' && c <= 'Z') return (char)(c + ('a' - 'A'));
    return c;
}

bool isDigitChar(char c) { return c >= '0' && c <= '9'; }

bool isSpaceChar(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

int toInt(const string& s) {
    int v = 0;
    for (size_t i = 0; i < s.size() && isDigitChar(s[i]); i++) {
        if (v > 99999999) break;                 // guard against overflow
        v = v * 10 + (s[i] - '0');
    }
    return v;
}

double toDouble(const string& s) {
    double v = 0;
    size_t i = 0;
    while (i < s.size() && isDigitChar(s[i])) {
        v = v * 10 + (s[i] - '0');
        i++;
    }
    if (i < s.size() && s[i] == '.') {
        i++;
        double scale = 0.1;
        while (i < s.size() && isDigitChar(s[i])) {
            v += (s[i] - '0') * scale;
            scale /= 10;
            i++;
        }
    }
    return v;
}

string trimText(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isSpaceChar(s[a])) a++;
    while (b > a && isSpaceChar(s[b - 1])) b--;
    return s.substr(a, b - a);
}

static bool sameText(const string& a, const string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++)
        if (lowerChar(a[i]) != lowerChar(b[i])) return false;
    return true;
}

static bool allDigits(const string& s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++)
        if (!isDigitChar(s[i])) return false;
    return true;
}

/* Splits "a|b|c" into out[0..]; returns number of fields (at most maxFields). */
static int splitFields(const string& line, string* out, int maxFields) {
    int k = 0;
    size_t start = 0;
    while (k < maxFields) {
        size_t bar = line.find('|', start);
        if (bar == string::npos) {
            out[k++] = trimText(line.substr(start));
            break;
        }
        out[k++] = trimText(line.substr(start, bar - start));
        start = bar + 1;
    }
    return k;
}

/* =====================================================================
 *  IntQueue
 * ===================================================================== */

IntQueue::IntQueue() : head(0), tail(0), count(0) {}

IntQueue::~IntQueue() {
    while (head) {
        IntNode* n = head->next;
        delete head;
        head = n;
    }
}

void IntQueue::enqueue(int v) {
    IntNode* n = new IntNode;
    n->value = v;
    n->next = 0;
    if (tail) tail->next = n; else head = n;
    tail = n;
    count++;
}

void IntQueue::pushFront(int v) {
    IntNode* n = new IntNode;
    n->value = v;
    n->next = head;
    head = n;
    if (!tail) tail = n;
    count++;
}

bool IntQueue::dequeue(int& v) {
    if (!head) return false;
    IntNode* n = head;
    v = n->value;
    head = n->next;
    if (!head) tail = 0;
    delete n;
    count--;
    return true;
}

bool IntQueue::removeValue(int v) {
    IntNode* prev = 0;
    IntNode* cur = head;
    while (cur) {
        if (cur->value == v) {
            if (prev) prev->next = cur->next; else head = cur->next;
            if (cur == tail) tail = prev;
            delete cur;
            count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

/* =====================================================================
 *  IntStack
 * ===================================================================== */

IntStack::IntStack() : top(0), count(0) {}

IntStack::~IntStack() {
    while (top) {
        IntNode* n = top->next;
        delete top;
        top = n;
    }
}

void IntStack::push(int v) {
    IntNode* n = new IntNode;
    n->value = v;
    n->next = top;
    top = n;
    count++;
}

bool IntStack::pop(int& v) {
    if (!top) return false;
    IntNode* n = top;
    v = n->value;
    top = n->next;
    delete n;
    count--;
    return true;
}

/* =====================================================================
 *  UndoStack
 * ===================================================================== */

UndoStack::UndoStack() : top(0), count(0) {}

UndoStack::~UndoStack() {
    while (top) {
        UndoNode* n = top->next;
        delete top;
        top = n;
    }
}

void UndoStack::push(OpType type, int trackingId, ParcelStatus prev) {
    UndoNode* n = new UndoNode;
    n->type = type;
    n->trackingId = trackingId;
    n->prevStatus = prev;
    n->next = top;
    top = n;
    count++;
}

bool UndoStack::pop(UndoNode& out) {
    if (!top) return false;
    UndoNode* n = top;
    out.type = n->type;
    out.trackingId = n->trackingId;
    out.prevStatus = n->prevStatus;
    out.next = 0;
    top = n->next;
    delete n;
    count--;
    return true;
}

/* =====================================================================
 *  DeliveryHistory (doubly linked list)
 *  Every parcel that has been dispatched ("processed") is recorded here;
 *  its status column shows whether it is still In Transit or Delivered.
 * ===================================================================== */

DeliveryHistory::DeliveryHistory() : head(0), tail(0), count(0), counter(0) {}

DeliveryHistory::~DeliveryHistory() {
    while (head) {
        HistNode* n = head->next;
        delete head;
        head = n;
    }
}

void DeliveryHistory::append(Parcel* p) {
    HistNode* n = new HistNode;
    n->parcel = p;
    n->order = ++counter;
    n->prev = tail;
    n->next = 0;
    if (tail) tail->next = n; else head = n;
    tail = n;
    count++;
}

bool DeliveryHistory::removeById(int trackingId) {
    for (HistNode* cur = head; cur; cur = cur->next) {
        if (cur->parcel->trackingId == trackingId) {
            if (cur->prev) cur->prev->next = cur->next; else head = cur->next;
            if (cur->next) cur->next->prev = cur->prev; else tail = cur->prev;
            delete cur;
            count--;
            return true;
        }
    }
    return false;
}

static void printHistoryHeader() {
    cout << left << setw(5) << "#" << setw(8) << "Track" << setw(7) << "Cust"
        << setw(18) << "Source" << setw(18) << "Destination" << "Status" << "\n";
    cout << string(70, '-') << "\n";
}

static void printHistoryRow(const HistNode* h) {
    cout << left << setw(5) << h->order
        << setw(8) << h->parcel->trackingId
        << setw(7) << h->parcel->customerId
        << setw(18) << h->parcel->source
        << setw(18) << h->parcel->destination
        << statusName(h->parcel->status) << "\n";
}

void DeliveryHistory::display() const {
    if (!head) {
        cout << "  (no processed deliveries)\n";
        return;
    }
    printHistoryHeader();
    for (HistNode* cur = head; cur; cur = cur->next) printHistoryRow(cur);
}

void DeliveryHistory::displayBackward() const {
    if (!tail) {
        cout << "  (no processed deliveries)\n";
        return;
    }
    printHistoryHeader();
    for (HistNode* cur = tail; cur; cur = cur->prev) printHistoryRow(cur);
}

/* =====================================================================
 *  CustomerList
 * ===================================================================== */

CustomerList::CustomerList() : head(0), tail(0), count(0) {}

CustomerList::~CustomerList() {
    while (head) {
        Customer* n = head->next;
        delete head;
        head = n;
    }
}

Customer* CustomerList::add(int id, const string& name, const string& phone, const string& address) {
    Customer* c = new Customer;
    c->id = id;
    c->name = name;
    c->phone = phone;
    c->address = address;
    c->next = 0;
    if (tail) tail->next = c; else head = c;
    tail = c;
    count++;
    return c;
}

Customer* CustomerList::find(int id) const {
    for (Customer* c = head; c; c = c->next)
        if (c->id == id) return c;
    return 0;
}

void CustomerList::display() const {
    if (!head) {
        cout << "  (no customers registered)\n";
        return;
    }
    cout << left << setw(7) << "ID" << setw(22) << "Name" << setw(16) << "Phone" << "Address" << "\n";
    cout << string(70, '-') << "\n";
    for (Customer* c = head; c; c = c->next)
        cout << left << setw(7) << c->id << setw(22) << c->name
        << setw(16) << c->phone << c->address << "\n";
}

/* =====================================================================
 *  UrgentHeap (max-heap by priority, then earliest arrival)
 * ===================================================================== */

UrgentHeap::UrgentHeap() : data(0), count(0), capacity(16) {
    data = new HeapEntry[capacity];
}

UrgentHeap::UrgentHeap(const UrgentHeap& other)
    : data(0), count(other.count), capacity(other.capacity) {
    data = new HeapEntry[capacity];
    for (int i = 0; i < count; i++) data[i] = other.data[i];
}

UrgentHeap::~UrgentHeap() {
    delete[] data;
}

bool UrgentHeap::before(const HeapEntry& a, const HeapEntry& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    return a.seq < b.seq;
}

void UrgentHeap::siftUp(int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!before(data[i], data[p])) break;
        HeapEntry t = data[i]; data[i] = data[p]; data[p] = t;
        i = p;
    }
}

void UrgentHeap::siftDown(int i) {
    while (true) {
        int l = 2 * i + 1, r = l + 1, best = i;
        if (l < count && before(data[l], data[best])) best = l;
        if (r < count && before(data[r], data[best])) best = r;
        if (best == i) break;
        HeapEntry t = data[i]; data[i] = data[best]; data[best] = t;
        i = best;
    }
}

void UrgentHeap::grow() {
    int newCap = capacity * 2;
    HeapEntry* bigger = new HeapEntry[newCap];
    for (int i = 0; i < count; i++) bigger[i] = data[i];
    delete[] data;
    data = bigger;
    capacity = newCap;
}

void UrgentHeap::push(const HeapEntry& e) {
    if (count == capacity) grow();
    data[count] = e;
    siftUp(count);
    count++;
}

bool UrgentHeap::pop(HeapEntry& out) {
    if (count == 0) return false;
    out = data[0];
    count--;
    if (count > 0) {
        data[0] = data[count];
        siftDown(0);
    }
    return true;
}

bool UrgentHeap::removeById(int trackingId) {
    for (int i = 0; i < count; i++) {
        if (data[i].trackingId == trackingId) {
            count--;
            if (i < count) {
                data[i] = data[count];
                siftUp(i);          // the moved element may belong higher...
                siftDown(i);        // ...or lower, so both directions are tried
            }
            return true;
        }
    }
    return false;
}

/* =====================================================================
 *  ParcelHashTable (linear probing, rehash at 60% load)
 * ===================================================================== */

ParcelHashTable::ParcelHashTable(int initialCap)
    : table(0), capacity(initialCap), count(0), collisions(0) {
    table = new Parcel * [capacity];
    for (int i = 0; i < capacity; i++) table[i] = 0;
}

ParcelHashTable::~ParcelHashTable() {
    for (int i = 0; i < capacity; i++) delete table[i];   // table owns the parcels
    delete[] table;
}

int ParcelHashTable::hashFn(int key, int cap) {
    unsigned h = (unsigned)key * 2654435761u;             // multiplicative hashing
    return (int)((h >> 8) % (unsigned)cap);
}

void ParcelHashTable::rehash() {
    int newCap = capacity * 2 + 1;
    Parcel** bigger = new Parcel * [newCap];
    for (int i = 0; i < newCap; i++) bigger[i] = 0;
    for (int i = 0; i < capacity; i++) {
        if (!table[i]) continue;
        int idx = hashFn(table[i]->trackingId, newCap);
        while (bigger[idx]) idx = (idx + 1) % newCap;
        bigger[idx] = table[i];
    }
    delete[] table;
    table = bigger;
    capacity = newCap;
}

bool ParcelHashTable::insert(Parcel* p) {
    if (count * 10 >= capacity * 6) rehash();
    int idx = hashFn(p->trackingId, capacity);
    int probes = 0;
    while (table[idx]) {
        if (table[idx]->trackingId == p->trackingId) return false;
        idx = (idx + 1) % capacity;
        probes++;
    }
    if (probes > 0) collisions++;
    table[idx] = p;
    count++;
    return true;
}

Parcel* ParcelHashTable::search(int trackingId, int* probes) const {
    int idx = hashFn(trackingId, capacity);
    int n = 1;
    while (table[idx]) {
        if (table[idx]->trackingId == trackingId) {
            if (probes) *probes = n;
            return table[idx];
        }
        idx = (idx + 1) % capacity;
        n++;
    }
    if (probes) *probes = n;
    return 0;
}

/* =====================================================================
 *  Tree helpers (shared by BST and AVL)
 * ===================================================================== */

static TreeNode* newTreeNode(Parcel* p) {
    TreeNode* t = new TreeNode;
    t->parcel = p;
    t->left = 0;
    t->right = 0;
    t->height = 1;
    return t;
}

static void destroyTree(TreeNode* t) {
    if (!t) return;
    destroyTree(t->left);
    destroyTree(t->right);
    delete t;
}

static int levels(const TreeNode* t) {
    if (!t) return 0;
    int l = levels(t->left), r = levels(t->right);
    return 1 + (l > r ? l : r);
}

static long sumDepth(const TreeNode* t, int depth) {
    if (!t) return 0;
    return depth + sumDepth(t->left, depth + 1) + sumDepth(t->right, depth + 1);
}

static int statusCount(const TreeNode* t, ParcelStatus s) {
    if (!t) return 0;
    return (t->parcel->status == s ? 1 : 0) + statusCount(t->left, s) + statusCount(t->right, s);
}

static void inorderPrint(const TreeNode* t) {
    if (!t) return;
    inorderPrint(t->left);
    printParcelRow(t->parcel);
    inorderPrint(t->right);
}

/* =====================================================================
 *  BST
 * ===================================================================== */

BST::BST() : root(0), count(0) {}

BST::~BST() { destroyTree(root); }

bool BST::insert(Parcel* p) {
    TreeNode** cur = &root;
    while (*cur) {
        int key = (*cur)->parcel->trackingId;
        if (p->trackingId == key) return false;
        cur = (p->trackingId < key) ? &(*cur)->left : &(*cur)->right;
    }
    *cur = newTreeNode(p);
    count++;
    return true;
}

Parcel* BST::search(int trackingId, int* steps) const {
    TreeNode* cur = root;
    int n = 0;
    while (cur) {
        n++;
        int key = cur->parcel->trackingId;
        if (trackingId == key) {
            if (steps) *steps = n;
            return cur->parcel;
        }
        cur = (trackingId < key) ? cur->left : cur->right;
    }
    if (steps) *steps = n;
    return 0;
}

int BST::height() const { return levels(root); }

long BST::totalDepth() const { return sumDepth(root, 1); }

int BST::countStatus(ParcelStatus s) const { return statusCount(root, s); }

void BST::displayInOrder() const {
    if (!root) {
        cout << "  (no parcels registered)\n";
        return;
    }
    printParcelHeader();
    inorderPrint(root);
}

/* =====================================================================
 *  AVL
 * ===================================================================== */

static int nodeHeight(const TreeNode* t) { return t ? t->height : 0; }

static void updateHeight(TreeNode* t) {
    int l = nodeHeight(t->left), r = nodeHeight(t->right);
    t->height = 1 + (l > r ? l : r);
}

static TreeNode* rotateRight(TreeNode* y) {
    TreeNode* x = y->left;
    y->left = x->right;
    x->right = y;
    updateHeight(y);
    updateHeight(x);
    return x;
}

static TreeNode* rotateLeft(TreeNode* x) {
    TreeNode* y = x->right;
    x->right = y->left;
    y->left = x;
    updateHeight(x);
    updateHeight(y);
    return y;
}

AVL::AVL() : BST() {}

TreeNode* AVL::insertNode(TreeNode* node, Parcel* p, bool& inserted) {
    if (!node) {
        inserted = true;
        return newTreeNode(p);
    }
    if (p->trackingId < node->parcel->trackingId)
        node->left = insertNode(node->left, p, inserted);
    else if (p->trackingId > node->parcel->trackingId)
        node->right = insertNode(node->right, p, inserted);
    else {
        inserted = false;
        return node;
    }

    updateHeight(node);
    int balance = nodeHeight(node->left) - nodeHeight(node->right);

    if (balance > 1) {                                        // left heavy
        if (nodeHeight(node->left->left) < nodeHeight(node->left->right))
            node->left = rotateLeft(node->left);              // left-right case
        return rotateRight(node);
    }
    if (balance < -1) {                                       // right heavy
        if (nodeHeight(node->right->right) < nodeHeight(node->right->left))
            node->right = rotateRight(node->right);           // right-left case
        return rotateLeft(node);
    }
    return node;
}

bool AVL::insert(Parcel* p) {
    bool inserted = false;
    root = insertNode(root, p, inserted);
    if (inserted) count++;
    return inserted;
}

/* =====================================================================
 *  Graph
 * ===================================================================== */

Graph::Graph() : names(0), adj(0), matrix(0), n(0), cap(8), roads(0) {
    names = new string[cap];
    adj = new Edge * [cap];
    matrix = new int* [cap];
    for (int i = 0; i < cap; i++) {
        adj[i] = 0;
        matrix[i] = new int[cap];
        for (int j = 0; j < cap; j++) matrix[i][j] = 0;
    }
}

Graph::~Graph() {
    for (int i = 0; i < cap; i++) {
        Edge* e = adj[i];
        while (e) {
            Edge* nx = e->next;
            delete e;
            e = nx;
        }
        delete[] matrix[i];
    }
    delete[] adj;
    delete[] matrix;
    delete[] names;
}

void Graph::grow() {
    int newCap = cap * 2;
    string* newNames = new string[newCap];
    Edge** newAdj = new Edge * [newCap];
    int** newMatrix = new int* [newCap];
    for (int i = 0; i < newCap; i++) {
        newAdj[i] = 0;
        newMatrix[i] = new int[newCap];
        for (int j = 0; j < newCap; j++) newMatrix[i][j] = 0;
    }
    for (int i = 0; i < n; i++) {
        newNames[i] = names[i];
        newAdj[i] = adj[i];
        for (int j = 0; j < n; j++) newMatrix[i][j] = matrix[i][j];
    }
    for (int i = 0; i < cap; i++) delete[] matrix[i];
    delete[] matrix;
    delete[] adj;
    delete[] names;
    names = newNames;
    adj = newAdj;
    matrix = newMatrix;
    cap = newCap;
}

int Graph::findLocation(const string& name) const {
    for (int i = 0; i < n; i++)
        if (sameText(names[i], name)) return i;
    return -1;
}

int Graph::addLocation(const string& name) {
    if (name.empty() || findLocation(name) >= 0) return -1;
    if (n == cap) grow();
    names[n] = name;
    adj[n] = 0;
    n++;
    return n - 1;
}

void Graph::appendEdge(int from, int to, int w) {
    Edge* e = new Edge;
    e->to = to;
    e->weight = w;
    e->next = 0;
    if (!adj[from]) {
        adj[from] = e;
        return;
    }
    Edge* t = adj[from];
    while (t->next) t = t->next;
    t->next = e;
}

bool Graph::addRoad(int u, int v, int weight) {
    if (u < 0 || v < 0 || u >= n || v >= n || u == v || weight <= 0) return false;
    if (matrix[u][v] > 0) {                                   // road exists: update weight
        for (Edge* e = adj[u]; e; e = e->next) if (e->to == v) e->weight = weight;
        for (Edge* e = adj[v]; e; e = e->next) if (e->to == u) e->weight = weight;
    }
    else {
        appendEdge(u, v, weight);
        appendEdge(v, u, weight);
        roads++;
    }
    matrix[u][v] = matrix[v][u] = weight;
    return true;
}

void Graph::displayList() const {
    cout << "\nAdjacency List:\n";
    for (int i = 0; i < n; i++) {
        cout << "  " << left << setw(18) << names[i] << ":";
        if (!adj[i]) cout << " (no roads)";
        for (Edge* e = adj[i]; e; e = e->next)
            cout << "  -> " << names[e->to] << " (" << e->weight << " km)";
        cout << "\n";
    }
}

void Graph::displayMatrix() const {
    cout << "\nAdjacency Matrix (km, '-' = no direct road):\n      ";
    for (int j = 0; j < n; j++) cout << setw(5) << (j + 1);
    cout << "\n";
    for (int i = 0; i < n; i++) {
        cout << "  " << right << setw(3) << (i + 1) << " ";
        for (int j = 0; j < n; j++) {
            if (matrix[i][j] > 0) cout << setw(5) << matrix[i][j];
            else cout << setw(5) << (i == j ? "0" : "-");
        }
        cout << "  " << left << names[i] << "\n";
    }
}

void Graph::bfs(int src, int dest) const {
    bool* visited = new bool[n]();
    IntQueue q;
    int reached = 0;

    cout << "BFS order: ";
    visited[src] = true;
    q.enqueue(src);
    int u;
    while (q.dequeue(u)) {
        cout << (reached ? " -> " : "") << names[u];
        reached++;
        for (Edge* e = adj[u]; e; e = e->next) {
            if (!visited[e->to]) {
                visited[e->to] = true;
                q.enqueue(e->to);
            }
        }
    }
    cout << "\nLocations reached: " << reached << " of " << n << "\n";
    if (dest >= 0)
        cout << names[dest] << (visited[dest] ? " IS reachable from " : " is NOT reachable from ")
        << names[src] << ".\n";
    delete[] visited;
}

void Graph::dfs(int src, int dest) const {
    bool* visited = new bool[n]();
    int* tmp = new int[n];
    IntStack st;
    int reached = 0;

    cout << "DFS order: ";
    st.push(src);
    int u;
    while (st.pop(u)) {
        if (visited[u]) continue;
        visited[u] = true;
        cout << (reached ? " -> " : "") << names[u];
        reached++;
        int k = 0;
        for (Edge* e = adj[u]; e; e = e->next)
            if (!visited[e->to]) tmp[k++] = e->to;
        for (int i = k - 1; i >= 0; i--) st.push(tmp[i]);     // keeps adjacency order
    }
    cout << "\nLocations reached: " << reached << " of " << n << "\n";
    if (dest >= 0)
        cout << names[dest] << (visited[dest] ? " IS reachable from " : " is NOT reachable from ")
        << names[src] << ".\n";
    delete[] tmp;
    delete[] visited;
}

void Graph::shortestPath(int src, int dest) const {
    int* dist = new int[n];
    int* prev = new int[n];
    bool* done = new bool[n]();
    for (int i = 0; i < n; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[src] = 0;

    for (int iter = 0; iter < n; iter++) {
        int u = -1;
        for (int i = 0; i < n; i++)
            if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
        if (u == -1 || u == dest) break;
        done[u] = true;
        for (Edge* e = adj[u]; e; e = e->next) {
            if (!done[e->to] && dist[u] + e->weight < dist[e->to]) {
                dist[e->to] = dist[u] + e->weight;
                prev[e->to] = u;
            }
        }
    }

    cout << "Source: " << names[src] << "\nDestination: " << names[dest] << "\n\n";
    if (dist[dest] == INF) {
        cout << "No route exists between these locations.\n";
    }
    else {
        int* path = new int[n];
        int len = 0;
        for (int v = dest; v != -1; v = prev[v]) path[len++] = v;
        cout << "Recommended Route:\n";
        for (int i = len - 1; i >= 0; i--)
            cout << names[path[i]] << (i ? " -> " : "");
        cout << "\n\nTotal Distance: " << dist[dest] << " km\n";
        delete[] path;
    }
    delete[] dist;
    delete[] prev;
    delete[] done;
}

void Graph::minimumSpanningTree() const {
    if (n == 0) {
        cout << "The network is empty.\n";
        return;
    }
    int* key = new int[n];
    int* parent = new int[n];
    bool* inTree = new bool[n];
    for (int i = 0; i < n; i++) {
        key[i] = INF;
        parent[i] = -1;
        inTree[i] = false;
    }

    int total = 0, edges = 0, components = 0;
    cout << "Selected connections:\n";
    for (int s = 0; s < n; s++) {
        if (inTree[s]) continue;
        components++;
        key[s] = 0;
        while (true) {
            int u = -1;
            for (int i = 0; i < n; i++)
                if (!inTree[i] && key[i] < INF && (u == -1 || key[i] < key[u])) u = i;
            if (u == -1) break;
            inTree[u] = true;
            if (parent[u] != -1) {
                cout << "  " << left << setw(18) << names[parent[u]] << " --  "
                    << setw(18) << names[u] << " " << key[u] << " km\n";
                total += key[u];
                edges++;
            }
            for (int v = 0; v < n; v++)
                if (matrix[u][v] > 0 && !inTree[v] && matrix[u][v] < key[v]) {
                    key[v] = matrix[u][v];
                    parent[v] = u;
                }
        }
    }
    cout << "\nRoads selected: " << edges << "\nTotal network cost: " << total << " km\n";
    if (components > 1)
        cout << "Note: the network is not fully connected; this is a minimum spanning forest of "
        << components << " separate parts.\n";

    delete[] key;
    delete[] parent;
    delete[] inTree;
}

/* =====================================================================
 *  RouteWise : helpers
 * ===================================================================== */

RouteWise::RouteWise()
    : nextCustomerId(1001), nextTrackingId(5001), nextSeq(1) {
}

int RouteWise::resolveLocation(const string& text) const {
    string t = trimText(text);
    if (allDigits(t) && t.size() < 6) {
        int idx = toInt(t) - 1;
        if (idx >= 0 && idx < city.size()) return idx;
    }
    return city.findLocation(t);
}

Parcel* RouteWise::requireParcel(int trackingId) {
    Parcel* p = parcels.search(trackingId);
    if (!p) cout << "No parcel found with tracking ID " << trackingId << ".\n";
    return p;
}

void RouteWise::showRoute(const Parcel* p) const {
    int s = city.findLocation(p->source), d = city.findLocation(p->destination);
    if (s < 0 || d < 0) return;
    cout << "\nSuggested delivery route:\n";
    city.shortestPath(s, d);
}

Customer* RouteWise::createCustomer(const string& name, const string& phone, const string& address) {
    return customers.add(nextCustomerId++, name, phone, address);
}

Parcel* RouteWise::createParcel(int customerId, const string& src, const string& dst,
    double weight, int priority) {
    lastError.clear();
    if (!customers.find(customerId)) { lastError = "Customer ID not found."; return 0; }
    int s = resolveLocation(src), d = resolveLocation(dst);
    if (s < 0) { lastError = "Source '" + src + "' is not a location in the city network."; return 0; }
    if (d < 0) { lastError = "Destination '" + dst + "' is not a location in the city network."; return 0; }
    if (s == d) { lastError = "Source and destination must be different."; return 0; }
    if (weight <= 0) { lastError = "Weight must be positive."; return 0; }
    if (priority < 1 || priority > 5) { lastError = "Priority must be between 1 and 5."; return 0; }

    Parcel* p = new Parcel;
    p->trackingId = nextTrackingId++;
    p->customerId = customerId;
    p->source = city.name(s);
    p->destination = city.name(d);
    p->weight = weight;
    p->priority = priority;
    p->status = REGISTERED;
    p->urgent = false;
    p->arrivalSeq = 0;

    parcels.insert(p);       // hash table owns the parcel
    bst.insert(p);
    avl.insert(p);
    return p;
}

/* =====================================================================
 *  Module 1 : customers and parcels
 * ===================================================================== */

void RouteWise::registerCustomer(const string& name, const string& phone, const string& address) {
    if (name.empty()) {
        cout << "Customer name cannot be empty.\n";
        return;
    }
    Customer* c = createCustomer(name, phone, address);
    cout << "Customer registered. Customer ID: " << c->id << "\n";
}

void RouteWise::registerParcel(int customerId, const string& src, const string& dst,
    double weight, int priority) {
    Parcel* p = createParcel(customerId, src, dst, weight, priority);
    if (!p) {
        cout << "Could not register parcel: " << lastError << "\n";
        return;
    }
    cout << "Parcel registered. Tracking ID: " << p->trackingId << "\n";
}

void RouteWise::searchParcel(int trackingId) {
    int probes = 0, bstSteps = 0, avlSteps = 0;
    Parcel* p = parcels.search(trackingId, &probes);
    if (!p) {
        cout << "No parcel found with tracking ID " << trackingId
            << " (hash table checked " << probes << " slot(s)).\n";
        return;
    }
    bst.search(trackingId, &bstSteps);
    avl.search(trackingId, &avlSteps);
    cout << "\nParcel found.\n";
    printParcelHeader();
    printParcelRow(p);
    Customer* c = customers.find(p->customerId);
    if (c) cout << "Customer: " << c->name << " (" << c->phone << ")\n";
    cout << "Lookup cost -> hash table: " << probes << " probe(s), BST: " << bstSteps
        << " comparison(s), AVL: " << avlSteps << " comparison(s)\n";
}

void RouteWise::displayRecords() const {
    cout << "\n--- Customers ---\n";
    customers.display();
    cout << "\n--- Parcels (sorted by tracking ID, from the AVL index) ---\n";
    avl.displayInOrder();
    cout << "\n--- Delivery history (processed and completed, oldest first) ---\n";
    history.display();
}

/* =====================================================================
 *  Modules 2 and 3 : dispatch, history, undo
 * ===================================================================== */

void RouteWise::addNormalRequest(int trackingId) {
    Parcel* p = requireParcel(trackingId);
    if (!p) return;
    if (p->status != REGISTERED) {
        cout << "Parcel " << trackingId << " cannot be requested (current status: "
            << statusName(p->status) << ").\n";
        return;
    }
    undoStack.push(OP_REQUEST, trackingId, p->status);
    p->urgent = false;
    p->arrivalSeq = nextSeq++;
    p->status = PENDING;
    normalQueue.enqueue(trackingId);
    cout << "Normal delivery request added to the queue (position " << normalQueue.size() << ").\n";
}

void RouteWise::addUrgentRequest(int trackingId) {
    Parcel* p = requireParcel(trackingId);
    if (!p) return;
    if (p->status != REGISTERED) {
        cout << "Parcel " << trackingId << " cannot be requested (current status: "
            << statusName(p->status) << ").\n";
        return;
    }
    undoStack.push(OP_REQUEST, trackingId, p->status);
    p->urgent = true;
    p->arrivalSeq = nextSeq++;
    p->status = PENDING;
    HeapEntry e;
    e.trackingId = trackingId;
    e.priority = p->priority;
    e.seq = p->arrivalSeq;
    urgentHeap.push(e);
    cout << "Urgent delivery request added to the priority heap (priority " << p->priority << ").\n";
}

void RouteWise::processNext() {
    Parcel* p = 0;
    if (!urgentHeap.isEmpty()) {
        HeapEntry e;
        urgentHeap.pop(e);
        p = parcels.search(e.trackingId);
        cout << "Dispatching URGENT parcel " << e.trackingId << " (priority " << e.priority << ").\n";
    }
    else if (!normalQueue.isEmpty()) {
        int id;
        normalQueue.dequeue(id);
        p = parcels.search(id);
        cout << "Dispatching NORMAL parcel " << id << " (first in queue).\n";
    }
    else {
        cout << "There are no pending deliveries.\n";
        return;
    }
    if (!p) return;
    undoStack.push(OP_PROCESS, p->trackingId, p->status);
    p->status = IN_TRANSIT;
    history.append(p);                       // processed deliveries are recorded in the history
    printParcelHeader();
    printParcelRow(p);
    showRoute(p);
}

void RouteWise::markDelivered(int trackingId) {
    Parcel* p = requireParcel(trackingId);
    if (!p) return;
    if (p->status != IN_TRANSIT) {
        cout << "Only parcels that are In Transit can be marked as delivered (current status: "
            << statusName(p->status) << ").\n";
        return;
    }
    undoStack.push(OP_DELIVER, trackingId, p->status);
    p->status = DELIVERED;                   // its history entry now shows "Delivered"
    cout << "Parcel " << trackingId << " marked as delivered (delivery history updated).\n";
}

void RouteWise::undoLast() {
    UndoNode op;
    if (!undoStack.pop(op)) {
        cout << "Nothing to undo.\n";
        return;
    }
    Parcel* p = parcels.search(op.trackingId);
    if (!p) return;

    switch (op.type) {
    case OP_REQUEST:                                   // withdraw the request
        if (p->urgent) urgentHeap.removeById(op.trackingId);
        else normalQueue.removeValue(op.trackingId);
        p->status = op.prevStatus;
        cout << "Undone: delivery request for parcel " << op.trackingId << " withdrawn.\n";
        break;
    case OP_PROCESS:                                   // put the parcel back where it was
        history.removeById(op.trackingId);
        if (p->urgent) {
            HeapEntry e;
            e.trackingId = p->trackingId;
            e.priority = p->priority;
            e.seq = p->arrivalSeq;
            urgentHeap.push(e);
        }
        else {
            normalQueue.pushFront(p->trackingId);
        }
        p->status = op.prevStatus;
        cout << "Undone: dispatch of parcel " << op.trackingId << " reversed (back to pending).\n";
        break;
    case OP_DELIVER:
        p->status = op.prevStatus;
        cout << "Undone: delivery of parcel " << op.trackingId << " reversed (back to In Transit).\n";
        break;
    }
}

void RouteWise::displayPending() const {
    cout << "\n--- Urgent deliveries (in dispatch order) ---\n";
    if (urgentHeap.isEmpty()) {
        cout << "  (none)\n";
    }
    else {
        UrgentHeap copy(urgentHeap);                       // pop a copy so the real heap is untouched
        HeapEntry e;
        printParcelHeader();
        while (copy.pop(e)) {
            Parcel* p = parcels.search(e.trackingId);
            if (p) printParcelRow(p);
        }
    }
    cout << "\n--- Normal deliveries (queue, front first) ---\n";
    if (normalQueue.isEmpty()) {
        cout << "  (none)\n";
    }
    else {
        printParcelHeader();
        for (const IntNode* n = normalQueue.front(); n; n = n->next) {
            Parcel* p = parcels.search(n->value);
            if (p) printParcelRow(p);
        }
    }
}

/* =====================================================================
 *  Module 4 : BST vs AVL
 * ===================================================================== */

static void reportTree(const char* label, const BST& t) {
    int n = t.size();
    int minH = 0;
    while (((1L << minH) - 1) < n) minH++;
    cout << left << setw(6) << label << setw(8) << n << setw(10) << t.height() << setw(16) << minH;
    if (n > 0) cout << fixed << setprecision(2) << (double)t.totalDepth() / n << defaultfloat;
    else cout << "-";
    cout << "\n";
}

static void reportHeader() {
    cout << left << setw(6) << "Tree" << setw(8) << "Nodes" << setw(10) << "Height"
        << setw(16) << "Best possible" << "Avg. comparisons per search\n";
    cout << string(66, '-') << "\n";
}

void RouteWise::compareTrees(int demoSize) const {
    cout << "\n=== Registered parcels ===\n";
    reportHeader();
    reportTree("BST", bst);
    reportTree("AVL", avl);

    if (demoSize > 0) {
        BST b;
        AVL a;
        Parcel** dummy = new Parcel * [demoSize];
        for (int i = 0; i < demoSize; i++) {               // keys inserted in sorted order (worst case for a BST)
            dummy[i] = new Parcel;
            dummy[i]->trackingId = i + 1;
            dummy[i]->customerId = 0;
            dummy[i]->weight = 1;
            dummy[i]->priority = 1;
            dummy[i]->status = REGISTERED;
            dummy[i]->urgent = false;
            dummy[i]->arrivalSeq = 0;
            b.insert(dummy[i]);
            a.insert(dummy[i]);
        }
        cout << "\n=== Demo dataset: " << demoSize << " parcels with sorted tracking IDs ===\n";
        reportHeader();
        reportTree("BST", b);
        reportTree("AVL", a);
        cout << "\nSorted insertion turns the BST into a chain (height = n, O(n) search), while\n"
            "the AVL tree rebalances with rotations and keeps height about log2(n).\n";
        for (int i = 0; i < demoSize; i++) delete dummy[i];
        delete[] dummy;
    }
}

/* =====================================================================
 *  Modules 5 to 8 : city network
 * ===================================================================== */

void RouteWise::showLocations() const {
    for (int i = 0; i < city.size(); i++)
        cout << "  " << (i + 1) << ". " << city.name(i) << "\n";
}

void RouteWise::showNetwork() const {
    cout << "\nLocations: " << city.size() << "   Roads: " << city.roadCount() << "\n";
    if (city.size() == 0) return;
    city.displayList();
    city.displayMatrix();
}

void RouteWise::addLocation(const string& name) {
    if (city.addLocation(trimText(name)) < 0)
        cout << "Location is empty or already exists.\n";
    else
        cout << "Location '" << trimText(name) << "' added.\n";
}

void RouteWise::addRoad(const string& a, const string& b, int weight) {
    int u = resolveLocation(a), v = resolveLocation(b);
    if (u < 0 || v < 0) {
        cout << "One of the locations does not exist.\n";
        return;
    }
    if (!city.addRoad(u, v, weight)) {
        cout << "Invalid road (locations must differ and the distance must be positive).\n";
        return;
    }
    cout << "Road " << city.name(u) << " <-> " << city.name(v) << " (" << weight << " km) saved.\n";
}

void RouteWise::runBFS(const string& start, const string& dest) const {
    int s = resolveLocation(start);
    int d = trimText(dest).empty() ? -1 : resolveLocation(dest);
    if (s < 0 || (!trimText(dest).empty() && d < 0)) {
        cout << "Unknown location.\n";
        return;
    }
    city.bfs(s, d);
}

void RouteWise::runDFS(const string& start, const string& dest) const {
    int s = resolveLocation(start);
    int d = trimText(dest).empty() ? -1 : resolveLocation(dest);
    if (s < 0 || (!trimText(dest).empty() && d < 0)) {
        cout << "Unknown location.\n";
        return;
    }
    city.dfs(s, d);
}

void RouteWise::findRoute(const string& from, const string& to) const {
    int s = resolveLocation(from), d = resolveLocation(to);
    if (s < 0 || d < 0) {
        cout << "Unknown location.\n";
        return;
    }
    cout << "\n";
    city.shortestPath(s, d);
}

void RouteWise::buildMST() const {
    cout << "\nMinimum Delivery Network (Prim's algorithm)\n";
    city.minimumSpanningTree();
}

/* =====================================================================
 *  Statistics
 * ===================================================================== */

void RouteWise::showStatistics() const {
    cout << "\n=========== SYSTEM STATISTICS ===========\n";
    cout << "Customers registered       : " << customers.size() << "\n";
    cout << "Parcels registered         : " << parcels.size() << "\n";
    cout << "  - Registered (no request): " << avl.countStatus(REGISTERED) << "\n";
    cout << "  - Pending                : " << avl.countStatus(PENDING)
        << "  (urgent: " << urgentHeap.size() << ", normal: " << normalQueue.size() << ")\n";
    cout << "  - In transit             : " << avl.countStatus(IN_TRANSIT) << "\n";
    cout << "  - Delivered              : " << avl.countStatus(DELIVERED) << "\n";
    cout << "History entries            : " << history.size() << "\n";
    cout << "Undo operations available  : " << undoStack.size() << "\n";
    cout << "Hash table                 : " << parcels.size() << " entries in " << parcels.slots()
        << " slots (load " << fixed << setprecision(2)
        << (double)parcels.size() / parcels.slots() << defaultfloat << "), "
        << parcels.collisionCount() << " collision(s)\n";
    cout << "BST height / AVL height    : " << bst.height() << " / " << avl.height() << "\n";
    cout << "Locations / roads          : " << city.size() << " / " << city.roadCount() << "\n";
    cout << "=========================================\n";
}

/* =====================================================================
 *  Data loading
 * ===================================================================== */

bool RouteWise::loadFromFile(const string& path) {
    ifstream in(path.c_str());
    if (!in) return false;

    string line;
    int lineNo = 0, loaded = 0;
    string f[6];
    while (getline(in, line)) {
        lineNo++;
        line = trimText(line);
        if (line.empty() || line[0] == '#') continue;
        int k = splitFields(line, f, 6);

        if (sameText(f[0], "LOCATION") && k >= 2) {
            if (city.addLocation(f[1]) >= 0) loaded++;
        }
        else if (sameText(f[0], "ROAD") && k >= 4) {
            int u = city.findLocation(f[1]), v = city.findLocation(f[2]);
            if (city.addRoad(u, v, toInt(f[3]))) loaded++;
            else cout << "  [line " << lineNo << "] invalid road ignored.\n";
        }
        else if (sameText(f[0], "CUSTOMER") && k >= 4) {
            createCustomer(f[1], f[2], f[3]);
            loaded++;
        }
        else if (sameText(f[0], "PARCEL") && k >= 6) {
            if (createParcel(toInt(f[1]), f[2], f[3], toDouble(f[4]), toInt(f[5]))) loaded++;
            else cout << "  [line " << lineNo << "] parcel ignored: " << lastError << "\n";
        }
        else {
            cout << "  [line " << lineNo << "] unrecognised record ignored.\n";
        }
    }
    cout << "Loaded " << loaded << " record(s) from '" << path << "'.\n";
    return true;
}

void RouteWise::loadSampleData() {
    const char* places[] = { "Warehouse", "City Center", "University", "Hospital",
                            "Airport", "Railway Station", "Industrial Area", "Residential Area" };
    for (int i = 0; i < 8; i++) city.addLocation(places[i]);

    struct Road { int a, b, w; };
    const Road roads[] = {
        {0, 1, 5}, {0, 6, 4}, {0, 5, 9}, {1, 2, 6}, {1, 3, 4}, {1, 5, 3}, {1, 7, 7},
        {2, 3, 5}, {2, 4, 7}, {3, 7, 3}, {4, 5, 15}, {4, 7, 14}, {5, 6, 6}, {2, 7, 6}
    };
    for (size_t i = 0; i < sizeof(roads) / sizeof(roads[0]); i++)
        city.addRoad(roads[i].a, roads[i].b, roads[i].w);

    createCustomer("Ali Khan", "0300-1111111", "Gulberg, Lahore");
    createCustomer("Sara Ahmed", "0321-2222222", "Model Town, Lahore");
    createCustomer("Hassan Raza", "0333-3333333", "DHA Phase 5, Lahore");

    createParcel(1001, "Warehouse", "Airport", 2.5, 3);
    createParcel(1001, "Warehouse", "University", 1.2, 1);
    createParcel(1002, "Warehouse", "Hospital", 0.8, 5);
    createParcel(1002, "Warehouse", "Railway Station", 4.0, 2);
    createParcel(1003, "Warehouse", "Residential Area", 6.5, 4);
    createParcel(1003, "Warehouse", "Industrial Area", 12.0, 2);
    cout << "Built-in sample dataset loaded (8 locations, 14 roads, 3 customers, 6 parcels).\n";
}