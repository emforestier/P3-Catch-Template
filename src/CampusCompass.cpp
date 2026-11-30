#include "CampusCompass.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <functional>
#include <limits>
#include <queue>
#include <sstream>
#include <tuple>
#include <utility>

using namespace std;

namespace {

string trimCopy(const string& str) {
    size_t start = 0;
    while (start < str.size() && isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }
    size_t end = str.size();
    while (end > start && isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }
    return str.substr(start, end - start);
}

vector<string> parseCsvLine(const string& line) {
    vector<string> fields;
    string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                current.push_back('"');
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            fields.push_back(trimCopy(current));
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    fields.push_back(trimCopy(current));
    return fields;
}

bool parseIntStrict(const string& s, int& outVal) {
    if (s.empty()) {
        return false;
    }
    size_t idx = 0;
    if (s[0] == '-' || s[0] == '+') {
        if (s.size() == 1) {
            return false;
        }
        idx = 1;
    }
    for (; idx < s.size(); ++idx) {
        if (!isdigit(static_cast<unsigned char>(s[idx]))) {
            return false;
        }
    }
    try {
        long long val = stoll(s);
        if (val < numeric_limits<int>::min() || val > numeric_limits<int>::max()) {
            return false;
        }
        outVal = static_cast<int>(val);
        return true;
    } catch (...) {
        return false;
    }
}

string extractFirstCommandWord(const string& line) {
    size_t i = 0;
    while (i < line.size() && isspace(static_cast<unsigned char>(line[i]))) {
        ++i;
    }
    size_t start = i;
    while (i < line.size() && !isspace(static_cast<unsigned char>(line[i]))) {
        ++i;
    }
    return line.substr(start, i - start);
}

} // namespace

bool CampusCompass::isValidName(const string& name) const {
    if (name.empty()) {
        return false;
    }
    for (char c : name) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (!isalpha(uc) && c != ' ') {
            return false;
        }
    }
    return true;
}

