/*
 * RouteWise - Smart Delivery and Route Optimization System
 * File 1 of 3: routewise.h  (declarations)
 */
#ifndef ROUTEWISE_H
#define ROUTEWISE_H

#include <string>

using std::string;

const int INF = 1000000000;

/* =====================================================================
 *  RECORDS
 * ===================================================================== */

enum ParcelStatus { REGISTERED, PENDING, IN_TRANSIT, DELIVERED };
const char* statusName(ParcelStatus s);

struct Customer {
    int id;
    string name;
    string phone;
    string address;
    Customer* next;
};

struct Parcel {
    int trackingId;
    int customerId;
    string source;
    string destination;
    double weight;
    int priority;          // 1 (lowest) .. 5 (highest)
    ParcelStatus status;
    bool urgent;           // true if it was requested as an urgent delivery
    int arrivalSeq;        // arrival order, used to break priority ties
};

void printParcelHeader();
void printParcelRow(const Parcel* p);

/* Small text helpers */
char lowerChar(char c);
bool isDigitChar(char c);
bool isSpaceChar(char c);
int toInt(const string& s);              // digits only; stops at the first non-digit
double toDouble(const string& s);        // digits with an optional decimal part
string trimText(const string& s);        // removes leading/trailing whitespace

/* =====================================================================
 *  LINEAR STRUCTURES
 * ===================================================================== */

struct IntNode {
    int value;
    IntNode* next;
};

/* Singly linked queue of ints (normal deliveries, BFS) */
class IntQueue {
    IntNode* head;
    IntNode* tail;
    int count;
public:
    IntQueue();
    ~IntQueue();
    IntQueue(const IntQueue&) = delete;
    IntQueue& operator=(const IntQueue&) = delete;

    void enqueue(int v);
    void pushFront(int v);            // used by undo to restore the original order
    bool dequeue(int& v);
    bool removeValue(int v);          // remove first occurrence of v
    bool isEmpty() const { return head == 0; }
    int size() const { return count; }
    const IntNode* front() const { return head; }
};

/* Singly linked stack of ints (DFS) */
class IntStack {
    IntNode* top;
    int count;
public:
    IntStack();
    ~IntStack();
    IntStack(const IntStack&) = delete;
    IntStack& operator=(const IntStack&) = delete;

    void push(int v);
    bool pop(int& v);
    bool isEmpty() const { return top == 0; }
    int size() const { return count; }
};

/* Undo stack: remembers status-changing operations */
enum OpType { OP_REQUEST, OP_PROCESS, OP_DELIVER };

struct UndoNode {
    OpType type;
    int trackingId;
    ParcelStatus prevStatus;
    UndoNode* next;
};

class UndoStack {
    UndoNode* top;
    int count;
public:
    UndoStack();
    ~UndoStack();
    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    void push(OpType type, int trackingId, ParcelStatus prev);
    bool pop(UndoNode& out);
    bool isEmpty() const { return top == 0; }
    int size() const { return count; }
};

/* Doubly linked list of processed (dispatched) and completed deliveries */
struct HistNode {
    Parcel* parcel;
    int order;
    HistNode* prev;
    HistNode* next;
};

class DeliveryHistory {
    HistNode* head;
    HistNode* tail;
    int count;
    int counter;
public:
    DeliveryHistory();
    ~DeliveryHistory();
    DeliveryHistory(const DeliveryHistory&) = delete;
    DeliveryHistory& operator=(const DeliveryHistory&) = delete;

    void append(Parcel* p);
    bool removeById(int trackingId);
    void display() const;
    void displayBackward() const;     // walks the list tail -> head (uses the prev links)
    int size() const { return count; }
};

/* Singly linked list of customers */
class CustomerList {
    Customer* head;
    Customer* tail;
    int count;
public:
    CustomerList();
    ~CustomerList();
    CustomerList(const CustomerList&) = delete;
    CustomerList& operator=(const CustomerList&) = delete;

    Customer* add(int id, const string& name, const string& phone, const string& address);
    Customer* find(int id) const;
    void display() const;
    int size() const { return count; }
};

/* =====================================================================
 *  HEAP  (urgent deliveries)
 *  Higher priority first; equal priority -> smaller arrival sequence first
 * ===================================================================== */

struct HeapEntry {
    int trackingId;
    int priority;
    int seq;
};

class UrgentHeap {
    HeapEntry* data;
    int count;
    int capacity;

    static bool before(const HeapEntry& a, const HeapEntry& b);
    void siftUp(int i);
    void siftDown(int i);
    void grow();
public:
    UrgentHeap();
    UrgentHeap(const UrgentHeap& other);   // needed to list the heap in dispatch order
    ~UrgentHeap();
    UrgentHeap& operator=(const UrgentHeap&) = delete;

