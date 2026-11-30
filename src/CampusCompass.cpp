#include "CampusCompass.h"
#include <fstream>
#include <queue>
#include <algorithm>
#include <cctype>
#include <limits>

int CampusCompass::parseTimeToMinutes(const std::string& timeStr) const {
    size_t colon = timeStr.find(':');
    if (colon == std::string::npos) {
        return 0;
    }

    int hours = std::stoi(timeStr.substr(0, colon));
    int mins = std::stoi(timeStr.substr(colon + 1));

    if (hours >= 1 && hours <= 6) {
        hours += 12;
    }

    return hours * 60 + mins;
}

bool CampusCompass::loadData(const std::string& edgesFilepath, const std::string& classesFilepath) {
    std::ifstream edgesFile(edgesFilepath);
    if (!edgesFile.is_open()) {
        return false;
    }

    std::string line;
    std::getline(edgesFile, line);
    while (std::getline(edgesFile, line)) {
        if (line.empty()) {
            continue;
        }

        std::istringstream iss(line);
        std::string id1Str, id2Str, name1, name2, timeStr;

        std::getline(iss, id1Str, ',');
        std::getline(iss, id2Str, ',');
        std::getline(iss, name1, ',');
        std::getline(iss, name2, ',');
        std::getline(iss, timeStr, ',');

        if (!timeStr.empty() && timeStr.back() == '\r') {
            timeStr.pop_back();
        }
        if (id1Str.empty() || id2Str.empty() || timeStr.empty()) {
            continue;
        }

        int u = std::stoi(id1Str);
        int v = std::stoi(id2Str);
        int w = std::stoi(timeStr);

        adjList[u].push_back({v, w, true});
        adjList[v].push_back({u, w, true});
    }

    std::ifstream classesFile(classesFilepath);
    if (!classesFile.is_open()) {
        return false;
    }

    std::getline(classesFile, line);
    while (std::getline(classesFile, line)) {
        if (line.empty()) {
            continue;
        }

        std::istringstream iss(line);
        std::string code, locStr, startStr, endStr;

        std::getline(iss, code, ',');
        std::getline(iss, locStr, ',');
        std::getline(iss, startStr, ',');
        std::getline(iss, endStr, ',');

        if (!endStr.empty() && endStr.back() == '\r') {
            endStr.pop_back();
        }
        if (code.empty() || locStr.empty()) {
            continue;
        }

        int locId = std::stoi(locStr);
        int startMins = parseTimeToMinutes(startStr);
        int endMins = parseTimeToMinutes(endStr);
        if (endMins < startMins) {
            endMins += 12 * 60;
        }

        classMap[code] = {locId, startMins, endMins};
    }

    return true;
}

bool CampusCompass::isValidName(const std::string& name) const {
    if (name.empty()) {
        return false;
    }
    for (char c : name) {
        if (!std::isalpha(static_cast<unsigned char>(c)) && c != ' ') {
            return false;
        }
    }
    return true;
}

bool CampusCompass::isValidUFID(const std::string& ufid) const {
    if (ufid.size() != 8) {
        return false;
    }
    for (char c : ufid) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

bool CampusCompass::isValidClassCode(const std::string& code) const {
    if (code.size() != 7) {
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        if (!std::isupper(static_cast<unsigned char>(code[i]))) {
            return false;
        }
    }
    for (int i = 3; i < 7; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(code[i]))) {
            return false;
        }
    }
    return true;
}

std::pair<int, std::vector<int>> CampusCompass::dijkstra(int start, int target) const {
    if (adjList.find(start) == adjList.end() || adjList.find(target) == adjList.end()) {
        return {-1, {}};
    }
    if (start == target) {
        return {0, {start}};
    }

    const int INF = std::numeric_limits<int>::max();
    std::unordered_map<int, int> dist;
    std::unordered_map<int, int> parent;
    for (const auto& kv : adjList) {
        dist[kv.first] = INF;
    }

    using PII = std::pair<int, int>;
    std::priority_queue<PII, std::vector<PII>, std::greater<PII>> pq;

    dist[start] = 0;
    pq.push({0, start});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();

        if (d > dist[u]) {
            continue;
        }
        if (u == target) {
            break;
        }

        auto it = adjList.find(u);
        if (it == adjList.end()) {
            continue;
        }

        for (const auto& edge : it->second) {
            if (!edge.isOpen) {
                continue;
            }
            if (dist[u] + edge.weight < dist[edge.to]) {
                dist[edge.to] = dist[u] + edge.weight;
                parent[edge.to] = u;
                pq.push({dist[edge.to], edge.to});
            }
        }
    }

    if (dist[target] == INF) {
        return {-1, {}};
    }

    std::vector<int> path;
    for (int curr = target; curr != start; curr = parent[curr]) {
        path.push_back(curr);
    }
    path.push_back(start);
    std::reverse(path.begin(), path.end());
    return {dist[target], path};
}