bool CampusCompass::isValidUFID(const string& ufid) const {
    if (ufid.size() != 8) {
        return false;
    }
    for (char c : ufid) {
        if (!isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

bool CampusCompass::isValidClassCode(const string& code) const {
    if (code.size() != 7) {
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        if (!isupper(static_cast<unsigned char>(code[i]))) {
            return false;
        }
    }
    for (int i = 3; i < 7; ++i) {
        if (!isdigit(static_cast<unsigned char>(code[i]))) {
            return false;
        }
    }
    return true;
}

int CampusCompass::parseTimeToMinutes(const string& timeStr) const {
    string s = trimCopy(timeStr);
    size_t colon = s.find(':');
    if (colon == string::npos) {
        int mins = 0;
        if (!parseIntStrict(s, mins)) {
            return -1;
        }
        return mins;
    }

    int hours = 0;
    int minutes = 0;
    if (!parseIntStrict(s.substr(0, colon), hours) || !parseIntStrict(s.substr(colon + 1), minutes)) {
        return -1;
    }
    if (minutes < 0 || minutes >= 60 || hours < 0) {
        return -1;
    }

    if (hours >= 1 && hours <= 6) {
        hours += 12;
    }

    return hours * 60 + minutes;
}

bool CampusCompass::loadData(const string& edgesFilepath, const string& classesFilepath) {
    adjList.clear();
    classMap.clear();
    students.clear();

    ifstream edgesFile(edgesFilepath);
    if (!edgesFile.is_open()) {
        return false;
    }

    string line;
    bool firstLine = true;
    while (getline(edgesFile, line)) {
        string trimmed = trimCopy(line);
        if (trimmed.empty()) {
            continue;
        }
        vector<string> cols = parseCsvLine(trimmed);
        if (firstLine) {
            firstLine = false;
            int dummy = 0;
            if (cols.size() < 4 || !parseIntStrict(cols[0], dummy)) {
                continue;
            }
        }
        if (cols.size() < 4) {
            continue;
        }
        int u = 0, v = 0, weight = 0;
        if (!parseIntStrict(cols[0], u) || !parseIntStrict(cols[1], v) || !parseIntStrict(cols[3], weight)) {
            continue;
        }
        string statusStr = cols.size() >= 5 ? cols[4] : "open";
        for (char& ch : statusStr) {
            ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
        }
        bool open = (statusStr != "closed");

        adjList[u];
        adjList[v];
        adjList[u].push_back({v, weight, open});
        adjList[v].push_back({u, weight, open});
    }

    ifstream classesFile(classesFilepath);
    if (!classesFile.is_open()) {
        return false;
    }

    firstLine = true;
    while (getline(classesFile, line)) {
        string trimmed = trimCopy(line);
        if (trimmed.empty()) {
            continue;
        }
        vector<string> cols = parseCsvLine(trimmed);
        if (cols.empty()) {
            continue;
        }
        if (firstLine) {
            firstLine = false;
            if (!isValidClassCode(cols[0])) {
                continue;
            }
        }
        if (cols.size() < 2) {
            continue;
        }
        string code = cols[0];
        int locId = 0;
        if (!isValidClassCode(code) || !parseIntStrict(cols[1], locId)) {
            continue;
        }

        int startMins = -1;
        int endMins = -1;
        if (cols.size() >= 4) {
            startMins = parseTimeToMinutes(cols[2]);
            endMins = parseTimeToMinutes(cols[3]);
            if (startMins >= 0 && endMins >= 0 && endMins < startMins && endMins + 720 >= startMins) {
                endMins += 720;
            }
        } else if (cols.size() == 3) {
            startMins = parseTimeToMinutes(cols[2]);
            endMins = startMins;
        }

        classMap[code] = {locId, startMins, endMins};
    }

    return true;
}

pair<int, vector<int>> CampusCompass::dijkstra(int start, int target) const {
    if (adjList.find(start) == adjList.end() || adjList.find(target) == adjList.end()) {
        return {-1, {}};
    }
    if (start == target) {
        return {0, {start}};
    }

    const int INF = numeric_limits<int>::max();
    unordered_map<int, int> dist;
    unordered_map<int, int> parent;
    for (const auto& kv : adjList) {
        dist[kv.first] = INF;
    }

    using NodeDist = pair<int, int>;
    priority_queue<NodeDist, vector<NodeDist>, greater<NodeDist>> pq;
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

        auto itAdj = adjList.find(u);
        if (itAdj == adjList.end()) {
            continue;
        }
        for (const Edge& edge : itAdj->second) {
            if (!edge.isOpen) {
                continue;
            }
            int v = edge.to;
            if (dist[u] != INF && dist[u] + edge.weight < dist[v]) {
                dist[v] = dist[u] + edge.weight;
                parent[v] = u;
                pq.push({dist[v], v});
            }
        }
    }

    if (dist[target] == INF) {
        return {-1, {}};
    }

    vector<int> path;
    for (int curr = target;; curr = parent[curr]) {
        path.push_back(curr);
        if (curr == start) {
            break;
        }
    }
    reverse(path.begin(), path.end());
    return {dist[target], path};
}

int CampusCompass::computeMST(const unordered_set<int>& subsetNodes) const {
    if (subsetNodes.size() <= 1) {
        return 0;
    }

    unordered_set<int> visited;
    using HeapEdge = tuple<int, int, int>;
    priority_queue<HeapEdge, vector<HeapEdge>, greater<HeapEdge>> pq;

    int startNode = *subsetNodes.begin();
    visited.insert(startNode);
    auto itStart = adjList.find(startNode);
    if (itStart != adjList.end()) {
        for (const Edge& e : itStart->second) {
            if (e.isOpen && subsetNodes.find(e.to) != subsetNodes.end()) {
                pq.push({e.weight, startNode, e.to});
            }
        }
    }

    int totalWeight = 0;
    while (!pq.empty() && visited.size() < subsetNodes.size()) {
        auto [w, u, v] = pq.top();
        pq.pop();

        if (visited.find(v) != visited.end()) {
            continue;
        }
        visited.insert(v);
        totalWeight += w;

        auto itV = adjList.find(v);
        if (itV != adjList.end()) {
            for (const Edge& e : itV->second) {
                if (e.isOpen && subsetNodes.find(e.to) != subsetNodes.end() &&
                    visited.find(e.to) == visited.end()) {
                    pq.push({e.weight, v, e.to});
                }
            }
        }
    }

    return totalWeight;
}

string CampusCompass::handleInsert(const string& line) {
    // Expected: insert "<Name>" <UFID> <ResidenceId> <NumClasses> <Code1> ...
    size_t firstQuote = line.find('"');
    if (firstQuote == string::npos) {
        return "unsuccessful";
    }
    size_t secondQuote = line.find('"', firstQuote + 1);
    if (secondQuote == string::npos) {
        return "unsuccessful";
    }

    string prefix = trimCopy(line.substr(0, firstQuote));
    if (prefix != "insert") {
        return "unsuccessful";
    }

    string name = line.substr(firstQuote + 1, secondQuote - firstQuote - 1);
    if (!isValidName(name)) {
        return "unsuccessful";
    }

    istringstream rest(line.substr(secondQuote + 1));
    string ufid;
    string resStr;
    string numStr;
    if (!(rest >> ufid >> resStr >> numStr)) {
        return "unsuccessful";
    }

    int residenceId = 0;
    int numClasses = 0;
    if (!isValidUFID(ufid) || !parseIntStrict(resStr, residenceId) || !parseIntStrict(numStr, numClasses)) {
        return "unsuccessful";
    }
    if (numClasses < 1 || numClasses > 6) {
        return "unsuccessful";
    }
    if (students.find(ufid) != students.end()) {
        return "unsuccessful";
    }

    set<string> enrolled;
    string code;
    int readCount = 0;
    while (rest >> code) {
        ++readCount;
        if (!isValidClassCode(code) || classMap.find(code) == classMap.end()) {
            return "unsuccessful";
        }
        enrolled.insert(code);
    }

    if (readCount != numClasses) {
        return "unsuccessful";
    }

    students[ufid] = {name, ufid, residenceId, enrolled};
    return "successful";
}

string CampusCompass::handleRemove(istringstream& iss) {
    string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra) || !isValidUFID(ufid)) {
        return "unsuccessful";
    }
    auto it = students.find(ufid);
    if (it == students.end()) {
        return "unsuccessful";
    }
    students.erase(it);
    return "successful";
}

