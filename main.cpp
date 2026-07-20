#include "graph_system.h"

void printMenu() {
    std::cout << "\n=== 地点导航系统 ===" << std::endl;
    std::cout << "1. 新增地点" << std::endl;
    std::cout << "2. 删除地点" << std::endl;
    std::cout << "3. 添加连通边" << std::endl;
    std::cout << "4. 删除连通边" << std::endl;
    std::cout << "5. 前缀搜索" << std::endl;
    std::cout << "6. 查询两点连通性" << std::endl;
    std::cout << "7. 查询直达距离" << std::endl;
    std::cout << "8. 查询邻居节点" << std::endl;
    std::cout << "9. Dijkstra 最短路径" << std::endl;
    std::cout << "10. Floyd 最短路径" << std::endl;
    std::cout << "11. 智能搜索（含历史记录）" << std::endl;
    std::cout << "12. 查看热门地点" << std::endl;
    std::cout << "13. 查看所有地点" << std::endl;
    std::cout << "0. 退出" << std::endl;
    std::cout << "请输入选项: ";
}

void addLocation(GraphSystem& system) {
    std::string name;
    std::cout << "请输入地点名称: ";
    std::cin >> name;
    int id = system.addLocation(name);
    if (id >= 0) {
        std::cout << "地点 [" << name << "] 添加成功，ID: " << id << std::endl;
    } else {
        std::cout << "添加失败，地点名称已存在或系统已满" << std::endl;
    }
}

void removeLocation(GraphSystem& system) {
    int id;
    std::cout << "请输入要删除的地点ID: ";
    std::cin >> id;
    bool success = system.removeLocation(id);
    if (success) {
        std::cout << "地点删除成功" << std::endl;
    } else {
        std::cout << "删除失败，无效的地点ID" << std::endl;
    }
}

void addEdge(GraphSystem& system) {
    int a, b, weight;
    std::cout << "请输入起点ID: ";
    std::cin >> a;
    std::cout << "请输入终点ID: ";
    std::cin >> b;
    std::cout << "请输入边的权重（距离）: ";
    std::cin >> weight;
    bool success = system.addEdge(a, b, weight);
    if (success) {
        std::cout << "边添加成功: " << system.getNameById(a) << " <-> " << system.getNameById(b) << " (" << weight << ")" << std::endl;
    } else {
        std::cout << "添加失败，无效的节点ID或权重" << std::endl;
    }
}

void removeEdge(GraphSystem& system) {
    int a, b;
    std::cout << "请输入起点ID: ";
    std::cin >> a;
    std::cout << "请输入终点ID: ";
    std::cin >> b;
    bool success = system.removeEdge(a, b);
    if (success) {
        std::cout << "边删除成功" << std::endl;
    } else {
        std::cout << "删除失败，无效的节点ID" << std::endl;
    }
}

void prefixSearch(GraphSystem& system) {
    std::string prefix;
    std::cout << "请输入前缀: ";
    std::cin >> prefix;
    std::vector<std::string> results = system.prefixSearch(prefix);
    if (results.empty()) {
        std::cout << "未找到匹配的地点" << std::endl;
    } else {
        std::cout << "匹配结果:" << std::endl;
        for (size_t i = 0; i < results.size(); ++i) {
            std::cout << i + 1 << ". " << results[i] << std::endl;
        }
    }
}

void checkConnection(GraphSystem& system) {
    int x, y;
    std::cout << "请输入第一个地点ID: ";
    std::cin >> x;
    std::cout << "请输入第二个地点ID: ";
    std::cin >> y;
    bool connected = system.isConnected(x, y);
    if (connected) {
        std::cout << "地点 " << system.getNameById(x) << " 和 " << system.getNameById(y) << " 是连通的" << std::endl;
    } else {
        std::cout << "地点 " << system.getNameById(x) << " 和 " << system.getNameById(y) << " 不连通" << std::endl;
    }
}

void getDistance(GraphSystem& system) {
    int x, y;
    std::cout << "请输入起点ID: ";
    std::cin >> x;
    std::cout << "请输入终点ID: ";
    std::cin >> y;
    int dist = system.getDistance(x, y);
    if (dist >= 0) {
        if (dist == 0) {
            std::cout << "起点和终点相同" << std::endl;
        } else {
            std::cout << system.getNameById(x) << " 到 " << system.getNameById(y) << " 的直达距离: " << dist << std::endl;
        }
    } else {
        std::cout << "无效的节点ID" << std::endl;
    }
}

void getNeighbors(GraphSystem& system) {
    int id;
    std::cout << "请输入地点ID: ";
    std::cin >> id;
    std::vector<std::string> neighbors = system.getNeighbors(id);
    if (neighbors.empty()) {
        std::cout << "地点 " << system.getNameById(id) << " 没有邻居" << std::endl;
    } else {
        std::cout << "地点 " << system.getNameById(id) << " 的邻居:" << std::endl;
        for (size_t i = 0; i < neighbors.size(); ++i) {
            std::cout << i + 1 << ". " << neighbors[i] << std::endl;
        }
    }
}

void dijkstraPath(GraphSystem& system) {
    int start, end;
    std::cout << "请输入起点ID: ";
    std::cin >> start;
    std::cout << "请输入终点ID: ";
    std::cin >> end;
    std::vector<int> path = system.dijkstra(start, end);
    if (path.empty()) {
        std::cout << "无法找到路径" << std::endl;
    } else {
        std::cout << "最短路径: ";
        for (size_t i = 0; i < path.size(); ++i) {
            if (i > 0) std::cout << " -> ";
            std::cout << system.getNameById(path[i]);
        }
        std::cout << std::endl;
    }
}

