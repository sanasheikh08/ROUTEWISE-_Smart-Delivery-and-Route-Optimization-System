# RouteWise – Smart Delivery and Route Optimization System

*Course:* CL2001 – Data Structures Lab  
*University:* FAST-NUCES

## Team Members
- 25F-0779 Sana Sheikh
- 25F-0689 Hira Fatima
- 25F-0530 Nadia Farid

## About the Project
RouteWise is a console-based C++ program for managing a courier delivery system. It handles customers, parcels, delivery requests, and routes between city locations.

## Main Features
- Register customers and parcels
- Search parcels by tracking ID
- Manage normal and urgent delivery requests
- Update delivery status and undo the last operation
- View delivery history
- Find routes using Dijkstra's algorithm
- Explore the road network using BFS and DFS
- Create a minimum spanning tree using Prim's algorithm

## Data Structures Used
Linked lists, queue, stack, doubly linked list, binary max-heap, hash table, BST, AVL tree, adjacency list, and adjacency matrix.

## Project Files
- main.cpp – Main menu and user input
- routewise.h – Class and function declarations
- routewise.cpp – Data structures and program logic

## How to Run
Compile the files using:

On Windows, run routewise.exe.

## Algorithms Used

- *BFS and DFS* for traversing the city network
- *Dijkstra's algorithm* to find the shortest delivery route
- *Prim's algorithm* to build the minimum spanning network
- *Heapify (sift-up and sift-down)* to manage urgent deliveries by priority
- *Linear probing and rehashing* for parcel hash table operations
- *BST insertion and search*, with in-order traversal to display sorted parcels
- *AVL rotations* to keep the AVL tree balanced

## Time Complexities

| Operation | Time Complexity |
|---|---|
| Queue and stack operations | O(1) |
| Customer search | O(n) |
| Delivery history search/removal | O(n) |
| Urgent heap insert/remove-top | O(log n) |
| Urgent heap search/removal by ID | O(n) |
| Hash table search/insert | O(1) average, O(n) worst |
| BST search/insert | O(log n) average, O(n) worst |
| AVL search/insert | O(log n) |
| BFS and DFS | O(V + E) |
| Dijkstra's shortest path | O(V² + E) |
| Prim's minimum spanning tree | O(V²) |

Here, n is the number of stored items, V is the number of locations, and E is the number of roads.

## Screenshots
Screenshots are included separately in the repository.
