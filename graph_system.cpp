#include "graph_system.h"

GraphSystem::GraphSystem() {
    root = new TrieNode();
    nodeCnt = 0;
    for (int i = 0; i < MAX_SIZE; ++i) {
        exist[i] = false;
        for (int j = 0; j < MAX_SIZE; ++j) {
            graph[i][j] = 0;
        }
    }
    for (int i = MAX_SIZE - 1; i >= 0; --i) {
        freeIds.push(i);
    }
}

GraphSystem::~GraphSystem() {
    deleteTrie(root);
}

void GraphSystem::deleteTrie(TrieNode* node) {
    if (!node) return;
    for (int i = 0; i < 26; ++i) {
        deleteTrie(node->next[i]);
    }
    delete node;
}

int GraphSystem::getCharIndex(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a';
    return -1;
}

int GraphSystem::addLocation(const std::string& name) {
    if (name.empty()) return -1;
    if (nameToId.find(name) != nameToId.end()) return -1;
    if (freeIds.empty()) return -1;

    int id = freeIds.top();
    freeIds.pop();

    exist[id] = true;
    nodeCnt++;

    nameToId[name] = id;
    idToName[id] = name;

    graph[id][id] = 0;
    for (int i = 0; i < MAX_SIZE; ++i) {
        if (i != id) {
            graph[id][i] = 0;
            graph[i][id] = 0;
        }
    }

    TrieNode* current = root;
    for (char c : name) {
        int idx = getCharIndex(c);
        if (idx < 0) continue;
        if (!current->next[idx]) {
            current->next[idx] = new TrieNode();
        }
        current = current->next[idx];
        auto it = std::find(current->idList.begin(), current->idList.end(), id);
        if (it == current->idList.end()) {
            current->idList.push_back(id);
        }
    }
    current->isEnd = true;
    current->locationId = id;

    searchHistory[name] = 0;

    return id;
}

bool GraphSystem::removeLocation(int id) {
    if (id < 0 || id >= MAX_SIZE || !exist[id]) return false;

    std::string name = idToName[id];

    removeIdFromTrie(root, name, 0, id);

    for (int i = 0; i < MAX_SIZE; ++i) {
        graph[id][i] = 0;
        graph[i][id] = 0;
    }

    exist[id] = false;
    nodeCnt--;
    freeIds.push(id);

    nameToId.erase(name);
    idToName.erase(id);
    searchHistory.erase(name);
    leafRanking.erase(name);

    return true;
}

bool GraphSystem::removeIdFromTrie(TrieNode* node, const std::string& name, int pos, int id) {
    if (!node) return false;

    if (pos == name.length()) {
        node->isEnd = false;
        node->locationId = -1;
        auto it = std::find(node->idList.begin(), node->idList.end(), id);
        if (it != node->idList.end()) {
            node->idList.erase(it);
        }
        return isTrieNodeEmpty(node);
    }

    int idx = getCharIndex(name[pos]);
    if (idx < 0 || !node->next[idx]) return false;

    bool shouldDelete = removeIdFromTrie(node->next[idx], name, pos + 1, id);
    if (shouldDelete) {
        delete node->next[idx];
        node->next[idx] = nullptr;
    }

    auto it = std::find(node->idList.begin(), node->idList.end(), id);
    if (it != node->idList.end()) {
        node->idList.erase(it);
    }

    return isTrieNodeEmpty(node);
}

bool GraphSystem::isTrieNodeEmpty(TrieNode* node) {
    if (!node) return false;
    if (node->isEnd) return false;
    if (!node->idList.empty()) return false;
    for (int i = 0; i < 26; ++i) {
        if (node->next[i]) return false;
    }
    return true;
}

bool GraphSystem::addEdge(int a, int b, int weight) {
    if (a < 0 || a >= MAX_SIZE || b < 0 || b >= MAX_SIZE) return false;
    if (!exist[a] || !exist[b]) return false;
    if (weight <= 0) return false;

    graph[a][b] = weight;
    graph[b][a] = weight;

    return true;
}

bool GraphSystem::removeEdge(int a, int b) {
    if (a < 0 || a >= MAX_SIZE || b < 0 || b >= MAX_SIZE) return false;
    if (!exist[a] || !exist[b]) return false;

    graph[a][b] = 0;
    graph[b][a] = 0;

    return true;
}