int CampusCompass::computeMST(const std::unordered_set<int>& subsetNodes) const {
    if (subsetNodes.empty()) {
        return 0;
    }

    int startNode = *subsetNodes.begin();
    std::unordered_set<int> visited;
    using PII = std::pair<int, int>;
    std::priority_queue<PII, std::vector<PII>, std::greater<PII>> pq;

    pq.push({0, startNode});
    int totalCost = 0;

    while (!pq.empty() && visited.size() < subsetNodes.size()) {
        auto [w, u] = pq.top();
        pq.pop();

        if (visited.count(u)) {
            continue;
        }
        visited.insert(u);
        totalCost += w;

        auto it = adjList.find(u);
        if (it == adjList.end()) {
            continue;
        }

        for (const auto& edge : it->second) {
            if (edge.isOpen && subsetNodes.count(edge.to) && !visited.count(edge.to)) {
                pq.push({edge.weight, edge.to});
            }
        }
    }

    return totalCost;
}

std::string CampusCompass::handleInsert(const std::string& line) {
    size_t firstQuote = line.find('"');
    size_t secondQuote = (firstQuote == std::string::npos) ? std::string::npos : line.find('"', firstQuote + 1);
    if (firstQuote == std::string::npos || secondQuote == std::string::npos) {
        return "unsuccessful";
    }

    std::string name = line.substr(firstQuote + 1, secondQuote - firstQuote - 1);
    if (!isValidName(name)) {
        return "unsuccessful";
    }

    std::istringstream rest(line.substr(secondQuote + 1));
    std::string ufid, resStr, nStr;
    if (!(rest >> ufid >> resStr >> nStr)) {
        return "unsuccessful";
    }

    if (!isValidUFID(ufid) || students.count(ufid)) {
        return "unsuccessful";
    }

    int resId = 0, n = 0;
    try {
        size_t idx1 = 0, idx2 = 0;
        resId = std::stoi(resStr, &idx1);
        n = std::stoi(nStr, &idx2);
        if (idx1 != resStr.size() || idx2 != nStr.size()) {
            return "unsuccessful";
        }
    } catch (...) {
        return "unsuccessful";
    }

    if (n < 1 || n > 6) {
        return "unsuccessful";
    }

    std::vector<std::string> codes;
    std::string code;
    while (rest >> code) {
        codes.push_back(code);
    }
    if (static_cast<int>(codes.size()) != n) {
        return "unsuccessful";
    }

    std::set<std::string> uniqueCodes;
    for (const auto& c : codes) {
        if (!isValidClassCode(c) || !classMap.count(c)) {
            return "unsuccessful";
        }
        uniqueCodes.insert(c);
    }
    if (static_cast<int>(uniqueCodes.size()) != n) {
        return "unsuccessful";
    }

    students[ufid] = {name, ufid, resId, uniqueCodes};
    return "successful";
}

std::string CampusCompass::handleRemove(std::istringstream& iss) {
    std::string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra)) {
        return "unsuccessful";
    }
    if (!isValidUFID(ufid) || !students.count(ufid)) {
        return "unsuccessful";
    }

    students.erase(ufid);
    return "successful";
}

std::string CampusCompass::handleDropClass(std::istringstream& iss) {
    std::string ufid, code, extra;
    if (!(iss >> ufid >> code) || (iss >> extra)) {
        return "unsuccessful";
    }
    if (!isValidUFID(ufid) || !isValidClassCode(code)) {
        return "unsuccessful";
    }
    if (!students.count(ufid) || !classMap.count(code)) {
        return "unsuccessful";
    }

    auto& sClasses = students[ufid].classes;
    if (!sClasses.count(code)) {
        return "unsuccessful";
    }

    sClasses.erase(code);
    if (sClasses.empty()) {
        students.erase(ufid);
    }
    return "successful";
}

std::string CampusCompass::handleReplaceClass(std::istringstream& iss) {
    std::string ufid, code1, code2, extra;
    if (!(iss >> ufid >> code1 >> code2) || (iss >> extra)) {
        return "unsuccessful";
    }
    if (!isValidUFID(ufid) || !isValidClassCode(code1) || !isValidClassCode(code2)) {
        return "unsuccessful";
    }
    if (!students.count(ufid) || !classMap.count(code2)) {
        return "unsuccessful";
    }

    auto& sClasses = students[ufid].classes;
    if (!sClasses.count(code1) || sClasses.count(code2)) {
        return "unsuccessful";
    }

    sClasses.erase(code1);
    sClasses.insert(code2);
    return "successful";
}

std::string CampusCompass::handleRemoveClass(std::istringstream& iss) {
    std::string code, extra;
    if (!(iss >> code) || (iss >> extra)) {
        return "unsuccessful";
    }
    if (!isValidClassCode(code) || !classMap.count(code)) {
        return "unsuccessful";
    }

    int count = 0;
    for (auto it = students.begin(); it != students.end(); ) {
        if (it->second.classes.erase(code) > 0) {
            ++count;
            if (it->second.classes.empty()) {
                it = students.erase(it);
                continue;
            }
        }
        ++it;
    }

    return (count == 0) ? "unsuccessful" : std::to_string(count);
}