string CampusCompass::handleDropClass(istringstream& iss) {
    string ufid, code, extra;
    if (!(iss >> ufid >> code) || (iss >> extra) ||
        !isValidUFID(ufid) || !isValidClassCode(code)) {
        return "unsuccessful";
    }
    auto it = students.find(ufid);
    if (it == students.end()) {
        return "unsuccessful";
    }
    Student& st = it->second;
    if (st.classes.erase(code) == 0) {
        return "unsuccessful";
    }
    if (st.classes.empty()) {
        students.erase(it);
    }
    return "successful";
}

string CampusCompass::handleReplaceClass(istringstream& iss) {
    string ufid, oldCode, newCode, extra;
    if (!(iss >> ufid >> oldCode >> newCode) || (iss >> extra) ||
        !isValidUFID(ufid) || !isValidClassCode(oldCode) || !isValidClassCode(newCode)) {
        return "unsuccessful";
    }
    auto it = students.find(ufid);
    if (it == students.end()) {
        return "unsuccessful";
    }
    if (classMap.find(newCode) == classMap.end()) {
        return "unsuccessful";
    }
    Student& st = it->second;
    if (st.classes.find(oldCode) == st.classes.end() || st.classes.find(newCode) != st.classes.end()) {
        return "unsuccessful";
    }
    st.classes.erase(oldCode);
    st.classes.insert(newCode);
    return "successful";
}