void GraphSystem::collectIds(TrieNode* node, std::set<int>& idSet) {
    if (!node) return;
    for (int id : node->idList) {
        if (exist[id]) {
            idSet.insert(id);
        }
    }
    for (int i = 0; i < 26; ++i) {
        collectIds(node->next[i], idSet);
    }
}

std::vector<std::string> GraphSystem::prefixSearch(const std::string& prefix) {
    std::vector<std::string> results;
    if (prefix.empty()) return results;

    TrieNode* current = root;
    for (char c : prefix) {
        int idx = getCharIndex(c);
        if (idx < 0 || !current->next[idx]) {
            return results;
        }
        current = current->next[idx];
    }

    std::set<int> idSet;
    collectIds(current, idSet);

    std::vector<int> ids(idSet.begin(), idSet.end());
    std::sort(ids.begin(), ids.end(), [this](int a, int b) {
        std::string nameA = idToName[a];
        std::string nameB = idToName[b];
        int rankA = leafRanking[nameA];
        int rankB = leafRanking[nameB];
        return rankA > rankB;
    });

    for (int id : ids) {
        if (exist[id]) {
            results.push_back(idToName[id]);
        }
    }

    return results;
}

bool GraphSystem::isConnected(int x, int y) {
    if (x < 0 || x >= MAX_SIZE || y < 0 || y >= MAX_SIZE) return false;
    if (!exist[x] || !exist[y]) return false;
    return graph[x][y] > 0;
}

int GraphSystem::getDistance(int x, int y) {
    if (x < 0 || x >= MAX_SIZE || y < 0 || y >= MAX_SIZE) return -1;
    if (!exist[x] || !exist[y]) return -1;
    return graph[x][y];
}

std::vector<std::string> GraphSystem::getNeighbors(int id) {
    std::vector<std::string> neighbors;
    if (id < 0 || id >= MAX_SIZE || !exist[id]) return neighbors;

    for (int i = 0; i < MAX_SIZE; ++i) {
        if (exist[i] && graph[id][i] > 0) {
            neighbors.push_back(idToName[i]);
        }
    }

    return neighbors;
}

