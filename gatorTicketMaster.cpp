/**
 * Gator Ticket Master Implementation
 * This code implements a ticket booking service with the following features:
 * - Efficient seat management using Red-Black Tree
 * - Priority-based waitlist using Binary Min-Heap
 * - Available seats tracking using Binary Min-Heap
 * - Supports operations: Initialize, Reserve, Cancel, Update Priority, Add Seats, etc.
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <regex>
#include <cstdlib>
#include <limits>
#include <algorithm>
#include <utility>

// Declaring Constants for Red-Black Tree node colors
const bool RED = true;
const bool BLACK = false;

// declarations
struct WaitlistEntry;
struct Node;
class MinHeap;
class WaitlistHeap;
class RedBlackTree;
class GatorTicketMaster;

//Creating WaitlistEntry Structure for Storing information about users in the waiting list which 
//includes UserID, priority level, and timestamp of entry
struct WaitlistEntry {
    int user_id;      // Unique identifier for the user
    int priority;     // Priority level (higher priority users get seats first)
    double timestamp; // Time when the user was added to waitlist which can be used for tie-breaking
    
    // Constructor to intialize all fields
    WaitlistEntry(int uid, int p, double ts) 
        : user_id(uid), priority(p), timestamp(ts) {}
};


//Creating Node Structure to Represent a node in the Red-Black Tree for storing reservation information
struct Node {
    int user_id;      
    int seat_id;      // Assigned seat number
    bool color;       // Node color (RED or BLACK)
    Node* left;       // Pointer to left child
    Node* right;      // Pointer to right child
    Node* parent;     // Pointer to parent node
    
    // Creating constructor with default values
    Node(int uid = 0, int sid = 0, bool c = RED) 
        : user_id(uid), seat_id(sid), color(c), 
          left(nullptr), right(nullptr), parent(nullptr) {}
};

//Creating MinHeap Class to Implement a binary min-heap for managing available seats to Ensure that lowest numbered seats are assigned first
class MinHeap {
private:
    std::vector<int> heap; // Vector to store heap elements
    
    // Creating functions for calculating parent and child indices
    int parent(int i) { return (i - 1) / 2; }
    int left_child(int i) { return 2 * i + 1; }
    int right_child(int i) { return 2 * i + 2; }
    
    //Swaping two elements in the heap  
    void swap(int i, int j) {
        std::swap(heap[i], heap[j]);
    }
    
    //Function to Maintain heap property by moving element up Called after insertion parameter 'i' index of element to move up
    void sift_up(int i) {
        int p = parent(i);
        if (i > 0 && heap[i] < heap[p]) {
            swap(i, p);
            sift_up(p);
        }
    }
    
    // Function to  Maintain heap property by moving element down Called after extraction or deletion parameter 'i' Index of element to move down
    void sift_down(int i) {
        int min_idx = i;
        int l = left_child(i);
        int r = right_child(i);
        
        if (l < (int)heap.size() && heap[l] < heap[min_idx])
            min_idx = l;
        if (r < (int)heap.size() && heap[r] < heap[min_idx])
            min_idx = r;
        
        if (min_idx != i) {
            swap(i, min_idx);
            sift_down(min_idx);
        }
    }
    
public:
    //Function to insert a new value into heap
    void insert(int value) {
        heap.push_back(value);
        sift_up(heap.size() - 1);
    }
    
    // Function to Remove and return the minimum value
    int extract_min() {
        //if heap is empty returning -1
        if (heap.empty())
            return -1;
            
        int min_val = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        
        if (!heap.empty())
            sift_down(0);
            
        return min_val;
    }
    

    // Function to Remove a specific value from the heap
    void remove(int value) {
        auto it = std::find(heap.begin(), heap.end(), value);
        if (it != heap.end()) {
            int idx = it - heap.begin();
            heap[idx] = std::numeric_limits<int>::min();
            sift_up(idx);
            extract_min();
        }
    }
    
    // Functions to check if heap is empty and retrive heap size
    bool empty() const { return heap.empty(); }
    size_t size() const { return heap.size(); }
};


//Creating WaitlistHeap Class to implement a priority queue for managing the waitlist
//Users with higher priority are served first
//For equal priorities, earlier timestamp gets preference
class WaitlistHeap {
private:
    std::vector<WaitlistEntry> heap; // Vector to store waitlist entries
    
    // Functions to calculate parent and child indices
    int parent(int i) { return (i - 1) / 2; }
    int left_child(int i) { return 2 * i + 1; }
    int right_child(int i) { return 2 * i + 2; }
    
    void swap(int i, int j) {
        std::swap(heap[i], heap[j]);
    }
    
    // Fumction to compare two waitlist entries based on priority and timestamp. Higher priority comes first For equal priorities, earlier timestamp comes first
    // returning true if 'a' should come before 'b'
    bool compare_entries(const WaitlistEntry& a, const WaitlistEntry& b) {
        if (a.priority != b.priority)
            return a.priority > b.priority;
        return a.timestamp < b.timestamp;
    }
    
    // Function to maintain heap property by moving entry up
    void sift_up(int i) {
        int p = parent(i);
        if (i > 0 && compare_entries(heap[i], heap[p])) {
            swap(i, p);
            sift_up(p);
        }
    }
    
    //Function to maintain heap property by moving entry down
    void sift_down(int i) {
        int min_idx = i;
        int l = left_child(i);
        int r = right_child(i);
        
        if (l < (int)heap.size() && compare_entries(heap[l], heap[min_idx]))
            min_idx = l;
        if (r < (int)heap.size() && compare_entries(heap[r], heap[min_idx]))
            min_idx = r;
        
        if (min_idx != i) {
            swap(i, min_idx);
            sift_down(min_idx);
        }
    }
    
public:
    
    // Function to add a new entry to the waitlist
    void insert(const WaitlistEntry& entry) {
        heap.push_back(entry);
        sift_up(heap.size() - 1);
    }
    
    // Function to Remove and return the highest priority entry
    WaitlistEntry extract_min() {
        if (heap.empty())
            return WaitlistEntry(-1, -1, -1);
            
        WaitlistEntry min_val = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        
        if (!heap.empty())
            sift_down(0);
            
        return min_val;
    }
    
    // Function to Update the priority of a user in the waitlist
    bool update_priority(int user_id, int new_priority) {
        for (size_t i = 0; i < heap.size(); i++) {
            if (heap[i].user_id == user_id) {
                double old_timestamp = heap[i].timestamp;
                heap[i] = WaitlistEntry(user_id, new_priority, old_timestamp);
                sift_up(i);
                sift_down(i);
                return true;
            }
        }
        return false;
    }
    
    //Function to Remove a user from the waitlist
    bool remove_user(int user_id) {
        for (size_t i = 0; i < heap.size(); i++) {
            if (heap[i].user_id == user_id) {
                // Set to extreme values to force it to the top of heap
                heap[i] = WaitlistEntry(-1, std::numeric_limits<int>::max(), 
                                      std::numeric_limits<double>::lowest());
                sift_up(i);
                extract_min();
                return true;
            }
        }
        return false;
    }
    
    bool empty() const { return heap.empty(); }
    size_t size() const { return heap.size(); }
};

// Creating RedBlackTree Class to implement a Red-Black Tree for storing reservation information

class RedBlackTree {
private:
    Node* root; // Root of the tree
    Node* NIL;  // Sentinel node for leaf nodes

    //Function to Recursively delete all nodes in the tree
    void clear(Node* node) {
        if (node != NIL && node != nullptr) {
            clear(node->left);
            clear(node->right);
            delete node;
        }
    }

    // Function to Perform left rotation on a node
    void left_rotate(Node* x) {
        if (!x || !x->right) return;
        
        Node* y = x->right;
        x->right = y->left;
        
        if (y->left != NIL)
            y->left->parent = x;
            
        y->parent = x->parent;
        
        if (!x->parent)
            root = y;
        else if (x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;
            
        y->left = x;
        x->parent = y;
    }
    
    // Function to Perform right rotation on a node
    void right_rotate(Node* x) {
        if (!x || !x->left) return;
        
        Node* y = x->left;
        x->left = y->right;
        
        if (y->right != NIL)
            y->right->parent = x;
            
        y->parent = x->parent;
        
        if (!x->parent)
            root = y;
        else if (x == x->parent->right)
            x->parent->right = y;
        else
            x->parent->left = y;
            
        y->right = x;
        x->parent = y;
    }

    //Function to Fix Red-Black Tree properties after insertion
    void fix_insert(Node* k) {
        while (k != root && k->parent && k->parent->color == RED) {
            if (k->parent == k->parent->parent->right) {
                Node* u = k->parent->parent->left; // uncle
                if (u && u->color == RED) {
                    // Case 1: Uncle is red
                    u->color = BLACK;
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    k = k->parent->parent;
                } else {
                    // Case 2 & 3: Uncle is black
                    if (k == k->parent->left) {
                        k = k->parent;
                        right_rotate(k);
                    }
                    if (k->parent) {
                        k->parent->color = BLACK;
                        if (k->parent->parent) {
                            k->parent->parent->color = RED;
                            left_rotate(k->parent->parent);
                        }
                    }
                }
            } else {
                // Mirror image of above cases
                Node* u = k->parent->parent->right;
                if (u && u->color == RED) {
                    u->color = BLACK;
                    k->parent->color = BLACK;
                    k->parent->parent->color = RED;
                    k = k->parent->parent;
                } else {
                    if (k == k->parent->right) {
                        k = k->parent;
                        left_rotate(k);
                    }
                    if (k->parent) {
                        k->parent->color = BLACK;
                        if (k->parent->parent) {
                            k->parent->parent->color = RED;
                            right_rotate(k->parent->parent);
                        }
                    }
                }
            }
            if (k == root) break;
        }
        root->color = BLACK;
    }

   // Function to Fix Red-Black Tree properties after deletion
    void fix_delete(Node* x) {
        while (x != root && x->color == BLACK) {
            if (x == x->parent->left) {
                Node* w = x->parent->right;
                if (w->color == RED) {
                    // Case 1: sibling is red
                    w->color = BLACK;
                    x->parent->color = RED;
                    left_rotate(x->parent);
                    w = x->parent->right;
                }
                if (w->left->color == BLACK && w->right->color == BLACK) {
                    // Case 2: both children of sibling are black
                    w->color = RED;
                    x = x->parent;
                } else {
                    // Case 3 & 4: at least one child of sibling is red
                    if (w->right->color == BLACK) {
                        w->left->color = BLACK;
                        w->color = RED;
                        right_rotate(w);
                        w = x->parent->right;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->right->color = BLACK;
                    left_rotate(x->parent);
                    x = root;
                }
            } else {
                // Mirror cases for right child
                Node* w = x->parent->left;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    right_rotate(x->parent);
                    w = x->parent->left;
                }
                if (w->right->color == BLACK && w->left->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->left->color == BLACK) {
                        w->right->color = BLACK;
                        w->color = RED;
                        left_rotate(w);
                        w = x->parent->left;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->left->color = BLACK;
                    right_rotate(x->parent);
                    x = root;
                }
            }
        }
        x->color = BLACK;
    }

    //Function to find the minimum value node in a subtree
    Node* minimum(Node* node) {
        while (node->left != NIL)
            node = node->left;
        return node;
    }

    //Function to Replace one subtree as a child of its parent with another subtree which is usefull in delete operation
    void transplant(Node* u, Node* v) {
        if (!u->parent)
            root = v;
        else if (u == u->parent->left)
            u->parent->left = v;
        else
            u->parent->right = v;
        v->parent = u->parent;
    }

    // Helper function for inorder traversal
    void inorder_helper(Node* node, std::vector<std::pair<int, int>>& result) {
        if (node != NIL) {
            inorder_helper(node->left, result);
            result.push_back({node->seat_id, node->user_id});
            inorder_helper(node->right, result);
        }
    }

public:
    // Constructor which Initializes an empty Red-Black Tree
    RedBlackTree() {
        NIL = new Node(0, 0, BLACK);
        NIL->left = nullptr;
        NIL->right = nullptr;
        NIL->parent = nullptr;
        root = NIL;
    }

    // Destructor which Cleans up all nodes
    ~RedBlackTree() {
        clear(root);
        delete NIL;
    }

    //Function to insert a new reservation into the tree
    void insert(int user_id, int seat_id) {
        Node* node = new Node(user_id, seat_id);
        node->left = NIL;
        node->right = NIL;
        
        Node* y = nullptr;
        Node* x = root;
        
        // Finding insertion point
        while (x != NIL) {
            y = x;
            if (user_id < x->user_id)
                x = x->left;
            else
                x = x->right;
        }
        
        node->parent = y;
        
        if (!y)
            root = node;
        else if (user_id < y->user_id)
            y->left = node;
        else
            y->right = node;
        
        fix_insert(node);
    }

    // Function to find a node with given user_id
    Node* find(int user_id) {
        Node* current = root;
        while (current != NIL && current != nullptr) {
            if (user_id == current->user_id)
                return current;
            if (user_id < current->user_id)
                current = current->left;
            else
                current = current->right;
        }
        return nullptr;
    }

    // Function to Remove a node from the tree
    void remove(Node* z) {
        if (!z || z == NIL) return;
        
        Node* y = z;
        Node* x;
        bool y_original_color = y->color;
        
        if (z->left == NIL) {
            x = z->right;
            transplant(z, z->right);
        }
        else if (z->right == NIL) {
            x = z->left;
            transplant(z, z->left);
        }
        else {
            y = minimum(z->right);
            y_original_color = y->color;
            x = y->right;
            
            if (y->parent == z)
                x->parent = y;
            else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        
        if (y_original_color == BLACK)
            fix_delete(x);
            
        delete z;
    }

    // Returning sorted list of all reservations
    std::vector<std::pair<int, int>> inorder_traversal() {
        std::vector<std::pair<int, int>> result;
        inorder_helper(root, result);
        std::sort(result.begin(), result.end());
        return result;
    }
};


//Creating GatorTicketMaster Class which is a main class that manages the entire ticket booking system and Coordinates between RedBlackTree, MinHeap, and WaitlistHeap
class GatorTicketMaster {
private:
    RedBlackTree reserved_seats;    // For managing reserved seats
    MinHeap available_seats;        // For managing available seats
    WaitlistHeap waitlist;          // For managing waiting list
    int next_seat;                  // Next seat number to be assigned
    std::ofstream* output_file;     // Output file stream
    
public:
    / Constructor which initializes the booking system
   
    GatorTicketMaster() : next_seat(1), output_file(nullptr) {}
    
    // Function to set the output file for writing results 
    void set_output_file(std::ofstream* file) {
        if (file && file->is_open()) {
            output_file = file;
        }
    }
    
    //Function to write a message to the output file
    void write_output(const std::string& message) {
        if (output_file && output_file->is_open()) {
            *output_file << message << std::endl;
        }
    }
    
    // Function to initialize the system with a given number of seats
    
    void initialize(int seat_count) {
        if (seat_count <= 0) {
            write_output("Invalid input. Please provide a valid number of seats.");
            return;
        }
        
        for (int i = 1; i <= seat_count; i++) {
            available_seats.insert(i);
        }
        next_seat = seat_count + 1;
        write_output(std::to_string(seat_count) + " Seats are made available for reservation");
    }
    
    // Function to report current system status---Shows number of available seats and waitlist length

    void available() {
        write_output("Total Seats Available : " + std::to_string(available_seats.size()) + 
                    ", Waitlist : " + std::to_string(waitlist.size()));
    }
    
    // Function to process a reservation request Either assigns a seat or adds to waitlist
    void reserve(int user_id, int user_priority) {
        if (!available_seats.empty()) {
            int seat_id = available_seats.extract_min();
            reserved_seats.insert(user_id, seat_id);
            write_output("User " + std::to_string(user_id) + " reserved seat " + 
                        std::to_string(seat_id));
        } else {
            // Getting current timestamp for waitlist entry
            double timestamp = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::system_clock::now().time_since_epoch()
            ).count() / 1000000.0;
            
            waitlist.insert(WaitlistEntry(user_id, user_priority, timestamp));
            write_output("User " + std::to_string(user_id) + " is added to the waiting list");
        }
    }
    
    //Function to cancel a reservation and reassigns seat to waitlisted user if any
    void cancel(int seat_id, int user_id) {
        Node* node = reserved_seats.find(user_id);
        if (!node) {
            write_output("User " + std::to_string(user_id) + " has no reservation to cancel");
            return;
        }
        
        if (node->seat_id != seat_id) {
            write_output("User " + std::to_string(user_id) + " has no reservation for seat " + 
                        std::to_string(seat_id) + " to cancel");
            return;
        }
        
        reserved_seats.remove(node);
        write_output("User " + std::to_string(user_id) + " canceled their reservation");
        
        if (!waitlist.empty()) {
            WaitlistEntry next_user = waitlist.extract_min();
            reserved_seats.insert(next_user.user_id, seat_id);
            write_output("User " + std::to_string(next_user.user_id) + " reserved seat " + 
                        std::to_string(seat_id));
        } else {
            available_seats.insert(seat_id);
        }
    }
    
    // Function to remove a user from the waitlist
    void exit_waitlist(int user_id) {
        if (waitlist.remove_user(user_id)) {
            write_output("User " + std::to_string(user_id) + " is removed from the waiting list");
        } else {
            write_output("User " + std::to_string(user_id) + " is not in waitlist");
        }
    }
    
    // Function to update priority of a waitlisted user
    void update_priority(int user_id, int user_priority) {
        if (waitlist.update_priority(user_id, user_priority)) {
            write_output("User " + std::to_string(user_id) + " priority has been updated to " + 
                        std::to_string(user_priority));
        } else {
            write_output("User " + std::to_string(user_id) + " priority is not updated");
        }
    }
    
    // Function to Add new seats to the system
    void add_seats(int count) {
        if (count <= 0) {
            write_output("Invalid input. Please provide a valid number of seats.");
            return;
        }
        
        write_output("Additional " + std::to_string(count) + " Seats are made available for reservation");
        
        // Creating new seat numbers
        std::vector<int> new_seats;
        for (int i = next_seat; i < next_seat + count; i++) {
            new_seats.push_back(i);
        }
        next_seat += count;
        
        // Assigning seats to waitlisted users first
        size_t idx = 0;
        while (idx < new_seats.size() && !waitlist.empty()) {
            int seat_id = new_seats[idx++];
            WaitlistEntry next_user = waitlist.extract_min();
            reserved_seats.insert(next_user.user_id, seat_id);
            write_output("User " + std::to_string(next_user.user_id) + " reserved seat " + 
                        std::to_string(seat_id));
        }
        
        // Adding remaining seats to available seats
        while (idx < new_seats.size()) {
            available_seats.insert(new_seats[idx++]);
        }
    }
    
    //Function to print all current reservations Orders output by seat number
     
    void print_reservations() {
        auto reservations = reserved_seats.inorder_traversal();
        for (const auto& pair : reservations) {
            write_output("Seat " + std::to_string(pair.first) + ", User " + 
                        std::to_string(pair.second));
        }
    }
    
    // Function to release seats for a range of users
    
    void release_seats(int user_id1, int user_id2) {
        if (user_id1 > user_id2) {
            write_output("Invalid input. Please provide a valid range of users.");
            return;
        }
        
        // Removing users from waitlist
        for (int user_id = user_id1; user_id <= user_id2; user_id++) {
            waitlist.remove_user(user_id);
        }
        
        // Collecting seats to be released
        std::vector<int> released_seats;
        for (int user_id = user_id1; user_id <= user_id2; user_id++) {
            Node* node = reserved_seats.find(user_id);
            if (node) {
                released_seats.push_back(node->seat_id);
                reserved_seats.remove(node);
            }
        }
        
        if (released_seats.empty()) {
            write_output("Reservations/waitlist of the users in the range [" + 
                        std::to_string(user_id1) + ", " + std::to_string(user_id2) + 
                        "] have been released");
            return;
        }
        
        // Sorting seats for consistent output
        std::sort(released_seats.begin(), released_seats.end());
        write_output("Reservations of the Users in the range [" + std::to_string(user_id1) + 
                    ", " + std::to_string(user_id2) + "] are released");
        
        // Reassigning released seats
        for (int seat_id : released_seats) {
            if (!waitlist.empty()) {
                WaitlistEntry next_user = waitlist.extract_min();
                reserved_seats.insert(next_user.user_id, seat_id);
                write_output("User " + std::to_string(next_user.user_id) + " reserved seat " + 
                            std::to_string(seat_id));
            } else {
                available_seats.insert(seat_id);
            }
        }
    }
};


// Function to parse command strings into function name and parameters

std::pair<std::string, std::vector<int>> parse_command(const std::string& line) {
    std::regex pattern(R"((\w+)\((.*)\))");
    std::smatch matches;
    std::vector<int> params;
    
    if (std::regex_match(line, matches, pattern)) {
        std::string function_name = matches[1].str();
        std::string params_str = matches[2].str();
        
        // Parsing parameters if present
        if (!params_str.empty()) {
            size_t start = 0;
            size_t end = params_str.find(',');
            
            while (start < params_str.length()) {
                // Extracting parameter substring
                std::string param = params_str.substr(start, end - start);
                
                // Triming whitespace
                param.erase(0, param.find_first_not_of(" \t"));
                param.erase(param.find_last_not_of(" \t") + 1);
                
                // Converting to integer
                try {
                    params.push_back(std::stoi(param));
                } catch (const std::exception&) {
                    // Skipping invalid parameters
                }
                
                if (end == std::string::npos) break;
                start = end + 1;
                end = params_str.find(',', start);
                if (end == std::string::npos) {
                    end = params_str.length();
                }
            }
        }
        
        return std::make_pair(function_name, params);
    }
    
    return std::make_pair("", params);
}

// Main function to Handles file I/O and command processing
int main(int argc, char* argv[]) {
    // Checking command line arguments
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <input_file>" << std::endl;
        return 1;
    }
    
    // Setting up input and output files
    std::string input_file = argv[1];
    std::string output_file = input_file.substr(0, input_file.rfind('.')) + "_output_file.txt";
    
    GatorTicketMaster ticket_master;
    std::ofstream out_file(output_file);
    
    // Checking if output file opened successfully
    if (!out_file) {
        std::cerr << "Error: Cannot open output file '" << output_file << "'" << std::endl;
        return 1;
    }
    
    ticket_master.set_output_file(&out_file);
    
    // Opening the input file
    std::ifstream in_file(input_file);
    if (!in_file) {
        std::cerr << "Error: Cannot open input file '" << input_file << "'" << std::endl;
        return 1;
    }
    
    // Processing commands
    std::string line;
    while (std::getline(in_file, line)) {
        if (line.empty()) continue;
        
        auto command = parse_command(line);
        std::string& function_name = command.first;
        std::vector<int>& params = command.second;
        
        if (function_name.empty()) continue;
        
        // Executing appropriate command
        if (function_name == "Initialize" && params.size() == 1) {
            ticket_master.initialize(params[0]);
        }
        else if (function_name == "Available") {
            ticket_master.available();
        }
        else if (function_name == "Reserve" && params.size() == 2) {
            ticket_master.reserve(params[0], params[1]);
        }
        else if (function_name == "Cancel" && params.size() == 2) {
            ticket_master.cancel(params[0], params[1]);
        }
        else if (function_name == "ExitWaitlist" && params.size() == 1) {
            ticket_master.exit_waitlist(params[0]);
        }
        else if (function_name == "UpdatePriority" && params.size() == 2) {
            ticket_master.update_priority(params[0], params[1]);
        }
        else if (function_name == "AddSeats" && params.size() == 1) {
            ticket_master.add_seats(params[0]);
        }
        else if (function_name == "PrintReservations") {
            ticket_master.print_reservations();
        }
        else if (function_name == "ReleaseSeats" && params.size() == 2) {
            ticket_master.release_seats(params[0], params[1]);
        }
        else if (function_name == "Quit") {
            out_file << "Program Terminated!!" << std::endl;
            break;
        }
    }
    
    // Cleanup
    in_file.close();
    out_file.close();
    
    return 0;
}