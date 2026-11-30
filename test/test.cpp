// #include <catch2/catch_test_macros.hpp>
// #include <iostream>
// #include <sstream>
// #include <string>

// // change if you choose to use a different header name
// #include "CampusCompass.h"

// using namespace std;

// TEST_CASE("1. Invalid Commands and Input Validation", "[validation]") {
//     CampusCompass compass;
//     REQUIRE((compass.loadData("data/edges.csv", "data/classes.csv") ||
//              compass.loadData("../data/edges.csv", "../data/classes.csv")));

//     SECTION("Invalid student name with digits") {
//         REQUIRE(compass.processCommand("insert \"A11y\" 45679999 1 1 COP3530") == "unsuccessful");
//     }

//     SECTION("Invalid UFID length") {
//         REQUIRE(compass.processCommand("insert \"Alice\" 12345 1 1 COP3530") == "unsuccessful");
//     }

//     SECTION("Invalid class count out of range") {
//         REQUIRE(compass.processCommand("insert \"Alice\" 45679999 1 0") == "unsuccessful");
//     }

//     SECTION("Invalid class code format and misspelled command") {
//         REQUIRE(compass.processCommand("insert \"Alice\" 45679999 1 1 cop3530") == "unsuccessful");
//         REQUIRE(compass.processCommand("invalidCmd 45679999") == "unsuccessful");
//     }
// }

// TEST_CASE("2. Edge Cases for Students and Edges", "[edge_cases]") {
//     CampusCompass compass;
//     REQUIRE((compass.loadData("data/edges.csv", "data/classes.csv") ||
//              compass.loadData("../data/edges.csv", "../data/classes.csv")));

//     SECTION("Removing non-existent student fails") {
//         REQUIRE(compass.processCommand("remove 99999999") == "unsuccessful");
//     }

//     SECTION("Duplicate UFID insertion fails") {
//         REQUIRE(compass.processCommand("insert \"Bob\" 11112222 1 1 COP3530") == "successful");
//         REQUIRE(compass.processCommand("insert \"Bobby\" 11112222 1 1 COP3530") == "unsuccessful");
//     }

//     SECTION("Non-existent edge returns DNE") {
//         REQUIRE(compass.processCommand("checkEdgeStatus 1 99999") == "DNE");
//     }
// }

// TEST_CASE("3. Schedule Mutations and Last-Class Removal", "[mutations]") {
//     CampusCompass compass;
//     REQUIRE((compass.loadData("data/edges.csv", "data/classes.csv") ||
//              compass.loadData("../data/edges.csv", "../data/classes.csv")));

//     REQUIRE(compass.processCommand("insert \"Brandon\" 45679999 20 2 COP3530 MAC2311") == "successful");
//     REQUIRE(compass.processCommand("insert \"Brian\" 35459999 21 2 COP3530 CDA3101") == "successful");

//     REQUIRE(compass.processCommand("replaceClass 45679999 MAC2311 CDA3101") == "successful");
//     REQUIRE(compass.processCommand("replaceClass 45679999 MAC2311 CDA3101") == "unsuccessful");
//     REQUIRE(compass.processCommand("removeClass COP3530") == "2");
//     REQUIRE(compass.processCommand("dropClass 45679999 CDA3101") == "successful");
//     REQUIRE(compass.processCommand("remove 45679999") == "unsuccessful");
//     REQUIRE(compass.processCommand("remove 35459999") == "successful");
// }

// TEST_CASE("4. Raw Input Stream Output Test", "[end_to_end]") {
//     string input = R"(6
// insert "Student A" 10000001 1 1 COP3530
// insert "Student B" 10000002 1 1 COP3530
// insert "Student C" 10000003 1 2 COP3530 MAC2311
// dropClass 10000001 COP3530
// remove 10000001
// removeClass COP3530
// )";

//     string expectedOutput = R"(successful
// successful
// successful
// successful
// unsuccessful
// 2
// )";

//     CampusCompass compass;
//     REQUIRE((compass.loadData("data/edges.csv", "data/classes.csv") ||
//              compass.loadData("../data/edges.csv", "../data/classes.csv")));

//     istringstream iss(input);
//     string line;
//     getline(iss, line);
//     int numCommands = stoi(line);

//     ostringstream actualStream;
//     for (int i = 0; i < numCommands; ++i) {
//         if (!getline(iss, line)) {
//             break;
//         }
//         actualStream << compass.processCommand(line) << "\n";
//     }

//     string actualOutput = actualStream.str();
//     REQUIRE(actualOutput == expectedOutput);
// }