string CampusCompass::handleRemoveClass(istringstream& iss) {
    string code, extra;
    if (!(iss >> code) || (iss >> extra) || !isValidClassCode(code)) {
        return "0";
    }
    int removedCount = 0;

    for (auto it = students.begin(); it != students.end();) {
        if (it->second.classes.erase(code) > 0) {
            ++removedCount;
            if (it->second.classes.empty()) {
                it = students.erase(it);
                continue;
            }
        }
        ++it;
    }
    return to_string(removedCount);
}

string CampusCompass::handleToggleEdgesClosure(istringstream& iss) {
    string nStr;
    if (!(iss >> nStr)) {
        return "unsuccessful";
    }
    int n = 0;
    if (!parseIntStrict(nStr, n) || n < 0) {
        return "unsuccessful";
    }

    vector<pair<int, int>> pairs;
    pairs.reserve(n);
    for (int i = 0; i < n; ++i) {
        string uStr, vStr;
        int u = 0, v = 0;
        if (!(iss >> uStr >> vStr) || !parseIntStrict(uStr, u) || !parseIntStrict(vStr, v)) {
            return "unsuccessful";
        }
        pairs.push_back({u, v});
    }

    string extra;
    if (iss >> extra) {
        return "unsuccessful";
    }

    for (const auto& [u, v] : pairs) {
        auto itU = adjList.find(u);
        auto itV = adjList.find(v);
        if (itU != adjList.end()) {
            for (Edge& e : itU->second) {
                if (e.to == v) {
                    e.isOpen = !e.isOpen;
                }
            }
        }
        if (itV != adjList.end()) {
            for (Edge& e : itV->second) {
                if (e.to == u) {
                    e.isOpen = !e.isOpen;
                }
            }
        }
    }

    return "successful";
}

string CampusCompass::handleCheckEdgeStatus(istringstream& iss) {
    string uStr, vStr, extra;
    int u = 0, v = 0;
    if (!(iss >> uStr >> vStr) || (iss >> extra) ||
        !parseIntStrict(uStr, u) || !parseIntStrict(vStr, v)) {
        return "DNE";
    }
    auto itU = adjList.find(u);
    if (itU == adjList.end()) {
        return "DNE";
    }
    for (const Edge& e : itU->second) {
        if (e.to == v) {
            return e.isOpen ? "open" : "closed";
        }
    }
    return "DNE";
}

string CampusCompass::handleIsConnected(istringstream& iss) {
    string uStr, vStr, extra;
    int u = 0, v = 0;
    if (!(iss >> uStr >> vStr) || (iss >> extra) ||
        !parseIntStrict(uStr, u) || !parseIntStrict(vStr, v)) {
        return "unsuccessful";
    }
    auto [dist, path] = dijkstra(u, v);
    return (dist != -1) ? "successful" : "unsuccessful";
}

string CampusCompass::handlePrintShortestEdges(istringstream& iss) {
    string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra) || !isValidUFID(ufid)) {
        return "unsuccessful";
    }
    auto it = students.find(ufid);
    if (it == students.end()) {
        return "unsuccessful";
    }

    const Student& st = it->second;
    ostringstream oss;
    oss << "Time For Shortest Edges: " << st.name << "\n";

    for (const string& code : st.classes) {
        auto itClass = classMap.find(code);
        if (itClass == classMap.end()) {
            oss << code << ": -1\n";
            continue;
        }
        auto [dist, path] = dijkstra(st.residenceId, itClass->second.locationId);
        oss << code << ": " << dist << "\n";
    }

    string result = oss.str();
    if (!result.empty() && result.back() == '\n') {
        result.pop_back();
    }
    return result;
}

