#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <set>
#include <sstream>
#include <utility>

class CampusCompass {
private:
    struct Edge {
        int to;
        int weight;
        bool isOpen;
    };

    struct ClassInfo {
        int locationId;
        int startMinutes;
        int endMinutes;
    };

    struct Student {
        std::string name;
        std::string ufid;
        int residenceId;
        std::set<std::string> classes; // Stored sorted lexicographically
    };

    std::unordered_map<int, std::vector<Edge>> adjList;
    std::unordered_map<std::string, ClassInfo> classMap;
    std::unordered_map<std::string, Student> students;

    bool isValidName(const std::string& name) const;
    bool isValidUFID(const std::string& ufid) const;
    bool isValidClassCode(const std::string& code) const;
    int parseTimeToMinutes(const std::string& timeStr) const;

    std::pair<int, std::vector<int>> dijkstra(int start, int target) const;
    int computeMST(const std::unordered_set<int>& subsetNodes) const;

    std::string handleInsert(const std::string& line);
    std::string handleRemove(std::istringstream& iss);
    std::string handleDropClass(std::istringstream& iss);
    std::string handleReplaceClass(std::istringstream& iss);
    std::string handleRemoveClass(std::istringstream& iss);
    std::string handleToggleEdgesClosure(std::istringstream& iss);
    std::string handleCheckEdgeStatus(std::istringstream& iss);
    std::string handleIsConnected(std::istringstream& iss);
    std::string handlePrintShortestEdges(std::istringstream& iss);
    std::string handlePrintStudentZone(std::istringstream& iss);
    std::string handleVerifySchedule(std::istringstream& iss);

public:
    CampusCompass() = default;

    bool loadData(const std::string& edgesFilepath, const std::string& classesFilepath);
    std::string processCommand(const std::string& line);
};