    void push(const HeapEntry& e);
    bool pop(HeapEntry& out);
    bool removeById(int trackingId);
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
};

/* =====================================================================
 *  HASH TABLE  (open addressing, linear probing)
 *  Owns the Parcel objects.
 * ===================================================================== */

class ParcelHashTable {
    Parcel** table;
    int capacity;
    int count;
    int collisions;

    static int hashFn(int key, int cap);
    void rehash();
public:
    ParcelHashTable(int initialCap = 17);
    ~ParcelHashTable();
    ParcelHashTable(const ParcelHashTable&) = delete;
    ParcelHashTable& operator=(const ParcelHashTable&) = delete;

    bool insert(Parcel* p);                          // false on duplicate ID
    Parcel* search(int trackingId, int* probes = 0) const;
    int size() const { return count; }
    int slots() const { return capacity; }
    int collisionCount() const { return collisions; }
};

/* =====================================================================
 *  BST and AVL  (ordered parcel index, key = tracking ID)
 *  Trees do not own the parcels; they only point to them.
 * ===================================================================== */

struct TreeNode {
    Parcel* parcel;
    TreeNode* left;
    TreeNode* right;
    int height;            // maintained by AVL only
};

class BST {
protected:
    TreeNode* root;
    int count;
public:
    BST();
    virtual ~BST();
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    virtual bool insert(Parcel* p);
    Parcel* search(int trackingId, int* steps = 0) const;
    int height() const;                    // number of levels (empty = 0)
    long totalDepth() const;               // sum of (depth+1) over all nodes
    int countStatus(ParcelStatus s) const;
    void displayInOrder() const;
    int size() const { return count; }
};

class AVL : public BST {
    static TreeNode* insertNode(TreeNode* node, Parcel* p, bool& inserted);
public:
    AVL();
    bool insert(Parcel* p) override;
};

/* =====================================================================
 *  GRAPH  (city road network, undirected, positive weights)
 *  Both an adjacency list and an adjacency matrix are kept in sync.
 * ===================================================================== */

struct Edge {
    int to;
    int weight;
    Edge* next;
};

class Graph {
    string* names;
    Edge** adj;
    int** matrix;
    int n;
    int cap;
    int roads;

    void grow();
    void appendEdge(int from, int to, int w);
public:
    Graph();
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int addLocation(const string& name);              // index, or -1 if duplicate
    bool addRoad(int u, int v, int weight);           // updates weight if road exists
    int findLocation(const string& name) const;       // -1 if not found
    int size() const { return n; }
    int roadCount() const { return roads; }
    const string& name(int i) const { return names[i]; }

    void displayList() const;
    void displayMatrix() const;
    void bfs(int src, int dest) const;                // dest = -1 -> traversal only
    void dfs(int src, int dest) const;
    void shortestPath(int src, int dest) const;       // Dijkstra
    void minimumSpanningTree() const;                 // Prim (spanning forest if disconnected)
};

/* =====================================================================
 *  THE INTEGRATED SYSTEM
 * ===================================================================== */

class RouteWise {
    CustomerList customers;
    ParcelHashTable parcels;
    BST bst;
    AVL avl;
    IntQueue normalQueue;
    UrgentHeap urgentHeap;
    UndoStack undoStack;
    DeliveryHistory history;
    Graph city;

    int nextCustomerId;
    int nextTrackingId;
    int nextSeq;
    string lastError;

    Customer* createCustomer(const string& name, const string& phone, const string& address);
    Parcel* createParcel(int customerId, const string& src, const string& dst,
        double weight, int priority);
    int resolveLocation(const string& text) const;    // name or 1-based number
    Parcel* requireParcel(int trackingId);
    void showRoute(const Parcel* p) const;
public:
    RouteWise();

    /* Module 1: customers and parcels */
    void registerCustomer(const string& name, const string& phone, const string& address);
    void registerParcel(int customerId, const string& src, const string& dst,
        double weight, int priority);
    void searchParcel(int trackingId);
    void displayRecords() const;

    /* Module 2 and 3: dispatch, history, undo */
    void addNormalRequest(int trackingId);
    void addUrgentRequest(int trackingId);
    void processNext();
    void markDelivered(int trackingId);
    void undoLast();
    void displayPending() const;

    /* Module 4: trees */
    void compareTrees(int demoSize) const;

    /* Modules 5 to 8: city network */
    void showLocations() const;
    void showNetwork() const;
    void addLocation(const string& name);
    void addRoad(const string& a, const string& b, int weight);
    void runBFS(const string& start, const string& dest) const;
    void runDFS(const string& start, const string& dest) const;
    void findRoute(const string& from, const string& to) const;
    void buildMST() const;

    /* Statistics and data loading */
    void showStatistics() const;
    bool loadFromFile(const string& path);
    void loadSampleData();
    int locationCount() const { return city.size(); }
};

#endif