#include "TestRunner.h"

#include "Dijkstra.h"
#include "Graph.h"
#include "Maze.h"

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

namespace testing {

    // So sanh ket qua thuc te voi ket qua mong doi.
    bool checkResult(
        const std::string& testName,
        const dijkstra::Result& result,
        dijkstra::Cost expectedCost,
        const std::vector<int>& expectedPath)
    {
        bool passed = true;

        if (!result.reachable) {
            passed = false;
        }

        if (result.totalCost != expectedCost) {
            passed = false;
        }

        if (result.path != expectedPath) {
            passed = false;
        }

        if (passed) {
            std::cout << "[PASS] " << testName << '\n';
        }
        else {
            std::cout << "[FAIL] " << testName << '\n';
            std::cout << "  Expected cost: " << expectedCost << '\n';
            std::cout << "  Actual cost:   " << result.totalCost << '\n';

            std::cout << "  Expected path: ";
            for (int id : expectedPath) {
                std::cout << id << ' ';
            }

            std::cout << "\n  Actual path:   ";
            for (int id : result.path) {
                std::cout << id << ' ';
            }

            std::cout << '\n';
        }

        return passed;
    }

    int runDijkstraTests()
    {
        int failed = 0;

        std::cout << "\n===== DIJKSTRA TESTS - PART E =====\n";

        // Test E01:
        // Duong truc tiep dat hon duong di vong.
        {
            graph::Graph g(4);

            g.addEdge(0, 3, 20);
            g.addEdge(0, 1, 2);
            g.addEdge(1, 2, 2);
            g.addEdge(2, 3, 2);

            auto result = dijkstra::findShortestPath(g, 0, { 3 });

            if (!checkResult(
                "E01 - Recheck expensive direct route",
                result,
                6,
                { 0, 1, 2, 3 }))
            {
                ++failed;
            }
        }

        // Test E02:
        // Xu ly nhieu canh co trong so bang 0.
        {
            graph::Graph g(4);

            g.addEdge(0, 1, 0);
            g.addEdge(1, 2, 0);
            g.addEdge(2, 3, 5);
            g.addEdge(0, 3, 6);

            auto result = dijkstra::findShortestPath(g, 0, { 3 });

            if (!checkResult(
                "E02 - Consecutive zero-weight edges",
                result,
                5,
                { 0, 1, 2, 3 }))
            {
                ++failed;
            }
        }

        // Test E03:
        // Duong it canh hon khong nhat thiet co chi phi thap hon.
        {
            graph::Graph g(5);

            g.addEdge(0, 4, 10);

            g.addEdge(0, 1, 2);
            g.addEdge(1, 2, 2);
            g.addEdge(2, 3, 2);
            g.addEdge(3, 4, 2);

            auto result = dijkstra::findShortestPath(g, 0, { 4 });

            if (!checkResult(
                "E03 - More edges but lower total cost",
                result,
                8,
                { 0, 1, 2, 3, 4 }))
            {
                ++failed;
            }
        }

        // Test E04:
        // Mot dinh duoc cap nhat khoang cach nhieu lan.
        {
            graph::Graph g(4);

            g.addEdge(0, 1, 10);
            g.addEdge(0, 2, 1);
            g.addEdge(2, 1, 1);
            g.addEdge(1, 3, 1);
            g.addEdge(2, 3, 20);

            auto result = dijkstra::findShortestPath(g, 0, { 3 });

            if (!checkResult(
                "E04 - Multiple distance updates",
                result,
                3,
                { 0, 2, 1, 3 }))
            {
                ++failed;
            }
        }


        // Test E05:
        // Hai dinh co nhieu canh noi voi trong so khac nhau.
        {
            graph::Graph g(3);

            g.addEdge(0, 1, 10);
            g.addEdge(0, 1, 3);
            g.addEdge(1, 2, 2);
            g.addEdge(0, 2, 8);

            auto result = dijkstra::findShortestPath(g, 0, { 2 });

            if (!checkResult(
                "E05 - Parallel edges with different weights",
                result,
                5,
                { 0, 1, 2 }))
            {
                ++failed;
            }
        }

        // Test E06:
        // Canh tu noi vao chinh dinh khong duoc lam sai ket qua.
        {
            graph::Graph g(3);

            g.addEdge(0, 0, 0);
            g.addEdge(0, 1, 2);
            g.addEdge(1, 1, 0);
            g.addEdge(1, 2, 3);
            g.addEdge(0, 2, 10);

            auto result = dijkstra::findShortestPath(g, 0, { 2 });

            if (!checkResult(
                "E06 - Self-loops",
                result,
                5,
                { 0, 1, 2 }))
            {
                ++failed;
            }
        }


        // E07: Weighted smoke maze from C_Notes.txt
        {
            Maze maze;
            std::string err;

            bool loaded = maze.loadFromLines({
                "3 5",
                "S090E",
                "01110",
                "00000"
                }, &err);

            if (!loaded) {
                std::cout << "[FAIL] E07 - Weighted smoke maze: "
                    << err << '\n';
                ++failed;
            }
            else {
                graph::Graph g = graph::Graph::fromMaze(maze);

                const std::vector<int> expectedPath = {
                    0, 5, 10, 11, 12, 13, 14, 9, 4
                };

                const std::vector<int> expectedVisitOrder = {
                    0, 1, 5, 10, 11, 12, 13, 14, 9, 4
                };

                std::vector<int> expectedFullVisitOrder =
                    expectedVisitOrder;

                expectedFullVisitOrder.push_back(3);
                expectedFullVisitOrder.push_back(2);

                auto first = dijkstra::findShortestPath(
                    g,
                    g.startVertex(),
                    { g.endVertex() },
                    dijkstra::StopMode::StopAtFirstTarget
                );

                auto full = dijkstra::findShortestPath(
                    g,
                    g.startVertex(),
                    { g.endVertex() },
                    dijkstra::StopMode::RunToEnd
                );

                bool passed =
                    first.reachable &&
                    first.totalCost == 8 &&
                    first.path == expectedPath &&
                    first.nodesExpanded == 10 &&
                    first.visitOrder == expectedVisitOrder &&

                    full.reachable &&
                    full.totalCost == 8 &&
                    full.path == expectedPath &&
                    full.nodesExpanded == 12 &&
                    full.visitOrder == expectedFullVisitOrder;

                if (passed) {
                    std::cout << "[PASS] E07 - Weighted smoke maze\n";
                }
                else {
                    std::cout << "[FAIL] E07 - Weighted smoke maze\n";

                    std::cout << "  StopAtFirstTarget:\n";
                    std::cout << "    Cost: " << first.totalCost
                        << " (expected 8)\n";
                    std::cout << "    Nodes expanded: "
                        << first.nodesExpanded
                        << " (expected 10)\n";

                    std::cout << "  RunToEnd:\n";
                    std::cout << "    Cost: " << full.totalCost
                        << " (expected 8)\n";
                    std::cout << "    Nodes expanded: "
                        << full.nodesExpanded
                        << " (expected 12)\n";

                    ++failed;
                }
            }
        }

        // E08: Start equals exit
        {
            graph::Graph g(3);

            auto result = dijkstra::findShortestPath(
                g,
                1,
                { 1 }
            );

            if (!checkResult(
                "E08 - Start equals exit",
                result,
                0,
                { 1 }
            )) {
                ++failed;
            }
        }
        // E09: Exit is disconnected
        {
            graph::Graph g(3);
            g.addEdge(0, 1, 1);

            auto result = dijkstra::findShortestPath(
                g,
                0,
                { 2 }
            );

            bool passed =
                !result.reachable &&
                result.path.empty() &&
                result.visitOrder == std::vector<int>({ 0, 1 }) &&
                result.nodesExpanded == 2;

            if (passed) {
                std::cout << "[PASS] E09 - Exit is disconnected\n";
            }
            else {
                std::cout << "[FAIL] E09 - Exit is disconnected\n";
                ++failed;
            }
        }
        // E10: Invalid start IDs
        {
            graph::Graph g(3);

            auto testInvalidStart = [&](int start) {
                auto result = dijkstra::findShortestPath(
                    g,
                    start,
                    { 2 }
                );

                return !result.reachable &&
                    result.path.empty() &&
                    result.nodesExpanded == 0 &&
                    result.visitOrder.empty();
                };

            bool passed =
                testInvalidStart(-1) &&
                testInvalidStart(3);

            if (passed) {
                std::cout << "[PASS] E10 - Invalid start IDs\n";
            }
            else {
                std::cout << "[FAIL] E10 - Invalid start IDs\n";
                ++failed;
            }
        }
        // E11: Empty graph
        {
            graph::Graph g;

            auto result = dijkstra::findShortestPath(
                g,
                0,
                { 1 }
            );

            bool passed =
                !result.reachable &&
                result.path.empty() &&
                result.nodesExpanded == 0 &&
                result.visitOrder.empty();

            if (passed) {
                std::cout << "[PASS] E11 - Empty graph\n";
            }
            else {
                std::cout << "[FAIL] E11 - Empty graph\n";
                ++failed;
            }
        }
        // E12: Empty exit list
        {
            graph::Graph g(3);
            g.addEdge(0, 1, 2);
            g.addEdge(1, 2, 3);

            auto result = dijkstra::findShortestPath(
                g,
                0,
                {}
            );

            bool passed =
                !result.reachable &&
                result.path.empty() &&
                result.nodesExpanded == 3 &&
                result.visitOrder == std::vector<int>({ 0, 1, 2 });

            if (passed) {
                std::cout << "[PASS] E12 - Empty exit list\n";
            }
            else {
                std::cout << "[FAIL] E12 - Empty exit list\n";
                ++failed;
            }
        }
        // E13: Invalid exits mixed with a valid exit
        {
            graph::Graph g(3);
            g.addEdge(0, 1, 2);
            g.addEdge(1, 2, 3);

            auto result = dijkstra::findShortestPath(
                g,
                0,
                { -1, 1, 5 }
            );

            if (!checkResult(
                "E13 - Invalid exits mixed with valid exit",
                result,
                2,
                { 0, 1 }
            )) {
                ++failed;
            }
        }
        // E14: Two exits at different distances
        {
            graph::Graph g(4);
            g.addEdge(0, 1, 2);
            g.addEdge(1, 2, 2);
            g.addEdge(0, 3, 1);

            auto result = dijkstra::findShortestPath(
                g,
                0,
                { 2, 3 }
            );

            if (!checkResult(
                "E14 - Nearest exit wins",
                result,
                1,
                { 0, 3 }
            )) {
                ++failed;
            }
        }
        // E15: Two equally short routes - deterministic result
        {
            graph::Graph g(4);
            g.addEdge(0, 2, 1);
            g.addEdge(0, 1, 1);
            g.addEdge(1, 3, 1);
            g.addEdge(2, 3, 1);

            const std::vector<int> expectedPath = { 0, 1, 3 };
            bool passed = true;

            for (int i = 0; i < 10; ++i) {
                auto result = dijkstra::findShortestPath(
                    g,
                    0,
                    { 3 }
                );

                if (!result.reachable ||
                    result.totalCost != 2 ||
                    result.path != expectedPath) {
                    passed = false;
                    break;
                }
            }

            if (passed) {
                std::cout << "[PASS] E15 - Deterministic tie-breaking\n";
            }
            else {
                std::cout << "[FAIL] E15 - Deterministic tie-breaking\n";
                ++failed;
            }
        }
        // E16: One-way edges - path respects direction
        {
            graph::Graph g(3);
            g.addEdge(0, 1, 2);
            g.addEdge(1, 2, 3);

            auto forward = dijkstra::findShortestPath(
                g, 0, { 2 }
            );

            auto backward = dijkstra::findShortestPath(
                g, 2, { 0 }
            );

            bool passed =
                forward.reachable &&
                forward.totalCost == 5 &&
                forward.path == std::vector<int>({ 0, 1, 2 }) &&
                !backward.reachable &&
                backward.path.empty();

            if (passed) {
                std::cout << "[PASS] E16 - Directed graph respects direction\n";
            }
            else {
                std::cout << "[FAIL] E16 - Directed graph respects direction\n";
                ++failed;
            }
        }
        // E17: StopAtFirstTarget vs RunToEnd
        {
            graph::Graph g(5);
            g.addEdge(0, 1, 1);
            g.addEdge(1, 2, 1);
            g.addEdge(0, 3, 2);
            g.addEdge(3, 4, 1);

            auto first = dijkstra::findShortestPath(
                g, 0, { 2 },
                dijkstra::StopMode::StopAtFirstTarget
            );

            auto full = dijkstra::findShortestPath(
                g, 0, { 2 },
                dijkstra::StopMode::RunToEnd
            );

            bool passed =
                first.reachable &&
                full.reachable &&
                first.totalCost == full.totalCost &&
                first.path == full.path &&
                first.nodesExpanded <= full.nodesExpanded &&
                first.nodesExpanded == first.visitOrder.size() &&
                full.nodesExpanded == full.visitOrder.size();

            if (passed) {
                std::cout << "[PASS] E17 - Stop mode comparison\n";
            }
            else {
                std::cout << "[FAIL] E17 - Stop mode comparison\n";
                ++failed;
            }
        }
        std::cout << "\nFailed: " << failed << '\n';
        std::cout << "Passed: " << (17 - failed) << "/17\n";

        return failed;
    }

} // namespace testing
