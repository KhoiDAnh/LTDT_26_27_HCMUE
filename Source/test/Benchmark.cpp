
#include "Benchmark.h"

#include "Maze.h"
#include "Graph.h"
#include "Dijkstra.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>

namespace testing {

    void runDijkstraBenchmark()
    {
        using Clock = std::chrono::steady_clock;

        constexpr int REPEAT = 5;
        constexpr double WALL_RATIO = 0.15;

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

                // 1. Do thoi gian sinh me cung.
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

                double genMs =
                    std::chrono::duration<double, std::milli>(
                        genEnd - genStart
                    ).count();

                // 2. Do thoi gian xay dung Graph.
                graph::Graph g;

                auto graphStart = Clock::now();

                g.buildFromMaze(maze, false);

                auto graphEnd = Clock::now();

                double graphMs =
                    std::chrono::duration<double, std::milli>(
                        graphEnd - graphStart
                    ).count();

                // 3. Chay Dijkstra va do thoi gian.
                auto dijkstraStart = Clock::now();

                dijkstra::Result result =
                    dijkstra::findShortestPath(
                        g,
                        g.startVertex(),
                        { g.endVertex() }
                    );

                auto dijkstraEnd = Clock::now();

                double dijkstraMs =
                    std::chrono::duration<double, std::milli>(
                        dijkstraEnd - dijkstraStart
                    ).count();

                if (!result.reachable)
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

                // So buoc = so dinh tren path - 1.
                const double pathSteps =
                    result.path.empty()
                    ? 0.0
                    : static_cast<double>(result.path.size() - 1);

                totalPathSteps += pathSteps;

                vertices = g.numVertices();
                edges = g.numEdges();

                ++successfulRuns;
            }

            if (successfulRuns == 0)
            {
                std::cout << "[ERROR] All runs failed for "
                    << size << "x" << size << '\n';
                continue;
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

            if (successfulRuns < REPEAT)
            {
                std::cout << "  Successful runs: "
                    << successfulRuns << "/" << REPEAT << '\n';
            }
        }

        // 1001x1001 maze required by C_Notes.txt (unweighted).
        std::cout << "\n===== LARGE MAZE TEST: 1001x1001 =====\n";

        Maze largeMaze;
        const unsigned largeSeed = 20261129u;

        auto largeGenStart = Clock::now();
        largeMaze.generateRandom(1001, 1001, largeSeed, 0);
        auto largeGenEnd = Clock::now();

        graph::Graph largeGraph;
        auto largeGraphStart = Clock::now();
        largeGraph.buildFromMaze(largeMaze, false);
        auto largeGraphEnd = Clock::now();

        auto largeDijkstraStart = Clock::now();
        dijkstra::Result largeResult = dijkstra::findShortestPath(
            largeGraph,
            largeGraph.startVertex(),
            { largeGraph.endVertex() }
        );
        auto largeDijkstraEnd = Clock::now();

        const double largeGenMs =
            std::chrono::duration<double, std::milli>(
                largeGenEnd - largeGenStart).count();

        const double largeGraphMs =
            std::chrono::duration<double, std::milli>(
                largeGraphEnd - largeGraphStart).count();

        const double largeDijkstraMs =
            std::chrono::duration<double, std::milli>(
                largeDijkstraEnd - largeDijkstraStart).count();

        const bool correctLargeResult =
            largeMaze.rows() == 1001 &&
            largeMaze.cols() == 1001 &&
            largeResult.reachable &&
            !largeResult.path.empty() &&
            largeResult.totalCost ==
            static_cast<dijkstra::Cost>(largeResult.path.size() - 1);

        std::cout << "Maze size     : "
            << largeMaze.rows() << "x" << largeMaze.cols() << '\n';
        std::cout << "Vertices      : " << largeGraph.numVertices() << '\n';
        std::cout << "Edges         : " << largeGraph.numEdges() << '\n';
        std::cout << "Gen time      : " << largeGenMs << " ms\n";
        std::cout << "Graph time    : " << largeGraphMs << " ms\n";
        std::cout << "Dijkstra time : " << largeDijkstraMs << " ms\n";
        std::cout << "Reachable     : "
            << (largeResult.reachable ? "yes" : "no") << '\n';

        if (!largeResult.path.empty()) {
            std::cout << "Total cost    : " << largeResult.totalCost << '\n';
            std::cout << "Path moves    : "
                << largeResult.path.size() - 1 << '\n';
        }

        std::cout << (correctLargeResult
            ? "[PASS] 1001x1001 unweighted maze\n"
            : "[FAIL] 1001x1001 unweighted maze\n");
        std::cout << "\nBenchmark completed.\n";
    }

} // namespace testing