std::string CampusCompass::handleToggleEdgesClosure(std::istringstream& iss) {
    int n = 0;
    if (!(iss >> n) || n <= 0) {
        return "unsuccessful";
    }

    std::vector<int> ids;
    int id = 0;
    while (iss >> id) {
        ids.push_back(id);
    }
    if (static_cast<int>(ids.size()) != 2 * n) {
        return "unsuccessful";
    }

    for (int i = 0; i < 2 * n; i += 2) {
        int u = ids[i];
        int v = ids[i + 1];
        for (auto& e : adjList[u]) {
            if (e.to == v) {
                e.isOpen = !e.isOpen;
            }
        }
        for (auto& e : adjList[v]) {
            if (e.to == u) {
                e.isOpen = !e.isOpen;
            }
        }
    }

    return "successful";
}

std::string CampusCompass::handleCheckEdgeStatus(std::istringstream& iss) {
    int u = 0, v = 0;
    std::string extra;
    if (!(iss >> u >> v) || (iss >> extra)) {
        return "unsuccessful";
    }

    auto it = adjList.find(u);
    if (it != adjList.end()) {
        for (const auto& e : it->second) {
            if (e.to == v) {
                return e.isOpen ? "open" : "closed";
            }
        }
    }
    return "DNE";
}

std::string CampusCompass::handleIsConnected(std::istringstream& iss) {
    int u = 0, v = 0;
    std::string extra;
    if (!(iss >> u >> v) || (iss >> extra)) {
        return "unsuccessful";
    }

    auto [dist, path] = dijkstra(u, v);
    return (dist != -1) ? "successful" : "unsuccessful";
}

std::string CampusCompass::handlePrintShortestEdges(std::istringstream& iss) {
    std::string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra) || !students.count(ufid)) {
        return "unsuccessful";
    }

    const Student& s = students[ufid];
    std::ostringstream out;
    out << "Time For Shortest Edges: " << s.name;
    for (const auto& code : s.classes) {
        int targetLoc = classMap[code].locationId;
        auto [dist, path] = dijkstra(s.residenceId, targetLoc);
        out << " " << code << ": " << dist;
    }
    return out.str();
}

std::string CampusCompass::handlePrintStudentZone(std::istringstream& iss) {
    std::string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra) || !students.count(ufid)) {
        return "unsuccessful";
    }

    const Student& s = students[ufid];
    std::unordered_set<int> zoneNodes;
    for (const auto& code : s.classes) {
        int targetLoc = classMap[code].locationId;
        auto [dist, path] = dijkstra(s.residenceId, targetLoc);
        if (dist != -1) {
            for (int node : path) {
                zoneNodes.insert(node);
            }
        }
    }

    int cost = computeMST(zoneNodes);
    return "Student Zone Cost For " + s.name + ": " + std::to_string(cost);
}

std::string CampusCompass::handleVerifySchedule(std::istringstream& iss) {
    std::string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra) || !students.count(ufid)) {
        return "unsuccessful";
    }

    const Student& s = students[ufid];
    if (s.classes.size() <= 1) {
        return "unsuccessful";
    }

    std::vector<std::string> sortedByTime(s.classes.begin(), s.classes.end());
    std::sort(sortedByTime.begin(), sortedByTime.end(), [&](const std::string& a, const std::string& b) {
        return classMap[a].startMinutes < classMap[b].startMinutes;
    });

    std::ostringstream out;
    out << "Schedule Check for " << s.name << ":";
    for (size_t i = 0; i + 1 < sortedByTime.size(); ++i) {
        const std::string& c1 = sortedByTime[i];
        const std::string& c2 = sortedByTime[i + 1];
        int gap = classMap[c2].startMinutes - classMap[c1].endMinutes;
        auto [dist, path] = dijkstra(classMap[c1].locationId, classMap[c2].locationId);

        bool feasible = (dist != -1 && gap >= dist);
        out << " " << c1 << " - " << c2 << ": " << (feasible ? "successful" : "unsuccessful");
    }
    return out.str();
}

std::string CampusCompass::processCommand(const std::string& rawLine) {
    std::string line = rawLine;
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    std::istringstream iss(line);
    std::string cmd;
    if (!(iss >> cmd)) {
        return "unsuccessful";
    }

    if (cmd == "insert") return handleInsert(line);
    if (cmd == "remove") return handleRemove(iss);
    if (cmd == "dropClass") return handleDropClass(iss);
    if (cmd == "replaceClass") return handleReplaceClass(iss);
    if (cmd == "removeClass") return handleRemoveClass(iss);
    if (cmd == "toggleEdgesClosure") return handleToggleEdgesClosure(iss);
    if (cmd == "checkEdgeStatus") return handleCheckEdgeStatus(iss);
    if (cmd == "isConnected") return handleIsConnected(iss);
    if (cmd == "printShortestEdges") return handlePrintShortestEdges(iss);
    if (cmd == "printStudentZone") return handlePrintStudentZone(iss);
    if (cmd == "verifySchedule") return handleVerifySchedule(iss);

    return "unsuccessful";
}
