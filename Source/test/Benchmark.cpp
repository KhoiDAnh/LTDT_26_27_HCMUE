#include "Scenario.h"
#include "Benchmark.h"

#include "Maze.h"
#include "Graph.h"
#include "Dijkstra.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace testing {

    int runDijkstraBenchmark()
    {
        using Clock = std::chrono::steady_clock;

        constexpr int REPEAT = 5;
        constexpr double WALL_RATIO = 0.15;

        int benchmarkFailed = 0;

        const std::vector<int> sizes = {
            10, 20, 50, 100, 500
        };

        std::cout << "\n===== DIJKSTRA PERFORMANCE BENCHMARK =====\n";
        std::cout << "Repeats per size: " << REPEAT << '\n';
        std::cout << "Wall ratio: " << WALL_RATIO * 100 << "%\n\n";

        std::cout << std::left
            << std::setw(12) << "Maze"
            << std::right
            << std::setw(12) << "Vertices"
            << std::setw(12) << "Edges"
            << std::setw(16) << "Gen (ms)"
            << std::setw(16) << "Graph (ms)"
            << std::setw(16) << "Dijkstra (ms)"
            << std::setw(16) << "Expanded"
            << std::setw(14) << "Path steps"
            << '\n';

        std::cout << std::string(120, '-') << '\n';

        for (int size : sizes)
        {
            double totalGenMs = 0.0;
            double totalGraphMs = 0.0;
            double totalDijkstraMs = 0.0;
            double totalExpanded = 0.0;
            double totalPathSteps = 0.0;

            int successfulRuns = 0;

            int vertices = 0;
            int edges = 0;

            for (int run = 0; run < REPEAT; ++run)
            {
                Maze maze;

                const unsigned seed =
                    20261124u + static_cast<unsigned>(size * 10 + run);

                auto genStart = Clock::now();

                maze.generateByWallRatio(
                    size,
                    size,
                    WALL_RATIO,
                    seed
                );

                auto genEnd = Clock::now();

                const double genMs =
                    std::chrono::duration<double, std::milli>(
                        genEnd - genStart
                    ).count();

                graph::Graph g;

                auto graphStart = Clock::now();
                g.buildFromMaze(maze, false);
                auto graphEnd = Clock::now();

                const double graphMs =
                    std::chrono::duration<double, std::milli>(
                        graphEnd - graphStart
                    ).count();

                auto dijkstraStart = Clock::now();

                dijkstra::Result result =
                    dijkstra::findShortestPath(
                        g,
                        g.startVertex(),
                        { g.endVertex() }
                    );

                auto dijkstraEnd = Clock::now();

                const double dijkstraMs =
                    std::chrono::duration<double, std::milli>(
                        dijkstraEnd - dijkstraStart
                    ).count();

                if (!result.reachable || result.path.empty())
                {
                    std::cout << "[WARNING] No path found for "
                        << size << "x" << size
                        << ", run " << run + 1 << '\n';
                    continue;
                }

                totalGenMs += genMs;
                totalGraphMs += graphMs;
                totalDijkstraMs += dijkstraMs;
                totalExpanded += result.nodesExpanded;

                totalPathSteps +=
                    static_cast<double>(result.path.size() - 1);

                vertices = g.numVertices();
                edges = g.numEdges();

                ++successfulRuns;
            }

            if (successfulRuns == 0)
            {
                std::cout << "[ERROR] All runs failed for "
                    << size << "x" << size << '\n';

                ++benchmarkFailed;
                continue;
            }

            if (successfulRuns < REPEAT)
            {
                std::cout << "[WARNING] Incomplete benchmark for "
                    << size << "x" << size << '\n';
                ++benchmarkFailed;
            }

            const double divisor =
                static_cast<double>(successfulRuns);

            std::cout << std::fixed << std::setprecision(3);

            std::cout << std::left
                << std::setw(12)
                << (std::to_string(size) + "x" +
                    std::to_string(size))
                << std::right
                << std::setw(12) << vertices
                << std::setw(12) << edges
                << std::setw(16) << totalGenMs / divisor
                << std::setw(16) << totalGraphMs / divisor
                << std::setw(16) << totalDijkstraMs / divisor
                << std::setw(16) << totalExpanded / divisor
                << std::setw(14) << totalPathSteps / divisor
                << '\n';
        }

        // Kiem thu me cung lon 1001x1001.
        std::cout << "\n===== LARGE MAZE TEST: 1001x1001 =====\n";

        Maze largeMaze;

        scenario::Settings largeSettings;
        largeSettings.size = 1001;
        largeSettings.seed = 1;
        largeSettings.kind = scenario::MazeKind::Perfect;
        largeSettings.wallRatio = 0.3;
        largeSettings.weightRatio = 0.0;
        largeSettings.maxWeight = 5;
        largeSettings.randomStartEnd = true;

        auto largeGenStart = Clock::now();
        std::string scenarioError;

        const bool scenarioCreated =
            scenario::makeScenario(largeSettings, largeMaze, &scenarioError);

        auto largeGenEnd = Clock::now();

        if (!scenarioCreated) {
            std::cout << "[FAIL] Cannot create 1001x1001 scenario: "
                << scenarioError << '\n';
            return 1;
        }

        graph::Graph largeGraph;

        auto largeGraphStart = Clock::now();
        largeGraph = graph::Graph::fromMaze(largeMaze);
        auto largeGraphEnd = Clock::now();

        const double largeGenMs =
            std::chrono::duration<double, std::milli>(
                largeGenEnd - largeGenStart
            ).count();

        const double largeGraphMs =
            std::chrono::duration<double, std::milli>(
                largeGraphEnd - largeGraphStart
            ).count();

        std::cout << "Maze size     : "
            << largeMaze.rows() << "x"
            << largeMaze.cols() << '\n';

        std::cout << "Vertices      : "
            << largeGraph.numVertices() << '\n';

        std::cout << "Edges         : "
            << largeGraph.numEdges() << '\n';

        std::cout << "Gen time      : "
            << largeGenMs << " ms\n";

        std::cout << "Graph time    : "
            << largeGraphMs << " ms\n";

        // Chay ca hai che do Dijkstra.
        auto firstStart = Clock::now();

        dijkstra::Result firstResult =
            dijkstra::findShortestPath(
                largeGraph,
                largeGraph.startVertex(),
                { largeGraph.endVertex() },
                dijkstra::StopMode::StopAtFirstTarget
            );

        auto firstEnd = Clock::now();

        auto fullStart = Clock::now();

        dijkstra::Result fullResult =
            dijkstra::findShortestPath(
                largeGraph,
                largeGraph.startVertex(),
                { largeGraph.endVertex() },
                dijkstra::StopMode::RunToEnd
            );

        auto fullEnd = Clock::now();

        const double firstMs =
            std::chrono::duration<double, std::milli>(
                firstEnd - firstStart
            ).count();

        const double fullMs =
            std::chrono::duration<double, std::milli>(
                fullEnd - fullStart
            ).count();

        std::cout << "\n--- StopAtFirstTarget ---\n";
        std::cout << "Dijkstra time : " << firstMs << " ms\n";
        std::cout << "Reachable     : "
            << (firstResult.reachable ? "yes" : "no") << '\n';
        std::cout << "Total cost    : "
            << firstResult.totalCost << '\n';
        std::cout << "Nodes expanded: "
            << firstResult.nodesExpanded << '\n';

        std::cout << "\n--- RunToEnd ---\n";
        std::cout << "Dijkstra time : " << fullMs << " ms\n";
        std::cout << "Reachable     : "
            << (fullResult.reachable ? "yes" : "no") << '\n';
        std::cout << "Total cost    : "
            << fullResult.totalCost << '\n';
        std::cout << "Nodes expanded: "
            << fullResult.nodesExpanded << '\n';

        const bool sameResult =
            firstResult.reachable &&
            fullResult.reachable &&
            firstResult.totalCost == fullResult.totalCost &&
            firstResult.path == fullResult.path;

        const bool correctLargeResult =
            largeMaze.rows() == 1001 &&
            largeMaze.cols() == 1001 &&
            largeGraph.numVertices() == 1002001 &&
            sameResult &&
            !firstResult.path.empty() &&
            firstResult.totalCost ==
            static_cast<dijkstra::Cost>(
                firstResult.path.size() - 1
                ) &&
            firstResult.nodesExpanded <= fullResult.nodesExpanded;

        if (correctLargeResult)
        {
            std::cout << "\n[PASS] 1001x1001 unweighted maze\n";
        }
        else
        {
            std::cout << "\n[FAIL] 1001x1001 unweighted maze\n";
            ++benchmarkFailed;
        }

        std::cout << "\nBenchmark completed.\n";

        if (benchmarkFailed == 0)
        {
            std::cout << "Benchmark status: PASS\n";
        }
        else
        {
            std::cout << "Benchmark status: FAIL ("
                << benchmarkFailed << " issue(s))\n";
        }

        return benchmarkFailed;
    }

} // namespace testing
