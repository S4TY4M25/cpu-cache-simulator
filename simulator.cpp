#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <string>

using namespace std;

/* =========================
   TASK STRUCTURE
   ========================= */
struct Task {
    string id;
    int burstTime;
    int remainingTime;
    vector<string> memoryBlocks;
    int memIndex = 0;
};

/* =========================
   FIFO CACHE
   ========================= */
class CacheLevel {
private:
    size_t capacity;
    queue<string> fifoQueue;
    unordered_set<string> entries;

public:
    CacheLevel(size_t cap) : capacity(cap) {}

    bool contains(const string& block) const {
        return entries.find(block) != entries.end();
    }

    void insert(const string& block) {
        if (contains(block))
            return;

        if (fifoQueue.size() >= capacity) {
            string victim = fifoQueue.front();
            fifoQueue.pop();
            entries.erase(victim);
        }

        fifoQueue.push(block);
        entries.insert(block);
    }

    vector<string> getContents() const {
        vector<string> result;
        queue<string> temp = fifoQueue;

        while (!temp.empty()) {
            result.push_back(temp.front());
            temp.pop();
        }

        return result;
    }
};

/* =========================
   CACHE HIERARCHY
   ========================= */
class CacheHierarchy {
private:
    CacheLevel L1;
    CacheLevel L2;
    CacheLevel L3;

    long long ramAccesses = 0;

    void printCache(const string& name,
                    const vector<string>& contents) const {
        cout << name << ": [";

        for (size_t i = 0; i < contents.size(); i++) {
            cout << contents[i];
            if (i + 1 < contents.size())
                cout << ", ";
        }

        cout << "]";
    }

public:
    CacheHierarchy()
        : L1(32), L2(128), L3(512) {}

    int accessMemory(const string& block) {

        if (L1.contains(block)) {
            cout << "L1 HIT (4 cycles)\n";
            return 4;
        }

        if (L2.contains(block)) {
            cout << "L1 MISS -> L2 HIT (12 cycles)\n";
            L1.insert(block);
            return 12;
        }

        if (L3.contains(block)) {
            cout << "L1 MISS -> L2 MISS -> L3 HIT (40 cycles)\n";
            L1.insert(block);
            return 40;
        }

        cout << "L1 MISS -> L2 MISS -> L3 MISS -> RAM FETCH (200 cycles)\n";

        ramAccesses++;

        L1.insert(block);
        L2.insert(block);
        L3.insert(block);

        return 200;
    }

    void printState() const {
        printCache("L1", L1.getContents());
        cout << "\n";

        printCache("L2", L2.getContents());
        cout << "\n";

        printCache("L3", L3.getContents());
        cout << "\n";
    }

    long long getRamAccesses() const {
        return ramAccesses;
    }
};

/* =========================
   INPUT PARSER
   ========================= */
vector<Task> loadTasks(const string& filename) {

    ifstream fin(filename);

    if (!fin) {
        cerr << "Unable to open file: " << filename << "\n";
        exit(1);
    }

    vector<Task> tasks;
    string line;

    while (getline(fin, line)) {

        if (line.empty())
            continue;

        stringstream ss(line);

        string temp;
        Task t;

        ss >> temp;      // TASK
        ss >> t.id;

        ss >> temp;      // BURST
        ss >> t.burstTime;

        t.remainingTime = t.burstTime;

        ss >> temp;      // MEM

        string block;
        while (ss >> block)
            t.memoryBlocks.push_back(block);

        tasks.push_back(t);
    }

    return tasks;
}

/* =========================
   ROUND ROBIN SIMULATION
   ========================= */
void runRoundRobin(vector<Task> tasks, int quantum) {

    CacheHierarchy cache;

    queue<int> readyQueue;

    for (int i = 0; i < (int)tasks.size(); i++)
        readyQueue.push(i);

    long long cycle = 0;
    int completed = 0;

    while (!readyQueue.empty()) {

        int idx = readyQueue.front();
        readyQueue.pop();

        Task& current = tasks[idx];

        int slice = min(quantum, current.remainingTime);

        for (int q = 0; q < slice; q++) {

            cycle++;

            string requestedBlock =
                current.memoryBlocks[
                    current.memIndex %
                    current.memoryBlocks.size()
                ];

            current.memIndex++;

            cout << "\n========================================\n";
            cout << "Cycle " << cycle << "\n";
            cout << "Running Task : " << current.id << "\n";
            cout << "Requesting   : " << requestedBlock << "\n";

            cache.accessMemory(requestedBlock);

            cache.printState();

            current.remainingTime--;

            if (current.remainingTime == 0)
                break;
        }

        if (current.remainingTime == 0) {
            completed++;

            cout << "\n*** Task "
                 << current.id
                 << " COMPLETED ***\n";
        }
        else {
            readyQueue.push(idx);
        }
    }

    cout << "\n\n=========== FINAL RESULTS ===========\n";
    cout << "Scheduler      : Round Robin\n";
    cout << "Quantum        : " << quantum << "\n";
    cout << "Total Cycles   : " << cycle << "\n";
    cout << "Tasks Completed: " << completed << "\n";
    cout << "RAM Accesses   : "
         << cache.getRamAccesses()
         << "\n";
}

/* =========================
   MAIN
   ========================= */
int main(int argc, char* argv[]) {

    if (argc != 2) {
        cout << "Usage:\n";
        cout << "./simulator <input_file>\n";
        return 1;
    }

    vector<Task> tasks = loadTasks(argv[1]);

    const int QUANTUM = 3;

    runRoundRobin(tasks, QUANTUM);

    return 0;
}