void floydAllPaths(GraphSystem& system) {
    std::vector<std::vector<int>> dist = system.floyd();
    std::cout << "所有节点间最短距离矩阵:" << std::endl;
    std::cout << "   ";
    for (int i = 0; i < MAX_SIZE; ++i) {
        if (system.hasLocation(i)) {
            std::cout << system.getNameById(i) << " ";
        }
    }
    std::cout << std::endl;
    for (int i = 0; i < MAX_SIZE; ++i) {
        if (system.hasLocation(i)) {
            std::cout << system.getNameById(i) << " ";
            for (int j = 0; j < MAX_SIZE; ++j) {
                if (system.hasLocation(j)) {
                    if (dist[i][j] == INT_MAX) {
                        std::cout << "INF ";
                    } else {
                        std::cout << dist[i][j] << "   ";
                    }
                }
            }
            std::cout << std::endl;
        }
    }
}

void smartSearch(GraphSystem& system) {
    std::string query;
    std::cout << "请输入搜索词: ";
    std::cin >> query;

    std::vector<std::string> suggestions = system.searchWithHistory(query);

    if (suggestions.size() == 1 && suggestions[0] == query) {
        std::cout << "找到地点: " << query << std::endl;
        system.updateSearchHistory(query);
        return;
    }

    if (suggestions.empty()) {
        std::cout << "未找到匹配结果，点击'更多选项'继续搜索?" << std::endl;
        std::cout << "1. 更多选项" << std::endl;
        std::cout << "2. 返回" << std::endl;
        int choice;
        std::cin >> choice;
        if (choice == 1) {
            std::vector<std::string> allNodes = system.getAllLocationNames();
            if (allNodes.empty()) {
                std::cout << "请重新输入" << std::endl;
            } else {
                std::cout << "所有地点列表:" << std::endl;
                for (size_t i = 0; i < allNodes.size(); ++i) {
                    std::cout << i + 1 << ". " << allNodes[i] << std::endl;
                }
            }
        }
        return;
    }

    std::cout << "搜索建议:" << std::endl;
    for (size_t i = 0; i < suggestions.size(); ++i) {
        std::cout << i + 1 << ". " << suggestions[i] << std::endl;
    }

    std::cout << "请选择选项 (0 返回): ";
    int choice;
    std::cin >> choice;

    if (choice > 0 && choice <= (int)suggestions.size()) {
        std::string selected = suggestions[choice - 1];
        if (selected == "更多选项") {
            std::vector<std::string> allNodes = system.getAllLocationNames();
            std::map<std::string, int> leafRanking = system.getLeafRankingSnapshot();
            std::sort(allNodes.begin(), allNodes.end(), [&leafRanking](const std::string& a, const std::string& b) {
                return leafRanking[a] > leafRanking[b];
            });
            std::cout << "更多选项:" << std::endl;
            for (size_t i = 0; i < allNodes.size(); ++i) {
                std::cout << i + 1 << ". " << allNodes[i] << std::endl;
            }
            std::cout << "请选择地点: ";
            int subChoice;
            std::cin >> subChoice;
            if (subChoice > 0 && subChoice <= (int)allNodes.size()) {
                std::cout << "您选择了: " << allNodes[subChoice - 1] << std::endl;
                system.updateSearchHistory(allNodes[subChoice - 1]);
            }
        } else {
            std::cout << "您选择了: " << selected << std::endl;
            system.updateSearchHistory(selected);
        }
    }
}

void showTopLocations(GraphSystem& system) {
    std::vector<std::string> top = system.getTopLocations();
    if (top.empty()) {
        std::cout << "暂无搜索历史" << std::endl;
    } else {
        std::cout << "热门地点排名（按搜索频次）:" << std::endl;
        for (size_t i = 0; i < top.size(); ++i) {
            std::cout << i + 1 << ". " << top[i] << std::endl;
        }
    }
}

void showAllLocations(GraphSystem& system) {
    std::cout << "所有地点:" << std::endl;
    for (int i = 0; i < MAX_SIZE; ++i) {
        if (system.hasLocation(i)) {
            std::cout << "ID " << i << ": " << system.getNameById(i) << std::endl;
        }
    }
}

int main() {
    GraphSystem system;

    system.addLocation("beijing");
    system.addLocation("shanghai");
    system.addLocation("guangzhou");
    system.addLocation("shenzhen");
    system.addLocation("chengdu");
    system.addLocation("hangzhou");
    system.addLocation("wuhan");
    system.addLocation("xian");

    system.addEdge(0, 1, 1318);
    system.addEdge(0, 5, 1147);
    system.addEdge(1, 2, 1432);
    system.addEdge(2, 3, 102);
    system.addEdge(0, 6, 1200);
    system.addEdge(6, 4, 1000);
    system.addEdge(0, 7, 910);

    int choice;
    do {
        printMenu();
        std::cin >> choice;

        switch (choice) {
            case 1: addLocation(system); break;
            case 2: removeLocation(system); break;
            case 3: addEdge(system); break;
            case 4: removeEdge(system); break;
            case 5: prefixSearch(system); break;
            case 6: checkConnection(system); break;
            case 7: getDistance(system); break;
            case 8: getNeighbors(system); break;
            case 9: dijkstraPath(system); break;
            case 10: floydAllPaths(system); break;
            case 11: smartSearch(system); break;
            case 12: showTopLocations(system); break;
            case 13: showAllLocations(system); break;
            case 0: std::cout << "退出系统" << std::endl; break;
            default: std::cout << "无效选项，请重新输入" << std::endl;
        }
    } while (choice != 0);

    return 0;
}