string CampusCompass::handlePrintStudentZone(istringstream& iss) {
    string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra) || !isValidUFID(ufid)) {
        return "unsuccessful";
    }
    auto it = students.find(ufid);
    if (it == students.end()) {
        return "unsuccessful";
    }

    const Student& st = it->second;
    unordered_set<int> zoneSet;
    zoneSet.insert(st.residenceId);

    for (const string& code : st.classes) {
        auto itClass = classMap.find(code);
        if (itClass == classMap.end()) {
            continue;
        }
        auto [dist, path] = dijkstra(st.residenceId, itClass->second.locationId);
        if (dist != -1) {
            for (int node : path) {
                zoneSet.insert(node);
            }
        }
    }

    int mstCost = computeMST(zoneSet);
    return "Student Zone Cost For " + st.name + ": " + to_string(mstCost);
}

string CampusCompass::handleVerifySchedule(istringstream& iss) {
    string ufid, extra;
    if (!(iss >> ufid) || (iss >> extra) || !isValidUFID(ufid)) {
        return "unsuccessful";
    }
    auto it = students.find(ufid);
    if (it == students.end()) {
        return "unsuccessful";
    }

    const Student& st = it->second;
    if (st.classes.size() <= 1) {
        return "unsuccessful";
    }

    struct ScheduledClass {
        string code;
        ClassInfo info;
    };

    vector<ScheduledClass> ordered;
    ordered.reserve(st.classes.size());
    for (const string& code : st.classes) {
        auto itClass = classMap.find(code);
        if (itClass == classMap.end() || itClass->second.startMinutes < 0 || itClass->second.endMinutes < 0) {
            return "unsuccessful";
        }
        ordered.push_back({code, itClass->second});
    }

    sort(ordered.begin(), ordered.end(), [](const ScheduledClass& a, const ScheduledClass& b) {
        if (a.info.startMinutes != b.info.startMinutes) {
            return a.info.startMinutes < b.info.startMinutes;
        }
        return a.code < b.code;
    });

    ostringstream oss;
    oss << "Schedule Check for " << st.name << ":\n";

    for (size_t i = 0; i + 1 < ordered.size(); ++i) {
        const auto& curr = ordered[i];
        const auto& next = ordered[i + 1];
        int availableTime = next.info.startMinutes - curr.info.endMinutes;
        auto [walkTime, path] = dijkstra(curr.info.locationId, next.info.locationId);
        bool feasible = (walkTime != -1 && availableTime >= walkTime);

        oss << curr.code << " -> " << next.code << ": "
            << (feasible ? "Can make it" : "Cannot make it") << "\n";
    }

    string out = oss.str();
    if (!out.empty() && out.back() == '\n') {
        out.pop_back();
    }
    return out;
}

string CampusCompass::processCommand(const string& line) {
    string trimmed = trimCopy(line);
    if (trimmed.empty()) {
        return "unsuccessful";
    }

    string cmd = extractFirstCommandWord(trimmed);
    if (cmd == "insert") {
        return handleInsert(trimmed);
    }

    istringstream iss(trimmed.substr(cmd.size()));
    if (cmd == "remove") {
        return handleRemove(iss);
    }
    if (cmd == "dropClass") {
        return handleDropClass(iss);
    }
    if (cmd == "replaceClass") {
        return handleReplaceClass(iss);
    }
    if (cmd == "removeClass") {
        return handleRemoveClass(iss);
    }
    if (cmd == "toggleEdgesClosure") {
        return handleToggleEdgesClosure(iss);
    }
    if (cmd == "checkEdgeStatus") {
        return handleCheckEdgeStatus(iss);
    }
    if (cmd == "isConnected") {
        return handleIsConnected(iss);
    }
    if (cmd == "printShortestEdges") {
        return handlePrintShortestEdges(iss);
    }
    if (cmd == "printStudentZone") {
        return handlePrintStudentZone(iss);
    }
    if (cmd == "verifySchedule") {
        return handleVerifySchedule(iss);
    }

    return "unsuccessful";
}