std::vector<int> GraphSystem::dijkstra(int start, int end) {
    std::vector<int> path;
    if (start < 0 || start >= MAX_SIZE || end < 0 || end >= MAX_SIZE) return path;
    if (!exist[start] || !exist[end]) return path;
    if (start == end) {
        path.push_back(start);
        return path;
    }

    int dist[MAX_SIZE];
    int prev[MAX_SIZE];
    bool visited[MAX_SIZE];

    for (int i = 0; i < MAX_SIZE; ++i) {
        dist[i] = INT_MAX;
        prev[i] = -1;
        visited[i] = false;
    }

    dist[start] = 0;

    for (int i = 0; i < nodeCnt; ++i) {
        int minDist = INT_MAX;
        int u = -1;

        for (int j = 0; j < MAX_SIZE; ++j) {
            if (exist[j] && !visited[j] && dist[j] < minDist) {
                minDist = dist[j];
                u = j;
            }
        }

        if (u == -1 || u == end) break;

        visited[u] = true;

        for (int v = 0; v < MAX_SIZE; ++v) {
            if (exist[v] && graph[u][v] > 0 && dist[u] != INT_MAX && dist[u] + graph[u][v] < dist[v]) {
                dist[v] = dist[u] + graph[u][v];
                prev[v] = u;
            }
        }
    }

    if (prev[end] == -1 && start != end) return path;

    int curr = end;
    while (curr != -1) {
        path.push_back(curr);
        curr = prev[curr];
    }

    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<std::vector<int>> GraphSystem::floyd() {
    std::vector<std::vector<int>> dist(MAX_SIZE, std::vector<int>(MAX_SIZE, INT_MAX));

    for (int i = 0; i < MAX_SIZE; ++i) {
        if (exist[i]) {
            dist[i][i] = 0;
            for (int j = 0; j < MAX_SIZE; ++j) {
                if (exist[j] && graph[i][j] > 0) {
                    dist[i][j] = graph[i][j];
                }
            }
        }
    }

    for (int k = 0; k < MAX_SIZE; ++k) {
        if (!exist[k]) continue;
        for (int i = 0; i < MAX_SIZE; ++i) {
            if (!exist[i]) continue;
            for (int j = 0; j < MAX_SIZE; ++j) {
                if (!exist[j]) continue;
                if (dist[i][k] != INT_MAX && dist[k][j] != INT_MAX && dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                }
            }
        }
    }

    return dist;
}

int GraphSystem::getIdByName(const std::string& name) {
    auto it = nameToId.find(name);
    if (it != nameToId.end()) return it->second;
    return -1;
}

std::string GraphSystem::getNameById(int id) {
    auto it = idToName.find(id);
    if (it != idToName.end()) return it->second;
    return "";
}

bool GraphSystem::hasLocation(int id) {
    return id >= 0 && id < MAX_SIZE && exist[id];
}

int GraphSystem::getNodeCount() {
    return nodeCnt;
}

void GraphSystem::dfsAllNodes(TrieNode* node, std::string prefix, std::vector<std::string>& results) {
    if (!node) return;
    if (node->isEnd && exist[node->locationId]) {
        results.push_back(prefix);
    }
    for (int i = 0; i < 26; ++i) {
        if (node->next[i]) {
            dfsAllNodes(node->next[i], prefix + char('a' + i), results);
        }
    }
}

void GraphSystem::updateSearchHistory(const std::string& name) {
    if (nameToId.find(name) != nameToId.end()) {
        searchHistory[name]++;

        int id = nameToId[name];
        TrieNode* current = root;
        for (char c : name) {
            int idx = getCharIndex(c);
            if (idx < 0) continue;
            if (!current->next[idx]) break;
            current = current->next[idx];
        }

        leafRanking[name] = searchHistory[name];
    }
}

std::vector<std::string> GraphSystem::searchWithHistory(const std::string& query) {
    std::vector<std::string> results;

    if (nameToId.find(query) != nameToId.end()) {
        results.push_back(query);
        updateSearchHistory(query);
        return results;
    }

    return getSuggestions(query);
}

std::vector<std::string> GraphSystem::getSuggestions(const std::string& prefix) {
    std::vector<std::string> results;

    std::vector<std::string> exactPrefix = prefixSearch(prefix);
    if (!exactPrefix.empty()) {
        return exactPrefix;
    }

    if (prefix.empty()) return results;

    char firstChar = prefix[0];
    int idx = getCharIndex(firstChar);
    if (idx >= 0) {
        std::vector<std::string> neighbors;
        for (int i = 0; i < 26; ++i) {
            if (i != idx && root->next[i]) {
                dfsAllNodes(root->next[i], std::string(1, 'a' + i), neighbors);
            }
        }

        std::sort(neighbors.begin(), neighbors.end(), [this](const std::string& a, const std::string& b) {
            int rankA = leafRanking[a];
            int rankB = leafRanking[b];
            return rankA > rankB;
        });

        for (size_t i = 0; i < std::min(neighbors.size(), (size_t)5); ++i) {
            results.push_back(neighbors[i]);
        }

        if (!neighbors.empty()) {
            results.push_back("更多选项");
            return results;
        }
    }

    std::vector<std::string> allNodes;
    dfsAllNodes(root, "", allNodes);

    std::vector<std::string> matching;
    for (const std::string& node : allNodes) {
        bool hasMatch = false;
        for (char c : prefix) {
            if (node.find(c) != std::string::npos) {
                hasMatch = true;
                break;
            }
        }
        if (hasMatch) {
            matching.push_back(node);
        }
    }

    std::sort(matching.begin(), matching.end(), [this](const std::string& a, const std::string& b) {
        int rankA = leafRanking[a];
        int rankB = leafRanking[b];
        return rankA > rankB;
    });

    for (size_t i = 0; i < std::min(matching.size(), (size_t)5); ++i) {
        results.push_back(matching[i]);
    }

    if (!matching.empty()) {
        results.push_back("更多选项");
    }

    return results;
}

std::vector<std::string> GraphSystem::getTopLocations() {
    std::vector<std::string> results;

    std::vector<std::pair<std::string, int>> historyVec(searchHistory.begin(), searchHistory.end());
    std::sort(historyVec.begin(), historyVec.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    for (const auto& pair : historyVec) {
        if (nameToId.find(pair.first) != nameToId.end()) {
            results.push_back(pair.first);
        }
    }

    return results;
}

std::vector<std::string> GraphSystem::getAllLocationNames() {
    std::vector<std::string> results;
    for (const auto& pair : idToName) {
        if (exist[pair.first]) {
            results.push_back(pair.second);
        }
    }
    return results;
}

std::map<std::string, int> GraphSystem::getLeafRankingSnapshot() {
    return leafRanking;
}
