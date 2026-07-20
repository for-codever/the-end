#ifndef GRAPH_SYSTEM_H
#define GRAPH_SYSTEM_H

#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <queue>
#include <stack>
#include <climits>
#include <algorithm>
#include <set>

const int MAX_SIZE = 100;

struct TrieNode {
    TrieNode* next[26];
    std::vector<int> idList;
    bool isEnd;
    int locationId;

    TrieNode() : isEnd(false), locationId(-1) {
        for (int i = 0; i < 26; ++i) {
            next[i] = nullptr;
        }
    }
};

class GraphSystem {
private:
    TrieNode* root;
    int graph[MAX_SIZE][MAX_SIZE];
    bool exist[MAX_SIZE];
    int nodeCnt;
    std::map<std::string, int> nameToId;
    std::map<int, std::string> idToName;
    std::stack<int> freeIds;

    std::map<std::string, int> searchHistory;
    std::map<std::string, int> leafRanking;

    void deleteTrie(TrieNode* node);
    int getCharIndex(char c);
    void collectIds(TrieNode* node, std::set<int>& idSet);
    bool removeIdFromTrie(TrieNode* node, const std::string& name, int pos, int id);
    bool isTrieNodeEmpty(TrieNode* node);
    void dfsAllNodes(TrieNode* node, std::string prefix, std::vector<std::string>& results);

public:
    GraphSystem();
    ~GraphSystem();

    int addLocation(const std::string& name);
    bool removeLocation(int id);
    bool addEdge(int a, int b, int weight);
    bool removeEdge(int a, int b);

    std::vector<std::string> prefixSearch(const std::string& prefix);
    bool isConnected(int x, int y);
    int getDistance(int x, int y);
    std::vector<std::string> getNeighbors(int id);

    std::vector<int> dijkstra(int start, int end);
    std::vector<std::vector<int>> floyd();

    int getIdByName(const std::string& name);
    std::string getNameById(int id);
    bool hasLocation(int id);
    int getNodeCount();

    std::vector<std::string> searchWithHistory(const std::string& query);
    void updateSearchHistory(const std::string& name);
    std::vector<std::string> getSuggestions(const std::string& prefix);
    std::vector<std::string> getTopLocations();
    
    std::vector<std::string> getAllLocationNames();
    std::map<std::string, int> getLeafRankingSnapshot();
};

#endif
